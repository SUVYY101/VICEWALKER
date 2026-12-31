#pragma once
#include <cstdint>

// Preview classifications only. Shader family is not a per-vertex paint assignment.
namespace vehicle_material {
// Transparent shader families and blended diffuse textures must retain their
// native appearance when a preview colour is applied to other surfaces.
inline bool ProtectPreview(uint32_t shader, int textureAlpha = 0) {
    if (textureAlpha == 2) return true;
    switch (shader) {
    case 0xFA9CC069: case 0x886E660C: case 0x4917C9A9: case 0x4DC0AC6A:
    case 0x389206D1: case 0x31212453: case 0xC53BC240: case 0x0E371966:
        return true;
    default: return false;
    }
}
template<class Map, class Key>
inline const typename Map::mapped_type::value_type* UniqueDefinition(const Map& definitions,Key hash) {
    auto it=definitions.find(hash);
    return it!=definitions.end() && it->second.size()==1 ? &it->second.front() : nullptr;
}
inline bool PaintFamily(uint32_t shader) {
    return shader==0x4AA38282 || shader==0x476AC73A;
}
inline bool EstimatedSlot(unsigned slot,bool hasVerifiedAssignment) {
    return hasVerifiedAssignment && slot==0;
}
inline const char* Role(uint32_t shader) {
    switch(shader) {
    case 0x4AA38282: case 0x476AC73A: return "Paint family";
    case 0x03B27476: return "Lamp reflector";
    case 0x886E660C: return "Window";
    default: return "Unresolved";
    }
}
// Names reported by SixNG material.rs. These describe the shader program,
// and do not establish a material slot's paint assignment.
inline const char* Family(uint32_t shader) {
    switch(shader) {
    case 0x4AA38282: case 0x476AC73A: case 0x4D2B05E7: case 0x697BDCE1:
    case 0x3F30E16E: case 0xE0166A30: case 0xF25D4644: case 0x87493DCA: return "Body shader family";
    case 0x03B27476: case 0x4F1964CC: return "Lamp reflector";
    case 0xFA9CC069: case 0x886E660C: case 0x4917C9A9: case 0x4DC0AC6A: return "Window";
    case 0x389206D1: case 0x31212453: case 0xC53BC240: case 0x0E371966: return "Lens / transparent";
    case 0x99AD6FC9: case 0xB994D670: case 0x42AC0460: return "Tyre";
    case 0xA60379A6: return "Interior";
    case 0x29648098: case 0x5A693BBE: case 0x17F62112: return "Emissive";
    default: return "Unresolved";
    }
}
}
