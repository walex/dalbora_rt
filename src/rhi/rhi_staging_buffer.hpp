#ifndef __rhi_staging_buffer_hpp__
#define __rhi_staging_buffer_hpp__

#include "rhi_buffer.hpp"
#include "rhi_staging_buffer_map.hpp"
#include "rhi_view.hpp"

class RhiDevice;
class RhiView;
class RhiMemoryDescriptors;
class RhiGPUMemoryPool;
class RhiStagingBuffer
	: public RhiBuffer
	, public ICreateRhiObject<const RhiDevice&, const size_t,
	const size_t, const resource_format, const resource_flags, RhiGPUMemoryPool* const> {

public:
	IMPLEMENT_MOVABLE_CLASS(RhiStagingBuffer);

	virtual ~RhiStagingBuffer() = default;
	resource_format get_format();
	void create(const RhiDevice& device, const size_t length,
		const size_t stride = 0, const resource_format format = resource_format_none,
		const resource_flags resource_flags = resource_flags_none, RhiGPUMemoryPool* const pool = nullptr);
	RhiStagingBufferMap map(const size_t offset, const size_t length);
protected:
	RhiStagingBuffer(buffer_memory_type type, RHI_BUFFER* handle);
};

class RhiStagingBufferUpload : public RhiStagingBuffer {
public:
	RhiStagingBufferUpload(RHI_BUFFER* handle = nullptr);
};

class RhiStagingBufferDownload : public RhiStagingBuffer {
public:
	RhiStagingBufferDownload(RHI_BUFFER* handle = nullptr);
};

#endif // __rhi_staging_buffer_hpp__
