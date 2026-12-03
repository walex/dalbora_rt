//VkPipelineStageFlags2 ToVkStage(RHISyncStage stage) {
//    VkPipelineStageFlags2 out = VK_PIPELINE_STAGE_2_NONE;
//    auto has = [&](RHISyncStage f) { return (static_cast<uint32_t>(stage) & static_cast<uint32_t>(f)) != 0; };
//
//    if (has(RHISyncStage::TopOfPipe))     out |= VK_PIPELINE_STAGE_2_TOP_OF_PIPE_BIT;
//    if (has(RHISyncStage::DrawIndirect))  out |= VK_PIPELINE_STAGE_2_DRAW_INDIRECT_BIT;
//    if (has(RHISyncStage::VertexInput))   out |= VK_PIPELINE_STAGE_2_VERTEX_INPUT_BIT;
//    if (has(RHISyncStage::VertexShader))  out |= VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT;
//    if (has(RHISyncStage::PixelShader))   out |= VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT;
//    if (has(RHISyncStage::ComputeShader)) out |= VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
//    if (has(RHISyncStage::RayTracing))    out |= VK_PIPELINE_STAGE_2_RAY_TRACING_SHADER_BIT_KHR;
//    if (has(RHISyncStage::RenderTarget))  out |= VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;
//    if (has(RHISyncStage::DepthStencil))  out |= VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT |
//        VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT;
//    if (has(RHISyncStage::Copy))          out |= VK_PIPELINE_STAGE_2_COPY_BIT;
//    if (has(RHISyncStage::Resolve))       out |= VK_PIPELINE_STAGE_2_RESOLVE_BIT;
//    if (has(RHISyncStage::BottomOfPipe))  out |= VK_PIPELINE_STAGE_2_BOTTOM_OF_PIPE_BIT;
//    if (has(RHISyncStage::AllGraphics))   out |= VK_PIPELINE_STAGE_2_ALL_GRAPHICS_BIT;
//    if (has(RHISyncStage::AllCommands))   out |= VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;
//    return out;
//}
//
//VkAccessFlags2 ToVkAccess(RHIAccess access) {
//    VkAccessFlags2 out = VK_ACCESS_2_NONE;
//    auto has = [&](RHIAccess f) { return (static_cast<uint32_t>(access) & static_cast<uint32_t>(f)) != 0; };
//
//    if (has(RHIAccess::CommonRead))           out |= VK_ACCESS_2_MEMORY_READ_BIT;
//    if (has(RHIAccess::IndirectArgumentRead)) out |= VK_ACCESS_2_INDIRECT_COMMAND_READ_BIT;
//    if (has(RHIAccess::IndexBufferRead))      out |= VK_ACCESS_2_INDEX_READ_BIT;
//    if (has(RHIAccess::VertexBufferRead))     out |= VK_ACCESS_2_VERTEX_ATTRIBUTE_READ_BIT;
//    if (has(RHIAccess::ShaderResourceRead))   out |= VK_ACCESS_2_SHADER_SAMPLED_READ_BIT |
//        VK_ACCESS_2_SHADER_STORAGE_READ_BIT;
//    if (has(RHIAccess::UnorderedAccessRead))  out |= VK_ACCESS_2_SHADER_STORAGE_READ_BIT;
//    if (has(RHIAccess::UnorderedAccessWrite)) out |= VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT;
//    if (has(RHIAccess::RenderTargetRead))     out |= VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT;
//    if (has(RHIAccess::RenderTargetWrite))    out |= VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT;
//    if (has(RHIAccess::DepthStencilRead))     out |= VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT;
//    if (has(RHIAccess::DepthStencilWrite))    out |= VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
//    if (has(RHIAccess::CopySource))           out |= VK_ACCESS_2_TRANSFER_READ_BIT;
//    if (has(RHIAccess::CopyDest))             out |= VK_ACCESS_2_TRANSFER_WRITE_BIT;
//    if (has(RHIAccess::ResolveSource))        out |= VK_ACCESS_2_TRANSFER_READ_BIT;
//    if (has(RHIAccess::ResolveDest))          out |= VK_ACCESS_2_TRANSFER_WRITE_BIT;
//    return out;
//}
//
//VkImageLayout ToVkLayout(RHITextureLayout layout) {
//    switch (layout) {
//    case RHITextureLayout::Common:            return VK_IMAGE_LAYOUT_GENERAL;
//    case RHITextureLayout::Present:           return VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
//    case RHITextureLayout::RenderTarget:      return VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
//    case RHITextureLayout::DepthStencilRead:  return VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL;
//    case RHITextureLayout::DepthStencilWrite: return VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
//    case RHITextureLayout::ShaderResource:    return VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
//    case RHITextureLayout::UnorderedAccess:   return VK_IMAGE_LAYOUT_GENERAL;
//    case RHITextureLayout::CopySource:        return VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
//    case RHITextureLayout::CopyDest:          return VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
//    case RHITextureLayout::ResolveSource:     return VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
//    case RHITextureLayout::ResolveDest:       return VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
//    case RHITextureLayout::Undefined:
//    default:                                  return VK_IMAGE_LAYOUT_UNDEFINED;
//    }
//}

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