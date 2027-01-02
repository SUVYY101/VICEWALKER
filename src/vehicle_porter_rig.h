#pragma once
#include "vehicle_porter.h"
#include <map>
#include <set>
namespace porter_native_rig {
using porter::Vec;
// Native bone translations are parent-local. Compose the hierarchy before
// using a bone origin as a world-space preview pivot.
using Quat=std::array<float,4>;
inline Quat multiply(const Quat& a,const Quat& b) {
    return {a[3]*b[0]+a[0]*b[3]+a[1]*b[2]-a[2]*b[1],
            a[3]*b[1]-a[0]*b[2]+a[1]*b[3]+a[2]*b[0],
            a[3]*b[2]+a[0]*b[1]-a[1]*b[0]+a[2]*b[3],
            a[3]*b[3]-a[0]*b[0]-a[1]*b[1]-a[2]*b[2]};
}
inline Vec rotate(const Quat& q,const Vec& v) {
    auto r=multiply(multiply(q,{v[0],v[1],v[2],0}),{-q[0],-q[1],-q[2],q[3]});
    return {r[0],r[1],r[2]};
}
struct Bone {std::string name; int parent=-1; Vec translation{}; Quat rotation{0,0,0,1};};

template<class J> inline std::vector<Bone> load(const J& meta) {
    std::vector<Bone> out;
    if(!meta["bones"].isArr()) return out;
    for(auto& b:meta["bones"].arr) {
        Bone bone; bone.name=b["name"].str(); bone.parent=b["parent"].i32(-1);
        if(b["translation"].size()!=3 || b["rotation"].size()!=4) throw std::runtime_error("Invalid native bone transform");
        for(int k=0;k<3;++k) bone.translation[k]=(float)b["translation"][(size_t)k].num();
        float norm=0;
        for(int k=0;k<4;++k) {bone.rotation[k]=(float)b["rotation"][(size_t)k].num(); norm+=bone.rotation[k]*bone.rotation[k];}
        if(!std::isfinite(norm) || norm<1e-8f) throw std::runtime_error("Invalid native bone rotation");
        for(auto& x:bone.rotation) x/=std::sqrt(norm);
        out.push_back(bone);
    }
    return out;
}
inline Vec origin(const std::vector<Bone>& bones,size_t index) {
    if(index>=bones.size()) throw std::runtime_error("Invalid bone index");
    Vec p=bones[index].translation;
    int parent=bones[index].parent;
    size_t steps=0;
    while(parent>=0) {
        if((size_t)parent>=bones.size() || ++steps>bones.size()) throw std::runtime_error("Invalid bone hierarchy");
        auto& b=bones[(size_t)parent];
        p=rotate(b.rotation,p);
        for(int k=0;k<3;++k) p[k]+=b.translation[k];
        parent=b.parent;
    }
    for(float x:p) if(!std::isfinite(x)) throw std::runtime_error("Invalid bone position");
    return p;
}
inline std::vector<size_t> sameComponent(const porter::Project& p,size_t selected) {
    std::vector<size_t> out;
    if(selected>=p.original.parts.size()) return out;
    auto& name=p.original.parts[selected].componentName;
    if(name.empty()) return {selected};
    for(size_t i=0;i<p.original.parts.size();++i)
        if(p.original.parts[i].componentName==name) out.push_back(i);
    return out;
}
inline std::string suggestedRole(const std::string& source) {
    auto n=porter::lower(source);
    static const std::map<std::string,std::string> names={
        {"wheel_lf","Front left wheel"},{"wheel_rf","Front right wheel"},
        {"wheel_lr","Rear left wheel"},{"wheel_rr","Rear right wheel"},
        {"wheel_f","Front wheel"},{"wheel_r","Rear wheel"},
        {"bonnet","Hood"},{"boot","Trunk"},{"steeringwheel","Steering wheel"},
        {"door_dside_f","Door"},{"door_dside_r","Door"},{"door_pside_f","Door"},{"door_pside_r","Door"},
        {"chassis","Chassis"}
    };
    auto it=names.find(n); return it==names.end()?"Unassigned":it->second;
}
inline void applyGroup(porter::Project& p,size_t selected) {
    for(auto i:sameComponent(p,selected)) if(i!=selected) p.components[i]=p.components[selected];
}
inline bool setPreviewAngle(porter::Project& p,size_t selected,int axis,float degrees) {
    if(selected>=p.components.size() || axis<0 || axis>2 || !std::isfinite(degrees)) return false;
    for(auto i:sameComponent(p,selected)) {
        p.components[i].rotation={0,0,0}; p.components[i].rotation[axis]=degrees;
        p.components[i].pivot=p.components[selected].pivot;
    }
    return true;
}
inline bool hingeRole(const std::string& role);
inline size_t setAllHinges(porter::Project& p,int axis,float degrees) {
    if(axis<0 || axis>2 || !std::isfinite(degrees)) return 0;
    std::set<std::string> visited;
    size_t count=0;
    for(size_t i=0;i<p.components.size();++i) {
        if(!p.components[i].enabled || !hingeRole(p.components[i].role)) continue;
        auto& name=p.original.parts[i].componentName;
        if(!name.empty() && !visited.insert(name).second) continue;
        setPreviewAngle(p,i,axis,degrees); ++count;
    }
    return count;
}
inline bool hingeRole(const std::string& role) {
    return role=="Door" || role=="Hood" || role=="Trunk" || role=="Passenger door";
}
}