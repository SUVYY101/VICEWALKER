#include "vehicle_porter.h"
#include "vehicle_porter_analysis.h"
#include "vehicle_porter_zip.h"
#include <iostream>
#include <chrono>
using namespace porter;
static void check(bool b,const char* msg) { if(!b) throw std::runtime_error(msg); }
template<class F> static void rejects(F f,const char* msg) {
    try {f();} catch(const std::exception&) {return;} throw std::runtime_error(msg);
}
static void zipFixture(const fs::path& path,const char* name) {
    mz_zip_archive zip{}; check(mz_zip_writer_init_heap(&zip,0,0)!=0,"ZIP writer");
    const char data[]="v 0 0 0\nv 1 0 0\nv 0 1 0\nf 1 2 3\n";
    check(mz_zip_writer_add_mem(&zip,name,data,sizeof(data)-1,MZ_BEST_COMPRESSION)!=0,"ZIP add");
    void* buffer=nullptr; size_t size=0;
    check(mz_zip_writer_finalize_heap_archive(&zip,&buffer,&size)!=0,"ZIP finalize");
    mz_zip_writer_end(&zip);
    std::ofstream f(path,std::ios::binary); f.write((const char*)buffer,size); mz_free(buffer);
}
int main(int argc,char** argv) {
    auto dir=fs::temp_directory_path()/("vw-porter-test-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    try {
        fs::create_directories(dir);
        std::atomic_bool cancel{false};
        zipFixture(dir/"valid.zip","car/model.obj"); fs::create_directory(dir/"unzipped");
        auto models=extractVehicleZip(dir/"valid.zip",dir/"unzipped",cancel);
        check(models.size()==1 && fs::is_regular_file(models[0]),"ZIP extraction");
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
        {std::ofstream f(dir/"car.obj"); f<<"mtllib paint.mtl\nv 0 0 0\nv 1 0 0\nv 0 1 0\nusemtl Glass\nf 1 2 3\n";}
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
        p.collisionEnabled=true; p.name="Fixture";
        save(p,dir/"car.vwvehicle");
        auto q=open(dir/"car.vwvehicle");
        check(q.name=="Fixture" && q.collisionEnabled && q.components.size()==1 && q.profile==3 && q.longitudinalAxis==0,"Manifest round trip");
        check(q.original.parts[0].vertices[0].position==a.parts[0].vertices[0].position,"Baked transform");
        check(validate(q).empty(),"Packaged texture");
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
