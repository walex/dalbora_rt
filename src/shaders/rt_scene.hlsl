#pragma enable_d3d11_debug_symbols

#include "material.hlsl"

static const uint MAX_BOUNCES     = 4u;
static const uint INVALID_MAP_ID  = 0xFFFFFFFFu;
static const float EPSILON        = 0.001f;

struct [raypayload] RayPayload
{
    float4 color: write(caller, closesthit, miss) : read(caller); // Color acumulado o contribución del tramo actual
    float3 nextOrigin: write(caller, closesthit, miss) : read(caller); // Siguiente origen de rayo si hay rebote
    float3 nextDir: write(caller, closesthit, miss) : read(caller); // Siguiente dirección de rayo si hay rebote
    float3 bounceWeight: write(caller, closesthit, miss) : read(caller); // Multiplicador (throughput) para el siguiente rebote
    uint   hasBounce: write(caller, closesthit, miss) : read(caller); // 1 si RayGen debe lanzar otro rayo, 0 si termina
    uint   hitSky: write(caller, closesthit, miss) : read(caller); // 1 si impactó el Miss shader (cielo/fondo)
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

RWTexture2D<float4> Output                          : register(u0, space0);
RaytracingAccelerationStructure SceneBVH            : register(t0, space0);
StructuredBuffer<PBRMaterialProperties> g_materials : register(t1, space0);
//Texture2D g_textures[]                              : register(t2, space0);
//SamplerState g_sampler                              : register(s0, space0);

// -----------------------------------------------------------------------------
// Helpers
// -----------------------------------------------------------------------------
float4 SampleBindless(uint mapId, float2 uv, float4 fallback)
{
    if (mapId == INVALID_MAP_ID)
    {
        return fallback;
    }

    // return g_textures[NonUniformResourceIndex(mapId)].SampleLevel(g_sampler, uv, 0.0f);
	return float4(0.0f,0.0f,0.0f,0.0f);
}

// Schlick Fresnel
float3 FresnelSchlick(float cosTheta, float3 F0)
{
    float invCos = saturate(1.0f - cosTheta);
    float p2 = invCos * invCos;
    float p5 = p2 * p2 * invCos;
    return F0 + (1.0f - F0) * p5;
}

// -----------------------------------------------------------------------------
// Ray Generation (Bucle iterativo de trazado puro)
// -----------------------------------------------------------------------------
[shader("raygeneration")]
void RT_RayGen()
{

	//PBRMaterialProperties mat = g_materials[0];
	//float r = g_materials[0].albedo_r;
	//float g = g_materials[0].albedo_g;
	//float b = g_materials[0].albedo_b;
	//float dummy = r+g+b;

    uint2 pixel      = DispatchRaysIndex().xy;
    uint2 resolution = DispatchRaysDimensions().xy;

    float2 pixelCenter      = float2(pixel) + 0.5f;
    float2 normalizedScreen = pixelCenter / float2(resolution);
    float2 screen           = normalizedScreen * 2.0f - 1.0f;

    float x = screen.x * aspect * tanHalfFov;
    float y = -screen.y * tanHalfFov;

    float3 rayDir = normalize(
        camera_forward.xyz +
        x * camera_right.xyz +
        y * camera_up.xyz);

    RayDesc ray;
    ray.Origin    = camera_pos.xyz;
    ray.Direction = rayDir;
    ray.TMin      = EPSILON;
    ray.TMax      = 10000.0f;

    float3 radiance   = float3(0.0f, 0.0f, 0.0f);// * dummy;
    float3 throughput = float3(1.0f, 1.0f, 1.0f);

    [loop]
    for (uint bounce = 0u; bounce < MAX_BOUNCES; ++bounce)
    {
        RayPayload payload;
        payload.color       = float4(0.0f, 0.0f, 0.0f, 1.0f);
        payload.nextOrigin  = float3(0.0f, 0.0f, 0.0f);
        payload.nextDir     = float3(0.0f, 0.0f, 0.0f);
        payload.bounceWeight= float3(1.0f, 1.0f, 1.0f);
        payload.hasBounce   = 0u;
        payload.hitSky      = 0u;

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

        radiance += throughput * payload.color.rgb;

        if (payload.hitSky != 0u || payload.hasBounce == 0u)
        {
            break;
        }

        throughput *= payload.bounceWeight;
        if (max(throughput.r, max(throughput.g, throughput.b)) <= 0.001f)
        {
            break;
        }

        ray.Origin    = payload.nextOrigin;
        ray.Direction = normalize(payload.nextDir);
        ray.TMin      = EPSILON;
        ray.TMax      = 10000.0f;
    }

    Output[pixel] = float4(radiance, 1.0f);
}

// -----------------------------------------------------------------------------
// Miss Shader (Cielo / Entorno de ray tracing puro)
// -----------------------------------------------------------------------------
[shader("miss")]
void RT_Miss(inout RayPayload payload)
{
    float3 dir = normalize(WorldRayDirection());
    float t = saturate(0.5f * (dir.y + 1.0f));
    float3 sky = lerp(float3(0.12f, 0.15f, 0.22f), float3(0.35f, 0.55f, 0.85f), t);

    payload.color    = float4(sky, 1.0f);
    payload.hitSky   = 1u;
    payload.hasBounce = 0u;
}

// -----------------------------------------------------------------------------
// Closest Hit Shader (Evaluación de material y preparación de rebote)
// -----------------------------------------------------------------------------
[shader("closesthit")]
void RT_ClosestHit(
    inout RayPayload payload,
    in Attributes attribs)
{
    uint materialId = InstanceID();

	PBRMaterialProperties mat = g_materials[materialId];
    if (materialId >= 0)//MAX_MATERIALS)
    {
        //payload.color = float4(1.0f, 0.0f, 1.0f, 1.0f);
		payload.color = float4(mat.albedo_r, mat.albedo_g, mat.albedo_b, 1.0f);
        payload.hasBounce = 0u;
        return;
    }

    // -------------------------------------------------------------------------
    // 1. Geometría interpolada (pendiente de vertex/index buffers + barycentrics)
    // -------------------------------------------------------------------------
    // float3 bary = float3(
    //     1.0f - attribs.barycentrics.x - attribs.barycentrics.y,
    //     attribs.barycentrics.x,
    //     attribs.barycentrics.y);
    // float2 uv = InterpolateUV(uv0, uv1, uv2, bary);
    // float3 N  = normalize(InterpolateNormal(n0, n1, n2, bary));
    float2 uv = float2(0.0f, 0.0f);
    float3 N  = normalize(-WorldRayDirection()); // Normal provisional mientras no haya geometría

    // -------------------------------------------------------------------------
    // 2. Propiedades PBR + mapas bindless
    // -------------------------------------------------------------------------
    float3 baseAlbedo   = float3(mat.albedo_r, mat.albedo_g, mat.albedo_b);
    float4 albedoSample = SampleBindless(mat.albedo_map_id, uv, float4(1.0f, 1.0f, 1.0f, 1.0f));
    float3 albedo       = baseAlbedo * albedoSample.rgb;

    float metallic  = saturate(mat.metallic);
    float roughness = saturate(mat.roughness);
    // float metallic  = saturate(metallic  * SampleBindless(mat.metallic_map_id, uv, float4(1,1,1,1)).r);
    // float roughness = saturate(roughness * SampleBindless(mat.roughness_map_id, uv, float4(1,1,1,1)).g);

    float ao = 1.0f;
    // ao = saturate(SampleBindless(mat.ao_map_id, uv, float4(1,1,1,1)).r);

    // if (mat.normal_map_id != INVALID_MAP_ID)
    // {
    //     float3 tangentN = SampleBindless(mat.normal_map_id, uv, float4(0.5f, 0.5f, 1.0f, 1.0f)).xyz * 2.0f - 1.0f;
    //     N = normalize(mul(tangentN, TBN));
    // }

    float3 emissive = float3(0.0f, 0.0f, 0.0f);
    if (mat.has_emissive != 0u)
    {
        float3 emTex = SampleBindless(mat.emissive_map_id, uv, float4(1.0f, 1.0f, 1.0f, 1.0f)).rgb;
        emissive = float3(mat.emissive_r, mat.emissive_g, mat.emissive_b) * emTex * mat.emissive_intensity;
    }

    float ior          = max(mat.ior, 1.0f);
    float transmission = saturate(mat.transmission);
    bool  isTransmissive = (mat.is_transparent != 0u) || (transmission > 0.0f);

    // -------------------------------------------------------------------------
    // 3. Iluminación directa / emisión local en el punto de impacto
    // -------------------------------------------------------------------------
    float3 hitPos = WorldRayOrigin() + WorldRayDirection() * RayTCurrent();
    float3 V      = normalize(-WorldRayDirection());

    // Emisión directa siempre aporta; luz directa / sombras irán aquí al tener luces:
    float3 directLight = emissive;
    // Ejemplo de sombra por rayo hacia luz direccional L:
    // RayDesc shadowRay;
    // shadowRay.Origin    = hitPos + N * EPSILON;
    // shadowRay.Direction = L;
    // shadowRay.TMin      = EPSILON;
    // shadowRay.TMax      = 10000.0f;
    // ... trazar o evaluar NdotL * lightColor * ao ...

    // Si aún no hay luces, mostramos una base tenue con albedo * ao + emissive
    // para que los materiales se distingan en el primer impacto:
    payload.color = float4(directLight + albedo * ao * 0.25f, 1.0f);

    // -------------------------------------------------------------------------
    // 4. Siguiente rebote: especular / reflexión vs. transmisión / refracción
    // -------------------------------------------------------------------------
    float f0Scalar = (ior - 1.0f) / (ior + 1.0f);
    float3 F0 = lerp(float3(f0Scalar * f0Scalar, f0Scalar * f0Scalar, f0Scalar * f0Scalar), albedo, metallic);
    float3 F  = FresnelSchlick(max(dot(N, V), 0.0f), F0);

    // Reflexión especular (peso proporcional a F y suavidad)
    float3 reflDir = reflect(-V, N);
    float3 reflWeight = F * (1.0f - roughness * 0.7f);

    // Si el material es transmisivo (ej. vidrio/agua con transmission > 0):
    if (isTransmissive && transmission > 0.0f)
    {
        // Elegir entre refracción y reflexión según Fresnel / transmisión
        // float eta = (HitKind() == HIT_KIND_TRIANGLE_FRONT_FACE) ? (1.0f / ior) : ior;
        // float3 refrDir = refract(-V, N, eta);
        // Si refrDir es no-cero (no hay reflexión interna total):
        // payload.nextOrigin   = hitPos - N * EPSILON;
        // payload.nextDir      = refrDir;
        // payload.bounceWeight = (1.0f - F) * transmission * albedo;
        // payload.hasBounce    = 1u;
        // return;
    }

    // Rebote especular / reflejado por defecto cuando hay peso significativo
    if (max(reflWeight.r, max(reflWeight.g, reflWeight.b)) > 0.02f)
    {
        payload.nextOrigin   = hitPos + N * EPSILON;
        payload.nextDir      = reflDir;
        payload.bounceWeight = reflWeight;
        payload.hasBounce    = 1u;
    }
    else
    {
        payload.hasBounce = 0u;
    }
}