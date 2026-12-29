#pragma once
// Synthetic ViceWalker validation format. This is not a native game format.
#include <algorithm>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <vector>

namespace vw_validation {
using Bytes=std::vector<uint8_t>;
struct Record { uint32_t id, dependency; std::string name; }; // dependency 0 means none
constexpr size_t MaxRecords=4096, MaxName=1024, Header=48, Stride=16;
inline void Require(bool ok,const char* message) { if(!ok) throw std::runtime_error(message); }
inline size_t Align(size_t n) { return (n+15)&~size_t(15); }
inline void Put(Bytes& b,size_t at,uint64_t v,int n) {
    Require(at<=b.size() && size_t(n)<=b.size()-at,"write bounds");
    for(int i=0;i<n;++i) b[at+i]=uint8_t(v>>(8*i));
}
inline uint64_t Get(const Bytes& b,size_t at,int n) {
    Require(at<=b.size() && size_t(n)<=b.size()-at,"read bounds");
    uint64_t v=0; for(int i=0;i<n;++i) v|=uint64_t(b[at+i])<<(8*i); return v;
}
inline Bytes Serialize(std::vector<Record> records) {
    Require(records.size()<=MaxRecords,"record limit");
    std::sort(records.begin(),records.end(),[](const Record& a,const Record& b){return a.id<b.id;});
    for(size_t i=0;i<records.size();++i) {
        const auto& r=records[i];
        Require(r.id && (!i || records[i-1].id!=r.id),"duplicate or zero id");
        Require(r.name.size()<=MaxName && r.name.find('\0')==std::string::npos,"invalid name");
        if(r.dependency) {
            auto it=std::lower_bound(records.begin(),records.end(),r.dependency,
                [](const Record& a,uint32_t id){return a.id<id;});
            Require(it!=records.end() && it->id==r.dependency,"missing dependency");
        }
    }
    size_t reloc=Align(Header+records.size()*Stride), strings=Align(reloc+records.size()*4);
    Bytes b(strings,0); b[0]='V'; b[1]='W'; b[2]='S'; b[3]='F';
    Put(b,4,1,4); Put(b,8,Header,4); Put(b,16,records.size(),4);
    Put(b,20,Header,4); Put(b,24,reloc,4); Put(b,28,records.size(),4); Put(b,32,strings,4);
    for(size_t i=0;i<records.size();++i) {
        size_t at=Header+i*Stride;
        Put(b,at,records[i].id,4); Put(b,at+4,records[i].dependency,4);
        Put(b,at+8,b.size(),8); Put(b,reloc+i*4,at+8,4);
        b.insert(b.end(),records[i].name.begin(),records[i].name.end()); b.push_back(0);
    }
    b.resize(Align(b.size()),0); Put(b,12,b.size(),4); return b;
}
inline std::vector<Record> Parse(const Bytes& b) {
    Require(b.size()>=Header && b.size()<=32*1024*1024,"invalid length");
    Require(b[0]=='V' && b[1]=='W' && b[2]=='S' && b[3]=='F',"invalid magic");
    Require(Get(b,4,4)==1 && Get(b,8,4)==Header && Get(b,12,4)==b.size(),"invalid header");
    size_t count=Get(b,16,4), table=Get(b,20,4), reloc=Get(b,24,4), rc=Get(b,28,4), strings=Get(b,32,4);
    Require(count<=MaxRecords && table==Header && rc==count &&
        reloc==Align(Header+count*Stride) && strings==Align(reloc+count*4) && strings<=b.size(),"invalid sections");
    std::vector<Record> out;
    for(size_t i=0;i<count;++i) {
        size_t at=table+i*Stride;
        Require(Get(b,reloc+i*4,4)==at+8,"invalid relocation");
        uint64_t ptr=Get(b,at+8,8);
        Require(ptr>=strings && ptr<b.size(),"invalid string pointer");
        size_t p=(size_t)ptr, end=p;
        while(end<b.size() && b[end] && end-p<=MaxName) ++end;
        Require(end<b.size() && !b[end] && end-p<=MaxName,"unterminated name");
        out.push_back({uint32_t(Get(b,at,4)),uint32_t(Get(b,at+4,4)),
                       std::string(b.begin()+p,b.begin()+end)});
    }
    // Canonical comparison also rejects reserved bytes, aliases, nonzero padding and unsorted IDs.
    Require(Serialize(out)==b,"noncanonical encoding"); return out;
}
}
