struct PBRMaterialProperties {
    // Block 1 (16 bytes)
    float    albedo_r, albedo_g, albedo_b;
    float    metallic;          // Packed directly after Albedo (3 floats + 1 float = 16 bytes)

    // Block 2 (16 bytes)
    float    roughness;
    float    ior;
    float    transmission;
    uint32_t albedo_map_id;     // Mixed float/uint block (4 components = 16 bytes)

    // Block 3 (16 bytes)
    float    emissive_r, emissive_g, emissive_b;
    float    emissive_intensity;// Packed together (3 floats + 1 float = 16 bytes)

    // Block 4 (16 bytes)
    uint32_t metallic_map_id;
    uint32_t roughness_map_id;
    uint32_t normal_map_id;
    uint32_t emissive_map_id;   // 4 texture IDs (16 bytes)

    // Block 5 (16 bytes)
    uint32_t ao_map_id;
    uint32_t is_transparent;
    uint32_t has_emissive;
    uint32_t padding;           // Explicit padding to keep the whole struct 16-byte aligned
};

#define MAX_MATERIALS 256