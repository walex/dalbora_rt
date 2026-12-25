#ifndef __Material_hpp__
#define __Material_hpp__

#include "Common.hpp"

enum material_info_flags : uint32_t {
    material_info_flags_transparent = 1 << 0,
	material_info_flags_has_emissive = 1 << 1,
};

struct alignas(16) BaseMaterialInfo {
    // Block 1 (16 bytes) - Color base completo con Alpha (útil para transparencia)
    float4    albedo;    //  (rgba) Reemplaza a 'metallic' en este bloque (o sirve de padding/alpha)

    // Block 2 (16 bytes) - Autoiluminación
    float4    emissive;    //  (rgb + emissive intensity) Reemplaza a 'metallic' en este bloque (o sirve de padding/alpha)
    
    // Block 3 (16 bytes) - Texturas base (Bindless IDs)
    uint32_t albedo_map_id;
    uint32_t normal_map_id;
    uint32_t emissive_map_id;
    uint32_t flags = 0;             // Bitmask: bit 0 = is_transparent, bit 1 = has_emissive, etc.
};

class Material
{
public:
    Material(const std::string& name, RhiGPUBuffer& buffer, size_t buffer_offset);
	virtual ~Material() = default;
	const std::string& get_name() const { return m_name; }

    // Base Properties
    const float4 getAlbedoColor() const {
        return m_data->albedo;
    }

    void setAlbedoColor(const float4 color) {
        m_data->albedo = color;
        m_is_dirty = true;
    }

    // Emissive Properties
    const float4 getEmissiveColor() const {
        return m_data->emissive;
    }
    void setEmissiveColor(const float4 color) {
        m_data->emissive = color;
        m_is_dirty = true;
    }

    // Texture Maps
    uint32_t getAlbedoMapId() const { return m_data->albedo_map_id; }
    void setAlbedoMapId(uint32_t id) { m_data->albedo_map_id = id; m_is_dirty = true; }

    uint32_t getNormalMapId() const { return m_data->normal_map_id; }
    void setNormalMapId(uint32_t id) { m_data->normal_map_id = id; m_is_dirty = true; }

    uint32_t getEmissiveMapId() const { return m_data->emissive_map_id; }
    void setEmissiveMapId(uint32_t id) { m_data->emissive_map_id = id; m_is_dirty = true; }

    // Optimization Flags
    bool isTransparent() const { return (m_data->flags & material_info_flags_transparent) != 0; }
    void setTransparent(bool transparent) { m_data->flags = transparent ? (m_data->flags | material_info_flags_transparent) : (m_data->flags & ~material_info_flags_transparent); m_is_dirty = true; }

    bool hasEmissiveFlag() const { return (m_data->flags & material_info_flags_has_emissive) != 0; }
    void setHasEmissiveFlag(bool hasEmissive) { m_data->flags = hasEmissive ? (m_data->flags | material_info_flags_has_emissive) : (m_data->flags & ~material_info_flags_has_emissive); m_is_dirty = true; }

    // --- ENGINE UTILITIES ---

    // Quick check to see if the scene should treat this as an active light source
    bool isActivelyEmissive() const {
        return (m_data->flags & material_info_flags_has_emissive) != 0 && m_data->emissive.z > 0.0f;
    }

    // GPU Synchronization Helpers
    void clearDirty() { m_is_dirty = false; }
    bool isDirty() const { return m_is_dirty; }

    virtual void set_material_properties(const BaseMaterialInfo& data);

	virtual size_t get_data_lenght() const { return sizeof(BaseMaterialInfo); }
	void* get_data() const { return m_data.get(); }

    void upload_to_gpu_direct();
	void upload_to_gpu_stagged(RhiCommandBuffer& command_buffer, const RhiStagingBufferUpload& stagged_buffer,
        const size_t buffer_offset);
protected:
	std::string m_name;
	std::unique_ptr<BaseMaterialInfo> m_data;
	RhiGPUBuffer& m_buffer;
	size_t m_buffer_offset = 0;
	// Synchronization state (not sent to GPU)
	bool m_is_dirty{ true };
};

#endif
