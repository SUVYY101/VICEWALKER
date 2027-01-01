#include "studio_timeline.h"
#include <cstdio>
int main() {
    int failures=0;
    auto check=[&](bool v,const char* m){if(!v){std::fprintf(stderr,"%s\n",m);++failures;}};
    studio::Scene s; s.dictionary="anim:/clip_test"; studio::Layer l;
    l.start=2; l.in=.5f; l.length=4; l.speed=2; l.fadeIn=1; l.fadeOut=1;
    s.layers.push_back(l);
    check(studio::LocalTime(l,3)==2.5f,"trim and speed");
    check(studio::Weight(l,2.5f)==.5f && studio::Weight(l,5.5f)==.5f,"fades");
    check(studio::Weight(l,6)==0,"exclusive end");
    auto copy=studio::Load(studio::Save(s));
    check(copy.dictionary==s.dictionary && copy.layers.size()==1 && copy.layers[0].speed==2,"round trip");
    studio::CameraKey a,b; a.time=0; b.time=2; a.yaw=3; b.yaw=-3; b.distance=5;
    s.cameras={a,b}; s.cameraEnabled=true; s.layers[0].additive=true;
    auto mid=studio::CameraAt(s.cameras,1);
    check(mid.yaw>3 && mid.distance>4,"camera shortest arc");
    auto saved=studio::Load(studio::Save(s));
    check(saved.cameraEnabled && saved.cameras.size()==2 && saved.layers[0].additive,"camera and additive persistence");
    animation_preview::Transform bind,sample,current;
    sample.translation[0]=4; current.translation[0]=1;
    check(animation_preview::Additive(current,bind,sample,.5).translation[0]==3,"additive translation");
    bool rejected=false; try {studio::Load("{\"version\":99}");} catch(...) {rejected=true;}
    check(rejected,"reject unsupported scene");
    return failures?1:0;
}
