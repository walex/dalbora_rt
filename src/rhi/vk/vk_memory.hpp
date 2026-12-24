#ifndef __vk_heap_hpp__
#define __vk_heap_hpp__

#include "vk_rhi.hpp"

// cross api implementation
RHI_MEMORY_DESCRIPTOR_TABLE* vk_memory_create_descriptor_table(const RHI_MEMORY_DESCRIPTOR_TABLE_DESC* const desc);
RHI_MEMORY_DESCRIPTOR_SLOT* vk_memory_get_descriptor_table_slot(const RHI_MEMORY_DESCRIPTOR_TABLE* const heap, 
	const size_t index);
int32_t vk_memory_find_device_memory_type(VkPhysicalDevice physical_device, uint32_t type_filter,
	VkMemoryPropertyFlags properties);
RHI_MEMORY_POOL* vk_memory_create_pool(const RHI_MEMORY_POOL_DESC* const desc);
//RHI_VIRTUAL_MEMORY_BLOCK vk_memory_pool_sub_allocate(const RHI_MEMORY_POOL* pool, const size_t size,
//	const size_t alignment);
//void vk_memory_pool_sub_deallocate(const RHI_VIRTUAL_MEMORY_BLOCK* block);

// api internal
uint32_t vk_memory_get_api_version();
void vk_memory_init_allocators(const VK_DEVICE* device);
void vk_memory_end_allocators();
void vk_memory_write_image_descriptor_slot(const VK_DEVICE* const device_impl, const RHI_MEMORY_DESCRIPTOR_SLOT* const slot,
	const VkImageViewCreateInfo* const image_view_info,
	const bool read_write /* true: UAV/storage image, false: SRV/sampled image */);
void vk_memory_write_buffer_descriptor_slot(const VK_DEVICE* const device_impl, const RHI_MEMORY_DESCRIPTOR_SLOT* const slot,
	const VkBufferViewCreateInfo* const buffer_view_info);
void vk_memory_write_uniform_buffer_descriptor_slot(const VK_DEVICE* const device_impl, const RHI_MEMORY_DESCRIPTOR_SLOT* const slot,
	const VkDescriptorBufferInfo* const buffer_info);
void vk_memory_write_constant_buffer_descriptor_slot(const VK_DEVICE* const device_impl, const RHI_MEMORY_DESCRIPTOR_SLOT* const slot,
	const VkDescriptorBufferInfo* const cbv_view_info, const VkDescriptorType descriptor_type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER);
void vk_memory_write_acceleration_structure_descriptor_slot(const VK_DEVICE* const device_impl, const RHI_MEMORY_DESCRIPTOR_SLOT* const slot,
	const VkAccelerationStructureKHR acceleration_structure);
void vk_memory_calculate_max_descriptor_layout_properties(VkPhysicalDevice physical_device, size_t* slots_stride_out,
	size_t* slot_alignment_out);
VK_TEXTURE* vk_memory_create_image_resource(const RHI_BUFFER_DESC* const desc);
VK_BUFFER* vk_memory_create_buffer_resource(const RHI_BUFFER_DESC* const desc);
void vk_memory_destroy_buffer_resource(VK_BUFFER* const buffer_impl);
void vk_memory_destroy_image_resource(VK_TEXTURE* const texture_impl);
void vk_memory_destroy_buffer_view_resource(VK_BUFFER_VIEW* const view_impl);
void vk_memory_destroy_image_view_resource(VK_TEXTURE_VIEW* const view_impl);
void vk_memory_destroy_pool(VK_MEMORY_POOL* const pool_impl);
RHI_VOID_PTR vk_memory_map_resource(RHI_BUFFER* const buffer, const size_t offset,
	const size_t length);
void vk_memory_unmap_resource(RHI_BUFFER* const buffer, const size_t offset,
	const size_t length);

#endif