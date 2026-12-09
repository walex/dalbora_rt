#ifndef __rhi_buffer_hpp__
#define __rhi_buffer_hpp__

#include "rhi_impl.hpp"
#include "rhi_view.hpp"

class RhiDevice;
class RhiMemoryDescriptors;
class RhiMemoryDescriptorSlot;
class RhiBuffer: public ICreateRhiObject<const RhiDevice&, const size_t,
	const size_t, const resource_format, const resource_flags>
	, public RhiImpl<RHI_BUFFER> {

public:
	IMPLEMENT_MOVABLE_CLASS(RhiBuffer);

	virtual ~RhiBuffer() = default;
	virtual void create(const RhiDevice& UNUSED_PARAM(device), const size_t UNUSED_PARAM(length),
		const size_t UNUSED_PARAM(stride), const resource_format UNUSED_PARAM(format), 
		const resource_flags UNUSED_PARAM(resource_flags)) {}
	resource_format get_format() const  { return static_cast<RHI_BUFFER*>(*this)->format; }
	buffer_type get_type() const { return static_cast<RHI_BUFFER*>(*this)->type; }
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