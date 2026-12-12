#ifndef __dx12_device_hpp__
#define __dx12_device_hpp__

#include "dx12_rhi.hpp"

RHI_DEVICE* dx12_device_create(const RHI_DEVICE_DESC* const desc);
void dx12_device_destroy(const RHI_DEVICE* const device);

#endif