#ifndef __rhi_defs_h__
#define __rhi_defs_h__

#define MAX_SHADER_UNIT_NAME_LENGTH 64
#define MAX_HIT_GROUPS 16
#define MAX_MISS_GROUPS 16
#define MAX_RAY_GEN_GROUPS 1

enum rhi_api
{
	rhi_api_dx12
};

enum rhi_device_type
{
	rhi_device_type_none = 0,
	rhi_device_type_dx12,
	rhi_device_type_vulkan,
	rhi_device_type_metal,
	rhi_device_type_count
};

enum resource_format
{
	resource_format_none = 0,
	resource_format_uint8,
	resource_format_uint16,
	resource_format_uint32,
	resource_format_R8G8B8A8_norm,
	resource_format_float,
	resource_format_float2,
	resource_format_float3,
	resource_format_float4,
	resource_format_d32_float_s8_uint,
	resource_format_d24_norm_s8_uint,
	resource_format_32_float,
	resource_format_d16_norm,
	resource_format_bc1_norm,
	resource_format_count
};

enum shader_view_type
{
	shader_view_type_none,
	shader_view_type_bvh_buffer,
	shader_view_type_sampler,
	shader_view_type_render_target,
	shader_view_type_depth_stencil_target,
	shader_view_type_constant_buffer,
	shader_view_type_rw_buffer,
	shader_view_type_read_only_buffer,
	shader_view_type_rw_texture_buffer,
	shader_view_type_read_only_texture_buffer,
	shader_view_type_count
};

enum memory_pool_usage {
	memory_pool_usage_buffer = 0x2,
	memory_pool_usage_texture = 0x4
};

IMPLEMENT_ENUM_CLASS_LOGICAL_OPERATIONS(memory_pool_usage)


enum buffer_type
{
	buffer_type_linear = 0,
	buffer_type_rt_accel_struct,
	buffer_type_shader_binding_table,
	// image buffers
	buffer_type_image_1d,
	buffer_type_image_2d,
	buffer_type_image_3d,
	buffer_type_depth_stencil,
	buffer_type_count
};

enum buffer_memory_type
{
	buffer_memory_type_gpu = 0,
	buffer_memory_type_cpu_to_gpu,
	buffer_memory_type_gpu_to_cpu,
	buffer_memory_type_gpu_upload,
	buffer_memory_type_count
};

enum queue_type
{
	queue_type_graphics = 0,
	queue_type_compute,
	queue_type_copy,
	queue_type_count
};

enum primitive_topology
{
	primitive_topology_none = 0,
	primitive_topology_point,
	primitive_topology_line,
	primitive_topology_triangle,
	primitive_topology_patch,
	primitive_topology_count
};

enum resource_flags {
	resource_flags_none = 0,
	resource_flags_shader_read_write = 0x1,
	resource_flags_render_target = 0x2,
	resource_flags_texture_sampling = 0x4,
	resource_flags_acceletarion_structure_binding = 0x8
};

IMPLEMENT_ENUM_CLASS_LOGICAL_OPERATIONS(resource_flags)

enum fence_flags
{
	fence_flags_none = 0,
	fence_flags_shared,
	fence_flags_count
};

enum raster_pipeline_shader_type
{

	shader_type_undef = 0,
	shader_type_vertex,
	shader_type_hull,
	shader_type_domain,
	shader_type_geometry,
	shader_type_pixel,
	shader_type_amplification,
	shader_type_mesh,
	shader_type_count
};

enum hlsl_shader_model
{
	hlsl_shader_model_6_0 = 0x60,
	hlsl_shader_model_6_1 = 0x61,
	hlsl_shader_model_6_2 = 0x62,
	hlsl_shader_model_6_4 = 0x64,
	hlsl_shader_model_6_5 = 0x65,
	hlsl_shader_model_6_6 = 0x66,
	hlsl_shader_model_6_7 = 0x67,
	hlsl_shader_model_6_8 = 0x68,
	hlsl_shader_model_6_9 = 0x69
};

enum memory_descriptor_type
{
	memory_descriptor_type_buffer, // VkDescriptorPool + VkDescriptor UNIFORM_BUFFER(CBV), SAMPLED_IMAGE / STORAGE_TEXEL_BUFFER(SRV) y STORAGE_IMAGE / STORAGE_BUFFER(UAV)
	memory_descriptor_type_sampler,
	memory_descriptor_type_rtv,
	memory_descriptor_type_dsv,
	memory_descriptor_type_count
};

enum shader_binding_signature
{
	shader_binding_signature_bindless_table = 0,
	shader_binding_signature_32bits_constants = 1,
	shader_binding_signature_constant_buffer = 2,
	shader_binding_signature_rw_buffer = 3,
	shader_binding_signature_read_only_buffer = 4,
	shader_binding_signature_count
};

enum pipeline_stage {

	pipeline_stage_none,
	pipeline_stage_all_commands,
	pipeline_stage_all_graphics,
	pipeline_stage_index_input,
	pipeline_stage_vertex_input,
	pipeline_stage_vertex_shader,
	pipeline_stage_hull_shader,
	pipeline_stage_domain_shader,
	pipeline_stage_geometry_shader,
	pipeline_stage_task_shader,
	pipeline_stage_mesh_shader,
	pipeline_stage_early_fragment_tests,
	pipeline_stage_pixel_shader,
	pipeline_stage_late_fragment_tests,
	pipeline_stage_color_attachment_output,
	pipeline_stage_compute_shader,
	pipeline_stage_copy,
	pipeline_stage_clear,
	pipeline_stage_ray_tracing,
	pipeline_stage_pre_rasterization_shaders,
	pipeline_stage_count
};

enum byte_code_format {
	byte_code_format_input_hlsl = 0x2,
	byte_code_format_output_spirv = 0x8
};

enum barrier_sync_stage {
	barrier_sync_stage_none = 0,
	barrier_sync_stage_top_of_pipe = 1 << 0,
	barrier_sync_stage_draw_indirect = 1 << 1,
	barrier_sync_stage_vertex_input = 1 << 2,
	barrier_sync_stage_vertex_shader = 1 << 3,
	barrier_sync_stage_pixel_shader = 1 << 4,
	barrier_sync_stage_compute_shader = 1 << 5,
	barrier_sync_stage_ray_tracing = 1 << 6,
	barrier_sync_stage_render_target = 1 << 7,
	barrier_sync_stage_depth_stencil = 1 << 8,
	barrier_sync_stage_copy = 1 << 9,
	barrier_sync_stage_resolve = 1 << 10,
	barrier_sync_stage_bottom_of_pipe = 1 << 11,
	barrier_sync_stage_all_graphics = 1 << 12,
	barrier_sync_stage_all_commands = 1 << 13,
	barrier_sync_stage_bvh = 1 << 14
};

IMPLEMENT_ENUM_CLASS_LOGICAL_OPERATIONS(barrier_sync_stage)

enum barrier_access {
	barrier_access_generic = 0,
	barrier_access_common_read = 1 << 0,
	barrier_access_indirect_argument_read = 1 << 1,
	barrier_access_index_buffer_read = 1 << 2,
	barrier_access_vertex_buffer_read = 1 << 3,
	barrier_access_shader_resource_read = 1 << 4,
	barrier_access_unordered_access_read = 1 << 5,
	barrier_access_unordered_access_write = 1 << 6,
	barrier_access_render_target_read = 1 << 7,
	barrier_access_render_target_write = 1 << 8,
	barrier_access_depth_stencil_read = 1 << 9,
	barrier_access_depth_stencil_write = 1 << 10,
	barrier_access_copy_source = 1 << 11,
	barrier_access_copy_dest = 1 << 12,
	barrier_access_resolve_source = 1 << 13,
	barrier_access_resolve_dest = 1 << 14,
	barrier_access_none = 1 << 15,
	barrier_access_bvh_read = 1 << 16,
	barrier_access_bvh_write = 1 << 17,
	barrier_access_bvh_all = barrier_access_bvh_read | barrier_access_bvh_write,
};

IMPLEMENT_ENUM_CLASS_LOGICAL_OPERATIONS(barrier_access)

enum barrier_texture_layout {
	barrier_texture_layout_undefined,
	barrier_texture_layout_common,
	barrier_texture_layout_present,
	barrier_texture_layout_render_target,
	barrier_texture_layout_depth_stencil_read,
	barrier_texture_layout_depth_stencil_write,
	barrier_texture_layout_shader_resource,
	barrier_texture_layout_unordered_access,
	barrier_texture_layout_copy_source,
	barrier_texture_layout_copy_dest,
	barrier_texture_layout_resolve_source,
	barrier_texture_layout_resolve_dest,
};

enum barrier_type {
	barrier_type_global,
	barrier_type_buffer,
	barrier_type_texture,
	barrier_type_count
};

constexpr __int64 device_features_none = 0x0;
constexpr __int64 device_features_raytracing = 0x1;
constexpr __int64 device_features_variable_rate_shading = 0x2;
constexpr __int64 device_features_mesh_shaders = 0x4;
constexpr __int64 device_features_enable_texture_sampling = 0x8;
constexpr __int64 device_features_mappeable_gpu_memory = 0x10;
constexpr __int64 device_features_dedicated_gpu = 0x20;

#endif