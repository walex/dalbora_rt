#pragma enable_d3d11_debug_symbols

#include "material.hlsl"

struct RayPayload
{
    float4 color;
};

struct Attributes
{
    float2 barycentrics;
};

cbuffer CameraCB : register(b0, space0)
{
    float4 camera_pos;
    float4 camera_forward;
    float4 camera_right;
    float4 camera_up;

    float tanHalfFov;
    float aspect;
    float2 padding;
};

RWTexture2D<float4> Output               : register(u0, space0);
RaytracingAccelerationStructure SceneBVH : register(t0, space0);
StructuredBuffer<PBRMaterialProperties> g_materials : register(t1, space0);

// Opcional: si ya usas texturas bindless en el mismo space0
Texture2D g_textures[]                   : register(t2, space0);
SamplerState g_sampler                   : register(s0, space0);

[shader("raygeneration")]
void RayGen()
{
    uint2 pixel = DispatchRaysIndex().xy;
    uint2 resolution = DispatchRaysDimensions().xy;

    float2 pixelCenter = float2(pixel) + 0.5;
    float2 normalizedScreen = pixelCenter / float2(resolution);
    float2 screen = normalizedScreen * 2.0 - 1.0;

    float x = screen.x * aspect * tanHalfFov;
    float y = -screen.y * tanHalfFov;

    float3 horizontalOffset = x * camera_right.xyz;
    float3 verticalOffset   = y * camera_up.xyz;
    float3 imagePlaneCenter = camera_forward.xyz;

    float3 pointOnImagePlane = imagePlaneCenter + horizontalOffset + verticalOffset;
    float3 ray_dir = normalize(pointOnImagePlane);

    RayDesc ray;
    ray.Origin    = camera_pos.xyz;
    ray.Direction = ray_dir;
    ray.TMin      = 0.001;
    ray.TMax      = 10000.0;

    RayPayload payload;
    payload.color = float4(0.0, 0.0, 0.0, 1.0);

    TraceRay(
        SceneBVH,
        RAY_FLAG_NONE,
        0xFF,
        0, // ray contribution
        0, // multiplier
        0, // miss shader index
        ray,
        payload
    );

    Output[pixel] = payload.color;
}

[shader("miss")]
void Miss(inout RayPayload payload)
{
    payload.color = float4(0.1, 0.2, 0.4, 1.0);
}

[shader("closesthit")]
void ClosestHit(
    inout RayPayload payload,
    in Attributes attribs)
{
    // Obtienes el ID asignado en InstanceID / instanceCustomIndex
    uint materialId = InstanceID();

    // Protección básica por si algún materialId excede MAX_MATERIALS
    if (materialId >= 0)//MAX_MATERIALS)
    {
        payload.color = float4(1.0, 0.0, 1.0, 1.0); // Magenta de debug
        return;
    }

    PBRMaterialProperties mat = g_materials[materialId];

    float3 baseColor = float3(mat.albedo_r, mat.albedo_g, mat.albedo_b);

    // Si tienes albedo_map_id válido (por ejemplo != 0xFFFFFFFF):
    // if (mat.albedo_map_id != 0xFFFFFFFFu)
    // {
    //     baseColor *= g_textures[NonUniformResourceIndex(mat.albedo_map_id)].SampleLevel(g_sampler, uv, 0).rgb;
    // }

    float3 emissive = (mat.has_emissive != 0)
        ? float3(mat.emissive_r, mat.emissive_g, mat.emissive_b) * mat.emissive_intensity
        : float3(0.0, 0.0, 0.0);

    payload.color = float4(baseColor + emissive, 1.0);
}