#ifndef __rhi_depth_buffer_hpp__
#define __rhi_depth_buffer_hpp__

#include "rhi_gpu_buffer.hpp"
#include "rhi_texture_view.hpp"

class RhiMemoryDescriptorSlot;
class RhiDepthBuffer : public RhiGPUBufferDevice {
		
public:
	RhiDepthBuffer(RHI_BUFFER* handle = nullptr);
	virtual ~RhiDepthBuffer() = default;
	void create(const RhiDevice& device, const size_t width, 
		const size_t height, const resource_format format,
		const resource_flags flags = resource_flags_none, RhiGPUMemoryPool* const pool = nullptr);
	void upload(const RhiCommandBuffer& command_buffer, const RhiSharedBufferUpload& sb) override;
	RhiTextureView new_view(const RhiDevice& device, const RhiMemoryDescriptorSlot* descriptor_slot);
private:
	RhiView new_view(const RhiDevice& device, const shader_view_type shader_type,
		const RhiMemoryDescriptorSlot* descriptor_table) override;
	void create(const RhiDevice& device, const size_t width,
		const size_t height, const resource_format format,
		const resource_flags flags, buffer_usage usage,
		RhiGPUMemoryPool* const pool = nullptr) override;
};

#endif // __rhi_depth_buffer_hpp__
