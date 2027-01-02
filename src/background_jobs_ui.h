#pragma once
#include "background_jobs.h"
#include "imgui.h"
namespace background_jobs_ui {
inline bool& visible() {static bool open=false; return open;}
inline bool& focus_requested() {static bool focus=false; return focus;}
inline void open() {visible()=true; focus_requested()=true;}
inline const char* label(background_jobs::State s) {
    using S=background_jobs::State;
    switch(s) {case S::Queued:return "Queued";case S::Running:return "Running";case S::Cancelling:return "Cancelling";
    case S::Completed:return "Completed";case S::Failed:return "Failed";case S::Cancelled:return "Cancelled";}
    return "Unknown";
}
inline void draw() {
    if(!visible()) return;
    if(focus_requested()) { ImGui::SetNextWindowFocus(); focus_requested()=false; }
    ImGui::SetNextWindowSize(ImVec2(420,260),ImGuiCond_FirstUseEver);
    if(ImGui::Begin("Jobs",&visible())) {
        auto rows=background_jobs::instance().rows();
        if(rows.empty()) ImGui::TextUnformatted("No jobs submitted.");
        for(auto i=rows.rbegin();i!=rows.rend();++i) {
            auto& r=*i; ImGui::PushID((int)r.id);
            ImGui::Text("%s  |  %s  |  %.1f s",r.name.c_str(),label(r.state),r.seconds);
            if(!background_jobs::terminal(r.state)) ImGui::TextDisabled("%s",r.operation.c_str());
            if(r.total) {
                char progress[64]; snprintf(progress,sizeof progress,"%llu / %llu",(unsigned long long)r.completed,(unsigned long long)r.total);
                ImGui::ProgressBar(float(r.completed)/float(r.total),ImVec2(-1,0),progress);
            }
            if(r.cancellable && !background_jobs::terminal(r.state) && r.state!=background_jobs::State::Cancelling)
                if(ImGui::SmallButton("Cancel")) background_jobs::instance().cancel(r.id);
            if(!r.error.empty()) ImGui::TextWrapped("%s",r.error.c_str());
            ImGui::Separator(); ImGui::PopID();
        }
    }
    ImGui::End();
}
}

