#pragma once
#include "safe_output.h"
#include "imgui.h"
#include <algorithm>
#include <filesystem>
#include <fstream>

namespace ui_theme {
inline constexpr int Count=17;
inline const char* Name(int i) {
    static const char* names[]={"Original","Vice Neon","Modern Graphite","Ocean Teal",
        "Ocean Drive","Carbon Studio","Sunset Vice","Midnight Miami","Monochrome Pro","Cyber Lime","Electric Coral","Aurora Glass","Solar Flare","Candy Vapor","Cobalt Pulse","Tropical Punch","New Year Midnight"};
    return i>=0 && i<Count ? names[i] : "Original";
}
inline ImVec4 ThemeRgb(int r,int g,int b) { return ImVec4(r/255.f,g/255.f,b/255.f,1); }
struct Palette { ImVec4 bg,panel,field,border,hover,active,accent,selected; };
inline Palette BaseColors(int i) {
    auto c=ThemeRgb;
    switch(i) {
    case 1: return {c(30,17,47),c(46,25,67),c(23,13,36),c(96,53,112),c(129,48,119),c(208,38,117),c(255,92,184),c(118,39,97)};
    case 2: return {c(23,25,30),c(34,38,46),c(17,19,24),c(62,70,82),c(52,73,100),c(54,108,177),c(104,180,255),c(39,72,110)};
    case 3: return {c(12,30,36),c(19,44,51),c(8,23,29),c(37,86,94),c(29,105,111),c(16,144,145),c(64,234,211),c(20,91,94)};
    case 4: return {c(13,24,42),c(23,39,61),c(10,19,34),c(42,69,94),c(29,91,110),c(20,137,147),c(63,222,205),c(22,79,97)};
    case 5: return {c(21,23,27),c(33,36,42),c(15,17,20),c(58,65,75),c(42,72,109),c(35,107,194),c(83,166,255),c(32,61,96)};
    case 6: return {c(36,19,37),c(52,28,52),c(26,13,28),c(100,53,82),c(130,57,88),c(210,81,65),c(255,155,71),c(111,42,76)};
    case 7: return {c(15,14,31),c(27,24,51),c(10,10,24),c(60,48,99),c(69,50,127),c(75,65,193),c(104,152,255),c(51,40,107)};
    case 8: return {c(24,24,25),c(37,37,39),c(17,17,18),c(68,68,71),c(77,77,82),c(108,108,115),c(218,218,225),c(66,66,72)};
    case 9: return {c(15,23,20),c(26,37,31),c(10,17,14),c(49,74,55),c(62,99,55),c(91,145,45),c(167,235,73),c(47,79,43)};
    case 10: return {c(43,22,32),c(65,33,46),c(33,15,25),c(124,63,78),c(169,73,88),c(235,83,95),c(255,137,119),c(137,54,73)};
    case 11: return {c(15,37,43),c(23,56,64),c(10,27,34),c(44,100,111),c(32,132,137),c(14,173,161),c(102,255,210),c(24,109,112)};
    case 12: return {c(43,29,15),c(65,43,23),c(32,21,11),c(122,83,40),c(170,110,38),c(224,139,26),c(255,201,74),c(131,79,27)};
    case 13: return {c(39,21,55),c(58,32,79),c(28,14,43),c(109,65,139),c(157,65,160),c(214,57,151),c(255,121,218),c(121,48,124)};
    case 14: return {c(17,29,57),c(25,44,82),c(11,20,41),c(48,80,139),c(45,105,190),c(37,126,234),c(102,195,255),c(35,80,150)};
    case 15: return {c(28,32,40),c(40,48,60),c(19,24,32),c(62,91,108),c(23,131,153),c(10,167,182),c(255,146,79),c(23,99,125)};
    case 16: return {c(13,18,39),c(25,30,60),c(9,13,29),c(76,68,111),c(105,72,136),c(210,146,44),c(255,205,92),c(114,78,42)};
    default: return {c(23,25,30),c(34,38,46),c(17,19,24),c(62,70,82),c(52,73,100),c(54,108,177),c(104,180,255),c(39,72,110)};
    }
}
inline ImVec4 Vivid(ImVec4 color, float brightness, float saturation) {
    float h,s,v,r,g,b;
    ImGui::ColorConvertRGBtoHSV(color.x,color.y,color.z,h,s,v);
    ImGui::ColorConvertHSVtoRGB(h,std::clamp(s*saturation,0.f,1.f),
                               std::clamp(v*brightness,0.f,1.f),r,g,b);
    return ImVec4(r,g,b,color.w);
}
inline Palette Colors(int i) {
    auto p=BaseColors(i);
    if(i==0) return p;
    p.bg=Vivid(p.bg,1.12f,1.12f);
    p.panel=Vivid(p.panel,1.22f,1.22f);
    p.field=Vivid(p.field,1.10f,1.10f);
    p.border=Vivid(p.border,1.25f,1.25f);
    p.hover=Vivid(p.hover,1.22f,1.20f);
    p.active=Vivid(p.active,1.16f,1.15f);
    p.accent=Vivid(p.accent,1.08f,1.12f);
    p.selected=Vivid(p.selected,1.28f,1.20f);
    return p;
}
struct Settings {
    int selected=0;
    unsigned favorites=0;
    bool accentOverride=false, initialized=false, showEditor=false;
    ImVec4 customAccent=ThemeRgb(104,180,255);
    ImVec4 original[ImGuiCol_COUNT]{};
    static std::filesystem::path File() {
        const auto* base=_wgetenv(L"LOCALAPPDATA");
        return (base?std::filesystem::path(base):std::filesystem::temp_directory_path()) /
            L"ViceWalker" / L"ui-theme.ini";
    }
    void Apply(int theme) {
        if(!initialized || theme<0 || theme>=Count) return;
        selected=theme;
        auto* c=ImGui::GetStyle().Colors;
        std::copy(std::begin(original),std::end(original),c);
        if(theme==0 && !accentOverride) return;
        auto p=Colors(theme);
        if(accentOverride) p.accent=customAccent;
        if(theme!=0) {
            c[ImGuiCol_WindowBg]=p.bg;
            for(int n:{ImGuiCol_ChildBg,ImGuiCol_PopupBg,ImGuiCol_MenuBarBg,ImGuiCol_Tab,ImGuiCol_TableHeaderBg}) c[n]=p.panel;
            for(int n:{ImGuiCol_Border,ImGuiCol_Separator,ImGuiCol_TableBorderStrong,ImGuiCol_TableBorderLight}) c[n]=p.border;
            for(int n:{ImGuiCol_FrameBg,ImGuiCol_ScrollbarBg}) c[n]=p.field;
            c[ImGuiCol_Text]=ThemeRgb(230,233,240);
            c[ImGuiCol_TextDisabled]=ThemeRgb(153,161,175);
            c[ImGuiCol_TitleBg]=p.bg; c[ImGuiCol_TitleBgActive]=p.panel; c[ImGuiCol_TitleBgCollapsed]=p.bg;
            c[ImGuiCol_TabDimmed]=p.panel; c[ImGuiCol_TabDimmedSelected]=p.selected;
            c[ImGuiCol_ResizeGrip]=p.border;
            for(int n:{ImGuiCol_Button,ImGuiCol_ScrollbarGrab}) c[n]=p.border;
            for(int n:{ImGuiCol_ButtonHovered,ImGuiCol_FrameBgHovered,ImGuiCol_HeaderHovered,ImGuiCol_TabHovered}) c[n]=p.hover;
            for(int n:{ImGuiCol_ButtonActive,ImGuiCol_FrameBgActive,ImGuiCol_HeaderActive,ImGuiCol_ScrollbarGrabActive,ImGuiCol_ResizeGripActive}) c[n]=p.active;
            c[ImGuiCol_ScrollbarGrabHovered]=p.hover; c[ImGuiCol_ResizeGripHovered]=p.hover;
            for(int n:{ImGuiCol_Header,ImGuiCol_TabSelected}) c[n]=p.selected;
            c[ImGuiCol_TextSelectedBg]=p.selected;
        }
        for(int n:{ImGuiCol_NavHighlight,ImGuiCol_DragDropTarget,ImGuiCol_CheckMark,ImGuiCol_SliderGrab,
                   ImGuiCol_SliderGrabActive,ImGuiCol_TabSelectedOverline,ImGuiCol_PlotHistogram}) c[n]=p.accent;
        if(theme==16 && !accentOverride) {
            c[ImGuiCol_PlotHistogram]=ThemeRgb(77,226,235);
            c[ImGuiCol_ScrollbarGrabActive]=ThemeRgb(231,103,208);
        }
        if(theme==1 && !accentOverride) {
            c[ImGuiCol_SliderGrab]=ThemeRgb(255,166,55);
            c[ImGuiCol_ScrollbarGrabActive]=ThemeRgb(255,166,55);
            c[ImGuiCol_PlotHistogram]=ThemeRgb(55,222,239);
        }
    }
    void Init() {
        if(initialized) return;
        const auto& colors=ImGui::GetStyle().Colors;
        std::copy(std::begin(colors),std::end(colors),std::begin(original));
        initialized=true;
        try {
            std::ifstream f(File()); int v=-1, enabled=0;
            if(f>>v && v>=0 && v<Count) {
                if(f>>enabled>>customAccent.x>>customAccent.y>>customAccent.z>>favorites) {
                    accentOverride=enabled!=0;
                    customAccent.x=std::clamp(customAccent.x,0.f,1.f);
                    customAccent.y=std::clamp(customAccent.y,0.f,1.f);
                    customAccent.z=std::clamp(customAccent.z,0.f,1.f);
                }
                Apply(v);
            }
        } catch(...) {}
    }
    void Save() const {
        try {
            auto path=File(); safe_output::directory(path.parent_path());
            std::ostringstream f;
            f<<selected<<'\n'<<accentOverride<<' '<<customAccent.x<<' '<<customAccent.y<<' '<<customAccent.z<<' '<<favorites<<'\n';
            safe_output::write(path,f.str(),true);
        } catch(...) {}
    }
    void Select(int i) { Apply(i); Save(); }
};
inline Settings& Get() { static Settings s; return s; }
inline void Menu() {
    auto& s=Get();
    if(ImGui::BeginMenu("Theme")) {
        for(int i=0;i<Count;++i) if(ImGui::MenuItem(Name(i),nullptr,s.selected==i)) s.Select(i);
        ImGui::Separator();
        if(ImGui::BeginMenu("Favorites")) {
            bool any=false;
            for(int i=0;i<Count;++i) if(s.favorites & (1u<<i)) {
                any=true; if(ImGui::MenuItem(Name(i),nullptr,s.selected==i)) s.Select(i);
            }
            if(!any) ImGui::TextDisabled("Add favorites in Theme settings");
            ImGui::EndMenu();
        }
        if(ImGui::MenuItem("Theme settings...")) s.showEditor=true;
        ImGui::EndMenu();
    }
}
inline void DrawSettings() {
    auto& s=Get();
    if(s.showEditor) { ImGui::OpenPopup("Theme settings"); s.showEditor=false; }
    ImGui::SetNextWindowSize(ImVec2(460,420),ImGuiCond_Appearing);
    if(!ImGui::BeginPopupModal("Theme settings",nullptr,ImGuiWindowFlags_NoCollapse)) return;
    ImGui::TextUnformatted("Choose a palette to preview it immediately.");
    if(ImGui::BeginChild("palettes",ImVec2(0,245),ImGuiChildFlags_Borders)) {
        for(int i=0;i<Count;++i) {
            ImGui::PushID(i);
            bool fav=(s.favorites & (1u<<i))!=0;
            if(ImGui::Checkbox("##favorite",&fav)) { s.favorites^=1u<<i; s.Save(); }
            ImGui::SameLine();
            if(ImGui::Selectable(Name(i),s.selected==i,0,ImVec2(175,0))) s.Select(i);
            auto p=Colors(i);
            int swatchId=0;
            for(auto color:{p.bg,p.panel,p.hover,p.accent}) {
                ImGui::PushID(swatchId++);
                ImGui::SameLine();
                ImGui::ColorButton("##swatch",color,ImGuiColorEditFlags_NoTooltip,ImVec2(16,16));
                ImGui::PopID();
            }
            ImGui::PopID();
        }
    }
    ImGui::EndChild();
    ImGui::TextDisabled("Check a palette to add it to Favorites.");
    bool changed=ImGui::Checkbox("Custom accent",&s.accentOverride);
    ImGui::BeginDisabled(!s.accentOverride);
    changed|=ImGui::ColorEdit3("Accent",&s.customAccent.x);
    ImGui::EndDisabled();
    if(changed) { s.Apply(s.selected); s.Save(); }
    if(ImGui::Button("Reset accent")) { s.accentOverride=false; s.Apply(s.selected); s.Save(); }
    ImGui::SameLine();
    if(ImGui::Button("Close")) ImGui::CloseCurrentPopup();
    ImGui::EndPopup();
}
}