#include "rpf9_columns.h"
#include <cstdio>
#include <map>
#include <vector>
template<class T> void put(std::vector<uint8_t>& b,size_t at,T x) {
    if(at+sizeof x>b.size()) b.resize(at+sizeof x);
    memcpy(b.data()+at,&x,sizeof x);
}
int main() {
    // Three rows, two equal auxiliary hashes, and an absent auxiliary value.
    std::vector<uint8_t> b(256);
    memcpy(b.data(),"9FPR",4);
    put<uint16_t>(b,32,3); put<uint32_t>(b,36,3); b[44]=1;
    auto desc=[&](size_t at,uint64_t hash,uint32_t off,uint16_t size) {
        put(b,at,hash); put<uint32_t>(b,at+8,3); put(b,at+12,off); put(b,at+16,size);
    };
    desc(64,rpf9_columns::Name,0,8);
    desc(88,rpf9_columns::Joaat,24,4);
    desc(112,rpf9_columns::Resource,40,18);
    // Descriptors end at 136, indices occupy 9 bytes, values align to 152.
    for(int r=0;r<3;r++) { b[136+3*r]=(uint8_t)r; b[137+3*r]=r==2?255:(uint8_t)r; b[138+3*r]=(uint8_t)r; }
    for(int r=0;r<3;r++) { put<uint64_t>(b,152+8*r,100+r); put<uint32_t>(b,176+4*r,77); }
    rpf9_columns::Table table(b);
    std::map<uint32_t,std::vector<uint64_t>> byHash;
    table.entries([&](uint32_t,auto get) {
        if(auto j=get(rpf9_columns::Joaat,4)) {
            uint32_t h; uint64_t n; memcpy(&h,j,4); memcpy(&n,get(rpf9_columns::Name,8),8); byHash[h].push_back(n);
        }
    });
    if(byHash[77].size()!=2 || byHash.count(99) || byHash[77][0]!=100 || byHash[77][1]!=101) return 1;
    if(table.value(2,table.column(rpf9_columns::Joaat),4) || table.column(123)!=-1) return 2;
    b.resize(70);
    try { rpf9_columns::Table invalid(b); return 3; } catch(const std::runtime_error&) {}
    std::puts("RPF9 column tests passed");
}
