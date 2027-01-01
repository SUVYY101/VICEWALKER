#pragma once
#include "world_view.h"
#include "vehicle_porter.h"
#include <memory>
#include <functional>

namespace porter_showroom {
struct Preview {
    std::unique_ptr<WorldView> view;
    uint64_t installed=0, pending=0;
    double changed=0;
    bool framed=false, compare=true, wire=false;
    void shutdown() {
        if(view) { view->Shutdown(); view.reset(); }
        installed=pending=0; framed=false;
    }
};
inline Preview& state() { static Preview s; return s; }
inline uint64_t signature(const porter::Project& p,uint64_t generation) {
    uint64_t h=14695981039346656037ull;
    auto bytes=[&](const void* data,size_t n) {
        auto b=(const unsigned char*)data;
        for(size_t i=0;i<n;++i) {h^=b[i]; h*=1099511628211ull;}
    };
    bytes(&generation,sizeof generation);
    for(size_t i=0;i<p.components.size();++i) {
        auto& c=p.components[i]; auto& m=p.materials[i];
        bytes(&c.enabled,sizeof c.enabled); bytes(c.pivot.data(),sizeof(c.pivot));
        bytes(c.translation.data(),sizeof(c.translation)); bytes(c.rotation.data(),sizeof(c.rotation));
        bytes(m.baseColor.data(),sizeof(m.baseColor)); bytes(&m.metallic,sizeof m.metallic);
        bytes(&m.roughness,sizeof m.roughness); bytes(&m.alphaCutoff,sizeof m.alphaCutoff);
        for(auto* s:{&m.alphaMode,&m.textureReference,&m.normalTexture,&m.roughnessTexture,&m.metallicTexture})
            bytes(s->data(),s->size());
    }
    return h ? h : 1;
}
inline void install(Preview& s,const porter::Project& p,uint64_t key) {
    auto converted=porter::converted(p);
    editor::ModelAsset scene; scene.id="porter-preview"; scene.name=p.name;
    float span=std::max(p.high[0]-p.low[0],p.high[1]-p.low[1]);
    float offset=std::max(span,0.01f)*.65f;
    auto add=[&](const editor::ModelAsset& a,float dx,bool edited) {
        for(size_t i=0;i<a.parts.size();++i) {
            if(edited && !p.components[i].enabled) continue;
            auto part=a.parts[i];
            for(auto& v:part.vertices) v.position[0]+=dx;
            scene.parts.push_back(std::move(part));
        }
    };
    if(s.compare) add(p.original,-offset,false);
    add(converted,s.compare?offset:0,true);
    float lo[3]={p.low[0]- (s.compare?offset:0),p.low[1],p.low[2]};
    float hi[3]={p.high[0]+(s.compare?offset:0),p.high[1],p.high[2]};
    // Include edited bounds so moved components remain in frame.
    for(auto& part:scene.parts) for(auto& v:part.vertices)
        for(int k=0;k<3;++k) {lo[k]=std::min(lo[k],v.position[k]); hi[k]=std::max(hi[k],v.position[k]);}
    std::vector<WorldEntity> ents(1); std::vector<WorldEntitySrc> src(1);
    std::vector<WorldModel> models;
    ents[0].model=0; ents[0].parent=-1; ents[0].lodDist=1e9f;
    src[0].rot[3]=1; src[0].sxy=src[0].sz=1;
    memcpy(src[0].bmin,lo,12); memcpy(src[0].bmax,hi,12);
    auto& v=*s.view;
    float yaw=v.yaw*57.29578f,pitch=v.pitch*57.29578f,dist=v.orbitDist;
    v.SetWorld(std::move(ents),std::move(src),std::move(models),lo,hi);
    int id=v.InstallPreviewAsset(scene);
    if(id!=0) throw std::runtime_error("Showroom preview exceeded its upload budget");
    if(!s.framed) {v.Frame(lo,hi,35,-18); s.framed=true;}
    else { for(int k=0;k<3;++k) v.target[k]=(lo[k]+hi[k])*.5f; v.yaw=yaw/57.29578f; v.pitch=pitch/57.29578f; v.orbitDist=dist; }
    s.installed=key;
}
inline void draw(const porter::Project& p,uint64_t generation,ID3D11Device* dev,ID3D11DeviceContext* ctx) {
    auto& s=state();
    ImGui::Checkbox("Compare original / converted",&s.compare);
    ImGui::SameLine(); ImGui::Checkbox("Wireframe",&s.wire);
    ImGui::SameLine(); if(ImGui::Button("Frame")) s.framed=false;
    ImGui::TextUnformatted(s.compare?"Original (left) / Converted (right)":"Converted preview");
    if(!dev || !ctx) return;
    if(!s.view) {
        s.view=std::make_unique<WorldView>(); s.view->Init(dev,ctx);
        s.view->orbit=true; s.view->allowRt=false; s.view->rtShadows=false;
        s.view->showroom.enabled=true; s.view->showroom.floor=false; s.view->showroom.floorReflection=false;
    }
    auto key=signature(p,generation)^(s.compare?0ull:0x9e3779b97f4a7c15ull);
    if(key!=s.pending) {s.pending=key; s.changed=ImGui::GetTime();}
    if(key!=s.installed && (!s.installed || ImGui::GetTime()-s.changed>.35)) {
        try {install(s,p,key);} catch(const std::exception& e) {ImGui::TextWrapped("%s",e.what()); return;}
    }
    if(!s.framed) {auto lo=p.low,hi=p.high; float d=std::max(hi[0]-lo[0],hi[1]-lo[1])*.65f;
        if(s.compare) {lo[0]-=d;hi[0]+=d;} s.view->Frame(lo.data(),hi.data(),35,-18); s.framed=true;}
    s.view->wire=s.wire;
    if(!s.view->models().empty() && s.view->models()[0].state==WorldModel::Failed) ImGui::TextUnformatted("Showroom upload failed.");
    auto size=ImGui::GetContentRegionAvail();
    if(size.x>20 && size.y>20) s.view->Draw(size.x,size.y);
}
}
