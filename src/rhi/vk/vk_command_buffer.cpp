#include "vk_command_buffer.hpp"

RHI_COMMAND_BUFFER* vk_command_buffer_create(const RHI_COMMAND_BUFFER_DESC* const desc) {

    ASSERT_PTR(desc);
    ASSERT_PTR(desc->device);
    ASSERT_PTR(desc->command_queue);
    ASSERT_PTR(desc->command_allocator);
    
	VK_DEVICE* device_impl = static_cast<VK_DEVICE*>(desc->device);
    VkCommandPool commnad_pool = *static_cast<VK_COMMAND_ALLOCATOR*>(desc->command_allocator);
    VkCommandBuffer commandBuffer;

    VkCommandBufferAllocateInfo allocInfo{};
    allocInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    allocInfo.commandPool = commnad_pool;
    allocInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    allocInfo.commandBufferCount = 1;

    if (vkAllocateCommandBuffers(*device_impl, &allocInfo, &commandBuffer) != VK_SUCCESS) {
        throw std::runtime_error("¡Error al asignar el Command Buffer!");
    }
	VK_COMMAND_BUFFER* result = new VK_COMMAND_BUFFER();
	result->set_handle(commandBuffer);
	result->command_pool = commnad_pool;
    result->parent_device = device_impl;
	result->command_allocator = desc->command_allocator;
    result->command_queue_type = desc->command_queue->type;
	return result;
}

void vk_command_buffer_draw_triangle_list(RHI_COMMAND_BUFFER* const command_buffer, RHI_BUFFER* const vb,
	RHI_BUFFER* const ib) {

    ASSERT_PTR(command_buffer);
    ASSERT_PTR(vb);

    VK_COMMAND_BUFFER* vk_command_buffer = static_cast<VK_COMMAND_BUFFER*>(command_buffer);

    // 2. Vincular el Vertex Buffer
    VkBuffer vertexBuffers[] = { *static_cast<VK_BUFFER*>(vb) };
    VkDeviceSize offsets[] = { 0 };
    vkCmdBindVertexBuffers(*vk_command_buffer, 0, 1, vertexBuffers, offsets);

    static constexpr VkIndexType index_type[] {
        VK_INDEX_TYPE_UINT8,
        VK_INDEX_TYPE_UINT16,
        VK_INDEX_TYPE_UINT32
    };
   
    if (ib != nullptr) {
        uint32_t idx = static_cast<uint32_t>(ib->stride * 0.5f);
        ASSERT_EXPR(idx >=0 && idx < 3);
        vkCmdBindIndexBuffer(*vk_command_buffer, *static_cast<VK_BUFFER*>(ib), 0, index_type[idx]);
        vkCmdDrawIndexed(*vk_command_buffer, static_cast<uint32_t>(ib->length / ib->stride), 1, 0, 0, 0);
    }
    else {
		vkCmdDraw(*vk_command_buffer, static_cast<uint32_t>(vb->length / vb->stride), 1, 0, 0);
    }


    
}

void vk_command_buffer_ray_trace(RHI_COMMAND_BUFFER* const command_buffer, RHI_TEXTURE* const render_target,
	const RHI_SBT_TABLE* const sbt) {

    ASSERT_PTR(command_buffer);
    ASSERT_PTR(render_target);
    ASSERT_PTR(sbt);

    VK_COMMAND_BUFFER* command_buffer_impl = static_cast<VK_COMMAND_BUFFER*>(command_buffer);
    VK_TEXTURE* render_target_impl = static_cast<VK_TEXTURE*>(render_target);
    const VK_SBT_TABLE* sbt_impl = static_cast<const VK_SBT_TABLE*>(sbt);
    ASSERT_PTR(command_buffer_impl->parent_device);
    ASSERT_EXPR(command_buffer_impl->handle != VK_NULL_HANDLE);
    ASSERT_EXPR(render_target_impl->handle != VK_NULL_HANDLE);
    ASSERT_EXPR(sbt_impl->handle != VK_NULL_HANDLE);
    ASSERT_EXPR(sbt->record_size > 0 && sbt->ray_gen_size >= sbt->record_size);
    ASSERT_EXPR(render_target->width > 0 && render_target->width <= UINT32_MAX);
    ASSERT_EXPR(render_target->height > 0 && render_target->height <= UINT32_MAX);

    VkBufferDeviceAddressInfo address_info{};
    address_info.sType = VK_STRUCTURE_TYPE_BUFFER_DEVICE_ADDRESS_INFO;
    address_info.buffer = *sbt_impl;
    const VkDeviceAddress table_address = vkGetBufferDeviceAddress(*command_buffer_impl->parent_device, &address_info);
    ASSERT_EXPR(table_address != 0);

    VkStridedDeviceAddressRegionKHR ray_gen{};
    ray_gen.deviceAddress = table_address + sbt->ray_gen_offset;
    ray_gen.stride = sbt->record_size;
    ray_gen.size = sbt->record_size;
    VkStridedDeviceAddressRegionKHR miss{};
    if (sbt->miss_size > 0) {
        miss.deviceAddress = table_address + sbt->miss_offset;
        miss.stride = sbt->record_size;
        miss.size = sbt->miss_size;
    }
    VkStridedDeviceAddressRegionKHR hit_group{};
    if (sbt->hit_group_size > 0) {
        hit_group.deviceAddress = table_address + sbt->hit_group_offset;
        hit_group.stride = sbt->record_size;
        hit_group.size = sbt->hit_group_size;
    }
    VkStridedDeviceAddressRegionKHR callable{};
    vkCmdTraceRaysKHR(*command_buffer_impl, &ray_gen, &miss, &hit_group, &callable,
        static_cast<uint32_t>(render_target->width), static_cast<uint32_t>(render_target->height), 1);
}	

void vk_command_buffer_copy_texture(RHI_COMMAND_BUFFER* const command_buffer, RHI_TEXTURE* const dest_texture,
	const RHI_TEXTURE* const src_texture) {
    ASSERT_PTR(command_buffer);
    ASSERT_PTR(dest_texture);
    ASSERT_PTR(src_texture);
    ASSERT_EXPR(dest_texture != src_texture);
    ASSERT_EXPR(dest_texture->width == src_texture->width && dest_texture->height == src_texture->height);
    ASSERT_EXPR(dest_texture->width > 0 && dest_texture->width <= UINT32_MAX);
    ASSERT_EXPR(dest_texture->height > 0 && dest_texture->height <= UINT32_MAX);
    ASSERT_EXPR(!src_texture->mip_maps.empty() && src_texture->mip_maps.size() == dest_texture->mip_maps.size());
    ASSERT_EXPR(src_texture->mip_maps.size() <= UINT32_MAX / 2);

    VK_COMMAND_BUFFER* command_buffer_impl = static_cast<VK_COMMAND_BUFFER*>(command_buffer);
    auto* src_image = dynamic_cast<VK_NON_DISPATCHABLE_HANDLE<VkImage>*>(const_cast<RHI_TEXTURE*>(src_texture));
    auto* dest_image = dynamic_cast<VK_NON_DISPATCHABLE_HANDLE<VkImage>*>(dest_texture);
    ASSERT_PTR(src_image);
    ASSERT_PTR(dest_image);
    ASSERT_EXPR(command_buffer_impl->handle != VK_NULL_HANDLE);
    ASSERT_EXPR(src_image->handle != VK_NULL_HANDLE && dest_image->handle != VK_NULL_HANDLE);
    ASSERT_EXPR(src_image->parent_device == command_buffer_impl->parent_device && dest_image->parent_device == command_buffer_impl->parent_device);
    ASSERT_EXPR(src_image->handle != dest_image->handle);

    auto* src_swap_chain = dynamic_cast<VK_SWAP_CHAIN_TEXTURE_2D*>(const_cast<RHI_TEXTURE*>(src_texture));
    auto* dest_swap_chain = dynamic_cast<VK_SWAP_CHAIN_TEXTURE_2D*>(dest_texture);
    ASSERT_EXPR(!src_swap_chain || (src_swap_chain->image_usage & VK_IMAGE_USAGE_TRANSFER_SRC_BIT));
    ASSERT_EXPR(!dest_swap_chain || (dest_swap_chain->image_usage & VK_IMAGE_USAGE_TRANSFER_DST_BIT));

    const size_t mip_count = src_texture->mip_maps.size();
    std::vector<VkImageCopy> regions(mip_count);
    for (size_t mip = 0; mip < mip_count; ++mip) {
        const auto& src_mip = src_texture->mip_maps[mip];
        const auto& dest_mip = dest_texture->mip_maps[mip];
        ASSERT_EXPR(src_mip.width == dest_mip.width && src_mip.height == dest_mip.height);
        ASSERT_EXPR(src_mip.width > 0 && src_mip.width <= UINT32_MAX && src_mip.height > 0 && src_mip.height <= UINT32_MAX);
        regions[mip].srcSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, static_cast<uint32_t>(mip), 0, 1 };
        regions[mip].dstSubresource = regions[mip].srcSubresource;
        regions[mip].extent = { static_cast<uint32_t>(src_mip.width), static_cast<uint32_t>(src_mip.height), 1 };
    }

    vkCmdCopyImage(*command_buffer_impl, src_image->handle, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
        dest_image->handle, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, static_cast<uint32_t>(regions.size()), regions.data());

}

bool vk_command_buffer_open(RHI_COMMAND_BUFFER* const command_buffer) {
	ASSERT_PTR(command_buffer);
	VK_COMMAND_BUFFER* cmd_buffer_impl = static_cast<VK_COMMAND_BUFFER*>(command_buffer);
    ASSERT_PTR(cmd_buffer_impl);
    ASSERT_PTR(static_cast<VkCommandBuffer>(*cmd_buffer_impl));
	VkCommandBufferBeginInfo beginInfo{};
	beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
	beginInfo.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
	return vkBeginCommandBuffer(*cmd_buffer_impl, &beginInfo) == VK_SUCCESS;
}

void vk_command_buffer_close(RHI_COMMAND_BUFFER* const command_buffer) {
 
    ASSERT_PTR(command_buffer);
    VK_COMMAND_BUFFER* cmd_buffer_impl = static_cast<VK_COMMAND_BUFFER*>(command_buffer);
    ASSERT_PTR(cmd_buffer_impl);
    ASSERT_PTR(static_cast<VkCommandBuffer>(*cmd_buffer_impl));
    vkEndCommandBuffer(*cmd_buffer_impl);
}