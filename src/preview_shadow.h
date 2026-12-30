#pragma once
#include <algorithm>
#include <cmath>

namespace preview_shadow {
// Row-vector orthographic projection, matching the preview vertex shader.
inline bool Fit(const float lo[3], const float hi[3], const float light[3], float m[4][4]) {
    float center[3], radius=0, len=0;
    for (int k=0;k<3;k++) {
        if (!(lo[k]<=hi[k])) return false;
        center[k]=(lo[k]+hi[k])*0.5f;
        float d=(hi[k]-lo[k])*0.5f; radius+=d*d; len+=light[k]*light[k];
    }
    if (!(len>1e-10f)) return false;
    radius=std::max(0.02f,std::sqrt(radius)*1.05f);
    len=std::sqrt(len);
    float z[3]={-light[0]/len,-light[1]/len,-light[2]/len}, up[3]={0,0,1}, x[3], y[3];
    auto cross=[](const float* a,const float* b,float* c) {
        c[0]=a[1]*b[2]-a[2]*b[1]; c[1]=a[2]*b[0]-a[0]*b[2]; c[2]=a[0]*b[1]-a[1]*b[0];
    };
    if (std::abs(z[2])>0.95f) up[0]=1, up[2]=0;
    cross(up,z,x); len=std::sqrt(x[0]*x[0]+x[1]*x[1]+x[2]*x[2]);
    for (float& v:x) v/=len;
    cross(z,x,y);
    for (int k=0;k<3;k++) m[k][0]=x[k]/radius, m[k][1]=y[k]/radius, m[k][2]=z[k]/(2*radius), m[k][3]=0;
    for (int j=0;j<3;j++) {
        m[3][j]=0;
        for (int k=0;k<3;k++) m[3][j]-=center[k]*m[k][j];
    }
    m[3][2]+=0.5f; m[3][3]=1;
    return true;
}
}
