#ifndef __rhi_gpu_buffer_hpp__
#define __rhi_gpu_buffer_hpp__

#include "rhi_buffer.hpp"
#include "rhi_staging_buffer_map.hpp"
#include "rhi_view.hpp"

class RhiDevice;
class RhiStagingBufferUpload;
class RhiCommandBuffer;
class RhiMemoryDescriptors;
class RhiGPUMemoryPool;
class RhiGPUBuffer
	: public RhiBuffer
	, public ICreateRhiObject<const RhiDevice&, const size_t,
	const size_t, const resource_format, const resource_flags, 
	const buffer_type, RhiGPUMemoryPool* const>{
public:
	IMPLEMENT_MOVABLE_CLASS(RhiGPUBuffer);

	virtual ~RhiGPUBuffer() = default;

	virtual void create(const RhiDevice& device, const size_t length,
		const size_t stride, const resource_format format,
		const resource_flags resource_flags = resource_flags_none, const buffer_type type = buffer_type_linear,
		RhiGPUMemoryPool* const pool = nullptr);

	virtual void upload(const RhiCommandBuffer& command_buffer, const RhiStagingBufferUpload& sb) = 0;
	virtual void upload(const RhiCommandBuffer& command_buffer, const RhiStagingBufferUpload& sb,
		const size_t ofsset_src, const size_t offset_dest, const size_t length) = 0;
protected:
	RhiGPUBuffer(buffer_memory_type type, RHI_BUFFER* handle);

};

class RhiGPUBufferDevice : public RhiGPUBuffer {
public:
	RhiGPUBufferDevice(RHI_BUFFER* handle = nullptr);
	void upload(const RhiCommandBuffer& command_buffer, const RhiStagingBufferUpload& sb);
	void upload(const RhiCommandBuffer& command_buffer, const RhiStagingBufferUpload& sb,
		const size_t ofsset_src, const size_t offset_dest, const size_t length);
};

class RhiGPUBufferDeviceShared : public RhiGPUBufferDevice {
public:
	using RhiGPUBufferDevice::upload;
	RhiGPUBufferDeviceShared(RHI_BUFFER* handle = nullptr);
	void upload(const uint8_t* buffer, 
		const size_t offset, const size_t length);
	void upload(const uint8_t* buffer,
		const size_t ofsset_src, const size_t offset_dest, 
		const size_t length);
};

#endif // __rhi_gpu_buffer_hpp__
