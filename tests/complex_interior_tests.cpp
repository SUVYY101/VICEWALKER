#include "editor_project.h"
#include "resource_validation.h"
#include <chrono>
#include <iostream>

int main() {
    namespace fs=std::filesystem;
    auto check=[](bool ok,const char* message) { if(!ok) throw std::runtime_error(message); };
    auto dir=fs::temp_directory_path()/("vw-interior-fixture-"+std::to_string(
        std::chrono::steady_clock::now().time_since_epoch().count()));
    try {
        check(fs::create_directory(dir),"create fixture directory");
        auto asset=std::make_shared<editor::ModelAsset>();
        asset->id="panel"; asset->name="Original panel"; asset->source="procedural fixture";
        editor::AssetPart part; part.material="warm enamel";
        part.baseColor={.8f,.3f,.1f,1}; part.metallic=.25f; part.roughness=.4f;
        part.vertices={{{-1,0,0},{0,-1,0},{0,0}},{{1,0,0},{0,-1,0},{1,0}},
                       {{1,0,2},{0,-1,0},{1,1}},{{-1,0,2},{0,-1,0},{0,1}}};
        part.indices={0,1,2,0,2,3}; asset->parts.push_back(part);
        auto glb=dir/"panel.glb", obj=dir/"panel.obj", file=dir/"fixture.lwproj";
        editor::ExportGlb(*asset,glb); editor::ExportObj(*asset,obj);
        check(!editor::ImportModel(glb,"glb").parts.empty(),"GLB round trip");
        check(!editor::ImportModel(obj,"obj").parts.empty(),"OBJ round trip");
        editor::Project p; p.assets.push_back(asset);
        editor::Archetype archetype; archetype.id="panel"; archetype.name="Panel"; archetype.model="project://panel";
        p.archetypes.push_back(archetype);
        editor::Interior in; in.id="suite"; in.name="Three-room suite";
        for(int i=0;i<3;++i) {
            editor::Room r; r.id="room"+std::to_string(i); r.name=r.id; r.local[3]=float(i*4);
            r.lightIntensity=2; r.lightColor={1,.7f,.4f}; in.rooms.push_back(r);
        }
        for(int i=0;i<2;++i) {
            editor::Portal door; door.id="door"+std::to_string(i);
            door.front=in.rooms[i].id; door.back=in.rooms[i+1].id;
            float x=2+4.f*i;
            door.vertices={editor::Vec{x,-1,0},editor::Vec{x,1,0},editor::Vec{x,1,2},editor::Vec{x,-1,2}};
            in.portals.push_back(door);
        }
        in.sets={"Evening","Day"}; check(editor::ValidInterior(in),"interior validity");
        p.interiors.push_back(in);
        for(int i=0;i<3;++i) {
            editor::Item item; item.path="project://panel"; item.archetype="panel";
            item.interior="suite"; item.room=in.rooms[i].id; item.entitySet=i?"Evening":"Day";
            item.matrix=editor::Identity(); item.matrix[3]=float(i*4);
            p.items.push_back(item);
        }
        editor::Collision collision; collision.name="suite floor"; collision.geometry=editor::CollisionBox(12,4,.2f);
        collision.interior="suite"; collision.room="room1"; p.collisions.push_back(collision);
        editor::MapCollection map; map.id="suite-map"; map.name="Suite"; map.entities={0,1,2}; p.maps.push_back(map);
        p.Checkpoint(); p.items[1].hidden=true; p.Undo();
        check(!p.items[1].hidden,"undo"); p.Redo(); check(p.items[1].hidden,"redo");
        std::string error; check(p.Save(file,error),"save");
        std::ifstream input(file,std::ios::binary);
        std::string data((std::istreambuf_iterator<char>(input)),{}); input.close();
        auto reopened=editor::Project::Parse(data);
        check(reopened.interiors.size()==1 && reopened.interiors[0].rooms.size()==3 &&
              reopened.interiors[0].portals.size()==2 && reopened.collisions.size()==1 &&
              reopened.assets.size()==1 && reopened.maps.size()==1 && reopened.items[1].hidden,"reopen");
        check(editor::ValidInterior(reopened.interiors[0]),"reopened interior validity");
        for(auto f:{glb,obj,dir/"panel.mtl",file}) fs::remove(f);
        fs::remove(dir);
        std::cout<<"Complex original interior fixture passed\n"; return 0;
    } catch(const std::exception& e) {
        std::cerr<<e.what()<<" (fixture retained at "<<dir.string()<<")\n"; return 1;
    }
}
