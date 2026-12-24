#include "dx12_buffers.hpp"
#include "dx12_command_buffer.hpp"
#include "dx12_memory.hpp"

RHI_BUFFER* buffers_create_2d_dx12(const RHI_BUFFER_DESC* const desc)
{
	ASSERT_PTR(desc);

	bool is_image = desc->type >= buffer_type_image_1d;
	if (is_image)
		return dx12_memory_create_image_resource(desc);
	return dx12_memory_create_buffer_resource(desc);
}

RHI_BUFFER* buffers_create_dx12(const RHI_BUFFER_DESC* const desc) {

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
	desc_2d.memory_pool = desc->memory_pool;
	return buffers_create_2d_dx12(&desc_2d);
}

static void buffers_create_dsv_from_handle_dx12(ID3D12Device* const i_device,
	ID3D12Resource* const i_resource,
	resource_format format,
	D3D12_CPU_DESCRIPTOR_HANDLE handle) {

	D3D12_DEPTH_STENCIL_VIEW_DESC dsvDesc = {};
	dsvDesc.Format = dx12_resource_format_type[format];
	dsvDesc.ViewDimension = D3D12_DSV_DIMENSION_TEXTURE2D;
	dsvDesc.Flags = D3D12_DSV_FLAG_NONE;
	i_device->CreateDepthStencilView(i_resource, &dsvDesc, handle);

}

static RHI_VIEW* buffers_create_dsv_dx12(const RHI_VIEW_DESC* const desc) {

	ASSERT_PTR(desc);
	ASSERT_PTR(desc->device);
	ASSERT_PTR(desc->buffer);
	ASSERT_PTR(desc->memory_descriptor_slot);

	ID3D12Device* i_device = *static_cast<DX_DEVICE*>(desc->device);
	ASSERT_PTR(i_device);

	ID3D12Resource* i_resource = *static_cast<DX_BUFFER*>(desc->buffer);
	ASSERT_PTR(i_resource);

	DX_VIEW* result = new DX_VIEW();
	ASSERT_PTR(result);

	buffers_create_dsv_from_handle_dx12(i_device, i_resource, desc->format,
		{ static_cast<const DX_MEMORY_DESCRIPTOR_SLOT*>(desc->memory_descriptor_slot)->cpu_handle });

	result->buffer = desc->buffer;
	result->type = desc->type;
	result->format = desc->format;
	result->mip_map_count = 1;
	result->memory_descriptor = desc->memory_descriptor_slot;
	return result;
}

static void buffers_create_rtv_from_handle_dx12(ID3D12Device* const i_device,
	ID3D12Resource* const i_resource,
	resource_format format,
	D3D12_CPU_DESCRIPTOR_HANDLE handle) {

	D3D12_RENDER_TARGET_VIEW_DESC rtv_desc = {};
	rtv_desc.Format = dx12_resource_format_type[format];
	rtv_desc.ViewDimension = D3D12_RTV_DIMENSION_TEXTURE2D;
	i_device->CreateRenderTargetView(i_resource, &rtv_desc, handle);
}

static RHI_VIEW* buffers_create_rtv_dx12(const RHI_VIEW_DESC* const desc) {

	ASSERT_PTR(desc);
	ASSERT_PTR(desc->device);
	ASSERT_PTR(desc->buffer);
	ASSERT_PTR(desc->memory_descriptor_slot);

	ID3D12Device* i_device = *static_cast<DX_DEVICE*>(desc->device);
	ASSERT_PTR(i_device);

	ID3D12Resource* i_resource = *static_cast<DX_BUFFER*>(desc->buffer);
	ASSERT_PTR(i_resource);

	DX_VIEW* result = new DX_VIEW();
	ASSERT_PTR(result);

	buffers_create_rtv_from_handle_dx12(i_device, i_resource,
		desc->format, { static_cast<const DX_MEMORY_DESCRIPTOR_SLOT*>(desc->memory_descriptor_slot)->cpu_handle });
	result->buffer = desc->buffer;
	result->type = desc->type;
	result->format = desc->format;
	result->mip_map_count = 1;
	result->memory_descriptor = desc->memory_descriptor_slot;
	return result;
}

static void buffers_create_cbv_srv_uav_from_handle_dx12(
	RHI_DEVICE* const device,
	RHI_BUFFER* const buffer,
	shader_view_type type,
	size_t buffer_length,
	size_t buffer_stride,
	resource_format format,
	size_t mip_maps_count,
	const RHI_MEMORY_DESCRIPTOR_SLOT* const slot,
	bool& is_texture) {

	ASSERT_PTR(device);
	ASSERT_PTR(buffer);
	ASSERT_PTR(slot);

	ID3D12Device* i_device = *static_cast<DX_DEVICE*>(device);
	ASSERT_PTR(i_device);

	ID3D12Resource* i_resource = *static_cast<DX_BUFFER*>(buffer);
	ASSERT_PTR(i_resource);

	is_texture = false;

	if (type == shader_view_type_constant_buffer) {
		D3D12_CONSTANT_BUFFER_VIEW_DESC cbv_desc = {};
		cbv_desc.BufferLocation = i_resource->GetGPUVirtualAddress();
		cbv_desc.SizeInBytes = static_cast<UINT>(buffer_length); // MUST BE ALIGNED
		dx12_memory_write_constant_buffer_descriptor_slot(i_device, slot, &cbv_desc);
	}
	else if (type == shader_view_type_rw_buffer) {
		D3D12_UNORDERED_ACCESS_VIEW_DESC uav_desc = {};
		uav_desc.Format = dx12_resource_format_type[format];
		uav_desc.ViewDimension = D3D12_UAV_DIMENSION_BUFFER;
		uav_desc.Buffer.FirstElement = 0;
		uav_desc.Buffer.NumElements = static_cast<UINT>(buffer_length / buffer_stride);
		uav_desc.Buffer.StructureByteStride = 0;
		uav_desc.Buffer.Flags = D3D12_BUFFER_UAV_FLAG_NONE;
		dx12_memory_write_buffer_descriptor_slot(i_device, i_resource, slot, &uav_desc);
	}
	else if (type == shader_view_type_read_only_buffer) {
		D3D12_SHADER_RESOURCE_VIEW_DESC srv_desc = {};
		srv_desc.Format = dx12_resource_format_type[format];
		srv_desc.ViewDimension = D3D12_SRV_DIMENSION_BUFFER;
		srv_desc.Shader4ComponentMapping =
			D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
		srv_desc.Buffer.FirstElement = 0;
		srv_desc.Buffer.NumElements = static_cast<UINT>(buffer_length / buffer_stride);
		srv_desc.Buffer.StructureByteStride = (srv_desc.Format == DXGI_FORMAT_UNKNOWN) ? static_cast<UINT>(buffer_stride) : 0;
		srv_desc.Buffer.Flags = D3D12_BUFFER_SRV_FLAG_NONE;
		dx12_write_memory_read_only_buffer_descriptor_slot(i_device, i_resource, slot, &srv_desc);
	}
	else if (type == shader_view_type_rw_texture_buffer) {
		D3D12_UNORDERED_ACCESS_VIEW_DESC uav_desc = {};
		uav_desc.Format = dx12_resource_format_type[format];
		uav_desc.ViewDimension = D3D12_UAV_DIMENSION_TEXTURE2D;
		//	uav_desc.Buffer.FirstElement = 0;
		//	uav_desc.Buffer.NumElements = static_cast<UINT>(buffer_length);
		//	uav_desc.Buffer.StructureByteStride = 0;
		//	uav_desc.Buffer.Flags = D3D12_BUFFER_UAV_FLAG_NONE;
		dx12_memory_write_image_descriptor_slot(i_device, i_resource, slot, &uav_desc);

		is_texture = true;
	}
	else if (type == shader_view_type_read_only_texture_buffer) {
		D3D12_SHADER_RESOURCE_VIEW_DESC srv_desc = {};
		srv_desc.Format = dx12_resource_format_type[format];
		srv_desc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
		srv_desc.Shader4ComponentMapping =
			D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
		srv_desc.Texture2D.MipLevels = static_cast<UINT>(mip_maps_count);
		srv_desc.Texture1D.MostDetailedMip = 0;
		dx12_write_memory_read_only_image_descriptor_slot(i_device, i_resource, slot, &srv_desc);

		is_texture = true;
	}
	else if (type == shader_view_type_bvh_buffer) {
		D3D12_SHADER_RESOURCE_VIEW_DESC srv_desc = {};
		srv_desc.ViewDimension =
			D3D12_SRV_DIMENSION_RAYTRACING_ACCELERATION_STRUCTURE;
		srv_desc.Shader4ComponentMapping =
			D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
		srv_desc.RaytracingAccelerationStructure.Location =
			i_resource->GetGPUVirtualAddress();
		dx12_memory_write_acceleration_structure_descriptor_slot(i_device, slot, &srv_desc);
	}
}

static RHI_VIEW* buffers_create_cbv_srv_uav_dx12(const RHI_VIEW_DESC* const desc) {

	ASSERT_PTR(desc);

	bool is_texture;
	buffers_create_cbv_srv_uav_from_handle_dx12(desc->device,
		desc->buffer,
		desc->type,
		desc->buffer->length,
		desc->buffer->stride,
		desc->format,
		desc->mip_maps_count,
		desc->memory_descriptor_slot,
		is_texture);

	DX_VIEW* result = (is_texture) 
		? result = new DX_TEXTURE_VIEW()
		: result = new DX_BUFFER_VIEW();

	ASSERT_PTR(result);
	result->buffer = desc->buffer;
	result->type = desc->type;
	result->format = desc->format;
	result->mip_map_count = desc->mip_maps_count;
	result->memory_descriptor = desc->memory_descriptor_slot;
	return result;
}

RHI_BUFFER* dx12_buffers_create_linear(const RHI_BUFFER_DESC* const desc) {
	ASSERT_PTR(desc);
	if (desc->memory_type == buffer_memory_type_gpu_upload && desc->device->mappeable_gpu_memory == false)
		throw std::runtime_error("[DX12] GPU Upload Heap not supported on this device. Use Staging Buffer instead.");
	return buffers_create_dx12(desc);
}

RHI_BUFFER* dx12_buffers_create_2d(const RHI_BUFFER_DESC* const desc) {
	return buffers_create_2d_dx12(desc);
}

RHI_BUFFER* dx12_buffers_create_constant(const RHI_BUFFER_DESC* const desc) {
	return buffers_create_dx12(desc);
}

RHI_BUFFER* dx12_buffers_create_indices(const RHI_INDEX_BUFFER_DESC* const desc) {

	ASSERT_PTR(desc);
	ASSERT_PTR(desc->device);

	RHI_BUFFER_DESC ib_desc;
	ib_desc.device = desc->device;
	ib_desc.length = desc->count * desc->stride;
	ib_desc.memory_type = desc->memory_type;
	ib_desc.type = desc->type;
	ib_desc.format = desc->format;
	ib_desc.mips = 1;
	ib_desc.stride = desc->stride;
	ib_desc.memory_pool = desc->memory_pool;
	return buffers_create_dx12(&ib_desc);
}

RHI_BUFFER* dx12_buffers_create_vertices(const RHI_VERTEX_BUFFER_DESC* const desc) {

	ASSERT_PTR(desc);
	ASSERT_PTR(desc->device);

	// overwrite desc to match must have index buffer requeriments
	RHI_BUFFER_DESC vb_desc;
	vb_desc.device = desc->device;
	vb_desc.length = desc->count * desc->stride;
	vb_desc.memory_type = desc->memory_type;
	vb_desc.type = desc->type;
	vb_desc.format = desc->format;
	vb_desc.mips = 1;
	vb_desc.stride = desc->stride;
	vb_desc.memory_pool = desc->memory_pool;
	return buffers_create_dx12(&vb_desc);
}

RHI_BUFFER* dx12_buffers_create_depth(const RHI_BUFFER_DESC* const desc)
{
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
	db_desc_mutable.memory_pool = desc->memory_pool;
	return buffers_create_2d_dx12(&db_desc_mutable);
}

void dx12_buffers_copy_buffer_region(RHI_COMMAND_BUFFER* const command_buffer, const RHI_BUFFER* const src_buffer,
	size_t offset_src, RHI_BUFFER* const dest_buffer,
	size_t offset_dest, size_t length)
{
	ASSERT_PTR(command_buffer);
	ASSERT_PTR(src_buffer);
	ASSERT_PTR(dest_buffer);

	static_cast<ID3D12GraphicsCommandList*>(
		*static_cast<DX_COMMAND_BUFFER*>(command_buffer))->CopyBufferRegion(
			*static_cast<DX_BUFFER*>(dest_buffer), offset_dest,
			*static_cast<const DX_BUFFER*>(src_buffer), offset_src, length
		);
}

void dx12_buffers_copy_buffer(RHI_COMMAND_BUFFER* const command_buffer, const RHI_BUFFER* const src_buffer,
	RHI_BUFFER* const dest_buffer) {

	ASSERT_PTR(command_buffer);
	ASSERT_PTR(src_buffer);
	ASSERT_PTR(dest_buffer);

	static_cast<ID3D12GraphicsCommandList*>(
		*static_cast<DX_COMMAND_BUFFER*>(command_buffer))->CopyResource(
			*static_cast<DX_BUFFER*>(dest_buffer),
			*static_cast<const DX_BUFFER*>(src_buffer)
		);
}

void dx12_buffers_gpu_upload_region(RHI_COMMAND_BUFFER* const command_buffer, const RHI_BUFFER* const src_buffer,
	RHI_BUFFER* const dest_buffer, const size_t offset_src,
	const size_t offset_dest, const size_t length)
{
	ASSERT_PTR(command_buffer);
	ASSERT_PTR(src_buffer);
	ASSERT_PTR(dest_buffer);

	dx12_buffers_copy_buffer_region(command_buffer, src_buffer,
		offset_src, dest_buffer, offset_dest, length);
}


void dx12_buffers_gpu_upload(RHI_COMMAND_BUFFER* const command_buffer, const RHI_BUFFER* const src_buffer, 
	RHI_BUFFER* const dest_buffer)
{
	ASSERT_PTR(command_buffer);
	ASSERT_PTR(src_buffer);
	ASSERT_PTR(dest_buffer);

	ID3D12GraphicsCommandList* i_command_buffer = static_cast<ID3D12GraphicsCommandList*>(*static_cast<DX_COMMAND_BUFFER*>(command_buffer));
	ASSERT_PTR(i_command_buffer);
	const DX_BUFFER* src = static_cast<const DX_BUFFER*>(src_buffer);
	DX_BUFFER* dest = static_cast<DX_BUFFER*>(dest_buffer);

	dx12_buffers_copy_buffer(command_buffer, src,
		dest);
}

void dx12_buffers_gpu_download_region(RHI_COMMAND_BUFFER* const command_buffer, const RHI_BUFFER* const src_buffer,
	RHI_BUFFER* const dest_buffer, const size_t offset_src,
	const size_t offset_dest, const size_t length)
{

	ASSERT_PTR(command_buffer);
	ASSERT_PTR(src_buffer);
	ASSERT_PTR(dest_buffer);

	DX_BUFFER* src = const_cast<DX_BUFFER*>(static_cast<const DX_BUFFER*>(src_buffer));
	DX_BUFFER* dest = static_cast<DX_BUFFER*>(dest_buffer);

	dx12_buffers_copy_buffer_region(command_buffer, *src,
		offset_src, *dest, offset_dest, length);
}

void dx12_buffers_gpu_download(RHI_COMMAND_BUFFER* const command_buffer, const RHI_BUFFER* const src_buffer,
	RHI_BUFFER* const dest_buffer)
{

	ASSERT_PTR(command_buffer);
	ASSERT_PTR(src_buffer);
	ASSERT_PTR(dest_buffer);

	DX_BUFFER* src = const_cast<DX_BUFFER*>(static_cast<const DX_BUFFER*>(src_buffer));
	DX_BUFFER* dest = static_cast<DX_BUFFER*>(dest_buffer);

	dx12_buffers_copy_buffer(command_buffer, *src, *dest);
}

RHI_VOID_PTR dx12_buffers_map_open(RHI_BUFFER* const buffer, const size_t offset,
	const size_t length)
{
	ASSERT_PTR(buffer);

	ID3D12Resource* i_buffer = *static_cast<const DX_BUFFER*>(buffer);
	D3D12_RANGE range{
		.Begin = offset,
		.End = offset+length};

	RHI_VOID_PTR mapped = nullptr;	
	ASSERT_HRESULT_SUCCESS(i_buffer->Map(0, &range, &mapped));
	ASSERT_PTR(mapped);
	
	return static_cast<uint8_t*>(mapped) + offset;
}

void dx12_buffers_map_close(RHI_BUFFER* const buffer, const size_t offset,
	const size_t length)
{

	ASSERT_PTR(buffer);

	ID3D12Resource* i_buffer = *static_cast<const DX_BUFFER*>(buffer);
	D3D12_RANGE range{
		.Begin = offset,
		.End = offset + length };
	i_buffer->Unmap(0, &range);
}

void dx12_buffers_map_write(RHI_BUFFER* const src_buffer, const RHI_VOID_PTR data,
	const size_t offset, const size_t length)
{
	RHI_VOID_PTR mapped = dx12_buffers_map_open(src_buffer, offset,
		length);
	memcpy(mapped, data, length);
	dx12_buffers_map_close(src_buffer, offset,
		length);
}

void dx12_buffers_map_read(RHI_BUFFER* const buffer, RHI_VOID_PTR* const data,
	const size_t offset, const size_t length)
{
	RHI_VOID_PTR mapped = dx12_buffers_map_open(buffer, offset,
		length);
	memcpy(data, mapped, length);
	dx12_buffers_map_close(buffer, offset,
		length);
}

RHI_VIEW* dx12_buffers_create_view(const RHI_VIEW_DESC* const desc) {

	ASSERT_PTR(desc);

	RHI_VIEW* result = nullptr;
	if (desc->type == shader_view_type_depth_stencil_target)
		result = buffers_create_dsv_dx12(desc);
	else if (desc->type == shader_view_type_render_target)
		result = buffers_create_rtv_dx12(desc);
	else
		result = buffers_create_cbv_srv_uav_dx12(desc);

	ASSERT_PTR(result);
	return result;
}

void dx12_buffers_destroy_buffer(RHI_BUFFER* const buffer) {

	dx12_memory_destroy_buffer_resource(static_cast<DX_BUFFER*>(buffer));
}

void dx12_buffers_destroy_texture(RHI_TEXTURE* const texture) {

	dx12_memory_destroy_image_resource(static_cast<DX_TEXTURE_2D*>(texture));
}
