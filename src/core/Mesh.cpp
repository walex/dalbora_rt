#include "Mesh.hpp"
#include "Material.hpp"

template<typename T>
inline std::unique_ptr<T>create_gpu_buffer(const RhiDevice& device, const size_t length, 
	const size_t stride, const resource_format format, const resource_flags flags, buffer_type type) {

	std::unique_ptr<T> dest_buffer = std::make_unique<T>();
	dest_buffer->create(device, length, stride, format, flags, type);
	return dest_buffer;
}

std::unique_ptr<RhiGPUBuffer> Mesh::upload_data_to_gpu_buffer(const RhiDevice& device, RhiCommandBuffer& command_buffer,
	const RhiStagingBufferUpload& src_buffer, const size_t src_buffer_offset,
	const size_t length, const size_t stride, 
	const resource_format format, const resource_flags flags,
	buffer_type buffer_type) {

	std::unique_ptr<RhiGPUBufferDevice> dest_buffer = create_gpu_buffer<RhiGPUBufferDevice>(device, length, stride, format, flags, buffer_type);
	dest_buffer->upload(command_buffer, src_buffer, src_buffer_offset, 0, length);
	return dest_buffer;
}

std::unique_ptr<RhiGPUBuffer> Mesh::upload_data_to_shared_gpu_buffer(const RhiDevice& device,
	const uint8_t* src_buffer, const size_t src_buffer_offset,
	const size_t length, const size_t stride,
	const resource_format format, const resource_flags flags,
	buffer_type buffer_type) {

	std::unique_ptr<RhiGPUBufferDeviceShared> dest_buffer = create_gpu_buffer<RhiGPUBufferDeviceShared>(device, length, stride, format, flags, buffer_type);
	dest_buffer->upload(src_buffer, src_buffer_offset, 0, length);
	return dest_buffer;
}

void Mesh::upload_vertices_to_gpu_staged(const RhiDevice& device, RhiCommandBuffer& command_buffer,
	const RhiStagingBufferUpload& src_buffer, const size_t data_offset,
	const size_t length, const size_t stride,
	const resource_format format, resource_flags flags) {

	this->vertex_buffer = this->upload_data_to_gpu_buffer(device, command_buffer,
		src_buffer,	data_offset, 
		length,	stride, 
		format, flags, 
		buffer_type_linear);
}

void Mesh::upload_indices_to_gpu_stagged(const RhiDevice& device, RhiCommandBuffer& command_buffer,
	const RhiStagingBufferUpload& src_buffer, const size_t data_offset,
	const size_t length, const size_t stride,
	const resource_format format, const resource_flags flags) {

	this->index_buffer = this->upload_data_to_gpu_buffer(device, command_buffer,
		src_buffer,	data_offset, 
		length,	stride, 
		format, flags, 
		buffer_type_linear);
}

void Mesh::upload_normals_to_gpu_staged(const RhiDevice& device, RhiCommandBuffer& command_buffer,
	const RhiStagingBufferUpload& src_buffer, const size_t data_offset,
	const size_t length, const size_t stride,
	const resource_format format) {

	this->normals_buffer = this->upload_data_to_gpu_buffer(device, command_buffer,
		src_buffer,	data_offset, 
		length,	stride, 
		format, resource_flags_none, buffer_type_linear);
}

void Mesh::upload_uv_to_gpu_staged(const RhiDevice& device, RhiCommandBuffer& command_buffer,
	const RhiStagingBufferUpload& src_buffer, const size_t data_offset,
	const size_t length, const size_t stride,
	const resource_format format) {

	this->uvs_buffer = this->upload_data_to_gpu_buffer(device, command_buffer,
		src_buffer,	data_offset, 
		length,	stride, 
		format, resource_flags_none, buffer_type_linear);
}

void Mesh::upload_vertices_to_gpu_direct(const RhiDevice& device,
	const uint8_t* data, const size_t data_offset,
	const size_t length, const size_t stride,
	const resource_format format, const resource_flags flags) {

	this->vertex_buffer = this->upload_data_to_shared_gpu_buffer(device,
		data,	data_offset, 
		length,	stride, 
		format, flags, buffer_type_linear);
}

void Mesh::upload_indices_to_gpu_direct(const RhiDevice& device,
	const uint8_t* src_buffer, const size_t data_offset,
	const size_t length, const size_t stride,
	const resource_format format, const resource_flags flags) {

	this->index_buffer = this->upload_data_to_shared_gpu_buffer(device,
		src_buffer,	data_offset, 
		length,	stride, 
		format, flags, buffer_type_linear);
}

void Mesh::upload_normals_to_gpu_direct(const RhiDevice& device,
	const uint8_t* src_buffer, const size_t data_offset,
	const size_t length, const size_t stride,
	const resource_format format) {

	this->normals_buffer = this->upload_data_to_shared_gpu_buffer(device,
		src_buffer,	data_offset, 
		length,	stride, 
		format, resource_flags_none, buffer_type_linear);
}

void Mesh::upload_uv_to_gpu_direct(const RhiDevice& device,
	const uint8_t* src_buffer, const size_t data_offset,
	const size_t length, const size_t stride,
	const resource_format format) {

	this->uvs_buffer = this->upload_data_to_shared_gpu_buffer(device,
		src_buffer,	data_offset, 
		length,	stride, 
		format, resource_flags_none, buffer_type_linear);
}
