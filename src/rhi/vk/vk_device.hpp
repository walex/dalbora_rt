#ifndef __vk_device_hpp__
#define __vk_device_hpp__

#include "vk_rhi.hpp"

RHI_DEVICE* vk_device_create(const RHI_DEVICE_DESC* const desc);
void vk_device_destroy(const RHI_DEVICE* const device);

#endif