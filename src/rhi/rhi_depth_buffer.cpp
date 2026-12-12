#include "rhi_depth_buffer.hpp"
#include "rhi.hpp"

RhiDepthBuffer::RhiDepthBuffer(RHI_BUFFER* handle)
	: RhiGPUBufferDevice(handle) {}

void RhiDepthBuffer::create(const RhiDevice& device, const size_t width, 
	const size_t height, resource_format format, const resource_flags flags,
	RhiGPUMemoryPool* const pool) {

	RHI_TEXTURE_2D_DESC desc;
	desc.device = device;
	desc.width = width;
	desc.height = height;
	desc.format = format;
	desc.usage = buffer_usage_depth_stencil;
	desc.resource_flags = flags;
	this->set_handle(rhi_buffers_create_depth(&desc));
}

void RhiDepthBuffer::create(const RhiDevice& device, const size_t width,
	const size_t height, resource_format format, const resource_flags flags,
	buffer_usage usage, RhiGPUMemoryPool* const pool) {
}

void RhiDepthBuffer::upload(const RhiCommandBuffer& command_buffer, const RhiSharedBufferUpload& sb) {

	//rhi_buffers_gpu_upload(command_buffer, sb, *this);
}

RhiTextureView RhiDepthBuffer::new_view(const RhiDevice& device, const RhiMemoryDescriptorSlot* descriptor_slot) {
	
	RhiTextureView view;
	view.create(device, *this, 
		descriptor_slot, shader_view_type_depth_stencil_target,
		this->get_format(), 0);
	return view;
}

RhiView RhiDepthBuffer::new_view(const RhiDevice& device, const shader_view_type shader_type,
	const RhiMemoryDescriptorSlot* descriptor_table) {
	
	throw std::runtime_error("RhiDepthBuffer::new_view is not a valid implementation");
}