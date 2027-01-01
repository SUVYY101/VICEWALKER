#include "texture_inspector.h"
#include <cstdio>
#include <cstring>
using namespace texture_inspector;
static uint32_t word(const std::vector<uint8_t>& b,int at) {
    return b[at]|(uint32_t)b[at+1]<<8|(uint32_t)b[at+2]<<16|(uint32_t)b[at+3]<<24;
}
int main() {
    auto bc=DdsLayout(7,5,3,6,16,true);
    if(bc.size()!=3 || bc[0].rowBytes!=32 || bc[0].bytes!=64 ||
       bc[1].width!=3 || bc[1].height!=2 || bc[1].bytes!=16 || bc[2].bytes!=16) return 10;
    auto rawLayout=DdsLayout(8,1,4,2,4,false);
    if(rawLayout[0].bytes!=32 || rawLayout[3].bytes!=4) return 11;
    try { DdsLayout(4,4,4,1,8,true); return 12; } catch(const std::invalid_argument&) {}
    try { DdsLayout(4096,4096,13,2048,16,true); return 13; } catch(const std::runtime_error&) {}
    try { DdsLayout(UINT32_MAX,UINT32_MAX,1,UINT32_MAX,UINT32_MAX,false); return 14; } catch(const std::runtime_error&) {}
    try { DdsLayout(0,1,1,1,1,false); return 15; } catch(const std::invalid_argument&) {}
    auto a=DdsHeader(64,32,7,3,99,2048,false,true,256);
    if(a.size()!=148 || word(a,0)!=0x20534444 || word(a,4)!=124 || word(a,12)!=32 ||
       word(a,16)!=64 || word(a,28)!=7 || word(a,76)!=32 || word(a,84)!=0x30315844 ||
       word(a,128)!=99 || word(a,132)!=3 || word(a,140)!=3 || word(a,136)!=0) return 1;
    auto cube=DdsHeader(16,16,5,6,95,256,true,true,64);
    if(word(cube,112)!=0xfe00 || word(cube,136)!=4 || word(cube,140)!=1 || word(cube,128)!=95) return 2;
    auto raw=DdsHeader(8,4,1,1,28,128,false,false,32);
    if(word(raw,20)!=32 || (word(raw,8)&0x80000) || !(word(raw,8)&8)) return 3;
    if(word(DdsHeader(4,4,1,1,94,16,false,true,16),128)!=94) return 8;
    try { DdsHeader(8,4,1,6,71,8,true,true,8); return 4; } catch(const std::invalid_argument&) {}
    if(Half(0x3c00)!=1.f || Half(0xbc00)!=-1.f || Half(1)<=0.f) return 5;
    const uint16_t hdr[]={0x4000,0x3c00,0x3800}; uint16_t original[3]; memcpy(original,hdr,sizeof hdr);
    if(HdrDisplay(Half(hdr[0]),3)<=HdrDisplay(Half(hdr[0]),-3) || memcmp(original,hdr,sizeof hdr)) return 6;
    if(LinearDisplay(0)!=0 || LinearDisplay(255)!=255 || LinearDisplay(128)<=128 ||
       SrgbToLinear(0)!=0 || SrgbToLinear(255)!=255 || SrgbToLinear(128)>=128) return 7;
    std::puts("Texture inspector tests passed");
}
