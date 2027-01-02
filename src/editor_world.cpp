#include "world_view.h"
#include "editor_duplicate.h"
#include "project_textures.h"
#include "image_uri.h"
#include "world_index.h"
#include "rt_shadow.h"
#include "stage_trace.h"
#include <iterator>
#include <unordered_map>

static WorldView::ProjectUploadResult PackProjectAsset(ID3D11Device* device,
        const editor::ModelAsset& asset, bool rays) {
    stage_trace::Scope trace("worker_pack_mesh");
    WorldView::ProjectUploadResult result;
    for(const auto& p:asset.parts) {
        WorldPart q; q.hasUV=true; q.projectMaterial=true; q.idx=p.indices;
        for(int k=0;k<4;++k) q.one[k]=p.baseColor[k];
        q.one[4]=p.metallic; q.one[5]=p.roughness; q.one[6]=p.alphaCutoff;
        q.one[7]=p.alphaMode=="MASK"?1.f:p.alphaMode=="BLEND"?2.f:0.f;
        for(const auto& v:p.vertices) {
            q.pos.insert(q.pos.end(),v.position.begin(),v.position.end());
            q.nrm.insert(q.nrm.end(),v.normal.begin(),v.normal.end());
            q.uv.insert(q.uv.end(),v.uv.begin(),v.uv.end());
            q.weights.push_back(0);
            for(int c=0;c<3;++c) q.weights.push_back((uint8_t)std::clamp(std::pow(p.baseColor[c],1.f/2.2f)*255.f+.5f,0.f,255.f));
        }
        result.parts.push_back(std::move(q));
    }
    {stage_trace::Scope gpu("worker_gpu_buffer_creation"); result.mesh=PackMesh(device,result.parts,nullptr,rays);}
    return result;
}

int WorldView::InstallProjectAsset(const editor::ModelAsset& asset, std::shared_ptr<const editor::ModelAsset> snapshot) {
    const std::string path="project://"+asset.id;
    for(size_t i=0;i<models_.size();++i) if(models_[i].path==path)
        return models_[i].state==WorldModel::Failed ? -1 : (int)i;
    if(!dev_) return -1;
    constexpr size_t limit=256ull*1024*1024;
    size_t used=projectUploadReserved, estimate=0;
    auto add=[&](size_t& total,size_t count,size_t stride) {
        if(total>limit || count>(limit-total)/stride) return false;
        total+=count*stride; return true;
    };
    for(const auto& m:models_) if(m.projectAsset && !add(used,m.bytes,1)) return -1;
    for(const auto& p:asset.parts)
        if(!add(estimate,p.vertices.size(),96) || !add(estimate,p.indices.size(),4)) return -1;
    if(used>limit-estimate) return -1;
    WorldModel m; m.path=path; m.name=asset.name; m.projectAsset=true; m.state=WorldModel::Requested;
    m.projectUploadId=++nextProjectUploadId;
    int index=-1;
    for(size_t i=0;i<models_.size();++i) if(models_[i].projectAsset && models_[i].path.empty()) {index=(int)i; break;}
    for(const auto& existing:project.assets) if(existing.get()==&asset) {snapshot=existing; break;}
    if(!snapshot) {stage_trace::Scope trace("ui_asset_copy"); snapshot=std::make_shared<editor::ModelAsset>(asset);}
    if(index<0) {index=(int)models_.size(); models_.push_back(std::move(m));}
    else models_[index]=std::move(m);
    ProjectUpload upload; upload.model=index; upload.path=path; upload.reserved=estimate;
    upload.id=models_[index].projectUploadId; upload.asset=std::move(snapshot);
    projectUploads.push_back(std::move(upload)); projectUploadReserved+=estimate;
    return index;
}

void WorldView::TickProjectUploads(bool drain) {
    const auto deadline=std::chrono::steady_clock::now()+std::chrono::milliseconds(4);
    do {
        if(projectUploads.empty()) return;
        auto& u=projectUploads.front();
        bool valid=u.model>=0 && (size_t)u.model<models_.size() &&
            models_[u.model].path==u.path && models_[u.model].projectUploadId==u.id &&
            models_[u.model].state==WorldModel::Requested;
        if(!u.job.valid() && !u.result && valid && !drain) {
            auto asset=u.asset; auto device=dev_;
            bool rays=rt::Available() && rtShadows;
            try {u.job=std::async(std::launch::async,[device,asset,rays]{return PackProjectAsset(device,*asset,rays);});}
            catch(...) {models_[u.model].state=WorldModel::Failed; valid=false;}
        }
        if(u.job.valid() && !drain && u.job.wait_for(std::chrono::seconds(0))!=std::future_status::ready) return;
        try {
            if(u.job.valid()) u.result=std::make_unique<ProjectUploadResult>(u.job.get());
            if(valid && u.result && u.result->mesh) {
                stage_trace::Scope trace("ui_texture_registration");
                auto& result=*u.result;
                size_t count=0;
                while(u.textureCursor<result.parts.size()) {
                    size_t i=u.textureCursor++;
                    const auto& p=u.asset->parts[i];
                    const std::string* maps[]={&p.textureReference,&p.normalTexture,&p.roughnessTexture,&p.metallicTexture};
                    for(int k=0;k<4;++k) if(!maps[k]->empty()) {
                        auto id=editor::ImageDataUri(*maps[k]) ? project_tex::AcquireData(*maps[k],k==0) :
                            project_tex::Acquire(std::filesystem::u8path(*maps[k]),k==0);
                        result.parts[i].projectMaps[k]=id; u.textureRefs.push_back(id);
                    }
                    if(!drain && (++count>=8 || std::chrono::steady_clock::now()>=deadline)) break;
                }
                if(u.textureCursor<result.parts.size()) return;
                auto& model=models_[u.model];
                model.projectTextureRefs=std::move(u.textureRefs);
                OnMesh(u.model,std::move(result.parts),0,nullptr,std::move(result.mesh));
            } else if(valid && u.result && !u.result->mesh) models_[u.model].state=WorldModel::Failed;
        } catch(...) {if(valid) models_[u.model].state=WorldModel::Failed;}
        for(auto id:u.textureRefs) project_tex::Release(id);
        projectUploadReserved-=u.reserved; projectUploads.pop_front();
    } while(drain || std::chrono::steady_clock::now()<deadline);
}

void WorldView::BindProject() {
    projectCacheRevision_=0;
    projectCacheInputs_.clear();
    project.sourceIndexValid=false; project.sources.clear();
    project.undo.clear(); project.redo.clear();
    for(const auto& asset:project.assets) InstallProjectAsset(*asset);
    if(project.items.empty()) { ClearSelection(); return; }
    std::unordered_map<std::string,int> paths;
    for(size_t i=0;i<models_.size();i++) paths.emplace(models_[i].path,(int)i);
    for(auto& q:project.items) {
        q.model=-1;
        auto it=paths.find(q.path);
        if(it==paths.end()) continue;
        if(q.source>=0) {
            if((size_t)q.source>=entityCount()) continue;
            WorldEntity e=Entity(q.source);
            // Multiple catalog entries can share a path. Bind overrides to the
            // source's actual model index after checking its path and signature.
            if(e.model<0 || (size_t)e.model>=models_.size() ||
               models_[e.model].path!=q.path || editor::Signature(e.m,q.path)!=q.signature) continue;
            q.model=e.model;
        } else q.model=it->second;
    }
    ClearSelection();
}

bool WorldView::OpenProject(const std::filesystem::path& path) {
    try {
        std::ifstream f(path,std::ios::binary);
        if(!f) throw std::runtime_error("Cannot open project");
        std::string text((std::istreambuf_iterator<char>(f)),{});
        auto p=editor::Project::Parse(text);
        auto old=std::move(project); project=std::move(p); BindProject();
        for(const auto& q:project.items) if(q.model<0) {
            project=std::move(old); editSelected=-1;
            PruneProjectAssets();
            throw std::runtime_error("Project does not match the loaded world or model catalog");
        }
        PruneProjectAssets();
        ++projectSession;
        hits.clear(); hitSel=-1; projectError.clear(); projectPath=path; return true;
    } catch(const std::exception& e) { projectError=e.what(); return false; }
}

int WorldView::EditItem(int entity) {
    if(int p=ProjectIndex(entity);p>=0) return p;
    if(entity<0 || (size_t)entity>=entityCount()) return -1;
    int old=project.FindSource(entity); if(old>=0) return old;
    auto e=Entity(entity);
    if(e.model<0 || (size_t)e.model>=models_.size()) return -1;
    editor::Item q; q.source=entity; q.model=e.model; q.path=models_[e.model].path;
    q.signature=editor::Signature(e.m,q.path); memcpy(q.matrix.data(),e.m,48);
    if(e.inside && e.group && groups && e.group<=groups->hashes.size()) {
        char id[24]; snprintf(id,sizeof id,"%08x",groups->hashes[e.group-1]); q.interior=id;
    }
    project.items.push_back(std::move(q));
    project.RegisterSource(entity,(int)project.items.size()-1);
    editSelected=(int)(entityCount()+project.items.size()-1);
    hits.clear(); hitSel=-1; return (int)project.items.size()-1;
}

std::vector<int> WorldView::DuplicateItems(const std::vector<int>& entities) {
    std::vector<std::pair<int,editor::Item>> sources;
    std::unordered_set<int> seen;
    for(int entity:entities) {
        int p=ProjectIndex(entity);
        if(p<0 && entity>=0 && (size_t)entity<entityCount()) p=project.FindSource(entity);
        int key=p>=0 ? (int)entityCount()+p : entity;
        if(!seen.insert(key).second) continue;
        editor::Item q;
        if(p>=0) q=project.items[p];
        else {
            if(entity<0 || (size_t)entity>=entityCount()) continue;
            auto e=Entity(entity); if(e.model<0 || (size_t)e.model>=models_.size()) continue;
            q.model=e.model; q.path=models_[e.model].path; memcpy(q.matrix.data(),e.m,48);
        }
        sources.push_back({p,std::move(q)});
    }
    auto slots=editor::AppendDuplicates(project,sources);
    std::vector<int> ids;
    if(slots.empty()) return ids;
    ClearSelection();
    for(int p:slots) {
        int id=(int)entityCount()+p;
        SelectEntity(id,!ids.empty()); ids.push_back(id);
    }
    hits.clear(); hitSel=-1;
    return ids;
}

int WorldView::DuplicateItem(int entity) {
    auto ids=DuplicateItems({entity});
    return ids.empty() ? -1 : ProjectIndex(ids.front());
}
