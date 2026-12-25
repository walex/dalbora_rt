#include "Material.hpp"

Material::Material(const std::string& name, RhiGPUBuffer& buffer, const size_t buffer_offset) 
	: m_name(name)
	, m_buffer(buffer)
	, m_buffer_offset(buffer_offset) {}

void Material::set_material_properties(const BaseMaterialInfo& data) {
	
	if (!m_data)
		m_data = std::make_unique<BaseMaterialInfo>();

	m_data->albedo = data.albedo;
	m_data->emissive = data.emissive;
	m_data->albedo_map_id = data.albedo_map_id;
	m_data->normal_map_id = data.normal_map_id;
	m_data->emissive_map_id = data.emissive_map_id;
	m_data->flags = data.flags;

	m_is_dirty = true;
}

void Material::upload_to_gpu_direct() {

	RhiGPUBufferDeviceShared* buffer = static_cast<RhiGPUBufferDeviceShared*>(&m_buffer);
	ASSERT_PTR(buffer);
	buffer->upload(reinterpret_cast<const uint8_t*>(m_data.get()), m_buffer_offset, this->get_data_lenght());
}

void Material::upload_to_gpu_stagged(RhiCommandBuffer& command_buffer, const RhiStagingBufferUpload& stagged_buffer, 
	const size_t buffer_offset) {

	RhiGPUBufferDeviceShared* buffer = static_cast<RhiGPUBufferDeviceShared*>(&m_buffer);
	ASSERT_PTR(buffer);
	buffer->upload(command_buffer, stagged_buffer, buffer_offset, m_buffer_offset, this->get_data_lenght());
}