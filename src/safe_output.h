#pragma once
#include <filesystem>
#include <string>
#include <stdexcept>
#include <vector>
#include <atomic>
#include <algorithm>
#include <cctype>
#include <cstring>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace safe_output {
namespace fs=std::filesystem;
// Validate every component, including Windows device names and stream syntax.
inline void component(const fs::path& p) {
    auto s=p.wstring();
    if(s.empty() || s==L"." || s==L".." || s.back()==L'.' || s.back()==L' ' ||
       s.find_first_of(L"<>:\"/\\|?*")!=std::wstring::npos)
        throw std::runtime_error("Unsafe output filename");
    for(auto c:s) if(c<32) throw std::runtime_error("Unsafe output filename");
    auto stem=s.substr(0,s.find(L'.'));
    for(auto& c:stem) if(c>=L'a' && c<=L'z') c-=32;
    if(stem==L"CON" || stem==L"PRN" || stem==L"AUX" || stem==L"NUL" ||
       (stem.size()==4 && (stem.substr(0,3)==L"COM" || stem.substr(0,3)==L"LPT") &&
        stem[3]>=L'1' && stem[3]<=L'9'))
        throw std::runtime_error("Reserved output filename");
}
#ifdef _WIN32
inline thread_local fs::path ownedStage;
struct Directories {
    std::vector<HANDLE> handles;
    ~Directories(){for(auto i=handles.rbegin();i!=handles.rend();++i) CloseHandle(*i);}
    Directories(const Directories&)=delete;
    Directories()=default;
    void lock(const fs::path& p) {
        HANDLE h=CreateFileW(p.c_str(),FILE_LIST_DIRECTORY|FILE_READ_ATTRIBUTES,FILE_SHARE_READ|FILE_SHARE_WRITE|(p==ownedStage ? FILE_SHARE_DELETE : 0),
            nullptr,OPEN_EXISTING,FILE_FLAG_BACKUP_SEMANTICS|FILE_FLAG_OPEN_REPARSE_POINT,nullptr);
        if(h==INVALID_HANDLE_VALUE) throw std::runtime_error("Cannot lock output directory");
        BY_HANDLE_FILE_INFORMATION info{};
        if(!GetFileInformationByHandle(h,&info) || !(info.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY) ||
           (info.dwFileAttributes&FILE_ATTRIBUTE_REPARSE_POINT)) {
            CloseHandle(h); throw std::runtime_error("Redirected output directory");
        }
        handles.push_back(h);
    }
    fs::path pin(const fs::path& input,bool create=false) {
        if(input.empty()) throw std::runtime_error("Empty output path");
        auto p=fs::absolute(input);
        if(p.root_name().native().size()!=2 || p.root_name().native()[1]!=L':')
            throw std::runtime_error("Only local output paths are supported");
        auto current=p.root_path(); lock(current);
        for(auto& part:p.relative_path()) {
            component(part); current/=part;
            if(create && !CreateDirectoryW(current.c_str(),nullptr) && GetLastError()!=ERROR_ALREADY_EXISTS)
                throw std::runtime_error("Cannot create output directory");
            lock(current);
        }
        return current;
    }
};
struct File {
    HANDLE h=INVALID_HANDLE_VALUE;
    bool committed=false;
    ~File() {
        if(h!=INVALID_HANDLE_VALUE) {
            if(!committed) {FILE_DISPOSITION_INFO d{TRUE}; SetFileInformationByHandle(h,FileDispositionInfo,&d,sizeof d);}
            CloseHandle(h);
        }
    }
};
// Parent handles deny deletion throughout creation and rename. The temporary
// file is created exclusively and remains open through the atomic rename.
inline void write(const fs::path& dest,const void* data,size_t size,bool replace=false) {
    component(dest.filename());
    Directories dirs;
    auto parent=dirs.pin(dest.parent_path().empty()?fs::current_path():dest.parent_path());
    auto target=parent/dest.filename();
    static std::atomic<unsigned long> serial{0};
    File f;
    for(int i=0;i<128 && f.h==INVALID_HANDLE_VALUE;++i) {
        auto tmp=parent/(L".vicewalker-"+std::to_wstring(GetCurrentProcessId())+L"-"+std::to_wstring(++serial)+L".tmp");
        f.h=CreateFileW(tmp.c_str(),GENERIC_WRITE|DELETE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
        if(f.h==INVALID_HANDLE_VALUE && GetLastError()!=ERROR_FILE_EXISTS && GetLastError()!=ERROR_ALREADY_EXISTS)
            throw std::runtime_error("Cannot create output staging file");
    }
    if(f.h==INVALID_HANDLE_VALUE) throw std::runtime_error("Cannot reserve output staging file");
    size_t pos=0;
    while(pos<size) {
        DWORD n=0, amount=(DWORD)std::min<size_t>(size-pos,1024*1024);
        if(!WriteFile(f.h,(const char*)data+pos,amount,&n,nullptr) || !n)
            throw std::runtime_error("Cannot write output file");
        pos+=n;
    }
    if(!FlushFileBuffers(f.h)) throw std::runtime_error("Cannot flush output file");
    auto name=target.wstring();
    std::vector<unsigned char> storage(sizeof(FILE_RENAME_INFO)+name.size()*sizeof(wchar_t));
    auto* r=reinterpret_cast<FILE_RENAME_INFO*>(storage.data());
    r->ReplaceIfExists=replace; r->RootDirectory=nullptr;
    r->FileNameLength=(DWORD)(name.size()*sizeof(wchar_t));
    memcpy(r->FileName,name.data(),r->FileNameLength);
    if(!SetFileInformationByHandle(f.h,FileRenameInfo,r,(DWORD)storage.size()))
        throw std::runtime_error("Cannot commit output file (destination may already exist)");
    f.committed=true;
}
inline void renameHandle(HANDLE h,const fs::path& target,bool replace) {
    auto name=target.wstring();
    std::vector<unsigned char> storage(sizeof(FILE_RENAME_INFO)+name.size()*sizeof(wchar_t));
    auto* r=reinterpret_cast<FILE_RENAME_INFO*>(storage.data());
    r->ReplaceIfExists=replace; r->RootDirectory=nullptr;
    r->FileNameLength=(DWORD)(name.size()*sizeof(wchar_t));
    memcpy(r->FileName,name.data(),r->FileNameLength);
    if(!SetFileInformationByHandle(h,FileRenameInfo,r,(DWORD)storage.size()))
        throw std::runtime_error("Cannot commit output (destination may already exist)");
}
// Keep the staging handle and all parent directory handles for the entire
// stream lifetime. Uncommitted streams are removed by handle.
class Stream {
    Directories dirs;
    File file;
    fs::path target;
    std::vector<unsigned char> buffer=std::vector<unsigned char>(1024*1024);
    size_t used=0;
    void flushBuffer() {
        size_t pos=0;
        while(pos<used) {
            DWORD n=0, amount=(DWORD)(used-pos);
            if(!WriteFile(file.h,buffer.data()+pos,amount,&n,nullptr) || !n)
                throw std::runtime_error("Cannot write stream");
            pos+=n;
        }
        used=0;
    }
public:
    explicit Stream(const fs::path& dest) {
        component(dest.filename());
        auto parent=dirs.pin(dest.parent_path().empty()?fs::current_path():dest.parent_path());
        target=parent/dest.filename();
        static std::atomic<unsigned long> serial{0};
        for(int i=0;i<128 && file.h==INVALID_HANDLE_VALUE;++i) {
            auto tmp=parent/(L".vicewalker-stream-"+std::to_wstring(GetCurrentProcessId())+L"-"+std::to_wstring(++serial)+L".tmp");
            file.h=CreateFileW(tmp.c_str(),GENERIC_READ|GENERIC_WRITE|DELETE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
            if(file.h==INVALID_HANDLE_VALUE && GetLastError()!=ERROR_FILE_EXISTS && GetLastError()!=ERROR_ALREADY_EXISTS)
                throw std::runtime_error("Cannot create stream staging file");
        }
        if(file.h==INVALID_HANDLE_VALUE) throw std::runtime_error("Cannot reserve stream staging file");
    }
    Stream(const Stream&)=delete;
    void put(const void* data,size_t size) {
        size_t pos=0;
        while(pos<size) {
            size_t n=std::min(size-pos,buffer.size()-used);
            memcpy(buffer.data()+used,(const char*)data+pos,n);
            pos+=n; used+=n;
            if(used==buffer.size()) flushBuffer();
        }
    }
    void rewind() {
        flushBuffer();
        LARGE_INTEGER zero{};
        if(!SetFilePointerEx(file.h,zero,nullptr,FILE_BEGIN)) throw std::runtime_error("Cannot seek stream");
    }
    size_t read(void* data,DWORD size) {
        DWORD n=0;
        if(!ReadFile(file.h,data,size,&n,nullptr)) throw std::runtime_error("Cannot read stream");
        return n;
    }
    void commit(bool replace=true) {
        flushBuffer();
        if(!FlushFileBuffers(file.h)) throw std::runtime_error("Cannot flush stream");
        renameHandle(file.h,target,replace);
        file.committed=true;
        CloseHandle(file.h);
        file.h=INVALID_HANDLE_VALUE;
    }
};
// The stage handle denies deletion by other processes until publication.
// On failure the incomplete directory is retained for manual inspection.
struct Tree {
    Directories parents;
    HANDLE handle=INVALID_HANDLE_VALUE;
    fs::path stage,target;
    explicit Tree(const fs::path& dest) {
        component(dest.filename());
        auto parent=parents.pin(dest.parent_path().empty()?fs::current_path():dest.parent_path());
        target=parent/dest.filename();
        stage=target; stage+=L".partial";
        if(!CreateDirectoryW(stage.c_str(),nullptr)) throw std::runtime_error("Cannot reserve project staging directory");
        handle=CreateFileW(stage.c_str(),DELETE|FILE_READ_ATTRIBUTES,FILE_SHARE_READ|FILE_SHARE_WRITE,
            nullptr,OPEN_EXISTING,FILE_FLAG_BACKUP_SEMANTICS|FILE_FLAG_OPEN_REPARSE_POINT,nullptr);
        BY_HANDLE_FILE_INFORMATION info{};
        if(handle==INVALID_HANDLE_VALUE || !GetFileInformationByHandle(handle,&info) ||
           !(info.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY) || (info.dwFileAttributes&FILE_ATTRIBUTE_REPARSE_POINT)) {
            if(handle!=INVALID_HANDLE_VALUE) CloseHandle(handle);
            throw std::runtime_error("Cannot lock staging directory");
        }
        if(!ownedStage.empty()) {CloseHandle(handle); throw std::runtime_error("Nested staging is unsupported");}
        ownedStage=stage;
    }
    Tree(const Tree&)=delete;
    ~Tree(){ownedStage.clear(); if(handle!=INVALID_HANDLE_VALUE) CloseHandle(handle);}
    void commit(){renameHandle(handle,target,false);}
};
inline void directory(const fs::path& p) {Directories d; d.pin(p,true);}
#else
// Portable builds do not provide the Windows directory-handle guarantee.
inline void write(const fs::path&,const void*,size_t,bool=false) {
    throw std::runtime_error("Safe output is unavailable on this platform");
}
inline void directory(const fs::path&) {throw std::runtime_error("Safe output is unavailable on this platform");}
struct Tree { fs::path stage; explicit Tree(const fs::path&) {throw std::runtime_error("Safe output unavailable");} void commit(){throw std::runtime_error("Safe output unavailable");} };
#endif
inline void write(const fs::path& dest,const std::string& bytes,bool replace=false) {
    write(dest,bytes.data(),bytes.size(),replace);
}
}
