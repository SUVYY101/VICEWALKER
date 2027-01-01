#pragma once
#include "model_asset.h"
#include <algorithm>
#include <atomic>
#include <cctype>
#include <cmath>
#include <set>
#include <system_error>

namespace porter {
namespace fs=std::filesystem;
using editor::Vec;
struct Component {
    std::string role="Unassigned";
    Vec pivot{0,0,0}, translation{0,0,0}, rotation{0,0,0};
    bool enabled=true;
};
struct Project {
    editor::ModelAsset original;
    std::vector<Component> components;
    std::vector<editor::AssetPart> materials;
    std::string name, notes; int profile=0, longitudinalAxis=1; Vec low{}, high{}, collisionLow{}, collisionHigh{}, centerOfMass{}; bool collisionEnabled=false;
};
inline std::string lower(std::string s) {
    for(auto& c:s) c=(char)std::tolower((unsigned char)c);
    return s;
}
inline const std::vector<std::string>& roles() {
    static const std::vector<std::string> r={"Unassigned","Chassis","Front left wheel","Front right wheel","Rear left wheel","Rear right wheel","Brakes","Steering wheel","Seats","Door","Hood","Trunk","Headlights","Taillights","Indicators","Exhaust","Suspension","Mirrors","Interior","Engine"};
    return r;
}
inline std::string suggest(const std::string& name) {
    auto n=lower(name);
    for(auto& r:roles()) if(r!="Unassigned" && n==lower(r)) return r;
    return "Unassigned";
}
inline Project makeProject(editor::ModelAsset a) {
    editor::ValidateAsset(a);
    Project p; p.name=a.name;
    // Keep the editable material state independent of the geometry buffers.
    for(auto& m:a.parts) {
        editor::AssetPart d;
        d.material=m.material; d.componentName=m.componentName;
        d.textureReference=m.textureReference; d.normalTexture=m.normalTexture;
        d.roughnessTexture=m.roughnessTexture; d.metallicTexture=m.metallicTexture;
        d.alphaMode=m.alphaMode; d.alphaCutoff=m.alphaCutoff; d.baseColor=m.baseColor;
        d.metallic=m.metallic; d.roughness=m.roughness; p.materials.push_back(std::move(d));
    }
    for(auto& m:a.parts) {
        Component c; c.role=suggest(m.componentName.empty()?m.material:m.componentName);
        Vec lo=m.vertices.front().position,hi=lo;
        for(auto& v:m.vertices) for(int k=0;k<3;++k) {lo[k]=std::min(lo[k],v.position[k]); hi[k]=std::max(hi[k],v.position[k]);}
        for(int k=0;k<3;++k) c.pivot[k]=(lo[k]+hi[k])*0.5f;
        p.components.push_back(c);
    }
    p.low=a.parts[0].vertices[0].position; p.high=p.low;
    for(auto& m:a.parts) for(auto& v:m.vertices) for(int k=0;k<3;++k) {p.low[k]=std::min(p.low[k],v.position[k]); p.high[k]=std::max(p.high[k],v.position[k]);}
    p.collisionLow=p.low; p.collisionHigh=p.high;
    for(int k=0;k<3;++k) p.centerOfMass[k]=(p.low[k]+p.high[k])*.5f;
    a.source="Z-up (source units unverified)";
    p.original=std::move(a); return p;
}
inline Vec transform(Vec v,const Component& c) {
    constexpr float rad=0.017453292519943295f;
    for(int k=0;k<3;++k) v[k]-=c.pivot[k];
    for(int axis=0;axis<3;++axis) {
        int a=(axis+1)%3,b=(axis+2)%3;
        float co=std::cos(c.rotation[axis]*rad),si=std::sin(c.rotation[axis]*rad);
        float x=v[a],y=v[b]; v[a]=co*x-si*y; v[b]=si*x+co*y;
    }
    for(int k=0;k<3;++k) v[k]+=c.pivot[k]+c.translation[k];
    return v;
}inline editor::ModelAsset converted(const Project& p) {
    auto a=p.original;
    if(p.components.size()!=a.parts.size() || p.materials.size()!=a.parts.size()) throw std::runtime_error("Invalid component count");
    for(size_t i=0;i<a.parts.size();++i) {
        auto& m=a.parts[i]; auto& d=p.materials[i]; auto& c=p.components[i];
        m.baseColor=d.baseColor; m.metallic=d.metallic; m.roughness=d.roughness; m.alphaMode=d.alphaMode;
        m.alphaCutoff=d.alphaCutoff; m.textureReference=d.textureReference; m.normalTexture=d.normalTexture;
        m.roughnessTexture=d.roughnessTexture; m.metallicTexture=d.metallicTexture;
        Component normalRotation=c; normalRotation.pivot={0,0,0}; normalRotation.translation={0,0,0};
        for(auto& v:m.vertices) {
            v.position=transform(v.position,c);
            v.normal=transform(v.normal,normalRotation);
        }
    }
    editor::ValidateAsset(a); return a;
}
// FNV-1a is an integrity check, not a security signature.
inline std::string checksum(const fs::path& path) {
    std::ifstream f(path,std::ios::binary); if(!f) throw std::runtime_error("Cannot read file for checksum");
    uint64_t h=14695981039346656037ull; char b[65536];
    while(f) { f.read(b,sizeof b); for(std::streamsize i=0;i<f.gcount();++i) {h^=(unsigned char)b[i]; h*=1099511628211ull;} }
    if(f.bad()) throw std::runtime_error("Checksum read failed");
    std::ostringstream s; s<<std::hex<<std::setw(16)<<std::setfill('0')<<h; return s.str();
}
inline bool safeRelative(const fs::path& p) {
    if(p.empty() || p.is_absolute() || p.has_root_name() || p.has_root_directory()) return false;
    for(auto& c:p) if(c==".." || c==".") return false;
    return true;
}
inline std::string readText(const fs::path& p,size_t limit=256ull*1024*1024) {
    if(fs::file_size(p)>limit) throw std::runtime_error("Project file exceeds size limit");
    std::ifstream f(p,std::ios::binary); if(!f) throw std::runtime_error("Cannot open project");
    return std::string(std::istreambuf_iterator<char>(f),{});
}
inline std::vector<std::string> validate(const Project& p) {
    std::vector<std::string> issues;
    try { editor::ValidateAsset(converted(p)); } catch(const std::exception& e) {issues.push_back(e.what());}
    for(auto& m:p.materials) for(auto* ref:{&m.textureReference,&m.normalTexture,&m.roughnessTexture,&m.metallicTexture}) {
        if(!ref->empty() && ref->rfind("data:",0)!=0 && !fs::is_regular_file(fs::u8path(*ref)))
            issues.push_back("Missing texture: "+*ref);
    }
    return issues;
}
// Save into a NEW directory. Stage beside the destination and rename only on success.
inline void save(const Project& p,const fs::path& destination) {
    auto issues=validate(p); if(!issues.empty()) throw std::runtime_error(issues.front());
    if(fs::exists(destination)) throw std::runtime_error("Choose a new project directory");
    auto stage=destination; stage+=".partial";
    if(fs::exists(stage)) throw std::runtime_error("Staging directory already exists");
    fs::create_directories(stage);
    try {
        auto assetData=converted(p); assetData.source="Vehicle Porter Z-up";
        fs::create_directory(stage/"textures");
        std::set<std::string> copied; size_t n=0;
        for(auto& m:assetData.parts) for(auto* ref:{&m.textureReference,&m.normalTexture,&m.roughnessTexture,&m.metallicTexture}) {
            if(ref->empty() || ref->rfind("data:",0)==0) continue;
            auto src=fs::u8path(*ref); auto hash=checksum(src);
            auto rel=fs::path("textures")/(hash+src.extension().u8string());
            if(copied.insert(rel.u8string()).second) fs::copy_file(src,stage/rel);
            *ref=rel.generic_u8string(); ++n;
        }
        std::ofstream asset(stage/"vehicle.json",std::ios::binary);
        asset<<std::setprecision(9); editor::WriteAsset(asset,assetData); asset.close();
        if(!asset) throw std::runtime_error("Cannot write vehicle data");
        if(fs::file_size(stage/"vehicle.json")>256ull*1024*1024) throw std::runtime_error("Project exceeds the package size limit");
        std::ofstream report(stage/"validation.txt",std::ios::binary);
        report<<"Geometry and texture references passed.\n"
              <<"Native vehicle compatibility, physics and rendering fidelity remain unverified.\n";
        report.close(); if(!report) throw std::runtime_error("Cannot write validation report");
        std::ofstream manifest(stage/"manifest.json",std::ios::binary);
        manifest<<std::setprecision(9)<<"{\"version\":1,\"checksumType\":\"fnv1a64\",\"vehicleChecksum\":"<<json::Quote(checksum(stage/"vehicle.json"))
                <<",\"profile\":"<<p.profile<<",\"longitudinalAxis\":"<<p.longitudinalAxis <<",\"name\":"<<json::Quote(p.name)<<",\"notes\":"<<json::Quote(p.notes)<<",\"components\":[";
        for(size_t i=0;i<p.components.size();++i) {
            if(i) manifest<<',';
            auto& c=p.components[i];
            // Geometry already contains the translation. Store a zero offset for reopening.
            manifest<<"{\"role\":"<<json::Quote(c.role)<<",\"enabled\":"<<(c.enabled?"true":"false")
                    <<",\"pivot\":["<<c.pivot[0]+c.translation[0]<<','<<c.pivot[1]+c.translation[1]<<','<<c.pivot[2]+c.translation[2]<<"]}";
        }
        manifest<<"],\"collision\":{\"enabled\":"<<(p.collisionEnabled?"true":"false")
                <<",\"low\":["<<p.collisionLow[0]<<','<<p.collisionLow[1]<<','<<p.collisionLow[2]
                <<"],\"high\":["<<p.collisionHigh[0]<<','<<p.collisionHigh[1]<<','<<p.collisionHigh[2]
                <<"],\"center\":["<<p.centerOfMass[0]<<','<<p.centerOfMass[1]<<','<<p.centerOfMass[2]<<"]},\"textures\":[";
        bool first=true;
        for(auto& entry:fs::directory_iterator(stage/"textures")) {
            if(!first) manifest<<','; first=false;
            manifest<<"{\"path\":"<<json::Quote((fs::path("textures")/entry.path().filename()).generic_u8string())
                    <<",\"checksum\":"<<json::Quote(checksum(entry.path()))<<"}";
        }
        manifest<<"]}"; manifest.close(); if(!manifest) throw std::runtime_error("Cannot write manifest");
        fs::rename(stage,destination);
    } catch(...) { std::error_code ec; fs::remove_all(stage,ec); throw; }
}
inline Project open(const fs::path& dir) {
    auto s=readText(dir/"manifest.json",8*1024*1024); auto m=json::Parser(s).Parse();
    if(m["version"].i32()!=1 || m["checksumType"].str()!="fnv1a64" || checksum(dir/"vehicle.json")!=m["vehicleChecksum"].str())
        throw std::runtime_error("Unsupported or damaged vehicle package");
    std::set<std::string> allowed;
    if(!m["textures"].isArr()) throw std::runtime_error("Invalid texture manifest");
    for(auto& t:m["textures"].arr) {
        auto rel=fs::u8path(t["path"].str());
        if(!safeRelative(rel) || rel.begin()==rel.end() || *rel.begin()!="textures" ||
           checksum(dir/rel)!=t["checksum"].str()) throw std::runtime_error("Invalid texture checksum or path");
        allowed.insert(rel.generic_u8string());
    }
    auto raw=readText(dir/"vehicle.json"); auto a=editor::ReadAsset(json::Parser(raw).Parse());
    for(auto& p:a.parts) for(auto* ref:{&p.textureReference,&p.normalTexture,&p.roughnessTexture,&p.metallicTexture}) {
        if(ref->empty() || ref->rfind("data:",0)==0) continue;
        auto rel=fs::u8path(*ref);
        if(!safeRelative(rel) || !allowed.count(rel.generic_u8string())) throw std::runtime_error("Unlisted texture");
        *ref=(fs::absolute(dir)/rel).u8string();
    }
    auto p=makeProject(std::move(a)); p.name=m["name"].str(); p.notes=m["notes"].str();
    p.profile=std::clamp(m["profile"].i32(0),0,6); p.longitudinalAxis=std::clamp(m["longitudinalAxis"].i32(1),0,1);
    auto& col=m["collision"]; p.collisionEnabled=col["enabled"].boolean();
    if(col.isObj()) for(int k=0;k<3;++k) {
        p.collisionLow[k]=(float)col["low"][(size_t)k].num(p.low[k]);
        p.collisionHigh[k]=(float)col["high"][(size_t)k].num(p.high[k]);
        p.centerOfMass[k]=(float)col["center"][(size_t)k].num(p.centerOfMass[k]);
        if(!std::isfinite(p.collisionLow[k]) || !std::isfinite(p.collisionHigh[k]) ||
           !std::isfinite(p.centerOfMass[k]) || p.collisionLow[k]>p.collisionHigh[k])
            throw std::runtime_error("Invalid collision bounds");
    }
    if(m["components"].size()!=p.components.size()) throw std::runtime_error("Invalid component manifest");
    for(size_t i=0;i<p.components.size();++i) {
        auto& c=p.components[i]; auto& v=m["components"][i]; c.role=v["role"].str("Unassigned"); c.enabled=v["enabled"].boolean(true);
        for(int k=0;k<3;++k) {c.pivot[k]=(float)v["pivot"][(size_t)k].num(); if(!std::isfinite(c.pivot[k])) throw std::runtime_error("Invalid pivot");}
    }
    return p;
}
}
