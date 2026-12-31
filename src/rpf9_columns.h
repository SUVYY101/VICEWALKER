#pragma once
#include <cstdint>
#include <cstring>
#include <stdexcept>
#include <vector>

// Read-only RPF9 column access. Unlike the compact place cache, the original
// decoded TOC retains auxiliary hashes and column indices.
namespace rpf9_columns {
constexpr uint64_t Name=0x73BCB72DCE74F11Full, Joaat=0xB7076B6245D35FB5ull;
constexpr uint64_t Resource=0xBA180AFB232D1B4Bull, Wide=0x33F70DFAF2C50989ull, Compact=0x4EAA16DD829995BCull;
constexpr uint64_t Encryption=0x286030A358A789FBull;
class Table {
    const std::vector<uint8_t>& b;
    uint32_t columns=0, trailing=0, width=0;
    size_t descriptors=0,index=0,values=0,index2=0,values2=0;
    template<class T> T read(size_t at) const {
        if(at>b.size() || sizeof(T)>b.size()-at) throw std::runtime_error("RPF9 column outside table");
        T v; memcpy(&v,b.data()+at,sizeof v); return v;
    }
public:
    uint32_t rows=0;
    explicit Table(const std::vector<uint8_t>& bytes):b(bytes) {
        if(b.size()<64 || memcmp(b.data(),"9FPR",4)) throw std::runtime_error("not an RPF9 table");
        uint32_t second=read<uint32_t>(8), n1=read<uint16_t>(26), size2=read<uint32_t>(28);
        columns=read<uint16_t>(32); trailing=read<uint16_t>(34); rows=read<uint32_t>(36); width=b[44];
        size_t a=b[45]&1, mask=a?~size_t(15):~size_t(7);
        if((width!=1 && width!=2 && width!=4) || trailing>columns) throw std::runtime_error("bad RPF9 columns");
        size_t s2=(64+8*size_t(n1)+8*a+7)&mask;
        descriptors=(s2+size2+8*a+7)&mask;
        if(descriptors>b.size() || columns>(b.size()-descriptors)/24) throw std::runtime_error("truncated RPF9 descriptors");
        index=(descriptors+24*size_t(columns)+width-1)&~size_t(width-1);
        values=(index+width*size_t(rows)*(columns-trailing)+7)&~size_t(7);
        index2=(size_t(second)+width-1)&~size_t(width-1);
        values2=(index2+width*size_t(rows)*trailing+7)&~size_t(7);
    }
    int column(uint64_t hash) const {
        for(uint32_t i=0;i<columns;++i) if(read<uint64_t>(descriptors+24*i)==hash) return (int)i;
        return -1;
    }
    const uint8_t* value(uint32_t row,int c,size_t need) const {
        if(c<0 || (uint32_t)c>=columns || row>=rows) return nullptr;
        uint32_t main=columns-trailing; bool tail=(uint32_t)c>=main;
        size_t at=(tail?index2:index)+width*(size_t(row)*(tail?trailing:main)+(tail?c-main:c));
        if(at>b.size() || width>b.size()-at) return nullptr;
        uint32_t i=0; memcpy(&i,b.data()+at,width);
        if((width==1 && i==255) || (width==2 && i==65535) || (width==4 && i==UINT32_MAX)) return nullptr;
        size_t d=descriptors+24*size_t(c), size=read<uint16_t>(d+16);
        if(i>=read<uint32_t>(d+8)) return nullptr;
        uint64_t v=(tail?values2:values)+uint64_t(read<uint32_t>(d+12))+uint64_t(i)*size;
        if(size<need || v>b.size() || size>b.size()-v) return nullptr;
        return b.data()+(size_t)v;
    }
    template<class F> void entries(F visit) const {
        // Resolve descriptors once, not once per row.
        struct Cached { const Table* t; int n,j,r,w,c,e; };
        Cached x{this,column(Name),column(Joaat),column(Resource),column(Wide),column(Compact),column(Encryption)};
        for(uint32_t row=0;row<rows;++row) {
            auto get=[&](uint64_t h,size_t n)->const uint8_t* {
                int c=h==Name?x.n:h==Joaat?x.j:h==Resource?x.r:h==Wide?x.w:h==Compact?x.c:h==Encryption?x.e:-1;
                return value(row,c,n);
            };
            visit(row,get);
        }
    }
};
}
