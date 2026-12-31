#include "vehicle_preview.h"
#include "wheel_fit.h"
#include <cstdio>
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
    std::vector<float> empty; std::vector<uint32_t> bad={999,999,999};
    if(!Thumbnail({}).empty() || !Thumbnail({{&empty,&bad}}).empty()) return 2;
    auto invalid=Thumbnail({{&v,&bad}});
    if(std::any_of(invalid.begin(),invalid.end(),[](uint8_t x){return x!=0;})) return 3;
    if(FinestLevel({{0,0,2620,0},{0,2,9000,0},{1,0,50000,0}},0)!=2) return 4;
    if(FinestLevel({{0,0,200,1},{0,1,0,0}},0)!=-1) return 5;
    if(FinestLevel({{0,2,100,0},{0,1,100,0}},0)!=1) return 6;
    std::puts("vehicle preview tests passed");
}
