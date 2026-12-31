#pragma once
#include <algorithm>
#include <cstdint>
#include <cwctype>
#include <istream>
#include <ostream>
#include <string>
#include <vector>

namespace recent_folders {
inline constexpr size_t Limit=8;
inline void Remember(std::vector<std::wstring>& paths,const std::wstring& path) {
    if(path.empty() || path.size()>32767) return;
    paths.erase(std::remove_if(paths.begin(),paths.end(),[&](const auto& p) {
        return p.size()==path.size() && std::equal(p.begin(),p.end(),path.begin(),
            [](wchar_t a,wchar_t b){return std::towlower(a)==std::towlower(b);});
    }),paths.end());
    paths.insert(paths.begin(),path);
    if(paths.size()>Limit) paths.resize(Limit);
}
inline void Write(std::ostream& out,const std::vector<std::wstring>& paths) {
    uint32_t count=(uint32_t)std::min(paths.size(),Limit);
    out.write((const char*)&count,sizeof count);
    for(size_t i=0;i<count;i++) {
        uint32_t n=(uint32_t)paths[i].size(); out.write((const char*)&n,sizeof n);
        out.write((const char*)paths[i].data(),n*sizeof(wchar_t));
    }
}
inline bool Read(std::istream& in,std::vector<std::wstring>& paths) {
    uint32_t count=0; if(!in.read((char*)&count,sizeof count) || count>Limit) return false;
    std::vector<std::wstring> next;
    for(uint32_t i=0;i<count;i++) {
        uint32_t n=0; if(!in.read((char*)&n,sizeof n) || !n || n>32767) return false;
        std::wstring p(n,L'\0');
        if(!in.read((char*)p.data(),n*sizeof(wchar_t))) return false;
        next.push_back(std::move(p));
    }
    paths=std::move(next); return true;
}
}
