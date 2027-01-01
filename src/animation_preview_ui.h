#pragma once
#include "animation_preview.h"
#include "imgui.h"

// An original procedural fixture. No game animation or model resources are read.
namespace animation_preview_ui {
inline bool& Open() { static bool open=false; return open; }
inline void Draw() {
    if(!Open()) return;
    ImGui::SetNextWindowSize(ImVec2(760,570),ImGuiCond_FirstUseEver);
    if(!ImGui::Begin("Original animation preview",&Open())) { ImGui::End(); return; }
    static animation_preview::Transport transport;
    static bool orbit=true;
    static float cameraYaw=25;
    using namespace animation_preview;
    static const std::vector<Bone> bones=[] {
        std::vector<Bone> b(5);
        b[1].parent=0; b[1].bind.translation={0,0,1.1};
        b[2].parent=1; b[2].bind.translation={-.65,0,.2};
        b[3].parent=1; b[3].bind.translation={.65,0,.2};
        b[4].parent=1; b[4].bind.translation={0,0,.65};
        return b;
    }();
    static const std::array<Clip,2> clips=[] {
        std::array<Clip,2> c;
        for(int actor=0;actor<2;++actor) {
            c[actor].duration=4;
            for(int arm=2;arm<=3;++arm) {
                Track track; track.bone=arm;
                for(int k=0;k<=4;++k) {
                    Transform t=bones[arm].bind;
                    double angle=std::sin((k*1.57079632679)+(actor?1.57079632679:0))*(arm==2?1:-1)*.9;
                    t.rotation={0,std::sin(angle/2),0,std::cos(angle/2)};
                    track.keys.push_back({double(k),t});
                }
                c[actor].tracks.push_back(track);
            }
        }
        return c;
    }();
    transport.Advance(ImGui::GetIO().DeltaTime,4);
    if(ImGui::Button(transport.playing?"Pause":"Play")) transport.playing=!transport.playing;
    ImGui::SameLine();
    if(ImGui::Button("Previous frame")) transport.Step(-1,30,4);
    ImGui::SameLine();
    if(ImGui::Button("Next frame")) transport.Step(1,30,4);
    ImGui::SameLine(); ImGui::Checkbox("Loop",&transport.loop);
    float position=(float)transport.position;
    if(ImGui::SliderFloat("Timeline",&position,0,4,"%.3f s")) { transport.playing=false; transport.Seek(position,4); }
    float speed=(float)transport.speed;
    if(ImGui::SliderFloat("Speed",&speed,.25f,2,"%.2fx")) transport.speed=speed;
    ImGui::Checkbox("Animate camera",&orbit);
    if(!orbit) ImGui::SliderFloat("Camera angle",&cameraYaw,-180,180,"%.0f deg");
    ImGui::TextDisabled("Original two-actor skeletal fixture | 30 fps stepping | no native animation decoding");
    ImVec2 size=ImGui::GetContentRegionAvail();
    size.x=std::max(size.x,40.f); size.y=std::max(size.y,80.f);
    ImVec2 p=ImGui::GetCursorScreenPos();
    ImGui::InvisibleButton("animation-canvas",size);
    auto* dl=ImGui::GetWindowDrawList();
    dl->PushClipRect(p,ImVec2(p.x+size.x,p.y+size.y),true);
    dl->AddRectFilled(p,ImVec2(p.x+size.x,p.y+size.y),IM_COL32(19,26,37,255),8);
    float angle=(orbit?float(25+35*std::sin(transport.position*1.57079632679)):cameraYaw)*.01745329252f;
    float cs=std::cos(angle), sn=std::sin(angle), scale=std::min(size.x/6,size.y/3.1f);
    auto project=[&](Vec3 v) {
        double x=v[0]*cs-v[1]*sn, depth=v[0]*sn+v[1]*cs;
        return ImVec2(p.x+size.x*.5f+float(x)*scale,p.y+size.y*.79f-float(v[2]-.22*depth)*scale);
    };
    for(int i=-4;i<=4;++i) {
        dl->AddLine(project({double(i),-4,0}),project({double(i),4,0}),IM_COL32(55,69,85,255));
        dl->AddLine(project({-4,double(i),0}),project({4,double(i),0}),IM_COL32(55,69,85,255));
    }
    auto bind=Pose(Clip{4,{}},bones,0,false);
    for(int actor=0;actor<2;++actor) {
        auto pose=Pose(clips[actor],bones,transport.position,false);
        std::vector<Matrix> skin;
        if(!SkinMatrices(bind,pose,skin)) continue;
        auto point=[&](int bone,Vec3 v) {
            Vec3 out{}; SkinPoint(v,{{std::size_t(bone),1}},skin,out);
            out[0]+=actor?1.35:-1.35; return project(out);
        };
        ImU32 color=actor?IM_COL32(255,177,80,255):IM_COL32(84,196,255,255);
        const Vec3 joint[]={{0,0,0},{0,0,1.1},{-.65,0,1.3},{.65,0,1.3},{0,0,1.75}};
        const int parent[]={-1,0,1,1,1};
        for(int i=1;i<5;++i) {
            dl->AddLine(point(parent[i],joint[parent[i]]),point(i,joint[i]),color,5);
            dl->AddCircleFilled(point(i,joint[i]),6,color);
        }
        // Endpoints are skinned to each arm, so the animated joint rotation
        // remains visible even with the camera held stationary.
        for(int arm=2;arm<=3;++arm) {
            double side=arm==2?-1:1;
            Vec3 hand={side*1.15,0,1.0};
            auto wrist=point(arm,hand);
            dl->AddLine(point(arm,joint[arm]),wrist,color,4);
            dl->AddCircleFilled(wrist,5,color);
        }
        dl->AddCircle(point(4,{0,0,1.9}),std::max(5.f,scale*.17f),color,24,3);
        dl->AddCircleFilled(point(0,joint[0]),6,color);
    }
    dl->PopClipRect();
    ImGui::End();
}
}
