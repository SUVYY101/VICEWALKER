#pragma once
#include "discord_presence.h"
#include "imgui.h"
#include <cstring>

namespace presence_ui {
inline bool& Open(){static bool value=false;return value;}
inline void Draw() {
    if(!Open()) return;
    auto& service=presence::Instance();
    static char id[32]{};
    static bool initialized=false;
    if(!initialized) {
        auto p=service.GetPreferences();
        strncpy_s(id,p.applicationId.c_str(),_TRUNCATE);
        initialized=true;
    }
    ImGui::SetNextWindowSize(ImVec2(440,0),ImGuiCond_FirstUseEver);
    if(ImGui::Begin("Discord Rich Presence",&Open(),ImGuiWindowFlags_AlwaysAutoResize)) {
        auto p=service.GetPreferences(); bool changed=false;
        changed|=ImGui::Checkbox("Enable Rich Presence",&p.enabled);
        changed|=ImGui::Checkbox("Show current workspace",&p.workspace);
        changed|=ImGui::Checkbox("Show indexed game asset name",&p.asset);
        changed|=ImGui::Checkbox("Show application version",&p.version);
        changed|=ImGui::Checkbox("Show session timer",&p.timer);
        changed|=ImGui::Checkbox("Show community links",&p.links);
        changed|=ImGui::Checkbox("Use registered workspace icons",&p.workspaceIcons);
        if(ImGui::IsItemHovered()) ImGui::SetTooltip("Upload the documented workspace asset keys first.");
        ImGui::Separator();
        ImGui::TextUnformatted("Discord application ID");
        ImGui::SetNextItemWidth(230);
        ImGui::InputText("##discord-id",id,sizeof(id),ImGuiInputTextFlags_CharsDecimal);
        ImGui::SameLine();
        if(ImGui::Button("Apply ID") && presence::ValidId(id)) {p.applicationId=id;changed=true;}
        if(*id && !presence::ValidId(id)) ImGui::TextWrapped("Enter the numeric Application ID from the Discord Developer Portal.");
        if(changed) service.SetPreferences(p);
        ImGui::Text("Connection: %s",service.Status());
        ImGui::TextWrapped("Artwork must be registered as vicewalker in your Discord application.");
    }
    ImGui::End();
}
}
