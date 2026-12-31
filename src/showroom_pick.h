#pragma once
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>
namespace showroom_pick {
inline bool Triangle(const float* o,const float* d,const float* a,const float* b,const float* c,float& distance) {
    float e[3],f[3],p[3],t[3],q[3];
    for(int i=0;i<3;i++){e[i]=b[i]-a[i];f[i]=c[i]-a[i];t[i]=o[i]-a[i];}
    auto cross=[](const float* a,const float* b,float* r){r[0]=a[1]*b[2]-a[2]*b[1];r[1]=a[2]*b[0]-a[0]*b[2];r[2]=a[0]*b[1]-a[1]*b[0];};
    auto dot=[](const float* a,const float* b){return a[0]*b[0]+a[1]*b[1]+a[2]*b[2];};
    cross(d,f,p); float det=dot(e,p);
    if(std::fabs(det)<1e-8f) return false;
    float inv=1/det,u=dot(t,p)*inv;
    if(u<0||u>1) return false;
    cross(t,e,q);float v=dot(d,q)*inv;
    if(v<0||u+v>1) return false;
    float z=dot(f,q)*inv;
    if(z<=0||z>=distance) return false;
    distance=z;return true;
}
inline bool Mesh(const float* o,const float* d,const std::vector<float>& pos,const std::vector<uint32_t>& idx,float& distance) {
    bool hit=false;
    for(size_t i=0;i+2<idx.size();i+=3) {
        size_t a=idx[i],b=idx[i+1],c=idx[i+2];
        if(a>=pos.size()/3||b>=pos.size()/3||c>=pos.size()/3) continue;
        hit=Triangle(o,d,&pos[a*3],&pos[b*3],&pos[c*3],distance)||hit;
    }
    return hit;
}
}
