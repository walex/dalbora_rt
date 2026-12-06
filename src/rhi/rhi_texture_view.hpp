#ifndef __rhi_texture_view_hpp__
#define __rhi_texture_view_hpp__

#include "rhi_view.hpp"

class RhiDevice;
class RhiBuffer;
class RhiMemoryDescriptorSlot;
class RhiCommandBuffer;
class RhiTextureView
	: public RhiView {

public:
	RhiTextureView(RHI_VIEW* handle = nullptr, const bool ownership = false,
		RhiMemoryDescriptorSlot* memory_descriptor_slot = nullptr);
	IMPLEMENT_MOVABLE_CLASS(RhiTextureView);
	void create(const RhiDevice& device, const RhiBuffer& buffer,
		const RhiMemoryDescriptorSlot* memory_descriptor_slot, const shader_view_type type,
		const resource_format format, const size_t mip_maps_count);
	void blit(RhiCommandBuffer& command_buffer, RhiTexture& image);
	operator RhiTexture& () { return *m_texture; }
private:
	std::unique_ptr<RhiTexture> m_texture;
};

#endif // __rhi_render_target_view_hpp__
