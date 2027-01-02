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
    fs::path nativeDirectory; std::vector<std::string> nativeWarnings; std::vector<std::pair<std::string,std::string>> nativeLods;
    editor::ModelAsset original;
    std::vector<Component> components;
    std::vector<editor::AssetPart> materials;
    Vec fitScale{1,1,1}; std::string name, notes; int profile=0, longitudinalAxis=1; Vec low{}, high{}, collisionLow{}, collisionHigh{}, centerOfMass{}; bool collisionEnabled=false;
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
            for(int k=0;k<3;++k) {v.position[k]*=p.fitScale[k]; v.normal[k]/=p.fitScale[k];}
            float length=std::sqrt(v.normal[0]*v.normal[0]+v.normal[1]*v.normal[1]+v.normal[2]*v.normal[2]);
            if(length>1e-8f) for(auto& x:v.normal) x/=length;
        }
    }
    editor::ValidateAsset(a); return a;
}
struct FitMeasurements {
    Vec dimensions{};
    float wheelbase=0, frontTrack=0, rearTrack=0, frontRadius=0, rearRadius=0, clearance=0;
    bool wheels=false, frontPair=false, rearPair=false, clearanceKnown=false;
};
inline FitMeasurements measure(const Project& p) {
    FitMeasurements m;
    for(int k=0;k<3;++k) m.dimensions[k]=(p.high[k]-p.low[k])*p.fitScale[k];
    int axis=std::clamp(p.longitudinalAxis,0,1), lateral=1-axis;
    struct Wheel {bool found=false; Vec center{}; float radius=0;};
    Wheel fl,fr,rl,rr,front,rear;
    for(size_t i=0;i<p.components.size();++i) {
        auto& c=p.components[i]; if(!c.enabled) continue;
        Wheel* w=nullptr;
        if(c.role=="Front left wheel") w=&fl;
        else if(c.role=="Front right wheel") w=&fr;
        else if(c.role=="Rear left wheel") w=&rl;
        else if(c.role=="Rear right wheel") w=&rr;
        else if(c.role=="Front wheel") w=&front;
        else if(c.role=="Rear wheel") w=&rear;
        if(!w || w->found) continue;
        w->found=true; w->center=c.pivot;
        for(int k=0;k<3;++k) w->center[k]=(w->center[k]+c.translation[k])*p.fitScale[k];
        // Wheel radius is estimated from the source surface bounds about the
        // mapped pivot. A multi-surface wheel needs a shared component role.
        if(i<p.original.parts.size()) for(auto& v:p.original.parts[i].vertices) {
            float dx=(v.position[axis]-c.pivot[axis])*p.fitScale[axis], dz=(v.position[2]-c.pivot[2])*p.fitScale[2];
            w->radius=std::max(w->radius,std::sqrt(dx*dx+dz*dz));
        }
    }
    auto distance=[&](const Wheel& a,const Wheel& b,int k){return std::abs(a.center[k]-b.center[k]);};
    m.frontPair=fl.found && fr.found; m.rearPair=rl.found && rr.found;
    if(m.frontPair) {m.frontTrack=distance(fl,fr,lateral); front=fl; front.center[axis]=(fl.center[axis]+fr.center[axis])*.5f; front.radius=std::max(fl.radius,fr.radius);}
    if(m.rearPair) {m.rearTrack=distance(rl,rr,lateral); rear=rl; rear.center[axis]=(rl.center[axis]+rr.center[axis])*.5f; rear.radius=std::max(rl.radius,rr.radius);}
    m.wheels=front.found && rear.found;
    if(m.wheels) {m.wheelbase=distance(front,rear,axis); m.frontRadius=front.radius; m.rearRadius=rear.radius;
        m.clearance=std::max(0.f,p.low[2]-std::min(front.center[2]-front.radius,rear.center[2]-rear.radius)); m.clearanceKnown=true;}
    return m;
}
inline float fitDistance(const FitMeasurements& a,const FitMeasurements& b) {
    float sum=0; int count=0;
    auto add=[&](float x,float y){if(x>0 && y>0) {sum+=std::abs(x-y)/std::max(x,y); ++count;}};
    for(int k=0;k<3;++k) add(a.dimensions[k],b.dimensions[k]);
    if(a.wheels && b.wheels) {add(a.wheelbase,b.wheelbase); add(a.frontRadius,b.frontRadius); add(a.rearRadius,b.rearRadius);}
    if(a.frontPair && b.frontPair) add(a.frontTrack,b.frontTrack);
    if(a.rearPair && b.rearPair) add(a.rearTrack,b.rearTrack);
    return count?sum/count:1.f;
}
// FNV-1a is an integrity check, not a security signature.
inline constexpr uintmax_t packageFileLimit=256ull*1024*1024;
inline std::string checksum(const fs::path& path,uintmax_t limit=packageFileLimit) {
    if(!fs::is_regular_file(path) || fs::file_size(path)>limit)
        throw std::runtime_error("Invalid or oversized project file");
    std::ifstream f(path,std::ios::binary); if(!f) throw std::runtime_error("Cannot read file for checksum");
    uint64_t h=14695981039346656037ull; char b[65536];
    uintmax_t total=0;
    while(f) {
        f.read(b,sizeof b);
        total+=static_cast<uintmax_t>(f.gcount());
        if(total>limit) throw std::runtime_error("Project file exceeds size limit");
        for(std::streamsize i=0;i<f.gcount();++i) {h^=(unsigned char)b[i]; h*=1099511628211ull;}
    }
    if(f.bad()) throw std::runtime_error("Checksum read failed");
    std::ostringstream s; s<<std::hex<<std::setw(16)<<std::setfill('0')<<h; return s.str();
}
inline bool safeRelative(const fs::path& p) {
    if(p.empty() || p.is_absolute() || p.has_root_name() || p.has_root_directory()) return false;
    for(auto& c:p) {
        auto s=c.u8string();
        if(s.empty() || s==".." || s=="." || s.back()=='.' || s.back()==' ' ||
           s.find_first_of(":\\<>|\"?*")!=std::string::npos ||
           std::any_of(s.begin(),s.end(),[](unsigned char ch){return ch<32;})) return false;
        for(auto& ch:s) ch=(char)std::tolower((unsigned char)ch);
        auto stem=s.substr(0,s.find('.'));
        if(stem=="con" || stem=="prn" || stem=="aux" || stem=="nul" ||
           (stem.size()==4 && (stem.substr(0,3)=="com" || stem.substr(0,3)=="lpt") &&
            stem[3]>='1' && stem[3]<='9')) return false;
    }
    return true;
}
// The selected directory is the trust boundary. Reject symlinks inside it,
// directory junctions which resolve outside it, and non-regular package files.
inline fs::path packageFile(const fs::path& dir,const fs::path& relative,uintmax_t limit=packageFileLimit) {
    if(!safeRelative(relative)) throw std::runtime_error("Invalid package path");
    auto root=fs::canonical(dir);
    auto path=root;
    for(const auto& part:relative) {
        path/=part;
        if(fs::is_symlink(fs::symlink_status(path))) throw std::runtime_error("Linked package file");
    }
    auto resolved=fs::canonical(path);
    if(std::mismatch(root.begin(),root.end(),resolved.begin(),resolved.end()).first!=root.end() ||
       !fs::is_regular_file(resolved) || fs::file_size(resolved)>limit)
        throw std::runtime_error("Invalid or oversized project file");
    return resolved;
}
inline std::string readText(const fs::path& p,size_t limit=256ull*1024*1024) {
    if(!fs::is_regular_file(p)) throw std::runtime_error("Not a regular project file");
    auto length=fs::file_size(p);
    if(length>limit) throw std::runtime_error("Project file exceeds size limit");
    std::ifstream f(p,std::ios::binary); if(!f) throw std::runtime_error("Cannot open project");
    std::string bytes((size_t)length,'\0');
    if(!f.read(bytes.data(),(std::streamsize)bytes.size()) || f.peek()!=std::char_traits<char>::eof() || f.bad())
        throw std::runtime_error("Project file changed or could not be read");
    return bytes;
}
template<class J> inline void readLods(Project& p,const J& meta) {
    if(!meta["lods"].isArr()) return;
    for(auto& lod:meta["lods"].arr) {
        auto file=lod["file"].str();
        if(!safeRelative(fs::u8path(file)) || fs::u8path(file).has_parent_path()) throw std::runtime_error("Invalid LOD path");
        p.nativeLods.emplace_back(lod["level"].str(),file);
    }
}
inline Project loadLod(const fs::path& dir,const std::string& file) {
    auto relative=fs::u8path(file);
    if(!safeRelative(relative) || relative.has_parent_path()) throw std::runtime_error("Invalid LOD path");
    auto raw=readText(packageFile(dir,relative));
    auto a=editor::ReadAsset(json::Parser(raw).Parse());
    for(auto& part:a.parts) for(auto* ref:{&part.textureReference,&part.normalTexture,&part.roughnessTexture,&part.metallicTexture}) {
        if(ref->empty()) continue;
        auto rel=fs::u8path(*ref);
        if(!safeRelative(rel) || rel.has_parent_path()) throw std::runtime_error("Invalid LOD texture path");
        *ref=packageFile(dir,rel).u8string();
    }
    return makeProject(std::move(a));
}
inline std::vector<std::string> validate(const Project& p) {
    std::vector<std::string> issues;
    for(float x:p.fitScale) if(!std::isfinite(x) || x<.01f || x>100.f) issues.push_back("Invalid fit scale");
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
        // Store untransformed geometry so component edits remain reversible.
        for(size_t i=0;i<assetData.parts.size();++i) assetData.parts[i].vertices=p.original.parts[i].vertices;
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
        if(!p.nativeDirectory.empty()) {
            fs::create_directory(stage/"native");
            std::ofstream nativeIndex(stage/"native-checksums.json",std::ios::binary);
            nativeIndex<<"[";
            bool firstNative=true;
            for(auto& entry:fs::directory_iterator(p.nativeDirectory)) {
                if(!entry.is_regular_file() || entry.is_symlink()) continue;
                auto filename=entry.path().filename();
                fs::copy_file(entry.path(),stage/"native"/filename);
                if(!firstNative) nativeIndex<<",";
                firstNative=false;
                nativeIndex<<"{\"file\":"<<json::Quote(filename.u8string())<<",\"checksum\":"<<json::Quote(checksum(stage/"native"/filename))<<"}";
            }
            nativeIndex<<"]"; nativeIndex.close();
            if(!nativeIndex) throw std::runtime_error("Cannot write native resource index");
        }
        std::ofstream manifest(stage/"manifest.json",std::ios::binary);
        manifest<<std::setprecision(9)<<"{\"nativeChecksum\":"<<json::Quote(p.nativeDirectory.empty()?"":checksum(stage/"native-checksums.json"))<<",\"version\":2,\"checksumType\":\"fnv1a64\",\"vehicleChecksum\":"<<json::Quote(checksum(stage/"vehicle.json"))
                <<",\"profile\":"<<p.profile<<",\"longitudinalAxis\":"<<p.longitudinalAxis <<",\"name\":"<<json::Quote(p.name)<<",\"notes\":"<<json::Quote(p.notes)<<",\"components\":[";
        for(size_t i=0;i<p.components.size();++i) {
            if(i) manifest<<',';
            auto& c=p.components[i];
            manifest<<"{\"role\":"<<json::Quote(c.role)<<",\"enabled\":"<<(c.enabled?"true":"false")
                    <<",\"pivot\":["<<c.pivot[0]<<','<<c.pivot[1]<<','<<c.pivot[2]<<"],\"translation\":["
                    <<c.translation[0]<<','<<c.translation[1]<<','<<c.translation[2]<<"],\"rotation\":["
                    <<c.rotation[0]<<','<<c.rotation[1]<<','<<c.rotation[2]<<"]}";
        }
        auto fit=measure(p);
        manifest<<R"(],"fit":{"dimensions":[)"<<fit.dimensions[0]<<','<<fit.dimensions[1]<<','<<fit.dimensions[2]
                <<R"(],"wheels":)"<<(fit.wheels?"true":"false")<<R"(,"frontPair":)"<<(fit.frontPair?"true":"false")
                <<R"(,"rearPair":)"<<(fit.rearPair?"true":"false")<<R"(,"wheelbase":)"<<fit.wheelbase
                <<R"(,"frontTrack":)"<<fit.frontTrack<<R"(,"rearTrack":)"<<fit.rearTrack
                <<R"(,"frontRadius":)"<<fit.frontRadius<<R"(,"rearRadius":)"<<fit.rearRadius<<"}";
        manifest<<R"(,"fitScale":[)"<<p.fitScale[0]<<','<<p.fitScale[1]<<','<<p.fitScale[2]<<"]";
        manifest<<",\"collision\":{\"enabled\":"<<(p.collisionEnabled?"true":"false")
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
    auto s=readText(packageFile(dir,"manifest.json",8*1024*1024),8*1024*1024); auto m=json::Parser(s).Parse();
    auto vehicle=packageFile(dir,"vehicle.json");
    if((m["version"].i32()!=1 && m["version"].i32()!=2) || m["checksumType"].str()!="fnv1a64" || checksum(vehicle)!=m["vehicleChecksum"].str())
        throw std::runtime_error("Unsupported or damaged vehicle package");
    std::set<std::string> allowed;
    if(!m["textures"].isArr()) throw std::runtime_error("Invalid texture manifest");
    for(auto& t:m["textures"].arr) {
        auto rel=fs::u8path(t["path"].str());
        if(!safeRelative(rel) || rel.begin()==rel.end() || *rel.begin()!="textures" ||
           checksum(packageFile(dir,rel))!=t["checksum"].str() ||
           !allowed.insert(rel.generic_u8string()).second) throw std::runtime_error("Invalid texture checksum or path");
    }
    auto raw=readText(vehicle); auto a=editor::ReadAsset(json::Parser(raw).Parse());
    for(auto& p:a.parts) for(auto* ref:{&p.textureReference,&p.normalTexture,&p.roughnessTexture,&p.metallicTexture}) {
        if(ref->empty() || ref->rfind("data:",0)==0) continue;
        auto rel=fs::u8path(*ref);
        if(!safeRelative(rel) || !allowed.count(rel.generic_u8string())) throw std::runtime_error("Unlisted texture");
        *ref=packageFile(dir,rel).u8string();
    }
    auto p=makeProject(std::move(a));
    auto nativeChecksum=m["nativeChecksum"].str();
    if(!nativeChecksum.empty()) {
        auto index=packageFile(dir,"native-checksums.json",8*1024*1024);
        if(checksum(index,8*1024*1024)!=nativeChecksum) throw std::runtime_error("Invalid native resource index");
        auto text=readText(index,8*1024*1024); auto entries=json::Parser(text).Parse();
        if(!entries.isArr()) throw std::runtime_error("Invalid native resource list");
        std::set<std::string> nativeFiles;
        for(auto& item:entries.arr) {
            auto rel=fs::u8path(item["file"].str());
            if(!safeRelative(rel) || rel.has_parent_path() ||
               !nativeFiles.insert(rel.generic_u8string()).second ||
               checksum(packageFile(dir,fs::path("native")/rel))!=item["checksum"].str())
                throw std::runtime_error("Invalid native resource");
        }
        if(!nativeFiles.count("native.json")) throw std::runtime_error("Missing native metadata in index");
        p.nativeDirectory=fs::absolute(dir)/"native";
        for(auto& entry:fs::directory_iterator(p.nativeDirectory))
            if(!entry.is_regular_file() || entry.is_symlink() ||
               !nativeFiles.count(entry.path().filename().generic_u8string()))
                throw std::runtime_error("Unlisted native resource");
        auto nativeText=readText(packageFile(dir,fs::path("native")/"native.json",8*1024*1024),8*1024*1024);
        auto nativeMeta=json::Parser(nativeText).Parse();
        readLods(p,nativeMeta);
        for(auto& lod:p.nativeLods)
            if(!nativeFiles.count(lod.second)) throw std::runtime_error("Unlisted native LOD");
        if(nativeMeta["warnings"].isArr()) for(auto& w:nativeMeta["warnings"].arr) p.nativeWarnings.push_back(w.str());
    }
    p.name=m["name"].str(); p.notes=m["notes"].str();
    p.profile=std::clamp(m["profile"].i32(0),0,10); p.longitudinalAxis=std::clamp(m["longitudinalAxis"].i32(1),0,1);
    if(m["version"].i32()==2 && m["fitScale"].isArr()) for(int k=0;k<3;++k) {
        p.fitScale[k]=(float)m["fitScale"][(size_t)k].num(1);
        if(!std::isfinite(p.fitScale[k]) || p.fitScale[k]<.01f || p.fitScale[k]>100.f) throw std::runtime_error("Invalid fit scale");
    }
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
        if(m["version"].i32()==2) for(int k=0;k<3;++k) {
            c.translation[k]=(float)v["translation"][(size_t)k].num();
            c.rotation[k]=(float)v["rotation"][(size_t)k].num();
            if(!std::isfinite(c.translation[k]) || !std::isfinite(c.rotation[k])) throw std::runtime_error("Invalid component transform");
        }
    }
    return p;
}
}
