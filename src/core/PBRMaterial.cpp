#include "PBRMaterial.hpp"

PBRMaterial::PBRMaterial(const std::string& name, RhiGPUBuffer& buffer, 
	const size_t buffer_offset)
	: Material(name, buffer, buffer_offset) {
}

void PBRMaterial::set_material_properties(const BaseMaterialInfo& data) {

	const PBRMaterialInfo* pbr_data_src = &static_cast<const PBRMaterialInfo&>(data);
	ASSERT_PTR(pbr_data_src);
	
	PBRMaterialInfo* pbr_data = new PBRMaterialInfo();

	pbr_data->metallic = pbr_data_src->metallic;
	pbr_data->roughness = pbr_data_src->roughness;
	pbr_data->ior = pbr_data_src->ior;
	pbr_data->transmission = pbr_data_src->transmission;

	pbr_data->metallic_map_id = pbr_data_src->metallic_map_id;
	pbr_data->roughness_map_id = pbr_data_src->roughness_map_id;
	pbr_data->ao_map_id = pbr_data_src->ao_map_id;
	pbr_data->ao_strength = pbr_data_src->ao_strength;

	m_data.reset(pbr_data);

	Material::set_material_properties(data);
}