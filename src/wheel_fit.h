#pragma once
#include <DirectXMath.h>
#include <cmath>
#include <cstring>
#include <string>
#include <vector>
#include "native_mesh.h"

namespace wheel_fit {
// Only actual wheel bones. Drive, steering, hub and suspension bones are excluded.
inline bool IsWheel(const std::string& name) {
    return name.size() == 8 && name.compare(0, 6, "wheel_") == 0 &&
        (name[6] == 'l' || name[6] == 'r') &&
        (name[7] == 'f' || name[7] == 'r' || name[7] == 'm');
}
inline bool Globals(const std::vector<raw::Bone>& bones, std::vector<DirectX::XMFLOAT4X4>& out) {
    using namespace DirectX;
    out.resize(bones.size());
    for (size_t i = 0; i < bones.size(); ++i) {
        const auto& b = bones[i];
        if (b.parent < -1 || b.parent >= (int)i) return false;
        XMFLOAT4X4 local;
        memcpy(&local, b.local, sizeof local);
        for (int k = 0; k < 16; ++k) if (!std::isfinite(b.local[k])) return false;
        XMMATRIX m = XMLoadFloat4x4(&local);
        if (b.parent >= 0) m = XMMatrixMultiply(m, XMLoadFloat4x4(&out[b.parent]));
        XMStoreFloat4x4(&out[i], m);
    }
    return true;
}
inline bool Delta(const DirectX::XMFLOAT4X4& from, const DirectX::XMFLOAT4X4& to,
                  DirectX::XMFLOAT4X4& delta) {
    using namespace DirectX;
    XMVECTOR det;
    XMMATRIX inverse = XMMatrixInverse(&det, XMLoadFloat4x4(&from));
    float d = XMVectorGetX(det);
    if (!std::isfinite(d) || fabsf(d) < 1e-6f) return false;
    XMStoreFloat4x4(&delta, XMMatrixMultiply(inverse, XMLoadFloat4x4(&to)));
    return true;
}

// Preview estimate only. Shared wheel meshes have their narrow axis along X.
// Match tire radius and width to the provisional physics bound; preserve the
// rim/tire radial ratio. No native recipe rotation or scale is inferred.
inline bool Estimate(raw::Part& p, const float center[3], const float origin[3],
                     float radialScale, float widthScale, bool mirror) {
    if (!std::isfinite(radialScale) || !std::isfinite(widthScale) ||
        radialScale < .05f || radialScale > 10 || widthScale < .05f || widthScale > 10 ||
        p.pos.size()%3 || (!p.nrm.empty() && p.nrm.size()!=p.pos.size())) return false;
    const float sx=mirror ? -widthScale : widthScale;
    for (size_t i=0;i<p.pos.size();i+=3) {
        p.pos[i]=center[0]+(p.pos[i]-origin[0])*sx;
        p.pos[i+1]=center[1]+(p.pos[i+1]-origin[1])*radialScale;
        p.pos[i+2]=center[2]+(p.pos[i+2]-origin[2])*radialScale;
        if (!p.nrm.empty()) {
            float x=p.nrm[i]/sx, y=p.nrm[i+1]/radialScale, z=p.nrm[i+2]/radialScale;
            float len=std::sqrt(x*x+y*y+z*z);
            if (len>1e-8f) { p.nrm[i]=x/len; p.nrm[i+1]=y/len; p.nrm[i+2]=z/len; }
        }
    }
    if (mirror) for (size_t i=0;i+2<p.idx.size();i+=3) std::swap(p.idx[i+1],p.idx[i+2]);
    return true;
}
}
