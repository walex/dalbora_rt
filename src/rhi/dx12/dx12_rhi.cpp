#include "dx12_rhi.hpp"
#include "dx12_device.hpp"
#include "dx12_memory.hpp"
#include "dx12_command_queue.hpp"
#include "dx12_command_allocator.hpp"
#include "dx12_command_buffer.hpp"
#include "dx12_swap_chain.hpp"
#include "dx12_render_pass.hpp"
#include "dx12_pipeline_layout.hpp"
#include "dx12_raster_pipeline.hpp"
#include "dx12_buffers.hpp"
#include "dx12_texture_2d.hpp"
#include "dx12_sampler.hpp"
#include "dx12_rt_pipeline.hpp"
#include "dx12_rt_bvh.hpp"
#include "dx12_barrier.hpp"

#include "dx12_factory.hpp"

void dx12_rhi_init()
{

	// create factory
	dx12_factory_create();

	// set function pointers

	// device
	rhi_device_create = &dx12_device_create;
	rhi_device_destroy = &dx12_device_destroy;

	// heap
	rhi_memory_resource_create_descriptor_table = &dx12_memory_create_descriptor_table;
	rhi_memory_resource_get_descriptor_table_slot = &dx12_memory_get_descriptor_table_slot;

	// command allocator
	rhi_command_allocator_create = &dx12_command_allocator_create;

	// command queue
	rhi_command_queue_create = &dx12_command_queue_create;
	rhi_command_queue_execute = &dx12_command_queue_execute;
	rhi_command_queue_wait_idle = &dx12_command_queue_wait_idle;

	// swap chain api
	rhi_swap_chain_create = &dx12_swap_chain_create;
	rhi_swap_chain_create_view = &dx12_swap_chain_create_view;
	rhi_swap_chain_present = &dx12_swap_chain_present;
	rhi_swap_chain_get_current_buffer_id = &dx12_swap_chain_get_current_buffer_id;

	// command buffer
	rhi_command_buffer_create = &dx12_command_buffer_create;
	rhi_command_buffer_open = &dx12_command_buffer_open;
	rhi_command_buffer_close = &dx12_command_buffer_close;
	rhi_command_buffer_ray_trace = &dx12_command_buffer_ray_trace;
	rhi_command_buffer_copy_texture = &dx12_command_buffer_copy_texture;
	rhi_command_buffer_draw_triangle_list = &dx12_command_buffer_draw_triangle_list;

	// render pass
	rhi_render_pass_create = &dx12_render_pass_create;
	rhi_render_pass_execute_raster_mode = &dx12_render_pass_execute_raster_mode;
	rhi_render_pass_execute_rt_mode = &dx12_render_pass_execute_rt_mode;

	// raster pipeline
	rhi_pipeline_layout_create = &dx12_pipeline_layout_create;
	rhi_raster_pipeline_create = &dx12_raster_pipeline_create;
	
	// buffers
	rhi_buffers_create_linear = &dx12_buffers_create_linear;
	rhi_buffers_create_vertices = &dx12_buffers_create_vertices;
	rhi_buffers_create_indices = &dx12_buffers_create_indices;
	rhi_buffers_create_depth = &dx12_buffers_create_depth;
	rhi_buffers_create_constant = &dx12_buffers_create_constant;
	rhi_buffers_map_open = &dx12_buffers_map_open;
	rhi_buffers_map_close = &dx12_buffers_map_close;

	rhi_buffers_gpu_upload_region = &dx12_buffers_gpu_upload_region;
	rhi_buffers_gpu_upload = &dx12_buffers_gpu_upload;
	rhi_buffers_gpu_download_region = &dx12_buffers_gpu_download_region;
	rhi_buffers_gpu_download = &dx12_buffers_gpu_download;
	rhi_buffers_map_write = &dx12_buffers_map_write;
	rhi_buffers_map_read = &dx12_buffers_map_read;
	rhi_buffers_create_view = &dx12_buffers_create_view;
	rhi_sampler_create = &dx12_sampler_create;

	rhi_texture_2d_gpu_upload = &dx12_texture_2d_gpu_upload;
	rhi_texture_2d_create = &dx12_texture_2d_create;
	
	// rt
	rhi_rt_bvh_create = &dx12_rt_bvh_create;
	rhi_rt_bvh_build_geometry_instances = &dx12_rt_bvh_build_geometry_instances;
	rhi_rt_bvh_update_geometry_instances = &dx12_rt_bvh_update_geometry_instances;
	rhi_rt_pipeline_create_sbt = &dx12_rt_pipeline_create_sbt;
	rhi_rt_pipeline_create = &dx12_rt_pipeline_create;

	// barriers
	rhi_barrier_group_create = &dx12_barrier_group_create;
	rhi_barrier_group_add = &dx12_barrier_group_add;
	rhi_barrier_update_buffer = &dx12_barrier_update_buffer;
	rhi_barrier_group_emit = &dx12_barrier_emit;
}

void dx12_rhi_end()
{

	dx12_factory_destroy();
}

RHI_APP_INSTANCE dx12_rhi_get_app_instance() {
	return static_cast<RHI_APP_INSTANCE>(dx12_factory_get());
}

DX_BUFFER::~DX_BUFFER() {
	com_ptr.Reset();
	dx12_buffers_destroy_buffer(this);
}

void DX_BUFFER::take_resource(DX_BUFFER& source) {
	ASSERT_EXPR(allocation == nullptr && com_ptr.Get() == nullptr);
	set_handle(source.com_ptr.Detach());
	allocation = source.allocation;
	source.allocation = nullptr;
}
