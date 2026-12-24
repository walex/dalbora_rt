#ifndef __rhi_ray_trace_geometry_buffer_hpp__
#define __rhi_ray_trace_geometry_buffer_hpp__

#include "rhi_buffer.hpp"

class RhiDevice;
class RhiView;
class RhiCommandBuffer;
class RhiGPUBuffer;
class RhiBLASBuffer;
class RhiMemoryDescriptorSlot;
class RhiTLASBuffer
	: public RhiBuffer {
public:
	IMPLEMENT_MOVABLE_CLASS(RhiTLASBuffer);

	RhiTLASBuffer(RHI_BUFFER* buffer = nullptr);
	void create(const RhiDevice& device, const RhiCommandBuffer& command_buffer,
		const RhiBLASBuffer& geometry_buffer,
		const std::vector<float*>& instance_transforms);
	void create(const RhiDevice& device, const RhiCommandBuffer& command_buffer,
		const std::vector<RhiBLASBuffer>& geometry_buffer,
		const std::vector<std::vector<const float*>>& instance_transforms);
	void update(const RhiDevice& device, const RhiCommandBuffer& command_buffer,
		RhiBLASBuffer& geometry_buffer, const std::vector<float*>& instance_transforms);
	RhiView new_view(const RhiDevice& device, const RhiMemoryDescriptorSlot* memory_descriptor_slot);
};

class RhiBLASBuffer 

	: public RhiImpl<RHI_RT_BVH>
	, public ICreateRhiObject<const RhiDevice&, const RhiCommandBuffer&,
	const RhiGPUBuffer&, const RhiGPUBuffer*> {

public:
	IMPLEMENT_MOVABLE_CLASS(RhiBLASBuffer);
	RhiBLASBuffer(RHI_RT_BVH* handle = nullptr);
	virtual ~RhiBLASBuffer() = default;
	void create(const RhiDevice& device, const RhiCommandBuffer& command_buffer,
		const RhiGPUBuffer& vertex_buffer, const RhiGPUBuffer* index_buffer = nullptr);
	void create(const RhiDevice& device, const RhiCommandBuffer& command_buffer,
		const std::vector<RHI_BUFFER*>& vertex_buffers, const std::vector<RHI_BUFFER*>& index_buffers);
	void create(const RhiDevice& device, const RhiCommandBuffer& command_buffer,
		const RhiGPUBuffer& vertex_buffer, const size_t vertices_offset, const size_t vertices_length,
		const RhiGPUBuffer* index_buffer, const size_t indices_offset, const size_t indices_length);
};
#endif // __rhi_ray_trace_geometry_buffer_hpp__