#include "rhi_texture_view.hpp"
#include "rhi.hpp"

RhiTextureView::RhiTextureView(RHI_VIEW* handle, const bool ownership,
	RhiMemoryDescriptorSlot* memory_descriptor_slot) 
	: RhiView(handle, ownership, memory_descriptor_slot) {

	if (handle != nullptr) {

		if (handle->buffer != nullptr) {
			m_texture = std::make_unique<RhiTexture>(dynamic_cast<RHI_TEXTURE_2D*>(static_cast<RHI_BUFFER*>(handle->buffer.get())));
		}
	}
}

void RhiTextureView::create(const RhiDevice& device, const RhiBuffer& buffer,
	const RhiMemoryDescriptorSlot* memory_descriptor_slot, const shader_view_type type,
	const resource_format format, const size_t mip_maps_count) {
	
	RhiView::create(device, buffer, memory_descriptor_slot, type, format, mip_maps_count);
	m_texture = std::make_unique<RhiTexture>(dynamic_cast<RHI_TEXTURE_2D*>(static_cast<RHI_BUFFER*>(buffer)));
}

void RhiTextureView::blit(RhiCommandBuffer& command_buffer, RhiTexture& image) {

	rhi_command_buffer_copy_texture(command_buffer, dynamic_cast<RHI_TEXTURE_2D*>(static_cast<const RHI_VIEW*>(*this)->buffer.get()), image);
}

