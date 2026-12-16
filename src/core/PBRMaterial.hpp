#ifndef __PBRMaterial_hpp__
#define __PBRMaterial_hpp__

#include "Material.hpp"

struct alignas(16) PBRMaterialInfo : public BaseMaterialInfo {
    // Block 4 (16 bytes) - Factores físicos escalares
    float    metallic;
    float    roughness;
    float    ior;               // Índice de refracción (1.5 por defecto para dieléctricos)
    float    transmission;      // Para vidrio / superficies translúcidas

    // Block 5 (16 bytes) - Texturas físicas (Bindless IDs)
    uint32_t metallic_map_id;
    uint32_t roughness_map_id;
    uint32_t ao_map_id;
    float    ao_strength;       // Agregado útil: controla la intensidad del mapa AO (por defecto 1.0)
};

class PBRMaterial : public Material
{
public:
	PBRMaterial(const std::string& name, RhiGPUBuffer& buffer, 
		const size_t buffer_offset);
	virtual ~PBRMaterial() = default;

	// --- GETTERS & SETTERS ---

	float getMetallic() const { return static_cast<PBRMaterialInfo*>(m_data.get())->metallic; }
	void setMetallic(float metallic) { static_cast<PBRMaterialInfo*>(m_data.get())->metallic = metallic; m_is_dirty = true; }

	float getRoughness() const { return static_cast<PBRMaterialInfo*>(m_data.get())->roughness; }
	void setRoughness(float roughness) { static_cast<PBRMaterialInfo*>(m_data.get())->roughness = roughness; m_is_dirty = true; }

	// Advanced Properties
	float getIOR() const { return static_cast<PBRMaterialInfo*>(m_data.get())->ior; }
	void setIOR(float ior) { static_cast<PBRMaterialInfo*>(m_data.get())->ior = ior; m_is_dirty = true; }

	float getTransmission() const { return static_cast<PBRMaterialInfo*>(m_data.get())->transmission; }
	void setTransmission(float transmission) { static_cast<PBRMaterialInfo*>(m_data.get())->transmission = transmission; m_is_dirty = true; }

	uint32_t getMetallicMapId() const { return static_cast<PBRMaterialInfo*>(m_data.get())->metallic_map_id; }
	void setMetallicMapId(uint32_t id) { static_cast<PBRMaterialInfo*>(m_data.get())->metallic_map_id = id; m_is_dirty = true; }

	uint32_t getRoughnessMapId() const { return static_cast<PBRMaterialInfo*>(m_data.get())->roughness_map_id; }
	void setRoughnessMapId(uint32_t id) { static_cast<PBRMaterialInfo*>(m_data.get())->roughness_map_id = id; m_is_dirty = true; }

	uint32_t getAOMapId() const { return static_cast<PBRMaterialInfo*>(m_data.get())->ao_map_id; }
	void setAOMapId(uint32_t id) { static_cast<PBRMaterialInfo*>(m_data.get())->ao_map_id = id; m_is_dirty = true; }

	void set_material_properties(const BaseMaterialInfo& data) override;
	virtual size_t get_data_lenght() const override { return sizeof(PBRMaterialInfo); }
private:
	
};

#endif
