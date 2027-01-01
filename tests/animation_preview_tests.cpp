#include "animation_preview.h"
#include <cstdio>
#include <limits>
using namespace animation_preview;
int main() {
    int failures=0;
    auto check=[&](bool ok,const char* msg){if(!ok){std::fprintf(stderr,"%s\n",msg);++failures;}};
    auto near=[](double a,double b){return std::abs(a-b)<1e-8;};
    // Original fixture: two joints and a separate camera on a two-second timeline.
    std::vector<Bone> bones(2); bones[1].parent=0; bones[1].bind.translation={{0,1,0}};
    Clip bind; bind.duration=2;
    Clip actor=bind; Track root; root.bone=0;
    Key a,b; a.seconds=0; b.seconds=2; b.value.translation={{4,0,0}};
    b.value.rotation={{0,0,1,0}}; root.keys={a,b}; actor.tracks={root};
    check(Valid(actor,bones),"valid fixture");
    auto p=Pose(actor,bones,1,false);
    check(p.size()==2 && near(p[0][12],2) && near(p[1][12],1) && near(p[1][13],0),"hierarchical interpolation");
    auto bindPose=Pose(bind,bones,0,false);
    std::vector<Matrix> skin;
    check(SkinMatrices(bindPose,p,skin),"skin matrices");
    Vec3 point{};
    check(SkinPoint({{0,1,0}},{{1,1}},skin,point) && near(point[0],1) && near(point[1],0),"skin joint");
    check(!SkinPoint({{0,0,0}},{{9,1}},skin,point),"reject bad weight index");
    check(!SkinPoint({{0,0,0}},{{0,-1}},skin,point),"reject negative weight");
    check(near(Time(-.5,2,true),1.5) && near(Time(2,2,true),0) && near(Time(3,2,false),2),"timeline bounds");
    auto q=Slerp({{0,0,0,1}},{{0,0,0,-1}},.5);
    check(near(q[3],1),"quaternion shortest path");
    auto broken=actor; broken.tracks[0].keys[1].seconds=0;
    check(!Valid(broken,bones),"duplicate time");
    broken=actor; broken.tracks.push_back(root); check(!Valid(broken,bones),"duplicate bone track");
    auto badBones=bones; badBones[0].parent=1; check(!Valid(actor,badBones),"parent cycle");
    // A fitted accessory may be parented to a joint stored later in the rig.
    std::vector<Matrix> locals={LocalMatrix(Transform{}),LocalMatrix(Transform{}),LocalMatrix(Transform{})}, worlds;
    locals[0][12]=2; locals[2][12]=5;
    check(WorldMatrices(locals,{2,-1,1},worlds) && near(worlds[0][12],7),"unordered accessory hierarchy");
    check(!WorldMatrices(locals,{2,0,1},worlds) && worlds.empty(),"reject cyclic accessory hierarchy");
    check(!WorldMatrices(locals,{9,-1,1},worlds),"reject invalid accessory parent");
    Transport transport; transport.playing=true; transport.Advance(2.5,2);
    check(near(transport.position,.5),"loop playback");
    transport.Step(12,24,2); check(!transport.playing && near(transport.position,1),"frame step");
    transport.loop=false; transport.playing=true; transport.Advance(3,2);
    check(!transport.playing && near(transport.position,2),"nonloop stop");
    Clip camera=actor; camera.tracks[0].keys[1].value.translation={{0,-4,2}};
    auto cameraPose=Pose(camera,std::vector<Bone>(1),1,false);
    check(cameraPose.size()==1 && near(cameraPose[0][13],-2) && near(cameraPose[0][14],1),"camera timeline");
    return failures?1:0;
}
