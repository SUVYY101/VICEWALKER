#pragma once
#include "vehicle_porter.h"
#include "vehicle_porter_analysis.h"
#include "vehicle_porter_rig.h"
#include "vehicle_porter_zip.h"
#include "vehicle_porter_showroom.h"
#include "stage_trace.h"
#include "background_jobs.h"
#include "imgui.h"
#include <future>
#include <optional>
#include <cstdio>
#include <cstring>

namespace porter_ui {
struct Edit {
    std::vector<porter::Component> components; std::vector<editor::AssetPart> materials;
    std::string name,notes; porter::Vec fitScale; int profile,axis; porter::Vec low,high,center; bool collision;
};
struct Raster {
    ID3D11Texture2D* texture=nullptr;
    ID3D11ShaderResourceView* view=nullptr;
    int width=0,height=0;
    uint64_t key=0;
    void release() {
        if(view) view->Release(); if(texture) texture->Release();
        view=nullptr; texture=nullptr; width=height=0; key=0;
    }
    ~Raster() {release();}
};
struct State {
    bool visible=false, wire=false, demoCollision=false, demo=false, demoEdit=false, showPivot=false;
    int demoTab=-1;
    uint64_t generation=1;
    Raster raster[2];
    float yaw=.65f,pitch=.38f,zoom=1;
    int selected=0;
    std::vector<porter_analysis::Reference> references; int referenceIndex=-1;
    std::shared_ptr<porter::Project> project;
    std::vector<Edit> undo,redo;
    std::future<porter::Project> job, lodJob; std::shared_ptr<background_jobs::Job> importJob, lodTask; std::shared_ptr<porter::Project> lodPreview; int lodIndex=0, requestedLod=0; uint64_t lodGeneration=0;
    std::future<std::string> bakeJob;
    std::future<void> saveJob; std::shared_ptr<background_jobs::Job> saveTask;
    std::atomic_bool cancelled{false};
    std::filesystem::path blender;
    std::filesystem::path lastExtracted;
    std::vector<std::filesystem::path> temporary;
    std::vector<std::string> validation;
    std::string deliveryStatus="Import complete";
    std::string status="Open an authorized YFT, OBJ, glTF or GLB model.";
    ~State() {
        cancelled=true;
        background_jobs::instance().cancel(importJob); background_jobs::instance().cancel(lodTask);
        if(job.valid()) job.wait();
        if(lodJob.valid()) lodJob.wait();
        if(bakeJob.valid()) bakeJob.wait();
        background_jobs::instance().cancel(saveTask);
        if(saveJob.valid()) saveJob.wait();
        // Temporary imports are retained; recursive deletion by pathname could follow a replaced directory.
    }
};
inline State& state() { static State s; return s; }
inline Edit snapshot(const porter::Project& p) { return {p.components,p.materials,p.name,p.notes,p.fitScale,p.profile,p.longitudinalAxis,p.collisionLow,p.collisionHigh,p.centerOfMass,p.collisionEnabled}; }
inline void restore(porter::Project& p,Edit e) {
    p.components=std::move(e.components); p.materials=std::move(e.materials); p.name=std::move(e.name); p.notes=std::move(e.notes);
    p.fitScale=e.fitScale; p.profile=e.profile; p.longitudinalAxis=e.axis; p.collisionLow=e.low; p.collisionHigh=e.high; p.centerOfMass=e.center; p.collisionEnabled=e.collision;
}
inline void checkpoint(State& s) {
    if(!s.project) return;
    if(s.undo.size()>=32) s.undo.erase(s.undo.begin());
    s.undo.push_back(snapshot(*s.project)); s.redo.clear();
}
inline std::wstring quoted(const std::filesystem::path& p) { return L"\"" + p.wstring() + L"\""; }
inline void nativeConvert(const std::filesystem::path& source,const std::filesystem::path& output,std::atomic_bool& cancel) {
    stage_trace::Scope trace("native_helper");
    wchar_t exe[32768]={}; GetModuleFileNameW(nullptr,exe,32768);
    auto helper=std::filesystem::path(exe).parent_path()/L"vicewalker-vehicle-native.exe";
    if(!std::filesystem::is_regular_file(helper)) throw std::runtime_error("Native vehicle reader missing from installation");
    auto log=output.parent_path()/L"native-reader.log";
    SECURITY_ATTRIBUTES sa{sizeof(sa),nullptr,TRUE};
    HANDLE file=CreateFileW(log.c_str(),GENERIC_WRITE,FILE_SHARE_READ,&sa,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(file==INVALID_HANDLE_VALUE) throw std::runtime_error("Cannot create native reader log");
    STARTUPINFOW si{}; si.cb=sizeof(si); si.dwFlags=STARTF_USESTDHANDLES; si.hStdOutput=file; si.hStdError=file;
    si.hStdInput=GetStdHandle(STD_INPUT_HANDLE); PROCESS_INFORMATION pi{};
    auto cmd=quoted(helper)+L" "+quoted(source)+L" "+quoted(output);
    BOOL ok=CreateProcessW(nullptr,cmd.data(),nullptr,nullptr,TRUE,CREATE_NO_WINDOW,nullptr,nullptr,&si,&pi);
    CloseHandle(file);
    if(!ok) throw std::runtime_error("Cannot start native vehicle reader");
    CloseHandle(pi.hThread);
    while(WaitForSingleObject(pi.hProcess,100)==WAIT_TIMEOUT) {
        if(cancel) {TerminateProcess(pi.hProcess,1); WaitForSingleObject(pi.hProcess,INFINITE); break;}
    }
    DWORD code=1; GetExitCodeProcess(pi.hProcess,&code); CloseHandle(pi.hProcess);
    if(cancel) throw std::runtime_error("Import cancelled");
    if(code || !std::filesystem::is_regular_file(output/L"native.json")) {
        std::string detail;
        try {detail=porter::readText(log,16384);} catch(...) {}
        throw std::runtime_error("Native vehicle import failed: "+detail);
    }
}
inline void blenderConvert(const std::filesystem::path& source,const std::filesystem::path& output,
                           const std::filesystem::path& blender,std::atomic_bool& cancel) {
    wchar_t exe[32768]={}; GetModuleFileNameW(nullptr,exe,32768);
    auto script=std::filesystem::path(exe).parent_path()/L"tools"/L"vehicle_porter_blender.py";
    if(blender.empty() || !std::filesystem::is_regular_file(blender)) throw std::runtime_error("Select the Blender executable first");
    if(!std::filesystem::is_regular_file(script)) throw std::runtime_error("Blender bridge script missing from installation");
    std::wstring cmd=quoted(blender)+L" --background --factory-startup --disable-autoexec ";
    if(porter::lower(source.extension().u8string())==".blend") cmd+=quoted(source)+L" ";
    cmd+=L"--python-exit-code 1 --python "+quoted(script)+L" -- "+quoted(source)+L" "+quoted(output);
    STARTUPINFOW si{}; si.cb=sizeof si; PROCESS_INFORMATION pi{};
    if(!CreateProcessW(nullptr,cmd.data(),nullptr,nullptr,FALSE,CREATE_NO_WINDOW,nullptr,nullptr,&si,&pi))
        throw std::runtime_error("Cannot start Blender");
    CloseHandle(pi.hThread);
    while(WaitForSingleObject(pi.hProcess,100)==WAIT_TIMEOUT) {
        if(cancel) {TerminateProcess(pi.hProcess,1); WaitForSingleObject(pi.hProcess,INFINITE); break;}
    }
    DWORD code=1; GetExitCodeProcess(pi.hProcess,&code); CloseHandle(pi.hProcess);
    if(cancel) throw std::runtime_error("Import cancelled");
    if(code || !std::filesystem::is_regular_file(output)) throw std::runtime_error("Blender conversion failed; check source and Blender version");
}
inline void start(const std::filesystem::path& path) {
    auto& s=state(); if(s.job.valid() || s.bakeJob.valid()) return;
    auto ext=porter::lower(path.extension().u8string());
    bool folder=std::filesystem::is_directory(path);
    std::filesystem::path staging;
    if(folder || ext==".yft" || ext==".fbx" || ext==".blend" || ext==".zip") {
        staging=std::filesystem::temp_directory_path()/("ViceWalker-Porter-"+std::to_string(GetCurrentProcessId())+"-"+std::to_string(GetTickCount64()));
        try {safe_output::Directories parent; parent.pin(staging.parent_path());
            if(!CreateDirectoryW(staging.c_str(),nullptr)) throw std::runtime_error("Cannot reserve import directory");
        } catch(const std::exception& e) {s.status=e.what(); return;}
        s.temporary.push_back(staging);
    }
    if(!folder && ext==".zip") s.lastExtracted=staging/L"content";
    auto blender=s.blender;
    s.cancelled=false; s.deliveryStatus="Import complete"; s.status="Importing model...";
    try {
    auto ticket=background_jobs::instance().submit("porter-import","Vehicle import",2,256ull<<20,[path,staging,blender,ext,folder](background_jobs::Context& ctx) {
        ctx.total=4; ctx.stage("Discovering input"); ctx.check();
        std::unique_ptr<safe_output::Directories> stageLock;
        if(!staging.empty()) {stageLock=std::make_unique<safe_output::Directories>(); stageLock->pin(staging);}
        if(ctx.cancel) throw std::runtime_error("Import cancelled");
        auto input=path;
        if(folder) {
            stage_trace::Scope trace("file_discovery");
            std::vector<std::filesystem::path> models; size_t count=0;
            for(auto& entry:std::filesystem::recursive_directory_iterator(path,std::filesystem::directory_options::skip_permission_denied)) {
                if(ctx.cancel) throw std::runtime_error("Import cancelled");
                if(++count>10000) throw std::runtime_error("Folder exceeds search budget");
                if(entry.is_symlink() || !entry.is_regular_file()) continue;
                if(porter::isImportModel(entry.path())) models.push_back(entry.path());
            }
            input=porter::selectImportModel(models);
        }
        if(!folder && ext==".zip") {
            auto content=staging/L"content"; safe_output::directory(content);
            auto models=porter::extractVehicleZip(path,content,ctx.cancel);
            input=porter::selectImportModel(models);
        }
        ctx.completed=1; ctx.stage("Reading vehicle"); ctx.check();
        auto inputExt=porter::lower(input.extension().u8string());
        if(inputExt==".ytd") throw std::runtime_error("Select the vehicle YFT; associated YTD textures are discovered automatically");
        if(inputExt==".yft") {
            auto native=staging/L"native";
            ctx.stage("Native vehicle reader"); nativeConvert(input,native,ctx.cancel); ctx.completed=2; ctx.check();
            auto metaText=porter::readText(native/L"native.json");
            auto meta=json::Parser(metaText).Parse();
            if(!meta["lods"].isArr() || !meta["lods"].size()) throw std::runtime_error("No native LOD available");
            auto rel=std::filesystem::u8path(meta["lods"][0]["file"].str());
            if(!porter::safeRelative(rel)) throw std::runtime_error("Invalid native LOD path");
            std::string raw;
            {stage_trace::Scope trace("native_geometry_read"); raw=porter::readText(native/rel);}
            editor::ModelAsset asset;
            {stage_trace::Scope trace("json_geometry_conversion"); asset=editor::ReadAsset(json::Parser(raw).Parse());}
            for(auto& part:asset.parts) for(auto* ref:{&part.textureReference,&part.normalTexture}) {
                if(ref->empty()) continue;
                auto relative=std::filesystem::u8path(*ref);
                if(!porter::safeRelative(relative)) throw std::runtime_error("Invalid native texture path");
                *ref=(native/relative).u8string();
            }
            porter::Project project;
            {stage_trace::Scope trace("project_construction"); project=porter::makeProject(std::move(asset));}
            ctx.completed=3; ctx.stage("Loading LODs and skeleton"); ctx.check();
            project.name=input.stem().u8string(); project.nativeDirectory=std::filesystem::absolute(native);
            {stage_trace::Scope trace("lod_discovery"); porter::readLods(project,meta);}
            if(meta["warnings"].isArr()) for(auto& w:meta["warnings"].arr) project.nativeWarnings.push_back(w.str());
            // Use composed bone origins for rigid component previews. Retain
            // bounds pivots when the source has no matching bone.
            stage_trace::Scope rigTrace("skeleton_mapping");
            auto bones=porter_native_rig::load(meta);
            std::map<std::string,size_t> boneNames;
            for(size_t i=0;i<bones.size();++i) boneNames.emplace(bones[i].name,i);
            for(size_t i=0;i<project.components.size();++i) {
                auto it=boneNames.find(project.original.parts[i].componentName);
                if(it!=boneNames.end()) {
                    project.components[i].pivot=porter_native_rig::origin(bones,it->second);
                    project.components[i].role=porter_native_rig::suggestedRole(it->first);
                }
            }
            ctx.completed=4; return project;
        }
        if(inputExt==".fbx" || inputExt==".blend") {
            auto output=staging/L"porter-converted.glb";
            throw std::runtime_error("Blender import is disabled until external output can be safely confined.");
        }
        auto p=porter::makeProject(editor::ImportModel(input,"vehicle"));
        p.name=path.stem().u8string();
        if(ctx.cancel) throw std::runtime_error("Import cancelled");
        ctx.completed=4; return p;
    });
    s.job=std::move(ticket.result); s.importJob=ticket.job;
    } catch(const std::exception& e) {s.status=e.what();}
}
inline void bake(porter::Project, std::filesystem::path) {
    state().status="Blender bake is disabled until its external output is safely confined.";
}
inline void poll() {
    auto& bs=state();
    if(bs.bakeJob.valid() && bs.bakeJob.wait_for(std::chrono::seconds(0))==std::future_status::ready) {
        try {bs.status=bs.bakeJob.get();} catch(const std::exception& e) {bs.status=e.what();}
    }
    auto& s=state();
    if(s.job.valid() && s.job.wait_for(std::chrono::seconds(0))==std::future_status::ready) {
        stage_trace::Scope trace("ui_import_delivery");
        try { s.project=std::make_shared<porter::Project>(s.job.get()); s.importJob.reset(); ++s.generation; s.references.clear(); s.referenceIndex=-1; s.undo.clear(); s.redo.clear(); s.selected=0; s.status=s.deliveryStatus;
            if(s.demoCollision) s.project->collisionEnabled=true;
            if(s.demoEdit) for(auto& m:s.project->materials)
                if(porter::lower(m.material)=="paint") m.baseColor={.68f,.12f,.035f,1};
        }
        catch(const std::exception& e) {s.importJob.reset(); s.status=e.what();}
    }
}
inline std::filesystem::path pickModel(HWND hwnd) {
    wchar_t file[32768]={};
    OPENFILENAMEW o={sizeof o}; o.hwndOwner=hwnd; o.lpstrFile=file; o.nMaxFile=32768;
    o.lpstrFilter=L"Vehicle models and ZIP\0*.yft;*.obj;*.gltf;*.glb;*.fbx;*.blend;*.zip\0All files\0*.*\0\0";
    o.Flags=OFN_FILEMUSTEXIST|OFN_NOCHANGEDIR; o.lpstrTitle=L"Import authorized vehicle model";
    return GetOpenFileNameW(&o)?std::filesystem::path(file):std::filesystem::path();
}
inline void preview(const porter::Project& p,bool edited,float width,float height,State& s) {
    ImVec2 origin=ImGui::GetCursorScreenPos();
    ImGui::InvisibleButton(edited?"converted-view":"original-view",ImVec2(width,height));
    if(ImGui::IsItemHovered() && ImGui::IsMouseDragging(ImGuiMouseButton_Left)) {
        s.yaw+=ImGui::GetIO().MouseDelta.x*.01f; s.pitch=std::clamp(s.pitch+ImGui::GetIO().MouseDelta.y*.01f,-1.4f,1.4f);
    }
    if(ImGui::IsItemHovered()) s.zoom=std::clamp(s.zoom*(1+ImGui::GetIO().MouseWheel*.1f),.3f,4.f);
    auto* dl=ImGui::GetWindowDrawList();
    dl->AddRectFilled(origin,{origin.x+width,origin.y+height},IM_COL32(24,29,38,255),5);
    auto lo=p.low,hi=p.high;
    porter::Vec center{}; float radius=0;
    for(int k=0;k<3;++k) {center[k]=(lo[k]+hi[k])*.5f; radius+=(hi[k]-lo[k])*(hi[k]-lo[k]);}
    radius=std::max(std::sqrt(radius)*.5f,1e-5f);
    float cy=std::cos(s.yaw),sy=std::sin(s.yaw),cp=std::cos(s.pitch),sp=std::sin(s.pitch);
    float scale=std::min(width,height)*.42f*s.zoom/radius;
    auto project=[&](porter::Vec v,size_t part,bool apply=true) {
        if(edited && apply) v=porter::transform(v,p.components[part]);
        for(int k=0;k<3;++k) v[k]-=center[k];
        float x=cy*v[0]-sy*v[1], y=sy*v[0]+cy*v[1];
        float z=cp*v[2]+sp*y, d=cp*y-sp*v[2];
        return std::array<float,3>{origin.x+width*.5f+x*scale,origin.y+height*.5f-z*scale,d};
    };
    dl->PushClipRect(origin,{origin.x+width,origin.y+height},true);
    int pw=std::clamp((int)width,1,1024),ph=std::clamp((int)height,1,768);
    auto& raster=s.raster[edited?1:0];
    uint64_t key=14695981039346656037ull;
    auto hash=[&](const auto& value) {
        const auto* b=reinterpret_cast<const unsigned char*>(&value);
        for(size_t j=0;j<sizeof(value);++j) {key^=b[j]; key*=1099511628211ull;}
    };
    hash(s.generation); hash(s.yaw); hash(s.pitch); hash(s.zoom); hash(width); hash(height); hash(s.wire);
    if(edited) {
        for(size_t i=0;i<p.components.size();++i) {
            auto& c=p.components[i]; hash(c.enabled); hash(c.pivot); hash(c.translation); hash(c.rotation);
            hash(p.materials[i].baseColor);
            for(char ch:p.materials[i].alphaMode) hash(ch);
        }
    }
    if(raster.key!=key || !raster.view) {
        std::vector<uint32_t> pixels((size_t)pw*ph,IM_COL32(24,29,38,255));
        std::vector<float> depth((size_t)pw*ph,std::numeric_limits<float>::infinity());
        auto pixel=[&](std::array<float,3> v) {
            v[0]=(v[0]-origin.x)*pw/width; v[1]=(v[1]-origin.y)*ph/height; return v;
        };
        for(int pass=0;pass<2;++pass) for(size_t i=0;i<p.original.parts.size();++i) {
            if(edited && !p.components[i].enabled) continue;
            auto& m=p.original.parts[i]; auto& mat=edited?p.materials[i]:m;
            bool blend=mat.alphaMode=="BLEND";
            if(blend!=(pass==1)) continue;
            auto& color=mat.baseColor;
            if(mat.alphaMode=="MASK" && color[3]<mat.alphaCutoff) continue;
            for(size_t j=0;j+2<m.indices.size();j+=3) {
                auto a=project(m.vertices[m.indices[j]].position,i);
                auto b=project(m.vertices[m.indices[j+1]].position,i);
                auto c=project(m.vertices[m.indices[j+2]].position,i);
                float ux=(b[0]-a[0])/scale,uy=(b[1]-a[1])/scale,uz=b[2]-a[2];
                float vx=(c[0]-a[0])/scale,vy=(c[1]-a[1])/scale,vz=c[2]-a[2];
                float nx=uy*vz-uz*vy,ny=uz*vx-ux*vz,nz=ux*vy-uy*vx;
                float len=std::sqrt(nx*nx+ny*ny+nz*nz);
                float light=len>1e-8f?.38f+.62f*std::abs((-.35f*nx-.65f*ny+.67f*nz)/len):.5f;
                auto ch=[&](int k){return (int)(std::pow(std::clamp(color[k]*light,0.f,1.f),.4545f)*255);};
                int red=ch(0),green=ch(1),blue=ch(2);
                a=pixel(a); b=pixel(b); c=pixel(c);
                float den=(b[1]-c[1])*(a[0]-c[0])+(c[0]-b[0])*(a[1]-c[1]);
                if(std::abs(den)<1e-6f) continue;
                int x0=std::clamp((int)std::floor(std::min({a[0],b[0],c[0]})),0,pw-1);
                int x1=std::clamp((int)std::ceil(std::max({a[0],b[0],c[0]})),0,pw-1);
                int y0=std::clamp((int)std::floor(std::min({a[1],b[1],c[1]})),0,ph-1);
                int y1=std::clamp((int)std::ceil(std::max({a[1],b[1],c[1]})),0,ph-1);
                for(int y=y0;y<=y1;++y) for(int x=x0;x<=x1;++x) {
                    float u=((b[1]-c[1])*(x+.5f-c[0])+(c[0]-b[0])*(y+.5f-c[1]))/den;
                    float v=((c[1]-a[1])*(x+.5f-c[0])+(a[0]-c[0])*(y+.5f-c[1]))/den;
                    float w=1-u-v;
                    if(u<0 || v<0 || w<0) continue;
                    if(s.wire && std::min({u,v,w})>1.4f/std::max(1.f,std::sqrt(std::abs(den)))) continue;
                    size_t n=(size_t)y*pw+x; float z=u*a[2]+v*b[2]+w*c[2];
                    if(z>=depth[n]) continue;
                    if(blend) {
                        float alpha=std::clamp(color[3],0.f,1.f); auto old=pixels[n];
                        pixels[n]=IM_COL32((int)(red*alpha+(old&255)*(1-alpha)),
                            (int)(green*alpha+((old>>8)&255)*(1-alpha)),
                            (int)(blue*alpha+((old>>16)&255)*(1-alpha)),255);
                    } else {pixels[n]=IM_COL32(red,green,blue,255); depth[n]=z;}
                }
            }
        }
        if(raster.width!=pw || raster.height!=ph || !raster.view) {
            raster.release();
            D3D11_TEXTURE2D_DESC desc{}; desc.Width=pw; desc.Height=ph; desc.MipLevels=1; desc.ArraySize=1;
            desc.Format=DXGI_FORMAT_R8G8B8A8_UNORM; desc.SampleDesc.Count=1;
            desc.Usage=D3D11_USAGE_DEFAULT; desc.BindFlags=D3D11_BIND_SHADER_RESOURCE;
            if(SUCCEEDED(g_dev->CreateTexture2D(&desc,nullptr,&raster.texture)) &&
               SUCCEEDED(g_dev->CreateShaderResourceView(raster.texture,nullptr,&raster.view))) {
                raster.width=pw; raster.height=ph;
            }
        }
        if(raster.view) {
            g_ctx->UpdateSubresource(raster.texture,0,nullptr,pixels.data(),pw*sizeof(uint32_t),0);
            raster.key=key;
        }
    }
    if(raster.view) dl->AddImage((ImTextureID)(intptr_t)raster.view,origin,{origin.x+width,origin.y+height});
    if(edited && p.collisionEnabled) {
        std::array<std::array<float,3>,8> corners;
        for(int i=0;i<8;++i) {
            porter::Vec v{};
            for(int k=0;k<3;++k) v[k]=(i&(1<<k))?p.collisionHigh[k]:p.collisionLow[k];
            corners[i]=project(v,0,false);
        }
        for(int i=0;i<8;++i) for(int k=0;k<3;++k) if(!(i&(1<<k))) {
            auto a=corners[i],b=corners[i|(1<<k)];
            dl->AddLine({a[0],a[1]},{b[0],b[1]},IM_COL32(255,183,65,230),1.5f);
        }
        auto c=project(p.centerOfMass,0,false);
        dl->AddCircleFilled({c[0],c[1]},4,IM_COL32(255,105,65,255));
    }
    if(edited && s.showPivot && s.selected>=0 && (size_t)s.selected<p.components.size()) {
        auto& c=p.components[(size_t)s.selected];
        auto a=project(c.pivot,(size_t)s.selected);
        dl->AddCircle({a[0],a[1]},6,IM_COL32(255,208,70,255),16,2);
    }
    dl->PopClipRect();
    dl->AddText({origin.x+8,origin.y+7},IM_COL32(225,230,240,255),edited?"Converted":"Original");
}
inline void draw() {
    auto& s=state(); poll();
    if(!s.visible) {for(auto& r:s.raster) if(r.view || r.texture) r.release(); return;}
    auto display=ImGui::GetIO().DisplaySize;
    ImGui::SetNextWindowPos({0,28},ImGuiCond_Always);
    ImGui::SetNextWindowSize({display.x,std::max(100.f,display.y-28)},ImGuiCond_Always);
    if(!ImGui::Begin("Vehicle Porter Studio",&s.visible,ImGuiWindowFlags_NoMove|ImGuiWindowFlags_NoResize|ImGuiWindowFlags_NoCollapse)) {ImGui::End(); return;}
    if(s.saveJob.valid()) {
        if(s.saveJob.wait_for(std::chrono::seconds(0))==std::future_status::ready) {
            try {s.saveJob.get(); s.status="Project saved.";} catch(const std::exception& e) {s.status=e.what();}
            s.saveTask.reset();
        } else {
            ImGui::TextUnformatted(s.saveTask && s.saveTask->sealed ? "Finishing project output..." : "Preparing project save...");
            if(s.saveTask && !s.saveTask->sealed && ImGui::Button("Cancel save")) background_jobs::instance().cancel(s.saveTask);
            ImGui::End(); return;
        }
    }
    ImGui::TextUnformatted("VEHICLE PORTER  /  Private project workspace");
    ImGui::SameLine();
    if(ImGui::Button("Save timing trace...")) {
        wchar_t file[32768]=L"porter-timing.csv";
        OPENFILENAMEW o={sizeof o}; o.hwndOwner=g_hwnd; o.lpstrFile=file; o.nMaxFile=32768;
        o.lpstrDefExt=L"csv"; o.lpstrFilter=L"CSV trace\0*.csv\0\0"; o.Flags=OFN_NOCHANGEDIR;
        if(GetSaveFileNameW(&o)) try {safe_output::write(std::filesystem::path(file),stage_trace::csv()); s.status="Timing trace saved";}
        catch(const std::exception& e) {s.status=e.what();}
    }
    ImGui::Separator();
    if(ImGui::Button("Import model...")) {auto path=pickModel(g_hwnd); if(!path.empty()) start(path);}
    ImGui::SameLine();
    if(ImGui::Button("Import folder...")) {auto path=PickFolderDialog(L"Select vehicle project folder"); if(!path.empty()) start(path);}
    ImGui::SameLine();
    if(ImGui::Button("Blender path...")) {
        wchar_t file[32768]={}; OPENFILENAMEW o={sizeof o}; o.hwndOwner=g_hwnd;
        o.lpstrFile=file; o.nMaxFile=32768; o.lpstrFilter=L"Blender executable\0blender.exe\0Executables\0*.exe\0\0";
        o.Flags=OFN_FILEMUSTEXIST|OFN_NOCHANGEDIR;
        if(GetOpenFileNameW(&o)) s.blender=file;
    }
    if(!s.lastExtracted.empty()) {
        ImGui::SameLine();
        if(ImGui::Button("Browse extracted files")) ShellExecuteW(g_hwnd,L"open",s.lastExtracted.c_str(),nullptr,nullptr,SW_SHOWNORMAL);
    }
    ImGui::SameLine();
    if(ImGui::Button("Open project...")) {
        auto path=PickFolderDialog(L"Open vehicle project");
        if(!path.empty() && !s.job.valid()) try {
            auto ticket=background_jobs::instance().submit("porter-import","Open vehicle project",2,256ull<<20,
                [path](background_jobs::Context& ctx){ctx.check(); auto p=porter::open(path); ctx.check(); return p;});
            s.job=std::move(ticket.result); s.importJob=ticket.job;
            s.deliveryStatus="Project opened"; s.status="Opening project...";
        } catch(const std::exception& e) {s.status=e.what();}
    }
    ImGui::SameLine();
    if(ImGui::Button("Save project as...") && s.project && !s.job.valid()) {
        auto parent=PickFolderDialog(L"Choose parent folder for a new vehicle project");
        if(!parent.empty()) try {
            auto dest=std::filesystem::path(parent)/("Vehicle-"+std::to_string(GetTickCount64())+".vwvehicle");
            auto owner=s.project;
            auto ticket=background_jobs::instance().submit("porter-save","Save vehicle project",2,256ull<<20,
                [owner,dest](background_jobs::Context& ctx) {
                    ctx.stage("Preparing project"); ctx.check();
                    porter::save(*owner,dest,[&ctx]{ctx.seal(); ctx.stage("Writing project");});
                });
            s.saveJob=std::move(ticket.result); s.saveTask=ticket.job; s.status="Saving project...";
            ImGui::End(); return;
        } catch(const std::exception& e) {s.status=e.what();}
    }
    ImGui::SameLine();
    if(ImGui::Button("Undo") && s.project && !s.undo.empty()) {s.redo.push_back(snapshot(*s.project)); restore(*s.project,std::move(s.undo.back())); s.undo.pop_back();}
    ImGui::SameLine();
    if(ImGui::Button("Redo") && s.project && !s.redo.empty()) {s.undo.push_back(snapshot(*s.project)); restore(*s.project,std::move(s.redo.back())); s.redo.pop_back();}
    if(s.job.valid()) {ImGui::SameLine(); if(ImGui::Button("Cancel import")) background_jobs::instance().cancel(s.importJob);}
    ImGui::TextWrapped("%s",s.status.c_str());
    if(!s.project) {
        ImGui::TextWrapped("Import a YFT with its neighboring YTD, or a model file. Native export is disabled. Sources remain unchanged.");
        ImGui::End(); return;
    }
    auto& p=*s.project;
    if(s.lodGeneration!=s.generation) {
        s.lodPreview.reset(); s.lodIndex=s.requestedLod=0; s.lodGeneration=s.generation;
    }
    if(s.lodJob.valid() && s.lodJob.wait_for(std::chrono::seconds(0))==std::future_status::ready) {
        try {
            auto lod=s.lodJob.get(); s.lodTask.reset();
            if(s.lodGeneration==s.generation && s.requestedLod>0 && (size_t)s.requestedLod<p.nativeLods.size()) {
                s.lodPreview=std::make_shared<porter::Project>(std::move(lod)); s.lodIndex=s.requestedLod;
            }
        } catch(const std::exception& e) {s.status=e.what(); s.requestedLod=s.lodIndex;}
    }
    if(p.nativeLods.size()>1) {
        ImGui::TextUnformatted("Source LOD preview");
        ImGui::SameLine();
        if(s.lodJob.valid()) ImGui::BeginDisabled();
        if(ImGui::BeginCombo("##source-lod",p.nativeLods[(size_t)std::clamp(s.lodIndex,0,(int)p.nativeLods.size()-1)].first.c_str())) {
            for(size_t i=0;i<p.nativeLods.size();++i) if(ImGui::Selectable(p.nativeLods[i].first.c_str(),(int)i==s.lodIndex)) {
                if(i==0) {s.lodPreview.reset(); s.lodIndex=s.requestedLod=0; ++s.generation; s.lodGeneration=s.generation;}
                else {
                    auto dir=p.nativeDirectory; auto file=p.nativeLods[i].second;
                    s.requestedLod=(int)i; auto generation=s.generation;
                    try {auto ticket=background_jobs::instance().submit("porter-lod","Load vehicle LOD",1,128ull<<20,[dir,file](background_jobs::Context& ctx){ctx.check(); return porter::loadLod(dir,file);});
                    s.lodJob=std::move(ticket.result); s.lodTask=ticket.job;} catch(const std::exception& e) {s.status=e.what(); s.requestedLod=s.lodIndex;}
                    s.lodGeneration=generation;
                }
            }
            ImGui::EndCombo();
        }
        if(s.lodJob.valid()) {ImGui::EndDisabled(); ImGui::SameLine(); ImGui::TextUnformatted("Loading LOD...");}
        if(s.lodIndex>0) ImGui::TextWrapped("Lower LOD is read-only. Editing controls apply to the primary LOD.");
    }
    s.showPivot=false;
    if(!ImGui::BeginTable("porter-layout",3,ImGuiTableFlags_Resizable|ImGuiTableFlags_BordersInnerV|ImGuiTableFlags_SizingStretchProp)) {ImGui::End(); return;}
    ImGui::TableSetupColumn("Inspector",ImGuiTableColumnFlags_WidthFixed,330);
    ImGui::TableSetupColumn("Showroom",ImGuiTableColumnFlags_WidthStretch);
    ImGui::TableSetupColumn("Details",ImGuiTableColumnFlags_WidthFixed,240);
    ImGui::TableNextColumn();
    ImGui::BeginChild("porter-inspector",ImVec2(0,0),ImGuiChildFlags_Borders);
    if(ImGui::BeginTabBar("porter-tabs")) {
        if(ImGui::BeginTabItem("Overview")) {
            size_t verts=0,tris=0; for(auto& m:p.original.parts) {verts+=m.vertices.size(); tris+=m.indices.size()/3;}
            ImGui::TextWrapped("%s",p.name.c_str()); ImGui::Text("%zu surfaces",p.original.parts.size());
            ImGui::Text("%zu vertices / %zu triangles",verts,tris);
            ImGui::TextWrapped("Showroom preview uses the project material renderer. Compare the source and edited surfaces in one scene.");
            ImGui::EndTabItem();
        }
        if(ImGui::BeginTabItem("Configuration")) {
            auto& profiles=porter_analysis::profiles();
            if(ImGui::BeginCombo("Vehicle class",profiles[p.profile].name)) {
                for(size_t i=0;i<profiles.size();++i) if(ImGui::Selectable(profiles[i].name,p.profile==(int)i)) {
                    checkpoint(s); p.profile=(int)i;
                }
                ImGui::EndCombo();
            }
            auto suggestion=porter_analysis::suggestProfile(p);
            if(suggestion<profiles.size()) {
                if(ImGui::Button("Use role-based suggestion")) {checkpoint(s); p.profile=(int)suggestion;}
                ImGui::Text("Suggested class: %s",profiles[suggestion].name);
            } else ImGui::TextWrapped("Map component roles to obtain a class suggestion.");
            const char* axes[]={"X","Y"};
            int axis=p.longitudinalAxis;
            if(ImGui::Combo("Longitudinal axis",&axis,axes,2)) {checkpoint(s); p.longitudinalAxis=axis;}
            if(ImGui::Button("Find saved configurations...")) {
                auto folder=PickFolderDialog(L"Select a vehicle project or a folder of saved projects");
                if(!folder.empty()) try {
                    s.references=porter_analysis::references(p,folder); s.referenceIndex=-1;
                    s.status=s.references.empty()?"No compatible measured projects found":"Measured configurations loaded";
                } catch(const std::exception& e) {s.status=e.what();}
            }
            if(!s.references.empty()) {
                for(size_t i=0;i<s.references.size();++i) {
                    auto& r=s.references[i];
                    auto label=r.name+"  /  distance "+std::to_string(r.distance)+"##fit"+std::to_string(i);
                    if(ImGui::Selectable(label.c_str(),s.referenceIndex==(int)i)) s.referenceIndex=(int)i;
                }
                if(s.referenceIndex>=0 && (size_t)s.referenceIndex<s.references.size()) {
                    auto& r=s.references[s.referenceIndex];
                    if(r.profile==p.profile && r.axis==p.longitudinalAxis) {
                        ImGui::Text("Reference XYZ %.3f / %.3f / %.3f",r.fit.dimensions[0],r.fit.dimensions[1],r.fit.dimensions[2]);
                        auto measured=porter::measure(p);
                        if(ImGui::Button("Fit dimensions to reference")) {
                            bool valid=true; porter::Vec scale=p.fitScale;
                            for(int k=0;k<3;++k) {
                                if(measured.dimensions[k]<=0) {valid=false; break;}
                                scale[k]*=r.fit.dimensions[k]/measured.dimensions[k];
                                if(!std::isfinite(scale[k]) || scale[k]<.01f || scale[k]>100.f) valid=false;
                            }
                            if(valid) {checkpoint(s); p.fitScale=scale;}
                        }
                        ImGui::TextWrapped("Dimension fitting scales the entire vehicle. Check wheel shape and pivots.");
                    }
                }
            }
            float scale[3]={p.fitScale[0],p.fitScale[1],p.fitScale[2]};
            bool changedScale=ImGui::DragFloat3("Fit scale XYZ",scale,.005f,.01f,100.f);
            if(ImGui::IsItemActivated()) checkpoint(s);
            if(changedScale) for(int k=0;k<3;++k) p.fitScale[k]=std::clamp(scale[k],.01f,100.f);
            if(ImGui::Button("Reset fit scale")) {checkpoint(s); p.fitScale={1,1,1};}
            auto fit=porter::measure(p);
            if(fit.frontPair) ImGui::Text("Front track estimate: %.3f",fit.frontTrack);
            if(fit.rearPair) ImGui::Text("Rear track estimate: %.3f",fit.rearTrack);
            if(fit.wheels) ImGui::Text("Wheel radii estimates: %.3f / %.3f",fit.frontRadius,fit.rearRadius);
            auto a=porter_analysis::analyze(p,p.profile,p.longitudinalAxis);
            ImGui::Text("Bounds XYZ: %.3f / %.3f / %.3f",a.dimensions[0],a.dimensions[1],a.dimensions[2]);
            if(a.hasWheelbase) ImGui::Text("Pivot wheelbase: %.3f",a.wheelbase);
            ImGui::TextUnformatted("Unmapped expected components");
            for(auto& x:a.missing) ImGui::BulletText("%s",x.c_str());
            if(a.missing.empty()) ImGui::TextUnformatted("All expected roles mapped.");
            for(auto& x:a.warnings) ImGui::TextWrapped("%s",x.c_str());
            ImGui::EndTabItem();
        }
        if(ImGui::BeginTabItem("Components",nullptr,s.demoTab==1?ImGuiTabItemFlags_SetSelected:0)) {
            s.showPivot=true;
            for(size_t i=0;i<p.components.size();++i) {
                auto& part=p.original.parts[i];
                auto label=(part.componentName.empty()?part.material:part.componentName+" / "+part.material)+"##component"+std::to_string(i);
                if(ImGui::Selectable(label.c_str(),s.selected==(int)i)) s.selected=(int)i;
            }
            size_t selected=(size_t)std::clamp(s.selected,0,(int)p.components.size()-1);
            auto& c=p.components[selected];
            static bool groupEdit=false;
            ImGui::Checkbox("Edit all surfaces of this component",&groupEdit);
            auto group=porter_native_rig::sameComponent(p,selected);
            ImGui::Text("%zu surfaces in source component",group.size());
            auto before=c;
            int role=0; auto roles=porter::roles(); for(auto& r:porter_analysis::extraRoles()) roles.push_back(r);
            for(size_t i=0;i<roles.size();++i) if(roles[i]==c.role) role=(int)i;
            if(ImGui::BeginCombo("Role",roles[role].c_str())) {
                for(size_t i=0;i<roles.size();++i) if(ImGui::Selectable(roles[i].c_str(),role==(int)i)) {checkpoint(s); c.role=roles[i];}
                ImGui::EndCombo();
            }
            bool enabled=c.enabled;
            if(ImGui::Checkbox("Visible in preview",&enabled)) {checkpoint(s); c.enabled=enabled;}
            float v[3]={c.translation[0],c.translation[1],c.translation[2]};
            bool moved=ImGui::DragFloat3("Translation",v,.01f); if(ImGui::IsItemActivated()) checkpoint(s);
            if(moved) {

                for(int k=0;k<3;++k) c.translation[k]=v[k];
            }
            float pivot[3]={c.pivot[0],c.pivot[1],c.pivot[2]};
            bool pivotChanged=ImGui::DragFloat3("Pivot",pivot,.01f); if(ImGui::IsItemActivated()) checkpoint(s);
            if(pivotChanged) for(int k=0;k<3;++k) c.pivot[k]=pivot[k];
            float rotation[3]={c.rotation[0],c.rotation[1],c.rotation[2]};
            bool rotated=ImGui::DragFloat3("Rotation (deg)",rotation,.5f); if(ImGui::IsItemActivated()) checkpoint(s);
            if(rotated) for(int k=0;k<3;++k) c.rotation[k]=rotation[k];
            if(ImGui::Button("Reset movement")) {checkpoint(s); c.translation={0,0,0}; c.rotation={0,0,0};}
            {
                static int allAxis=2; static float allAngle=55;
                const char* axes[]={"X","Y","Z"};
                if(ImGui::CollapsingHeader("All mapped hinges")) {
                    ImGui::TextWrapped("Experimental. Uses one axis and angle for all mapped doors, hood and trunk. Correct individual directions afterward.");
                    ImGui::Combo("All hinge axis",&allAxis,axes,3);
                    ImGui::SliderFloat("All hinge angle",&allAngle,-110,110);
                    if(ImGui::Button("Open all mapped")) {checkpoint(s); porter_native_rig::setAllHinges(p,allAxis,allAngle);}
                    ImGui::SameLine();
                    if(ImGui::Button("Close all mapped")) {checkpoint(s); porter_native_rig::setAllHinges(p,allAxis,0);}
                }
            }
            if(porter_native_rig::hingeRole(c.role)) {
                ImGui::TextWrapped("Experimental hinge preview. Confirm the pivot and axis in the model.");
                static int hingeAxis=2; static float angle=55;
                const char* axes[]={"X","Y","Z"};
                ImGui::Combo("Hinge axis",&hingeAxis,axes,3);
                ImGui::SliderFloat("Open angle",&angle,-110,110);
                if(ImGui::Button("Open component")) {checkpoint(s); porter_native_rig::setPreviewAngle(p,selected,hingeAxis,angle);}
                ImGui::SameLine();
                if(ImGui::Button("Close component")) {checkpoint(s); porter_native_rig::setPreviewAngle(p,selected,hingeAxis,0);}
            }
            if(c.role.find("wheel")!=std::string::npos) {
                static float spin=90;
                ImGui::SliderFloat("Wheel angle",&spin,-180,180);
                if(ImGui::Button("Spin wheel")) {checkpoint(s); porter_native_rig::setPreviewAngle(p,selected,1-p.longitudinalAxis,spin);}
                ImGui::SameLine();
                if(ImGui::Button("Steer wheel")) {checkpoint(s); porter_native_rig::setPreviewAngle(p,selected,2,spin);}
                ImGui::SameLine();
                if(ImGui::Button("Reset wheel")) {checkpoint(s); porter_native_rig::setPreviewAngle(p,selected,2,0);}
            }
            if(groupEdit && (before.role!=c.role || before.enabled!=c.enabled ||
                before.pivot!=c.pivot || before.translation!=c.translation || before.rotation!=c.rotation))
                porter_native_rig::applyGroup(p,selected);
            ImGui::TextWrapped("Bone-origin pivots are experimental. Group editing uses the exact source component name.");
            ImGui::EndTabItem();
        }
        if(ImGui::BeginTabItem("Collision",nullptr,s.demoTab==2?ImGuiTabItemFlags_SetSelected:0)) {
            bool enabled=p.collisionEnabled;
            if(ImGui::Checkbox("Include box proxy",&enabled)) {checkpoint(s); p.collisionEnabled=enabled;}
            ImGui::TextWrapped("Experimental project metadata. Native collision and physics export are unavailable.");
            float low[3]={p.collisionLow[0],p.collisionLow[1],p.collisionLow[2]};
            float high[3]={p.collisionHigh[0],p.collisionHigh[1],p.collisionHigh[2]};
            bool l=ImGui::DragFloat3("Minimum",low,.01f); if(ImGui::IsItemActivated()) checkpoint(s);
            if(l) for(int k=0;k<3;++k) p.collisionLow[k]=std::min(low[k],p.collisionHigh[k]);
            bool h=ImGui::DragFloat3("Maximum",high,.01f); if(ImGui::IsItemActivated()) checkpoint(s);
            if(h) for(int k=0;k<3;++k) p.collisionHigh[k]=std::max(high[k],p.collisionLow[k]);
            bool c=ImGui::DragFloat3("Center of mass",p.centerOfMass.data(),.01f); (void)c;
            if(ImGui::IsItemActivated()) {auto e=snapshot(p); e.center=p.centerOfMass; if(s.undo.size()>=32) s.undo.erase(s.undo.begin()); s.undo.push_back(std::move(e)); s.redo.clear();}
            if(ImGui::Button("Fit box to source")) {checkpoint(s); p.collisionLow=p.low; p.collisionHigh=p.high;}
            ImGui::EndTabItem();
        }
        if(ImGui::BeginTabItem("Materials")) {
            for(size_t i=0;i<p.materials.size();++i) {
                auto& m=p.materials[i]; auto label=m.material+"##material"+std::to_string(i);
                if(ImGui::Selectable(label.c_str(),s.selected==(int)i)) s.selected=(int)i;
            }
            auto& m=p.materials[(size_t)std::clamp(s.selected,0,(int)p.materials.size()-1)];
            float color[4]={m.baseColor[0],m.baseColor[1],m.baseColor[2],m.baseColor[3]};
            bool colorChanged=ImGui::ColorEdit4("Base color",color); if(ImGui::IsItemActivated()) checkpoint(s);
            if(colorChanged) for(int k=0;k<4;++k) m.baseColor[k]=color[k];
            ImGui::SliderFloat("Metallic",&m.metallic,0,1); if(ImGui::IsItemActivated()) checkpoint(s);
            ImGui::SliderFloat("Roughness",&m.roughness,0,1); if(ImGui::IsItemActivated()) checkpoint(s);
            ImGui::EndTabItem();
        }
        if(ImGui::BeginTabItem("Textures")) {
            for(auto& m:p.materials) {
                ImGui::TextUnformatted(m.material.c_str());
                for(auto* ref:{&m.textureReference,&m.normalTexture,&m.roughnessTexture,&m.metallicTexture})
                    if(!ref->empty()) ImGui::TextWrapped("%s",ref->rfind("data:",0)==0?"Embedded image":ref->c_str());
            }
            ImGui::EndTabItem();
        }
        if(ImGui::BeginTabItem("Validation")) {
            if(ImGui::Button("Run validation")) {
                s.validation=porter::validate(p);
                if(s.validation.empty()) s.validation.push_back("Geometry and texture references passed.");
            }
            for(auto& e:s.validation) ImGui::TextWrapped("%s",e.c_str());
            for(auto& e:p.nativeWarnings) ImGui::TextWrapped("Source warning: %s",e.c_str());
            ImGui::TextWrapped("Native compatibility and physics are unverified.");
            ImGui::EndTabItem();
        }
        if(ImGui::BeginTabItem("Metadata")) {
            char name[256]={}; strncpy_s(name,p.name.c_str(),_TRUNCATE);
            bool renamed=ImGui::InputText("Name",name,sizeof name); if(ImGui::IsItemActivated()) checkpoint(s);
            if(renamed) p.name=name;
            char notes[1024]={}; strncpy_s(notes,p.notes.c_str(),_TRUNCATE);
            bool noted=ImGui::InputTextMultiline("Notes",notes,sizeof notes); if(ImGui::IsItemActivated()) checkpoint(s);
            if(noted) p.notes=notes;
            ImGui::EndTabItem();
        }
        if(ImGui::BeginTabItem("Export")) {
            ImGui::TextWrapped("Experimental Blender base-color bake exports separate PNGs. UV overlap and alpha need review.");
            ImGui::BeginDisabled();
            if(!s.bakeJob.valid() && !s.job.valid() && ImGui::Button("Bake colors to new folder...")) {
                wchar_t file[32768]=L"vehicle-bake"; OPENFILENAMEW o={sizeof o}; o.hwndOwner=g_hwnd;
                o.lpstrFile=file; o.nMaxFile=32768; o.Flags=OFN_NOCHANGEDIR;
                o.lpstrTitle=L"Enter a new bake output folder name";
                if(GetSaveFileNameW(&o)) try {bake(p,std::filesystem::path(file));} catch(const std::exception& e) {s.status=e.what();}
            }
            ImGui::EndDisabled();
            ImGui::TextWrapped("External bake output is disabled pending safe staging.");
            if(s.bakeJob.valid() && ImGui::Button("Cancel bake")) s.cancelled=true;
            ImGui::TextWrapped("GLB exports baked rigid transforms and material parameters. Native game export is disabled.");
            if(ImGui::Button("Export new GLB...")) {
                wchar_t file[32768]=L"vehicle-converted.glb"; OPENFILENAMEW o={sizeof o}; o.hwndOwner=g_hwnd;
                o.lpstrFile=file; o.nMaxFile=32768; o.lpstrDefExt=L"glb"; o.lpstrFilter=L"glTF binary\0*.glb\0\0";
                o.Flags=OFN_NOCHANGEDIR;
                if(GetSaveFileNameW(&o)) try {
                    std::filesystem::path dest(file);
                    if(std::filesystem::exists(dest)) throw std::runtime_error("Choose a new file; existing files are never overwritten");
                    if(!porter::validate(p).empty()) throw std::runtime_error("Resolve validation errors first");
                    editor::ExportGlb(porter::converted(p),dest); s.status="GLB exported";
                } catch(const std::exception& e) {s.status=e.what();}
            }
            ImGui::EndTabItem();
        }
        ImGui::EndTabBar();
        s.demoTab=-1;
    }
    ImGui::EndChild(); ImGui::TableNextColumn();
    ImGui::BeginChild("porter-preview",ImVec2(0,0),ImGuiChildFlags_Borders);
    if(s.lodPreview && s.lodIndex>0) porter_showroom::draw(s.lodPreview,s.generation+(uint64_t)s.lodIndex*100000,g_dev,g_ctx,0);
    else porter_showroom::draw(s.project,s.generation,g_dev,g_ctx,(size_t)std::max(0,s.selected));
    ImGui::EndChild(); ImGui::TableNextColumn();
    ImGui::BeginChild("porter-details",ImVec2(0,0),ImGuiChildFlags_Borders);
    ImGui::TextUnformatted("Selection");
    if(!p.components.empty()) {
        size_t i=(size_t)std::clamp(s.selected,0,(int)p.components.size()-1);
        auto& part=p.original.parts[i]; auto& c=p.components[i];
        ImGui::TextWrapped("%s",part.componentName.c_str());
        ImGui::TextWrapped("Material: %s",p.materials[i].material.c_str());
        ImGui::TextWrapped("Role: %s",c.role.c_str());
        ImGui::Text("Pivot %.3f / %.3f / %.3f",c.pivot[0],c.pivot[1],c.pivot[2]);
        ImGui::Text("%zu surfaces",porter_native_rig::sameComponent(p,i).size());
    }
    porter::Vec dims{}; for(int k=0;k<3;++k) dims[k]=(p.high[k]-p.low[k])*p.fitScale[k];
    ImGui::Separator(); ImGui::TextUnformatted("Fitted dimensions");
    ImGui::Text("%.3f / %.3f / %.3f",dims[0],dims[1],dims[2]);
    ImGui::TextWrapped("Source units. Native physics and shader fidelity require validation.");
    ImGui::EndChild(); ImGui::EndTable(); ImGui::End();
}
}
