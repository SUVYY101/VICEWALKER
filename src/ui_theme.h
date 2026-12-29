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
            bg=rgb(30,17,47); panel=rgb(46,25,67); field=rgb(23,13,36);
            border=rgb(96,53,112); hover=rgb(129,48,119); active=rgb(208,38,117);
            accent=rgb(255,92,184); selectedBg=rgb(118,39,97);
        } else if(theme==2) {
            bg=rgb(23,25,30); panel=rgb(34,38,46); field=rgb(17,19,24);
            border=rgb(62,70,82); hover=rgb(52,73,100); active=rgb(54,108,177);
            accent=rgb(104,180,255); selectedBg=rgb(39,72,110);
        } else {
            bg=rgb(12,30,36); panel=rgb(19,44,51); field=rgb(8,23,29);
            border=rgb(37,86,94); hover=rgb(29,105,111); active=rgb(16,144,145);
            accent=rgb(64,234,211); selectedBg=rgb(20,91,94);
        }
        c[ImGuiCol_WindowBg]=bg;
        for(int n:{ImGuiCol_ChildBg,ImGuiCol_PopupBg,ImGuiCol_MenuBarBg,ImGuiCol_Tab,ImGuiCol_TableHeaderBg}) c[n]=panel;
        for(int n:{ImGuiCol_Border,ImGuiCol_Separator,ImGuiCol_TableBorderStrong,ImGuiCol_TableBorderLight}) c[n]=border;
        for(int n:{ImGuiCol_FrameBg,ImGuiCol_ScrollbarBg}) c[n]=field;
        c[ImGuiCol_Text]=rgb(230,233,240);
        c[ImGuiCol_TextDisabled]=rgb(153,161,175);
        c[ImGuiCol_TitleBg]=bg;
        c[ImGuiCol_TitleBgActive]=panel;
        c[ImGuiCol_TitleBgCollapsed]=bg;
        c[ImGuiCol_TabDimmed]=panel;
        c[ImGuiCol_TabDimmedSelected]=selectedBg;
        c[ImGuiCol_ResizeGrip]=border;
        c[ImGuiCol_NavHighlight]=accent;
        c[ImGuiCol_DragDropTarget]=accent;
        for(int n:{ImGuiCol_Button,ImGuiCol_ScrollbarGrab}) c[n]=border;
        for(int n:{ImGuiCol_ButtonHovered,ImGuiCol_FrameBgHovered,ImGuiCol_HeaderHovered,ImGuiCol_TabHovered}) c[n]=hover;
        for(int n:{ImGuiCol_ButtonActive,ImGuiCol_FrameBgActive,ImGuiCol_HeaderActive,ImGuiCol_ScrollbarGrabActive,ImGuiCol_ResizeGripActive}) c[n]=active;
        c[ImGuiCol_ScrollbarGrabHovered]=hover;
        c[ImGuiCol_ResizeGripHovered]=hover;
        for(int n:{ImGuiCol_Header,ImGuiCol_TabSelected}) c[n]=selectedBg;
        for(int n:{ImGuiCol_CheckMark,ImGuiCol_SliderGrab,ImGuiCol_SliderGrabActive,ImGuiCol_TabSelectedOverline,ImGuiCol_PlotHistogram}) c[n]=accent;
        c[ImGuiCol_TextSelectedBg]=selectedBg;
        if(theme==1) {
            c[ImGuiCol_SliderGrab]=rgb(255,166,55);
            c[ImGuiCol_ScrollbarGrabActive]=rgb(255,166,55);
            c[ImGuiCol_PlotHistogram]=rgb(55,222,239);
        }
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

