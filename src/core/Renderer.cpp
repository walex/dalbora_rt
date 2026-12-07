#include "Renderer.hpp"
#include "ResourceManager.hpp"

constexpr size_t rtv_descriptors_count = 8;
void Renderer::create() {

	const RhiDevice& device = m_resource_manager.get_device();
	m_command_queue.create(device);
	m_command_buffer.create(device, m_command_queue);
	m_command_buffer.set_buffers_memory_descriptor(m_resource_manager);
	m_rtv_memory_descriptors = std::make_unique<RhiMemoryDescriptors>(device, memory_descriptor_type_rtv,
		rtv_descriptors_count);
}

RhiSwapChain Renderer::create_swap_chain(const RhiWindow& window, const uint32_t buffer_count,
	resource_format surface_format, const bool enable_vertical_sync,
	const bool full_screen, const bool low_latency) {

	const RhiDevice& device = m_resource_manager.get_device();
	RhiSwapChain swap_chain;
	swap_chain.create(window, device,
		m_command_queue, buffer_count, 
		surface_format, enable_vertical_sync,
		full_screen, low_latency);
	swap_chain.create_views(device, *m_rtv_memory_descriptors);
	return swap_chain;
}

void Renderer::render(RhiTextureView& out_surface, const RHI_VIEWPORT& view_port) {

	m_command_buffer.record([&] {

		this->on_render(out_surface);
	});
	
	m_command_queue.sync_exec([&](RhiCommandQueueBufferList& list) {

		list.add_command_buffer(m_command_buffer);
	});
}

void Renderer::wait_for_gpu() {
	m_command_queue.wait_idle();
}