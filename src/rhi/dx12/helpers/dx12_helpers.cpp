#include "dx12_helpers.hpp"
#include "dx12_rhi.hpp"

resource_format dx12_helpers_resource_format_from_dxgi_format(const DXGI_FORMAT format) {

    std::span<const DXGI_FORMAT> s(dx12_resource_format_type);
    auto it = std::find(s.begin(), s.end(), format);
    if (it == s.end())
    {
        throw std::exception("texture format no supported");
    }
    return static_cast<resource_format>(std::distance(s.begin(), it));
}

void dx12_helpers_copy_rt_instance_data(RHI_RT_BVH_GEOMETRY_INSTANCE_DESC* const instance_desc,  D3D12_GPU_VIRTUAL_ADDRESS gpu_mem, 
    ID3D12Resource* i_buffer, size_t offset) {
    
    ASSERT_PTR(instance_desc);

    D3D12_RAYTRACING_INSTANCE_DESC* instances = nullptr;

    D3D12_RANGE range {
        .Begin = offset,
        .End = (instance_desc->transforms_count * sizeof(D3D12_RAYTRACING_INSTANCE_DESC))
    };

    i_buffer->Map(
        0,
        &range,
        reinterpret_cast<void**>(&instances));

    auto* base_ptr =
        reinterpret_cast<D3D12_RAYTRACING_INSTANCE_DESC*>(
            reinterpret_cast<uint8_t*>(instances) + offset);

    UINT iid = 0;
    for (size_t i = 0; i < instance_desc->transforms_count; i++)
    {
        const float* transform_values = instance_desc->transforms[i];
        D3D12_RAYTRACING_INSTANCE_DESC& instance = base_ptr[i];
        instance.InstanceID = static_cast<UINT>(instance_desc->user_id);
        instance.InstanceMask = 0xFF;
        instance.AccelerationStructure = gpu_mem;

        // DX12 expects row-major 3x4 transform (transpose of 4x4)
        // If float4x4 is row-major, we need first 3 rows
        // If float4x4 is column-major, we need transpose
        instance.Transform[0][0] = transform_values[0];
        instance.Transform[0][1] = transform_values[4];
        instance.Transform[0][2] = transform_values[8];
        instance.Transform[0][3] = transform_values[12];

        instance.Transform[1][0] = transform_values[1];
        instance.Transform[1][1] = transform_values[5];
        instance.Transform[1][2] = transform_values[9];
        instance.Transform[1][3] = transform_values[13];

        instance.Transform[2][0] = transform_values[2];
        instance.Transform[2][1] = transform_values[6];
        instance.Transform[2][2] = transform_values[10];
        instance.Transform[2][3] = transform_values[14];
    }

    i_buffer->Unmap(0, &range);
}