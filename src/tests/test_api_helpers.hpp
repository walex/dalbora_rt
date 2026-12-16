#ifndef __test_api_helpers_hpp__
#define __test_api_helpers_hpp__

#include "platform.hpp"
#include "rhi_defs.h"

#include "D:\src\MathLib\ml.h"
constexpr float XM_PI = 3.141592654f;
constexpr float XMConvertToRadians(float fDegrees) noexcept { return fDegrees * (XM_PI / 180.0f); }
constexpr float XMConvertToDegrees(float fRadians) noexcept { return fRadians * (180.0f / XM_PI); }
constexpr float XM_PIDIV4 = 0.785398163f;

#define BUFFERS_DESCRIPTORS_COUNT_DEFAULT 1000
#define RTV_HEAP_DESCRIPTORS_COUNT_DEFAULT 8
#define DSV_DESCRIPTORS_COUNT_DEFAULT 1
#define SAMPLER_DESCRIPTORS_COUNT_DEFAULT 128

struct TriangleVertex
{
	float x, y, z;
};

struct TriangleVertexUV
{
	float x, y, z;
	float u, v;
};

struct ALIGN_AS_BEGIN(256) CameraCB
{
	float4x4 view;
	float4x4 projection;
}ALIGN_AS_END;

struct ALIGN_AS_BEGIN(256) ObjectCB
{
	float4x4 world = float4x4::Identity();
}ALIGN_AS_END;

struct ALIGN_AS_BEGIN(256) CameraCBRT
{
	float4 camera_pos;
	float4 camera_forward;
	float4 camera_right;
	float4 camera_up;

	float tanHalfFov;
	float aspect;    
	float pad0;      
	float pad1;      
} ALIGN_AS_END;

inline float get_delta_time()
{
	using clock = std::chrono::high_resolution_clock;

	static auto previous_time = clock::now();

	auto current_time = clock::now();

	std::chrono::duration<float> delta =
		current_time - previous_time;

	previous_time = current_time;

	return delta.count();
}

inline float4x4 rotate_triangle(float dt) {

	static float angle = 0.0f;
	static float speed =
		XMConvertToRadians(85.0f);

	float4x4 rotation;
	rotation.SetupByRotationY(angle);

	angle += dt * speed;
	return rotation;
}

struct ALIGN_AS_BEGIN(16) RayPayload
{
	float4 color;         // Color acumulado o contribución del tramo actual
	float3 nextOrigin;    // Siguiente origen de rayo si hay rebote
	float3 nextDir;       // Siguiente dirección de rayo si hay rebote
	float3 bounceWeight;  // Multiplicador (throughput) para el siguiente rebote
	uint   hasBounce;     // 1 si RayGen debe lanzar otro rayo, 0 si termina
	uint   hitSky;        // 1 si impactó el Miss shader (cielo/fondo)
}ALIGN_AS_END;

struct RHI_DEVICE;
struct RHI_BARRIER_GROUP;
struct RHI_BUFFER;
struct RHI_SUBRESOURCE_RANGE;

class RhiMemoryDescriptors;

void memory_descriptors_init(RHI_DEVICE* device, size_t buffers_descriptors_count,
	size_t samplers_descriptors_count, size_t rtv_descriptors_count, size_t dsv_descriptors_count,
	const std::vector<size_t>& buffer_group_indices = { 5, 5, 5 });
void memory_descriptors_end();
RhiMemoryDescriptors& get_buffers_memory_descriptors();
RhiMemoryDescriptors& get_rtv_memory_descriptors();
RhiMemoryDescriptors& get_dsv_memory_descriptors();
RhiMemoryDescriptors& get_samplers_memory_descriptors();

void get_transforms(const float aspect, float4x4& world, float4x4& view, float4x4& projection);
TriangleVertex* get_triangle_vertices();
TriangleVertexUV* get_triangle_vertices_uv();
uint16_t* get_triangle_indices();
float get_image_aspect();
size_t get_triangle_vertex_count();
size_t get_triangle_vertex_uv_count();
size_t get_triangle_index_count();
size_t get_triangle_vertex_size();
size_t get_triangle_vertex_uv_size();
size_t get_triangle_indices_size();
void group_global_barrier_add(RHI_BARRIER_GROUP* group,
	barrier_sync_stage sync_before, barrier_access access_before,
	barrier_sync_stage sync_after, barrier_access access_after,
	size_t position);
void group_buffer_barrier_add(RHI_BARRIER_GROUP* group,
	RHI_BUFFER* buffer,
	barrier_sync_stage sync_before, barrier_access access_before,
	barrier_sync_stage sync_after, barrier_access access_after,
	size_t position);
void group_texture_barrier_add(RHI_BARRIER_GROUP* group,
	RHI_BUFFER* buffer,
	barrier_sync_stage sync_before, barrier_access access_before,
	barrier_sync_stage sync_after, barrier_access access_after,
	barrier_texture_layout layout_before, barrier_texture_layout layout_after,
	size_t position, RHI_SUBRESOURCE_RANGE* subresource_range = nullptr);
#endif