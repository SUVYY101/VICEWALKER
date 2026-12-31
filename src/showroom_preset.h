#pragma once
#include <array>
#include <cmath>
#include <iomanip>
#include <istream>
#include <ostream>
#include <string>
#include <vector>
#include "showroom_materials.h"

namespace showroom_preset {
struct Surface {
    std::string shader;
    std::array<float,4> color{};
    int material=0;
};
struct Data {
    std::string model;
    int lighting=3, quality=3, finish=0, shadow=4;
    bool floor=true, shadows=true, flakes=false, colors=true;
    float intensity=1, rotation=0, exposure=0, temperature=6500, ao=.8f;
    float fov=60, yaw=0, pitch=0, distance=1;
    bool reflection=false, dof=false;
    float reflectionIntensity=.55f, reflectionRoughness=.2f, focus=1, aperture=4, aoRadius=1, softness=1;
    int aoQuality=2, samples=1;
    std::array<std::array<float,4>,3> boxes={{{-32,48,.85f,1},{169,34,.65f,1},{87,31,.85f,1}}};
    std::array<float,3> target{};
    std::vector<Surface> surfaces;
};
inline bool Write(std::ostream& out,const Data& d) {
    out<<"ViceWalkerShowroom 2\n"<<std::quoted(d.model)<<"\n"
       <<d.lighting<<" "<<d.quality<<" "<<d.finish<<" "<<d.shadow<<" "
       <<d.floor<<" "<<d.shadows<<" "<<d.flakes<<" "<<d.colors<<"\n"
       <<std::setprecision(9)<<d.intensity<<" "<<d.rotation<<" "<<d.exposure<<" "
       <<d.temperature<<" "<<d.ao<<" "<<d.fov<<" "<<d.yaw<<" "<<d.pitch<<" "<<d.distance<<"\n";
    for(float v:d.target) out<<v<<" ";
    out<<"\n"<<d.reflection<<" "<<d.dof<<" "<<d.reflectionIntensity<<" "<<d.reflectionRoughness<<" "
       <<d.focus<<" "<<d.aperture<<" "<<d.aoRadius<<" "<<d.softness<<" "<<d.aoQuality<<" "<<d.samples<<"\n";
    for(auto& box:d.boxes) { for(float v:box) out<<v<<" "; out<<"\n"; }
    out<<d.surfaces.size()<<"\n";
    for(const auto& s:d.surfaces) {
        out<<std::quoted(s.shader);
        for(float v:s.color) out<<" "<<v;
        out<<" "<<s.material<<"\n";
    }
    return bool(out);
}
inline bool Read(std::istream& in,Data& result) {
    Data d; std::string magic; int version=0;
    if(!(in>>magic>>version) || magic!="ViceWalkerShowroom" || (version!=1 && version!=2) ||
       !(in>>std::quoted(d.model)>>d.lighting>>d.quality>>d.finish>>d.shadow
        >>d.floor>>d.shadows>>d.flakes>>d.colors>>d.intensity>>d.rotation
        >>d.exposure>>d.temperature>>d.ao>>d.fov>>d.yaw>>d.pitch>>d.distance)) return false;
    auto range=[](float v,float lo,float hi){return std::isfinite(v)&&v>=lo&&v<=hi;};
    if(d.lighting<0||d.lighting>8||d.quality<0||d.quality>3||d.finish<0||d.finish>4||
       d.shadow<0||d.shadow>4||!range(d.intensity,.1f,3)||!range(d.rotation,-180,180)||
       !range(d.exposure,-3,3)||!range(d.temperature,3500,10000)||!range(d.ao,0,1)||
       !range(d.fov,1,85)||!range(d.yaw,-100000,100000)||!range(d.pitch,-10,10)||
       !range(d.distance,.001f,10000000)) return false;
    for(float& v:d.target) if(!(in>>v)||!range(v,-10000000,10000000)) return false;
    if(version==2) {
        if(!(in>>d.reflection>>d.dof>>d.reflectionIntensity>>d.reflectionRoughness>>d.focus>>d.aperture
             >>d.aoRadius>>d.softness>>d.aoQuality>>d.samples) || !range(d.reflectionIntensity,0,1) ||
           !range(d.reflectionRoughness,0,1) || !range(d.focus,.5f,2) || !range(d.aperture,1.4f,16) ||
           !range(d.aoRadius,.25f,4) || !range(d.softness,0,2) || d.aoQuality<0 || d.aoQuality>2 ||
           (d.samples!=1 && d.samples!=4 && d.samples!=8 && d.samples!=16)) return false;
        for(auto& b:d.boxes) if(!(in>>b[0]>>b[1]>>b[2]>>b[3]) || !range(b[0],-180,180) ||
            !range(b[1],-80,85) || !range(b[2],.08f,2) || !range(b[3],0,4)) return false;
    }
    size_t count=0;
    if(!(in>>count)||count>100000) return false;
    d.surfaces.resize(count);
    for(auto& s:d.surfaces) {
        if(!(in>>std::quoted(s.shader))) return false;
        for(float& v:s.color) if(!(in>>v)||!range(v,0,1)) return false;
        if(version==2 && (!(in>>s.material) || !showroom_materials::Valid(s.material))) return false;
    }
    result=std::move(d); return true;
}
}
