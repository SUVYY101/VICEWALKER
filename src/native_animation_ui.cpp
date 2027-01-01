#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <cfloat>
#include <cstring>
#include "native_animation_ui.h"
#include "rpf9.h"
#include "animation_preview.h"
#include "studio_timeline.h"
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <commdlg.h>
#include <unordered_map>
#include <filesystem>
#include <fstream>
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
    studio::Scene scene;
    std::vector<studio::Scene> undo,redo;
    std::unordered_map<int,std::vector<size_t>> layerTracks;
    bool studioOpen=false, scenePlaying=false;
    float sceneTime=0, studioHeight=280;
    std::string sceneStatus;
    std::wstring sceneFile, lastRecovery;
    double nextRecovery=0;
    bool rootTranslation=true, favoritesOnly=false;
    float minDuration=0,maxDuration=60;
    char clipSearch[100]{};
    char sourceHash[16]{},targetHash[16]{};
    std::vector<uint32_t> unresolved;
    std::vector<std::pair<uint32_t,std::string>> rigNames;
    size_t missingChannels=0;
    std::unordered_map<std::string,std::vector<int>> favorites;
    std::vector<int> recent;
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
    s.matchedBones=0; s.missingChannels=0; s.unresolved.clear(); s.rigNames.clear();
    if(!s.loaded.decoder || rig.bones.empty()) return {};
    for(const auto& entry:rig.at) s.rigNames.emplace_back(entry.first,rig.bones[entry.second].name);
    std::sort(s.rigNames.begin(),s.rigNames.end(),[](auto& a,auto& b){return a.second<b.second;});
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
    const auto bindLocal=local;
    size_t matched=0;
    auto apply=[&](int clip,float time,const std::vector<size_t>& tracks,float weight,bool additive=false) {
        for(size_t track:tracks) {
            VwTrack t{};
            if(!vw_anim_sample(s.loaded.decoder.get(),clip,track,time,&t)) continue;
            uint32_t bone=t.bone;
            if(s.studioOpen) for(const auto& m:s.scene.mappings) if(m.first==bone) {bone=m.second;break;}
            auto it=rig.at.find(bone);
            if(it==rig.at.end()) {
                ++s.missingChannels;
                if(s.unresolved.size()<128 && std::find(s.unresolved.begin(),s.unresolved.end(),t.bone)==s.unresolved.end()) s.unresolved.push_back(t.bone);
                continue;
            }
            if(!decomposed[it->second]) continue;
            auto& b=local[it->second]; Transform target=additive?bindLocal[it->second]:b;
            if(t.kind==0x98e1750c && t.value_type==0) target.rotation={t.value[0],t.value[1],t.value[2],t.value[3]};
            else if(t.kind==0xf791a95f && t.value_type==2) {
                if(!s.rootTranslation && rig.bones[it->second].parent<0) continue;
                target.translation={t.value[0],t.value[1],t.value[2]};
            }
            else if(t.kind==0x7aaa9f60 && t.value_type==2) target.scale={t.value[0],t.value[1],t.value[2]};
            else continue;
            b=additive?Additive(b,bindLocal[it->second],target,weight):Interpolate(b,target,weight); ++matched;
        }
    };
    bool sceneActive=s.studioOpen && !s.scene.layers.empty() && s.selected>=0 &&
        s.scene.dictionary==s.index.rows[s.selected].path;
    if(sceneActive) {
        auto* d=s.loaded.decoder.get();
        for(const auto& l:s.scene.layers) {
            float w=studio::Weight(l,s.sceneTime);
            if(w<=0 || l.clip<0 || (size_t)l.clip>=vw_anim_count(d)) continue;
            auto found=s.layerTracks.find(l.clip);
            if(found==s.layerTracks.end()) {
                std::vector<size_t> tracks; char name[512]{}; float duration=0;
                size_t n=vw_anim_clip(d,l.clip,(uint8_t*)name,sizeof name,&duration);
                for(size_t i=0;i<n;++i) { VwTrack t{}; if(vw_anim_sample(d,l.clip,i,0,&t) &&
                    (t.kind==0x98e1750c || t.kind==0xf791a95f || t.kind==0x7aaa9f60)) tracks.push_back(i); }
                found=s.layerTracks.emplace(l.clip,std::move(tracks)).first;
            }
            char name[512]{}; float duration=0; vw_anim_clip(d,l.clip,(uint8_t*)name,sizeof name,&duration);
            apply(l.clip,std::clamp(studio::LocalTime(l,s.sceneTime),0.f,std::max(0.f,duration)),found->second,w,l.additive);
        }
    } else apply(s.clip,s.time,s.poseTracks,1);
    s.matchedBones=matched;
    if(const char* path=getenv("VW_ANIM_DIAGNOSTICS")) {
        static bool written=false;
        if(!written && !rig.bones.empty()) {
            std::ofstream out(path,std::ios::app); out<<"bones="<<rig.bones.size()<<" matched="<<matched<<" missing="<<s.missingChannels<<"\n"; written=true;
        }
    }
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
    s.recent.clear(); s.layerTracks.clear(); s.selected=i; s.loaded={}; s.clip=s.track=0; s.time=0; s.playing=false;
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
void checkpoint(State& s) {
    s.undo.push_back(s.scene); if(s.undo.size()>64) s.undo.erase(s.undo.begin()); s.redo.clear();
}
std::wstring sceneOpenDialog() {
    wchar_t path[32768]{}; OPENFILENAMEW o={sizeof o}; o.lpstrFile=path; o.nMaxFile=32768;
    o.lpstrFilter=L"ViceWalker scenes (*.vwscene)\0*.vwscene\0\0";
    o.Flags=OFN_FILEMUSTEXIST|OFN_NOCHANGEDIR;
    return GetOpenFileNameW(&o)?std::wstring(path):std::wstring();
}
bool writeScene(const std::wstring& path,const studio::Scene& scene) {
    auto temp=path+L".tmp";
    std::ofstream f(std::filesystem::path(temp),std::ios::binary|std::ios::trunc);
    f<<studio::Save(scene); f.close();
    if(!f) return false;
    return MoveFileExW(temp.c_str(),path.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)!=0;
}
void drawStudio(State& s) {
    if(!s.studioOpen) return;
    ImGui::BeginChild("Cinematic Studio",ImVec2(0,s.studioHeight),ImGuiChildFlags_Borders);
    ImGui::TextUnformatted("Cinematic Studio | original scene timeline");
    if(ImGui::Button("Save scene")) {
        auto path=SaveFileDialog(L"scene.vwscene",L"ViceWalker scenes (*.vwscene)\0*.vwscene\0\0",L"vwscene");
        if(!path.empty()) try {
            if(!writeScene(path,s.scene)) throw std::runtime_error("Could not save scene");
            s.sceneFile=path; s.lastRecovery.clear(); s.sceneStatus="Scene saved.";
        } catch(const std::exception& e) {s.sceneStatus=e.what();}
    }
    ImGui::SameLine();
    if(ImGui::Button("Open scene") && !s.loading.valid() && !s.indexing.valid()) {
        auto path=sceneOpenDialog();
        if(!path.empty()) try {
            std::ifstream f(std::filesystem::path(path),std::ios::binary|std::ios::ate);
            if(!f || f.tellg()<0 || f.tellg()>1024*1024) throw std::runtime_error("Invalid scene file");
            size_t n=(size_t)f.tellg(); f.seekg(0); std::string data(n,'\0'); f.read(data.data(),n);
            auto scene=studio::Load(data);
            auto it=std::find_if(s.index.rows.begin(),s.index.rows.end(),[&](const auto& r){return r.path==scene.dictionary;});
            if(it==s.index.rows.end()) throw std::runtime_error("Read anim.rpf first; scene dictionary was not found.");
            checkpoint(s); s.scene=std::move(scene); s.sceneFile=path; s.lastRecovery.clear(); s.sceneTime=s.scene.loopIn; s.scenePlaying=false;
            if(s.selected!=(int)(it-s.index.rows.begin()) || !s.loaded.decoder) beginLoad(s,(int)(it-s.index.rows.begin()));
            s.sceneStatus="Scene opened.";
        } catch(const std::exception& e) {s.sceneStatus=e.what();}
    }
    ImGui::SameLine(); ImGui::BeginDisabled(s.undo.empty());
    if(ImGui::Button("Undo")) {s.redo.push_back(s.scene);s.scene=s.undo.back();s.undo.pop_back();}
    ImGui::EndDisabled(); ImGui::SameLine(); ImGui::BeginDisabled(s.redo.empty());
    if(ImGui::Button("Redo")) {s.undo.push_back(s.scene);s.scene=s.redo.back();s.redo.pop_back();}
    ImGui::EndDisabled(); ImGui::SameLine(); ImGui::SetNextItemWidth(75);
    if(ImGui::DragFloat("FPS",&s.scene.fps,1,1,120,"%.0f")) s.scene.fps=std::clamp(s.scene.fps,1.f,120.f);
    ImGui::Checkbox("Loop region",&s.scene.loop); ImGui::SameLine();
    ImGui::SetNextItemWidth(85); ImGui::DragFloat("In",&s.scene.loopIn,.05f,0,s.scene.loopOut);
    ImGui::SameLine(); ImGui::SetNextItemWidth(85); ImGui::DragFloat("Out",&s.scene.loopOut,.05f,s.scene.loopIn,86400);
    if(ImGui::Button(s.scenePlaying?"Pause":"Play")) s.scenePlaying=!s.scenePlaying;
    ImGui::SameLine(); if(ImGui::Button("Stop")) {s.scenePlaying=false;s.sceneTime=s.scene.loopIn;}
    ImGui::SameLine(); if(ImGui::Button("< frame")) {s.scenePlaying=false;s.sceneTime=std::max(0.f,s.sceneTime-1/s.scene.fps);}
    ImGui::SameLine(); if(ImGui::Button("frame >")) {s.scenePlaying=false;s.sceneTime=std::min(s.scene.loopOut,s.sceneTime+1/s.scene.fps);}
    ImGui::SameLine(); float end=std::max(s.scene.loopOut,.01f);
    if(ImGui::SliderFloat("Scene time",&s.sceneTime,0,end,"%.3f s")) s.scenePlaying=false;
    if(s.scenePlaying) {
        s.sceneTime+=ImGui::GetIO().DeltaTime;
        if(s.sceneTime>=end) {
            float span=end-s.scene.loopIn;
            if(s.scene.loop && span>0) s.sceneTime=s.scene.loopIn+std::fmod(s.sceneTime-s.scene.loopIn,span);
            else {s.sceneTime=end;s.scenePlaying=false;}
        }
    }
    ImGui::BeginDisabled(!s.loaded.decoder || s.selected<0 || s.scene.layers.size()>=256);
    if(ImGui::Button("Add selected clip")) {
        const auto& path=s.index.rows[s.selected].path;
        if(s.scene.layers.empty() || s.scene.dictionary==path) {
            checkpoint(s); s.scene.dictionary=path; studio::Layer l; l.clip=s.clip;
            char name[512]{}; float duration=0; vw_anim_clip(s.loaded.decoder.get(),s.clip,(uint8_t*)name,sizeof name,&duration);
            l.length=std::max(.01f,duration); s.scene.layers.push_back(l); s.sceneTime=0; s.playing=false;
            s.sceneStatus.clear();
        } else s.sceneStatus="Use clips from the scene dictionary or start a new scene.";
    }
    ImGui::EndDisabled(); ImGui::SameLine();
    if(ImGui::Button("New scene")) {checkpoint(s);s.scene={};s.sceneFile.clear();s.lastRecovery.clear();s.sceneTime=0;s.scenePlaying=false;}
    if(ImGui::CollapsingHeader("Skeleton mapping")) {
        ImGui::TextDisabled("%zu matched channels | %zu unresolved channels",s.matchedBones,s.missingChannels);
        ImGui::TextWrapped("Overrides match hashes only. Rest-pose conversion is not available.");
        for(auto h:s.unresolved) {ImGui::PushID((int)h); if(ImGui::SmallButton("Source")) snprintf(s.sourceHash,sizeof s.sourceHash,"%08X",h);
            ImGui::SameLine(); ImGui::Text("%08X",h); ImGui::PopID();}
        ImGui::InputText("Source hash (hex)",s.sourceHash,sizeof s.sourceHash);
        ImGui::InputText("Target hash (hex)",s.targetHash,sizeof s.targetHash);
        if(ImGui::Button("Set mapping")) {
            char *a=nullptr,*b=nullptr;
            unsigned long x=strtoul(s.sourceHash,&a,16),y=strtoul(s.targetHash,&b,16);
            if(a!=s.sourceHash && !*a && b!=s.targetHash && !*b && s.scene.mappings.size()<1024) {
                checkpoint(s);
                auto it=std::find_if(s.scene.mappings.begin(),s.scene.mappings.end(),[&](auto& m){return m.first==x;});
                if(it==s.scene.mappings.end()) s.scene.mappings.emplace_back(x,y); else it->second=y;
            } else s.sceneStatus="Enter valid hexadecimal bone hashes.";
        }
        for(size_t i=0;i<s.scene.mappings.size();++i) {
            ImGui::PushID((int)i); auto m=s.scene.mappings[i]; ImGui::Text("%08X -> %08X",m.first,m.second);
            ImGui::SameLine(); if(ImGui::SmallButton("Remove")) {checkpoint(s);s.scene.mappings.erase(s.scene.mappings.begin()+i);ImGui::PopID();break;}
            ImGui::PopID();
        }
        if(ImGui::TreeNode("Target skeleton bones")) {
            for(const auto& n:s.rigNames) {ImGui::PushID((int)n.first);
                if(ImGui::SmallButton("Target")) snprintf(s.targetHash,sizeof s.targetHash,"%08X",n.first);
                ImGui::SameLine(); ImGui::Text("%08X %s",n.first,n.second.c_str()); ImGui::PopID();}
            ImGui::TreePop();
        }
    }
    if(ImGui::CollapsingHeader("Camera path")) {
        ImGui::Checkbox("Use camera path",&s.scene.cameraEnabled);
        ImGui::SameLine();
        if(ImGui::Button("Key current view") && s.scene.cameras.size()<256) {
            checkpoint(s); auto v=clothes::GetPreviewCamera(); studio::CameraKey c;
            c.time=s.sceneTime; c.yaw=v.yaw; c.pitch=v.pitch; c.distance=v.distance;
            c.fov=v.fov; c.exposure=v.exposure;
            for(int j=0;j<3;++j) c.target[j]=v.target[j];
            auto it=std::find_if(s.scene.cameras.begin(),s.scene.cameras.end(),[&](const auto& k){return std::abs(k.time-c.time)<.001f;});
            if(it!=s.scene.cameras.end()) *it=c; else s.scene.cameras.push_back(c);
            std::stable_sort(s.scene.cameras.begin(),s.scene.cameras.end(),[](auto& a,auto& b){return a.time<b.time;});
        }
        ImGui::SameLine(); if(ImGui::Button("Clear camera keys")) {checkpoint(s);s.scene.cameras.clear();}
        for(size_t i=0;i<s.scene.cameras.size();++i) {
            ImGui::PushID((int)i); ImGui::Text("Camera key %.3f s | %.1f deg",s.scene.cameras[i].time,s.scene.cameras[i].fov);
            ImGui::SameLine(); if(ImGui::SmallButton("Delete")) {checkpoint(s);s.scene.cameras.erase(s.scene.cameras.begin()+i);ImGui::PopID();break;}
            ImGui::PopID();
        }
        ImGui::TextDisabled("Orbit the preview, then key the view at the scene time.");
    }
    if(!s.sceneStatus.empty()) ImGui::TextWrapped("%s",s.sceneStatus.c_str());
    for(size_t i=0;i<s.scene.layers.size();++i) {
        ImGui::PushID((int)i); auto& l=s.scene.layers[i];
        if(ImGui::Checkbox("Visible",&l.visible)) {l.visible=!l.visible;checkpoint(s);l.visible=!l.visible;}
        ImGui::SameLine(); if(ImGui::Checkbox("Additive",&l.additive)) {l.additive=!l.additive;checkpoint(s);l.additive=!l.additive;}
        ImGui::SameLine(); ImGui::Text("Clip %d",l.clip);
        ImGui::SameLine(); if(ImGui::SmallButton("Duplicate") && s.scene.layers.size()<256) {
            auto copy=l; checkpoint(s); s.scene.layers.push_back(copy); ImGui::PopID(); break;
        }
        ImGui::SameLine(); if(ImGui::SmallButton("Remove")) {
            checkpoint(s); s.scene.layers.erase(s.scene.layers.begin()+i); ImGui::PopID(); break;
        }
        auto before=s.scene;
        bool changed=false;
        auto edit=[&](const char* label,float& v,float lo,float hi) {
            ImGui::SetNextItemWidth(95);
            if(ImGui::DragFloat(label,&v,.02f,lo,hi,"%.2f")) {v=std::clamp(v,lo,hi);changed=true;}
        };
        edit("Start",l.start,0,86400); ImGui::SameLine(); edit("Trim",l.in,0,86400);
        ImGui::SameLine(); edit("Length",l.length,0,86400); ImGui::SameLine(); edit("Speed",l.speed,.01f,8);
        ImGui::SameLine(); edit("Weight",l.weight,0,1);
        ImGui::SameLine(); edit("Fade in",l.fadeIn,0,86400); ImGui::SameLine(); edit("Fade out",l.fadeOut,0,86400);
        if(changed) {auto after=s.scene; s.scene=std::move(before);checkpoint(s);s.scene=std::move(after);break;}
        ImGui::PopID();
    }
    if(!s.sceneFile.empty() && ImGui::GetTime()>=s.nextRecovery) {
        s.nextRecovery=ImGui::GetTime()+10; auto data=studio::Save(s.scene);
        std::wstring signature(data.begin(),data.end());
        if(signature!=s.lastRecovery && writeScene(s.sceneFile+L".recovery",s.scene)) s.lastRecovery=std::move(signature);
    }
    ImGui::EndChild();
    ImGui::InvisibleButton("Resize studio",ImVec2(-1,6));
    if(ImGui::IsItemActive()) s.studioHeight=std::clamp(s.studioHeight+ImGui::GetIO().MouseDelta.y,140.f,650.f);
}
}

void NativeAnimationAutoload() { state().autoload=true; }
bool NativeAnimationBusy() {
    auto& s=state();
    return s.indexing.valid() || s.loading.valid() || (s.autoload && !s.autoStarted);
}
void NativeAnimationDraw(float height) {
    auto& s=state();
    static bool initialized=false;
    if(!initialized) { initialized=true; if(getenv("VW_STUDIO_PREVIEW")) s.studioOpen=true; }
    if(ready(s.indexing)) { try{s.index=s.indexing.get(); s.filterDirty=true;}catch(const std::exception& e){s.index.error=e.what();} }
    if(ready(s.loading)) { try{s.loaded=s.loading.get(); selectRotation(s);
        if(getenv("VW_STUDIO_PREVIEW") && s.loaded.decoder && s.selected>=0 && s.scene.layers.empty()) {
            s.scene.dictionary=s.index.rows[s.selected].path;
            studio::Layer l; l.clip=s.clip; char name[512]{}; float duration=0;
            vw_anim_clip(s.loaded.decoder.get(),s.clip,(uint8_t*)name,sizeof name,&duration);
            l.length=std::max(.01f,duration); s.scene.layers.push_back(l);
            s.sceneTime=getenv("VW_ANIM_CAPTURE_TIME")?std::clamp((float)atof(getenv("VW_ANIM_CAPTURE_TIME")),0.f,l.length*.999f):0;
        }
        if(s.autoload && s.loaded.decoder) { s.playing=true; if(const char* t=getenv("VW_ANIM_CAPTURE_TIME")) { s.time=std::max(0.f,(float)atof(t)); s.playing=false; } }}catch(const std::exception& e){s.loaded.error=e.what();} }
    if(s.autoload && !s.autoStarted) { s.autoStarted=true; beginIndex(s); }
    if(s.autoload && !s.indexing.valid() && !s.loading.valid() && s.selected<0 && !s.index.rows.empty()) {
        auto it=std::find_if(s.index.rows.begin(),s.index.rows.end(),[](const auto& r){return namedDict(r.path);});
        if(it!=s.index.rows.end()) beginLoad(s,(int)(it-s.index.rows.begin()));
    }
    ImGui::BeginChild("Native animation workspace",ImVec2(0,s.loaded.decoder && s.character ? 235 : height),ImGuiChildFlags_Borders);
    ImGui::TextUnformatted("Animation"); ImGui::SameLine(); ImGui::Checkbox("Cinematic Studio",&s.studioOpen); ImGui::Separator();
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
            ImGui::InputTextWithHint("##clipfilter","Filter clips",s.clipSearch,sizeof s.clipSearch);
            ImGui::Checkbox("Favorites only",&s.favoritesOnly);
            ImGui::SetNextItemWidth(100); ImGui::DragFloat("Min seconds",&s.minDuration,.1f,0,3600);
            ImGui::SetNextItemWidth(100); ImGui::DragFloat("Max seconds",&s.maxDuration,.1f,s.minDuration,3600);
            const auto& fav=s.favorites[s.index.rows[s.selected].path];
            for(size_t i=0;i<count;++i) {
                char n[512]{}; float t=0; vw_anim_clip(d,i,(uint8_t*)n,sizeof n,&t);
                if(t<s.minDuration || t>s.maxDuration || (!std::string(s.clipSearch).empty() && lower(n).find(lower(s.clipSearch))==std::string::npos) ||
                    (s.favoritesOnly && std::find(fav.begin(),fav.end(),(int)i)==fav.end())) continue;
                if(ImGui::Selectable(n[0]?n:"Unnamed clip",(int)i==s.clip)) {s.clip=(int)i;s.time=0;s.playing=false;selectRotation(s);
                    s.recent.erase(std::remove(s.recent.begin(),s.recent.end(),s.clip),s.recent.end());
                    s.recent.insert(s.recent.begin(),s.clip); if(s.recent.size()>20) s.recent.pop_back();
                }
            }
            ImGui::EndCombo();
        }
        auto& fav=s.favorites[s.index.rows[s.selected].path];
        bool isFav=std::find(fav.begin(),fav.end(),s.clip)!=fav.end();
        ImGui::SameLine(); if(ImGui::Button(isFav?"Unfavorite":"Favorite")) {
            if(isFav) fav.erase(std::remove(fav.begin(),fav.end(),s.clip),fav.end()); else fav.push_back(s.clip);
        }
        ImGui::SameLine(); ImGui::Checkbox("Root translation",&s.rootTranslation);
        ImGui::TextDisabled("Duration %.3f s | estimated %.0f frames at 30 fps",duration,duration*30);
        if(!s.recent.empty() && ImGui::BeginCombo("Recent clips","Select")) {
            for(int i:s.recent) if(i>=0 && (size_t)i<count) {char n[512]{};float t=0;vw_anim_clip(d,i,(uint8_t*)n,sizeof n,&t);
                if(ImGui::Selectable(n[0]?n:"Unnamed clip",i==s.clip)) {s.clip=i;s.time=0;s.playing=false;selectRotation(s);}}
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
    drawStudio(s);
    if(s.studioOpen && s.scene.cameraEnabled && !s.scene.cameras.empty()) {
        auto c=studio::CameraAt(s.scene.cameras,s.sceneTime);
        clothes::PreviewCamera v{c.yaw,c.pitch,c.distance,c.fov,c.exposure,{c.target[0],c.target[1],c.target[2]}};
        clothes::SetPreviewCamera(v);
    }
    if(s.loaded.decoder && s.character) {
        clothes::SetPoseProvider([](const rig::Skeleton& rig){return characterPose(rig,state());});
        Rpf9ClothesDraw(std::max(100.f,height-239-(s.studioOpen?s.studioHeight+6:0)));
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