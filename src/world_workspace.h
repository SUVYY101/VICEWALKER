// World workspace layout. Docked panels share the main window's render surface.
#pragma once
#include "safe_output.h"
#include <sstream>
namespace world_workspace {
struct Panel {
    int dock=0; // 0 left, 1 right, 2 floating
    ImVec2 pos={100,100}, size={340,500};
    bool apply=false;
};
struct Layout {
    Panel panels[2]={{0},{1}};
    float left=300,right=350;
    bool collapsed[2]={false,false};
    bool focus=false,loaded=false;
    static std::filesystem::path File(bool session=false) {
        const wchar_t* base=_wgetenv(L"LOCALAPPDATA");
        return (base?std::filesystem::path(base):std::filesystem::temp_directory_path()) /
            L"LeonidaWalker" / (session?L"world-workspace-session.ini":L"world-workspace.ini");
    }
    void Dock(int panel,int side) {
        if(side==2) collapsed[panel]=false;
        if(side<2 && panels[1-panel].dock==side) panels[1-panel].dock=panels[panel].dock;
        if(side==2 && panels[panel].dock!=2) panels[panel].apply=true;
        panels[panel].dock=side;
    }
    bool Load(bool session=false) {
        try {
            std::ifstream in(File(session)); int version=0,f=0;
            Layout q;
            if(!(in>>version>>q.left>>q.right>>f) || (version!=1 && version!=2)) return false;
            for(auto& p:q.panels) if(!(in>>p.dock>>p.pos.x>>p.pos.y>>p.size.x>>p.size.y) ||
                p.dock<0 || p.dock>2 || !std::isfinite(p.pos.x) || !std::isfinite(p.pos.y) ||
                !std::isfinite(p.size.x) || !std::isfinite(p.size.y)) return false;
            if(!std::isfinite(q.left) || !std::isfinite(q.right) ||
               (q.panels[0].dock==q.panels[1].dock && q.panels[0].dock!=2)) return false;
            q.left=std::clamp(q.left,180.f,700.f); q.right=std::clamp(q.right,220.f,800.f);
            for(auto& p:q.panels) {
                p.apply=true;
                auto display=ImGui::GetIO().DisplaySize;
                p.size.x=std::clamp(p.size.x,120.f,std::max(120.f,display.x));
                p.size.y=std::clamp(p.size.y,80.f,std::max(80.f,display.y));
                p.pos.x=std::clamp(p.pos.x,0.f,std::max(0.f,display.x-80));
                p.pos.y=std::clamp(p.pos.y,0.f,std::max(0.f,display.y-40));
            }
            if(version>=2) {
                int a=0,b=0; if(!(in>>a>>b)) return false;
                q.collapsed[0]=a!=0; q.collapsed[1]=b!=0;
            }
            q.focus=f!=0; q.loaded=true; *this=q; return true;
        } catch(...) {return false;}
    }
    bool Save(bool session=false) {
        try {
            auto file=File(session); safe_output::directory(file.parent_path());
            std::ostringstream out;
            out<<"2 "<<left<<' '<<right<<' '<<focus<<'\n';
            for(auto& p:panels) out<<p.dock<<' '<<p.pos.x<<' '<<p.pos.y<<' '<<p.size.x<<' '<<p.size.y<<'\n';
            out<<collapsed[0]<<' '<<collapsed[1]<<'\n';
            if(!out) return false; safe_output::write(file,out.str(),true); return true;
        } catch(...) {return false;}
    }
};
inline Layout& Get() {
    static Layout layout;
    static bool tried=false;
    if(!tried) {tried=true; if(!layout.Load(true)) layout.Load();}
    return layout;
}
inline void SaveSessionWhenIdle() {
    auto& q=Get();
    std::ostringstream state;
    state<<q.left<<' '<<q.right<<' '<<q.focus;
    state<<' '<<q.collapsed[0]<<' '<<q.collapsed[1];
    for(const auto& p:q.panels)
        state<<' '<<p.dock<<' '<<p.pos.x<<' '<<p.pos.y<<' '<<p.size.x<<' '<<p.size.y;
    static std::string previous;
    static double changed=0;
    auto value=state.str();
    if(value!=previous) {previous=std::move(value); changed=ImGui::GetTime();}
    if(changed>0 && ImGui::GetTime()-changed>1) {
        q.Save(true); changed=0;
    }
}
inline const char* Name(int i) {return i==0?"Project hierarchy":"Properties";}
inline void Rail(int i) {
    auto& q=Get();
    ImGui::PushID(i);
    if(ImGui::Button(q.panels[i].dock==0?">":"<",ImVec2(-1,ImGui::GetFrameHeight()))) q.collapsed[i]=false;
    if(ImGui::IsItemHovered()) ImGui::SetTooltip("Expand %s",Name(i));
    ImGui::PopID();
}
inline void Header(int i) {
    auto& q=Get();
    ImGui::PushID(i);
    ImVec2 a=ImGui::GetCursorScreenPos();
    ImVec2 b(a.x+ImGui::GetContentRegionAvail().x,a.y+ImGui::GetFrameHeight());
    auto* draw=ImGui::GetWindowDrawList();
    const ImVec4 panel=ImGui::GetStyle().Colors[ImGuiCol_ChildBg];
    const ImVec4 selected=ImGui::GetStyle().Colors[ImGuiCol_Header];
    ImVec4 shade((panel.x+selected.x)*.5f,(panel.y+selected.y)*.5f,
                 (panel.z+selected.z)*.5f,1);
    draw->AddRectFilled(a,b,ImGui::GetColorU32(shade),3.f);
    draw->AddRectFilled(a,ImVec2(a.x+3,b.y),ImGui::GetColorU32(ImGuiCol_CheckMark),2.f);
    ImGui::SetCursorScreenPos(ImVec2(a.x+8,a.y));
    ImGui::PushStyleColor(ImGuiCol_Text,ImGui::GetColorU32(ImGuiCol_Text));
    ImGui::Selectable(Name(i),false,ImGuiSelectableFlags_AllowOverlap,ImVec2(0,ImGui::GetFrameHeight()));
    ImGui::PopStyleColor();
    if(ImGui::BeginDragDropSource()) {
        ImGui::SetDragDropPayload("WORLD_PANEL",&i,sizeof i);
        ImGui::TextUnformatted(Name(i)); ImGui::EndDragDropSource();
    }
    if(ImGui::BeginDragDropTarget()) {
        if(const auto* p=ImGui::AcceptDragDropPayload("WORLD_PANEL")) {
            int other=*(const int*)p->Data;
            if(other!=i && q.panels[i].dock<2) q.Dock(other,q.panels[i].dock);
        }
        ImGui::EndDragDropTarget();
    }
    if(ImGui::BeginPopupContextItem("panelmenu")) {
        if(ImGui::MenuItem("Collapse panel",nullptr,false,q.panels[i].dock<2)) q.collapsed[i]=true;
        if(ImGui::MenuItem("Dock left",nullptr,q.panels[i].dock==0)) q.Dock(i,0);
        if(ImGui::MenuItem("Dock right",nullptr,q.panels[i].dock==1)) q.Dock(i,1);
        if(ImGui::MenuItem("Float panel",nullptr,q.panels[i].dock==2)) {
            q.panels[i].pos=ImGui::GetMousePos(); q.panels[i].size=ImVec2(340,500);
            q.Dock(i,2);
        }
        ImGui::EndPopup();
    }
    if(q.panels[i].dock<2) {
        auto next=ImGui::GetCursorScreenPos();
        ImGui::SetCursorScreenPos(ImVec2(b.x-ImGui::GetFrameHeight(),a.y));
        if(ImGui::SmallButton("-##collapse")) q.collapsed[i]=true;
        if(ImGui::IsItemHovered()) ImGui::SetTooltip("Collapse panel");
        ImGui::SetCursorScreenPos(next);
    }
    ImGui::PopID(); ImGui::Separator();
}
inline void Menu() {
    auto& q=Get(); static const char* message="";
    if(ImGui::Button("Workspace")) ImGui::OpenPopup("workspace");
    if(ImGui::BeginPopup("workspace")) {
        ImGui::MenuItem("Focus viewport","F11",&q.focus);
        if(ImGui::MenuItem("Save layout")) message=q.Save()?"Layout saved":"Could not save layout";
        if(ImGui::MenuItem("Restore saved layout")) message=q.Load()?"Layout restored":"Could not load saved layout";
        if(ImGui::MenuItem("Default layout")) {q=Layout{}; message="Default layout restored";}
        ImGui::Separator();
        for(int i=0;i<2;++i) {
            ImGui::PushID(i);
            if(ImGui::BeginMenu(Name(i))) {
                ImGui::MenuItem("Collapsed",nullptr,&q.collapsed[i],q.panels[i].dock<2);
                if(ImGui::MenuItem("Dock left")) q.Dock(i,0);
                if(ImGui::MenuItem("Dock right")) q.Dock(i,1);
                if(ImGui::MenuItem("Float")) q.Dock(i,2);
                ImGui::EndMenu();
            }
            ImGui::PopID();
        }
        ImGui::TextDisabled("%s",message);
        ImGui::EndPopup();
    }
    if(!ImGui::GetIO().WantTextInput && ImGui::IsKeyPressed(ImGuiKey_F11,false)) q.focus=!q.focus;
}
inline void Splitter(const char* id,float& width,float sign,float maxWidth,float minWidth) {
    ImGui::InvisibleButton(id,ImVec2(5,ImGui::GetContentRegionAvail().y));
    if(ImGui::IsItemHovered() || ImGui::IsItemActive()) ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeEW);
    if(ImGui::IsItemHovered() || ImGui::IsItemActive()) {
        auto a=ImGui::GetItemRectMin(), b=ImGui::GetItemRectMax();
        ImGui::GetWindowDrawList()->AddRectFilled(ImVec2(a.x+1,a.y),ImVec2(b.x-1,b.y),
            ImGui::GetColorU32(ImGuiCol_CheckMark),2);
    }
    if(ImGui::IsItemActive()) width=std::clamp(width+sign*ImGui::GetIO().MouseDelta.x,minWidth,std::max(minWidth,maxWidth));
}
template<class Draw> inline void Floating(Draw draw) {
    auto& q=Get(); if(q.focus) return;
    for(int i=0;i<2;++i) if(q.panels[i].dock==2) {
        auto& p=q.panels[i]; ImGui::SetNextWindowPos(p.pos,p.apply?ImGuiCond_Always:ImGuiCond_Once);
        ImGui::SetNextWindowSize(p.size,p.apply?ImGuiCond_Always:ImGuiCond_Once);
        bool open=true;
        std::string title=std::string(Name(i))+"###floating-world-"+std::to_string(i);
        bool visible=ImGui::Begin(title.c_str(),&open); p.apply=false;
        if(visible) {
            p.pos=ImGui::GetWindowPos(); p.size=ImGui::GetWindowSize();
            draw(i);
        }
        ImGui::End(); if(!open) q.Dock(i,i);
    }
}
}

