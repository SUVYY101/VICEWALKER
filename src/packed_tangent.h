#pragma once
#include <cmath>
#include <cstdint>

// Adapted from LeonidaWalker 0.3.0 by Atlantic1929 (MIT, see LICENSE).
// Decode the tangent stored alongside a 0x29 normal.
// The normal itself is decoded separately by the vertex stream reader.
namespace packed_tangent {
inline void Decode(uint32_t u, float* tangent) {
    if (u >> 31) {
        const double a=(u & 0x3ff)/511.5-1, b=((u>>10)&0x3ff)/511.5-1;
        const double z=1-std::abs(a)-std::abs(b);
        const double x=z<0?(1-std::abs(b))*(a<0?-1:1):a;
        const double y=z<0?(1-std::abs(a))*(b<0?-1:1):b;
        const double length=std::sqrt(x*x+y*y+z*z)+1e-12;
        const float nx=float(x/length), ny=float(y/length), nz=float(z/length);
        const float angle=((u>>20)&0x3ff)*0.0061418139f-3.1415927f;
        const float c=std::cos(angle), s=std::sin(angle), side=nz>=0?1.f:-1.f;
        const float k=1/(nz+side);
        tangent[0]=(side*nx*nx*k-1)*c-nx*ny*k*s;
        tangent[1]=side*nx*ny*k*c-(ny*ny*k-side)*s;
        tangent[2]=side*nx*c-ny*s;
    } else {
        const float a=((u>>16)&0x7f)/63.5f-1, b=((u>>23)&0x7f)/63.5f-1;
        const float z=1-std::abs(a)-std::abs(b);
        const float x=z<0?(1-std::abs(b))*(a<0?-1.f:1.f):a;
        const float y=z<0?(1-std::abs(a))*(b<0?-1.f:1.f):b;
        const float length=std::sqrt(x*x+y*y+z*z)+1e-12f;
        tangent[0]=x/length; tangent[1]=y/length; tangent[2]=z/length;
    }
    tangent[3]=(u>>30)&1?-1.f:1.f;
}
}
