#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace showroom_brdf {
// Split-sum GGX environment BRDF. The two channels multiply F0 and 1
// respectively. Integration uses deterministic Hammersley samples.
inline float RadicalInverse(uint32_t b) {
    b=(b<<16u)|(b>>16u);
    b=((b&0x55555555u)<<1u)|((b&0xAAAAAAAAu)>>1u);
    b=((b&0x33333333u)<<2u)|((b&0xCCCCCCCCu)>>2u);
    b=((b&0x0F0F0F0Fu)<<4u)|((b&0xF0F0F0F0u)>>4u);
    b=((b&0x00FF00FFu)<<8u)|((b&0xFF00FF00u)>>8u);
    return float(b)*2.3283064365386963e-10f;
}
inline void Integrate(float nv,float rough,float& a,float& b) {
    nv=std::clamp(nv,0.001f,1.f);
    float vx=std::sqrt(std::max(0.f,1-nv*nv));
    float alpha=rough*rough, a2=alpha*alpha;
    a=b=0;
    constexpr int count=128;
    for(uint32_t i=0;i<count;++i) {
        float u=(i+.5f)/count, phi=6.283185307f*RadicalInverse(i);
        float hz=std::sqrt((1-u)/(1+(a2-1)*u));
        float hx=std::sqrt(std::max(0.f,1-hz*hz))*std::cos(phi);
        float vh=std::max(0.f,vx*hx+nv*hz), nl=2*vh*hz-nv;
        if(nl<=0) continue;
        float k=alpha*.5f;
        float gv=nv/(nv*(1-k)+k), gl=nl/(nl*(1-k)+k);
        float vis=gv*gl*vh/std::max(hz*nv,1e-5f);
        float fc=std::pow(1-vh,5.f);
        a+=(1-fc)*vis; b+=fc*vis;
    }
    a/=count; b/=count;
}
inline std::vector<float> Table(int size=64) {
    std::vector<float> data(size*size*2);
    for(int y=0;y<size;++y) for(int x=0;x<size;++x)
        Integrate((x+.5f)/size,(y+.5f)/size,data[(y*size+x)*2],data[(y*size+x)*2+1]);
    return data;
}
}
