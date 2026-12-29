#include "editor_project.h"
#include <iostream>
#include <iterator>
namespace fs=std::filesystem;
static void check(bool ok,const char* why) {if(!ok) throw std::runtime_error(why);}
int main(int argc,char** argv) {
    try {
        if(argc!=3) throw std::runtime_error("usage: probe original.obj new-output-directory");
        fs::path dir=argv[2];
        check(!fs::exists(dir),"output directory already exists");
        fs::create_directories(dir);
        auto cube=editor::ImportModel(argv[1],"original-cube");
        check(cube.parts.size()==1 && cube.parts[0].indices.size()==36,"cube geometry");
        editor::Project project;
        project.assets.push_back(std::make_shared<editor::ModelAsset>(cube));
        editor::Item item; item.path="project://original-cube"; item.matrix=editor::Identity();
        item.archetype="original-cube-type"; project.items.push_back(item);
        editor::Archetype arch; arch.id="original-cube-type"; arch.name="Original cube";
        arch.model=item.path; arch.boundsMin={-.5f,-.5f,-.5f}; arch.boundsMax={.5f,.5f,.5f};
        arch.sphereRadius=.8660254f; project.archetypes.push_back(arch);
        std::string error;
        check(project.Save(dir/"cube.lwproj",error),error.c_str());
        std::ifstream in(dir/"cube.lwproj",std::ios::binary);
        std::string text((std::istreambuf_iterator<char>(in)),{});
        auto reopened=editor::Project::Parse(text);
        check(reopened.assets.size()==1 && reopened.items.size()==1 &&
              reopened.archetypes.size()==1,"project round trip");
        editor::ExportGlb(*reopened.assets[0],dir/"cube.glb");
        auto glb=editor::ImportModel(dir/"cube.glb","reimport");
        check(glb.parts.size()==1 && glb.parts[0].indices.size()==36,"GLB round trip");
        std::cout<<"PASS: original cube -> project -> reopened project -> GLB -> reimport\n";
        std::cout<<"Native conversion and runtime validation were not attempted.\n";
        return 0;
    } catch(const std::exception& e) {std::cerr<<e.what()<<'\n'; return 1;}
}
