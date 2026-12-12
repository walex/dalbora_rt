#include "vk_memory.hpp"
#define VMA_IMPLEMENTATION
#define VMA_STATIC_VULKAN_FUNCTIONS 1
#include "vk_mem_alloc.h"

static VmaAllocator g_memory_allocator = VK_NULL_HANDLE;

void memory_set_alllocator_create_info_vk(VmaAllocatorCreateInfo& outInfo, VkPhysicalDevice physical_device,
	VkDevice device, VkInstance instance)
{
	outInfo = {};

	outInfo.physicalDevice = physical_device;
	outInfo.device = device;
	outInfo.instance = instance;
	outInfo.vulkanApiVersion = vk_memory_get_vulkan_api_version();

	//outInfo.flags |= VMA_ALLOCATOR_CREATE_KHR_DEDICATED_ALLOCATION_BIT;
	//outInfo.flags |= VMA_ALLOCATOR_CREATE_KHR_BIND_MEMORY2_BIT;
	outInfo.flags |= VMA_ALLOCATOR_CREATE_EXT_MEMORY_BUDGET_BIT;
	//outInfo.flags |= VMA_ALLOCATOR_CREATE_AMD_DEVICE_COHERENT_MEMORY_BIT;
	outInfo.flags |= VMA_ALLOCATOR_CREATE_BUFFER_DEVICE_ADDRESS_BIT;
	outInfo.flags |= VMA_ALLOCATOR_CREATE_EXT_MEMORY_PRIORITY_BIT;
	outInfo.flags |= VMA_ALLOCATOR_CREATE_KHR_MAINTENANCE5_BIT;
	//outInfo.flags |= VMA_ALLOCATOR_CREATE_KHR_EXTERNAL_MEMORY_WIN32_BIT;
	outInfo.flags |= VMA_ALLOCATOR_CREATE_EXTERNALLY_SYNCHRONIZED_BIT;

#ifdef VOLK_HEADER_VERSION
	static VmaVulkanFunctions vulkanFunctions = {};
	vmaImportVulkanFunctionsFromVolk(&outInfo, &vulkanFunctions);
	outInfo.pVulkanFunctions = &vulkanFunctions;
#elif VMA_DYNAMIC_VULKAN_FUNCTIONS
	static VmaVulkanFunctions vulkanFunctions = {};
	vulkanFunctions.vkGetInstanceProcAddr = vkGetInstanceProcAddr;
	vulkanFunctions.vkGetDeviceProcAddr = vkGetDeviceProcAddr;
	outInfo.pVulkanFunctions = &vulkanFunctions;
#endif // #if VMA_DYNAMIC_VULKAN_FUNCTIONS

	// Uncomment to enable HeapSizeLimit.
	/*
	static std::array<VkDeviceSize, VK_MAX_MEMORY_HEAPS> heapSizeLimit;
	std::fill(heapSizeLimit.begin(), heapSizeLimit.end(), VK_WHOLE_SIZE);
	heapSizeLimit[0] = 512ull * 1024 * 1024;
	outInfo.pHeapSizeLimit = heapSizeLimit.data();
	*/
}

static VK_BUFFER* memory_create_resource_buffer_vk(const RHI_BUFFER_DESC* const desc)
{
	ASSERT_PTR(g_memory_allocator);
	ASSERT_PTR(desc);
	ASSERT_PTR(desc->device);
	ASSERT_EXPR(desc->length > 0, "Buffer length must be greater than 0.");

	VK_DEVICE* vk_device_wrapper = static_cast<VK_DEVICE*>(desc->device);
	VkDevice device = *vk_device_wrapper;
	ASSERT_PTR(device);

	VkPhysicalDevice physical_device = vk_device_wrapper->physical_device;
	ASSERT_PTR(physical_device);

	buffer_usage buffer_usage = desc->usage;
	buffer_memory_type memory_type = desc->memory_type;

	VkBufferUsageFlags usage_flags = 0;
	VmaAllocationCreateFlags vma_alloc_flags = 0;
	VmaMemoryUsage vma_usage = VMA_MEMORY_USAGE_AUTO;

	switch (memory_type) {
	case buffer_memory_type_gpu:
		usage_flags |= VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT;
		vma_usage = VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE;
		break;
	case buffer_memory_type_gpu_upload:
		usage_flags |= VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT;
		vma_usage = VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE;
		vma_alloc_flags |= VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT |
			VMA_ALLOCATION_CREATE_HOST_ACCESS_ALLOW_TRANSFER_INSTEAD_BIT;
		break;
	case buffer_memory_type_cpu_to_gpu:
		usage_flags |= VK_BUFFER_USAGE_TRANSFER_SRC_BIT | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT;
		vma_usage = VMA_MEMORY_USAGE_AUTO_PREFER_HOST;
		vma_alloc_flags |= VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT;
		break;
	case buffer_memory_type_gpu_to_cpu:
		usage_flags |= VK_BUFFER_USAGE_TRANSFER_DST_BIT;
		vma_usage = VMA_MEMORY_USAGE_AUTO_PREFER_HOST;
		vma_alloc_flags |= VMA_ALLOCATION_CREATE_HOST_ACCESS_RANDOM_BIT;
		break;
	default:
		ASSERT_EXPR(false, "Invalid buffer memory type.");
		break;
	}

	switch (buffer_usage) {
	case buffer_usage_rt_accel_struct:
		usage_flags |= VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_STORAGE_BIT_KHR;
		break;
	case buffer_usage_raw:
		usage_flags |= VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT | VK_BUFFER_USAGE_STORAGE_BUFFER_BIT |
			VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_INDEX_BUFFER_BIT | VK_BUFFER_USAGE_2_UNIFORM_TEXEL_BUFFER_BIT;
		break;
	case buffer_usage_shader_binding_table:
		usage_flags |= VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT | VK_BUFFER_USAGE_STORAGE_BUFFER_BIT |
			VK_BUFFER_USAGE_SHADER_BINDING_TABLE_BIT_KHR;
		break;
	default:
		ASSERT_EXPR(false, "Invalid buffer type.");
		break;
	}

	if ((desc->resource_flags & resource_flags_acceletarion_structure_binding) != 0) {
		usage_flags |= VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR;
	}
	if ((desc->resource_flags & resource_flags_shader_read_write) == resource_flags_shader_read_write) {
		usage_flags |= VK_BUFFER_USAGE_STORAGE_BUFFER_BIT;
	}

	VkBuffer vk_buffer = VK_NULL_HANDLE;

	VkBufferCreateInfo vbInfo = { VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO };
	vbInfo.size = desc->length;
	vbInfo.usage = usage_flags;
	vbInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

	VmaAllocationCreateInfo vbAllocCreateInfo = {};
	vbAllocCreateInfo.usage = vma_usage;
	vbAllocCreateInfo.flags = vma_alloc_flags;

	VmaAllocation buffer_alloc = VK_NULL_HANDLE;
	VmaAllocationInfo buffer_alloc_info = {};

	VkResult res = vmaCreateBuffer(g_memory_allocator, &vbInfo, &vbAllocCreateInfo,
		&vk_buffer, &buffer_alloc,
		&buffer_alloc_info);

	ASSERT_VK_RESULT(res, "Failed to create buffer");

	VK_BUFFER* buffer_impl = new VK_BUFFER();
	ASSERT_PTR(buffer_impl);
	buffer_impl->length = desc->length;
	buffer_impl->format = desc->format;
	buffer_impl->stride = desc->stride;
	buffer_impl->usage = desc->usage;
	buffer_impl->allocation = buffer_alloc;
	buffer_impl->set_handle(vk_buffer);
	buffer_impl->parent_device = vk_device_wrapper;
	// Si agregas un campo `void* mapped_data` a VK_BUFFER, aquí puedes guardar `buffer_alloc_info.pMappedData`

	return buffer_impl;
}


static VK_TEXTURE* memory_create_resource_image_vk(const RHI_BUFFER_DESC* const desc)
{
	ASSERT_PTR(g_memory_allocator);
	ASSERT_PTR(desc);
	ASSERT_PTR(desc->device);

	VK_DEVICE* vk_device_wrapper = static_cast<VK_DEVICE*>(desc->device);
	VkDevice device = *vk_device_wrapper;
	ASSERT_PTR(device);

	VkPhysicalDevice physical_device = vk_device_wrapper->physical_device;
	ASSERT_PTR(physical_device);

	buffer_usage buffer_usage = desc->usage;
	buffer_memory_type memory_type = desc->memory_type;

	VkImageUsageFlags usage_flags = 0;
	VmaAllocationCreateFlags vma_alloc_flags = 0;
	VkImageType image_type;

	switch (memory_type) {
	case buffer_memory_type_gpu:
	case buffer_memory_type_gpu_upload:
		usage_flags |= VK_IMAGE_USAGE_TRANSFER_DST_BIT;
		break;
	default:
		ASSERT_EXPR(false, "Invalid texture memory type.");
		break;
	}

	switch (buffer_usage) {
	case buffer_usage_depth_stencil:
		usage_flags |= VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT;
		vma_alloc_flags |= VMA_ALLOCATION_CREATE_DEDICATED_MEMORY_BIT;
		image_type = VK_IMAGE_TYPE_2D;
		break;
	case buffer_usage_image_1d:
		image_type = VK_IMAGE_TYPE_1D;
		break;
	case buffer_usage_image_2d:
		image_type = VK_IMAGE_TYPE_2D;
		break;
	case buffer_usage_image_3d:
		image_type = VK_IMAGE_TYPE_3D;
		break;
	default:
		ASSERT_EXPR(false, "Invalid texture usage.");
		break;
	}

	if ((desc->resource_flags & resource_flags_render_target) == resource_flags_render_target) {
		ASSERT_EXPR(buffer_usage == buffer_usage_image_2d, "Invalid buffer type for render target");
		usage_flags |= VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
		usage_flags |= VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
		vma_alloc_flags |= VMA_ALLOCATION_CREATE_DEDICATED_MEMORY_BIT;
	}

	if ((desc->resource_flags & resource_flags_shader_read_write) == resource_flags_shader_read_write) {
		usage_flags |= VK_IMAGE_USAGE_STORAGE_BIT;
	}

	if ((desc->resource_flags & resource_flags_texture_sampling) == resource_flags_texture_sampling
		|| buffer_usage == buffer_usage_depth_stencil) {
		usage_flags |= VK_IMAGE_USAGE_SAMPLED_BIT;
	}

	// Si tiene más de 1 mip y se van a generar en GPU via blit, requiere TRANSFER_SRC
	uint32_t mip_levels = desc->mips > 0 ? static_cast<uint32_t>(desc->mips) : 1;
	if (mip_levels > 1) {
		usage_flags |= VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
	}

	VkImageCreateInfo image_info = { VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO };
	image_info.imageType = image_type;
	image_info.format = vk_resource_format_type[desc->format];
	image_info.extent.width = static_cast<uint32_t>(desc->width);
	image_info.extent.height = static_cast<uint32_t>(desc->height);
	image_info.extent.depth = static_cast<uint32_t>(desc->depth);
	image_info.mipLevels = mip_levels;
	image_info.arrayLayers = 1;
	image_info.samples = VK_SAMPLE_COUNT_1_BIT;
	image_info.tiling = VK_IMAGE_TILING_OPTIMAL;
	image_info.usage = usage_flags;
	image_info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
	image_info.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;

	VkImage vk_image = VK_NULL_HANDLE;
	VmaAllocationCreateInfo image_alloc_create_info = {};
	image_alloc_create_info.usage = VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE;
	image_alloc_create_info.flags = vma_alloc_flags;

	VmaAllocationInfo image_alloc_info = {};
	VmaAllocation image_alloc = VK_NULL_HANDLE;

	VkResult res = vmaCreateImage(g_memory_allocator, &image_info, &image_alloc_create_info, &vk_image, &image_alloc, &image_alloc_info);
	ASSERT_VK_RESULT(res);

	VK_TEXTURE* buffer_impl = new VK_TEXTURE();
	ASSERT_PTR(buffer_impl);
	buffer_impl->length = desc->length;
	buffer_impl->format = desc->format;
	buffer_impl->stride = desc->stride;
	buffer_impl->usage = desc->usage;
	buffer_impl->allocation = image_alloc;
	buffer_impl->set_handle(vk_image);
	buffer_impl->parent_device = vk_device_wrapper;

	return buffer_impl;
}


uint32_t vk_memory_get_vulkan_api_version()
{
#if VMA_VULKAN_VERSION == 1004000
	return VK_API_VERSION_1_4;
#elif VMA_VULKAN_VERSION == 1003000
	return VK_API_VERSION_1_3;
#elif VMA_VULKAN_VERSION == 1002000
	return VK_API_VERSION_1_2;
#elif VMA_VULKAN_VERSION == 1001000
	return VK_API_VERSION_1_1;
#elif VMA_VULKAN_VERSION == 1000000
	return VK_API_VERSION_1_0;
#else
#error Invalid VMA_VULKAN_VERSION.
	return UINT32_MAX;
#endif
}


void vk_memory_end_allocators() {

	if (g_memory_allocator != VK_NULL_HANDLE)
		vmaDestroyAllocator(g_memory_allocator);
	g_memory_allocator = VK_NULL_HANDLE;
}

void vk_memory_init_allocators(const VK_DEVICE* device) {

	ASSERT_PTR(device);

	VkDevice i_device = *static_cast<const VK_DEVICE*>(device);
	ASSERT_PTR(i_device);

	VkPhysicalDevice physical_device = static_cast<const VK_DEVICE*>(device)->physical_device;
	ASSERT_PTR(physical_device);

	vk_memory_end_allocators();

	VmaAllocatorCreateInfo allocator_create_info;
	memory_set_alllocator_create_info_vk(allocator_create_info, physical_device,
		i_device, static_cast<VkInstance>(vk_rhi_get_app_instance()));
	VkResult res = vmaCreateAllocator(&allocator_create_info, &g_memory_allocator);
	ASSERT_VK_RESULT(res, "cannot create memory allocator for vulkan.");
}


void vk_memory_calculate_max_descriptor_layout_properties(VkPhysicalDevice physical_device, size_t* slots_stride_out,
	size_t* slot_alignment_out) {

	ASSERT_PTR(slots_stride_out);
	ASSERT_PTR(slot_alignment_out);


	// 1. Estructura de propiedades de Descriptor Buffer
	VkPhysicalDeviceDescriptorBufferPropertiesEXT desc_buffer_props{};
	desc_buffer_props.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DESCRIPTOR_BUFFER_PROPERTIES_EXT;

	// 2. Extensión PhysicalDeviceProperties2 para consultar estructuras en pNext
	VkPhysicalDeviceProperties2 device_props_2{};
	device_props_2.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2;
	device_props_2.pNext = &desc_buffer_props;

	vkGetPhysicalDeviceProperties2(physical_device, &device_props_2);

	// 3. Obtener el TAMAÑO máximo entre todos los tipos de descriptores soportados
	size_t max_size = std::max({
		desc_buffer_props.samplerDescriptorSize,                    // Sampler
		desc_buffer_props.combinedImageSamplerDescriptorSize,       // Combined Image-Sampler
		desc_buffer_props.sampledImageDescriptorSize,               // SRV Texture
		desc_buffer_props.storageImageDescriptorSize,               // UAV Texture
		desc_buffer_props.uniformTexelBufferDescriptorSize,        // SRV Texel Buffer
		desc_buffer_props.storageTexelBufferDescriptorSize,        // UAV Texel Buffer
		desc_buffer_props.uniformBufferDescriptorSize,             // CBV
		desc_buffer_props.storageBufferDescriptorSize,             // UAV / SRV Buffer
		desc_buffer_props.accelerationStructureDescriptorSize       // Ray Tracing BVH
		});

	// 4. La alineación requerida para el offset/stride dentro del buffer
	size_t alignment = static_cast<size_t>(desc_buffer_props.descriptorBufferOffsetAlignment);

	// 7. Calcular el Stride redondeando max_size al múltiplo más cercano de max_alignment
	*slots_stride_out = (max_size + alignment - 1) & ~(alignment - 1);
	*slot_alignment_out = alignment;
}

int32_t vk_memory_find_device_memory_type(VkPhysicalDevice physical_device, uint32_t type_filter, 
	VkMemoryPropertyFlags properties) {

	VkPhysicalDeviceMemoryProperties mem_properties;
	vkGetPhysicalDeviceMemoryProperties(physical_device, &mem_properties);

	for (uint32_t i = 0; i < mem_properties.memoryTypeCount; i++) {
		if ((type_filter & (1 << i)) && (mem_properties.memoryTypes[i].propertyFlags & properties) == properties) {
			return i;
		}
	}
	return -1;
}

RHI_MEMORY_DESCRIPTOR_TABLE* memory_resource_descriptor_table_vk(const VK_DEVICE* const device_impl,
	const memory_descriptor_type heap_type,
	const size_t slots_count) {

	ASSERT_PTR(device_impl);
	
	VkBufferUsageFlags usage_flags = VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT | VK_BUFFER_USAGE_DESCRIPTOR_HEAP_BIT_EXT;
	switch (heap_type) {
	case memory_descriptor_type_buffer:
		usage_flags |= VK_BUFFER_USAGE_RESOURCE_DESCRIPTOR_BUFFER_BIT_EXT;
		break;
	case memory_descriptor_type_sampler:
		usage_flags |= VK_BUFFER_USAGE_SAMPLER_DESCRIPTOR_BUFFER_BIT_EXT;
		break;
	case memory_descriptor_type_rtv:
	case memory_descriptor_type_dsv:
		usage_flags |= VK_BUFFER_USAGE_RESOURCE_DESCRIPTOR_BUFFER_BIT_EXT;
		break;
	default:
		throw std::exception("heap type not supported");
	}
	
	
	VkPhysicalDeviceDescriptorHeapPropertiesEXT heap_props{};
	VkPhysicalDeviceProperties2 device_props_2 = {};
	device_props_2.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2;
	heap_props.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DESCRIPTOR_HEAP_PROPERTIES_EXT;
	device_props_2.pNext = &heap_props;

	vkGetPhysicalDeviceProperties2(device_impl->physical_device, &device_props_2);
	
	
	size_t slot_alignment = 0;
	size_t slot_stride = 0;
	vk_memory_calculate_max_descriptor_layout_properties(device_impl->physical_device, &slot_stride, &slot_alignment);
	size_t max_mem_size = (slot_stride * slots_count) + heap_props.minResourceHeapReservedRange;

	VkBufferCreateInfo heapInfo{};
	heapInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
	heapInfo.size = max_mem_size;
	heapInfo.usage = usage_flags;

	VkBuffer heap_memory;
	vkCreateBuffer(*device_impl, &heapInfo, nullptr, &heap_memory);
	
	VkMemoryRequirements mem_requirements;
	vkGetBufferMemoryRequirements(*device_impl, heap_memory, &mem_requirements);

	VkMemoryAllocateFlagsInfo allocFlagsInfo{};
	allocFlagsInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_FLAGS_INFO;
	allocFlagsInfo.flags = VK_MEMORY_ALLOCATE_DEVICE_ADDRESS_BIT; // for pointer on GPU

	VkMemoryAllocateInfo allocInfo{};
	allocInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
	allocInfo.pNext = &allocFlagsInfo; // Connect the flags
	allocInfo.allocationSize = mem_requirements.size; // The size returned
	allocInfo.memoryTypeIndex = vk_memory_find_device_memory_type(device_impl->physical_device, mem_requirements.memoryTypeBits,
		VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
	ASSERT_EXPR(allocInfo.memoryTypeIndex >= 0, "Memory type not found");

	// GPU handle
	VkDeviceMemory heap_memory_device;
	if (vkAllocateMemory(*device_impl, &allocInfo, nullptr, &heap_memory_device) != VK_SUCCESS) {
		throw std::runtime_error("Error allocating memory for Descriptor Heap");
	}
	vkBindBufferMemory(*device_impl, heap_memory, heap_memory_device, 0);

	// get gpu buffer address
	VkBufferDeviceAddressInfo addressInfo{};
	addressInfo.sType = VK_STRUCTURE_TYPE_BUFFER_DEVICE_ADDRESS_INFO;
	addressInfo.pNext = nullptr;
	addressInfo.buffer = heap_memory;
	uint64_t base_gpu_address = vkGetBufferDeviceAddress(*device_impl, &addressInfo);
	ASSERT_EXPR(base_gpu_address != 0);

	VK_MEMORY_DESCRIPTOR* result = new VK_MEMORY_DESCRIPTOR();
	ASSERT_PTR(result);
	result->set_handle(heap_memory);
	result->memory_device = heap_memory_device;
	result->descriptor_count = slots_count;
	result->descriptor_size = slot_stride;
	result->descriptor_alignment = slot_alignment;
	result->descriptor_capacity = max_mem_size;
	result->reserved_range = heap_props.minResourceHeapReservedRange;
	result->reserved_offset = max_mem_size - result->reserved_range;
	result->parent_device = device_impl;
	result->map();
	result->cpu_handle = reinterpret_cast<uint64_t>(result->mapped_memory);
	result->gpu_handle = base_gpu_address;
	
	return result;
}

RHI_MEMORY_DESCRIPTOR_TABLE* vk_memory_create_descriptor_table(const RHI_MEMORY_DESCRIPTOR_TABLE_DESC* const desc) {

	ASSERT_PTR(desc);
	ASSERT_PTR(desc->device);

	return memory_resource_descriptor_table_vk(static_cast<const VK_DEVICE*>(desc->device), desc->descriptor_desc.type,
		desc->descriptor_desc.count);
}

RHI_MEMORY_DESCRIPTOR_TABLE_SLOT* vk_memory_get_descriptor_table_slot(const RHI_MEMORY_DESCRIPTOR_TABLE* const heap, const size_t index) {

	ASSERT_EXPR(index < heap->descriptor_count);
	ASSERT_PTR(heap);

	VK_MEMORY_DESCRIPTOR* heap_impl = static_cast<VK_MEMORY_DESCRIPTOR*>(const_cast<RHI_MEMORY_DESCRIPTOR_TABLE*>(heap));
	uint8_t* base_heap_ptr = static_cast<uint8_t*>(heap_impl->mapped_memory);

	VK_MEMORY_DESCRIPTOR_SLOT* result = new VK_MEMORY_DESCRIPTOR_SLOT();
	ASSERT_PTR(result);
	result->slot_id = index;
	result->descriptor_size = heap_impl->descriptor_size;
	result->descriptor_alignment = heap_impl->descriptor_alignment;
	result->descriptor_count = 1;
	result->memory_ptr = base_heap_ptr + (index * heap_impl->descriptor_size);
	result->cpu_handle = reinterpret_cast<uint64_t>(result->memory_ptr);
	result->gpu_handle = heap_impl->gpu_handle + (index * heap_impl->descriptor_size);
	return result;
}

void vk_memory_write_image_descriptor_slot(const VK_DEVICE* const device_impl, const RHI_MEMORY_DESCRIPTOR_TABLE_SLOT* const slot,
	const VkImageViewCreateInfo* const image_view_info, bool read_write) {

	ASSERT_PTR(device_impl);
	ASSERT_PTR(slot);
	ASSERT_PTR(image_view_info);
	ASSERT_EXPR((slot->cpu_handle % slot->descriptor_alignment) == 0);

	// 1. Configuración por defecto para texturas de color normales (Tratadas como UAV / Storage)
	VkDescriptorType target_descriptor_type = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE;
	VkImageLayout target_image_layout = VK_IMAGE_LAYOUT_GENERAL;

	// 2. DETECCIÓN ANÁLOGA A DX12: Si la vista tiene aspectos de profundidad o stencil, es un SRV
	const VkImageAspectFlags aspect_mask = image_view_info->subresourceRange.aspectMask;
	if (aspect_mask & (VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT)) {
		// Obligatorio en Vulkan: Las lecturas de profundidad en shaders se mapean como SAMPLED_IMAGE (SRV)
		target_descriptor_type = VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE;
		// Layout óptimo y obligatorio para leer profundidad/stencil en shaders
		target_image_layout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL;
	}
	else if (read_write) {
		// RWTexture2D -> storage image (requires VK_IMAGE_USAGE_STORAGE_BIT)
		target_descriptor_type = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE;
		target_image_layout = VK_IMAGE_LAYOUT_GENERAL;
	}
	else {
		// Texture2D -> sampled image (requires VK_IMAGE_USAGE_SAMPLED_BIT)
		target_descriptor_type = VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE;
		target_image_layout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
	}

	VkImageDescriptorInfoEXT image_heap_info{};
	image_heap_info.sType = VK_STRUCTURE_TYPE_IMAGE_DESCRIPTOR_INFO_EXT;
	image_heap_info.pNext = nullptr;
	image_heap_info.pView = image_view_info;
	image_heap_info.layout = target_image_layout; // Asigna el layout correcto dinámicamente

	VkResourceDescriptorInfoEXT resource_info{};
	resource_info.sType = VK_STRUCTURE_TYPE_RESOURCE_DESCRIPTOR_INFO_EXT;
	resource_info.pNext = nullptr;
	resource_info.type = target_descriptor_type;  // Cambia dinámicamente según el recurso de DX12
	resource_info.data.pImage = &image_heap_info;

	VkHostAddressRangeEXT target_address{};
	target_address.address = reinterpret_cast<void*>(slot->cpu_handle);
	target_address.size = slot->descriptor_size;

	if (vkWriteResourceDescriptorsEXT(
		*device_impl,
		1,                // resourceCount
		&resource_info,   // pResources
		&target_address   // pDescriptors
	) != VK_SUCCESS) {
		throw std::runtime_error("Error writing resource descriptors");
	}
}


void vk_memory_write_buffer_descriptor_slot(
	const VK_DEVICE* const device_impl,
	const RHI_MEMORY_DESCRIPTOR_TABLE_SLOT* const slot,
	const VkBufferViewCreateInfo* const buffer_view_info
) {
	ASSERT_PTR(device_impl);
	ASSERT_PTR(slot);
	ASSERT_PTR(buffer_view_info);
	ASSERT_EXPR(buffer_view_info->buffer != VK_NULL_HANDLE);
	ASSERT_EXPR((slot->cpu_handle % slot->descriptor_alignment) == 0);

	// 1. Obtener la dirección base en GPU del VkBuffer contenido en el CreateInfo
	VkBufferDeviceAddressInfo address_info{};
	address_info.sType = VK_STRUCTURE_TYPE_BUFFER_DEVICE_ADDRESS_INFO;
	address_info.pNext = nullptr;
	address_info.buffer = buffer_view_info->buffer;

	const VkDeviceAddress buffer_device_address = vkGetBufferDeviceAddress(*device_impl, &address_info);
	ASSERT_EXPR(buffer_device_address != 0);

	// 2. Construir la información del Texel Buffer
	VkTexelBufferDescriptorInfoEXT texel_buffer_info{};
	texel_buffer_info.sType = VK_STRUCTURE_TYPE_TEXEL_BUFFER_DESCRIPTOR_INFO_EXT;
	texel_buffer_info.pNext = nullptr;
	texel_buffer_info.format = buffer_view_info->format;
	texel_buffer_info.addressRange.address = buffer_device_address + buffer_view_info->offset;
	texel_buffer_info.addressRange.size = buffer_view_info->range;

	// 3. Determinar el tipo de descriptor evaluando las propiedades del formato
	VkFormatProperties format_props{};
	vkGetPhysicalDeviceFormatProperties(device_impl->physical_device, buffer_view_info->format, &format_props);

	const bool is_storage = (format_props.bufferFeatures & VK_FORMAT_FEATURE_STORAGE_TEXEL_BUFFER_BIT) != 0;

	const VkDescriptorType descriptor_type = is_storage
		? VK_DESCRIPTOR_TYPE_STORAGE_TEXEL_BUFFER
		: VK_DESCRIPTOR_TYPE_UNIFORM_TEXEL_BUFFER;

	VkResourceDescriptorInfoEXT resource_info{};
	resource_info.sType = VK_STRUCTURE_TYPE_RESOURCE_DESCRIPTOR_INFO_EXT;
	resource_info.pNext = nullptr;
	resource_info.type = descriptor_type;
	resource_info.data.pTexelBuffer = &texel_buffer_info;

	// 4. Escribir el descriptor en la dirección de CPU del slot
	VkHostAddressRangeEXT target_address{};
	target_address.address = reinterpret_cast<void*>(slot->cpu_handle);
	target_address.size = slot->descriptor_size;

	if (vkWriteResourceDescriptorsEXT(
		*device_impl,
		1,                // resourceCount
		&resource_info,   // pResources
		&target_address   // pDescriptors
	) != VK_SUCCESS) {
		throw std::runtime_error("Error writing resource descriptors");
	}
}

void vk_memory_write_uniform_buffer_descriptor_slot(const VK_DEVICE* const device_impl,	const RHI_MEMORY_DESCRIPTOR_TABLE_SLOT* const slot,
	const VkDescriptorBufferInfo* const buffer_info) {
	ASSERT_PTR(device_impl);
	ASSERT_PTR(slot);
	ASSERT_PTR(buffer_info);
	ASSERT_EXPR(buffer_info->buffer != VK_NULL_HANDLE);
	ASSERT_EXPR((slot->cpu_handle % slot->descriptor_alignment) == 0);

	// 1. Obtener la dirección física de VRAM del VkBuffer
	VkBufferDeviceAddressInfo address_info{};
	address_info.sType = VK_STRUCTURE_TYPE_BUFFER_DEVICE_ADDRESS_INFO;
	address_info.pNext = nullptr;
	address_info.buffer = buffer_info->buffer;

	const VkDeviceAddress base_address = vkGetBufferDeviceAddress(*device_impl, &address_info);
	ASSERT_EXPR(base_address != 0);

	// 2. Configurar el rango de dirección GPU (Dirección Base + Offset y Tamaño)
	VkDeviceAddressRangeEXT address_range{};
	address_range.address = base_address + buffer_info->offset;
	address_range.size = buffer_info->range;

	// 3. Configurar la información del recurso apuntando a pAddressRange
	VkResourceDescriptorInfoEXT resource_info{};
	resource_info.sType = VK_STRUCTURE_TYPE_RESOURCE_DESCRIPTOR_INFO_EXT;
	resource_info.pNext = nullptr;
	resource_info.type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER; // O VK_DESCRIPTOR_TYPE_STORAGE_BUFFER
	resource_info.data.pAddressRange = &address_range;

	VkHostAddressRangeEXT target_address{};
	target_address.address = reinterpret_cast<void*>(slot->cpu_handle);
	target_address.size = slot->descriptor_size;

	if (vkWriteResourceDescriptorsEXT(
		*device_impl,
		1,                // resourceCount
		&resource_info,   // pResources
		&target_address   // pDescriptors
	) != VK_SUCCESS) {
		throw std::runtime_error("Error writing uniform buffer resource descriptor");
	}
}

void vk_memory_write_constant_buffer_descriptor_slot(const VK_DEVICE* const device_impl, const RHI_MEMORY_DESCRIPTOR_TABLE_SLOT* const slot,
	const VkDescriptorBufferInfo* const cbv_view_info) {
	ASSERT_PTR(device_impl);
	ASSERT_PTR(slot);
	ASSERT_PTR(cbv_view_info);
	ASSERT_EXPR(cbv_view_info->buffer != VK_NULL_HANDLE);
	ASSERT_EXPR((slot->cpu_handle % slot->descriptor_alignment) == 0);

	VkBufferDeviceAddressInfo address_info{};
	address_info.sType = VK_STRUCTURE_TYPE_BUFFER_DEVICE_ADDRESS_INFO;
	address_info.pNext = nullptr;
	address_info.buffer = cbv_view_info->buffer;

	const VkDeviceAddress base_address = vkGetBufferDeviceAddress(*device_impl, &address_info);
	ASSERT_EXPR(base_address != 0);

	VkDeviceAddressRangeEXT address_range{};
	address_range.address = base_address + cbv_view_info->offset;
	address_range.size = cbv_view_info->range;

	VkResourceDescriptorInfoEXT resource_info{};
	resource_info.sType = VK_STRUCTURE_TYPE_RESOURCE_DESCRIPTOR_INFO_EXT;
	resource_info.pNext = nullptr;
	resource_info.type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
	resource_info.data.pAddressRange = &address_range;
	
	VkHostAddressRangeEXT target_address{};
	target_address.address = reinterpret_cast<void*>(slot->cpu_handle);
	target_address.size = slot->descriptor_size;

	if (vkWriteResourceDescriptorsEXT(
		*device_impl,
		1,
		&resource_info,
		&target_address
	) != VK_SUCCESS) {
		throw std::runtime_error("Error writing constant buffer view descriptor");
	}
}

void vk_memory_write_acceleration_structure_descriptor_slot(const VK_DEVICE* const device_impl,	const RHI_MEMORY_DESCRIPTOR_TABLE_SLOT* const slot,
	const VkAccelerationStructureKHR acceleration_structure) {
	ASSERT_PTR(device_impl);
	ASSERT_PTR(slot);
	ASSERT_EXPR((slot->cpu_handle % slot->descriptor_alignment) == 0);

	// 1. Obtener la dirección física de la estructura de aceleración en VRAM
	VkAccelerationStructureDeviceAddressInfoKHR address_info{};
	address_info.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_DEVICE_ADDRESS_INFO_KHR;
	address_info.accelerationStructure = acceleration_structure;

	const VkDeviceAddress as_device_address = vkGetAccelerationStructureDeviceAddressKHR(*device_impl, &address_info);
	ASSERT_EXPR(as_device_address != 0);

	// 2. Definir el rango de dirección (para AS, el tamaño no se requiere de forma estricta, pero se pasa la dirección)
	VkDeviceAddressRangeEXT address_range{};
	address_range.address = as_device_address;
	address_range.size = 0; // O el tamaño devuelto por vkGetAccelerationStructureMemoryRequirementsKHR

	VkResourceDescriptorInfoEXT resource_info{};
	resource_info.sType = VK_STRUCTURE_TYPE_RESOURCE_DESCRIPTOR_INFO_EXT;
	resource_info.pNext = nullptr;
	resource_info.type = VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR;
	resource_info.data.pAddressRange = &address_range;

	VkHostAddressRangeEXT target_address{};
	target_address.address = reinterpret_cast<void*>(slot->cpu_handle);
	target_address.size = slot->descriptor_size;

	if (vkWriteResourceDescriptorsEXT(
		*device_impl,
		1,                // resourceCount
		&resource_info,   // pResources
		&target_address   // pDescriptors
	) != VK_SUCCESS) {
		throw std::runtime_error("Error writing acceleration structure resource descriptor");
	}
}

void vk_memory_destroy_buffer_resource(VK_BUFFER* const buffer_impl) {

	ASSERT_PTR(g_memory_allocator);
	ASSERT_PTR(buffer_impl);
	ASSERT_PTR(buffer_impl->allocation);

	vmaDestroyBuffer(g_memory_allocator, *buffer_impl, static_cast<VmaAllocation>(buffer_impl->allocation));
}

void vk_memory_destroy_image_resource(VK_TEXTURE* const texture_impl) {

	ASSERT_PTR(g_memory_allocator);
	ASSERT_PTR(texture_impl);
	ASSERT_PTR(texture_impl->allocation);

	vmaDestroyImage(g_memory_allocator, *texture_impl, static_cast<VmaAllocation>(texture_impl->allocation));
}

void vk_memory_destroy_image_view_resource(VK_TEXTURE_VIEW* const view_impl) {

	ASSERT_PTR(view_impl);
	ASSERT_PTR(view_impl->parent_device);
	vkDestroyImageView(*view_impl->parent_device, *view_impl, nullptr);
}

void vk_memory_destroy_buffer_view_resource(VK_BUFFER_VIEW* const view_impl) {

	ASSERT_PTR(view_impl);
	ASSERT_PTR(view_impl->parent_device);
	vkDestroyBufferView(*view_impl->parent_device, *view_impl, nullptr);
}

RHI_VOID_PTR vk_memory_map_resource(RHI_BUFFER* const buffer, const size_t offset,
	const size_t length) {

	VK_BUFFER* buffer_handle = reinterpret_cast<VK_BUFFER*>(buffer);
	ASSERT_PTR(buffer_handle);
	ASSERT_PTR(buffer_handle->allocation);
	void* data = nullptr;

	VkResult result = vmaMapMemory(g_memory_allocator, static_cast<VmaAllocation>(buffer_handle->allocation), &data);

	if (result != VK_SUCCESS)
		throw std::runtime_error("Failed to map Vulkan buffer memory: VkResult " + std::to_string(result));
	return data;
}

void vk_memory_unmap_resource(RHI_BUFFER* const buffer, const size_t UNUSED_PARAM(offset),
	const size_t UNUSED_PARAM(length)) {

	VK_BUFFER* buffer_handle = reinterpret_cast<VK_BUFFER*>(buffer);
	ASSERT_PTR(buffer_handle);
	ASSERT_PTR(buffer_handle->allocation);
	vmaUnmapMemory(g_memory_allocator, static_cast<VmaAllocation>(buffer_handle->allocation));
}

template <typename T>
static T* buffers_create_2d_vk(const RHI_BUFFER_DESC* const desc)
{
	ASSERT_PTR(desc);
	ASSERT_PTR(desc->device);

	VkDevice device = *static_cast<VK_DEVICE*>(desc->device);
	ASSERT_PTR(device);

	VkPhysicalDevice physical_device = static_cast<VK_DEVICE*>(desc->device)->physical_device;
	ASSERT_PTR(physical_device);

	buffer_usage buffer_type = desc->usage;

	bool is_image = buffer_type >= buffer_usage_image_1d;
	VkBufferUsageFlags usage_flags = 0;

	if (buffer_type == buffer_usage_depth_stencil) {
		usage_flags |= VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT;
	}
	else if (buffer_type == buffer_usage_rt_accel_struct) {
		usage_flags |= VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_STORAGE_BIT_KHR | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT;
	}
	else if (buffer_type == buffer_usage_raw) {
		usage_flags |= VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT | VK_BUFFER_USAGE_STORAGE_BUFFER_BIT |
			VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_INDEX_BUFFER_BIT | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT |
			VK_BUFFER_USAGE_UNIFORM_TEXEL_BUFFER_BIT;
	}
	else if (buffer_type == buffer_usage_shader_binding_table) {
		usage_flags |= VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT | VK_BUFFER_USAGE_STORAGE_BUFFER_BIT |
			VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_INDEX_BUFFER_BIT | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT
			| VK_BUFFER_USAGE_SHADER_BINDING_TABLE_BIT_KHR;
	}
	else if (buffer_type >= buffer_usage_count) {
		ASSERT_EXPR(false, "Invalid buffer type.");
	}
	if ((desc->resource_flags & resource_flags_acceletarion_structure_binding) != 0) {
		usage_flags |= VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR;
	}
	if ((desc->resource_flags & resource_flags_shader_read_write
		) == resource_flags_shader_read_write) {
		if (is_image) {
			usage_flags |= VK_IMAGE_USAGE_STORAGE_BIT;
		}
		else {
			usage_flags |= VK_BUFFER_USAGE_STORAGE_BUFFER_BIT;
		}
	}
	if ((desc->resource_flags & resource_flags_render_target) == resource_flags_render_target) {
		ASSERT_EXPR(buffer_type == buffer_usage_image_2d, "Invalid buffer type for render target");
		usage_flags |= VK_IMAGE_USAGE_STORAGE_BIT;
		usage_flags |= VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
	}

	T* buffer_impl = new T();
	ASSERT_PTR(buffer_impl);

	if (is_image) {
		if ((desc->resource_flags & resource_flags_texture_sampling) == resource_flags_texture_sampling
			|| buffer_type == buffer_usage_depth_stencil) {
			usage_flags |= VK_IMAGE_USAGE_SAMPLED_BIT;
		}
		if (buffer_type != buffer_usage_depth_stencil)
			usage_flags |= VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;

		// Creación de la VkImage
		VkImageCreateInfo image_info = { VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO };
		image_info.imageType = VK_IMAGE_TYPE_2D;
		image_info.format = vk_resource_format_type[desc->format];
		image_info.extent.width = static_cast<uint32_t>(desc->width);
		image_info.extent.height = static_cast<uint32_t>(desc->height);
		image_info.extent.depth = 1;
		image_info.mipLevels = static_cast<uint32_t>(desc->mips);
		image_info.arrayLayers = 1;
		image_info.samples = VK_SAMPLE_COUNT_1_BIT;
		image_info.tiling = VK_IMAGE_TILING_OPTIMAL;
		image_info.usage = usage_flags;
		image_info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
		image_info.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;

		VkImage vk_image = VK_NULL_HANDLE;
		VkResult res = vkCreateImage(device, &image_info, nullptr, &vk_image);
		ASSERT_VK_RESULT(res);

		// Reservar memoria física para la imagen
		VkMemoryRequirements mem_reqs;
		vkGetImageMemoryRequirements(device, vk_image, &mem_reqs);

		VkMemoryPropertyFlags memory_properties = vk_heap_type[desc->memory_type]; // e.g., VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT

		VkMemoryAllocateInfo alloc_info = { VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO };
		alloc_info.allocationSize = mem_reqs.size;
		alloc_info.memoryTypeIndex = vk_memory_find_device_memory_type(physical_device, mem_reqs.memoryTypeBits, memory_properties);
		ASSERT_EXPR(alloc_info.memoryTypeIndex != UINT32_MAX, "Failed to find suitable memory type for buffer");

		VkDeviceMemory vk_memory = VK_NULL_HANDLE;
		res = vkAllocateMemory(device, &alloc_info, nullptr, &vk_memory);
		ASSERT_VK_RESULT(res);

		res = vkBindImageMemory(device, vk_image, vk_memory, 0);
		ASSERT_VK_RESULT(res);

		buffer_impl->length = desc->length;
		buffer_impl->format = desc->format;
		buffer_impl->stride = desc->stride;
		buffer_impl->usage = desc->usage;
		buffer_impl->set_handle(vk_image);
		// TODO: 
		// if is_external_memory-pool == true
		//	make_observer_ptr<VK_MEMORY_POOL>(vk_memory);
		// else
		buffer_impl->memory_pool = vk_memory;
	}
	else {

		usage_flags |= VK_BUFFER_USAGE_TRANSFER_SRC_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT;

		VkBufferCreateInfo buffer_info = { VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO };
		buffer_info.size = desc->length;
		buffer_info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
		buffer_info.usage = usage_flags;
		VkBuffer vk_buffer = VK_NULL_HANDLE;
		VkResult res = vkCreateBuffer(device, &buffer_info, nullptr, &vk_buffer);
		ASSERT_VK_RESULT(res, "Failed to create buffer");

		VkMemoryRequirements mem_reqs;
		vkGetBufferMemoryRequirements(device, vk_buffer, &mem_reqs);

		VkMemoryAllocateFlagsInfo alloc_flags_info = { VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_FLAGS_INFO };
		alloc_flags_info.flags = VK_MEMORY_ALLOCATE_DEVICE_ADDRESS_BIT;

		VkMemoryPropertyFlags memory_properties = vk_heap_type[desc->memory_type];

		VkMemoryAllocateInfo alloc_info = { VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO };
		alloc_info.pNext = &alloc_flags_info;
		alloc_info.allocationSize = mem_reqs.size;
		alloc_info.memoryTypeIndex = vk_memory_find_device_memory_type(physical_device, mem_reqs.memoryTypeBits, memory_properties);
		ASSERT_EXPR(alloc_info.memoryTypeIndex != UINT32_MAX, "Failed to find suitable memory type for buffer");

		VkDeviceMemory vk_memory = VK_NULL_HANDLE;
		res = vkAllocateMemory(device, &alloc_info, nullptr, &vk_memory);
		ASSERT_VK_RESULT(res, "Failed to allocate memory");

		res = vkBindBufferMemory(device, vk_buffer, vk_memory, 0);
		ASSERT_VK_RESULT(res, "Failed to bind buffer memory");

		buffer_impl->length = desc->length;
		buffer_impl->format = desc->format;
		buffer_impl->stride = desc->stride;
		buffer_impl->usage = desc->usage;
		buffer_impl->set_handle(vk_buffer);
		// TODO:
		// if is_external_memory-pool == true
		//	make_observer_ptr<VK_MEMORY_POOL>(vk_memory);
		// else
		buffer_impl->memory_pool = vk_memory;
	}

	buffer_impl->parent_device = static_cast<VK_DEVICE*>(desc->device);
	return buffer_impl;
}

VK_TEXTURE* memory_create_resource_image(const RHI_BUFFER_DESC* const desc) {
	
	ASSERT_PTR(desc);	
	ASSERT_EXPR(desc->usage == buffer_usage_image_1d
	|| desc->usage == buffer_usage_image_2d
	|| desc->usage == buffer_usage_image_3d
	|| desc->usage == buffer_usage_depth_stencil);
	return memory_create_resource_image_vk(desc);
}

VK_BUFFER* memory_create_resource_buffer(const RHI_BUFFER_DESC* const desc) {

	ASSERT_EXPR(desc->usage == buffer_usage_raw
	|| desc->usage == buffer_usage_rt_accel_struct
	|| desc->usage == buffer_usage_shader_binding_table);
	return memory_create_resource_buffer_vk(desc);
}

