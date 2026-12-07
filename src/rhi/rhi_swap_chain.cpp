#include "rhi_swap_chain.hpp"
#include "rhi.hpp"

RhiSwapChain::RhiSwapChain(RHI_SWAP_CHAIN* handle) : RhiImpl<RHI_SWAP_CHAIN>(handle) {}

void RhiSwapChain::create(const RhiWindow& window, const RhiDevice& device, 
	const RhiCommandQueue& command_queue, size_t buffers_count, 
	resource_format format, const bool enable_vertical_sync, 
	const bool full_screen, const bool low_latency) {

	RHI_SWAP_CHAIN_DESC desc;
	desc.device = device;
	desc.command_queue = command_queue;
	desc.window = window;
	desc.enable_vsync = enable_vertical_sync;
	desc.is_full_screen = full_screen;
	desc.low_latency = low_latency;
	desc.width = window.get_width();
	desc.height = window.get_height();
	desc.buffer_count = buffers_count;
	desc.color_format = format;
	this->set_handle(rhi_swap_chain_create(&desc));
	m_views.reserve(buffers_count);
}

void RhiSwapChain::create_views(const RhiDevice& device, RhiMemoryDescriptors& memory_descriptor) {

	ASSERT_PTR(memory_descriptor);

	size_t count = static_cast<RHI_SWAP_CHAIN*>(*this)->buffers_count;
	
	for (size_t i = 0; i < count; i++) {

		RhiMemoryDescriptorSlot* next_descriptor_slot = memory_descriptor.next_descriptor_ptr();
		RHI_VIEW* view_ptr = rhi_swap_chain_create_view(device, *this, *next_descriptor_slot, this->get_format(), i);
		m_views.emplace_back(view_ptr, true, next_descriptor_slot);
	}

}

void RhiSwapChain::destroy_views() {
	m_views.clear();
}

RhiTextureView RhiSwapChain::get_next_render_target_view() {

	size_t id = rhi_swap_chain_get_current_buffer_id(*this);
	static_cast<RHI_SWAP_CHAIN*>(*this)->current_image_index = static_cast<uint32_t>(id);
	return RhiTextureView(static_cast<RHI_VIEW*>(m_views[id]));
}

resource_format RhiSwapChain::get_format() {
	return static_cast<RHI_SWAP_CHAIN*>(*this)->format;
}

size_t RhiSwapChain::get_width() const {
	return static_cast<RHI_SWAP_CHAIN*>(*this)->buffer_width;
}
size_t RhiSwapChain::get_height() const {
	return static_cast<RHI_SWAP_CHAIN*>(*this)->buffer_height;
}

void RhiSwapChain::blit(RhiCommandBuffer& command_buffer, RhiTexture& image) {
	
	m_views[static_cast<RHI_SWAP_CHAIN*>(*this)->current_image_index].blit(command_buffer, image);
}

void RhiSwapChain::present() {
	rhi_swap_chain_present(*this);
}

