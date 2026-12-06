#include "test_api_helpers.hpp"
#include "rhi_device.hpp"
#include "rhi_memory_table.hpp"

TriangleVertex triangle_vertices[9] =
{
	{ 0.0f, 0.5, 0.0f }, // top
	{ 0.5, -0.5, 0.0f },	 // right
	{ -0.5, -0.5, 0.0f }	 // left
};

TriangleVertexUV triangle_vertices_uv[15] =
{
	// position  // uv
	{ 0.0f, 0.5f, 0.0f, 0.5f, 0.0f },
	{ 0.5f, -0.5f, 0.0f, 1.0f, 1.0f },
	{ -0.5f, -0.5f, 0.0f, 0.0f, 1.0f },
};

uint16_t triangle_indices[3] =
{
	0, 1, 2
};

constexpr float image_aspect = 800.0f / 600.0f;
constexpr size_t triangle_vertex_count = sizeof(triangle_vertices) / sizeof(TriangleVertex);
constexpr size_t triangle_uv_vertex_count = sizeof(triangle_vertices_uv) / sizeof(TriangleVertexUV);

// memory descriptors
static std::unique_ptr<RhiMemoryDescriptors> buffers_memory_table;
static std::unique_ptr<RhiMemoryDescriptors> rtv_memory_table;
static std::unique_ptr<RhiMemoryDescriptors> dsv_memory_table;
static std::unique_ptr<RhiMemoryDescriptors> samplers_memory_table;

RhiMemoryDescriptors& get_buffers_memory_descriptors() {
	return *buffers_memory_table;
}

RhiMemoryDescriptors& get_rtv_memory_descriptors() {
	return *rtv_memory_table;
}

RhiMemoryDescriptors& get_dsv_memory_descriptors() {
	return *dsv_memory_table;
}

RhiMemoryDescriptors& get_samplers_memory_descriptors() {
	return *samplers_memory_table;
}

void memory_descriptors_init(RHI_DEVICE* device, size_t buffers_descriptors_count,
	size_t samplers_descriptors_count, size_t rtv_descriptors_count, size_t dsv_descriptors_count,
	const std::vector<size_t>& buffer_group_indices) {

	RhiDevice device_obj(device);

	
	buffers_memory_table = std::make_unique<RhiMemoryDescriptors>(device_obj, memory_descriptor_type_buffer,
		buffers_descriptors_count, buffer_group_indices);
	samplers_memory_table = std::make_unique<RhiMemoryDescriptors>(device_obj, memory_descriptor_type_sampler,
		samplers_descriptors_count);
	rtv_memory_table = std::make_unique<RhiMemoryDescriptors>(device_obj, memory_descriptor_type_rtv,
		rtv_descriptors_count);
	dsv_memory_table = std::make_unique<RhiMemoryDescriptors>(device_obj, memory_descriptor_type_dsv,
		dsv_descriptors_count);
}

void memory_descriptors_end() {

	buffers_memory_table.reset();
	samplers_memory_table.reset();
	rtv_memory_table.reset();
	dsv_memory_table.reset();
}

void get_transforms(const float aspect, float4x4& world, float4x4& view, float4x4& projection)
{

	world = float4x4::Identity();

	float3 camera_pos =
		float3(0.0f, 0.0f, 3.0f);

	float3 camera_forward =
		float3(0.0f, 0.0f, 1.0f);

	float3 camera_right =
		float3(1.0f, 0.0f, 0.0f);

	float3 camera_up =
		normalize(cross(camera_forward, camera_right));

	view.ca[0] = float4(
		camera_right.x,
		camera_right.y,
		camera_right.z,
		0.0f);

	view.ca[1] = float4(
		camera_up.x,
		camera_up.y,
		camera_up.z,
		0.0f);

	view.ca[2] = float4(
		camera_forward.x,
		camera_forward.y,
		camera_forward.z,
		0.0f);

	view.ca[3] = float4(
		camera_pos.x,
		camera_pos.y,
		camera_pos.z,
		1.0f);

	projection.SetupByHalfFovy(XM_PIDIV4 * 0.5f, aspect, 0.1f, 100.0f, PROJ_LEFT_HANDED);

	if (rhi_get_device_type() == rhi_device_type_vulkan) {
		projection.a11 *= -1.0f; // Invierte el eje Y para compensar el NDC de Vulkan
	}

}

TriangleVertex* get_triangle_vertices() {
	return triangle_vertices;
}
TriangleVertexUV* get_triangle_vertices_uv() {
	return triangle_vertices_uv;
}

uint16_t* get_triangle_indices() {
	return triangle_indices;
}

float get_image_aspect() {
	return image_aspect;
}

size_t get_triangle_vertex_count() {
	return triangle_vertex_count;
}

size_t get_triangle_vertex_uv_count() {
	return triangle_uv_vertex_count;
}

size_t get_triangle_vertex_size() {
	return sizeof(triangle_vertices);
}

size_t get_triangle_vertex_uv_size() {
	return sizeof(triangle_vertices_uv);
}

size_t get_triangle_indices_size() {
	return sizeof(triangle_indices);
}

size_t get_triangle_index_count() { return get_triangle_indices_size() / sizeof(uint16_t); }

void group_global_barrier_add(RHI_BARRIER_GROUP* group,
	barrier_sync_stage sync_before, barrier_access access_before,
	barrier_sync_stage sync_after, barrier_access access_after,
	size_t position) {

	RHI_BARRIER_DESC barrier_desc;
	barrier_desc.type = barrier_type_global;
	barrier_desc.sync_before = sync_before;
	barrier_desc.sync_after = sync_after;
	barrier_desc.access_before = access_before;
	barrier_desc.access_after = access_after;
	barrier_desc.group_position = position;
	rhi_barrier_group_add(group, &barrier_desc);
}

void group_buffer_barrier_add(RHI_BARRIER_GROUP* group,
	RHI_BUFFER* buffer,
	barrier_sync_stage sync_before, barrier_access access_before,
	barrier_sync_stage sync_after, barrier_access access_after,
	size_t position) {

	RHI_BARRIER_DESC barrier_desc;
	barrier_desc.type = barrier_type_buffer;
	barrier_desc.sync_before = sync_before;
	barrier_desc.sync_after = sync_after;
	barrier_desc.access_before = access_before;
	barrier_desc.access_after = access_after;
	barrier_desc.buffer = buffer;
	barrier_desc.group_position = position;
	rhi_barrier_group_add(group, &barrier_desc);
}

void group_texture_barrier_add(RHI_BARRIER_GROUP* group,
	RHI_BUFFER* buffer,
	barrier_sync_stage sync_before, barrier_access access_before,
	barrier_sync_stage sync_after, barrier_access access_after,
	barrier_texture_layout layout_before, barrier_texture_layout layout_after,
	size_t position, RHI_SUBRESOURCE_RANGE* subresource_range) {

	RHI_BARRIER_DESC barrier_desc;
	barrier_desc.type = barrier_type_texture;
	barrier_desc.sync_before = sync_before;
	barrier_desc.sync_after = sync_after;
	barrier_desc.access_before = access_before;
	barrier_desc.access_after = access_after;
	barrier_desc.buffer = buffer;
	barrier_desc.layout_before = layout_before;
	barrier_desc.layout_after = layout_after;
	barrier_desc.group_position = position;
	barrier_desc.subresources = (subresource_range) ? *subresource_range : RHI_SUBRESOURCE_RANGE({});
	rhi_barrier_group_add(group, &barrier_desc);
}