#include <cfloat>
#include <cstring>
#include "native_animation_ui.h"
#include "rpf9.h"
#include "animation_preview.h"
#include "clothes.h"
#include "rig.h"
#include "app_common.h"
#include <DirectXMath.h>
#include "imgui.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <future>
#include <memory>
#include <numeric>
#include <string>
#include <vector>

extern "C" {
struct VwTrack { uint32_t bone,kind,value_type; float value[4]; };
void* vw_anim_open(const uint8_t*,size_t);
void vw_anim_close(void*);
size_t vw_anim_count(const void*);
size_t vw_anim_clip(const void*,size_t,uint8_t*,size_t,float*);
bool vw_anim_sample(const void*,size_t,size_t,float,VwTrack*);
}

namespace {
using Decoder=std::shared_ptr<void>;
struct Index {
    std::shared_ptr<rpf9::Archives> archives;
    std::vector<rpf9::Archives::Row> rows;
    std::string error;
};
struct Loaded { Decoder decoder; std::string error; };
struct State {
    Index index;
    Loaded loaded;
    std::future<Index> indexing;
    std::future<Loaded> loading;
    int selected=-1, clip=0, track=0;
    float time=0, speed=1;
    bool playing=false, loop=true, all=false, autoload=false, autoStarted=false, character=true, channels=false;
    std::vector<size_t> poseTracks; size_t matchedBones=0;
    char search[160]{};
    std::vector<int> visible; bool filterDirty=true;
};
State& state() { static State s; return s; }
bool ready(std::future<Index>& f) { return f.valid() && f.wait_for(std::chrono::seconds(0))==std::future_status::ready; }
bool ready(std::future<Loaded>& f) { return f.valid() && f.wait_for(std::chrono::seconds(0))==std::future_status::ready; }
std::string lower(std::string s) {
    for(char& c:s) if(c>='A' && c<='Z') c+=32;
    return s;
}
void selectRotation(State& s) {
    if(!s.loaded.decoder) return;
    auto* d=s.loaded.decoder.get(); char name[512]{}; float duration=0;
    size_t count=vw_anim_clip(d,s.clip,(uint8_t*)name,sizeof name,&duration);
    s.track=0; s.poseTracks.clear();
    for(size_t i=0;i<count;++i) {
        VwTrack v{};
        if(vw_anim_sample(d,s.clip,i,0,&v)) { if(v.kind==0x98e1750c || v.kind==0xf791a95f || v.kind==0x7aaa9f60) s.poseTracks.push_back(i); if(v.kind==0x98e1750c && s.track==0) s.track=(int)i; }
    }
}
std::vector<rig::M4> characterPose(const rig::Skeleton& rig, State& s) {
    using namespace DirectX;
    using namespace animation_preview;
    s.matchedBones=0;
    if(!s.loaded.decoder || rig.bones.empty()) return {};
    std::vector<Transform> local(rig.bones.size());
    std::vector<Matrix> original(rig.bones.size());
    std::vector<int> parents(rig.bones.size());
    std::vector<bool> decomposed(rig.bones.size(),false);
    std::vector<Matrix> bind,pose;
    bind.reserve(rig.bones.size()); pose.reserve(rig.bones.size());
    for(size_t i=0;i<rig.bones.size();++i) {
        const auto& b=rig.bones[i];
        if(b.parent < -1 || b.parent>=static_cast<int>(rig.bones.size())) return {};
        parents[i]=b.parent;
        bind.push_back(b.world);
        auto m=b.parent<0?b.world:Multiply(b.world,rig::Inverse(rig.bones[b.parent].world));
        original[i]=m;
        XMFLOAT4X4 f; for(int r=0;r<4;++r) for(int c=0;c<4;++c) f.m[r][c]=(float)m[r*4+c];
        XMVECTOR scale,rot,trans;
        if(!XMMatrixDecompose(&scale,&rot,&trans,XMLoadFloat4x4(&f))) continue;
        decomposed[i]=true;
        XMFLOAT3 sc,tr; XMFLOAT4 q;
        XMStoreFloat3(&sc,scale); XMStoreFloat3(&tr,trans); XMStoreFloat4(&q,rot);
        local[i].scale={sc.x,sc.y,sc.z}; local[i].translation={tr.x,tr.y,tr.z}; local[i].rotation={q.x,q.y,q.z,q.w};
    }
    size_t matched=0;
    for(size_t track:s.poseTracks) {
        VwTrack t{};
        if(!vw_anim_sample(s.loaded.decoder.get(),s.clip,track,s.time,&t)) continue;
        auto it=rig.at.find(t.bone); if(it==rig.at.end()) continue;
        if(!decomposed[it->second]) continue;
        auto& b=local[it->second];
        if(t.kind==0x98e1750c && t.value_type==0) b.rotation={t.value[0],t.value[1],t.value[2],t.value[3]};
        else if(t.kind==0xf791a95f && t.value_type==2) b.translation={t.value[0],t.value[1],t.value[2]};
        else if(t.kind==0x7aaa9f60 && t.value_type==2) b.scale={t.value[0],t.value[1],t.value[2]};
        else continue;
        ++matched;
    }
    s.matchedBones=matched;
    if(!matched) return {};
    std::vector<Matrix> localMatrices=original;
    for(size_t i=0;i<local.size();++i) if(decomposed[i]) localMatrices[i]=LocalMatrix(local[i]);
    if(!WorldMatrices(localMatrices,parents,pose)) return {};
    std::vector<Matrix> skin;
    if(!SkinMatrices(bind,pose,skin)) return {};
    return skin;
}
bool namedDict(const std::string& p) {
    auto s=lower(p);
    auto ends=[&](const char* suffix){size_t n=strlen(suffix);return s.size()>=n && s.compare(s.size()-n,n,suffix)==0;};
    return s.find("/clip_")!=std::string::npos || ends(".ycd") || ends(".clipdictionary");
}
void beginIndex(State& s) {
    auto paths=Rpf9AnimationPaths();
    s.loaded={}; s.index={}; s.selected=-1; s.clip=s.track=0; s.time=0; s.playing=false;
    s.indexing=std::async(std::launch::async,[paths]() mutable {
        Index result;
        try {
            if(paths.game.empty()) throw std::runtime_error("Choose the game folder in RPF9 settings first.");
            paths=Rpf9AnimationPrepare(paths);
            result.archives=std::make_shared<rpf9::Archives>();
            result.archives->Open(paths.game,paths.toc);
            auto names=result.archives->List();
            if(std::find(names.begin(),names.end(),"anim")==names.end()) throw std::runtime_error("anim.rpf was not found in the configured game folder.");
            std::vector<int> versions(256); std::iota(versions.begin(),versions.end(),0);
            result.rows=result.archives->All(versions,paths.names,"anim");
            std::sort(result.rows.begin(),result.rows.end(),[](const auto& a,const auto& b){return a.path<b.path;});
            if(result.rows.empty()) result.error="No resources found. Check the RPF9 archive tables and game configuration.";
        } catch(const std::exception& e) { result.error=e.what(); }
        return result;
    });
}
void beginLoad(State& s,int i) {
    auto archives=s.index.archives; auto row=s.index.rows.at(i);
    s.selected=i; s.loaded={}; s.clip=s.track=0; s.time=0; s.playing=false;
    s.loading=std::async(std::launch::async,[archives,row] {
        Loaded result;
        try {
            if(row.e.decoded>16*1024*1024) throw std::runtime_error("Resource exceeds the 16 MiB decoder limit.");
            auto bytes=archives->Read("anim",row.e);
            size_t n=row.e.system && row.e.system<=bytes.size()?row.e.system:bytes.size();
            void* d=vw_anim_open(bytes.data(),n);
            if(!d) throw std::runtime_error("This resource is not a supported clip dictionary, or could not be decoded.");
            result.decoder=Decoder(d,vw_anim_close);
        } catch(const std::exception& e) { result.error=e.what(); }
        return result;
    });
}
}

void NativeAnimationAutoload() { state().autoload=true; }
bool NativeAnimationBusy() {
    auto& s=state();
    return s.indexing.valid() || s.loading.valid() || (s.autoload && !s.autoStarted);
}
void NativeAnimationDraw(float height) {
    auto& s=state();
    if(ready(s.indexing)) { try{s.index=s.indexing.get(); s.filterDirty=true;}catch(const std::exception& e){s.index.error=e.what();} }
    if(ready(s.loading)) { try{s.loaded=s.loading.get(); selectRotation(s); if(s.autoload && s.loaded.decoder) { s.playing=true; if(const char* t=getenv("VW_ANIM_CAPTURE_TIME")) { s.time=std::max(0.f,(float)atof(t)); s.playing=false; } }}catch(const std::exception& e){s.loaded.error=e.what();} }
    if(s.autoload && !s.autoStarted) { s.autoStarted=true; beginIndex(s); }
    if(s.autoload && !s.indexing.valid() && !s.loading.valid() && s.selected<0 && !s.index.rows.empty()) {
        auto it=std::find_if(s.index.rows.begin(),s.index.rows.end(),[](const auto& r){return namedDict(r.path);});
        if(it!=s.index.rows.end()) beginLoad(s,(int)(it-s.index.rows.begin()));
    }
    ImGui::BeginChild("Native animation workspace",ImVec2(0,s.loaded.decoder && s.character ? 235 : height),ImGuiChildFlags_Borders);
    ImGui::TextUnformatted("Animation"); ImGui::Separator();
    bool busy=s.indexing.valid() || s.loading.valid();
    ImGui::BeginDisabled(busy);
    if(ImGui::Button("Read anim.rpf")) beginIndex(s);
    ImGui::EndDisabled();
    ImGui::SameLine(); ImGui::TextDisabled("Uses the game folder and RPF9 archive tables");
    if(s.indexing.valid()) ImGui::TextUnformatted("Reading animation archive index...");
    if(!s.index.error.empty()) ImGui::TextWrapped("%s",s.index.error.c_str());
    if(s.loading.valid()) ImGui::TextUnformatted("Decoding selected resource...");
    if(!s.loaded.error.empty()) ImGui::TextWrapped("%s",s.loaded.error.c_str());
    if(s.index.archives && !s.index.rows.empty() && (!s.loaded.decoder || ImGui::CollapsingHeader("Browse animation resources"))) {
        if(ImGui::InputTextWithHint("##animsearch","Search animation resources",s.search,sizeof(s.search))) s.filterDirty=true;
        ImGui::SameLine(); if(ImGui::Checkbox("All resources", &s.all)) s.filterDirty=true;
        if(s.filterDirty) {
            auto query=lower(s.search); s.visible.clear();
            for(size_t i=0;i<s.index.rows.size();++i) {
                const auto& path=s.index.rows[i].path;
                if((s.all || namedDict(path)) && (query.empty() || lower(path).find(query)!=std::string::npos)) s.visible.push_back((int)i);
            }
            s.filterDirty=false;
        }
        const auto& visible=s.visible;
        ImGui::TextDisabled("%zu matching resources",visible.size());
        if(ImGui::BeginChild("Animation resources",ImVec2(0,145),ImGuiChildFlags_Borders)) {
            ImGuiListClipper clipper; clipper.Begin((int)visible.size());
            while(clipper.Step()) for(int k=clipper.DisplayStart;k<clipper.DisplayEnd;++k) {
                int i=visible[k]; ImGui::PushID(i);
                if(ImGui::Selectable(s.index.rows[i].path.c_str(),s.selected==i,0) && !busy && s.selected!=i) beginLoad(s,i);
                ImGui::PopID();
            }
        }
        ImGui::EndChild();
    }
    if(s.loaded.decoder) {
        auto* d=s.loaded.decoder.get(); size_t count=vw_anim_count(d);
        s.clip=std::clamp(s.clip,0,(int)count-1);
        char name[512]{}; float duration=0;
        size_t tracks=vw_anim_clip(d,s.clip,(uint8_t*)name,sizeof name,&duration);
        if(ImGui::BeginCombo("Clip",name[0]?name:"Unnamed clip")) {
            for(size_t i=0;i<count;++i) {
                char n[512]{}; float t=0; vw_anim_clip(d,i,(uint8_t*)n,sizeof n,&t);
                if(ImGui::Selectable(n[0]?n:"Unnamed clip",(int)i==s.clip)) {s.clip=(int)i;s.time=0;s.playing=false;selectRotation(s);}
            }
            ImGui::EndCombo();
        }
        if(duration>0 && std::isfinite(duration)) {
            if(ImGui::Button(s.playing?"Pause":"Play")) s.playing=!s.playing;
            ImGui::SameLine(); if(ImGui::Button("<<")) {s.playing=false;s.time=std::max(0.f,s.time-1.f/30);}
            ImGui::SameLine(); if(ImGui::Button(">>")) {s.playing=false;s.time=std::min(duration,s.time+1.f/30);}
            ImGui::SameLine(); ImGui::Checkbox("Loop",&s.loop);
            ImGui::SliderFloat("Speed",&s.speed,.25f,2.f);
            if(ImGui::SliderFloat("Timeline",&s.time,0,duration,"%.3f s")) s.playing=false;
            if(s.playing) {
                s.time+=ImGui::GetIO().DeltaTime*s.speed;
                if(s.time>=duration) {if(s.loop) s.time=std::fmod(s.time,duration); else {s.time=duration;s.playing=false;}}
            }
        }
        ImGui::Checkbox("Character preview", &s.character);
        ImGui::SameLine(); ImGui::Checkbox("Channel inspector", &s.channels);
        ImGui::TextDisabled("%zu tracks | %zu skeletal channels | %zu matched to character",tracks,s.poseTracks.size(),s.matchedBones);
        if(s.character && !s.matchedBones) ImGui::TextWrapped("Choose a compatible character or clip. Only matching bone channels are applied.");
        if(tracks && s.channels) {
            s.track=std::clamp(s.track,0,(int)tracks-1);
            ImGui::SliderInt("Track",&s.track,0,(int)tracks-1);
            VwTrack sample{};
            if(vw_anim_sample(d,s.clip,s.track,s.time,&sample)) {
                ImGui::Text("Bone %08X | channel %08X | type %u",sample.bone,sample.kind,sample.value_type);
                ImGui::Text("%.4f  %.4f  %.4f  %.4f",sample.value[0],sample.value[1],sample.value[2],sample.value[3]);
                if(sample.value_type==0) {
                    animation_preview::Transform tr;
                    for(int k=0;k<4;++k) tr.rotation[k]=sample.value[k];
                    auto m=animation_preview::LocalMatrix(tr);
                    ImVec2 sz(std::max(100.f,ImGui::GetContentRegionAvail().x),180);
                    ImVec2 p=ImGui::GetCursorScreenPos();
                    ImGui::InvisibleButton("rotation-channel",sz);
                    auto* dl=ImGui::GetWindowDrawList();
                    dl->AddRectFilled(p,ImVec2(p.x+sz.x,p.y+sz.y),IM_COL32(21,27,36,255),5);
                    ImVec2 c(p.x+sz.x*.5f,p.y+sz.y*.55f);
                    auto project=[&](double x,double y,double z) {return ImVec2(c.x+float(x-.55*y)*58,c.y-float(z+.35*x+.35*y)*58);};
                    const ImU32 colors[]={IM_COL32(255,100,100,255),IM_COL32(100,220,125,255),IM_COL32(95,160,255,255)};
                    for(int k=0;k<3;++k) {
                        auto end=project(m[k*4],m[k*4+1],m[k*4+2]);
                        dl->AddLine(c,end,colors[k],3); dl->AddCircleFilled(end,4,colors[k]);
                    }
                    dl->AddCircleFilled(c,4,IM_COL32(235,235,235,255));
                    dl->AddText(ImVec2(p.x+10,p.y+8),IM_COL32(200,210,225,255),"Local rotation channel");
                }
                if(duration>0 && std::isfinite(duration)) {
                    float values[120]{};
                    for(int i=0;i<120;++i) {VwTrack v{}; if(vw_anim_sample(d,s.clip,s.track,duration*i/119.f,&v)) values[i]=v.value[0];}
                    ImGui::PlotLines("Track X",values,120,0,nullptr,FLT_MAX,FLT_MAX,ImVec2(-1,90));
                }
            }
        }
    } else if(!s.index.archives && !s.indexing.valid()) {
        ImGui::TextWrapped("Read anim.rpf, then select a clip dictionary. Playback shows decoded animation channels. Character skinning requires a matching rig.");
    }
    ImGui::EndChild();
    if(s.loaded.decoder && s.character) {
        clothes::SetPoseProvider([](const rig::Skeleton& rig){return characterPose(rig,state());});
        Rpf9ClothesDraw(std::max(100.f,height-239));
    } else clothes::SetPoseProvider({});
}
void NativeAnimationShutdown() {
    clothes::SetPoseProvider({});
    auto& s=state();
    if(s.indexing.valid()) s.indexing.wait();
    if(s.loading.valid()) s.loading.wait();
    s.loaded={}; s.index={};
}

#include <filesystem>
#include <fstream>
int NativeAnimationCheck(const std::wstring& game,const std::wstring& toc,const std::wstring& names,const std::wstring& report) {
    std::ofstream out{std::filesystem::path(report)};
    try {
        rpf9::Archives a; a.Open(game,toc);
        std::vector<int> versions(256); std::iota(versions.begin(),versions.end(),0);
        auto rows=a.All(versions,names,"anim");
        out<<"Resource entries: "<<rows.size()<<"\n";
        std::stable_sort(rows.begin(),rows.end(),[](const auto& a,const auto& b){return (a.path.find("clip_")!=std::string::npos) > (b.path.find("clip_")!=std::string::npos);});
        size_t tried=0,ok=0,tracks=0,matched=0;
        rig::Skeleton skeleton;
        try { skeleton=rig::Main(a,true); out<<"Male skeleton bones: "<<skeleton.bones.size()<<"\n"; }
        catch(const std::exception& e) {out<<"Skeleton error: "<<e.what()<<"\n";}
        for(const auto& r:rows) {
            if(tried>=250 || ok>=3) break;
            if(r.e.decoded>16*1024*1024) continue;
            ++tried;
            try {
                auto b=a.Read("anim",r.e);
                size_t n=r.e.system && r.e.system<=b.size()?r.e.system:b.size();
                auto d=Decoder(vw_anim_open(b.data(),n),vw_anim_close);
                if(!d) continue;
                ++ok; size_t count=vw_anim_count(d.get());
                out<<"Decoded dictionary "<<ok<<": clips="<<count;
                if(count) {
                    char name[512]{}; float duration=0; VwTrack t{};
                    size_t ntracks=vw_anim_clip(d.get(),0,(uint8_t*)name,sizeof name,&duration);
                    bool sampled=ntracks && vw_anim_sample(d.get(),0,0,duration*.5f,&t);
                    tracks+=sampled?1:0;
                    size_t hits=0;
                    for(size_t j=0;j<ntracks;++j) {
                        VwTrack v{};
                        if(vw_anim_sample(d.get(),0,j,0,&v) && skeleton.at.count(v.bone) &&
                           (v.kind==0x98e1750c || v.kind==0xf791a95f || v.kind==0x7aaa9f60)) ++hits;
                    }
                    matched+=hits; out<<" rig_matches="<<hits;
                    out<<" tracks="<<ntracks<<" sampled="<<sampled<<" duration="<<duration;
                }
                out<<"\n";
            } catch(const std::exception& e) { if(tried<=3) out<<"Read error: "<<e.what()<<"\n"; }
        }
        out<<"Matched skeletal channels: "<<matched<<"\n";
        out<<"Tried: "<<tried<<" decoded: "<<ok<<" sampled: "<<tracks<<"\n";
        return ok && tracks ? 0:1;
    } catch(const std::exception& e) {out<<"Error: "<<e.what()<<"\n";return 2;}
}