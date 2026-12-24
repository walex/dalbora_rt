#include "dx12_memory.hpp"
#include "dx12_factory.hpp"
#include "D3D12MemAlloc.h"

static D3D12MA::Allocator* g_dx12_allocator = nullptr;

void memory_set_allocator_create_info_d3d12(
    D3D12MA::ALLOCATOR_DESC& out_desc,
    ID3D12Device* device,
    IDXGIAdapter* adapter)
{
    out_desc = {};
    out_desc.pDevice = device;
    out_desc.pAdapter = adapter;
    out_desc.Flags = D3D12MA::ALLOCATOR_FLAG_NONE;
    // out_desc.PreferredBlockSize = 0; // 0 => default de D3D12MA
}

static void get_memory_flags_d3d12(
    buffer_memory_type memory_type,
    buffer_type type,
    resource_flags res_flags,
    D3D12_RESOURCE_FLAGS& out_res_flags,
    D3D12MA::ALLOCATION_FLAGS& out_alloc_flags,
    D3D12_HEAP_TYPE& out_heap_type)
{
    out_res_flags = D3D12_RESOURCE_FLAG_NONE;
    out_alloc_flags = D3D12MA::ALLOCATION_FLAG_NONE;
    out_heap_type = D3D12_HEAP_TYPE_DEFAULT;

    switch (memory_type)
    {
    case buffer_memory_type_gpu:
        out_heap_type = D3D12_HEAP_TYPE_DEFAULT;
        break;
    case buffer_memory_type_gpu_upload:
        out_heap_type = D3D12_HEAP_TYPE_GPU_UPLOAD;
        break;
    case buffer_memory_type_cpu_to_gpu:
        out_heap_type = D3D12_HEAP_TYPE_UPLOAD;
        break;
    case buffer_memory_type_gpu_to_cpu:
        out_heap_type = D3D12_HEAP_TYPE_READBACK;
        break;
    default:
        ASSERT_EXPR(false, "Invalid buffer memory type.");
        break;
    }

    switch (type)
    {
    case buffer_type_rt_accel_struct:
        out_res_flags |= (D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS | D3D12_RESOURCE_FLAG_RAYTRACING_ACCELERATION_STRUCTURE);
        out_alloc_flags |= D3D12MA::ALLOCATION_FLAG_COMMITTED;
        break;
    case buffer_type_linear:
    case buffer_type_shader_binding_table:
        break;
    default:
        ASSERT_EXPR(false, "Invalid buffer type.");
        break;
    }

    if ((res_flags & resource_flags_shader_read_write) == resource_flags_shader_read_write)
    {
        out_res_flags |= D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS;
    }
}

static D3D12MA::Pool* extract_pool_d3d12(RHI_MEMORY_POOL* pool_handle)
{
    if (!pool_handle)
        return nullptr;

    DX_MEMORY_POOL* pool_impl = static_cast<DX_MEMORY_POOL*>(pool_handle);
    return static_cast<D3D12MA::Pool*>(*pool_impl);
}

static void configure_allocation_desc_d3d12(
    const RHI_BUFFER_DESC* const desc,
    D3D12_HEAP_TYPE fallback_heap_type,
    D3D12MA::ALLOCATION_FLAGS flags,
    D3D12MA::ALLOCATION_DESC& out_alloc_desc)
{
    out_alloc_desc = {};
    out_alloc_desc.Flags = flags;

    D3D12MA::Pool* custom_pool = extract_pool_d3d12(desc->memory_pool);
    if (custom_pool != nullptr)
    {
        out_alloc_desc.CustomPool = custom_pool;
        out_alloc_desc.HeapType = D3D12_HEAP_TYPE_DEFAULT; // Ignorado cuando CustomPool != nullptr

        // Pools con BlockSize != 0 no admiten ALLOCATION_FLAG_COMMITTED.
        const D3D12MA::POOL_DESC pool_desc = custom_pool->GetDesc();
        if (pool_desc.BlockSize != 0)
        {
            out_alloc_desc.Flags &= ~D3D12MA::ALLOCATION_FLAG_COMMITTED;
        }
    }
    else
    {
        out_alloc_desc.HeapType = fallback_heap_type;
    }
}

static DX_BUFFER* memory_create_resource_buffer_d3d12(const RHI_BUFFER_DESC* const desc)
{
    ASSERT_PTR(g_dx12_allocator);
    ASSERT_PTR(desc);
    ASSERT_PTR(desc->device);
    ASSERT_EXPR(desc->length > 0, "Buffer length must be greater than 0.");

    D3D12_RESOURCE_FLAGS res_flags = D3D12_RESOURCE_FLAG_NONE;
    D3D12MA::ALLOCATION_FLAGS alloc_flags = D3D12MA::ALLOCATION_FLAG_NONE;
    D3D12_HEAP_TYPE heap_type = D3D12_HEAP_TYPE_DEFAULT;
    get_memory_flags_d3d12(desc->memory_type, desc->type, desc->resource_flags, res_flags, alloc_flags, heap_type);

    D3D12_RESOURCE_DESC1 buf_desc{};
    buf_desc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
    buf_desc.Alignment = 0;
    buf_desc.Width = static_cast<UINT64>(desc->length);
    buf_desc.Height = 1;
    buf_desc.DepthOrArraySize = 1;
    buf_desc.MipLevels = 1;
    buf_desc.Format = DXGI_FORMAT_UNKNOWN;
    buf_desc.SampleDesc.Count = 1;
    buf_desc.SampleDesc.Quality = 0;
    buf_desc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
    buf_desc.Flags = res_flags;

    D3D12MA::ALLOCATION_DESC alloc_desc{};
    configure_allocation_desc_d3d12(desc, heap_type, alloc_flags, alloc_desc);

    D3D12MA::Allocation* buffer_alloc = nullptr;
    ID3D12Resource* d3d_resource = nullptr;

    HRESULT hr = g_dx12_allocator->CreateResource3(
        &alloc_desc,
        &buf_desc,
        D3D12_BARRIER_LAYOUT_UNDEFINED,
        nullptr,
        0,
        nullptr,
        &buffer_alloc,
        IID_PPV_ARGS(&d3d_resource));

    ASSERT_EXPR(SUCCEEDED(hr), "Failed to create D3D12 buffer");

    DX_BUFFER* buffer_impl = new DX_BUFFER();
    ASSERT_PTR(buffer_impl);
    buffer_impl->length = desc->length;
    buffer_impl->format = desc->format;
    buffer_impl->stride = desc->stride;
    buffer_impl->type = desc->type;
    buffer_impl->memory_type = desc->memory_type;
    buffer_impl->allocation = buffer_alloc;
    buffer_impl->set_handle(d3d_resource);
    return buffer_impl;
}

static RHI_BUFFER* memory_create_resource_image_d3d12(const RHI_BUFFER_DESC* const desc)
{
    ASSERT_PTR(g_dx12_allocator);
    ASSERT_PTR(desc);
    ASSERT_PTR(desc->device);

    D3D12_RESOURCE_DIMENSION dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
    D3D12_RESOURCE_FLAGS res_flags = D3D12_RESOURCE_FLAG_NONE;
    D3D12MA::ALLOCATION_FLAGS alloc_flags = D3D12MA::ALLOCATION_FLAG_NONE;
    D3D12_HEAP_TYPE heap_type = D3D12_HEAP_TYPE_DEFAULT;
    D3D12_BARRIER_LAYOUT initial_state = D3D12_BARRIER_LAYOUT_UNDEFINED;
    buffer_type type = desc->type;

    switch (desc->memory_type)
    {
    case buffer_memory_type_gpu:
        heap_type = D3D12_HEAP_TYPE_DEFAULT;
        break;
    case buffer_memory_type_gpu_upload:
        heap_type = D3D12_HEAP_TYPE_GPU_UPLOAD;
        break;
    default:
        ASSERT_EXPR(false, "Invalid texture memory type.");
        break;
    }

    std::unique_ptr<D3D12_CLEAR_VALUE> clear_color;

    switch (desc->type)
    {
    case buffer_type_depth_stencil:
        dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
        res_flags |= D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL;
        alloc_flags |= D3D12MA::ALLOCATION_FLAG_COMMITTED;
        type = buffer_type_image_2d;
		initial_state = D3D12_BARRIER_LAYOUT_DEPTH_STENCIL_WRITE;
        clear_color = std::make_unique<D3D12_CLEAR_VALUE>();
		clear_color->Format = dx12_resource_format_type[desc->format];
        clear_color->Color[0] = desc->clear_color[0];
        clear_color->Color[1] = desc->clear_color[1];
        clear_color->Color[2] = desc->clear_color[2];
        clear_color->Color[3] = desc->clear_color[3];
        clear_color->DepthStencil.Depth = desc->depth_value;
        clear_color->DepthStencil.Stencil = desc->stencil_value;
        break;
    case buffer_type_image_1d:
        dimension = D3D12_RESOURCE_DIMENSION_TEXTURE1D;
        break;
    case buffer_type_image_2d:
        dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
        break;
    case buffer_type_image_3d:
        dimension = D3D12_RESOURCE_DIMENSION_TEXTURE3D;
        break;
    default:
        ASSERT_EXPR(false, "Invalid texture usage.");
        break;
    }

    if ((desc->resource_flags & resource_flags_render_target) == resource_flags_render_target)
    {
        ASSERT_EXPR(desc->type == buffer_type_image_2d, "Invalid buffer type for render target");
        res_flags |= D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET;
        alloc_flags |= D3D12MA::ALLOCATION_FLAG_COMMITTED;
    }

    if ((desc->resource_flags & resource_flags_shader_read_write) == resource_flags_shader_read_write)
    {
        res_flags |= D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS;
    }

    const UINT16 mip_levels = desc->mips > 0 ? static_cast<UINT16>(desc->mips) : 1;

    D3D12_RESOURCE_DESC1 tex_desc{};
    tex_desc.Dimension = dimension;
    tex_desc.Alignment = 0;
    tex_desc.Width = static_cast<UINT64>(desc->width);
    tex_desc.Height = static_cast<UINT>(desc->height);
    tex_desc.DepthOrArraySize = (dimension == D3D12_RESOURCE_DIMENSION_TEXTURE3D)
        ? static_cast<UINT16>(desc->depth)
        : 1;
    tex_desc.MipLevels = mip_levels;
    tex_desc.Format = dx12_resource_format_type[desc->format];
    tex_desc.SampleDesc.Count = 1;
    tex_desc.SampleDesc.Quality = 0;
    tex_desc.Layout = D3D12_TEXTURE_LAYOUT_UNKNOWN;
    tex_desc.Flags = res_flags;

    D3D12MA::ALLOCATION_DESC alloc_desc{};
    configure_allocation_desc_d3d12(desc, heap_type, alloc_flags, alloc_desc);

    D3D12MA::Allocation* image_alloc = nullptr;
    ID3D12Resource* d3d_resource = nullptr;

    HRESULT hr = g_dx12_allocator->CreateResource3(
        &alloc_desc,
        &tex_desc,
        initial_state,
        clear_color ? clear_color.get() : nullptr,
        0,
        nullptr,
        &image_alloc,
        IID_PPV_ARGS(&d3d_resource));

    ASSERT_EXPR(SUCCEEDED(hr), "Failed to create D3D12 texture");

    DX_TEXTURE_2D* tex_impl = new DX_TEXTURE_2D();
    ASSERT_PTR(tex_impl);
    tex_impl->length = desc->length;
    tex_impl->format = desc->format;
    tex_impl->stride = desc->stride;
    tex_impl->type = desc->type;
    tex_impl->allocation = image_alloc;
    tex_impl->set_handle(d3d_resource);
    return tex_impl;
}

uint32_t dx12_memory_get_api_version()
{
    return D3D12_SDK_VERSION;
}

void dx12_memory_end_allocators()
{
    if (g_dx12_allocator != nullptr)
    {
        g_dx12_allocator->Release();
        g_dx12_allocator = nullptr;
    }
}

void dx12_memory_init_allocators(const DX_DEVICE* device)
{
    ASSERT_PTR(device);
    ID3D12Device* i_device = *device;
	ASSERT_PTR(i_device);

    LUID adapterLuid = i_device->GetAdapterLuid();

    Microsoft::WRL::ComPtr<IDXGIAdapter> adapter;
    HRESULT hr = dx12_factory_get()->EnumAdapterByLuid(adapterLuid, IID_PPV_ARGS(&adapter));

    ASSERT_HRESULT_SUCCESS(hr, "Device adapter not found");
    ASSERT_PTR(adapter.Get(), "Device adapter returned id null");

    dx12_memory_end_allocators();

    D3D12MA::ALLOCATOR_DESC desc{};
    memory_set_allocator_create_info_d3d12(desc, i_device, adapter.Get());

    hr = D3D12MA::CreateAllocator(&desc, &g_dx12_allocator);
    ASSERT_EXPR(SUCCEEDED(hr) && g_dx12_allocator != nullptr, "Cannot create D3D12MA allocator.");
}

D3D12_DESCRIPTOR_HEAP_TYPE dx12_memory_map_descriptor_heap_type(memory_descriptor_type heap_type)
{
    switch (heap_type)
    {
	case memory_descriptor_type_buffer:
        return D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;
	case memory_descriptor_type_sampler:
        return D3D12_DESCRIPTOR_HEAP_TYPE_SAMPLER;
	case memory_descriptor_type_rtv:
        return D3D12_DESCRIPTOR_HEAP_TYPE_RTV;
	case memory_descriptor_type_dsv:
        return D3D12_DESCRIPTOR_HEAP_TYPE_DSV;
	default:
        throw std::runtime_error("heap type not supported");
    }
	}

void dx12_memory_calculate_max_descriptor_layout_properties(
    const DX_DEVICE* device,
    const memory_descriptor_type heap_type,
    size_t* slots_stride_out,
    size_t* slot_alignment_out)
{
    ASSERT_PTR(device);
    ASSERT_PTR(slots_stride_out);
    ASSERT_PTR(slot_alignment_out);

    ID3D12Device* i_device = *device;
    ASSERT_PTR(i_device);

    D3D12_DESCRIPTOR_HEAP_TYPE dx_heap_type = dx12_memory_map_descriptor_heap_type(heap_type);
    const UINT stride = i_device->GetDescriptorHandleIncrementSize(dx_heap_type);
    *slots_stride_out = static_cast<size_t>(stride);
    *slot_alignment_out = static_cast<size_t>(stride);
}

RHI_MEMORY_DESCRIPTOR_TABLE* memory_resource_descriptor_table_d3d12(
    const DX_DEVICE* const device_impl,
    const memory_descriptor_type heap_type,
    const size_t slots_count)
{
    ASSERT_PTR(device_impl);
    ID3D12Device* i_device = *device_impl;
    ASSERT_PTR(i_device);

    const D3D12_DESCRIPTOR_HEAP_TYPE d3d_heap_type = dx12_memory_map_descriptor_heap_type(heap_type);
    const bool shader_visible =
        (d3d_heap_type == D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV) ||
        (d3d_heap_type == D3D12_DESCRIPTOR_HEAP_TYPE_SAMPLER);

    D3D12_DESCRIPTOR_HEAP_DESC heap_desc{};
    heap_desc.Type = d3d_heap_type;
    heap_desc.NumDescriptors = static_cast<UINT>(slots_count);
    heap_desc.Flags = shader_visible
		? D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE
        : D3D12_DESCRIPTOR_HEAP_FLAG_NONE;
    heap_desc.NodeMask = 0;

    ID3D12DescriptorHeap* heap = nullptr;
    HRESULT hr = i_device->CreateDescriptorHeap(&heap_desc, IID_PPV_ARGS(&heap));
    ASSERT_EXPR(SUCCEEDED(hr) && heap != nullptr, "Error creating D3D12 Descriptor Heap");

    size_t slot_stride = 0;
    size_t slot_alignment = 0;
    dx12_memory_calculate_max_descriptor_layout_properties(device_impl, heap_type, &slot_stride, &slot_alignment);

    DX_MEMORY_DESCRIPTOR* result = new DX_MEMORY_DESCRIPTOR();
    ASSERT_PTR(result);
    result->set_handle(heap);
    result->type = heap_type;
    result->descriptor_count = slots_count;
    result->descriptor_size = slot_stride;
    result->descriptor_alignment = slot_alignment;
    result->descriptor_capacity = slot_stride * slots_count;
    result->cpu_handle = heap->GetCPUDescriptorHandleForHeapStart().ptr;
    result->gpu_handle = shader_visible
        ? heap->GetGPUDescriptorHandleForHeapStart().ptr
        : 0;
	return result;
}

RHI_MEMORY_DESCRIPTOR_TABLE* dx12_memory_create_descriptor_table(const RHI_MEMORY_DESCRIPTOR_TABLE_DESC* const desc)
{
	ASSERT_PTR(desc);
	ASSERT_PTR(desc->device);
    return memory_resource_descriptor_table_d3d12(
        static_cast<const DX_DEVICE*>(desc->device),
        desc->descriptor_desc.type,
        desc->descriptor_desc.count);
}

RHI_MEMORY_DESCRIPTOR_SLOT* dx12_memory_get_descriptor_table_slot(
    const RHI_MEMORY_DESCRIPTOR_TABLE* const heap,
    const size_t index)
{
	ASSERT_PTR(heap);
    ASSERT_EXPR(index < heap->descriptor_count);

    DX_MEMORY_DESCRIPTOR* heap_impl = static_cast<DX_MEMORY_DESCRIPTOR*>(const_cast<RHI_MEMORY_DESCRIPTOR_TABLE*>(heap));

	DX_MEMORY_DESCRIPTOR_SLOT* result = new DX_MEMORY_DESCRIPTOR_SLOT();
	ASSERT_PTR(result);
	result->slot_id = index;
    result->descriptor_size = heap_impl->descriptor_size;
    result->descriptor_alignment = heap_impl->descriptor_alignment;
	result->descriptor_count = 1;
    result->cpu_handle = heap_impl->cpu_handle + (index * heap_impl->descriptor_size);
    result->gpu_handle = (heap_impl->gpu_handle != 0)
        ? (heap_impl->gpu_handle + (index * heap_impl->descriptor_size))
        : 0;
	return result;
}

bool dx12_memory_find_device_memory_type(const DX_DEVICE* const device_impl, const buffer_memory_type memory_type) {

	switch (memory_type) {
	case buffer_memory_type_gpu:
	case buffer_memory_type_cpu_to_gpu:
	case buffer_memory_type_gpu_to_cpu:
		return true;
	case buffer_memory_type_gpu_upload: {
		ASSERT_PTR(device_impl);
		ID3D12Device* i_device = *device_impl;
		ASSERT_PTR(i_device);
		D3D12_FEATURE_DATA_D3D12_OPTIONS16 options16 = {};
		ASSERT_HRESULT_SUCCESS(i_device->CheckFeatureSupport(
			D3D12_FEATURE_D3D12_OPTIONS16,
			&options16,
			sizeof(options16)
		));
		return options16.GPUUploadHeapSupported;
	}
	default:
		return false;
	}
}

void dx12_memory_write_uniform_buffer_descriptor_slot(
    ID3D12Device* const i_device,
    const RHI_MEMORY_DESCRIPTOR_SLOT* const slot,
    const D3D12_CONSTANT_BUFFER_VIEW_DESC* const cbv_desc)
{
    ASSERT_PTR(i_device);
    ASSERT_PTR(slot);
    ASSERT_PTR(cbv_desc);

    D3D12_CPU_DESCRIPTOR_HANDLE cpu_handle{ static_cast<SIZE_T>(slot->cpu_handle) };
    i_device->CreateConstantBufferView(cbv_desc, cpu_handle);
}

void dx12_memory_write_buffer_descriptor_slot(
    ID3D12Device* const i_device,
    ID3D12Resource* const i_resource,
    const RHI_MEMORY_DESCRIPTOR_SLOT* const slot,
    const D3D12_UNORDERED_ACCESS_VIEW_DESC* const uav_desc) {

    ASSERT_PTR(i_device);
    ASSERT_PTR(i_resource);
    ASSERT_PTR(slot);
    ASSERT_PTR(uav_desc);

    D3D12_CPU_DESCRIPTOR_HANDLE cpu_handle{ static_cast<SIZE_T>(slot->cpu_handle) };
    i_device->CreateUnorderedAccessView(i_resource, nullptr, uav_desc, cpu_handle);
}

void dx12_write_memory_read_only_buffer_descriptor_slot(
    ID3D12Device* const i_device,
    ID3D12Resource* const i_resource,
    const RHI_MEMORY_DESCRIPTOR_SLOT* const slot,
    const D3D12_SHADER_RESOURCE_VIEW_DESC* const srv_desc) {

    ASSERT_PTR(i_device);
    ASSERT_PTR(i_resource);
    ASSERT_PTR(slot);
    ASSERT_PTR(srv_desc);

    D3D12_CPU_DESCRIPTOR_HANDLE cpu_handle{ static_cast<SIZE_T>(slot->cpu_handle) };
    i_device->CreateShaderResourceView(i_resource, srv_desc, cpu_handle);
}

void dx12_write_memory_read_only_image_descriptor_slot(
    ID3D12Device* const i_device,
    ID3D12Resource* const i_resource,
    const RHI_MEMORY_DESCRIPTOR_SLOT* const slot,
    const D3D12_SHADER_RESOURCE_VIEW_DESC* const srv_desc) {

    ASSERT_PTR(i_device);
    ASSERT_PTR(i_resource);
    ASSERT_PTR(slot);
    ASSERT_PTR(srv_desc);

    D3D12_CPU_DESCRIPTOR_HANDLE cpu_handle{ static_cast<SIZE_T>(slot->cpu_handle) };
    i_device->CreateShaderResourceView(i_resource, srv_desc, cpu_handle);
}

void dx12_memory_write_image_descriptor_slot(
    ID3D12Device* const i_device,
    ID3D12Resource* const i_resource,
    const RHI_MEMORY_DESCRIPTOR_SLOT* const slot,
    const D3D12_UNORDERED_ACCESS_VIEW_DESC* const uav_desc)
{
    ASSERT_PTR(i_device);
    ASSERT_PTR(i_resource);
    ASSERT_PTR(slot);
    ASSERT_PTR(uav_desc);

    D3D12_CPU_DESCRIPTOR_HANDLE cpu_handle{ static_cast<SIZE_T>(slot->cpu_handle) };
    i_device->CreateUnorderedAccessView(i_resource, nullptr, uav_desc, cpu_handle);
}

void dx12_memory_write_constant_buffer_descriptor_slot(
    ID3D12Device* const i_device,
    const RHI_MEMORY_DESCRIPTOR_SLOT* const slot,
    const D3D12_CONSTANT_BUFFER_VIEW_DESC* cbv_desc)
{
    dx12_memory_write_uniform_buffer_descriptor_slot(i_device, slot, cbv_desc);
}

void dx12_memory_write_acceleration_structure_descriptor_slot(
    ID3D12Device* const i_device,
    const RHI_MEMORY_DESCRIPTOR_SLOT* const slot,
    const D3D12_SHADER_RESOURCE_VIEW_DESC* const srv_desc)
{
    ASSERT_PTR(i_device);
    ASSERT_PTR(slot);
    ASSERT_PTR(srv_desc);

    D3D12_CPU_DESCRIPTOR_HANDLE cpu_handle{ static_cast<SIZE_T>(slot->cpu_handle) };
    i_device->CreateShaderResourceView(nullptr, srv_desc, cpu_handle);
}

static void dx12_memory_destroy_vma_resource(RHI_BUFFER* const buffer) {

    ASSERT_PTR(buffer);
    DX_BUFFER* buffer_impl = static_cast<DX_BUFFER*>(buffer);
    ID3D12Resource* resource = *buffer_impl;
    auto* alloc = static_cast<D3D12MA::Allocation*>(buffer_impl->allocation);
    if (alloc) alloc->Release();
}

void dx12_memory_destroy_buffer_resource(RHI_BUFFER* const buffer)
{
	dx12_memory_destroy_vma_resource(buffer);
}

void dx12_memory_destroy_image_resource(DX_TEXTURE_2D* const texture)
{
    dx12_memory_destroy_vma_resource(texture);
}

void dx12_memory_destroy_pool(DX_MEMORY_POOL* const pool_impl)
{
    ASSERT_PTR(pool_impl);
    auto* pool = static_cast<D3D12MA::Pool*>(*pool_impl);
    if (pool) pool->Release();
}

RHI_VOID_PTR dx12_memory_map_resource(RHI_BUFFER* const buffer, const size_t offset, const size_t length)
{
    DX_BUFFER* buffer_handle = reinterpret_cast<DX_BUFFER*>(buffer);
    ASSERT_PTR(buffer_handle);
    auto* resource = static_cast<ID3D12Resource*>(buffer_handle->get_handle());
    ASSERT_PTR(resource);

    D3D12_RANGE read_range{};
    if (buffer_handle->memory_type != buffer_memory_type_gpu_to_cpu)
    {
        read_range = { 0, 0 };
    }
    else
    {
        read_range = { offset, offset + length };
    }

    void* data = nullptr;
    HRESULT hr = resource->Map(0, &read_range, &data);
    ASSERT_EXPR(SUCCEEDED(hr), "Failed to map D3D12 buffer memory.");
    return static_cast<uint8_t*>(data) + offset;
}

void dx12_memory_unmap_resource(RHI_BUFFER* const buffer, const size_t offset, const size_t length)
{
    DX_BUFFER* buffer_handle = reinterpret_cast<DX_BUFFER*>(buffer);
    ASSERT_PTR(buffer_handle);
    ID3D12Resource* resource = static_cast<ID3D12Resource*>(buffer_handle->get_handle());
    ASSERT_PTR(resource);

    D3D12_RANGE written_range{};
    if (buffer_handle->memory_type == buffer_memory_type_gpu_to_cpu)
    {
        written_range = { 0, 0 };
    }
    else
    {
        written_range = { offset, offset + length };
    }
    resource->Unmap(0, &written_range);
}

RHI_BUFFER* dx12_memory_create_image_resource(const RHI_BUFFER_DESC* const desc)
{
    ASSERT_PTR(desc);
    ASSERT_EXPR(
        desc->type == buffer_type_image_1d ||
        desc->type == buffer_type_image_2d ||
        desc->type == buffer_type_image_3d ||
        desc->type == buffer_type_depth_stencil);
    return memory_create_resource_image_d3d12(desc);
}

RHI_BUFFER* dx12_memory_create_buffer_resource(const RHI_BUFFER_DESC* const desc)
{
    ASSERT_PTR(desc);
    ASSERT_EXPR(
        desc->type == buffer_type_linear ||
        desc->type == buffer_type_rt_accel_struct ||
        desc->type == buffer_type_shader_binding_table);
    return memory_create_resource_buffer_d3d12(desc);
}

D3D12MA::Pool* memory_create_buffer_pool_d3d12(const RHI_MEMORY_POOL_DESC* const desc)
{
    ASSERT_PTR(g_dx12_allocator);
    ASSERT_PTR(desc);

    D3D12_RESOURCE_FLAGS res_flags = D3D12_RESOURCE_FLAG_NONE;
    D3D12MA::ALLOCATION_FLAGS alloc_flags = D3D12MA::ALLOCATION_FLAG_NONE;
    D3D12_HEAP_TYPE heap_type = D3D12_HEAP_TYPE_DEFAULT;
    get_memory_flags_d3d12(desc->memory_type, desc->buffer_type, desc->resource_flags, res_flags, alloc_flags, heap_type);

    D3D12MA::POOL_DESC pool_desc{};
    pool_desc.HeapProperties.Type = heap_type;
    pool_desc.HeapFlags = D3D12_HEAP_FLAG_ALLOW_ONLY_BUFFERS;
    pool_desc.BlockSize = static_cast<UINT64>(desc->block_size);

    D3D12MA::Pool* pool = nullptr;
    HRESULT hr = g_dx12_allocator->CreatePool(&pool_desc, &pool);
    ASSERT_EXPR(SUCCEEDED(hr) && pool != nullptr, "Failed to create D3D12MA pool.");
    return pool;
}

RHI_MEMORY_POOL* dx12_memory_create_pool(const RHI_MEMORY_POOL_DESC* const desc)
{
    ASSERT_PTR(desc);
    ASSERT_EXPR(desc->max_block_count >= desc->intial_block_count, "Max block count must be greater than or equal to initial block count.");

    D3D12MA::Pool* pool = nullptr;
    pool = memory_create_buffer_pool_d3d12(desc);

    DX_MEMORY_POOL* pool_impl = new DX_MEMORY_POOL();
    ASSERT_PTR(pool_impl);
    pool_impl->set_handle(pool);
    return pool_impl;
}

//RHI_VIRTUAL_MEMORY_BLOCK dx12_memory_pool_sub_allocate(const RHI_MEMORY_POOL* pool, const size_t size, 
//    const size_t alignment) {
//
//    ASSERT_PTR(g_dx12_allocator);
//    ASSERT_PTR(pool);
//    
//    D3D12MA::ALLOCATION_DESC allocDesc = {};
//    allocDesc.CustomPool = *static_cast<const DX_MEMORY_POOL*>(pool); // <--- Aquí pasas tu D3D12MA::Pool*
//
//    D3D12_RESOURCE_ALLOCATION_INFO allocInfo = {};
//    allocInfo.SizeInBytes = size;
//    allocInfo.Alignment = D3D12_DEFAULT_RESOURCE_PLACEMENT_ALIGNMENT; // o 256 / 16 según necesites (nota: D3D12 heaps suelen pedir 64KB para recursos completos, o puedes usar aliased/placed)
//
//    D3D12MA::Allocation* allocation = nullptr;
//	ASSERT_HRESULT_SUCCESS(g_dx12_allocator->AllocateMemory(&allocDesc, &allocInfo, &allocation), "Failed to sub-allocate memory from D3D12MA pool.");
//    return {allocation->GetOffset(), size, allocation};
//}
//
//void dx12_memory_pool_sub_deallocate(const RHI_VIRTUAL_MEMORY_BLOCK* block) {
//
//    ASSERT_PTR(block);
//	D3D12MA::Allocation* allocation = static_cast<D3D12MA::Allocation*>(block->allocator);
//	allocation->Release();
//}