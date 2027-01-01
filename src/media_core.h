#pragma once
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <cmath>
#include <string>
#include <vector>
namespace media_core {
struct Pcm { uint32_t rate=0, channels=0; std::vector<int16_t> samples; };
inline uint16_t U16(const uint8_t* p) {return uint16_t(p[0])|uint16_t(p[1])<<8;}
inline uint32_t U32(const uint8_t* p) {return uint32_t(U16(p))|uint32_t(U16(p+2))<<16;}
inline bool Wave(const std::vector<uint8_t>& b,Pcm& out,std::string& error) {
    if(b.size()<12 || memcmp(b.data(),"RIFF",4) || memcmp(b.data()+8,"WAVE",4)) {error="Expected a RIFF WAVE file";return false;}
    size_t end=std::min<uint64_t>(b.size(),uint64_t(U32(b.data()+4))+8), data=0, size=0;
    uint16_t format=0,ch=0,bits=0,align=0; uint32_t rate=0;
    for(size_t p=12;p+8<=end;) {
        uint32_t n=U32(b.data()+p+4); size_t start=p+8;
        if(n>end-start) {error="Truncated WAV chunk";return false;}
        if(!memcmp(b.data()+p,"fmt ",4) && n>=16) {
            format=U16(b.data()+start);ch=U16(b.data()+start+2);rate=U32(b.data()+start+4);
            align=U16(b.data()+start+12);bits=U16(b.data()+start+14);
        } else if(!memcmp(b.data()+p,"data",4) && !data) {data=start;size=n;}
        p=start+n+(n&1);
    }
    if(format!=1 || bits!=16 || (ch!=1 && ch!=2) || rate<8000 || rate>192000 || align!=ch*2 ||
       !data || !size || size%align || size>256ull*1024*1024) {error="Only mono/stereo 16-bit PCM WAV is supported";return false;}
    Pcm pcm;pcm.rate=rate;pcm.channels=ch;pcm.samples.resize(size/2);
    for(size_t i=0;i<pcm.samples.size();++i) pcm.samples[i]=(int16_t)U16(b.data()+data+i*2);
    out=std::move(pcm);return true;
}
inline double Duration(const Pcm& p) {return p.rate && p.channels?double(p.samples.size()/p.channels)/p.rate:0;}
inline size_t SampleOffset(const Pcm& p,double seconds) {
    if(!p.rate || !p.channels || !std::isfinite(seconds)) return 0;
    double frame=std::clamp(seconds*p.rate,0.0,double(p.samples.size()/p.channels));
    return size_t(frame)*p.channels;
}
inline uint32_t FrameAt(double time,uint32_t num,uint32_t den,uint32_t count) {
    if(!num || !den || !count || !std::isfinite(time)) return 0;
    return (uint32_t)std::clamp(std::floor(std::max(0.,time)*num/den),0.,double(count-1));
}
inline std::vector<float> Waveform(const Pcm& p,size_t bins=512) {
    std::vector<float> peaks(bins,0); if(!bins || p.samples.empty()) return peaks;
    for(size_t i=0;i<p.samples.size();++i) {
        size_t bin=std::min(bins-1,i*bins/p.samples.size());
        peaks[bin]=std::max(peaks[bin],std::abs((int)p.samples[i])/32768.f);
    }
    return peaks;
}
inline std::vector<uint8_t> WaveBytes(const Pcm& p) {
    if(!p.rate || !p.channels || p.samples.size()>(UINT32_MAX-36)/2) return {};
    std::vector<uint8_t> b; b.reserve(44+p.samples.size()*2);
    auto str=[&](const char* s){b.insert(b.end(),s,s+4);};
    auto u16=[&](uint16_t n){b.push_back(n&255);b.push_back(n>>8);};
    auto u32=[&](uint32_t n){u16(n&65535);u16(n>>16);};
    uint32_t size=(uint32_t)p.samples.size()*2;
    str("RIFF");u32(36+size);str("WAVE");str("fmt ");u32(16);u16(1);u16((uint16_t)p.channels);
    u32(p.rate);u32(p.rate*p.channels*2);u16((uint16_t)(p.channels*2));u16(16);str("data");u32(size);
    for(auto x:p.samples) u16((uint16_t)x); return b;
}
struct BankTrack {
    uint32_t id=0,rate=0,samples=0,offset=0,size=0,channels=0;
    uint8_t codec=255;bool playable=false;
};
// Read the directory only. Offsets are relative to the supplied bank.
inline bool Bank(const std::vector<uint8_t>& b,std::vector<BankTrack>& tracks,std::string& error) {
    if(b.size()<16 || memcmp(b.data(),"ADAT",4)) {error="Unsupported AWC header or byte order";return false;}
    uint32_t flags=U32(b.data()+4), count=U32(b.data()+8), data=U32(b.data()+12);
    if((flags&65535)!=1 || count==0 || count>20000 || data>b.size() || data<16) {error="Invalid AWC directory";return false;}
    bool vi=(flags>>24)==255;
    size_t pos=16;
    if(vi && (flags&0x00400000)) pos+=4;
    bool indices=vi?(flags&0x00010000)!=0:((flags>>16)&1)!=0;
    if(indices) pos+=size_t(count)*2;
    if(vi && (flags&0x00200000)) pos+=size_t(count+1)*4;
    if(pos>data || count>(data-pos)/4) {error="Truncated AWC stream table";return false;}
    size_t chunks=pos+size_t(count)*4;
    std::vector<BankTrack> result;result.reserve(count);
    for(uint32_t i=0;i<count;++i) {
        uint32_t v=U32(b.data()+pos+i*4);BankTrack t;t.id=v&0x1fffffff;
        for(uint32_t j=0;j<(v>>29);++j) {
            if(chunks>data || data-chunks<8) {error="Truncated AWC chunk table";return false;}
            uint64_t raw=uint64_t(U32(b.data()+chunks))|(uint64_t(U32(b.data()+chunks+4))<<32);chunks+=8;
            uint32_t off=raw&0xfffffff, len=(raw>>28)&0xfffffff;uint8_t type=raw>>56;
            if(len && (off<data || off>b.size() || len>b.size()-off)) {error="Invalid AWC chunk bounds";return false;}
            if(type==0x55) {t.offset=off;t.size=len;}
            if((type==0x76 || type==0xfa) && len>=20) {
                t.samples=U32(b.data()+off);t.rate=U16(b.data()+off+8);
                if(vi && len>=30) {t.codec=b[off+28];t.channels=b[off+29];}
                else if(!vi) {t.codec=b[off+19];t.channels=1;}
            }
        }
        bool protectedLegacy=!vi && (flags&0x000e0000)!=0;
        bool pcm=t.codec==0 && t.channels>=1 && t.channels<=2 && uint64_t(t.samples)*2<=t.size;
        bool opus=vi && t.codec==11 && t.size>2;
        t.playable=!protectedLegacy && (pcm || opus) && t.samples>0 && t.samples<=128u*1024*1024 && t.size<=256u*1024*1024;
        result.push_back(t);
    }
    if(vi && chunks!=data) {error="Unexpected AWC directory size";return false;}
    tracks=std::move(result);return true;
}
inline bool BankPcm(const std::vector<uint8_t>& b,const BankTrack& t,Pcm& p) {
    if(!t.playable || t.codec!=0 || t.offset>b.size() || uint64_t(t.samples)*2>b.size()-t.offset) return false;
    p={};p.rate=t.rate;p.channels=t.channels;p.samples.resize(t.samples);
    for(size_t i=0;i<p.samples.size();++i) p.samples[i]=(int16_t)U16(b.data()+t.offset+2*i);
    return true;
}
}