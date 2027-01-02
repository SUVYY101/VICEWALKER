#pragma once
#include "safe_output.h"
#include "imgui.h"
#include "camera_speed.h"
#include <windows.h>
#include <Xinput.h>
#include <algorithm>
#include <cmath>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <string>

namespace viewport_navigation {
enum Action { Forward,Back,Left,Right,Up,Down,Fast,Slow,Look,Pan,Focus,Orbit,Walk,
              Edit,MoveTool,RotateTool,ScaleTool,ExitEdit,Home,Select,LightDrag,ZoomIn,ZoomOut,Count };
inline const char* Label(int a) {
    static const char* names[]={"Forward","Back","Left","Right","Up","Down","Speed up","Slow down",
        "Rotate view","Pan view","Focus selection","Toggle orbit","Toggle walk camera","Enter edit mode",
        "Move tool","Rotate tool","Scale tool","Exit edit mode","Home view","Select object",
        "Adjust lighting","Increase camera speed","Decrease camera speed"};
    return names[a];
}
inline const char* Description(int a) {
    static const char* descriptions[]={
        "Fly forward","Fly backward","Strafe left","Strafe right","Move upward","Move downward",
        "Increase camera speed while held","Reduce camera speed while held",
        "Drag to rotate the camera","Drag to pan the camera","Frame the selected object",
        "Orbit the selected object","Toggle level inspection without collision",
        "Enter object editing after selecting an entity","Translate selected objects",
        "Rotate selected objects","Scale selected objects","Leave object editing","Return to the home camera",
        "Select the object under the pointer","Drag to change the sun direction",
        "Increase camera speed","Decrease camera speed"};
    return descriptions[a];
}
constexpr int MouseBase=1000;
struct Preferences {
    int preset=0, keys[Count]{};
    float speed=60,sensitivity=1,deadzone=.18f;
    bool controller=true,loaded=false;
    void Reset(int p) {
        preset=p;
        int defaults[]={ImGuiKey_W,ImGuiKey_S,ImGuiKey_A,ImGuiKey_D,ImGuiKey_E,ImGuiKey_Q,
            ImGuiKey_LeftShift,ImGuiKey_LeftCtrl,MouseBase+(p==0?1:0),MouseBase+2,
            ImGuiKey_F,ImGuiKey_O,ImGuiKey_P,ImGuiKey_E,ImGuiKey_W,ImGuiKey_E,ImGuiKey_R,
            ImGuiKey_Escape,ImGuiKey_H,MouseBase+1,MouseBase+1,ImGuiKey_Z,ImGuiKey_X};
        std::copy(std::begin(defaults),std::end(defaults),keys);
        if(p==1) keys[Up]=ImGuiKey_Space;
    }
    static std::filesystem::path File() {
        auto base=_wgetenv(L"LOCALAPPDATA");
        return (base?std::filesystem::path(base):std::filesystem::temp_directory_path()) /
            L"LeonidaWalker" / L"viewport-navigation.ini";
    }
    void Load() {
        Reset(0);
        try {
            std::ifstream f(File()); int version=0,p=0,c=1;
            float s=60,m=1,d=.18f; int k[Count];
            if(!(f>>version>>p>>s>>m>>d>>c) || (version<1 || version>3) || p<0 || p>1 ||
                !std::isfinite(s) || !std::isfinite(m) || !std::isfinite(d)) return;
            std::copy(std::begin(keys),std::end(keys),k);
            int count=version==1?Count-4:version==2?Count-3:Count;
            for(int i=0;i<count;++i) {
                int& v=k[i];
                if(!(f>>v) || !((v>=ImGuiKey_NamedKey_BEGIN && v<ImGuiKey_NamedKey_END) ||
                                (v>=MouseBase && v<MouseBase+5))) return;
            }
            preset=p; speed=std::clamp(s,1.f,5000.f); sensitivity=std::clamp(m,.1f,5.f);
            deadzone=std::clamp(d,0.f,.95f); controller=c!=0; std::copy(std::begin(k),std::end(k),keys);
        } catch(...) {}
    }
    bool Save() const {
        try {
            auto path=File(); safe_output::directory(path.parent_path());
            std::ostringstream f;
            f<<"3 "<<preset<<' '<<speed<<' '<<sensitivity<<' '<<deadzone<<' '<<controller<<'\n';
            for(int k:keys) f<<k<<' '; if(!f) return false; safe_output::write(path,f.str(),true); return true;
        } catch(...) {return false;}
    }
};
inline Preferences& Get() {
    static Preferences p;
    if(!p.loaded) {p.Load(); p.loaded=true;}
    return p;
}
inline bool IsDown(int a) {
    int k=Get().keys[a];
    return k>=MouseBase?ImGui::IsMouseDown((ImGuiMouseButton)(k-MouseBase)):ImGui::IsKeyDown((ImGuiKey)k);
}
inline bool IsPressed(int a) {
    int k=Get().keys[a];
    return k>=MouseBase?ImGui::IsMouseClicked((ImGuiMouseButton)(k-MouseBase)):ImGui::IsKeyPressed((ImGuiKey)k,false);
}
inline bool SelectionPressed() {
    int k=Get().keys[Select];
    if(k<MouseBase) return ImGui::IsKeyPressed((ImGuiKey)k,false);
    int b=k-MouseBase;
    // Right-button navigation starts at 2 pixels. Do not turn that drag into a selection.
    float clickLimit = b==ImGuiMouseButton_Right ? 4.f : 16.f;
    return ImGui::IsMouseReleased((ImGuiMouseButton)b) && ImGui::GetIO().MouseDragMaxDistanceSqr[b]<clickLimit;
}
inline std::string KeyName(int k) {
    if(k>=MouseBase) {static const char* m[]={"Mouse left","Mouse right","Mouse middle","Mouse X1","Mouse X2"}; return m[k-MouseBase];}
    return ImGui::GetKeyName((ImGuiKey)k);
}
struct Runtime {
    bool editing=false,walking=false,orbiting=false,hasPivot=false;
    float pivot[3]{},distance=10;
    double speedVisibleUntil=0, speedSaveAt=0;
    int transform=-1;
};
inline Runtime& State() {static Runtime state; return state;}
struct Pad {float x=0,y=0,rx=0,ry=0,vertical=0; WORD buttons=0,pressed=0;};
inline Pad Controller() {
    static HMODULE dll=LoadLibraryW(L"xinput1_4.dll");
    using Read=DWORD (WINAPI*)(DWORD,XINPUT_STATE*);
    static auto read=dll?(Read)GetProcAddress(dll,"XInputGetState"):nullptr;
    static WORD previous=0; Pad p;
    XINPUT_STATE s{};
    if(!Get().controller || !read || read(0,&s)!=ERROR_SUCCESS) {previous=0; return p;}
    auto axis=[](SHORT v) {
        float x=std::clamp(v/32767.f,-1.f,1.f),d=Get().deadzone;
        return std::copysign(std::max(0.f,(std::abs(x)-d)/(1-d)),x);
    };
    p.x=axis(s.Gamepad.sThumbLX); p.y=axis(s.Gamepad.sThumbLY);
    p.rx=axis(s.Gamepad.sThumbRX); p.ry=axis(s.Gamepad.sThumbRY);
    p.vertical=(s.Gamepad.bRightTrigger-s.Gamepad.bLeftTrigger)/255.f;
    p.buttons=s.Gamepad.wButtons; p.pressed=p.buttons&~previous; previous=p.buttons;
    return p;
}
inline void DrawSettings() {
    auto& p=Get(); static int capture=-1; static char search[128]{};
    const char* presets[]={"LeonidaWalker","CodeWalker-style"};
    if(ImGui::Combo("Navigation preset",&p.preset,presets,2)) {p.Reset(p.preset); State()={}; p.Save(); capture=-1;}
    bool changed=ImGui::SliderFloat("Camera speed",&p.speed,1,5000,"%.1f",ImGuiSliderFlags_Logarithmic);
    changed|=ImGui::SliderFloat("Mouse sensitivity",&p.sensitivity,.1f,5,"%.2f");
    changed|=ImGui::Checkbox("Xbox controller",&p.controller);
    changed|=ImGui::SliderFloat("Controller deadzone",&p.deadzone,0,.95f,"%.2f");
    if(changed) p.Save();
    ImGui::TextWrapped("Walk is a level inspection camera. Collision-aware walking is unavailable.");
    ImGui::TextWrapped("Controller: left stick moves, right stick looks, triggers move vertically, RB speeds up, Y focuses, Start toggles walk.");
    ImGui::InputTextWithHint("##navsearch","Search shortcuts",search,sizeof search);
    if(ImGui::IsItemActive()) capture=-1;
    auto matches=[](const char* a,const char* b) {
        std::string x=a,y=b;
        for(char& c:x) c=(char)tolower((unsigned char)c);
        for(char& c:y) c=(char)tolower((unsigned char)c);
        return x.find(y)!=std::string::npos;
    };
    if(capture>=0 && !ImGui::IsWindowAppearing()) {
        for(int k=ImGuiKey_NamedKey_BEGIN;k<ImGuiKey_GamepadStart;++k)
            if(ImGui::IsKeyPressed((ImGuiKey)k,false)) {
                if(k!=ImGuiKey_Escape) p.keys[capture]=k;
                capture=-1; p.Save(); break;
            }
        if(capture>=0) for(int b=0;b<5;++b) if(ImGui::IsMouseClicked(b)) {
            p.keys[capture]=MouseBase+b; capture=-1; p.Save(); break;
        }
    }
    for(int i=0;i<Count;++i) {
        if(!matches(Label(i),search) && !matches(KeyName(p.keys[i]).c_str(),search) &&
           !matches(Description(i),search)) continue;
        ImGui::PushID(i); ImGui::TextUnformatted(Label(i)); ImGui::SameLine(160);
        std::string name=capture==i?"Press key or mouse...":KeyName(p.keys[i]);
        if(ImGui::Button(name.c_str())) capture=i;
        if(ImGui::IsItemHovered()) ImGui::SetTooltip("%s",Description(i));
        ImGui::PopID();
    }
    if(ImGui::CollapsingHeader("Navigation help")) {
        ImGui::TextWrapped("LeonidaWalker: right-drag to look. Click either mouse button to select. Wheel adjusts speed.");
        ImGui::TextWrapped("Double-left-click an object to open its action menu.");
        ImGui::TextWrapped("CodeWalker-style: left-drag to look, right-click to select. E enters editing, then W / E / R choose move, rotate and scale. Escape exits.");
        ImGui::TextWrapped("F focuses the selection. O toggles orbit around it. Middle-drag pans. P toggles level inspection. Bindings above can be changed.");
        ImGui::TextWrapped("CodeWalker-style: right-drag adjusts sun direction. In LeonidaWalker mode use Alt + right-drag. Z / X increase or decrease camera speed, like the mouse wheel. Time and weather are in the World toolbar. Reset lighting restores the timecycle direction.");
        for(int i=0;i<Count;++i) if(matches(Label(i),search) || matches(Description(i),search) ||
                                    matches(KeyName(p.keys[i]).c_str(),search))
            ImGui::BulletText("%s: %s",KeyName(p.keys[i]).c_str(),Description(i));
    }
    if(ImGui::Button("Reset bindings")) {p.Reset(p.preset); capture=-1; p.Save();}
}
}
