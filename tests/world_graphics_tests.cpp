#include "world_graphics_quality.h"
#include <cmath>
#include <cstdio>
int main() {
    using namespace world_graphics;
    int failures=0;
    auto check=[&](bool ok,const char* msg){if(!ok){std::fprintf(stderr,"%s\n",msg); ++failures;}};
    float last=0, lastDistance=0;
    for(const auto& p:presets) {
        check(p.scale>=last && p.scale>=.5f && p.scale<=2.f,"scale order");
        check(p.anisotropy>=1 && p.anisotropy<=16 && p.aoQuality>=0 && p.aoQuality<=2,"quality bounds");
        check(p.geometryDistance>=lastDistance && p.geometryDistance>=.25f && p.geometryDistance<=4.f,"geometry distance bounds and order");
        lastDistance=p.geometryDistance; last=p.scale;
    }
    check(VisibilityScale(.75f)==.75f && VisibilityScale(1.f)==1.f && VisibilityScale(4.f)==1.5f,"bounded visibility");
    check(presets.back().geometryDistance==4.f,"Cinematic geometry distance");
    check(!presets.front().ao && presets.back().ao,"AO presets");
    check(!ValidPhoto(0,1080) && !ValidPhoto(16385,16) && !ValidPhoto(-1,100),"invalid sizes");
    check(PhotoPixels(7680,4320)==33177600ull && PhotoPixels(-1,10)==0,"pixel count");
    check(photoSamples.front()==1 && photoSamples.back()==16,"sample counts");
    return failures?1:0;
}