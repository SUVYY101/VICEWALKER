#pragma once
#include "imgui.h"
#include <algorithm>
#include <filesystem>
#include <fstream>

namespace ui_theme {
inline const char* Name(int i) {
    static const char* names[]={"Original", "Vice Neon", "Modern Graphite", "Ocean Teal"};
    return names[i];
}
struct Settings {
    int selected=0;
    ImVec4 original[ImGuiCol_COUNT]{};
    bool initialized=false;
    static std::filesystem::path File() {
        const auto* base=_wgetenv(L"LOCALAPPDATA");
        return (base?std::filesystem::path(base):std::filesystem::temp_directory_path()) /
            L"ViceWalker" / L"ui-theme.ini";
    }
    void Apply(int theme) {
        if(!initialized || theme<0 || theme>3) return;
        selected=theme;
        auto* c=ImGui::GetStyle().Colors;
        std::copy(std::begin(original),std::end(original),c);
        if(theme==0) return;
        auto rgb=[](int r,int g,int b) {return ImVec4(r/255.f,g/255.f,b/255.f,1);};
        ImVec4 bg, panel, field, border, hover, active, accent, selectedBg;
        if(theme==1) {
            bg=rgb(23,16,36); panel=rgb(35,24,49); field=rgb(18,13,29);
            border=rgb(71,48,85); hover=rgb(82,43,92); active=rgb(175,39,111);
            accent=rgb(255,82,176); selectedBg=rgb(91,37,81);
        } else if(theme==2) {
            bg=rgb(25,26,28); panel=rgb(35,37,40); field=rgb(21,22,24);
            border=rgb(57,60,65); hover=rgb(53,58,65); active=rgb(62,102,146);
            accent=rgb(121,184,255); selectedBg=rgb(46,64,83);
        } else {
            bg=rgb(15,27,32); panel=rgb(23,39,45); field=rgb(12,23,28);
            border=rgb(42,67,75); hover=rgb(36,76,83); active=rgb(28,118,123);
            accent=rgb(74,214,196); selectedBg=rgb(29,77,79);
        }
        c[ImGuiCol_WindowBg]=bg;
        for(int n:{ImGuiCol_ChildBg,ImGuiCol_PopupBg,ImGuiCol_MenuBarBg,ImGuiCol_Tab,ImGuiCol_TableHeaderBg}) c[n]=panel;
        for(int n:{ImGuiCol_Border,ImGuiCol_Separator,ImGuiCol_TableBorderStrong,ImGuiCol_TableBorderLight}) c[n]=border;
        for(int n:{ImGuiCol_FrameBg,ImGuiCol_ScrollbarBg}) c[n]=field;
        for(int n:{ImGuiCol_Button,ImGuiCol_ScrollbarGrab}) c[n]=border;
        for(int n:{ImGuiCol_ButtonHovered,ImGuiCol_FrameBgHovered,ImGuiCol_HeaderHovered,ImGuiCol_TabHovered}) c[n]=hover;
        for(int n:{ImGuiCol_ButtonActive,ImGuiCol_FrameBgActive,ImGuiCol_HeaderActive,ImGuiCol_ScrollbarGrabActive}) c[n]=active;
        for(int n:{ImGuiCol_Header,ImGuiCol_TabSelected}) c[n]=selectedBg;
        for(int n:{ImGuiCol_CheckMark,ImGuiCol_SliderGrab,ImGuiCol_TabSelectedOverline,ImGuiCol_PlotHistogram}) c[n]=accent;
    }
    void Init() {
        if(initialized) return;
        const auto& colors=ImGui::GetStyle().Colors;
        std::copy(std::begin(colors),std::end(colors),std::begin(original));
        initialized=true;
        try {
            std::ifstream f(File()); int v=-1;
            if(f>>v && v>=0 && v<4) Apply(v);
        } catch(...) {}
    }
    void Save() const {
        try {
            auto path=File(); std::filesystem::create_directories(path.parent_path());
            std::ofstream f(path,std::ios::trunc); f<<selected<<'\n';
        } catch(...) {}
    }
};
inline Settings& Get() { static Settings s; return s; }
inline void Menu() {
    auto& s=Get();
    if(ImGui::BeginMenu("Theme")) {
        for(int i=0;i<4;++i) if(ImGui::MenuItem(Name(i),nullptr,s.selected==i)) {s.Apply(i); s.Save();}
        ImGui::EndMenu();
    }
}
}
