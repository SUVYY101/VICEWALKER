#include "synthetic_resource_validation.h"
#include "packed_tangent.h"
#include <iostream>
#include <random>
using namespace vw_validation;
static void check(bool v,const char* msg) {if(!v) throw std::runtime_error(msg);}
// Independent reader for the synthetic format. Does not call Get, Parse, Align or Serialize.
static void independent(const Bytes& b,size_t expected) {
    auto word=[&](size_t p,size_t n) {
        check(p<=b.size() && n<=b.size()-p,"independent bounds");
        uint64_t v=0; while(n) {--n; v=(v<<8)|b[p+n];} return v;
    };
    check(b.size()>=48 && std::string(b.begin(),b.begin()+4)=="VWSF","independent magic");
    check(word(4,4)==1 && word(12,4)==b.size() && word(16,4)==expected,"independent header");
    size_t records=word(20,4), reloc=word(24,4), strings=word(32,4);
    check(records==48 && reloc%16==0 && strings%16==0 && b.size()%16==0,"independent alignment");
    check(records+expected*16<=reloc && reloc+expected*4<=strings && strings<=b.size(),"independent sections");
    uint32_t previous=0; std::vector<uint32_t> ids, deps;
    for(size_t i=0;i<expected;++i) {
        size_t p=records+16*i; auto id=uint32_t(word(p,4)); auto dep=uint32_t(word(p+4,4));
        check(id>previous,"independent id"); previous=id; ids.push_back(id); deps.push_back(dep);
        check(word(reloc+4*i,4)==p+8,"independent relocation");
        auto s=word(p+8,8); check(s>=strings && s<b.size(),"independent pointer");
        check(std::find(b.begin()+s,b.end(),uint8_t(0))!=b.end(),"independent terminator");
    }
    for(auto d:deps) if(d) check(std::find(ids.begin(),ids.end(),d)!=ids.end(),"independent dependency");
}
static void rejects(const Bytes& b) {
    try { Parse(b); } catch(const std::runtime_error&) {return;}
    throw std::runtime_error("malformed input accepted");
}
int main() {
    try {
        // Wide normal near +Z. The decoded tangent must be perpendicular to it.
        for (uint32_t angle : {0u, 127u, 512u, 1023u}) {
            uint32_t word=0x80000000u | (angle<<20) | (512u<<10) | 512u;
            float t[4], mirrored[4];
            packed_tangent::Decode(word,t);
            packed_tangent::Decode(word|0x40000000u,mirrored);
            const float nx=512.f/511.5f-1, nz=1-2*nx;
            check(std::abs(t[0]*nx+t[1]*nx+t[2]*nz)<0.0001f,"tangent perpendicular");
            check(std::abs(t[0]*t[0]+t[1]*t[1]+t[2]*t[2]-1)<0.0001f,"tangent unit length");
            check(t[3]==1 && mirrored[3]==-1,"tangent handedness");
        }
        float narrow[4];
        packed_tangent::Decode((63u<<16)|(63u<<23),narrow);
        check(std::abs(narrow[2])>0.99f && narrow[3]==1,"narrow tangent");
        std::vector<Record> r={{9,3,"room"},{3,0,"texture"},{14,9,"portal"}};
        Bytes b=Serialize(r); independent(b,3); auto parsed=Parse(b);
        check(parsed.size()==3 && parsed[0].id==3 && parsed[1].dependency==3,"roundtrip");
        std::reverse(r.begin(),r.end()); check(Serialize(r)==b,"determinism");
        auto empty=Serialize({}); independent(empty,0); check(Parse(empty).empty(),"empty");
        for(size_t n=0;n<b.size();++n) rejects(Bytes(b.begin(),b.begin()+n));
        for(size_t at:{size_t(0),size_t(4),size_t(8),size_t(12),size_t(16),size_t(20),
                       size_t(24),size_t(28),size_t(32),size_t(36),size_t(48),size_t(52),size_t(56)}) {
            auto bad=b; bad[at]^=0x80; rejects(bad);
        }
        auto bad=b; bad[size_t(Get(b,24,4))]^=1; rejects(bad);
        bool failed=false; try {Serialize({{1,2,"missing"}});} catch(const std::runtime_error&) {failed=true;}
        check(failed,"missing reference accepted");
        failed=false; try {Serialize({{1,0,"a"},{1,0,"b"}});} catch(const std::runtime_error&) {failed=true;}
        check(failed,"duplicate accepted");
        std::cout<<"Synthetic serialization and independent parser checks passed\n"; return 0;
    } catch(const std::exception& e) {std::cerr<<e.what()<<'\n'; return 1;}
}
