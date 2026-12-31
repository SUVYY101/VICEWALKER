#include "texdict.h"
#include "ttpf.h"
#include <cstring>
#include <iostream>
#include <stdexcept>
// BC decoding is deliberately unavailable. Tests cover metadata and uncompressed pixels.
namespace ttpf {
bool CodecSupported(Codec) { return false; }
void DecodeBC(Codec,const uint8_t*,size_t,int,int,uint8_t*,bool,bool,bool) {throw std::runtime_error("not tested");}
}
static void check(bool ok,const char* message) {if(!ok) throw std::runtime_error(message);}
static void pixels() {
    // Synthetic 4-byte SW_4KB_S microtile addresses for the upper-left 4x4.
    // Literal indices keep this fixture independent of the reader's Swizzle class.
    constexpr int indices[16]={0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15};
    std::vector<uint8_t> tiled(4096,0);
    auto fill=[&](int index,int value) {
        for(int c=0;c<4;++c) tiled.at(index*4+c)=uint8_t(value+c);
    };
    for(int i=0;i<16;++i) fill(indices[i],i*4);
    texdict::Texture t; t.width=4; t.height=4; t.depth=1; t.levels=1;
    t.kind="2d"; t.dxgi=28; t.pixels=0;
    auto raw=texdict::Read(tiled,t);
    check(raw.size()==64,"raw dimensions");
    for(int i=0;i<64;++i) check(raw[i]==i,"untile pixel");
    auto rgba=texdict::Show(tiled,t);
    check(rgba.width==4 && rgba.height==4 && rgba.rgba==raw,"RGBA conversion");
    t.dxgi=87;
    auto bgra=texdict::Show(tiled,t);
    for(int i=0;i<16;++i) {
        check(bgra.rgba[i*4]==i*4+2 && bgra.rgba[i*4+1]==i*4+1 &&
              bgra.rgba[i*4+2]==i*4 && bgra.rgba[i*4+3]==i*4+3,"BGRA conversion");
    }
    // Hypothesized packed tail placement for a 4x4 + 2x2 chain.
    std::fill(tiled.begin(),tiled.end(),0);
    for(int i=0;i<16;++i) fill(512+indices[i],i*4);
    constexpr int small[4]={0,1,4,5};
    for(int i=0;i<4;++i) fill(384+small[i],100+i*4);
    t.dxgi=28; t.levels=2;
    auto mip0=texdict::Read(tiled,t,0,0), mip1=texdict::Read(tiled,t,0,1);
    check(mip0==raw && mip1.size()==16,"mip dimensions");
    for(int i=0;i<16;++i) check(mip1[i]==100+i,"packed mip pixel");
    // A linear 1-row palette as described by SixNG. Diagnostic only.
    std::fill(tiled.begin(),tiled.end(),0);
    for(int i=0;i<16;++i) fill(i,20+i*4);
    t.width=16; t.height=1; t.levels=1;
    auto palette=texdict::Read(tiled,t);
    bool linear=true; for(int i=0;i<64;++i) if(palette[i]!=20+i) linear=false;
    std::cout<<"Linear palette diagnostic: "<<(linear?"matches":"differs")<<" from current reader\n";
}
static void ddsInterchange() {
    // Original 4x4 DX10 DDS fixture using the documented 2D RGBA8 layout.
    std::vector<uint8_t> d(148+64,0);
    auto put=[&](size_t at,uint32_t v) {
        for(int i=0;i<4;++i) d.at(at+i)=uint8_t(v>>(8*i));
    };
    std::memcpy(d.data(),"DDS ",4);
    put(4,124); put(8,0x100f); put(12,4); put(16,4); put(20,16); put(28,1);
    put(76,32); put(80,4); put(84,0x30315844); put(108,0x1000);
    put(128,28); put(132,3); put(140,1);
    for(int i=0;i<64;++i) d[148+i]=uint8_t(i);
    auto picture=texdict::ShowFile(d);
    check(picture.width==4 && picture.height==4 && picture.rgba.size()==64,"DDS size");
    for(int i=0;i<64;++i) check(picture.rgba[i]==i,"DDS channel");
    d.resize(160); bool rejected=false;
    try {texdict::ShowFile(d);} catch(const std::runtime_error&) {rejected=true;}
    check(rejected,"truncated DDS");
}
int main() {
    try {
        ddsInterchange();
        pixels();
        std::vector<uint8_t> b(0x300,0);
        auto put=[&](size_t at,uint64_t v,int n){for(int i=0;i<n;++i) b.at(at+i)=uint8_t(v>>(8*i));};
        // Synthetic fields follow the current reader's layout. No native asset is included.
        put(0x20,0x50000080,8); put(0x28,1,2);
        put(0x30,0x50000090,8); put(0x38,1,2);
        put(0x80,0x12345678,4); put(0x90,0x50000100,8);
        put(0x118,0x50000200,8); put(0x130,0x50000180,8);
        put(0x138,64,2); put(0x13a,32,2); put(0x13c,1,2);
        put(0x13f,71,1); put(0x142,4,1); put(0x160,0x41,1);
        std::memcpy(b.data()+0x180,"sample",7);
        auto list=texdict::List(b,0x300);
        check(list.size()==1 && list[0].hash==0x12345678 && list[0].width==64 &&
              list[0].height==32 && list[0].depth==1 && list[0].dxgi==71 &&
              list[0].levels==4 && list[0].kind=="2d" && list[0].pixels==0x200 &&
              list[0].name=="sample","metadata mismatch");
        // Diagnostic only: a researched name-block layout has its string at +8.
        // This is not a native sample and is not a compatibility assertion.
        std::memset(b.data()+0x180,0,32);
        std::memcpy(b.data()+0x188,"sample",7);
        auto block=texdict::List(b,0x300);
        std::cout<<"Name-block diagnostic: expected sample, reader returned '"<<block.at(0).name<<"'\n";
        b.resize(0x110); bool rejected=false;
        try {texdict::List(b,0x300);} catch(const std::runtime_error&) {rejected=true;}
        check(rejected,"truncation not rejected");
        std::cout<<"Synthetic texture metadata checks passed\n"; return 0;
    } catch(const std::exception& e) {std::cerr<<e.what()<<'\n'; return 1;}
}
