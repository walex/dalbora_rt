#include "vk_texture_2d.hpp"
#include "vk_buffers.hpp"

//void transition_image_layout_vk(
//    VkCommandBuffer cmd,
//    VkImage image,
//    VkImageLayout old_layout,
//    VkImageLayout new_layout
//) {
//    VkImageMemoryBarrier barrier{};
//    barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
//    barrier.oldLayout = old_layout;
//    barrier.newLayout = new_layout;
//    barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
//    barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
//    barrier.image = image;
//    barrier.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
//    barrier.subresourceRange.baseMipLevel = 0;
//    barrier.subresourceRange.levelCount = 1;
//    barrier.subresourceRange.baseArrayLayer = 0;
//    barrier.subresourceRange.layerCount = 1;
//
//    VkPipelineStageFlags source_stage;
//    VkPipelineStageFlags destination_stage;
//
//    if (old_layout == VK_IMAGE_LAYOUT_UNDEFINED && new_layout == VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL) {
//        barrier.srcAccessMask = 0;
//        barrier.dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
//        source_stage = VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT;
//        destination_stage = VK_PIPELINE_STAGE_TRANSFER_BIT;
//    }
//    else if (old_layout == VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL && new_layout == VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL) {
//        barrier.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
//        barrier.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
//        source_stage = VK_PIPELINE_STAGE_TRANSFER_BIT;
//        destination_stage = VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT;
//    }
//    else {
//        source_stage = VK_PIPELINE_STAGE_NONE;
//        destination_stage = VK_PIPELINE_STAGE_NONE;
//    }
//
//    vkCmdPipelineBarrier(
//        cmd,
//        source_stage, destination_stage,
//        0,
//        0, nullptr,
//        0, nullptr,
//        1, &barrier
//    );
//}


void get_texture_format_vk(VkFormat format, uint32_t& blockWidth, uint32_t& blockHeight, uint32_t& bytesPerBlock) {
    switch (format) {
    case VK_FORMAT_R8G8B8A8_UNORM:
    case VK_FORMAT_R8G8B8A8_SRGB:
    case VK_FORMAT_B8G8R8A8_UNORM:
        blockWidth = 1; blockHeight = 1; bytesPerBlock = 4;
        break;
    case VK_FORMAT_R16G16B16A16_SFLOAT:
        blockWidth = 1; blockHeight = 1; bytesPerBlock = 8;
        break;
    case VK_FORMAT_R32G32B32A32_SFLOAT:
        blockWidth = 1; blockHeight = 1; bytesPerBlock = 16;
        break;
        // Formatos Comprimidos (BC) -> Cada bloque es de 4x4 píxeles
    case VK_FORMAT_BC1_RGBA_UNORM_BLOCK:
    case VK_FORMAT_BC1_RGBA_SRGB_BLOCK:
        blockWidth = 4; blockHeight = 4; bytesPerBlock = 8;
        break;
    case VK_FORMAT_BC3_UNORM_BLOCK:
    case VK_FORMAT_BC3_SRGB_BLOCK:
    case VK_FORMAT_BC7_UNORM_BLOCK:
    case VK_FORMAT_BC7_SRGB_BLOCK:
        blockWidth = 4; blockHeight = 4; bytesPerBlock = 16;
        break;
    default:
        // Valor por defecto seguro para formatos estándar de 4 bytes
        blockWidth = 1; blockHeight = 1; bytesPerBlock = 4;
        break;
    }
}


RHI_TEXTURE_2D* vk_texture_2d_create(const RHI_TEXTURE_2D_DESC* const desc) {

	ASSERT_PTR(desc);
	ASSERT_PTR(desc->device);

	RHI_BUFFER_2D_DESC buff_desc = {};
	buff_desc.device = desc->device;
	buff_desc.format = desc->format;
	buff_desc.width = desc->width;
	buff_desc.height = desc->height;
	buff_desc.mips = desc->mips;
	buff_desc.type = buffer_type_image_2d;
	buff_desc.resource_flags = desc->resource_flags;
	VK_TEXTURE_2D* result = static_cast<VK_TEXTURE_2D*>(vk_buffers_create_2d(&buff_desc));
	ASSERT_PTR(result);

	std::vector<RHI_TEXTURE_MIPS> mips(desc->mips);
    uint32_t block_width, block_height, bytes_perBlock;
    get_texture_format_vk(vk_resource_format_type[desc->format], block_width, block_height, bytes_perBlock);

    size_t offset_accum = 0;
    uint32_t current_width = static_cast<uint32_t>(desc->width);
    uint32_t current_height = static_cast<uint32_t>(desc->height);
    uint32_t current_depth = 1;

    for (uint32_t i = 0; i < desc->mips; i++) {
        uint32_t num_blocks_x = (current_width + block_width - 1) / block_width;
        uint32_t num_blocks_y = (current_height + block_height - 1) / block_height;

        mips[i].width = current_width;
        mips[i].height = current_height;
        mips[i].depth = current_depth;
        mips[i].format = desc->format;
        mips[i].offset = offset_accum;

        mips[i].num_rows = num_blocks_y;

        mips[i].pitch = num_blocks_x * bytes_perBlock;

        size_t layer_size = static_cast<size_t>(mips[i].pitch) * num_blocks_y;
        size_t total_mip_size = layer_size * current_depth;

        offset_accum += total_mip_size;

        current_width = std::max(1u, current_width / 2);
        current_height = std::max(1u, current_height / 2);
        current_depth = std::max(1u, current_depth / 2);
    }

	VkMemoryRequirements mem_reqs;
	vkGetImageMemoryRequirements(*static_cast<VK_DEVICE*>(desc->device), *result, &mem_reqs);

	result->width = desc->width;
	result->height = desc->height;
	result->hw_length = static_cast<size_t>(mem_reqs.size);
	result->hw_format = result->format;
	result->mip_maps = std::move(mips);
	return result;
}

void vk_texture_2d_gpu_upload(RHI_COMMAND_BUFFER* const command_buffer,
    const RHI_BUFFER* const src_buffer,
    RHI_TEXTURE_2D* const dest_buffer) {

    ASSERT_PTR(command_buffer);
    ASSERT_PTR(src_buffer);
    ASSERT_PTR(dest_buffer);

	VK_COMMAND_BUFFER* command_buffer_impl = static_cast<VK_COMMAND_BUFFER*>(command_buffer);
	const VK_BUFFER* src_buffer_impl = static_cast<const VK_BUFFER*>(src_buffer);
    VK_TEXTURE_2D* dest_buffer_impl = static_cast<VK_TEXTURE_2D*>(dest_buffer);

    //// PASO A: Transicionar de UNDEFINED a TRANSFER_DST_OPTIMAL
    //transition_image_layout_vk(
    //    *command_buffer_impl,
    //    *dest_buffer_impl,
    //    VK_IMAGE_LAYOUT_UNDEFINED,
    //    VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL
    //);

    // PASO B: Copiar del Staging Buffer a la VkImage
    VkBufferImageCopy region{};
    region.bufferOffset = 0;
    region.bufferRowLength = 0;   // 0 indica empaquetado estricto
    region.bufferImageHeight = 0;
    region.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    region.imageSubresource.mipLevel = 0;
    region.imageSubresource.baseArrayLayer = 0;
    region.imageSubresource.layerCount = 1;
    region.imageOffset = { 0, 0, 0 };
    region.imageExtent = { static_cast<uint32_t>(dest_buffer_impl->width), static_cast<uint32_t>(dest_buffer_impl->height), 1 };

    vkCmdCopyBufferToImage(
        *command_buffer_impl,
        *src_buffer_impl,
        *dest_buffer_impl,
        VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
        1,
        &region
    );

    //transition_image_layout_vk(
    //    *command_buffer_impl,
    //    *dest_buffer_impl,
    //    VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
    //    VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL
    //);
    dest_buffer_impl->mip_zero_layout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
}