#pragma once
#include <windows.h>
#include <pdh.h>
#include <pdhmsg.h>
#include <algorithm>
#include <string>
#include <vector>
#include <cstdio>
#include <cstring>
#include "imgui.h"
#include "perf.h"

namespace toolbar_performance {
struct Sample {
    ULONGLONG tick=0;
    float fps=0;
    long long vram=0;
    double gpu=0;
    bool gpuValid=false, initialized=false;
    PDH_HQUERY query=nullptr;
    PDH_HCOUNTER counter=nullptr;
    ~Sample() { if(query) PdhCloseQuery(query); }
    void Update() {
        const auto now=GetTickCount64();
        if(initialized && now-tick<1000) return;
        if(!initialized) {
            initialized=true;
            if(PdhOpenQueryW(nullptr,0,&query)==ERROR_SUCCESS &&
               PdhAddEnglishCounterW(query,L"\\GPU Engine(*)\\Utilization Percentage",0,&counter)!=ERROR_SUCCESS) {
                PdhCloseQuery(query); query=nullptr;
            }
        }
        tick=now; fps=ImGui::GetIO().Framerate; vram=g_card.local;
        gpuValid=false; gpu=0;
        if(!query || PdhCollectQueryData(query)!=ERROR_SUCCESS) return;
        DWORD bytes=0,count=0;
        if(PdhGetFormattedCounterArrayW(counter,PDH_FMT_DOUBLE,&bytes,&count,nullptr)!=PDH_MORE_DATA || !bytes) return;
        std::vector<BYTE> storage(bytes);
        auto items=reinterpret_cast<PDH_FMT_COUNTERVALUE_ITEM_W*>(storage.data());
        if(PdhGetFormattedCounterArrayW(counter,PDH_FMT_DOUBLE,&bytes,&count,items)!=ERROR_SUCCESS) return;
        const auto pid=L"pid_"+std::to_wstring(GetCurrentProcessId())+L"_";
        for(DWORD i=0;i<count;++i) {
            if(!items[i].szName || !wcsstr(items[i].szName,pid.c_str())) continue;
            const auto& v=items[i].FmtValue;
            if(v.CStatus!=PDH_CSTATUS_VALID_DATA && v.CStatus!=PDH_CSTATUS_NEW_DATA) continue;
            gpu=std::max(gpu,v.doubleValue); gpuValid=true;
        }
    }
};
inline void Draw(float modeStart,int loadingPercent=-1) {
    static Sample sample;
    sample.Update();
    char label[192];
    const float ms=1000.f/std::max(1.f,sample.fps);
    if(sample.gpuValid)
        snprintf(label,sizeof label,"%.0f FPS | %.1f ms | GPU %.0f%% | VRAM %.1f GiB",sample.fps,ms,sample.gpu,sample.vram/1073741824.);
    else
        snprintf(label,sizeof label,"%.0f FPS | %.1f ms | GPU N/A | VRAM %.1f GiB",sample.fps,ms,sample.vram/1073741824.);
    if(loadingPercent>=0) { size_t n=strlen(label); snprintf(label+n,sizeof label-n," | Loading %d%%",loadingPercent); }
    float width=ImGui::CalcTextSize(label).x;
    float end=modeStart-ImGui::GetStyle().ItemSpacing.x*2;
    if(end-width<ImGui::GetCursorPosX()+12) {
        if(loadingPercent>=0) snprintf(label,sizeof label,"%.0f FPS | Loading %d%%",sample.fps,loadingPercent);
        else snprintf(label,sizeof label,"%.0f FPS",sample.fps);
        width=ImGui::CalcTextSize(label).x;
    }
    if(end-width<ImGui::GetCursorPosX()+8) return;
    ImGui::SameLine();
    ImGui::SetCursorPosX(end-width);
    ImVec4 color=sample.fps>=55 ? ImVec4(.48f,.82f,.62f,1) :
                 sample.fps>=30 ? ImVec4(.95f,.76f,.40f,1) : ImVec4(.96f,.46f,.45f,1);
    ImGui::TextColored(color,"%s",label);
    if(ImGui::IsItemHovered()) ImGui::SetTooltip("Updated once per second. GPU is the busiest process GPU engine. VRAM is local video memory usage.");
}
}
