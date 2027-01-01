// Optional research diagnostic. Supply a separately checked-out bcdec header.
#include "ttpf.h"
#define BCDEC_IMPLEMENTATION
#include "bcdec.h"
#include <array>
#include <algorithm>
#include <cstdio>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#ifdef BCDEC_COMPARE_BCPACK
extern "C" int bcpack_bc6h_half(const uint8_t*,size_t,size_t,size_t,size_t,size_t,int,uint16_t*,size_t);
#endif

int main() {
    using ttpf::Codec;
    uint32_t state=0x614dcafe;
    auto randomByte=[&] { state^=state<<13; state^=state>>17; state^=state<<5; return uint8_t(state); };
    const Codec formats[]={Codec::BC1,Codec::BC3,Codec::BC4,Codec::BC5,Codec::BC7};
    const char* names[]={"BC1","BC3","BC4","BC5","BC7"};
    for(int f=0;f<5;++f) {
        int different=0,maxDelta=0; uint64_t total=0;
        for(int block=0;block<4096;++block) {
            // Aligned storage accommodates reference implementations using wide loads.
            alignas(16) std::array<uint8_t,16> input{};
            alignas(16) std::array<uint8_t,64> actual{}, reference{};
            for(auto& x:input) x=randomByte();
            if(f==4 && input[0]==0) input[0]=1;
            int bytes=(f==0 || f==2)?8:16;
            ttpf::DecodeBC(formats[f],input.data(),bytes,4,4,actual.data(),false);
            if(f==0) bcdec_bc1(input.data(),reference.data(),16);
            if(f==1) bcdec_bc3(input.data(),reference.data(),16);
            if(f==2 || f==3) {
                std::array<uint8_t,32> channels{};
                if(f==2) bcdec_bc4(input.data(),channels.data(),4);
                else bcdec_bc5(input.data(),channels.data(),8);
                for(int p=0;p<16;++p) {
                    reference[p*4]=channels[p*(f==2?1:2)];
                    reference[p*4+1]=f==2?reference[p*4]:channels[p*2+1];
                    reference[p*4+2]=f==2?reference[p*4]:0; reference[p*4+3]=255;
                }
            }
            if(f==4) bcdec_bc7(input.data(),reference.data(),16);
            bool mismatch=false;
            for(int i=0;i<64;++i) {
                int delta=std::abs(int(actual[i])-int(reference[i]));
                mismatch|=delta!=0; maxDelta=std::max(maxDelta,delta); total+=delta;
            }
            different+=mismatch;
        }
        std::printf("%s blocks=4096 differing=%d max_channel_delta=%d mean_abs_delta=%.4f\n",
                    names[f],different,maxDelta,double(total)/(4096*64));
    }
#ifdef BCDEC_COMPARE_BCPACK
    for(int sign=0;sign<2;++sign) {
        int different=0,errors=0; unsigned maxBits=0;
        for(int block=0;block<4096;++block) {
            alignas(16) std::array<uint8_t,16> input{};
            alignas(16) std::array<uint16_t,48> actual{},reference{};
            for(auto& x:input) x=randomByte();
            if(bcpack_bc6h_half(input.data(),16,1,1,4,4,sign,actual.data(),actual.size())!=0) {
                ++errors; continue;
            }
            // bcdec's half-float pitch is measured in uint16_t elements.
            bcdec_bc6h_half(input.data(),reference.data(),12,sign);
            bool mismatch=false;
            for(size_t i=0;i<actual.size();++i) {
                unsigned delta=unsigned(std::abs(int(actual[i])-int(reference[i])));
                mismatch|=delta!=0; maxBits=std::max(maxBits,delta);
            }
            different+=mismatch;
        }
        std::printf("BC6H_%s blocks=4096 differing=%d errors=%d max_half_bit_delta=%u\n",
                    sign?"signed":"unsigned",different,errors,maxBits);
    }
#endif
}
