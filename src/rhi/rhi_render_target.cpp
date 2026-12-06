#include "rhi_render_target.hpp"
#include "rhi.hpp"

RhiRenderTarget::RhiRenderTarget(RHI_TEXTURE_2D* handle) : RhiTexture(handle) {}

void RhiRenderTarget::create(const RhiDevice& device, const resource_format format,
    const size_t width, const size_t height) {

    RHI_TEXTURE_2D_DESC desc;
    desc.device = device;
    desc.memory_type = buffer_memory_type_gpu_read_only;
    desc.type = buffer_type_image_2d;
    desc.width = width;
    desc.height = height;
    desc.format = format;
    desc.mips = 1;
    desc.resource_flags = resource_flags_shader_read_write | resource_flags_render_target;    
    this->set_handle(rhi_texture_2d_create(&desc));
}

RhiTextureView RhiRenderTarget::new_view(const RhiDevice& device, const RhiMemoryDescriptorSlot* memory_descriptor_slot) {
    return RhiTexture::new_rw_view(device, memory_descriptor_slot);
}

RhiTextureView RhiRenderTarget::new_read_only_view(const RhiDevice& device, const RhiMemoryDescriptorSlot* memory_descriptor_slot) {
	throw std::runtime_error("RhiRenderTarget::new_read_only_view is not implemented yet.");
}

RhiTextureView RhiRenderTarget::new_rw_view(const RhiDevice& device, const RhiMemoryDescriptorSlot* memory_descriptor_slot) {
	throw std::runtime_error("RhiRenderTarget::new_rw_view is not implemented yet.");   
}
