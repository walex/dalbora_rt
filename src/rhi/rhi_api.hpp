#ifndef __rhi_api_hpp__
#define __rhi_api_hpp__

#include "rhi_types.hpp"
#include "rhi_creation_descriptors.hpp"

// generic api
void rhi_init(rhi_device_type dt);
void rhi_end();
rhi_device_type rhi_get_device_type();
RHI_APP_INSTANCE rhi_get_app_instance();

// window api
inline RHI_WINDOW* (*rhi_create_window)(const RHI_WINDOW_DESC* const desc);
inline void (*rhi_window_main_loop)(RHI_WINDOW* const handle, int timeout_secs);
inline void (*rhi_destroy_window)(RHI_WINDOW* const window);

// device
inline RHI_DEVICE* (*rhi_device_create)(const RHI_DEVICE_DESC* const desc);
inline void (*rhi_device_destroy)(const RHI_DEVICE* const device);

// swap chain api
inline RHI_SWAP_CHAIN* (*rhi_swap_chain_create)(const RHI_SWAP_CHAIN_DESC* const swpc_desc);
inline RHI_VIEW* (*rhi_swap_chain_create_view)(const RHI_DEVICE* const device, const RHI_SWAP_CHAIN* const swap_chain,
	const RHI_MEMORY_DESCRIPTOR_SLOT* memory_descriptor, resource_format format,
	const size_t buffer_id);
inline void (*rhi_swap_chain_present)(const RHI_SWAP_CHAIN* const);
inline uint32_t (*rhi_swap_chain_get_current_buffer_id)(const RHI_SWAP_CHAIN* const swap_chain);
inline void (*rhi_swap_chain_copy_direct)(RHI_SWAP_CHAIN& swap_chain, RHI_TEXTURE& render_target);

// command allocator
inline RHI_COMMAND_ALLOCATOR* (*rhi_command_allocator_create)(const RHI_DEVICE* const device, const queue_type type);

// command queue
inline RHI_COMMAND_QUEUE* (*rhi_command_queue_create)(const RHI_COMMAND_QUEUE_DESC* const queue_desc);
inline uint64_t (*rhi_command_queue_execute)(RHI_COMMAND_QUEUE* const command_queue, const bool wait_completion, fptr_command_queue_on_execute callback);
inline uint64_t (*rhi_command_queue_wait_idle)(const RHI_COMMAND_QUEUE* const command_queue);

// command buffer
inline RHI_COMMAND_BUFFER* (*rhi_command_buffer_create)(const RHI_COMMAND_BUFFER_DESC* const cb_desc);
inline bool (*rhi_command_buffer_open)(RHI_COMMAND_BUFFER* const command_buffer);
inline void (*rhi_command_buffer_close)(RHI_COMMAND_BUFFER* const command_buffer);
void rhi_command_buffer_record(RHI_COMMAND_BUFFER* const command_buffer,
										 fptr_command_buffer_on_record callback);
inline void (*rhi_command_buffer_draw_triangle_list)(RHI_COMMAND_BUFFER* const command_buffer, RHI_BUFFER* const vb,
	RHI_BUFFER* const ib);
inline void (*rhi_command_buffer_copy_texture)(RHI_COMMAND_BUFFER* const command_buffer, RHI_TEXTURE* const dest_texture,
	const RHI_TEXTURE* const src_texture);

// buffers
inline RHI_BUFFER* (*rhi_buffers_create_linear)(const RHI_BUFFER_DESC* const desc);
inline RHI_BUFFER* (*rhi_buffers_create_vertices)(const RHI_VERTEX_BUFFER_DESC* const desc);
inline RHI_BUFFER* (*rhi_buffers_create_indices)(const RHI_INDEX_BUFFER_DESC* const desc);
inline RHI_BUFFER* (*rhi_buffers_create_depth)(const RHI_BUFFER_DESC* const desc);
inline RHI_BUFFER* (*rhi_buffers_create_constant)(const RHI_BUFFER_DESC* const desc);
inline RHI_VOID_PTR (*rhi_buffers_map_open)(RHI_BUFFER* const staging_buffer,
	const size_t offset,
	const size_t length);
inline void (*rhi_buffers_map_close)(RHI_BUFFER* const staging_buffer,
	const size_t offset,
	const size_t length);
inline void (*rhi_buffers_gpu_upload_region)(RHI_COMMAND_BUFFER* const command_buffer, const RHI_BUFFER* const src_buffer,
	RHI_BUFFER* const dest_buffer, const size_t offset_src,
	const size_t offset_dest, const size_t length);
inline void (*rhi_buffers_gpu_upload)(RHI_COMMAND_BUFFER* const command_buffer, const RHI_BUFFER* const src_buffer,
	RHI_BUFFER* const dest_buffer);
inline void (*rhi_buffers_gpu_download_region)(RHI_COMMAND_BUFFER* const command_buffer, const RHI_BUFFER* const src_buffer,
	RHI_BUFFER* const dest_buffer, const size_t offset_src,
	const size_t offset_dest, const size_t length);
inline void (*rhi_buffers_gpu_download)(RHI_COMMAND_BUFFER* const command_buffer, const RHI_BUFFER* const src_buffer,
	RHI_BUFFER* const dest_buffer);
inline void (*rhi_buffers_map_write)(RHI_BUFFER* const staging_buffer, RHI_VOID_PTR data,
									 size_t offset, size_t length);
inline void (*rhi_buffers_map_read)(RHI_BUFFER* const staging_buffer, RHI_VOID_PTR* const data,
									size_t offset, size_t length);
inline RHI_VIEW* (*rhi_buffers_create_view)(const RHI_VIEW_DESC* const desc);
inline void (*rhi_texture_2d_gpu_upload)(RHI_COMMAND_BUFFER* const command_buffer,
	const RHI_BUFFER* const src_buffer,
	RHI_TEXTURE* const dest_buffer);
inline RHI_TEXTURE* (*rhi_texture_2d_create)(const RHI_TEXTURE_2D_DESC* const tex_desc);
inline RHI_SAMPLER*(*rhi_sampler_create)(const RHI_SAMPLER_DESC* const des);

// pipeline
inline RHI_RT_PIPELINE* (*rhi_rt_pipeline_create)(const RHI_RT_PIPELINE_DESC* const desc);
inline RHI_RASTER_PIPELINE* (*rhi_raster_pipeline_create)(const RHI_RASTER_PIPELINE_DESC* const pipeline_desc);
inline RHI_SBT_TABLE* (*rhi_rt_pipeline_create_sbt)(const RHI_DEVICE* const device_impl, const RHI_RT_SBT_DESC* const desc, const RHI_RT_PIPELINE* const pipeline);

// pipeline layout
inline RHI_PIPELINE_LAYOUT* (*rhi_pipeline_layout_create)(const RHI_PIPELINE_LAYOUT_DESC* const desc);

// render pass api
inline RHI_RENDER_PASS* (*rhi_render_pass_create)(const RHI_RENDER_PASS_DESC* const desc);
inline void (*rhi_render_pass_execute_raster_mode)(const RHI_RENDER_PASS* const render_pass,
	RHI_COMMAND_BUFFER* const command_buffer,
	fptr_render_pass_on_execute callback);
inline void (*rhi_render_pass_execute_rt_mode)(const RHI_RENDER_PASS* const render_pass, RHI_COMMAND_BUFFER* const command_buffer,
	fptr_render_pass_on_execute callback);

// rt
inline RHI_RT_BVH* (*rhi_rt_bvh_create)(const RHI_RT_BVH_DESC* const desc);
inline RHI_BUFFER*(*rhi_rt_bvh_build_geometry_instances)(const RHI_RT_BVH_GEOMETRY_DESC* const desc);
inline void (*rhi_command_buffer_ray_trace)(RHI_COMMAND_BUFFER* const command_buffer,
	RHI_TEXTURE* const render_target, const RHI_SBT_TABLE* const sbt);
inline void (*rhi_rt_bvh_update_geometry_instances)(const RHI_RT_BVH_GEOMETRY_DESC* const desc,
	RHI_BUFFER* const buffer);

// memory
inline RHI_MEMORY_DESCRIPTOR_TABLE* (*rhi_memory_resource_create_descriptor_table)(const RHI_MEMORY_DESCRIPTOR_TABLE_DESC* const desc);
inline RHI_MEMORY_DESCRIPTOR_SLOT* (*rhi_memory_resource_get_descriptor_table_slot)(const RHI_MEMORY_DESCRIPTOR_TABLE* const heap, const size_t index);

// barriers
inline RHI_BARRIER_GROUP* (*rhi_barrier_group_create)(barrier_type type, const size_t max_elements);
inline void (*rhi_barrier_group_add)(const RHI_BARRIER_GROUP* group, const RHI_BARRIER_DESC* const desc);
inline void (*rhi_barrier_update_buffer)(const RHI_BARRIER_GROUP* group, const size_t group_position,
	const RHI_BUFFER* const buffer);
inline void (*rhi_barrier_group_emit)(RHI_COMMAND_BUFFER* const command_buffer, const RHI_BARRIER_GROUP* const barrier_group);

#endif // __rhi_c_h__