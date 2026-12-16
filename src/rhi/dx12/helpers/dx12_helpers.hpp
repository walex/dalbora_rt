#ifndef __dx12_helpers_hpp__
#define __dx12_helpers_hpp__

#include "platform.hpp"
#include "rhi_api.hpp"
#include <d3d12.h>
#include <dxgi1_6.h>
#include <dxcapi.h>
#include <wrl.h>

#if defined(DEBUG)
#include <dxgidebug.h>
#pragma comment(lib, "dxguid.lib")
#endif

resource_format dx12_helpers_resource_format_from_dxgi_format(const DXGI_FORMAT format);
void dx12_helpers_copy_rt_instance_data(RHI_RT_BVH_GEOMETRY_INSTANCE_DESC* const instance_desc, D3D12_GPU_VIRTUAL_ADDRESS gpu_mem,
	ID3D12Resource* i_buffer, size_t offset = 0);
#endif