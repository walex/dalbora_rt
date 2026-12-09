#ifndef __rhi_shared_buffer_hpp__
#define __rhi_shared_buffer_hpp__

#include "rhi_buffer.hpp"
#include "rhi_shared_buffer_map.hpp"
#include "rhi_view.hpp"

class RhiDevice;
class RhiView;
class RhiMemoryDescriptors;
class RhiGPUMemoryPool;
class RhiSharedBuffer
	: public RhiBuffer
	, public ICreateRhiObject<const RhiDevice&, const size_t,
	const size_t, const resource_format, const resource_flags, RhiGPUMemoryPool* const> {

public:
	IMPLEMENT_MOVABLE_CLASS(RhiSharedBuffer);

	virtual ~RhiSharedBuffer() = default;
	resource_format get_format();
	void create(const RhiDevice& device, const size_t length,
		const size_t stride = 0, const resource_format format = resource_format_none,
		const resource_flags resource_flags = resource_flags_none, RhiGPUMemoryPool* const pool = nullptr);
	RhiSharedBufferMap map(const size_t offset, const size_t length);
protected:
	RhiSharedBuffer(buffer_memory_type type, RHI_BUFFER* handle);
};

class RhiSharedBufferUpload : public RhiSharedBuffer {
public:
	RhiSharedBufferUpload(RHI_BUFFER* handle = nullptr);
};

class RhiSharedBufferReadback : public RhiSharedBuffer {
public:
	RhiSharedBufferReadback(RHI_BUFFER* handle = nullptr);
};

#endif // __rhi_shared_buffer_hpp__
