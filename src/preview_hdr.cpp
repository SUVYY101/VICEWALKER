#include "preview_hdr.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <sstream>

namespace preview_hdr {
namespace {
constexpr float Pi = 3.14159265358979323846f;
using V = std::array<float,3>;
V add(V a,V b) { return {a[0]+b[0],a[1]+b[1],a[2]+b[2]}; }
V mul(V a,float b) { return {a[0]*b,a[1]*b,a[2]*b}; }
float dot(V a,V b) { return a[0]*b[0]+a[1]*b[1]+a[2]*b[2]; }
V cross(V a,V b) { return {a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0]}; }
V unit(V a) { return mul(a,1/std::sqrt(std::max(dot(a,a),1e-20f))); }
float radical(unsigned x) {
    x=(x<<16)|(x>>16); x=((x&0x55555555u)<<1)|((x&0xAAAAAAAAu)>>1);
    x=((x&0x33333333u)<<2)|((x&0xCCCCCCCCu)>>2);
    x=((x&0x0F0F0F0Fu)<<4)|((x&0xF0F0F0F0u)>>4);
    x=((x&0x00FF00FFu)<<8)|((x&0xFF00FF00u)>>8);
    return x*2.3283064365386963e-10f;
}
V direction(float u,float v) {
    float t=v*Pi, p=(u-0.5f)*2*Pi;
    return {std::sin(t)*std::cos(p),std::sin(t)*std::sin(p),std::cos(t)};
}
V sample(const Image& im,V d) {
    float u=std::atan2(d[1],d[0])/(2*Pi)+0.5f;
    float v=std::acos(std::clamp(d[2],-1.0f,1.0f))/Pi;
    float x=u*im.width-0.5f,y=v*im.height-0.5f;
    int ix=(int)std::floor(x),iy=(int)std::floor(y);
    float fx=x-ix,fy=y-iy; V c{};
    for(int j=0;j<2;j++) for(int i=0;i<2;i++) {
        int xx=((ix+i)%im.width+im.width)%im.width, yy=std::clamp(iy+j,0,im.height-1);
        float w=(i?fx:1-fx)*(j?fy:1-fy);
        for(int k=0;k<3;k++) c[k]+=im.rgb[((size_t)yy*im.width+xx)*3+k]*w;
    }
    return c;
}
}
bool Read(const std::wstring& path,Image& out,std::string& error) {
    std::ifstream f(std::filesystem::path(path),std::ios::binary);
    auto fail=[&](const char* e){error=e; return false;};
    if(!f) return fail("Cannot open HDR image");
    std::string line;
    if(!std::getline(f,line) || (line.find("#?RADIANCE")!=0 && line.find("#?RGBE")!=0))
        return fail("Expected a Radiance RGBE image");
    bool format=false;
    while(std::getline(f,line)) {
        if(!line.empty() && line.back()=='\r') line.pop_back();
        if(line.empty()) break;
        if(line=="FORMAT=32-bit_rle_rgbe") format=true;
    }
    if(!format || !std::getline(f,line)) return fail("Unsupported HDR format");
    std::istringstream dims(line); std::string y,x; int w=0,h=0;
    if(!(dims>>y>>h>>x>>w) || y!="-Y" || x!="+X" || w<1 || h<1 || w>8192 || h>4096 ||
        (size_t)w*h>16777216) return fail("Expected bounded -Y +X equirectangular dimensions");
    Image im; im.width=w; im.height=h; im.rgb.resize((size_t)w*h*3);
    std::vector<unsigned char> row((size_t)w*4);
    auto byte=[&]()->int {return f.get();};
    for(int r=0;r<h;r++) {
        unsigned char head[4]; if(!f.read((char*)head,4)) return fail("Truncated HDR scanline");
        if(w>=8 && w<=32767 && head[0]==2 && head[1]==2 && !(head[2]&128)) {
            if(((head[2]<<8)|head[3])!=w) return fail("Invalid HDR scanline width");
            for(int c=0;c<4;c++) for(int col=0;col<w;) {
                int n=byte(); if(n<=0) return fail("Invalid HDR run");
                if(n>128) {
                    n-=128; int v=byte(); if(v<0 || n>w-col) return fail("Invalid HDR run");
                    for(int i=0;i<n;i++) row[(col++)*4+c]=(unsigned char)v;
                } else {
                    if(n>w-col) return fail("Invalid HDR literal");
                    for(int i=0;i<n;i++) {int v=byte(); if(v<0) return fail("Truncated HDR literal"); row[(col++)*4+c]=(unsigned char)v;}
                }
            }
        } else {
            if(head[0]==1 && head[1]==1 && head[2]==1) return fail("Legacy RGBE run encoding is unsupported");
            std::copy(head,head+4,row.begin());
            if(w>1 && !f.read((char*)row.data()+4,(w-1)*4)) return fail("Truncated RGBE pixels");
            for(int col=0;col<w;col++) if(row[col*4]==1 && row[col*4+1]==1 && row[col*4+2]==1)
                return fail("Legacy RGBE run encoding is unsupported");
        }
        for(int col=0;col<w;col++) {
            int e=row[col*4+3]; float scale=e ? std::ldexp(1.0f,e-136) : 0;
            for(int c=0;c<3;c++) im.rgb[((size_t)r*w+col)*3+c]=row[col*4+c]*scale;
        }
    }
    out=std::move(im); error.clear(); return true;
}
std::vector<float> Bake(const Image& im) {
    if(im.width<1 || im.height<1 || im.rgb.size()!=(size_t)im.width*im.height*3) return {};
    std::vector<float> out((size_t)Width*Height*Levels*4);
    constexpr unsigned N=96;
    for(int level=0;level<Levels;level++) for(int y=0;y<Height;y++) for(int x=0;x<Width;x++) {
        V n=direction((x+0.5f)/Width,(y+0.5f)/Height);
        V t=unit(cross(std::abs(n[2])>0.95f ? V{0,1,0} : V{0,0,1},n)), b=cross(n,t), sum{};
        float total=0, rough=level/5.0f, alpha=std::max(rough*rough,0.001f);
        if(level==0) {sum=sample(im,n); total=1;}
        else for(unsigned i=0;i<N;i++) {
            float u=(i+0.5f)/N, phi=2*Pi*radical(i), ct,st,weight=1; V l;
            if(level==6) {
                ct=std::sqrt(1-u); st=std::sqrt(u);
                l=add(mul(n,ct),add(mul(t,st*std::cos(phi)),mul(b,st*std::sin(phi))));
            } else {
                ct=std::sqrt((1-u)/(1+(alpha*alpha-1)*u)); st=std::sqrt(std::max(0.0f,1-ct*ct));
                V h=add(mul(n,ct),add(mul(t,st*std::cos(phi)),mul(b,st*std::sin(phi))));
                l=add(mul(h,2*dot(n,h)),mul(n,-1)); weight=std::max(dot(n,l),0.0f);
            }
            if(weight>0) {sum=add(sum,mul(sample(im,l),weight)); total+=weight;}
        }
        size_t at=(((size_t)level*Height+y)*Width+x)*4;
        for(int c=0;c<3;c++) out[at+c]=sum[c]/std::max(total,1e-6f);
        out[at+3]=1;
    }
    return out;
}
}
