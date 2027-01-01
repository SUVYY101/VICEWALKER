#include "showroom_brdf.h"
#include "showroom_pick.h"
#include "showroom_preset.h"
#include "showroom_camera.h"
#include <sstream>
#include <cstdio>
int main() {
    if (!showroom_materials::VisibleAtLevel(false,2,2) ||
        showroom_materials::VisibleAtLevel(true,2,2) ||
        showroom_materials::VisibleAtLevel(false,1,2)) return 16;
    float lo[3]={-3,-1,0}, hi[3]={3,1,2};
    auto shot=showroom_camera::Preset(lo,hi,showroom_camera::Shot::ThreeQuarterA);
    if(shot.yaw!=38 || shot.fov!=27 || shot.pitch>=0) return 14;
    hi[1]=10;
    auto side=showroom_camera::Preset(lo,hi,showroom_camera::Shot::Side);
    if(side.yaw!=180) return 15;
    using namespace showroom_brdf;
    auto table=Table();
    if(table.size()!=64*64*2) return 1;
    for(float x:table) if(!std::isfinite(x) || x<0 || x>2) { std::printf("Invalid value %g\n",x); return 2; }
    float a,b; Integrate(1,.05f,a,b);
    if(a<.9f || b>.02f) return 3;
    Integrate(.1f,.2f,a,b);
    float grazing=b;
    Integrate(1,.2f,a,b);
    if(grazing<=b) return 4;
    float o[]={.25f,.25f,1},d[]={0,0,-1},p[]={0,0,0},q[]={1,0,0},r[]={0,1,0},dist=100;
    if(!showroom_pick::Triangle(o,d,p,q,r,dist) || std::fabs(dist-1)>1e-5f) return 5;
    if(showroom_pick::Triangle(o,d,p,q,r,dist)) return 6;
    std::vector<float> verts={0,0,0,1,0,0,0,1,0};
    std::vector<uint32_t> invalid={0,1,99};
    dist=100; if(showroom_pick::Mesh(o,d,verts,invalid,dist)) return 7;
    showroom_preset::Data preset, restored;
    preset.model="test vehicle"; preset.surfaces.push_back({"1234",{.2f,.4f,.6f,1}});
    preset.surfaces[0].material=(int)showroom_materials::Kind::Carbon;
    preset.reflection=true; preset.dof=true; preset.samples=8; preset.aoRadius=2;
    preset.boxes[0]={12,45,.5f,2};
    std::stringstream stream;
    if(!showroom_preset::Write(stream,preset) || !showroom_preset::Read(stream,restored) ||
       restored.model!=preset.model || restored.surfaces.size()!=1 ||
       restored.surfaces[0].shader!="1234" || restored.surfaces[0].color[3]!=1 ||
       restored.surfaces[0].material!=6 || !restored.reflection || !restored.dof ||
       restored.samples!=8 || restored.aoRadius!=2 || restored.boxes[0][3]!=2) return 8;
    std::stringstream invalidPreset("ViceWalkerShowroom 99");
    if(showroom_preset::Read(invalidPreset,restored)) return 9;
    for(int k=0;k<(int)showroom_materials::Kind::Count;k++) {
        if(!showroom_materials::Valid(k)) return 10;
        auto r=showroom_materials::Responses[k];
        if(r.metal<0 || r.metal>1 || r.roughness<0 || r.roughness>1) return 11;
    }
    if(showroom_materials::Valid(-1) || showroom_materials::Valid((int)showroom_materials::Kind::Count)) return 12;
    std::stringstream old("ViceWalkerShowroom 1\n\"test\"\n3 3 0 4 1 1 0 1\n1 0 0 6500 .8 60 0 0 1\n0 0 0\n0\n");
    if(!showroom_preset::Read(old,restored) || restored.dof || restored.samples!=1) return 13;
    std::puts("Showroom BRDF, picking and presets passed");
}
