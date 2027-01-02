#pragma once
#include "world_view.h"
#include "vehicle_porter.h"
#include "vehicle_porter_rig.h"
#include "stage_trace.h"
#include "background_jobs.h"
#include <memory>
#include <functional>
#include <dxgi1_4.h>

namespace porter_showroom {
struct Prepared {
    std::shared_ptr<const editor::ModelAsset> scene, source;
    porter::Vec low{}, high{}, sourceLow{}, sourceHigh{};
    uint64_t key=0;
};
struct Preview {
    std::future<Prepared> preparation; std::shared_ptr<background_jobs::Job> task; uint64_t preparing=0; std::string error;
    std::shared_ptr<WorldView> view, sourceView;
    std::future<std::shared_ptr<WorldView>> viewInit, sourceInit;
    std::string initError;
    uint64_t installed=0, pending=0;
    double changed=0;
    bool framed=false, compare=true, wire=false, pivots=false, skeleton=false, collision=false;
    std::wstring capturePath; std::string captureStatus; bool capturePending=false, sourcePending=false, sourceFailed=false; int photoSize=0;
    void shutdown() {
        background_jobs::instance().cancel(task);
        if(preparation.valid()) preparation.wait();
        auto drain=[](auto& f) { if(f.valid()) {try {auto v=f.get();} catch(...) {}} };
        drain(viewInit); drain(sourceInit);
        view.reset(); sourceView.reset(); initError.clear();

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
    bytes(&generation,sizeof generation); bytes(p.fitScale.data(),sizeof(p.fitScale));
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
inline void box(editor::ModelAsset& scene,const porter::Vec& center,const porter::Vec& half,
                const std::array<float,4>& color) {
    editor::AssetPart m; m.material="Inspection overlay"; m.baseColor=color; m.roughness=1;
    for(int i=0;i<8;++i) {
        editor::AssetVertex v;
        for(int k=0;k<3;++k) v.position[k]=center[k]+((i>>k)&1?half[k]:-half[k]);
        v.normal={0,0,1}; m.vertices.push_back(v);
    }
    m.indices={0,2,1,1,2,3,4,5,6,5,7,6,0,1,4,1,5,4,2,6,3,3,6,7,0,4,2,2,4,6,1,3,5,3,7,5};
    scene.parts.push_back(std::move(m));
}
inline void wireBox(editor::ModelAsset& scene,porter::Vec lo,porter::Vec hi,float thickness) {
    const std::array<float,4> color={.1f,.85f,1,1};
    for(int axis=0;axis<3;++axis) {
        int a=(axis+1)%3,b=(axis+2)%3;
        for(int i=0;i<4;++i) {
            porter::Vec c{},h{};
            c[axis]=(lo[axis]+hi[axis])*.5f; h[axis]=std::max(thickness,(hi[axis]-lo[axis])*.5f);
            c[a]=(i&1)?hi[a]:lo[a]; c[b]=(i&2)?hi[b]:lo[b]; h[a]=h[b]=thickness;
            box(scene,c,h,color);
        }
    }
}
inline Prepared prepare(std::shared_ptr<porter::Project> owner,porter::Project p,bool pivots,bool skeleton,bool collision,uint64_t key,size_t selected,background_jobs::Context& ctx) {
    stage_trace::Scope trace("worker_preview_prepare"); ctx.total=3; ctx.stage("Converting geometry"); ctx.check();
    auto converted=[&] {stage_trace::Scope prepare("worker_converted_geometry"); return porter::convertedAsset(p,owner->original,&ctx.cancel);}();
    ctx.completed=1; ctx.stage("Preparing bounds and overlays"); ctx.check();
    editor::ModelAsset scene; scene.id="porter-preview"; scene.name=p.name;
    float span=std::max(p.high[0]-p.low[0],p.high[1]-p.low[1]);
    for(size_t i=0;i<converted.parts.size();++i)
        if(p.components[i].enabled) scene.parts.push_back(std::move(converted.parts[i]));
    float dx=0;
    float thickness=std::max(.001f,span*.0025f);
    auto overlayPoint=[&](porter::Vec v) {
        for(int k=0;k<3;++k) v[k]*=p.fitScale[k];
        v[0]+=dx; return v;
    };
    size_t geometryParts=scene.parts.size();
    if(pivots && selected<p.components.size()) {
        auto& c=p.components[selected]; auto v=c.pivot;
        for(int k=0;k<3;++k) v[k]+=c.translation[k];
        v=overlayPoint(v);
        for(int k=0;k<3;++k) {
            auto h=porter::Vec{thickness,thickness,thickness}; h[k]=thickness*18;
            std::array<float,4> color={0,0,0,1}; color[k]=1; box(scene,v,h,color);
        }
    }
    if(collision && p.collisionEnabled) {
        wireBox(scene,overlayPoint(p.collisionLow),overlayPoint(p.collisionHigh),thickness);
    }
    if(skeleton && !p.nativeDirectory.empty()) try {
        auto meta=json::Parser(porter::readText(p.nativeDirectory/"native.json",8*1024*1024)).Parse();
        auto bones=porter_native_rig::load(meta);
        for(size_t i=0;i<bones.size();++i) {
            auto v=overlayPoint(porter_native_rig::origin(bones,i));
            box(scene,v,{thickness*1.5f,thickness*1.5f,thickness*1.5f},{1,.65f,.1f,1});
        }
    } catch(const std::exception&) {}
    float lo[3]={p.low[0],p.low[1],p.low[2]};
    float hi[3]={p.high[0],p.high[1],p.high[2]};
    // Include edited bounds so moved components remain in frame.
    for(size_t partIndex=0;partIndex<geometryParts;++partIndex) for(auto& v:scene.parts[partIndex].vertices)
        for(int k=0;k<3;++k) {lo[k]=std::min(lo[k],v.position[k]); hi[k]=std::max(hi[k],v.position[k]);}
    ctx.completed=2; ctx.check();
    Prepared result; result.key=key; result.source=std::shared_ptr<const editor::ModelAsset>(owner,&owner->original);
    result.scene=std::make_shared<editor::ModelAsset>(std::move(scene));
    for(int k=0;k<3;++k) {result.low[k]=lo[k]; result.high[k]=hi[k];}
    result.sourceLow=p.low; result.sourceHigh=p.high; ctx.completed=3; return result;
}
inline void install(Preview& s,const Prepared& p) {
    stage_trace::Scope trace("ui_preview_install"); s.installed=0;
    const float* lo=p.low.data(); const float* hi=p.high.data();
    std::vector<WorldEntity> ents(1); std::vector<WorldEntitySrc> src(1);
    std::vector<WorldModel> models;
    ents[0].model=0; ents[0].parent=-1; ents[0].lodDist=1e9f;
    src[0].rot[3]=1; src[0].sxy=src[0].sz=1;
    memcpy(src[0].bmin,lo,12); memcpy(src[0].bmax,hi,12);
    auto& v=*s.view;
    float yaw=v.yaw*57.29578f,pitch=v.pitch*57.29578f,dist=v.orbitDist;
    {stage_trace::Scope timing("ui_set_world"); v.SetWorld(std::move(ents),std::move(src),std::move(models),lo,hi);}
    int id;
    {stage_trace::Scope upload("ui_converted_snapshot"); id=v.InstallPreviewAsset(p.scene);}
    if(id!=0) throw std::runtime_error("Showroom preview exceeded its upload budget");
    if(!s.framed) {v.Frame(lo,hi,35,-18); s.framed=true;}
    else { for(int k=0;k<3;++k) v.target[k]=(lo[k]+hi[k])*.5f; v.yaw=yaw/57.29578f; v.pitch=pitch/57.29578f; v.orbitDist=dist; }
    if(s.compare && s.sourceView) {
        auto& original=*s.sourceView;
        std::vector<WorldEntity> oe(1); std::vector<WorldEntitySrc> os(1); std::vector<WorldModel> om;
        oe[0].model=0; oe[0].parent=-1; oe[0].lodDist=1e9f;
        os[0].rot[3]=1; os[0].sxy=os[0].sz=1;
        memcpy(os[0].bmin,p.sourceLow.data(),12); memcpy(os[0].bmax,p.sourceHigh.data(),12);
        original.SetWorld(std::move(oe),std::move(os),std::move(om),p.sourceLow.data(),p.sourceHigh.data());
        stage_trace::Scope upload("ui_source_snapshot");
        if(original.InstallPreviewAsset(p.source)!=0) throw std::runtime_error("Source preview upload failed");
    }
    s.installed=p.key;
}
inline bool photoBudget(ID3D11Device* device,int width,int height) {
    if(!device) return false;
    IDXGIDevice* dx=nullptr; IDXGIAdapter* adapter=nullptr; IDXGIAdapter3* a3=nullptr;
    DXGI_QUERY_VIDEO_MEMORY_INFO mem{};
    bool ok=SUCCEEDED(device->QueryInterface(&dx)) && SUCCEEDED(dx->GetAdapter(&adapter)) &&
        SUCCEEDED(adapter->QueryInterface(&a3)) &&
        SUCCEEDED(a3->QueryVideoMemoryInfo(0,DXGI_MEMORY_SEGMENT_GROUP_LOCAL,&mem));
    if(a3) a3->Release(); if(adapter) adapter->Release(); if(dx) dx->Release();
    // Conservative allowance for intermediate render targets and readback.
    uint64_t need=(uint64_t)width*height*160;
    return ok && mem.Budget>mem.CurrentUsage && need<(mem.Budget-mem.CurrentUsage)*3/4;
}
inline void draw(std::shared_ptr<porter::Project> owner,uint64_t generation,ID3D11Device* dev,ID3D11DeviceContext* ctx,size_t selected) {
    const auto& p=*owner;
    auto& s=state();
    if(ImGui::Checkbox("Compare original / converted",&s.compare)) s.framed=false;
    ImGui::SameLine(); ImGui::Checkbox("Wireframe",&s.wire);
    ImGui::SameLine(); ImGui::Checkbox("Pivots",&s.pivots);
    ImGui::SameLine(); ImGui::Checkbox("Bones",&s.skeleton);
    ImGui::SameLine(); ImGui::Checkbox("Collision",&s.collision);
    ImGui::SameLine(); if(ImGui::Button("Frame")) s.framed=false;
    ImGui::SameLine();
    const char* sizes[]={"1920 x 1080","2560 x 1440","3840 x 2160","7680 x 4320"};
    const int widths[]={1920,2560,3840,7680}, heights[]={1080,1440,2160,4320};
    ImGui::SetNextItemWidth(150); ImGui::Combo("Photo size",&s.photoSize,sizes,4);
    ImGui::SameLine();
    bool budget=s.photoSize<3 || photoBudget(dev,widths[s.photoSize],heights[s.photoSize]);
    if(!budget) ImGui::BeginDisabled();
    if(ImGui::Button("Capture PNG...")) {
        wchar_t file[32768]=L"vehicle-comparison.png";
        OPENFILENAMEW o={sizeof(o)}; o.hwndOwner=GetActiveWindow(); o.lpstrFile=file; o.nMaxFile=32768;
        o.lpstrDefExt=L"png"; o.lpstrFilter=L"PNG image\0*.png\0\0"; o.Flags=OFN_NOCHANGEDIR|OFN_OVERWRITEPROMPT;
        if(GetSaveFileNameW(&o)) s.capturePath=file;
    }
    if(!budget) {ImGui::EndDisabled(); ImGui::TextWrapped("8K requires sufficient free GPU budget.");}
    if(!s.captureStatus.empty()) ImGui::TextUnformatted(s.captureStatus.c_str());
    ImGui::TextUnformatted(s.compare?"Original (left) / Converted (right)":"Converted preview");
    if(!dev || !ctx) return;
    auto startView=[&](bool source) {
        // Init creates device resources without submitting immediate-context commands.
        dev->AddRef(); ctx->AddRef();
        auto device=std::shared_ptr<ID3D11Device>(dev,[](auto* p){p->Release();});
        auto context=std::shared_ptr<ID3D11DeviceContext>(ctx,[](auto* p){p->Release();});
        auto ticket=background_jobs::instance().submit(source?"porter-source-view-init":"porter-view-init",
            "Initialize showroom renderer",2,32ull<<20,
            [device,context](background_jobs::Context& job) {
                job.stage("Creating showroom shaders");
                auto view=std::shared_ptr<WorldView>(new WorldView(),[](WorldView* v){v->Shutdown(); delete v;});
                view->Init(device.get(),context.get(),true);
                view->orbit=true; view->allowRt=false; view->rtShadows=false;
                view->water=false; view->showroom.enabled=true; view->showroom.floor=false;
                view->showroom.floorReflection=false;
                return view;
            });
        return std::move(ticket.result);
    };
    auto collect=[&](auto& future,auto& target,bool source) {
        if(future.valid() && future.wait_for(std::chrono::seconds(0))==std::future_status::ready) {
            try {
                auto ready=future.get();
                if(!source || s.compare) {
                    target=std::move(ready);
                    if(source) {target->cameraLocked=true; s.installed=0;}
                }
            } catch(const std::exception& e) {s.initError=e.what();}
        }
    };
    collect(s.viewInit,s.view,false); collect(s.sourceInit,s.sourceView,true);
    if(!s.compare && s.sourceView) s.sourceView.reset();
    if(!s.initError.empty()) {
        ImGui::TextWrapped("Showroom initialization failed: %s",s.initError.c_str());
        if(ImGui::SmallButton("Retry initialization")) s.initError.clear();
        return;
    }
    try {
        if(!s.view && !s.viewInit.valid()) s.viewInit=startView(false);
        if(s.compare && s.view && !s.sourceView && !s.sourceInit.valid()) s.sourceInit=startView(true);
    } catch(const std::exception& e) {s.initError=e.what(); return;}
    if(!s.view || (s.compare && !s.sourceView)) {
        ImGui::TextUnformatted("Initializing showroom renderer...");
        return;
    }
    if(ImGui::CollapsingHeader("Showroom lighting")) {
        ImGui::SliderFloat("Exposure",&s.view->showroom.exposure,-4,4);
        ImGui::SliderFloat("Light intensity",&s.view->showroom.intensity,.1f,4);
        ImGui::SliderFloat("Environment rotation",&s.view->showroom.rotation,-180,180);
        ImGui::Checkbox("Studio floor",&s.view->showroom.floor);
        ImGui::Checkbox("Floor reflection",&s.view->showroom.floorReflection);
        ImGui::Checkbox("Shadows",&s.view->showroom.shadows);
        ImGui::Checkbox("Ambient occlusion",&s.view->aoOn);
    }
    auto key=signature(p,generation)^(s.compare?0ull:0x9e3779b97f4a7c15ull);
    key^=(uint64_t)(s.pivots+2*s.skeleton+4*s.collision)*0x517cc1b727220a95ull;
    if(s.pivots) key^=(selected+1)*0x9e3779b97f4a7c15ull;
    if(key!=s.pending) {s.pending=key; s.changed=ImGui::GetTime();}
    if(s.preparation.valid() && s.preparation.wait_for(std::chrono::seconds(0))==std::future_status::ready) {
        try {
            auto result=s.preparation.get();
            if(result.key==key) {install(s,result); s.error.clear();}
        } catch(const std::exception& e) {if(s.preparing==key) s.error=e.what();}
        s.task.reset(); s.preparing=0;
    }
    if(s.preparation.valid() && s.preparing!=key) {
        background_jobs::instance().cancel(s.task);
    }
    if(key!=s.installed && key!=s.preparing && (!s.installed || ImGui::GetTime()-s.changed>.35)) {
        if(s.preparation.valid()) {ImGui::TextUnformatted("Waiting for previous preview preparation...");}
        else try {
            // Copy editable metadata only. Source geometry is immutable and owned by the worker.
            porter::Project meta;
            meta.nativeDirectory=p.nativeDirectory; meta.components=p.components; meta.materials=p.materials;
            meta.fitScale=p.fitScale; meta.name=p.name; meta.low=p.low; meta.high=p.high;
            meta.collisionLow=p.collisionLow; meta.collisionHigh=p.collisionHigh; meta.collisionEnabled=p.collisionEnabled;
            auto ticket=background_jobs::instance().submit("porter-preview-"+std::to_string(key),"Prepare vehicle preview",1,128ull<<20,
                [owner,meta=std::move(meta),pivots=s.pivots,skeleton=s.skeleton,collision=s.collision,key,selected](background_jobs::Context& ctx) mutable {
                    return prepare(owner,std::move(meta),pivots,skeleton,collision,key,selected,ctx);
                });
            s.preparation=std::move(ticket.result); s.task=ticket.job; s.preparing=key; s.error.clear();
        } catch(const std::exception& e) {s.error=e.what(); s.preparing=key;}
    }
    if(s.preparation.valid()) ImGui::TextUnformatted("Preparing vehicle preview...");
    if(!s.error.empty()) {ImGui::TextWrapped("%s",s.error.c_str()); ImGui::SameLine(); if(ImGui::SmallButton("Retry preview")) {s.error.clear(); s.preparing=0;}}
    if(!s.framed) {s.view->Frame(p.low.data(),p.high.data(),35,-18); s.framed=true;}
    s.view->wire=s.wire;
    if(!s.view->models().empty() && s.view->models()[0].state==WorldModel::Failed) ImGui::TextUnformatted("Showroom upload failed.");
    auto size=ImGui::GetContentRegionAvail();
    if(size.x>20 && size.y>20) {
        float available=s.compare?std::max(16.f,(size.x-ImGui::GetStyle().ItemSpacing.x)*.5f):size.x;
        float w=std::min(available,size.y*16.f/9.f), h=w*9.f/16.f;
        bool take=!s.capturePath.empty() && !s.capturePending && !s.sourcePending;
        if(take) {
            s.view->showroom.captureWidth=widths[s.photoSize]; s.view->showroom.captureHeight=heights[s.photoSize];
            s.view->showroom.photoSamples=1; s.view->showroom.photoSample=0; s.view->showroom.captureFailed=false;
        }
        if(take) s.sourceFailed=false;
        s.view->cameraLocked=take;
        auto start=ImGui::GetCursorScreenPos();
        if(s.compare && s.sourceView) {
            auto& src=*s.sourceView; auto& dst=*s.view;
            src.yaw=dst.yaw; src.pitch=dst.pitch; src.orbitDist=dst.orbitDist;
            for(int k=0;k<3;++k) src.target[k]=dst.target[k];
            src.showroom.exposure=dst.showroom.exposure; src.showroom.intensity=dst.showroom.intensity;
            src.showroom.rotation=dst.showroom.rotation; src.showroom.floor=dst.showroom.floor;
            src.showroom.floorReflection=dst.showroom.floorReflection; src.showroom.shadows=dst.showroom.shadows;
            src.aoOn=dst.aoOn; src.wire=dst.wire;
            if(take) {
                src.showroom.captureWidth=widths[s.photoSize]; src.showroom.captureHeight=heights[s.photoSize];
                src.showroom.photoSamples=1; src.showroom.photoSample=0; src.showroom.captureFailed=false;
            }
            ImGui::PushID("porter-source"); src.Draw(w,h); ImGui::PopID();
            if(take) {
                auto path=std::filesystem::path(s.capturePath);
                auto source=path.parent_path()/(path.stem().wstring()+L"-source"+path.extension().wstring());
                s.sourcePending=!src.showroom.captureFailed && !std::filesystem::exists(source) && src.QueueCapture(source.wstring());
                s.sourceFailed=!s.sourcePending;
                src.showroom.captureWidth=src.showroom.captureHeight=0;
            }
            // The second image has the same size and camera projection.
            ImGui::SetCursorScreenPos({start.x+w+ImGui::GetStyle().ItemSpacing.x,start.y});
        }
        ImGui::PushID("porter-converted"); s.view->Draw(w,h); ImGui::PopID(); s.view->cameraLocked=false;
        if(take) {
            if(!s.view->showroom.captureFailed && s.view->QueueCapture(s.capturePath)) {
                s.capturePending=true; s.captureStatus=s.compare?"Saving converted and source captures...":"Saving capture...";
            } else s.captureStatus="Capture failed or GPU budget exceeded.";
            s.capturePath.clear();
            s.view->showroom.captureWidth=s.view->showroom.captureHeight=0;
        }
        if(s.sourceView && s.sourcePending) {int r=s.sourceView->PollCapture(); if(r) {s.sourcePending=false; if(r<0) s.sourceFailed=true;}}
        int result=s.view->PollCapture();
        if(s.capturePending && result) { s.capturePending=false; s.captureStatus=result>0?"Converted capture saved.":"Capture failed."; }
        if(!s.capturePending && !s.sourcePending && s.sourceFailed) {s.captureStatus="Source capture failed or source filename already exists."; s.sourceFailed=false;}

    }
}
}
