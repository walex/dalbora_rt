#ifndef __rhi_buffer_hpp__
#define __rhi_buffer_hpp__

#include "rhi_impl.hpp"
#include "rhi_view.hpp"

class RhiDevice;
class RhiMemoryDescriptors;
class RhiMemoryDescriptorSlot;
class RhiBuffer: public RhiImpl<RHI_BUFFER> {

public:
	IMPLEMENT_MOVABLE_CLASS(RhiBuffer);

	virtual ~RhiBuffer() = default;
	resource_format get_format() const  { return static_cast<RHI_BUFFER*>(*this)->format; }
	buffer_usage get_usage() const { return static_cast<RHI_BUFFER*>(*this)->usage; }
	size_t get_length() const { return static_cast<RHI_BUFFER*>(*this)->length; }
	size_t get_stride() const  { return static_cast<RHI_BUFFER*>(*this)->stride; }
	virtual RhiView new_view(const RhiDevice& device, const shader_view_type shader_type,
		const RhiMemoryDescriptorSlot* descriptor_table);
protected:
	RhiBuffer(buffer_memory_type type, RHI_BUFFER* handle);
	RhiBuffer(RHI_BUFFER* handle);
	buffer_memory_type m_buffer_memory_type;
};

class RhiBufferWrapper : public RhiBuffer {
public:
	RhiBufferWrapper(RHI_BUFFER* handle)
		: RhiBuffer(handle) {
	}
};
#endif // __rhi_buffer_hpp__