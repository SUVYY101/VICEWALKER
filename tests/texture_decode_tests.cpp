#include "ttpf.h"
#include <array>
#include <atomic>
#include <cstdio>
#include <thread>
#include <vector>

int main() {
    ttpf::Texture a, b;
    a.hash = 1; b.hash = 2; a.bTop = b.bTop = 1;
    if (ttpf::LearnKey(a,16,128,128) == ttpf::LearnKey(b,16,128,128)) return 8;
    if (ttpf::LearnKey(a,16,128,128).rfind("v2|",0) != 0) return 9;
    std::array<uint8_t,64> pixels{};
    const uint8_t red[8]={0x00,0xf8,0,0,0,0,0,0};
    ttpf::DecodeBC(ttpf::Codec::BC1,red,8,4,4,pixels.data());
    if(pixels[0]!=255 || pixels[1]!=0 || pixels[2]!=0 || pixels[3]!=255) return 1;
    const uint8_t signedBlock[8]={0x81,0x7f,0,0,0,0,0,0};
    ttpf::DecodeBC(ttpf::Codec::BC4,signedBlock,8,4,4,pixels.data(),false,false,true);
    if(pixels[0]!=0 || pixels[1]!=0 || pixels[2]!=0 || pixels[3]!=255) return 2;
    ttpf::DecodeBC(ttpf::Codec::BC4,signedBlock,8,4,4,pixels.data(),false);
    if(pixels[0]!=129) return 3;
    const uint8_t signed5[16]={0x81,0x7f,0,0,0,0,0,0,0x7f,0x81,0,0,0,0,0,0};
    ttpf::DecodeBC(ttpf::Codec::BC5,signed5,16,4,4,pixels.data(),false,false,true);
    if(pixels[0]!=0 || pixels[1]!=255 || pixels[2]!=0 || pixels[3]!=255) return 4;
    const uint8_t transparent[8]={0,0,255,255,255,255,255,255};
    ttpf::DecodeBC(ttpf::Codec::BC1,transparent,8,4,4,pixels.data());
    if(pixels[3]!=0) return 6;
    const uint8_t neutral5[16]={};
    ttpf::DecodeBC(ttpf::Codec::BC5,neutral5,16,4,4,pixels.data(),true,false,true);
    if(pixels[0]<127 || pixels[0]>129 || pixels[1]<127 || pixels[1]>129 || pixels[2]<254 || pixels[3]!=255) return 7;
    // zlib stream for the original synthetic text "ViceWalker".
    const uint8_t zipped[]={0x78,0x9c,0x0b,0xcb,0x4c,0x4e,0x0d,0x4f,0xcc,0xc9,0x4e,0x2d,0x02,0x00,0x15,0x0e,0x03,0xee};
    std::atomic<bool> ok{true};
    std::vector<std::thread> threads;
    for(int i=0;i<16;i++) threads.emplace_back([&] {
        try {
            for(int n=0;n<100;n++) {
                auto bytes=ttpf::Inflate(zipped,sizeof zipped);
                if(std::string(bytes.begin(),bytes.end())!="ViceWalker") ok=false;
            }
        } catch(...) { ok=false; }
    });
    for(auto& t:threads) t.join();
    if(!ok) return 5;
    std::puts("Texture decode tests passed");
}
