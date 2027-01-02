#pragma once
#include <filesystem>
#include <fstream>
#include <string>
#include <stdexcept>
#include <algorithm>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif
namespace secure_io {
namespace fs=std::filesystem;
// Reject redirected paths and read through the very handle that was checked.
inline std::string read(const fs::path& path, uintmax_t limit) {
#ifdef _WIN32
    auto absolute=fs::absolute(path).lexically_normal();
    auto name=absolute.native();
    std::wstring expanded(32768,L'\0');
    DWORD longLen=GetLongPathNameW(name.c_str(),expanded.data(),(DWORD)expanded.size());
    if(longLen && longLen<expanded.size()) { expanded.resize(longLen); name=expanded; }
    if(name.find(L':',2)!=std::wstring::npos) throw std::runtime_error("Alternate streams are unsupported");
    HANDLE h=CreateFileW(name.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,
                         FILE_FLAG_OPEN_REPARSE_POINT|FILE_FLAG_SEQUENTIAL_SCAN,nullptr);
    if(h==INVALID_HANDLE_VALUE) throw std::runtime_error("Cannot securely open file");
    struct Close {HANDLE h; ~Close(){CloseHandle(h);}} close{h};
    BY_HANDLE_FILE_INFORMATION info{};
    if(!GetFileInformationByHandle(h,&info) || GetFileType(h)!=FILE_TYPE_DISK ||
       (info.dwFileAttributes & (FILE_ATTRIBUTE_REPARSE_POINT|FILE_ATTRIBUTE_DIRECTORY)))
        throw std::runtime_error("Linked or non-regular file");
    std::wstring final(32768,L'\0');
    DWORD n=GetFinalPathNameByHandleW(h,final.data(),(DWORD)final.size(),FILE_NAME_NORMALIZED|VOLUME_NAME_DOS);
    if(!n || n>=final.size()) throw std::runtime_error("Cannot resolve file handle");
    final.resize(n);
    if(final.rfind(L"\\\\?\\UNC\\",0)==0 || final.rfind(L"\\\\?\\",0)!=0)
        throw std::runtime_error("Unsupported file location");
    final=final.substr(4);
    if(CompareStringOrdinal(final.c_str(),-1,name.c_str(),-1,TRUE)!=CSTR_EQUAL)
        throw std::runtime_error("Redirected file path");
    uint64_t size=(uint64_t(info.nFileSizeHigh)<<32)|info.nFileSizeLow;
    if(size>limit || size>SIZE_MAX) throw std::runtime_error("File exceeds size limit");
    std::string bytes((size_t)size,'\0');
    size_t offset=0;
    while(offset<bytes.size()) {
        DWORD got=0, chunk=(DWORD)std::min<size_t>(bytes.size()-offset,1024*1024);
        if(!ReadFile(h,bytes.data()+offset,chunk,&got,nullptr) || !got)
            throw std::runtime_error("File read failed");
        offset+=got;
    }
    return bytes;
#else
    if(fs::canonical(path)!=fs::absolute(path).lexically_normal() || !fs::is_regular_file(path))
        throw std::runtime_error("Redirected or non-regular file");
    auto size=fs::file_size(path);
    if(size>limit) throw std::runtime_error("File exceeds size limit");
    std::ifstream f(path,std::ios::binary); std::string bytes((size_t)size,'\0');
    if(!f.read(bytes.data(),(std::streamsize)size)) throw std::runtime_error("File read failed");
    return bytes;
#endif
}
inline void copy(const fs::path& from,const fs::path& to,uintmax_t limit) {
    auto bytes=read(from,limit);
    std::ofstream f(to,std::ios::binary|std::ios::trunc);
    if(!f.write(bytes.data(),(std::streamsize)bytes.size()) || !f.flush())
        throw std::runtime_error("Cannot write file");
}
}
