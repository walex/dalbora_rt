#include "rhi_shared_buffer.hpp"
#include "rhi.hpp"

RhiSharedBuffer::RhiSharedBuffer(buffer_memory_type type, RHI_BUFFER* handle)
	: RhiBuffer(type, handle) {
	// TODO:
	// review buffer_memory_type enum
	//  explicit actual state  D3D12_HEAP_TYPE_UPLOAD
	//  implement buffer_access_flags_read with D3D12_HEAP_TYPE_READBACK
	// implement buffer_access_flags_rw with D3D12_HEAP_TYPE_CUSTOM
}

resource_format RhiSharedBuffer::get_format() { return static_cast<RHI_BUFFER*>(*this)->format; }

void RhiSharedBuffer::create(const RhiDevice& device, const size_t length, 
	const size_t stride, const resource_format format,
	resource_flags resource_flags, RhiGPUMemoryPool* const pool) {

	RHI_BUFFER_DESC desc;
	desc.device = device;
	desc.length = length;
	desc.memory_type = buffer_memory_type_cpu_to_gpu;
	desc.type = buffer_type_linear;
	desc.format = format;
	desc.stride = stride;
	desc.mips = 1;
	desc.resource_flags = resource_flags;
	//desc.memory_pool = pool;
	this->set_handle(rhi_buffers_create_linear(&desc));
}

RhiSharedBufferMap RhiSharedBuffer::map(const size_t offset, const size_t length) {

	return RhiSharedBufferMap(
		*this,
		offset,
		length);
}

RhiSharedBufferUpload::RhiSharedBufferUpload(RHI_BUFFER* handle)
	: RhiSharedBuffer(buffer_memory_type_cpu_to_gpu, handle) {
}

RhiSharedBufferReadback::RhiSharedBufferReadback(RHI_BUFFER* handle)
	: RhiSharedBuffer(buffer_memory_type_gpu_to_cpu, handle) {
}

//void RhiSharedBufferGPU::create(const RhiDevice& device, const size_t length, 
//	const size_t stride, const resource_format format,
//	const resource_flags resource_flags) {
//	RHI_BUFFER_DESC desc;
//	desc.device = device;
//	desc.length = length;
//	desc.memory_type = buffer_memory_type_gpu_upload;
//	desc.type = buffer_type_raw;
//	desc.format = format;
//	desc.stride = stride;
//	desc.mips = 1;
//	desc.resource_flags = resource_flags;
//	this->set_handle(rhi_buffers_create_raw(&desc));
//}