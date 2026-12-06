#ifndef __rhi_render_target_hpp__
#define __rhi_render_target_hpp__

#include "rhi_texture.hpp"
#include "rhi_view.hpp"
#include "rhi_memory_table.hpp"
class RhiDevice;
class RhiMemoryDescriptors;
class RhiRenderTarget
    : public RhiTexture
    , public ICreateRhiObject<const RhiDevice&, const resource_format,
                            const size_t, const size_t> {

public:
    RhiRenderTarget(RHI_TEXTURE_2D* handle = nullptr);
	virtual ~RhiRenderTarget() = default;
    void create(const RhiDevice& device, const resource_format format,
        const size_t width, const size_t height);
    RhiTextureView new_view(const RhiDevice& device, const RhiMemoryDescriptorSlot* memory_descriptor_slot);
private:
    virtual RhiTextureView new_read_only_view(const RhiDevice& device, const RhiMemoryDescriptorSlot* memory_descriptor_slot) override;
    virtual RhiTextureView new_rw_view(const RhiDevice& device, const RhiMemoryDescriptorSlot* memory_descriptor_slot) override  ;
};

#endif // __rhi_render_target_hpp__
