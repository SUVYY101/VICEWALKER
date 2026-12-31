#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstddef>
#include <vector>

// Geometry-only thumbnail. No native material semantics are inferred here.
namespace vehicle_preview {
constexpr int Width=144, Height=100;
struct LevelCount { int drawable, lod; int64_t triangles; size_t unreadable; };
inline int FinestLevel(const std::vector<LevelCount>& levels, int drawable) {
    int best=-1; int64_t count=0;
    for(const auto& l:levels) if(l.drawable==drawable && !l.unreadable &&
        (l.triangles>count || (l.triangles==count && count>0 && l.lod<best))) {
        best=l.lod; count=l.triangles;
    }
    return best;
}
struct Part { const std::vector<float>* positions; const std::vector<uint32_t>* indices; };
inline std::vector<uint8_t> Thumbnail(const std::vector<Part>& parts, float yaw=0) {
    struct Point { float x,y,z; };
    auto project=[yaw](float x,float y,float z) -> Point {
        const float c=std::cos(yaw), s=std::sin(yaw);
        const float rx=c*x-s*y, ry=s*x+c*y;
        x=rx; y=ry;
        return {0.7071068f*(x-y), 0.36f*(x+y)-0.866f*z, 0.612f*(x+y)+0.5f*z};
    };
    float lx=1e30f,ly=1e30f,hx=-1e30f,hy=-1e30f;
    for(auto p:parts) if(p.positions) for(size_t i=0;i+2<p.positions->size();i+=3) {
        auto q=project((*p.positions)[i],(*p.positions)[i+1],(*p.positions)[i+2]);
        if(!std::isfinite(q.x)||!std::isfinite(q.y)||!std::isfinite(q.z)) continue;
        lx=std::min(lx,q.x); hx=std::max(hx,q.x); ly=std::min(ly,q.y); hy=std::max(hy,q.y);
    }
    if(lx>hx || hx-lx<1e-6f || hy-ly<1e-6f) return {};
    float scale=std::min((Width-12)/(hx-lx),(Height-12)/(hy-ly));
    auto screen=[&](const float* v) {
        auto p=project(v[0],v[1],v[2]);
        p.x=(p.x-(lx+hx)*0.5f)*scale+Width*0.5f;
        p.y=(p.y-(ly+hy)*0.5f)*scale+Height*0.5f;
        return p;
    };
    std::vector<uint8_t> pixels(Width*Height*4);
    std::vector<float> depth(Width*Height,-1e30f);
    for(auto p:parts) if(p.positions && p.indices) {
        auto& v=*p.positions; auto& idx=*p.indices;
        for(size_t i=0;i+2<idx.size();i+=3) {
            if(idx[i]>=v.size()/3 || idx[i+1]>=v.size()/3 || idx[i+2]>=v.size()/3) continue;
            auto a=screen(&v[idx[i]*3]), b=screen(&v[idx[i+1]*3]), c=screen(&v[idx[i+2]*3]);
            float area=(b.x-a.x)*(c.y-a.y)-(b.y-a.y)*(c.x-a.x);
            if(!std::isfinite(area)||fabsf(area)<1e-6f) continue;
            float shade=std::clamp(0.62f+0.32f*fabsf(area)/(fabsf(area)+8),0.0f,1.0f);
            int x0=std::clamp((int)floorf(std::min({a.x,b.x,c.x})),0,Width-1);
            int x1=std::clamp((int)ceilf(std::max({a.x,b.x,c.x})),0,Width-1);
            int y0=std::clamp((int)floorf(std::min({a.y,b.y,c.y})),0,Height-1);
            int y1=std::clamp((int)ceilf(std::max({a.y,b.y,c.y})),0,Height-1);
            for(int y=y0;y<=y1;y++) for(int x=x0;x<=x1;x++) {
                float u=((x+.5f-a.x)*(c.y-a.y)-(y+.5f-a.y)*(c.x-a.x))/area;
                float w=((b.x-a.x)*(y+.5f-a.y)-(b.y-a.y)*(x+.5f-a.x))/area;
                if(u<0 || w<0 || u+w>1) continue;
                float z=a.z+u*(b.z-a.z)+w*(c.z-a.z); size_t n=y*Width+x;
                if(z<=depth[n]) continue;
                depth[n]=z; pixels[n*4]=uint8_t(155*shade); pixels[n*4+1]=uint8_t(185*shade);
                pixels[n*4+2]=uint8_t(213*shade); pixels[n*4+3]=255;
            }
        }
    }
    return pixels;
}
}
