#include "media_core.h"
#include <cstdio>
int main() {
    using namespace media_core;
    int bad=0; auto check=[&](bool v,const char* msg){if(!v){std::fprintf(stderr,"%s\n",msg);++bad;}};
    Pcm p; p.rate=48000;p.channels=2;p.samples={0,1000,-32768,32767,100,-100};
    Pcm mono;mono.rate=22050;mono.channels=1;mono.samples={0,123,-456};Pcm monoOut;std::string monoErr;
    check(Wave(WaveBytes(mono),monoOut,monoErr) && monoOut.samples==mono.samples && monoOut.channels==1,"mono PCM roundtrip");
    auto b=WaveBytes(p); Pcm q;std::string e;
    check(Wave(b,q,e) && q.samples==p.samples && q.rate==p.rate && q.channels==2,"PCM roundtrip");
    check(SampleOffset(q,1)==6 && Duration(q)==3.0/48000,"sample bounds");
    check(Waveform(q,3)[1]==1,"wave peaks");
    check(FrameAt(1,30000,1001,100)==29 && FrameAt(99,30,1,10)==9,"frame timing");
    b.resize(20);check(!Wave(b,q,e),"reject truncated chunks");
    check(!Wave({},q,e),"reject empty input");
    std::vector<uint8_t> bank(58,0);
    memcpy(bank.data(),"ADAT",4);bank[4]=1;bank[6]=0;bank[8]=1;bank[12]=40;
    auto put=[&](size_t off,uint32_t v){for(int i=0;i<4;++i) bank[off+i]=uint8_t(v>>(8*i));};
    put(16,2u<<29|42u);
    uint64_t fmt=(uint64_t(0xfa)<<56)|(uint64_t(20)<<28)|40;
    uint64_t dat=(uint64_t(0x55)<<56)|(uint64_t(2)<<28)|60;
    bank.resize(62);put(20,(uint32_t)fmt);put(24,(uint32_t)(fmt>>32));
    put(28,(uint32_t)dat);put(32,(uint32_t)(dat>>32));
    put(40,1);bank[48]=0x80;bank[49]=0xbb;bank[59]=0;bank[60]=0x34;bank[61]=0x12;
    std::vector<BankTrack> tracks;
    check(Bank(bank,tracks,e) && tracks.size()==1 && tracks[0].playable,"AWC directory");
    check(BankPcm(bank,tracks[0],q) && q.rate==48000 && q.samples[0]==0x1234,"AWC PCM");
    bank[6]=2;check(Bank(bank,tracks,e) && !tracks[0].playable,"encrypted AWC not playable");
    bank.resize(22);check(!Bank(bank,tracks,e),"truncated AWC");
    return bad?1:0;
}
