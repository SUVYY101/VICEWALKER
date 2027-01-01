#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <vector>

namespace texture_inspector {
inline float Half(uint16_t v) {
    const int e=(v>>10)&31, m=v&1023;
    const float sign=(v&0x8000)?-1.f:1.f;
    if(e==31) return m ? 0.f : sign*std::numeric_limits<float>::infinity();
    return sign*(e ? std::ldexp(1.f+m/1024.f,e-15) : std::ldexp((float)m,-24));
}
inline uint8_t HdrDisplay(float value,float stops) {
    if(!std::isfinite(value)) return value>0?255:0;
    const float x=std::max(0.f,value)*std::exp2(stops);
    const float linear=x/(1.f+x);
    const float srgb=linear<=.0031308f ? 12.92f*linear : 1.055f*std::pow(linear,1.f/2.4f)-.055f;
    return (uint8_t)std::clamp(std::lround(srgb*255.f),0l,255l);
}
inline uint8_t LinearDisplay(uint8_t value) {
    float x=value/255.f;
    float y=x<=.0031308f?12.92f*x:1.055f*std::pow(x,1.f/2.4f)-.055f;
    return (uint8_t)std::clamp(std::lround(y*255.f),0l,255l);
}
inline uint8_t SrgbToLinear(uint8_t value) {
    float x=value/255.f;
    float y=x<=.04045f?x/12.92f:std::pow((x+.055f)/1.055f,2.4f);
    return (uint8_t)std::clamp(std::lround(y*255.f),0l,255l);
}
inline int DdsFormat(int dxgi) {
    return dxgi; // Preserve typeless, signed and sRGB formats in the DX10 header.
}
struct DdsMip {
    uint32_t width, height;
    uint64_t rowBytes, bytes;
};
// DDS uses tightly packed rows, including one complete block for tiny BC mips.
// Bound the entire export before decoding any subresource.
inline std::vector<DdsMip> DdsLayout(uint32_t w,uint32_t h,uint32_t mips,
    uint32_t slices,uint32_t elementBytes,bool compressed,uint64_t limit=1ull<<30) {
    if(!w || !h || !mips || !slices || !elementBytes || limit<148)
        throw std::invalid_argument("Invalid DDS layout");
    uint32_t maxMips=1;
    for(uint32_t n=std::max(w,h);n>1;n>>=1) ++maxMips;
    if(mips>maxMips) throw std::invalid_argument("Too many DDS mip levels");
    uint64_t total=148;
    std::vector<DdsMip> result;
    for(uint32_t i=0;i<mips;i++) {
        uint64_t x=compressed ? (uint64_t(w)+3)/4 : w;
        uint64_t y=compressed ? (uint64_t(h)+3)/4 : h;
        if(x>(limit-total)/elementBytes) throw std::runtime_error("DDS export exceeds size limit");
        uint64_t row=x*elementBytes;
        if(y>(limit-total)/row || slices>(limit-total)/(row*y))
            throw std::runtime_error("DDS export exceeds size limit");
        uint64_t bytes=row*y;
        total+=bytes*slices;
        result.push_back({w,h,row,bytes});
        w=std::max(1u,w>>1); h=std::max(1u,h>>1);
    }
    return result;
}
// DX10 header. Subresources follow in array/face-major, mip-minor order.
inline std::vector<uint8_t> DdsHeader(uint32_t w,uint32_t h,uint32_t mips,
    uint32_t slices,int dxgi,uint32_t topBytes,bool cube,bool compressed,uint32_t rowBytes) {
    if(!w||!h||!mips||!slices||(cube&&(w!=h||slices%6))) throw std::invalid_argument("Invalid DDS dimensions");
    std::vector<uint8_t> b; b.reserve(148);
    auto put=[&](uint32_t v){ for(int i=0;i<4;i++) b.push_back((uint8_t)(v>>(8*i))); };
    put(0x20534444); put(124);
    put(0x1007u | (compressed?0x80000u:0x8u) | (mips>1?0x20000u:0));
    put(h); put(w); put(compressed?topBytes:rowBytes); put(0); put(mips);
    for(int i=0;i<11;i++) put(0);
    put(32); put(4); put(0x30315844); for(int i=0;i<5;i++) put(0);
    put(0x1000u | ((mips>1||slices>1)?8u:0u) | (mips>1?0x400000u:0u));
    put(cube?0xFE00u:0u); put(0); put(0); put(0);
    put((uint32_t)DdsFormat(dxgi)); put(3); put(cube?4:0); put(cube?slices/6:slices); put(0);
    return b;
}
}
