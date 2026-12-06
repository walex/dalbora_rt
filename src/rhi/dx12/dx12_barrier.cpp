#include "dx12_barrier.hpp"

D3D12_BARRIER_SYNC to_barrier_sync_stage_dx12(barrier_sync_stage stage) {

    D3D12_BARRIER_SYNC out = D3D12_BARRIER_SYNC_NONE;
    auto has = [&](barrier_sync_stage f) { return (static_cast<uint32_t>(stage) & static_cast<uint32_t>(f)) != 0; };

    if (has(barrier_sync_stage_top_of_pipe))    out |= D3D12_BARRIER_SYNC_NONE; // o etapa inicial de comando
    if (has(barrier_sync_stage_draw_indirect))  out |= D3D12_BARRIER_SYNC_EXECUTE_INDIRECT;
    if (has(barrier_sync_stage_vertex_input))   out |= D3D12_BARRIER_SYNC_VERTEX_SHADING;
    if (has(barrier_sync_stage_vertex_shader))  out |= D3D12_BARRIER_SYNC_VERTEX_SHADING;
    if (has(barrier_sync_stage_pixel_shader))   out |= D3D12_BARRIER_SYNC_PIXEL_SHADING;
    if (has(barrier_sync_stage_compute_shader)) out |= D3D12_BARRIER_SYNC_COMPUTE_SHADING;
    if (has(barrier_sync_stage_ray_tracing))    out |= D3D12_BARRIER_SYNC_RAYTRACING;
    if (has(barrier_sync_stage_render_target))  out |= D3D12_BARRIER_SYNC_RENDER_TARGET;
    if (has(barrier_sync_stage_depth_stencil))  out |= D3D12_BARRIER_SYNC_DEPTH_STENCIL;
    if (has(barrier_sync_stage_copy))           out |= D3D12_BARRIER_SYNC_COPY;
    if (has(barrier_sync_stage_resolve))        out |= D3D12_BARRIER_SYNC_RESOLVE;
    if (has(barrier_sync_stage_bottom_of_pipe)) out |= D3D12_BARRIER_SYNC_NONE;
    if (has(barrier_sync_stage_all_graphics))   out |= D3D12_BARRIER_SYNC_ALL_SHADING;
    if (has(barrier_sync_stage_all_commands))   out |= D3D12_BARRIER_SYNC_ALL;
    if (has(barrier_sync_stage_bvh))            out |= D3D12_BARRIER_SYNC_BUILD_RAYTRACING_ACCELERATION_STRUCTURE;
    return out;
}

D3D12_BARRIER_ACCESS to_barrier_access_dx12(barrier_access access) {

    D3D12_BARRIER_ACCESS out = D3D12_BARRIER_ACCESS_COMMON;
    auto has = [&](barrier_access f) { return (static_cast<uint32_t>(access) & static_cast<uint32_t>(f)) != 0; };

    if (has(barrier_access_common_read))            out |= D3D12_BARRIER_ACCESS_COMMON;
    if (has(barrier_access_indirect_argument_read)) out |= D3D12_BARRIER_ACCESS_INDIRECT_ARGUMENT;
    if (has(barrier_access_index_buffer_read))      out |= D3D12_BARRIER_ACCESS_INDEX_BUFFER;
    if (has(barrier_access_vertex_buffer_read))     out |= D3D12_BARRIER_ACCESS_VERTEX_BUFFER;
    if (has(barrier_access_shader_resource_read))   out |= D3D12_BARRIER_ACCESS_SHADER_RESOURCE;
    if (has(barrier_access_unordered_access_read) ||
        has(barrier_access_unordered_access_write)) out |= D3D12_BARRIER_ACCESS_UNORDERED_ACCESS;
    if (has(barrier_access_render_target_read) ||
        has(barrier_access_render_target_write))    out |= D3D12_BARRIER_ACCESS_RENDER_TARGET;
    if (has(barrier_access_depth_stencil_read))     out |= D3D12_BARRIER_ACCESS_DEPTH_STENCIL_READ;
    if (has(barrier_access_depth_stencil_write))    out |= D3D12_BARRIER_ACCESS_DEPTH_STENCIL_WRITE;
    if (has(barrier_access_copy_source  ))          out |= D3D12_BARRIER_ACCESS_COPY_SOURCE;
    if (has(barrier_access_copy_dest))              out |= D3D12_BARRIER_ACCESS_COPY_DEST;
    if (has(barrier_access_resolve_source))         out |= D3D12_BARRIER_ACCESS_RESOLVE_SOURCE;
    if (has(barrier_access_resolve_dest))           out |= D3D12_BARRIER_ACCESS_RESOLVE_DEST;
    if (has(barrier_access_none))                   out |= D3D12_BARRIER_ACCESS_NO_ACCESS;
    if (has(barrier_access_bvh_read))               out |= D3D12_BARRIER_ACCESS_RAYTRACING_ACCELERATION_STRUCTURE_READ;
    if (has(barrier_access_bvh_write))              out |= D3D12_BARRIER_ACCESS_RAYTRACING_ACCELERATION_STRUCTURE_WRITE;
    return out;
}

D3D12_BARRIER_LAYOUT to_barrier_texture_layout_dx12(barrier_texture_layout layout) {

    switch (layout) {
        case barrier_texture_layout_common:                 return D3D12_BARRIER_LAYOUT_COMMON;
        case barrier_texture_layout_present:                return D3D12_BARRIER_LAYOUT_PRESENT;
        case barrier_texture_layout_render_target:          return D3D12_BARRIER_LAYOUT_RENDER_TARGET;
        case barrier_texture_layout_depth_stencil_read:     return D3D12_BARRIER_LAYOUT_DEPTH_STENCIL_READ;
        case barrier_texture_layout_depth_stencil_write:    return D3D12_BARRIER_LAYOUT_DEPTH_STENCIL_WRITE;
        case barrier_texture_layout_shader_resource:        return D3D12_BARRIER_LAYOUT_SHADER_RESOURCE;
        case barrier_texture_layout_unordered_access:       return D3D12_BARRIER_LAYOUT_UNORDERED_ACCESS;
        case barrier_texture_layout_copy_source:            return D3D12_BARRIER_LAYOUT_COPY_SOURCE;
        case barrier_texture_layout_copy_dest:              return D3D12_BARRIER_LAYOUT_COPY_DEST;
        case barrier_texture_layout_resolve_source:         return D3D12_BARRIER_LAYOUT_RESOLVE_SOURCE;
        case barrier_texture_layout_resolve_dest:           return D3D12_BARRIER_LAYOUT_RESOLVE_DEST;
        case barrier_texture_layout_undefined:
        default:                                            return D3D12_BARRIER_LAYOUT_UNDEFINED;
    }
}

RHI_BARRIER_GROUP* dx12_barrier_group_create(barrier_type type, const size_t max_elements) {

    DX_BARRIER_GROUP* bg;
	switch (type) {
	case barrier_type_global: {
        bg = new DX_BARRIER_GROUP();
        bg->pGlobalBarriers = new D3D12_GLOBAL_BARRIER[max_elements];
		break;
	}
	case barrier_type_buffer: {
        bg = new DX_BARRIER_GROUP();
        bg->pBufferBarriers = new D3D12_BUFFER_BARRIER[max_elements];
		break;
	}
	case barrier_type_texture: {
        bg = new DX_BARRIER_GROUP();
        bg->pTextureBarriers = new D3D12_TEXTURE_BARRIER[max_elements];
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
    bg->Type = dx12_barrier_type[type];
    return bg;
}

void dx12_barrier_group_add(const RHI_BARRIER_GROUP* group, const RHI_BARRIER_DESC* const desc) {

    ASSERT_PTR(desc);
	ASSERT_PTR(group);
	ASSERT_EXPR(desc->type == group->type, "Barrier type does not match group type");
	ASSERT_EXPR(desc->group_position < group->count, "Barrier group position exceeds maximum capacity");
    
	DX_BARRIER_GROUP* group_impl = static_cast<DX_BARRIER_GROUP*>(const_cast<RHI_BARRIER_GROUP*>(group));
    ASSERT_PTR(group_impl);

	
    switch (desc->type) {

        case barrier_type_global: {
            D3D12_GLOBAL_BARRIER* result = const_cast<D3D12_GLOBAL_BARRIER*>(group_impl->pGlobalBarriers);
            ASSERT_PTR(result);
		    result += desc->group_position;
            result->SyncBefore = to_barrier_sync_stage_dx12(desc->sync_before);
            result->SyncAfter = to_barrier_sync_stage_dx12(desc->sync_after);
            result->AccessBefore = to_barrier_access_dx12(desc->access_before);
            result->AccessAfter = to_barrier_access_dx12(desc->access_after);
            break;
        }

        case barrier_type_buffer: {

            ID3D12Resource* resource;
            if (desc->buffer) {
                resource = *reinterpret_cast<DX_BUFFER*>(desc->buffer);
                ASSERT_PTR(resource);
            }
            else {
                resource = nullptr;
            }

            D3D12_BUFFER_BARRIER* result = const_cast<D3D12_BUFFER_BARRIER*>(group_impl->pBufferBarriers);
            ASSERT_PTR(result);
            result += desc->group_position;
            result->SyncBefore = to_barrier_sync_stage_dx12(desc->sync_before);
            result->SyncAfter = to_barrier_sync_stage_dx12(desc->sync_after);
            result->AccessBefore = to_barrier_access_dx12(desc->access_before);
            result->AccessAfter = to_barrier_access_dx12(desc->access_after);
            result->pResource = resource;
            result->Offset = 0;
            result->Size = UINT64_MAX; // Todo el buffer
            break;
        }

        case barrier_type_texture: {

            ID3D12Resource* resource;
            if (desc->buffer) {
                resource = *reinterpret_cast<DX_BUFFER*>(desc->buffer);
                ASSERT_PTR(resource);
            }
            else {
                resource = nullptr;
            }
            D3D12_TEXTURE_BARRIER* result = const_cast<D3D12_TEXTURE_BARRIER*>(group_impl->pTextureBarriers);
            ASSERT_PTR(result);
            result += desc->group_position;
            result->SyncBefore = to_barrier_sync_stage_dx12(desc->sync_before);
            result->SyncAfter = to_barrier_sync_stage_dx12(desc->sync_after);
            result->AccessBefore = to_barrier_access_dx12(desc->access_before);
            result->AccessAfter = to_barrier_access_dx12(desc->access_after);
            result->LayoutBefore = to_barrier_texture_layout_dx12(desc->layout_before);
            result->LayoutAfter = to_barrier_texture_layout_dx12(desc->layout_after);
            result->pResource = resource;
            result->Flags = D3D12_TEXTURE_BARRIER_FLAG_NONE;

            // Si mipCount == 0 o ~0u, 0xffffffff indica "todos los mips" en Enhanced Barriers
            result->Subresources.IndexOrFirstMipLevel = (desc->subresources.mip_level_count == 0)
                ? 0xffffffffu
                : desc->subresources.mip_level_offset;
            result->Subresources.NumMipLevels = (desc->subresources.mip_level_count == 0)
                ? 0u
                : desc->subresources.mip_level_count;
            result->Subresources.FirstArraySlice = desc->subresources.array_layer_offset;
            result->Subresources.NumArraySlices = desc->subresources.array_layer_count;
            result->Subresources.FirstPlane = desc->subresources.plane_offset;
            result->Subresources.NumPlanes = desc->subresources.plane_count;
            break;
        }
		default: 
            ASSERT_EXPR(false, "Unknown barrier type");
    }
	
}

void dx12_barrier_update_buffer(const RHI_BARRIER_GROUP* group, const size_t group_position,
    const RHI_BUFFER* const buffer) {

    ASSERT_PTR(group);
    ASSERT_PTR(buffer);
    ASSERT_EXPR(group->count > group_position, "Invalid barrier index");

    DX_BARRIER_GROUP* group_impl = static_cast<DX_BARRIER_GROUP*>(const_cast<RHI_BARRIER_GROUP*>(group));
    ASSERT_PTR(group_impl);

    ID3D12Resource* resource = *reinterpret_cast<const DX_BUFFER*>(buffer);
    ASSERT_PTR(resource);

    switch (group->type) {
    case barrier_type_buffer: {
        D3D12_BUFFER_BARRIER* result = const_cast<D3D12_BUFFER_BARRIER*>(group_impl->pBufferBarriers);
        ASSERT_PTR(result);
        result += group_position;
        result->pResource = resource;
    }
        break;
    case barrier_type_texture: {
        D3D12_TEXTURE_BARRIER* result = const_cast<D3D12_TEXTURE_BARRIER*>(group_impl->pTextureBarriers);
        ASSERT_PTR(result);
        result += group_position;
        result->pResource = resource;
    }
        break;
    default:
        ASSERT_EXPR(false, "No matching barrier type");
        break;
    }
    
}

void dx12_barrier_emit(RHI_COMMAND_BUFFER* const command_buffer, const RHI_BARRIER_GROUP* const barrier_group) {

    ASSERT_PTR(command_buffer);
    ASSERT_PTR(barrier_group);
    DX_BARRIER_GROUP* barrier_group_impl = static_cast<DX_BARRIER_GROUP*>(const_cast<RHI_BARRIER_GROUP*>(barrier_group));
    ASSERT_PTR(barrier_group_impl);
    ID3D12GraphicsCommandList7* i_command_buffer_7 = *static_cast<const DX_COMMAND_BUFFER*>(command_buffer);
    ASSERT_PTR(i_command_buffer_7);
	barrier_group_impl->NumBarriers = static_cast<UINT32>(barrier_group_impl->count);
	barrier_group_impl->Type = dx12_barrier_type[barrier_group->type];

    const D3D12_BARRIER_GROUP* gb = static_cast<const D3D12_BARRIER_GROUP*>(barrier_group_impl);
    i_command_buffer_7->Barrier(1, gb);
}