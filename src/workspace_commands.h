#pragma once
#include <array>
#include <cctype>
#include <string>
#include <string_view>

namespace commands {
enum class Id { Textures, Archives, World, Model, Vehicles, Clothes, Open, Folder, SavePng, Exit, Interiors, Collision, Focus, ResetLayout, NewProject, OpenProject, SaveProject, SaveProjectAs, Undo, Redo, Duplicate, Remove, Move, Rotate, Scale, Palette, Documentation, Changelog, Limitations, Showroom, ShowroomCamera, ShowroomLighting, ShowroomMaterials, HeroA, HeroB, HeroDetail, ShowroomSave, ShowroomDefaults, Animation, Media };
struct Command { Id id; const char* label; const char* group; const char* keywords; };
inline constexpr std::array<Command, 40> List = {{
    {Id::Textures, "TTPF Textures", "Workspace", "texture image inspector"},
    {Id::Archives, "RPF9 Archives", "Workspace", "files browser"},
    {Id::World, "World", "Workspace", "map editor"},
    {Id::Model, "Model", "Workspace", "mesh viewer"},
    {Id::Vehicles, "Vehicles", "Workspace", "cars showroom"},
    {Id::Clothes, "Clothes", "Workspace", "characters outfits"},
    {Id::Open, "Open Resource", "File", "file ctrl o"},
    {Id::Folder, "Open Game Folder", "File", "directory"},
    {Id::SavePng, "Save Preview as PNG", "File", "export image"},
    {Id::Exit, "Exit", "File", "quit"},
    {Id::Interiors, "Interior Editor", "Workspace", "world rooms portals"},
    {Id::Collision, "Collision Editor", "Workspace", "world bounds physics"},
    {Id::Focus, "Focus Viewport", "View", "fullscreen panels F11"},
    {Id::ResetLayout, "Reset Workspace Layout", "View", "panels restore"},
    {Id::NewProject, "New Project", "File", "world create"},
    {Id::OpenProject, "Open Project", "File", "world load"},
    {Id::SaveProject, "Save Project", "File", "world save"},
    {Id::SaveProjectAs, "Save Project As", "File", "world copy"},
    {Id::Undo, "Undo", "Edit", "history world"},
    {Id::Redo, "Redo", "Edit", "history world"},
    {Id::Duplicate, "Duplicate", "Edit", "selection world"},
    {Id::Remove, "Remove Selection", "Edit", "delete world"},
    {Id::Move, "Move", "Transform", "translate world"},
    {Id::Rotate, "Rotate", "Transform", "world"},
    {Id::Scale, "Scale", "Transform", "world"},
    {Id::Palette, "Material Inspector", "Tools", "model materials shader"},
    {Id::Documentation, "Documentation", "Help", "readme"},
    {Id::Changelog, "Changelog", "Help", "history"},
    {Id::Limitations, "Known Limitations", "Help", "help"}
    ,{Id::Showroom, "Open Vehicle Showroom", "Tools", "cars lighting quality"}
    ,{Id::ShowroomCamera, "Reset Showroom Camera", "Tools", "vehicle frame view"}
    ,{Id::ShowroomLighting, "Reset Showroom Lighting", "Tools", "vehicle exposure environment"}
    ,{Id::ShowroomMaterials, "Reset Showroom Materials", "Tools", "vehicle paint color overrides"}
    ,{Id::HeroA, "Showroom Three-quarter A", "Tools", "vehicle camera hero photo"}
    ,{Id::HeroB, "Showroom Three-quarter B", "Tools", "vehicle camera hero photo"}
    ,{Id::HeroDetail, "Showroom Detail Shot", "Tools", "vehicle camera hero photo surface"}
    ,{Id::ShowroomSave, "Save Showroom Defaults", "Settings", "vehicle lighting quality preferences"}
    ,{Id::ShowroomDefaults, "Load Showroom Defaults", "Settings", "vehicle lighting quality preferences"}
    ,{Id::Media, "Media", "Workspace", "video audio bink playback waveform"}
    ,{Id::Animation, "Animation", "Workspace", "animation studio clips timeline playback"}
}};
inline std::string Lower(std::string_view s) {
    std::string out(s);
    for (char& c : out) c = (char)std::tolower((unsigned char)c);
    return out;
}
// Every search word must occur in the label, group or keywords.
inline bool Matches(const Command& c, std::string_view query) {
    const std::string hay = Lower(std::string(c.label) + " " + c.group + " " + c.keywords);
    const std::string q = Lower(query);
    size_t start = 0;
    while (start < q.size()) {
        start = q.find_first_not_of(" \t\r\n", start);
        if (start == std::string::npos) break;
        size_t end = q.find_first_of(" \t\r\n", start);
        if (end == std::string::npos) end = q.size();
        if (hay.find(q.substr(start, end - start)) == std::string::npos) return false;
        start = end;
    }
    return true;
}
}
