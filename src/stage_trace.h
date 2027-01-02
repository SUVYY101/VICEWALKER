#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <psapi.h>
#include <chrono>
#include <mutex>
#include <string>
#include <vector>
#include <sstream>
#include <iomanip>
#include <array>
#include <algorithm>

namespace stage_trace {
struct Event {
    std::string name;
    DWORD thread;
    double start, elapsed, cpu;
    SIZE_T privateBytes, workingSet;
};
inline const auto epoch=std::chrono::steady_clock::now();
inline std::mutex& mutex() {static std::mutex m; return m;}
inline std::vector<Event>& events() {static std::vector<Event> e; return e;}
inline double now() {return std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-epoch).count();}
inline double threadCpu() {
    FILETIME a,b,k,u;
    if(!GetThreadTimes(GetCurrentThread(),&a,&b,&k,&u)) return 0;
    ULARGE_INTEGER x,y; x.LowPart=k.dwLowDateTime; x.HighPart=k.dwHighDateTime;
    y.LowPart=u.dwLowDateTime; y.HighPart=u.dwHighDateTime;
    return (x.QuadPart+y.QuadPart)*.0001;
}
struct Scope {
    const char* name; double start,cpu;
    explicit Scope(const char* n):name(n),start(now()),cpu(threadCpu()) {}
    ~Scope() {
        double end=now(), used=threadCpu()-cpu;
        PROCESS_MEMORY_COUNTERS_EX m{}; m.cb=sizeof(m);
        GetProcessMemoryInfo(GetCurrentProcess(),(PROCESS_MEMORY_COUNTERS*)&m,sizeof(m));
        std::lock_guard<std::mutex> lock(mutex());
        if(events().size()<16384) events().push_back({name,GetCurrentThreadId(),start,end-start,used,m.PrivateUsage,m.WorkingSetSize});
    }
};
struct FrameSample {double time,work,present;};
inline std::array<FrameSample,8192>& frames() {static std::array<FrameSample,8192> f{}; return f;}
inline size_t& frameCount() {static size_t n=0; return n;}
inline void frame(double work,double present) {
    auto n=frameCount()++; frames()[n%frames().size()]={now(),work,present};
}
inline std::string csv() {
    std::lock_guard<std::mutex> lock(mutex());
    std::ostringstream out; out<<"stage,thread,start_ms,elapsed_ms,thread_cpu_ms,private_bytes,working_set\n";
    for(const auto& e:events()) out<<e.name<<","<<e.thread<<","<<e.start<<","<<e.elapsed<<","<<e.cpu<<","<<e.privateBytes<<","<<e.workingSet<<"\n";
    size_t count=std::min(frameCount(),frames().size());
    for(size_t i=0;i<count;++i) {auto f=frames()[(frameCount()-count+i)%frames().size()];
        out<<"ui_frame_work,"<<GetCurrentThreadId()<<","<<f.time<<","<<f.work<<",0,0,0\n";
        out<<"ui_present,"<<GetCurrentThreadId()<<","<<f.time<<","<<f.present<<",0,0,0\n";}
    return out.str();
}
}
