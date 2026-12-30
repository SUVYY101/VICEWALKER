#include "preview_hdr.h"
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
int main() {
    using namespace preview_hdr;
    Image im; im.width=8; im.height=2; im.rgb.resize(8*2*3);
    for(size_t i=0;i<im.rgb.size();i+=3) {im.rgb[i]=2; im.rgb[i+1]=1; im.rgb[i+2]=0.5f;}
    auto baked=Bake(im);
    if(baked.size()!=Width*Height*Levels*4) return 1;
    for(size_t i=0;i<baked.size();i+=4)
        if(std::abs(baked[i]-2)>0.001f || std::abs(baked[i+1]-1)>0.001f || std::abs(baked[i+2]-0.5f)>0.001f) return 2;
    if(!Bake(Image{}).empty()) return 3;
    auto path=std::filesystem::temp_directory_path() / "vicewalker-synthetic-hdr-test.hdr";
    {
        std::ofstream f(path,std::ios::binary);
        f<<"#?RADIANCE\nFORMAT=32-bit_rle_rgbe\n\n-Y 1 +X 8\n";
        const unsigned char header[]={2,2,0,8}; f.write((const char*)header,4);
        for(unsigned char v : {128,64,32,130}) {unsigned char run[]={136,v}; f.write((const char*)run,2);}
    }
    Image decoded; std::string error;
    bool ok=Read(path.wstring(),decoded,error);
    std::filesystem::remove(path);
    if(!ok || decoded.width!=8 || std::abs(decoded.rgb[0]-2)>0.001f) {std::cerr<<error; return 4;}
    if(Read(path.wstring(),decoded,error)) return 5;
    return 0;
}
