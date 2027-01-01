#pragma once
#ifndef MINIZ_NO_ZLIB_COMPATIBLE_NAMES
#define MINIZ_NO_ZLIB_COMPATIBLE_NAMES
#endif
#include "../third_party/miniz/miniz.h"
#include <filesystem>
#include <fstream>
#include <atomic>
#include <set>
#include <vector>
#include <string>
#include <algorithm>
#include <cctype>
#include <stdexcept>

namespace porter {
namespace fs=std::filesystem;
inline std::vector<fs::path> extractVehicleZip(const fs::path& archive,const fs::path& destination,
                                              const std::atomic_bool& cancel) {
    constexpr uint64_t limit=256ull*1024*1024;
    auto size=fs::file_size(archive);
    if(size>limit || !size || !fs::is_directory(destination)) throw std::runtime_error("Invalid ZIP or destination");
    std::vector<unsigned char> bytes((size_t)size);
    std::ifstream input(archive,std::ios::binary);
    if(!input.read((char*)bytes.data(),bytes.size())) throw std::runtime_error("Cannot read ZIP");
    mz_zip_archive zip{};
    if(!mz_zip_reader_init_mem(&zip,bytes.data(),bytes.size(),0)) throw std::runtime_error("Invalid ZIP archive");
    struct Close {mz_zip_archive* z; ~Close(){mz_zip_reader_end(z);}} close{&zip};
    struct Entry {mz_uint index; fs::path relative; uint64_t size; bool directory;};
    std::vector<Entry> entries;
    std::set<std::string> names;
    uint64_t total=0;
    auto count=mz_zip_reader_get_num_files(&zip);
    if(count>10000) throw std::runtime_error("Too many ZIP entries");
    auto lowerZip=[](std::string s){for(auto& c:s) c=(char)std::tolower((unsigned char)c); return s;};
    for(mz_uint i=0;i<count;++i) {
        mz_zip_archive_file_stat st{};
        if(!mz_zip_reader_file_stat(&zip,i,&st)) throw std::runtime_error("Invalid ZIP entry");
        auto mode=(st.m_external_attr>>16)&0170000;
        if(mz_zip_reader_is_file_encrypted(&zip,i) || (mode && mode!=0100000 && mode!=0040000))
            throw std::runtime_error("Encrypted or special ZIP entry");
        auto len=mz_zip_reader_get_filename(&zip,i,nullptr,0);
        if(len<2 || len>4096) throw std::runtime_error("Invalid ZIP filename");
        std::vector<char> buf(len);
        if(mz_zip_reader_get_filename(&zip,i,buf.data(),len)!=len) throw std::runtime_error("Invalid ZIP filename");
        std::string name(buf.data()); std::replace(name.begin(),name.end(),'\\','/');
        if(name.empty() || name[0]=='/' || name.find(':')!=std::string::npos) throw std::runtime_error("Unsafe ZIP path");
        bool directory=st.m_is_directory!=0;
        if(directory && name.back()=='/') name.pop_back();
        fs::path rel=fs::u8path(name);
        size_t depth=0;
        for(auto& part:rel) {
            auto n=part.u8string(), low=lowerZip(n);
            auto stem=low.substr(0,low.find('.'));
            bool reserved=stem=="con" || stem=="prn" || stem=="aux" || stem=="nul" ||
                (stem.size()==4 && (stem.substr(0,3)=="com" || stem.substr(0,3)=="lpt") && stem[3]>='1' && stem[3]<='9');
            if(n.empty() || n=="." || n==".." || n.back()=='.' || n.back()==' ' || reserved ||
               std::any_of(n.begin(),n.end(),[](unsigned char c){return c<32;}) || ++depth>32)
                throw std::runtime_error("Unsafe ZIP path");
        }
        if(!depth || rel.has_root_path() || !names.insert(lowerZip(rel.generic_u8string())).second)
            throw std::runtime_error("Duplicate or invalid ZIP path");
        if(st.m_uncomp_size>limit-total) throw std::runtime_error("ZIP exceeds extraction budget");
        total+=st.m_uncomp_size;
        entries.push_back({i,rel,st.m_uncomp_size,directory});
    }
    std::vector<fs::path> models;
    for(auto& e:entries) {
        if(cancel) throw std::runtime_error("Import cancelled");
        auto dest=destination/e.relative;
        if(e.directory) {fs::create_directories(dest); continue;}
        fs::create_directories(dest.parent_path());
        if(fs::exists(dest)) throw std::runtime_error("ZIP destination already exists");
        std::vector<unsigned char> data((size_t)std::max<uint64_t>(1,e.size));
        if(!mz_zip_reader_extract_to_mem(&zip,e.index,data.data(),(size_t)e.size,0))
            throw std::runtime_error("ZIP decompression or CRC failed");
        std::ofstream f(dest,std::ios::binary); f.write((const char*)data.data(),(std::streamsize)e.size); f.close();
        if(!f) throw std::runtime_error("Cannot write extracted file");
        auto ext=lowerZip(dest.extension().u8string());
        if(ext==".obj" || ext==".gltf" || ext==".glb" || ext==".fbx" || ext==".blend") models.push_back(dest);
    }
    return models;
}
}
