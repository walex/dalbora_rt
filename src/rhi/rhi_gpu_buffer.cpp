#include "rhi_gpu_buffer.hpp"
#include "rhi_shared_buffer.hpp"
#include "rhi.hpp"

RhiGPUBuffer::RhiGPUBuffer(buffer_memory_type type, RHI_BUFFER* handle)
	: RhiBuffer(type, handle) {

	// TODO: 
	// review buffer_memory_type enum
	// explicit actual state  D3D12_HEAP_TYPE_DEFAULT
	// Implement buffer_access_flags_rw with D3D12_HEAP_TYPE_DEFAULT + ALLOW_UNORDERED_ACCESS
}

void RhiGPUBuffer::create(const RhiDevice& device, const size_t length,
	const size_t stride, const resource_format format,
	const resource_flags resource_flags, buffer_usage usage,
	RhiGPUMemoryPool* const pool) {

	RHI_BUFFER_DESC desc;
	desc.device = device;
	desc.length = length;
	desc.memory_type = m_buffer_memory_type;
	desc.usage = usage;
	desc.format = format;
	desc.mips = 1;
	desc.stride = stride;
	desc.resource_flags = resource_flags;
	//desc.memory_pool = pool;
	this->set_handle(rhi_buffers_create_raw(&desc));
}

RhiGPUBufferDevice::RhiGPUBufferDevice(RHI_BUFFER* handle)
	: RhiGPUBuffer(buffer_memory_type_gpu, handle) {
}

void RhiGPUBufferDevice::upload(const RhiCommandBuffer& command_buffer, const RhiSharedBufferUpload& sb,
	const size_t offset_src, const size_t offset_dest, const size_t length) {

	rhi_buffers_gpu_upload_region(command_buffer, sb, *this, offset_src, offset_dest, length);
}

void RhiGPUBufferDevice::upload(const RhiCommandBuffer& command_buffer, const RhiSharedBufferUpload& sb) {

	rhi_buffers_gpu_upload(command_buffer, sb, *this);
}

RhiGPUBufferDeviceCPUWrite::RhiGPUBufferDeviceCPUWrite(RHI_BUFFER* handle)
	: RhiGPUBufferDevice(handle) {

	this->m_buffer_memory_type = buffer_memory_type_gpu_upload;
}


void RhiGPUBufferDeviceCPUWrite::upload(const uint8_t* buffer,
	const size_t offset, const size_t length) {

	this->upload(buffer, 0, offset, length);
}

void RhiGPUBufferDeviceCPUWrite::upload(const uint8_t* buffer,
	const size_t ofsset_src, const size_t offset_dest,
	const size_t length) {

	RhiSharedBufferMap map(*this, offset_dest, length);
	map.copy(buffer + ofsset_src);
}


