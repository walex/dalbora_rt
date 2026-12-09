#include "rhi_texture.hpp"
#include "rhi.hpp"

RhiTexture::RhiTexture(RHI_TEXTURE_2D* handle) : RhiImpl<RHI_TEXTURE_2D>(handle) {}

void RhiTexture::create(const RhiDevice& device, const resource_format format,
    const size_t width, const size_t height,
    const bool is_cube_map, const size_t depth,
    const size_t dimension, const size_t mip_count,
    const bool sampling_enable) {

    RHI_TEXTURE_2D_DESC desc;
    desc.device = device;
    desc.memory_type = buffer_memory_type_gpu;
    desc.type = buffer_type_image_2d;
    desc.format = format;
    desc.width = width;
    desc.height = height;
    desc.is_cube_map = is_cube_map;
    desc.depth = depth;
    desc.dims = dimension;
    desc.mips = mip_count;
    if (sampling_enable)
        desc.resource_flags = resource_flags_texture_sampling;
    this->set_handle(rhi_texture_2d_create(&desc));
}

RhiTextureView RhiTexture::new_view(const RhiDevice& device, const RhiMemoryDescriptorSlot* memory_descriptor_slot) {
    return RhiTexture::new_read_only_view(device, memory_descriptor_slot);
}

RhiTextureView RhiTexture::new_read_only_view(const RhiDevice& device, const RhiMemoryDescriptorSlot* memory_descriptor_slot) {

    RhiTextureView view;
    RhiBufferWrapper buffer(dynamic_cast<RHI_BUFFER*>(static_cast<RHI_TEXTURE_2D*>(*this)));
    view.create(device, buffer, memory_descriptor_slot,
        shader_view_type_read_only_texture_buffer, static_cast<RHI_TEXTURE_2D*>(*this)->hw_format,
        static_cast<RHI_TEXTURE_2D*>(*this)->mip_maps.size());
    return view;
}

RhiTextureView RhiTexture::new_rw_view(const RhiDevice& device, const RhiMemoryDescriptorSlot* memory_descriptor_slot) {
    RhiTextureView view;
    RhiBufferWrapper buffer(dynamic_cast<RHI_BUFFER*>(static_cast<RHI_TEXTURE_2D*>(*this)));
    view.create(device, buffer, memory_descriptor_slot,
        shader_view_type_rw_texture_buffer, static_cast<RHI_TEXTURE_2D*>(*this)->hw_format,
        static_cast<RHI_TEXTURE_2D*>(*this)->mip_maps.size());
    return view;
}

size_t RhiTexture::get_hw_length() {
    return static_cast<RHI_TEXTURE_2D*>(*this)->hw_length;
}

const std::vector<RHI_TEXTURE_MIPS>& RhiTexture::get_mips() const {

    return static_cast<RHI_TEXTURE_2D*>(*this)->mip_maps; ;
}

void RhiTexture::upload(RhiCommandBuffer& command_buffer, RhiSharedBufferUpload& buffer) {
    rhi_texture_2d_gpu_upload(command_buffer, buffer, *this);
}