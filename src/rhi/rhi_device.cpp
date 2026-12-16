#include "rhi_device.hpp"

RhiDevice::RhiDevice(RHI_DEVICE* handle)
	: RhiImpl<RHI_DEVICE>(handle) {}

void RhiDevice::create(const RHI_DEVICE_DESC& desc) {
	this->set_handle(rhi_device_create(&desc));
}

bool RhiDevice::gpu_buffer_direct_upload_supported() const {
	return this->get_handle()->mappeable_gpu_memory;
}