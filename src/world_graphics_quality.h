#pragma once
#include <array>
#include <cstdint>
namespace world_graphics {
struct Preset {
    const char* name;
    float scale;
    int anisotropy, aoQuality;
    bool ao, clouds, bloom, rayShadows;
};
inline constexpr std::array<Preset,5> presets={{
    {"Performance",.75f,2,0,false,false,false,false},
    {"Balanced",1.f,4,1,true,true,false,false},
    {"High",1.f,8,2,true,true,true,false},
    {"Ultra",1.25f,16,2,true,true,true,false},
    {"Cinematic",1.5f,16,2,true,true,true,true}
}};
inline constexpr bool ValidPhoto(int w,int h) {
    return w>=16 && h>=16 && w<=16384 && h<=16384;
}
inline constexpr uint64_t PhotoPixels(int w,int h) {
    return ValidPhoto(w,h)?uint64_t(w)*uint64_t(h):0;
}
inline constexpr std::array<int,4> photoSamples={{1,4,8,16}};
}