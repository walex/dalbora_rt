#ifndef __dx12_heap_hpp__
#define __dx12_heap_hpp__

#include "dx12_rhi.hpp"

// cross api implementation
RHI_MEMORY_DESCRIPTOR_TABLE* dx12_memory_create_descriptor_table(const RHI_MEMORY_DESCRIPTOR_TABLE_DESC* const desc);
RHI_MEMORY_DESCRIPTOR_SLOT* dx12_memory_get_descriptor_table_slot(const RHI_MEMORY_DESCRIPTOR_TABLE* const heap, const size_t index);
RHI_MEMORY_POOL* dx12_memory_create_pool(const RHI_MEMORY_POOL_DESC* const desc);
//RHI_VIRTUAL_MEMORY_BLOCK dx12_memory_pool_sub_allocate(const RHI_MEMORY_POOL* pool, const size_t size,
//	const size_t alignment);
//void dx12_memory_pool_sub_deallocate(const RHI_VIRTUAL_MEMORY_BLOCK* block);

// api internal
uint32_t dx12_memory_get_api_version();
void dx12_memory_init_allocators(const DX_DEVICE* device);
void dx12_memory_end_allocators();
RHI_BUFFER* dx12_memory_create_image_resource(const RHI_BUFFER_DESC* const desc);
RHI_BUFFER* dx12_memory_create_buffer_resource(const RHI_BUFFER_DESC* const desc);
bool dx12_memory_find_device_memory_type(const DX_DEVICE* const device_impl, const buffer_memory_type memory_type);
RHI_VOID_PTR dx12_memory_map_resource(RHI_BUFFER* const buffer, const size_t offset,
    const size_t length);
void dx12_memory_unmap_resource(RHI_BUFFER* const buffer, const size_t offset,
    const size_t length);
void dx12_memory_write_image_descriptor_slot(ID3D12Device* const i_device, ID3D12Resource* const i_resource,
    const RHI_MEMORY_DESCRIPTOR_SLOT* const slot, const D3D12_UNORDERED_ACCESS_VIEW_DESC* const uav_desc);
void dx12_memory_write_buffer_descriptor_slot(ID3D12Device* const i_device, ID3D12Resource* const i_resource,
    const RHI_MEMORY_DESCRIPTOR_SLOT* const slot, const D3D12_UNORDERED_ACCESS_VIEW_DESC* const uav_desc);
void dx12_memory_write_uniform_buffer_descriptor_slot(ID3D12Device* const i_device, const RHI_MEMORY_DESCRIPTOR_SLOT* const slot,
    const D3D12_CONSTANT_BUFFER_VIEW_DESC* const cbv_desc);
void dx12_memory_write_constant_buffer_descriptor_slot(ID3D12Device* const i_device, const RHI_MEMORY_DESCRIPTOR_SLOT* const slot,
    const D3D12_CONSTANT_BUFFER_VIEW_DESC* cbv_desc);
void dx12_memory_write_acceleration_structure_descriptor_slot(ID3D12Device* const i_device, const RHI_MEMORY_DESCRIPTOR_SLOT* const slot,
    const D3D12_SHADER_RESOURCE_VIEW_DESC* const srv_desc);

void dx12_write_memory_read_only_buffer_descriptor_slot(
    ID3D12Device* const i_device,
    ID3D12Resource* const i_resource,
    const RHI_MEMORY_DESCRIPTOR_SLOT* const slot,
    const D3D12_SHADER_RESOURCE_VIEW_DESC* const srv_desc);
void dx12_write_memory_read_only_image_descriptor_slot(
    ID3D12Device* const i_device,
    ID3D12Resource* const i_resource,
    const RHI_MEMORY_DESCRIPTOR_SLOT* const slot,
    const D3D12_SHADER_RESOURCE_VIEW_DESC* const srv_desc);

void dx12_memory_destroy_image_resource(DX_TEXTURE_2D* const texture_impl);
void dx12_memory_destroy_buffer_resource(RHI_BUFFER* const buffer);
void dx12_memory_destroy_pool(DX_MEMORY_POOL* const pool_impl);

#endif