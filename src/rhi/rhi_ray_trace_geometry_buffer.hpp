#ifndef __rhi_ray_trace_geometry_buffer_hpp__
#define __rhi_ray_trace_geometry_buffer_hpp__

#include "rhi_buffer.hpp"

class RhiDevice;
class RhiView;
class RhiCommandBuffer;
class RhiGPUBuffer;
class RhiRayTraceGeometryBuffer;
class RhiMemoryDescriptorSlot;
class RhiRayTraceGeometrydBufferInstances
	: public RhiBuffer {
public:
	IMPLEMENT_MOVABLE_CLASS(RhiRayTraceGeometrydBufferInstances);

	RhiRayTraceGeometrydBufferInstances(RHI_BUFFER* buffer = nullptr);
	void create(const RhiDevice& device, const RhiCommandBuffer& command_buffer,
		const RhiRayTraceGeometryBuffer& geometry_buffer,
		const std::vector<float*>& instance_transforms);
	void create(const RhiDevice& device, const RhiCommandBuffer& command_buffer,
		const std::vector<RhiRayTraceGeometryBuffer>& geometry_buffer,
		const std::vector<std::vector<const float*>>& instance_transforms);
	void update(const RhiDevice& device, const RhiCommandBuffer& command_buffer,
		RhiRayTraceGeometryBuffer& geometry_buffer, const std::vector<float*>& instance_transforms);
	RhiView new_view(const RhiDevice& device, const RhiMemoryDescriptorSlot* memory_descriptor_slot);
private:
	void create(const RhiDevice& UNUSED_PARAM(device), const size_t UNUSED_PARAM(length),
		const size_t UNUSED_PARAM(stride), const resource_format UNUSED_PARAM(format),
		const resource_flags UNUSED_PARAM(resource_flags)) override {}
};

class RhiRayTraceGeometryBuffer 

	: public RhiImpl<RHI_RT_BVH>
	, public ICreateRhiObject<const RhiDevice&, const RhiCommandBuffer&,
	const RhiGPUBuffer&, const RhiGPUBuffer*> {

public:
	IMPLEMENT_MOVABLE_CLASS(RhiRayTraceGeometryBuffer);
	RhiRayTraceGeometryBuffer(RHI_RT_BVH* handle = nullptr);
	virtual ~RhiRayTraceGeometryBuffer() = default;
	void create(const RhiDevice& device, const RhiCommandBuffer& command_buffer,
		const RhiGPUBuffer& vertex_buffer, const RhiGPUBuffer* index_buffer = nullptr);
	void create(const RhiDevice& device, const RhiCommandBuffer& command_buffer,
		const std::vector<RHI_BUFFER*>& vertex_buffers, const std::vector<RHI_BUFFER*>& index_buffers);
	void create(const RhiDevice& device, const RhiCommandBuffer& command_buffer,
		const RhiGPUBuffer& vertex_buffer, const size_t vertices_offset, const size_t vertices_length,
		const RhiGPUBuffer* index_buffer, const size_t indices_offset, const size_t indices_length);
private:
	RhiRayTraceGeometrydBufferInstances m_instances;
};
#endif // __rhi_ray_trace_geometry_buffer_hpp__