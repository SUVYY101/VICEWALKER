// World workspace layout. Docked panels share the main window's render surface.
#pragma once
namespace world_workspace {
struct Panel {
    int dock=0; // 0 left, 1 right, 2 floating
    ImVec2 pos={100,100}, size={340,500};
    bool apply=false;
};
struct Layout {
    Panel panels[2]={{0},{1}};
    float left=300,right=350;
    bool focus=false,loaded=false;
    static std::filesystem::path File() {
        const wchar_t* base=_wgetenv(L"LOCALAPPDATA");
        return (base?std::filesystem::path(base):std::filesystem::temp_directory_path()) /
            L"LeonidaWalker" / L"world-workspace.ini";
    }
    void Dock(int panel,int side) {
        if(side<2 && panels[1-panel].dock==side) panels[1-panel].dock=panels[panel].dock;
        if(side==2 && panels[panel].dock!=2) panels[panel].apply=true;
        panels[panel].dock=side;
    }
    void Load() {
        try {
            std::ifstream in(File()); int version=0,f=0;
            Layout q;
            if(!(in>>version>>q.left>>q.right>>f) || version!=1) return;
            for(auto& p:q.panels) if(!(in>>p.dock>>p.pos.x>>p.pos.y>>p.size.x>>p.size.y) ||
                p.dock<0 || p.dock>2 || !std::isfinite(p.pos.x) || !std::isfinite(p.pos.y) ||
                !std::isfinite(p.size.x) || !std::isfinite(p.size.y)) return;
            if(!std::isfinite(q.left) || !std::isfinite(q.right) ||
               (q.panels[0].dock==q.panels[1].dock && q.panels[0].dock!=2)) return;
            q.left=std::clamp(q.left,180.f,700.f); q.right=std::clamp(q.right,220.f,800.f);
            for(auto& p:q.panels) p.apply=true;
            q.focus=f!=0; q.loaded=true; *this=q;
        } catch(...) {}
    }
    bool Save() {
        try {
            auto file=File(); std::filesystem::create_directories(file.parent_path());
            std::ofstream out(file,std::ios::trunc);
            out<<"1 "<<left<<' '<<right<<' '<<focus<<'\n';
            for(auto& p:panels) out<<p.dock<<' '<<p.pos.x<<' '<<p.pos.y<<' '<<p.size.x<<' '<<p.size.y<<'\n';
            out.close(); return !!out;
        } catch(...) {return false;}
    }
};
inline Layout& Get() {
    static Layout layout;
    static bool tried=false;
    if(!tried) {tried=true; layout.Load();}
    return layout;
}
inline const char* Name(int i) {return i==0?"Project hierarchy":"Properties";}
inline void Header(int i) {
    auto& q=Get();
    ImGui::PushID(i);
    ImVec2 a=ImGui::GetCursorScreenPos();
    ImVec2 b(a.x+ImGui::GetContentRegionAvail().x,a.y+ImGui::GetFrameHeight());
    auto* draw=ImGui::GetWindowDrawList();
    draw->AddRectFilled(a,b,ImGui::GetColorU32(ImGuiCol_Header),3.f);
    draw->AddRectFilled(a,ImVec2(a.x+3,b.y),ImGui::GetColorU32(ImGuiCol_CheckMark),2.f);
    ImGui::PushStyleColor(ImGuiCol_Text,ImGui::GetColorU32(ImGuiCol_Text));
    ImGui::Selectable(Name(i),false,ImGuiSelectableFlags_None,ImVec2(0,ImGui::GetFrameHeight()));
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
        if(ImGui::MenuItem("Dock left",nullptr,q.panels[i].dock==0)) q.Dock(i,0);
        if(ImGui::MenuItem("Dock right",nullptr,q.panels[i].dock==1)) q.Dock(i,1);
        if(ImGui::MenuItem("Float panel",nullptr,q.panels[i].dock==2)) {
            q.panels[i].pos=ImGui::GetMousePos(); q.panels[i].size=ImVec2(340,500);
            q.Dock(i,2);
        }
        ImGui::EndPopup();
    }
    ImGui::PopID(); ImGui::Separator();
}
inline void Menu() {
    auto& q=Get(); static const char* message="";
    if(ImGui::Button("Workspace")) ImGui::OpenPopup("workspace");
    if(ImGui::BeginPopup("workspace")) {
        ImGui::MenuItem("Focus viewport","F11",&q.focus);
        if(ImGui::MenuItem("Save layout")) message=q.Save()?"Layout saved":"Could not save layout";
        if(ImGui::MenuItem("Restore saved layout")) {q.Load(); message="Layout loaded if available";}
        if(ImGui::MenuItem("Default layout")) {q=Layout{}; message="Default layout restored";}
        ImGui::Separator();
        for(int i=0;i<2;++i) {
            ImGui::PushID(i);
            if(ImGui::BeginMenu(Name(i))) {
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

