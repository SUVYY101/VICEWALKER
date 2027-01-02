#include "vehicle_porter.h"
#include "vehicle_porter_analysis.h"
#include "vehicle_porter_rig.h"
#include "vehicle_porter_zip.h"
#include <iostream>
#include <chrono>
using namespace porter;
static void check(bool b,const char* msg) { if(!b) throw std::runtime_error(msg); }
template<class F> static void rejects(F f,const char* msg) {
    try {f();} catch(const std::exception&) {return;} throw std::runtime_error(msg);
}
static void zipFixture(const fs::path& path,std::initializer_list<const char*> names) {
    mz_zip_archive zip{}; check(mz_zip_writer_init_heap(&zip,0,0)!=0,"ZIP writer");
    const char data[]="v 0 0 0\nv 1 0 0\nv 0 1 0\nf 1 2 3\n";
    for(auto name:names)
        check(mz_zip_writer_add_mem(&zip,name,data,sizeof(data)-1,MZ_BEST_COMPRESSION)!=0,"ZIP add");
    void* buffer=nullptr; size_t size=0;
    check(mz_zip_writer_finalize_heap_archive(&zip,&buffer,&size)!=0,"ZIP finalize");
    mz_zip_writer_end(&zip);
    std::ofstream f(path,std::ios::binary); f.write((const char*)buffer,size); mz_free(buffer);
}
static void zipFixture(const fs::path& path,const char* name) {zipFixture(path,{name});}
int main(int argc,char** argv) {
    auto dir=fs::temp_directory_path()/("vw-porter-test-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    try {
        fs::create_directories(dir);
        if(argc==3 && std::string(argv[1])=="--native-roundtrip") {
            auto native=fs::absolute(fs::u8path(argv[2]));
            auto raw=readText(native/"lod-high.json");
            auto asset=editor::ReadAsset(json::Parser(raw).Parse());
            for(auto& part:asset.parts) for(auto* ref:{&part.textureReference,&part.normalTexture})
                if(!ref->empty()) {auto rel=fs::u8path(*ref); check(safeRelative(rel),"Native texture path"); *ref=(native/rel).u8string();}
            auto project=makeProject(std::move(asset)); project.nativeDirectory=native;
            save(project,dir/"round.vwvehicle");
            auto reopened=open(dir/"round.vwvehicle");
            check(reopened.original.parts.size()==project.original.parts.size(),"Native part count round trip");
            check(validate(reopened).empty() && fs::exists(reopened.nativeDirectory/"native.json"),"Native project reopened");
            std::cout<<"Native round trip: "<<reopened.original.parts.size()<<" surfaces\n";
            for(const auto& lod:reopened.nativeLods) {
                auto preview=loadLod(reopened.nativeDirectory,lod.second);
                check(!preview.original.parts.empty() && validate(preview).empty(),"Native LOD project references");
                std::cout<<"Native LOD "<<lod.first<<": "<<preview.original.parts.size()<<" surfaces\n";
            }
            fs::remove_all(dir); return 0;
        }
        std::atomic_bool cancel{false};
        zipFixture(dir/"valid.zip","car/model.obj"); fs::create_directory(dir/"unzipped");
        auto models=extractVehicleZip(dir/"valid.zip",dir/"unzipped",cancel);
        check(models.size()==1 && fs::is_regular_file(models[0]),"ZIP extraction");
        rejects([&]{extractVehicleZip(dir/"valid.zip",dir/"unzipped",cancel);},"Nonempty extraction directory rejected");
        zipFixture(dir/"native.zip",{"car/car.yft","car/car_hi.yft","car/car.ytd"});
        fs::create_directory(dir/"native-zip");
        auto nativeModels=extractVehicleZip(dir/"native.zip",dir/"native-zip",cancel);
        check(nativeModels.size()==2 && selectImportModel(nativeModels).filename()=="car.yft",
              "Native ZIP discovers base YFT and keeps high variant and textures");
        check(fs::is_regular_file(dir/"native-zip"/"car"/"car.ytd"),"Native ZIP texture retained");
        check(selectImportModel({dir/"car.yft",dir/"car_hi.yft"})==dir/"car.yft","Native folder pair selects base");
        rejects([&]{selectImportModel({dir/"car.yft",dir/"other.yft"});},"Ambiguous native vehicles rejected");
        rejects([&]{selectImportModel({dir/"car.yft",dir/"car.obj"});},"Ambiguous model formats rejected");
        zipFixture(dir/"tuning.zip",{"nested/car.yft","nested/car_hi.yft","nested/car.ytd","nested/car_bonnet_a.yft"});
        fs::create_directory(dir/"tuning");
        auto tuning=extractVehicleZip(dir/"tuning.zip",dir/"tuning",cancel);
        check(selectImportModel(tuning).filename()=="car.yft","Tuning bundle selects unique dictionary-backed base");
        zipFixture(dir/"mixed.zip",{"vehicle/car.yft","vehicle/car.ytd","vehicle/tuning/car_hood.yft",
            "vehicle/tuning/car_bumper.yft","replace/other.yft","replace/other.ytd"});
        fs::create_directory(dir/"mixed");
        auto mixed=extractVehicleZip(dir/"mixed.zip",dir/"mixed",cancel);
        check(selectImportModel(mixed).filename()=="car.yft","Tuning bundle beside replacement");
        zipFixture(dir/"unsafe.zip","../outside.obj"); fs::create_directory(dir/"unsafe");
        rejects([&]{extractVehicleZip(dir/"unsafe.zip",dir/"unsafe",cancel);},"ZIP traversal rejected");
        cancel=true;
        rejects([&]{extractVehicleZip(dir/"valid.zip",dir/"unsafe",cancel);},"ZIP cancellation");
        cancel=false;
        if(argc==4 && std::string(argv[1])=="--stress-fixtures") {
            std::vector<fs::path> files;
            for(auto& e:fs::directory_iterator(fs::u8path(argv[2]))) if(e.path().extension()==".obj") files.push_back(e.path());
            check(!files.empty(),"No fixtures");
            auto until=std::chrono::steady_clock::now()+std::chrono::seconds(std::max(1,std::atoi(argv[3])));
            size_t count=0;
            do {
                for(auto& file:files) {
                    auto p=makeProject(editor::ImportModel(file,"stress"));
                    save(p,dir/"round.vwvehicle");
                    auto q=open(dir/"round.vwvehicle");
                    check(validate(q).empty(),"Reopened fixture validation");
                    fs::remove_all(dir/"round.vwvehicle"); ++count;
                }
            } while(std::chrono::steady_clock::now()<until);
            fs::remove_all(dir); std::cout<<"Fixture imports and reopen cycles: "<<count<<"\n"; return 0;
        }
        {std::ofstream f(dir/"paint.mtl"); f<<"newmtl Glass\nKd 0.2 0.4 0.7\nd 0.5\nmap_Kd glass.png\n";}
        {std::ofstream f(dir/"glass.png",std::ios::binary); f<<"fixture texture bytes";}
        {std::ofstream f(dir/"car.obj"); f<<"mtllib paint.mtl\nv 0 0 0\nv 1 0 0\nv 0 1 1\nusemtl Glass\nf 1 2 3\n";}
        auto p=makeProject(editor::ImportModel(dir/"car.obj","fixture"));
        check(p.original.parts.size()==1 && p.original.parts[0].indices.size()==3,"OBJ import");
        check(p.components[0].role=="Unassigned","No inferred role for unknown material");
        p.components[0].translation={1,2,3}; p.components[0].rotation={0,0,90};
        auto a=converted(p);
        check(std::abs(a.parts[0].vertices[0].position[0]-2)<.001f,"Transform pivot");
        check(validate(p).empty(),"Valid dependencies");
        editor::ExportGlb(a,dir/"roundtrip.glb");
        auto glb=editor::ImportModel(dir/"roundtrip.glb","roundtrip");
        check(!glb.parts.empty() && glb.parts[0].indices.size()==3,"GLB round trip");
        auto analysisProject=p; p.profile=3; p.longitudinalAxis=0;
        analysisProject.components[0].role="Front wheel"; analysisProject.components[0].pivot={2,0,0};
        auto analysis=porter_analysis::analyze(analysisProject,3,0);
        check(!analysis.hasWheelbase && !analysis.missing.empty(),"Incomplete motorcycle analysis");
        check(porter_analysis::suggestProfile(analysisProject)==3,"Role-based class suggestion");
        auto two=analysisProject; two.components.push_back(two.components[0]);
        two.components.back().role="Rear wheel"; two.components.back().pivot={-1,0,0};
        auto measured=porter_analysis::analyze(two,3,0);
        check(measured.hasWheelbase && std::abs(measured.wheelbase-3)<.001f,"Wheelbase measurement");
        check(!porter_analysis::analyze(two,4,0).hasWheelbase,"Boat excludes wheelbase");
        p.components[0].role="Unassigned";
        p.fitScale={1.2f,1.1f,1.f};
        p.collisionEnabled=true; p.name="Fixture";
        fs::create_directory(dir/"native-source");
        {std::ofstream f(dir/"native-source"/"native.json"); f<<"{\"warnings\":[\"Unresolved test texture\"]}";}
        {std::ofstream f(dir/"native-source"/"lod-low.json"); f<<"{}";}
        p.nativeDirectory=dir/"native-source";
        save(p,dir/"car.vwvehicle");
        auto q=open(dir/"car.vwvehicle");
        check(q.name=="Fixture" && q.collisionEnabled && q.components.size()==1 && q.profile==3 && q.longitudinalAxis==0,"Manifest round trip");
        check(q.original.parts[0].vertices[0].position==p.original.parts[0].vertices[0].position,"Source geometry remains editable");
        check(q.components[0].rotation==p.components[0].rotation && q.components[0].translation==p.components[0].translation,"Component transform round trip");
        check(q.fitScale==p.fitScale && converted(q).parts[0].vertices[0].position==converted(p).parts[0].vertices[0].position,"Fitted geometry round trip");
        auto refs=porter_analysis::references(p,dir);
        check(refs.size()==1 && refs[0].distance<.0001f,"Measured reference ranking");
        std::vector<porter_native_rig::Bone> bones(2);
        bones[0].translation={1,0,0}; bones[1].parent=0; bones[1].translation={0,2,0};
        check(porter_native_rig::origin(bones,1)==Vec({1,2,0}),"Composed bone pivot");
        bones[0].parent=1;
        rejects([&]{porter_native_rig::origin(bones,1);},"Cyclic bone hierarchy rejected");
        check(porter_native_rig::suggestedRole("wheel_lf")=="Front left wheel","Native role suggestion");
        auto hinges=p;
        hinges.components[0].role="Door";
        hinges.components.push_back(hinges.components[0]);
        hinges.components.back().role="Chassis";
        hinges.components.back().rotation={1,2,3};
        hinges.original.parts.push_back(hinges.original.parts[0]);
        hinges.original.parts[0].componentName="door_test";
        hinges.original.parts[1].componentName="body_test";
        check(porter_native_rig::setAllHinges(hinges,2,45)==1,"Mapped hinge count");
        check(hinges.components[0].rotation[2]==45 && hinges.components[1].rotation==Vec({1,2,3}),"Hinge isolation");
        check(porter_native_rig::setAllHinges(hinges,2,0)==1 && hinges.components[0].rotation==Vec({0,0,0}),"Close mapped hinges");
        check(porter_analysis::profiles().size()==11,"Vehicle class profiles");
        check(validate(q).empty(),"Packaged texture");
        check(!q.nativeDirectory.empty() && fs::exists(q.nativeDirectory/"lod-low.json") && q.nativeWarnings.size()==1,"Native sidecar round trip");
        {std::ofstream f(q.nativeDirectory/"unlisted.json"); f<<"{}";}
        rejects([&]{open(dir/"car.vwvehicle");},"Unindexed native sidecar rejected");
        fs::remove(q.nativeDirectory/"unlisted.json");
        check(!safeRelative("textures/a.png:stream") && !safeRelative("textures/NUL.png") &&
              !safeRelative("textures/trailing. ") && !safeRelative("textures/../a.png"),"Unsafe portable path rejected");
        rejects([&]{packageFile(dir,"glass.png",1);},"Package size checked before checksum");
        rejects([&]{checksum(dir/"glass.png",1);},"Checksum size budget");
        rejects([&]{readText(dir/"glass.png",1);},"Project text size budget");
        {
            std::error_code ec;
            fs::create_symlink(dir/"glass.png",q.nativeDirectory/"linked.png",ec);
            if(!ec) {
                rejects([&]{packageFile(dir/"car.vwvehicle",fs::path("native")/"linked.png");},"Linked project file rejected");
                fs::remove(q.nativeDirectory/"linked.png");
            } else std::cout<<"Symlink fixture unavailable: "<<ec.message()<<"\n";
        }
        {std::ofstream f(q.nativeDirectory/"lod-low.json",std::ios::app); f<<"broken";}
        rejects([&]{open(dir/"car.vwvehicle");},"Native sidecar corruption detected");
        {std::ofstream f(q.nativeDirectory/"lod-low.json"); f<<"{}";}
        rejects([&]{save(p,dir/"car.vwvehicle");},"Overwrite prevented");
        {std::ofstream f(dir/"car.vwvehicle"/"vehicle.json",std::ios::app); f<<"corrupt";}
        rejects([&]{open(dir/"car.vwvehicle");},"Corruption detected");
        fs::remove(dir/"glass.png");
        check(!validate(p).empty(),"Missing texture detected");
        check(!safeRelative("../outside") && !safeRelative(fs::absolute(dir)) && safeRelative("textures/a.png"),"Path validation");
        {std::ofstream f(dir/"bad.obj"); f<<"v 0 0 0\nf 1 2 3\n";}
        rejects([&]{editor::ImportModel(dir/"bad.obj","bad");},"Malformed geometry rejected");
        if(argc>1) {
            auto until=std::chrono::steady_clock::now()+std::chrono::seconds(std::max(1,std::atoi(argv[1])));
            size_t count=0;
            do {
                auto repeated=makeProject(editor::ImportModel(dir/"car.obj","stress"));
                auto moved=converted(repeated); editor::ValidateAsset(moved);
                ++count;
            } while(std::chrono::steady_clock::now()<until);
            std::cout<<"Repeated imports: "<<count<<"\n";
        }
        fs::remove_all(dir);
        std::cout<<"Vehicle Porter tests passed\n"; return 0;
    } catch(const std::exception& e) {
        std::error_code ec; fs::remove_all(dir,ec); std::cerr<<e.what()<<"\n"; return 1;
    }
}
