#include "preview_shadow.h"
#include <array>
#include <cmath>
int main() {
    float lo[3]={-2,-1,-3}, hi[3]={4,3,5}, m[4][4];
    for (const auto& light : {std::array<float,3>{1,2,3}, std::array<float,3>{0,0,1}, std::array<float,3>{0,0,-1}}) {
        if (!preview_shadow::Fit(lo,hi,light.data(),m)) return 1;
        for (int mask=0;mask<8;mask++) {
            float p[3];
            for (int k=0;k<3;k++) p[k]=(mask & (1<<k)) ? hi[k] : lo[k];
            for (int j=0;j<3;j++) {
                float q=m[3][j];
                for (int k=0;k<3;k++) q+=p[k]*m[k][j];
                if (j<2 ? std::abs(q)>1.0001f : q<0 || q>1) return 2;
            }
        }
    }
    float zero[3]={};
    if (preview_shadow::Fit(lo,hi,zero,m) || preview_shadow::Fit(hi,lo,zero,m)) return 3;
    return 0;
}
