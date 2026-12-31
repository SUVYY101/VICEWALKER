#include "vehicle_preview.h"
#include "vehicle_material.h"
#include "wheel_fit.h"
#include <cstdio>
#include <map>
int main() {
    if (!wheel_fit::IsWheel("wheel_lf") || !wheel_fit::IsWheel("wheel_rr") ||
        wheel_fit::IsWheel("wheel_lf_drive") || wheel_fit::IsWheel("hub_lf")) return 10;
    raw::Bone root{}, child{};
    root.parent=-1; child.parent=0;
    for (int i=0;i<4;i++) root.local[i*5]=child.local[i*5]=1;
    root.local[12]=3; child.local[13]=2;
    std::vector<DirectX::XMFLOAT4X4> globals;
    if (!wheel_fit::Globals({root,child},globals) || globals[1]._41!=3 || globals[1]._42!=2) return 11;
    DirectX::XMFLOAT4X4 delta;
    if (!wheel_fit::Delta(globals[0],globals[1],delta) || fabsf(delta._42-2)>0.0001f) return 12;
    child.parent=1;
    if (wheel_fit::Globals({root,child},globals)) return 13;
    DirectX::XMFLOAT4X4 singular{};
    if (wheel_fit::Delta(singular,singular,delta)) return 14;
    raw::Part part{};
    part.pos={1,2,3, 2,2,3, 1,3,3};
    part.nrm={1,0,0, 1,0,0, 1,0,0}; part.idx={0,1,2};
    float center[]={10,20,30}, origin[]={1,2,3};
    if (!wheel_fit::Estimate(part,center,origin,2,3,true) ||
        part.pos[0]!=10 || part.pos[3]!=7 || part.pos[7]!=22 ||
        part.idx[1]!=2 || part.idx[2]!=1 || part.nrm[0]!=-1) return 16;
    if (wheel_fit::Estimate(part,center,origin,0,1,false)) return 17;
    using namespace vehicle_preview;
    std::vector<float> v={-1,-1,0, 1,-1,0, 1,1,0, -1,1,0, -1,-1,1, 1,-1,1, 1,1,1, -1,1,1};
    std::vector<uint32_t> i={0,1,2,0,2,3, 4,6,5,4,7,6, 0,4,5,0,5,1, 1,5,6,1,6,2, 2,6,7,2,7,3, 3,7,4,3,4,0};
    auto a=Thumbnail({{&v,&i}}), b=Thumbnail({{&v,&i}});
    if(a.size()!=Width*Height*4 || a!=b || std::none_of(a.begin(),a.end(),[](uint8_t x){return x!=0;})) return 1;
    if (Thumbnail({{&v,&i}},1.0f)==a) return 15;
    std::vector<float> uv(v.size()/3*2,0.25f);
    Texture red{1,1,{255,0,0,255}}, clear{1,1,{255,0,0,0}};
    Part paintPart{&v,&i}; paintPart.color[0]=230; paintPart.color[1]=20; paintPart.color[2]=40;
    auto paint=Thumbnail({paintPart}); bool paintPixel=false;
    for(size_t n=0;n+3<paint.size();n+=4) if(paint[n+3] && paint[n]>paint[n+1] && paint[n+1]>0) paintPixel=true;
    if(!paintPixel) return 20;
    auto colored=Thumbnail({{&v,&i,&uv,0}},0,{red});
    bool redPixel=false;
    for(size_t n=0;n+3<colored.size();n+=4)
        if(colored[n+3] && colored[n] && !colored[n+1] && !colored[n+2]) redPixel=true;
    if(!redPixel) return 18;
    auto transparent=Thumbnail({{&v,&i,&uv,0}},0,{clear});
    if(std::any_of(transparent.begin(),transparent.end(),[](uint8_t x){return x!=0;})) return 19;
    std::vector<float> empty; std::vector<uint32_t> bad={999,999,999};
    if(!Thumbnail({}).empty() || !Thumbnail({{&empty,&bad}}).empty()) return 2;
    auto invalid=Thumbnail({{&v,&bad}});
    if(std::any_of(invalid.begin(),invalid.end(),[](uint8_t x){return x!=0;})) return 3;
    if(FinestLevel({{0,0,2620,0},{0,2,9000,0},{1,0,50000,0}},0)!=2) return 4;
    if(FinestLevel({{0,0,200,1},{0,1,0,0}},0)!=-1) return 5;
    if(FinestLevel({{0,2,100,0},{0,1,100,0}},0)!=1) return 6;
    using namespace vehicle_material;
    if (!ProtectPreview(0x886E660C) || !ProtectPreview(0x389206D1) ||
        !ProtectPreview(0x4AA38282,2) || ProtectPreview(0x4AA38282,0) ||
        ProtectPreview(0x03B27476,1)) return 37;
    if (!PaintFamily(0x4AA38282) || PaintFamily(0x03B27476) || PaintFamily(0xFA9CC069)) return 31;
    if (PaintFamily(0xBD71BDBF) || PaintFamily(0xA60379A6)) return 32;
    if (!EstimatedSlot(0,true) || EstimatedSlot(1,true) || EstimatedSlot(0,false) || EstimatedSlot(255,true)) return 33;
    if (std::string(Role(0x03B27476))!="Lamp reflector" || std::string(Role(0x886E660C))!="Window") return 34;
    if (std::string(Role(0x12345678))!="Unresolved") return 35;
    std::map<uint32_t,std::vector<int>> definitions{{1,{42}},{2,{3,4}}};
    if(!UniqueDefinition(definitions,1u) || *UniqueDefinition(definitions,1u)!=42 ||
        UniqueDefinition(definitions,2u) || UniqueDefinition(definitions,3u)) return 36;
    std::puts("vehicle preview tests passed");
}
