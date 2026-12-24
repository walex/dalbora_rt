#include "vk_buffers.hpp"
#include "vk_memory.hpp"

static uint32_t find_memory_type_index_vk(VkPhysicalDevice physical_device, uint32_t type_filter, VkMemoryPropertyFlags properties)
{
	VkPhysicalDeviceMemoryProperties mem_properties;
	vkGetPhysicalDeviceMemoryProperties(physical_device, &mem_properties);

	for (uint32_t i = 0; i < mem_properties.memoryTypeCount; i++) {
		if ((type_filter & (1 << i)) && (mem_properties.memoryTypes[i].propertyFlags & properties) == properties) {
			return i;
		}
	}
	return UINT32_MAX;
}

static RHI_VIEW* create_view_from_buffer_view_vk(const RHI_VIEW_DESC* const desc, const VkBufferViewCreateInfo& view_info,
    const RHI_MEMORY_DESCRIPTOR_SLOT* const slot) {

	ASSERT_PTR(desc);
    ASSERT_PTR(desc->device);
    ASSERT_PTR(slot);
    
    VkBufferView buffer_view = VK_NULL_HANDLE;
    vkCreateBufferView(*static_cast<VK_DEVICE*>(desc->device), &view_info, nullptr, &buffer_view);
    ASSERT_PTR(buffer_view);

	VK_BUFFER_VIEW* result = new VK_BUFFER_VIEW();
	ASSERT_PTR(result);
    result->set_handle(buffer_view);
	result->parent_device = static_cast<VK_DEVICE*>(desc->device);
	result->buffer = *static_cast<const VK_BUFFER*>(desc->buffer);
	result->type = desc->type;
	result->format = desc->format;
	result->mip_map_count = 1;
	result->memory_descriptor = desc->memory_descriptor_slot;

	return result;
}

static RHI_VIEW* create_view_from_image_view_vk(const RHI_VIEW_DESC* const desc, const VkImageViewCreateInfo& view_info,
    const RHI_MEMORY_DESCRIPTOR_SLOT* const slot, bool read_write) {
	
    ASSERT_PTR(desc);
    ASSERT_PTR(desc->device);
    ASSERT_PTR(slot);

    VkImageView image_view = VK_NULL_HANDLE;
    vkCreateImageView(*static_cast<VK_DEVICE*>(desc->device), &view_info, nullptr, &image_view);
    ASSERT_PTR(image_view);
    
	VK_TEXTURE_VIEW* result = new VK_TEXTURE_VIEW();
	ASSERT_PTR(result);
	result->set_handle(image_view);
	result->parent_device = static_cast<VK_DEVICE*>(desc->device);
	result->buffer = desc->buffer;
	result->type = desc->type;
	result->format = desc->format;
	result->mip_map_count = desc->mip_maps_count;
	result->memory_descriptor = desc->memory_descriptor_slot;

    vk_memory_write_image_descriptor_slot(static_cast<VK_DEVICE*>(desc->device), slot, &view_info, read_write);

	return result;
}

static RHI_VIEW* create_view_from_agnostic_buffer_vk(const RHI_VIEW_DESC* const desc, const RHI_MEMORY_DESCRIPTOR_SLOT* const slot) {

	VkDescriptorBufferInfo buffer_info{};
	buffer_info.buffer = *static_cast<const VK_BUFFER*>(desc->buffer);
	buffer_info.offset = 0;
	buffer_info.range = desc->buffer->length;

	VK_AGNOSTIC_BUFFER_VIEW* result = new VK_AGNOSTIC_BUFFER_VIEW();
	ASSERT_PTR(result);
	result->buffer = make_observer_ptr<RHI_BUFFER>(desc->buffer);
	result->offset = buffer_info.offset;
	result->range = buffer_info.range;

	// Only CBVs are uniform buffers (limited to maxUniformBufferRange); SRV/UAV structured buffers are storage buffers.
	const VkDescriptorType descriptor_type = desc->type == shader_view_type_constant_buffer
		? VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER : VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
	vk_memory_write_constant_buffer_descriptor_slot(static_cast<VK_DEVICE*>(desc->device), slot, &buffer_info, descriptor_type);
	
	return result;
}

static RHI_VIEW* create_view_from_tlas_vk(const RHI_VIEW_DESC* const desc, const RHI_MEMORY_DESCRIPTOR_SLOT* const slot) {

	ASSERT_PTR(desc);
	ASSERT_PTR(desc->device);
	ASSERT_PTR(slot);

	VkAccelerationStructureKHR bvh = *static_cast<const VK_BVH_BUFFER*>(desc->buffer);

	VK_AGNOSTIC_BUFFER_VIEW* result = new VK_AGNOSTIC_BUFFER_VIEW();
	ASSERT_PTR(result);
	result->buffer = make_observer_ptr<RHI_BUFFER>(desc->buffer);
	result->offset = 0;
	result->range = desc->buffer->length;

	vk_memory_write_acceleration_structure_descriptor_slot(static_cast<VK_DEVICE*>(desc->device), slot, bvh);

	return result;
}

VK_BUFFER* buffers_create_vk(const RHI_BUFFER_DESC* const desc) {

	ASSERT_PTR(desc);
	ASSERT_PTR(desc->device);

	RHI_BUFFER_DESC desc_2d;
	desc_2d.device = desc->device;
	desc_2d.length = desc->length;
	desc_2d.mips = desc->mips;
	desc_2d.memory_type = desc->memory_type;
	desc_2d.format = desc->format;
	desc_2d.type = desc->type;
	desc_2d.width = desc->length;
	desc_2d.height = 1;
	desc_2d.stride = desc->stride;
	desc_2d.resource_flags = desc->resource_flags;
	return vk_memory_create_buffer_resource(&desc_2d);
}

static RHI_VIEW* buffers_create_dsv_from_handle_vk(
    const VK_DEVICE* const device_impl,
    const RHI_BUFFER* const buffer,
    const resource_format format,
	const shader_view_type type,
    const RHI_MEMORY_DESCRIPTOR_SLOT* const slot) {

	ASSERT_PTR(device_impl);
    ASSERT_PTR(slot);
    ASSERT_PTR(buffer);

    VkImageViewCreateInfo view_info{};
    view_info.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
    view_info.image = *static_cast<const VK_TEXTURE*>(buffer);
    view_info.viewType = VK_IMAGE_VIEW_TYPE_2D;
    view_info.format = vk_resource_format_type[format];
    view_info.subresourceRange.aspectMask = VK_IMAGE_ASPECT_DEPTH_BIT;

    // Si incluye el stencil en el formato, añadimos el flag de stencil
    if (format == resource_format_d24_norm_s8_uint || format == resource_format_d32_float_s8_uint) {
        view_info.subresourceRange.aspectMask = VK_IMAGE_ASPECT_STENCIL_BIT;
    }

    view_info.subresourceRange.baseMipLevel = 0;
    view_info.subresourceRange.levelCount = 1;
    view_info.subresourceRange.baseArrayLayer = 0;
    view_info.subresourceRange.layerCount = 1;

	RHI_VIEW_DESC desc;
	desc.type = type;
	desc.format = format;
	desc.mip_maps_count = 1;
	desc.device = const_cast<VK_DEVICE*>(device_impl);
	desc.memory_descriptor_slot = slot;
	desc.buffer = const_cast<RHI_BUFFER*>(buffer);

	return create_view_from_image_view_vk(&desc, view_info, slot, false);
}

static RHI_VIEW* buffers_create_dsv_vk(const RHI_VIEW_DESC* const desc) {
    ASSERT_PTR(desc);
    ASSERT_PTR(desc->device);
    ASSERT_PTR(desc->buffer);
    ASSERT_PTR(desc->memory_descriptor_slot);

    VK_TEXTURE_VIEW* result = new VK_TEXTURE_VIEW();
    ASSERT_PTR(result);

    return buffers_create_dsv_from_handle_vk(static_cast<VK_DEVICE*>(desc->device), desc->buffer,
        desc->format, desc->type, desc->memory_descriptor_slot);
}

// --- RTV (Render Target View) ---

static RHI_VIEW* buffers_create_rtv_from_handle_vk(
    const VK_DEVICE* const device_impl,
    const RHI_BUFFER* const buffer,
    const resource_format format,
    const shader_view_type type,
    const RHI_MEMORY_DESCRIPTOR_SLOT* const slot) {

    VkImageViewCreateInfo view_info{};
    view_info.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
    view_info.image = *static_cast<const VK_TEXTURE*>(buffer);
    view_info.viewType = VK_IMAGE_VIEW_TYPE_2D;
    view_info.format = vk_resource_format_type[format];
    view_info.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    view_info.subresourceRange.baseMipLevel = 0;
    view_info.subresourceRange.levelCount = 1;
    view_info.subresourceRange.baseArrayLayer = 0;
    view_info.subresourceRange.layerCount = 1;

	RHI_VIEW_DESC desc;
	desc.type = type;
	desc.format = format;
	desc.mip_maps_count = 1;
	desc.device = const_cast<VK_DEVICE*>(device_impl);
	desc.memory_descriptor_slot = slot;
	desc.buffer = const_cast<RHI_BUFFER*>(buffer);
	return create_view_from_image_view_vk(&desc, view_info, slot, false);
}

static RHI_VIEW* buffers_create_rtv_vk(const RHI_VIEW_DESC* const desc) {
    ASSERT_PTR(desc);
    ASSERT_PTR(desc->device);
    ASSERT_PTR(desc->buffer);
    ASSERT_PTR(desc->memory_descriptor_slot);

    VK_TEXTURE_VIEW* result = new VK_TEXTURE_VIEW();
    ASSERT_PTR(result);

    return  buffers_create_rtv_from_handle_vk(static_cast<VK_DEVICE*>(desc->device), desc->buffer, 
        desc->format, desc->type, desc->memory_descriptor_slot);
}

// --- CBV / SRV / UAV ---

static RHI_VIEW* buffers_create_cbv_srv_uav_from_handle_vk(
    const VK_DEVICE* const device_impl,
    const RHI_BUFFER* const buffer,
    const shader_view_type type,
    const size_t buffer_length,
    const resource_format format,
    const size_t mip_maps_count,
    const RHI_MEMORY_DESCRIPTOR_SLOT* const slot) {

    RHI_VIEW* result = nullptr;

    // 1. CONSTANT BUFFER (CBV) -> Uniform Buffer Descriptor
    if (type == shader_view_type_constant_buffer) {
		RHI_VIEW_DESC desc;
		desc.type = type;
		desc.format = format;
		desc.mip_maps_count = mip_maps_count;
		desc.device = const_cast<VK_DEVICE*>(device_impl);
		desc.memory_descriptor_slot = slot;
		desc.buffer = const_cast<RHI_BUFFER*>(buffer);
		result = create_view_from_agnostic_buffer_vk(&desc, slot);
    }
    // 2. READ-ONLY BUFFER (SRV) -> Structured Storage Buffer o Uniform Texel Buffer
    else if (type == shader_view_type_read_only_buffer) {
        if (format != resource_format_none) {
            // Buffer formateado (Typed / Texel Buffer)
            VkBufferViewCreateInfo view_info{};
            view_info.sType = VK_STRUCTURE_TYPE_BUFFER_VIEW_CREATE_INFO;
            view_info.buffer = *static_cast<const VK_BUFFER*>(buffer);
            view_info.format = vk_resource_format_type[format];
            view_info.offset = 0;
            view_info.range = buffer_length;

			RHI_VIEW_DESC desc;
			desc.type = type;
			desc.format = format;
			desc.mip_maps_count = mip_maps_count;
			desc.device = const_cast<VK_DEVICE*>(device_impl);
			desc.memory_descriptor_slot = slot;
			desc.buffer = const_cast<RHI_BUFFER*>(buffer);
			result = create_view_from_buffer_view_vk(&desc, view_info, slot);            
        }
        else {
			RHI_VIEW_DESC desc;
			desc.type = type;
			desc.format = format;
			desc.mip_maps_count = mip_maps_count;
			desc.device = const_cast<VK_DEVICE*>(device_impl);
			desc.memory_descriptor_slot = slot;
			desc.buffer = const_cast<RHI_BUFFER*>(buffer);
			result = create_view_from_agnostic_buffer_vk(&desc, slot);
        }
    }
    // 3. READ-WRITE BUFFER (UAV) -> RW Structured Storage Buffer o Storage Texel Buffer
    else if (type == shader_view_type_rw_buffer) {
        if (format != resource_format_none) {
            // RW Typed Texel Buffer
            VkBufferViewCreateInfo view_info{};
            view_info.sType = VK_STRUCTURE_TYPE_BUFFER_VIEW_CREATE_INFO;
            view_info.buffer = *static_cast<const VK_BUFFER*>(buffer);
            view_info.format = vk_resource_format_type[format];
            view_info.offset = 0;
            view_info.range = buffer_length;

			RHI_VIEW_DESC desc;
			desc.type = type;
			desc.format = format;
			desc.mip_maps_count = mip_maps_count;
			desc.device = const_cast<VK_DEVICE*>(device_impl);
			desc.memory_descriptor_slot = slot;
			desc.buffer = const_cast<RHI_BUFFER*>(buffer);

            result = create_view_from_buffer_view_vk(&desc, view_info, slot);
        }
        else {
			RHI_VIEW_DESC desc;
			desc.type = type;
			desc.format = format;
			desc.mip_maps_count = mip_maps_count;
			desc.device = const_cast<VK_DEVICE*>(device_impl);
			desc.memory_descriptor_slot = slot;
			desc.buffer = const_cast<RHI_BUFFER*>(buffer);
			result = create_view_from_agnostic_buffer_vk(&desc, slot);
        }
    }
    // 4. READ-ONLY TEXTURE (SRV Textura 2D) -> Sampled Image
    else if (type == shader_view_type_read_only_texture_buffer) {
        VkImageViewCreateInfo view_info{};
        view_info.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
        view_info.image = *static_cast<const VK_TEXTURE*>(buffer);
        view_info.viewType = VK_IMAGE_VIEW_TYPE_2D;
        view_info.format = vk_resource_format_type[format];
        view_info.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        view_info.subresourceRange.baseMipLevel = 0;
        view_info.subresourceRange.levelCount = static_cast<uint32_t>(mip_maps_count);
        view_info.subresourceRange.baseArrayLayer = 0;
        view_info.subresourceRange.layerCount = 1;

		RHI_VIEW_DESC desc;
		desc.type = type;
		desc.format = format;
		desc.mip_maps_count = mip_maps_count;
		desc.device = const_cast<VK_DEVICE*>(device_impl);
		desc.memory_descriptor_slot = slot;
		desc.buffer = const_cast<RHI_BUFFER*>(buffer);
        result = create_view_from_image_view_vk(&desc, view_info, slot, false);
    }
    // 5. READ-WRITE TEXTURE (UAV Textura 2D) -> Storage Image
    else if (type == shader_view_type_rw_texture_buffer) {
        VkImageViewCreateInfo view_info{};
        view_info.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
        view_info.image = *static_cast<const VK_TEXTURE*>(buffer);
        view_info.viewType = VK_IMAGE_VIEW_TYPE_2D;
        view_info.format = vk_resource_format_type[format];
        view_info.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        view_info.subresourceRange.baseMipLevel = 0;
        view_info.subresourceRange.levelCount = 1; // Generalmente las UAVs de textura acceden a 1 mip específico
        view_info.subresourceRange.baseArrayLayer = 0;
        view_info.subresourceRange.layerCount = 1;

		RHI_VIEW_DESC desc;
		desc.type = type;
		desc.format = format;
		desc.mip_maps_count = mip_maps_count;
		desc.device = const_cast<VK_DEVICE*>(device_impl);
		desc.memory_descriptor_slot = slot;
		desc.buffer = const_cast<RHI_BUFFER*>(buffer);
        result = create_view_from_image_view_vk(&desc, view_info, slot, true);
    }
    // 6. RAY TRACING BVH (SRV TLAS) -> Acceleration Structure
    else if (type == shader_view_type_bvh_buffer) {
		RHI_VIEW_DESC desc;
		desc.type = type;
		desc.format = format;
		desc.mip_maps_count = mip_maps_count;
		desc.device = const_cast<VK_DEVICE*>(device_impl);
		desc.memory_descriptor_slot = slot;
		desc.buffer = const_cast<RHI_BUFFER*>(buffer);
		result = create_view_from_tlas_vk(&desc, slot);
    }

    ASSERT_PTR(result);
    return result;
}

static RHI_VIEW* buffers_create_cbv_srv_uav_vk(const RHI_VIEW_DESC* const desc) {
    ASSERT_PTR(desc);
    ASSERT_PTR(desc->device);
    ASSERT_PTR(desc->buffer);
    ASSERT_PTR(desc->memory_descriptor_slot);

    return buffers_create_cbv_srv_uav_from_handle_vk(
        static_cast<VK_DEVICE*>(desc->device),
        desc->buffer,
        desc->type,
        desc->buffer->length,
        desc->format,
        desc->mip_maps_count,
        desc->memory_descriptor_slot
    );
}

RHI_BUFFER* vk_buffers_create_linear(const RHI_BUFFER_DESC* const desc) {
	if (desc->memory_type == buffer_memory_type_gpu_upload && desc->device->mappeable_gpu_memory == false)
		throw std::runtime_error("[VK] GPU Upload Heap not supported on this device. Use Staging Buffer instead.");
	return buffers_create_vk(desc);
}

VK_TEXTURE* vk_buffers_create_texture_2d(const RHI_BUFFER_DESC* const desc) {

	return vk_memory_create_image_resource(desc);
}

RHI_BUFFER* vk_buffers_create_constant(const RHI_BUFFER_DESC* const desc) {
	return buffers_create_vk(desc);
}

RHI_BUFFER* vk_buffers_create_indices(const RHI_INDEX_BUFFER_DESC* const desc) {
	ASSERT_PTR(desc);
	ASSERT_PTR(desc->device);

	RHI_BUFFER_DESC ib_desc;
	ib_desc.device = desc->device;
	ib_desc.length = desc->count * desc->stride;
	ib_desc.memory_type = desc->memory_type;
	ib_desc.type = buffer_type_linear;
	ib_desc.format = desc->format;
	ib_desc.mips = 1;
	ib_desc.stride = desc->stride;
	ib_desc.resource_flags = desc->resource_flags;
	return buffers_create_vk(&ib_desc);
}

RHI_BUFFER* vk_buffers_create_vertices(const RHI_VERTEX_BUFFER_DESC* const desc) {
	ASSERT_PTR(desc);
	ASSERT_PTR(desc->device);

	// overwrite desc to match must have index buffer requeriments
	RHI_BUFFER_DESC vb_desc;
	vb_desc.device = desc->device;
	vb_desc.length = desc->count * desc->stride;
	vb_desc.memory_type = desc->memory_type;
	vb_desc.type = buffer_type_linear;
	vb_desc.format = desc->format;
	vb_desc.mips = 1;
	vb_desc.stride = desc->stride;
	vb_desc.resource_flags = desc->resource_flags;
	return buffers_create_vk(&vb_desc);
}

RHI_BUFFER* vk_buffers_create_depth(const RHI_BUFFER_DESC* const desc) {
	ASSERT_PTR(desc);
	ASSERT_EXPR(desc->format >= resource_format_d32_float_s8_uint
		&& desc->format < resource_format_d16_norm);

	// overwrite desc to match must have depth buffer requeriments
	RHI_BUFFER_DESC db_desc_mutable = *desc;
	db_desc_mutable.memory_type = buffer_memory_type_gpu;
	db_desc_mutable.type = buffer_type_depth_stencil;
	db_desc_mutable.mips = 1;
	db_desc_mutable.width = desc->width;
	db_desc_mutable.height = desc->height;
	db_desc_mutable.format = desc->format;
	return vk_memory_create_image_resource(&db_desc_mutable);
}

void vk_buffers_copy_buffer_region(RHI_COMMAND_BUFFER* const command_buffer, const RHI_BUFFER* const src_buffer,
	size_t offset_src, RHI_BUFFER* const dest_buffer,
	size_t offset_dest, size_t length) {

}

void vk_buffers_copy_buffer(RHI_COMMAND_BUFFER* const command_buffer, const RHI_BUFFER* const src_buffer,
	RHI_BUFFER* const dest_buffer) {

}

void vk_buffers_gpu_upload_region(RHI_COMMAND_BUFFER* const command_buffer, const RHI_BUFFER* const src_buffer,
	RHI_BUFFER* const dest_buffer, const size_t offset_src,
	const size_t offset_dest, const size_t length) {

	ASSERT_PTR(command_buffer);
	ASSERT_PTR(src_buffer);
	ASSERT_PTR(dest_buffer);

	const VK_BUFFER* src_buffer_impl = static_cast<const VK_BUFFER*>(src_buffer);
	VK_BUFFER* dest_buffer_impl = static_cast<VK_BUFFER*>(dest_buffer);
	VK_COMMAND_BUFFER* command_buffer_impl = static_cast<VK_COMMAND_BUFFER*>(command_buffer);

	// 1. Registrar la copia del buffer compartido al buffer de la GPU
	VkBufferCopy copy_region{};
	copy_region.srcOffset = offset_src;
	copy_region.dstOffset = offset_dest;
	copy_region.size = length;

	vkCmdCopyBuffer(*command_buffer_impl, *src_buffer_impl, *dest_buffer_impl, 1, &copy_region);
}

void vk_buffers_gpu_upload(RHI_COMMAND_BUFFER* const command_buffer, const RHI_BUFFER* const src_buffer,
	RHI_BUFFER* const gpu_buffer) {

	vk_buffers_gpu_upload_region(command_buffer, src_buffer, gpu_buffer, 0, 0, src_buffer->length);
}

void vk_buffers_gpu_download_region(RHI_COMMAND_BUFFER* const command_buffer, const RHI_BUFFER* const src_buffer,
	RHI_BUFFER* const gpu_buffer, const size_t offset_src,
	const size_t offset_dest, const size_t length) {

}

void vk_buffers_gpu_download(RHI_COMMAND_BUFFER* const command_buffer, const RHI_BUFFER* const src_buffer,
	RHI_BUFFER* const gpu_buffer) {
}

RHI_VOID_PTR vk_buffers_map_open(RHI_BUFFER* const buffer, const size_t offset,
	const size_t length) {

	return vk_memory_map_resource(buffer, offset, length);
}

void vk_buffers_map_close(RHI_BUFFER* const buffer, const size_t offset,
	const size_t length) {
    
	return vk_memory_unmap_resource(buffer, offset, length);
}

void vk_buffers_map_write(RHI_BUFFER* const buffer, const RHI_VOID_PTR data,
	const size_t offset, const size_t length) {

	RHI_VOID_PTR mapped = vk_buffers_map_open(buffer, offset,
		length);
	ASSERT_PTR(mapped);
	memcpy(mapped, data, length);
	vk_buffers_map_close(buffer, offset,
		length);
}

void vk_buffers_map_read(RHI_BUFFER* const buffer, RHI_VOID_PTR* const data,
	const size_t offset, const size_t length) {

	RHI_VOID_PTR mapped = vk_buffers_map_open(buffer, offset,
		length);
	memcpy(data, mapped, length);
	vk_buffers_map_close(buffer, offset,
		length);	
}

RHI_VIEW* vk_buffers_create_view(const RHI_VIEW_DESC* const desc) {

	ASSERT_PTR(desc);

	RHI_VIEW* result = nullptr;
	if (desc->type == shader_view_type_depth_stencil_target)
		result = buffers_create_dsv_vk(desc);
	else if (desc->type == shader_view_type_render_target)
		result = buffers_create_rtv_vk(desc);
	else
		result = buffers_create_cbv_srv_uav_vk(desc);

	ASSERT_PTR(result);
	return result;
}

void vk_buffers_destroy_buffer(RHI_BUFFER* const buffer) {

	vk_memory_destroy_buffer_resource(static_cast<VK_BUFFER*>(buffer));
}

void vk_buffers_destroy_texture(RHI_TEXTURE* const texture) {
	
	vk_memory_destroy_image_resource(static_cast<VK_TEXTURE*>(texture));
}

void vk_buffers_destroy_texture_view(RHI_VIEW* const view) {
	vk_memory_destroy_image_view_resource(static_cast<VK_TEXTURE_VIEW*>(view));
}

void vk_buffers_destroy_buffer_view(RHI_VIEW* const view) {
	vk_memory_destroy_buffer_view_resource(static_cast<VK_BUFFER_VIEW*>(view));
}