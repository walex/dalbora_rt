#include "Renderer.hpp"
#include "ResourceManager.hpp"

constexpr size_t rtv_descriptors_count = 8;
void Renderer::create() {

	const RhiDevice& device = m_resource_manager.get_device();
	m_command_queue.create(device);
	m_command_buffer.create(device, m_command_queue);
	m_command_buffer.set_buffers_memory_descriptor(m_resource_manager);
	m_raster_render_pass.create(device);
	m_rtv_memory_descriptors = std::make_unique<RhiMemoryDescriptors>(device, memory_descriptor_type_rtv,
		rtv_descriptors_count);
}

RhiSwapChain Renderer::create_swap_chain(const RhiWindow& window, const uint32_t buffer_count,
	const resource_format surface_format, const bool enable_vertical_sync) {

	const RhiDevice& device = m_resource_manager.get_device();
	RhiSwapChain swap_chain;
	swap_chain.create(window, device, m_command_queue, buffer_count, surface_format, enable_vertical_sync);
	swap_chain.create_views(device, *m_rtv_memory_descriptors);
	return swap_chain;
}

void Renderer::render(RhiTextureView& out_surface, const RHI_VIEWPORT& view_port) {

	m_command_buffer.record([&] {

		m_raster_render_pass.set_view_port(view_port);
		m_raster_render_pass.set_render_target_view(out_surface);
		m_raster_render_pass.render(m_command_buffer, [&](RhiCommandBuffer& UNUSED_PARAM(command_buffer)) {
			
			this->on_render(out_surface);
		});
	});
	
	m_command_queue.sync_exec([&](RhiCommandQueueBufferList& list) {

		list.add_command_buffer(m_command_buffer);
	});
}