#pragma once
#include "discord_presence.h"
#include "app_common.h"
#include <wincodec.h>
#include <cstring>

namespace presence_ui {
inline bool& Open(){static bool value=false;return value;}
inline GpuTex& Artwork(){static GpuTex texture;return texture;}
inline void ReleaseArtwork(){Artwork().Release();}
inline void LoadArtwork() {
    auto& tex=Artwork();
    static bool attempted=false;
    if(attempted || !g_dev) return;
    attempted=true;
    HMODULE module=GetModuleHandleW(nullptr);
    HRSRC resource=FindResourceW(module,MAKEINTRESOURCEW(102),RT_RCDATA);
    if(!resource) return;
    HGLOBAL data=LoadResource(module,resource);
    auto bytes=static_cast<BYTE*>(LockResource(data));
    DWORD size=SizeofResource(module,resource);
    if(!bytes || !size) return;
    IWICImagingFactory* factory=nullptr; IWICStream* stream=nullptr;
    IWICBitmapDecoder* decoder=nullptr; IWICBitmapFrameDecode* frame=nullptr;
    IWICFormatConverter* converter=nullptr; UINT w=0,h=0;
    std::vector<uint8_t> pixels;
    bool ok=SUCCEEDED(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&factory))) &&
        SUCCEEDED(factory->CreateStream(&stream)) && SUCCEEDED(stream->InitializeFromMemory(bytes,size)) &&
        SUCCEEDED(factory->CreateDecoderFromStream(stream,nullptr,WICDecodeMetadataCacheOnLoad,&decoder)) &&
        SUCCEEDED(decoder->GetFrame(0,&frame)) && SUCCEEDED(frame->GetSize(&w,&h)) &&
        w>0 && h>0 && w<=1024 && h<=1024 &&
        SUCCEEDED(factory->CreateFormatConverter(&converter)) &&
        SUCCEEDED(converter->Initialize(frame,GUID_WICPixelFormat32bppRGBA,WICBitmapDitherTypeNone,nullptr,0,WICBitmapPaletteTypeCustom));
    if(ok) {
        pixels.resize(static_cast<size_t>(w)*h*4);
        ok=SUCCEEDED(converter->CopyPixels(nullptr,w*4,static_cast<UINT>(pixels.size()),pixels.data()));
    }
    if(converter) converter->Release();
    if(frame) frame->Release();
    if(decoder) decoder->Release();
    if(stream) stream->Release();
    if(factory) factory->Release();
    if(ok) tex.Upload(pixels.data(),w,h);
}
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
        LoadArtwork();
        if(Artwork().srv) {
            ImGui::Image(Artwork().Ref(),ImVec2(72,72));
            ImGui::SameLine();
        }
        ImGui::BeginGroup();
        ImGui::TextUnformatted("ViceWalker");
        ImGui::TextUnformatted("Coding Leonida");
        ImGui::TextDisabled("%s",presence::WorkspaceText(presence::Workspace::Idle));
        ImGui::EndGroup();
        ImGui::TextDisabled("Activity artwork preview");
        ImGui::Separator();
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
