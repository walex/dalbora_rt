#include "vk_barrier.hpp"

VkPipelineStageFlags2 to_barrier_sync_stage_vk(barrier_sync_stage stage) {
    VkPipelineStageFlags2 out = VK_PIPELINE_STAGE_2_NONE;
    auto has = [&](barrier_sync_stage f) { return (static_cast<uint32_t>(stage) & static_cast<uint32_t>(f)) != 0; };

    if (has(barrier_sync_stage_top_of_pipe))    out |= VK_PIPELINE_STAGE_2_TOP_OF_PIPE_BIT;
    if (has(barrier_sync_stage_draw_indirect))  out |= VK_PIPELINE_STAGE_2_DRAW_INDIRECT_BIT;
    if (has(barrier_sync_stage_vertex_input))   out |= VK_PIPELINE_STAGE_2_VERTEX_INPUT_BIT;
    if (has(barrier_sync_stage_vertex_shader))  out |= VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT;
    if (has(barrier_sync_stage_pixel_shader))   out |= VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT;
    if (has(barrier_sync_stage_compute_shader)) out |= VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
    if (has(barrier_sync_stage_ray_tracing))    out |= VK_PIPELINE_STAGE_2_RAY_TRACING_SHADER_BIT_KHR;
    if (has(barrier_sync_stage_render_target))  out |= VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;
    if (has(barrier_sync_stage_depth_stencil))  out |= VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT |
        VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT;
    if (has(barrier_sync_stage_copy))           out |= VK_PIPELINE_STAGE_2_COPY_BIT;
    if (has(barrier_sync_stage_resolve))        out |= VK_PIPELINE_STAGE_2_RESOLVE_BIT;
    if (has(barrier_sync_stage_bottom_of_pipe)) out |= VK_PIPELINE_STAGE_2_BOTTOM_OF_PIPE_BIT;
    if (has(barrier_sync_stage_all_graphics))   out |= VK_PIPELINE_STAGE_2_ALL_GRAPHICS_BIT;
    if (has(barrier_sync_stage_all_commands))   out |= VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;
    if (has(barrier_sync_stage_bvh))            out |= VK_PIPELINE_STAGE_2_ACCELERATION_STRUCTURE_BUILD_BIT_KHR;
    return out;
}

VkAccessFlags2 to_barrier_access_vk(barrier_access access) {
    VkAccessFlags2 out = VK_ACCESS_2_NONE;
    auto has = [&](barrier_access f) { return (static_cast<uint32_t>(access) & static_cast<uint32_t>(f)) != 0; };

    if (has(barrier_access_common_read))            out |= VK_ACCESS_2_MEMORY_READ_BIT;
    if (has(barrier_access_indirect_argument_read)) out |= VK_ACCESS_2_INDIRECT_COMMAND_READ_BIT;
    if (has(barrier_access_index_buffer_read))      out |= VK_ACCESS_2_INDEX_READ_BIT;
    if (has(barrier_access_vertex_buffer_read))     out |= VK_ACCESS_2_VERTEX_ATTRIBUTE_READ_BIT;
    if (has(barrier_access_shader_resource_read))   out |= VK_ACCESS_2_SHADER_SAMPLED_READ_BIT |
        VK_ACCESS_2_SHADER_STORAGE_READ_BIT;
    if (has(barrier_access_unordered_access_read))  out |= VK_ACCESS_2_SHADER_STORAGE_READ_BIT;
    if (has(barrier_access_unordered_access_write)) out |= VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT;
    if (has(barrier_access_render_target_read))     out |= VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT;
      if (has(barrier_access_render_target_write))  out |= VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT;
    if (has(barrier_access_depth_stencil_read))     out |= VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT;
    if (has(barrier_access_depth_stencil_write))    out |= VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
    if (has(barrier_access_copy_source))            out |= VK_ACCESS_2_TRANSFER_READ_BIT;
    if (has(barrier_access_copy_dest))              out |= VK_ACCESS_2_TRANSFER_WRITE_BIT;
    if (has(barrier_access_resolve_source))         out |= VK_ACCESS_2_TRANSFER_READ_BIT;
    if (has(barrier_access_resolve_dest))           out |= VK_ACCESS_2_TRANSFER_WRITE_BIT;
    if (has(barrier_access_none))                   out |= VK_ACCESS_2_NONE;
    if (has(barrier_access_bvh_read))               out |= VK_ACCESS_2_ACCELERATION_STRUCTURE_READ_BIT_KHR;
    if (has(barrier_access_bvh_write))              out |= VK_ACCESS_2_ACCELERATION_STRUCTURE_WRITE_BIT_KHR;
    return out;
}

VkImageLayout to_barrier_texture_layout_vk(barrier_texture_layout layout) {
    switch (layout) {
    case barrier_texture_layout_common:                 return VK_IMAGE_LAYOUT_GENERAL;
    case barrier_texture_layout_present:                return VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
    case barrier_texture_layout_render_target:          return VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    case barrier_texture_layout_depth_stencil_read:     return VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL;
    case barrier_texture_layout_depth_stencil_write:    return VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
    case barrier_texture_layout_shader_resource:        return VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    case barrier_texture_layout_unordered_access:       return VK_IMAGE_LAYOUT_GENERAL;
    case barrier_texture_layout_copy_source:            return VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
    case barrier_texture_layout_copy_dest:              return VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
    case barrier_texture_layout_resolve_source:         return VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
    case barrier_texture_layout_resolve_dest:           return VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
    case barrier_texture_layout_undefined:
    default:                                            return VK_IMAGE_LAYOUT_UNDEFINED;
    }
}

RHI_BARRIER_GROUP* vk_barrier_group_create(barrier_type type, const size_t max_elements) {

    VK_BARRIER_GROUP* bg;
    switch (type) {
    case barrier_type_global: {
        bg = new VK_BARRIER_GROUP();
        bg->pGlobalBarriers = new VkMemoryBarrier2[max_elements];
        bg->depInfo.memoryBarrierCount = static_cast<uint32_t>(max_elements);
        break;
    }
    case barrier_type_buffer: {
        bg = new VK_BARRIER_GROUP();
        bg->pBufferBarriers = new VkBufferMemoryBarrier2[max_elements];
        bg->depInfo.bufferMemoryBarrierCount = static_cast<uint32_t>(max_elements);
        break;
    }
    case barrier_type_texture: {
        bg = new VK_BARRIER_GROUP();
        bg->pTextureBarriers = new VkImageMemoryBarrier2[max_elements];
        bg->depInfo.imageMemoryBarrierCount = static_cast<uint32_t>(max_elements);
        break;
    }
    default: {
        ASSERT_EXPR(false, "Unknown barrier type");
		bg = nullptr;
        break;
    }
    }
    bg->type = type;
    bg->count = max_elements;
    bg->NumBarriers = 0;
    bg->Type = vk_barrier_type[type];
    bg->depInfo.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO;
    return bg;

}

void vk_barrier_group_add(const RHI_BARRIER_GROUP* group, const RHI_BARRIER_DESC* const desc) {

    ASSERT_PTR(desc);
    ASSERT_PTR(group);
    ASSERT_EXPR(desc->type == group->type, "Barrier type does not match group type");
    ASSERT_EXPR(desc->group_position < group->count, "Barrier group position exceeds maximum capacity");

    VK_BARRIER_GROUP* group_impl = static_cast<VK_BARRIER_GROUP*>(const_cast<RHI_BARRIER_GROUP*>(group));
    ASSERT_PTR(group_impl);

    VkDependencyInfo& depInfo = group_impl->depInfo;
    
    switch (desc->type) {

    case barrier_type_global: {
        VkMemoryBarrier2* result = const_cast<VkMemoryBarrier2*>(group_impl->pGlobalBarriers);
        ASSERT_PTR(result);
        depInfo.pMemoryBarriers = result;        
        result += desc->group_position;
        result->sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER_2;
        result->srcStageMask = to_barrier_sync_stage_vk(desc->sync_before);
        result->srcAccessMask = to_barrier_access_vk(desc->access_before);
        result->dstStageMask = to_barrier_sync_stage_vk(desc->sync_after);
        result->dstAccessMask = to_barrier_access_vk(desc->access_after);
        result->pNext = nullptr;
        break;
    }

    case barrier_type_buffer: {

        VkBuffer resource;
        if (desc->buffer) {
			if (desc->buffer->usage == buffer_usage_rt_accel_struct) {
				resource = *reinterpret_cast<VK_BVH_BUFFER*>(desc->buffer);
			}
			else {
				resource = *reinterpret_cast<VK_BUFFER*>(desc->buffer);
			}
            ASSERT_PTR(resource);
        }
        else {
            resource = VK_NULL_HANDLE;
        }

        VkBufferMemoryBarrier2* result = const_cast<VkBufferMemoryBarrier2*>(group_impl->pBufferBarriers);
        ASSERT_PTR(result);
        depInfo.pBufferMemoryBarriers = result;
        result += desc->group_position;
        result->sType = VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER_2;
        result->srcStageMask = to_barrier_sync_stage_vk(desc->sync_before);
        result->srcAccessMask = to_barrier_access_vk(desc->access_before);
        result->dstStageMask = to_barrier_sync_stage_vk(desc->sync_after);
        result->dstAccessMask = to_barrier_access_vk(desc->access_after);
        result->srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        result->dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        result->buffer = resource;
        result->offset = 0;
        result->size = VK_WHOLE_SIZE;
        result->pNext = nullptr;
        break;
    }

    case barrier_type_texture: {

        VkImage resource;
        if (desc->buffer) {
            resource = *dynamic_cast<VK_TEXTURE*>(desc->buffer);
            ASSERT_PTR(resource);
        }
        else {
            resource = VK_NULL_HANDLE;
        }

        VkImageMemoryBarrier2* result = const_cast<VkImageMemoryBarrier2*>(group_impl->pTextureBarriers);
        ASSERT_PTR(result);
        depInfo.pImageMemoryBarriers = result;
        result += desc->group_position;
        result->sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2;
        result->srcStageMask = to_barrier_sync_stage_vk(desc->sync_before);
        result->srcAccessMask = to_barrier_access_vk(desc->access_before);
        result->dstStageMask = to_barrier_sync_stage_vk(desc->sync_after);
        result->dstAccessMask = to_barrier_access_vk(desc->access_after);
        result->oldLayout = to_barrier_texture_layout_vk(desc->layout_before);
        result->newLayout = to_barrier_texture_layout_vk(desc->layout_after);
        result->srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        result->dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        result->image = resource;
        result->pNext = nullptr;

        // En D3D12, mipCount == 0 se usaba para "todos"; en Vulkan usa VK_REMAINING_MIP_LEVELS
        result->subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        result->subresourceRange.baseMipLevel = desc->subresources.mip_level_offset;
        result->subresourceRange.levelCount = (desc->subresources.mip_level_count == 0)
            ? VK_REMAINING_MIP_LEVELS
            : desc->subresources.mip_level_count;
        result->subresourceRange.baseArrayLayer = desc->subresources.array_layer_offset;
        result->subresourceRange.layerCount = (desc->subresources.array_layer_count == 0)
            ? VK_REMAINING_ARRAY_LAYERS
            : desc->subresources.array_layer_count;
        break;
    }
    default:
        ASSERT_EXPR(false, "Unknown barrier type");
    }
}

void vk_barrier_update_buffer(const RHI_BARRIER_GROUP* group, const size_t group_position,
    const RHI_BUFFER* const buffer) {

    ASSERT_PTR(group);
    ASSERT_PTR(buffer);
    ASSERT_EXPR(group->count > group_position, "Invalid barrier index");

    VK_BARRIER_GROUP* group_impl = static_cast<VK_BARRIER_GROUP*>(const_cast<RHI_BARRIER_GROUP*>(group));
    ASSERT_PTR(group_impl);

    switch (group->type) {
    case barrier_type_buffer: {

        VkBuffer resource = *reinterpret_cast<const VK_BUFFER*>(buffer);
        ASSERT_PTR(resource);
        VkBufferMemoryBarrier2* result = const_cast<VkBufferMemoryBarrier2*>(group_impl->pBufferBarriers);
        ASSERT_PTR(result);
        result += group_position;
        result->buffer = resource;
    }
        break;
    case barrier_type_texture: {
        VkImage resource = *dynamic_cast<const VK_TEXTURE*>(buffer);
        ASSERT_PTR(resource);
        VkImageMemoryBarrier2* result = const_cast<VkImageMemoryBarrier2*>(group_impl->pTextureBarriers);
        ASSERT_PTR(result);
        result += group_position;
        result->image = resource;
    }
        break;
    default:
        ASSERT_EXPR(false, "No matching barrier type");
        break;
    }

}

void vk_barrier_emit(RHI_COMMAND_BUFFER* const command_buffer, const RHI_BARRIER_GROUP* const barrier_group) {

    ASSERT_PTR(command_buffer);
    ASSERT_PTR(barrier_group);
    VK_BARRIER_GROUP* barrier_group_impl = static_cast<VK_BARRIER_GROUP*>(const_cast<RHI_BARRIER_GROUP*>(barrier_group));
    ASSERT_PTR(barrier_group_impl);
    VkCommandBuffer i_command_buffer = *static_cast<const VK_COMMAND_BUFFER*>(command_buffer);
    ASSERT_PTR(i_command_buffer);
    barrier_group_impl->NumBarriers = static_cast<uint32_t>(barrier_group_impl->count);
    barrier_group_impl->Type = vk_barrier_type[barrier_group->type];
    vkCmdPipelineBarrier2(i_command_buffer, &barrier_group_impl->depInfo);
}