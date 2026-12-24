#include "rhi_view.hpp"
#include "rhi.hpp"

RhiView::RhiView(RHI_VIEW* handle, const bool ownership,
	RhiMemoryDescriptorSlot* memory_descriptor_slot) 
	: RhiImpl<RHI_VIEW>(handle, ownership) {

	if (handle != nullptr) {
		
		if (ownership == true && memory_descriptor_slot != nullptr) {

			ASSERT_PTR(memory_descriptor_slot);
			m_memory_descriptor.reset(memory_descriptor_slot);
		}

	}
}

void RhiView::create(const RhiDevice& device, const RhiBuffer& buffer,
	const RhiMemoryDescriptorSlot* memory_descriptor_slot, const shader_view_type type,
	const resource_format format, const size_t mip_maps_count) {
	
	RHI_VIEW_DESC desc;
	desc.device = device;
	desc.buffer = buffer;
	desc.type = type;
	desc.format = format;
	desc.mip_maps_count = mip_maps_count;
	desc.memory_descriptor_slot = *memory_descriptor_slot;
	this->set_handle(rhi_buffers_create_view(&desc));
	m_memory_descriptor.reset(memory_descriptor_slot);
}