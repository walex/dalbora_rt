#include "rhi_buffer.hpp"
#include "rhi.hpp"

RhiBuffer::RhiBuffer(RHI_BUFFER* handle) 
	: RhiImpl<RHI_BUFFER>(handle) {

	if(handle)
		this->m_buffer_memory_type = handle->memory_type;
}

RhiBuffer::RhiBuffer(buffer_memory_type type, RHI_BUFFER* handle)
	: RhiImpl<RHI_BUFFER>(handle)
	, m_buffer_memory_type(type) {
}

RhiView RhiBuffer::new_view(const RhiDevice& device, const shader_view_type shader_type,
	const RhiMemoryDescriptorSlot* memory_descriptor_slot) {

	RhiView view;
	view.create(device, *this, memory_descriptor_slot, shader_type, this->get_format());
	return view;
}