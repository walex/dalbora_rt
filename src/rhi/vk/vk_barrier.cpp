//#include "vk_barrier.hpp"
//
//VkPipelineStageFlags2 to_barrier_sync_stage_vk(barrier_sync_stage stage) {
//    VkPipelineStageFlags2 out = VK_PIPELINE_STAGE_2_NONE;
//    auto has = [&](barrier_sync_stage f) { return (static_cast<uint32_t>(stage) & static_cast<uint32_t>(f)) != 0; };
//
//    if (has(barrier_sync_stage_top_of_pipe))    out |= VK_PIPELINE_STAGE_2_TOP_OF_PIPE_BIT;
//    if (has(barrier_sync_stage_draw_indirect))  out |= VK_PIPELINE_STAGE_2_DRAW_INDIRECT_BIT;
//    if (has(barrier_sync_stage_vertex_input))   out |= VK_PIPELINE_STAGE_2_VERTEX_INPUT_BIT;
//    if (has(barrier_sync_stage_vertex_shader))  out |= VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT;
//    if (has(barrier_sync_stage_pixel_shader))   out |= VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT;
//    if (has(barrier_sync_stage_compute_shader)) out |= VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
//    if (has(barrier_sync_stage_ray_tracing))    out |= VK_PIPELINE_STAGE_2_RAY_TRACING_SHADER_BIT_KHR;
//    if (has(barrier_sync_stage_render_target))  out |= VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;
//    if (has(barrier_sync_stage_depth_stencil))  out |= VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT |
//        VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT;
//    if (has(barrier_sync_stage_copy))           out |= VK_PIPELINE_STAGE_2_COPY_BIT;
//    if (has(barrier_sync_stage_resolve))        out |= VK_PIPELINE_STAGE_2_RESOLVE_BIT;
//    if (has(barrier_sync_stage_bottom_of_pipe)) out |= VK_PIPELINE_STAGE_2_BOTTOM_OF_PIPE_BIT;
//    if (has(barrier_sync_stage_all_graphics))   out |= VK_PIPELINE_STAGE_2_ALL_GRAPHICS_BIT;
//    if (has(barrier_sync_stage_all_commands))   out |= VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;
//    return out;
//}
//
//VkAccessFlags2 to_barrier_access_vk(barrier_access access) {
//    VkAccessFlags2 out = VK_ACCESS_2_NONE;
//    auto has = [&](barrier_access f) { return (static_cast<uint32_t>(access) & static_cast<uint32_t>(f)) != 0; };
//
//    if (has(barrier_access_common_read))            out |= VK_ACCESS_2_MEMORY_READ_BIT;
//    if (has(barrier_access_indirect_argument_read)) out |= VK_ACCESS_2_INDIRECT_COMMAND_READ_BIT;
//    if (has(barrier_access_index_buffer_read))      out |= VK_ACCESS_2_INDEX_READ_BIT;
//    if (has(barrier_access_vertex_buffer_read))     out |= VK_ACCESS_2_VERTEX_ATTRIBUTE_READ_BIT;
//    if (has(barrier_access_shader_resource_read))   out |= VK_ACCESS_2_SHADER_SAMPLED_READ_BIT |
//        VK_ACCESS_2_SHADER_STORAGE_READ_BIT;
//    if (has(barrier_access_unordered_access_read))  out |= VK_ACCESS_2_SHADER_STORAGE_READ_BIT;
//    if (has(barrier_access_unordered_access_write)) out |= VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT;
//    if (has(barrier_access_render_target_read))     out |= VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT;
//      if (has(barrier_access_render_target_write))  out |= VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT;
//    if (has(barrier_access_depth_stencil_read))     out |= VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT;
//    if (has(barrier_access_depth_stencil_write))    out |= VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
//    if (has(barrier_access_copy_source))            out |= VK_ACCESS_2_TRANSFER_READ_BIT;
//    if (has(barrier_access_copy_dest))              out |= VK_ACCESS_2_TRANSFER_WRITE_BIT;
//    if (has(barrier_access_resolve_source))         out |= VK_ACCESS_2_TRANSFER_READ_BIT;
//    if (has(barrier_access_resolve_dest))           out |= VK_ACCESS_2_TRANSFER_WRITE_BIT;
//    if (has(barrier_access_none))                   out |= VK_ACCESS_2_NONE;
//    return out;
//}
//
//VkImageLayout to_barrier_texture_layout_vk(RHITextureLayout layout) {
//    switch (layout) {
//    case barrier_texture_layout_common:                 return VK_IMAGE_LAYOUT_GENERAL;
//    case barrier_texture_layout_present:                return VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
//    case barrier_texture_layout_render_target:          return VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
//    case barrier_texture_layout_depth_stencil_read:     return VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL;
//    case barrier_texture_layout_depth_stencil_write:    return VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
//    case barrier_texture_layout_shader_resource:        return VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
//    case barrier_texture_layout_unordered_access:       return VK_IMAGE_LAYOUT_GENERAL;
//    case barrier_texture_layout_copy_source:            return VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
//    case barrier_texture_layout_copy_dest:              return VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
//    case barrier_texture_layout_resolve_source:         return VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
//    case barrier_texture_layout_resolve_dest:           return VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
//    case barrier_texture_layout_undefined:
//    default:                                            return VK_IMAGE_LAYOUT_UNDEFINED;
//    }
//}
//
//void EmitVulkanBarriers(
//    VkCommandBuffer cmdBuffer,
//    const RHI_BARRIER_DESC* descs,
//    size_t count)
//{
//    std::vector<VkMemoryBarrier2>       memoryBarriers;
//    std::vector<VkBufferMemoryBarrier2> bufferBarriers;
//    std::vector<VkImageMemoryBarrier2>  imageBarriers;
//
//    for (size_t i = 0; i < count; ++i) {
//        const RHI_BARRIER_DESC& d = descs[i];
//
//        switch (d.type) {
//        case barrier_type_global: {
//            VkMemoryBarrier2 b{};
//            b.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER_2;
//            b.srcStageMask = MapVkSyncStage(d.sync_before);
//            b.srcAccessMask = MapVkAccess(d.access_before);
//            b.dstStageMask = MapVkSyncStage(d.sync_after);
//            b.dstAccessMask = MapVkAccess(d.access_after);
//            memoryBarriers.push_back(b);
//            break;
//        }
//
//        case barrier_type_buffer: {
//            if (!d.buffer || d.buffer->vkBuffer == VK_NULL_HANDLE) break;
//
//            VkBufferMemoryBarrier2 b{};
//            b.sType = VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER_2;
//            b.srcStageMask = MapVkSyncStage(d.sync_before);
//            b.srcAccessMask = MapVkAccess(d.access_before);
//            b.dstStageMask = MapVkSyncStage(d.sync_after);
//            b.dstAccessMask = MapVkAccess(d.access_after);
//            b.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
//            b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
//            b.buffer = d.buffer->vkBuffer;
//            b.offset = 0;
//            b.size = VK_WHOLE_SIZE;
//            bufferBarriers.push_back(b);
//            break;
//        }
//
//        case barrier_type_texture: {
//            if (!d.texture || d.texture->vkImage == VK_NULL_HANDLE) break;
//
//            VkImageMemoryBarrier2 b{};
//            b.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2;
//            b.srcStageMask = MapVkSyncStage(d.sync_before);
//            b.srcAccessMask = MapVkAccess(d.access_before);
//            b.dstStageMask = MapVkSyncStage(d.sync_after);
//            b.dstAccessMask = MapVkAccess(d.access_after);
//            b.oldLayout = MapVkLayout(d.layout_before);
//            b.newLayout = MapVkLayout(d.layout_after);
//            b.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
//            b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
//            b.image = d.texture->vkImage;
//
//            // En D3D12, mipCount == 0 se usaba para "todos"; en Vulkan usa VK_REMAINING_MIP_LEVELS
//            b.subresourceRange.aspectMask = d.texture->aspectMask;
//            b.subresourceRange.baseMipLevel = d.subresources.firstMip;
//            b.subresourceRange.levelCount = (d.subresources.mipCount == 0)
//                ? VK_REMAINING_MIP_LEVELS
//                : d.subresources.mipCount;
//            b.subresourceRange.baseArrayLayer = d.subresources.firstArray;
//            b.subresourceRange.layerCount = (d.subresources.arrayCount == 0)
//                ? VK_REMAINING_ARRAY_LAYERS
//                : d.subresources.arrayCount;
//
//            imageBarriers.push_back(b);
//            break;
//        }
//        }
//    }
//
//    if (memoryBarriers.empty() && bufferBarriers.empty() && imageBarriers.empty()) {
//        return;
//    }
//
//    VkDependencyInfo depInfo{};
//    depInfo.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO;
//    depInfo.memoryBarrierCount = static_cast<uint32_t>(memoryBarriers.size());
//    depInfo.pMemoryBarriers = memoryBarriers.empty() ? nullptr : memoryBarriers.data();
//    depInfo.bufferMemoryBarrierCount = static_cast<uint32_t>(bufferBarriers.size());
//    depInfo.pBufferMemoryBarriers = bufferBarriers.empty() ? nullptr : bufferBarriers.data();
//    depInfo.imageMemoryBarrierCount = static_cast<uint32_t>(imageBarriers.size());
//    depInfo.pImageMemoryBarriers = imageBarriers.empty() ? nullptr : imageBarriers.data();
//
//    vkCmdPipelineBarrier2(cmdBuffer, &depInfo);
//}
//
//RHI_BARRIER_GROUP* vk_barrier_group_create(barrier_type type, const size_t max_elements) {
//
//}
//
//void vk_barrier_group_add(const RHI_BARRIER_GROUP* group, const RHI_BARRIER_DESC* const desc) {
//
//}
//
//void vk_barrier_emit(RHI_COMMAND_BUFFER* const command_buffer, const RHI_BARRIER_GROUP* const barrier_group) {
//
//}