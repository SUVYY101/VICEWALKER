#pragma once
#include "safe_output.h"
#include "panel_layout.h"
#include "imgui.h"
#include <filesystem>
#include <fstream>
#include <sstream>

namespace panels {
inline std::filesystem::path LayoutFile() {
    const wchar_t* base=_wgetenv(L"LOCALAPPDATA");
    return (base?std::filesystem::path(base):std::filesystem::temp_directory_path()) /
        L"LeonidaWalker" / L"panel-layouts-v1.txt";
}
inline Layouts& State() {
    static Layouts layouts;
    static bool loaded=false;
    if(!loaded) {loaded=true; try {std::ifstream in(LayoutFile()); if(in) layouts.Read(in);} catch(...) {}}
    return layouts;
}
inline bool Save() {
    try {
        auto path=LayoutFile(); safe_output::directory(path.parent_path());
        std::ostringstream file; State().Write(file); if(!file) return false;
        safe_output::write(path,file.str(),true); return true;
    } catch(...) { return false; }
}
inline void Persist() {
    static std::string last;
    static double changed=-1;
    std::ostringstream out; State().Write(out);
    auto value=out.str();
    if(value!=last) {last=value; changed=ImGui::GetTime();}
    if(changed>=0 && ImGui::GetTime()-changed>1) {
        if(Save()) changed=-1;
    }
}
inline bool BeginSide(const char* id,float width,float height,Layout& p,bool left) {
    bool& closed=left?p.leftClosed:p.rightClosed;
    ImGui::BeginChild(id,ImVec2(width,height),ImGuiChildFlags_Borders);
    if(ImGui::SmallButton(closed?"+":"-")) closed=!closed;
    if(ImGui::IsItemHovered()) ImGui::SetTooltip(closed?"Expand panel":"Collapse panel");
    if(!closed) {ImGui::SameLine(); ImGui::TextUnformatted(left?"Browser":"Properties"); ImGui::Separator();}
    return !closed;
}
inline void EndSide() {ImGui::EndChild();}
// Call between child windows. The splitter occupies one line with the children.
inline void Gap(Layout& p,bool left) {
    if(p.focus) return;
    ImGui::SameLine(0,2);
    ImGui::InvisibleButton(left?"##panel-split-left":"##panel-split-right",ImVec2(5,ImGui::GetContentRegionAvail().y));
    if(ImGui::IsItemHovered() || ImGui::IsItemActive()) ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeEW);
    if(ImGui::IsItemActive()) {
        bool closed=left?p.leftClosed:p.rightClosed;
        if(!closed) {float& w=left?p.left:p.right; w=std::clamp(w+(left?1.f:-1.f)*ImGui::GetIO().MouseDelta.x,120.f,900.f);}
    }
    ImGui::SameLine(0,2);
}
inline float CenterWidth(const Layout& p,float right) {
    return std::max(1.f,ImGui::GetContentRegionAvail().x-(p.focus?0:right+9));
}
}
