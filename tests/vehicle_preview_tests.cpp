#include "vehicle_preview.h"
#include <cstdio>
int main() {
    using namespace vehicle_preview;
    std::vector<float> v={-1,-1,0, 1,-1,0, 1,1,0, -1,1,0, -1,-1,1, 1,-1,1, 1,1,1, -1,1,1};
    std::vector<uint32_t> i={0,1,2,0,2,3, 4,6,5,4,7,6, 0,4,5,0,5,1, 1,5,6,1,6,2, 2,6,7,2,7,3, 3,7,4,3,4,0};
    auto a=Thumbnail({{&v,&i}}), b=Thumbnail({{&v,&i}});
    if(a.size()!=Width*Height*4 || a!=b || std::none_of(a.begin(),a.end(),[](uint8_t x){return x!=0;})) return 1;
    std::vector<float> empty; std::vector<uint32_t> bad={999,999,999};
    if(!Thumbnail({}).empty() || !Thumbnail({{&empty,&bad}}).empty()) return 2;
    auto invalid=Thumbnail({{&v,&bad}});
    if(std::any_of(invalid.begin(),invalid.end(),[](uint8_t x){return x!=0;})) return 3;
    if(FinestLevel({{0,0,2620,0},{0,2,9000,0},{1,0,50000,0}},0)!=2) return 4;
    if(FinestLevel({{0,0,200,1},{0,1,0,0}},0)!=-1) return 5;
    if(FinestLevel({{0,2,100,0},{0,1,100,0}},0)!=1) return 6;
    std::puts("vehicle preview tests passed");
}
