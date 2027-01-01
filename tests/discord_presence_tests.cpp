#include "discord_presence.h"
#include "json.h"
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <psapi.h>
#include <atomic>
#include <chrono>
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <thread>
#include <vector>
using namespace std::chrono;
static void Check(bool b,const char* msg) {if(!b) throw std::runtime_error(msg);}
template<class F> static bool Wait(F f,int ms=12000) {
    auto end=steady_clock::now()+milliseconds(ms);
    while(steady_clock::now()<end) {if(f()) return true; std::this_thread::sleep_for(milliseconds(20));}
    return false;
}
struct Server {
    std::atomic<bool> quit{false},drop{false};
    std::atomic<int> activities{0},connections{0},clears{0};
    std::mutex m; std::string last;
    std::thread t;
    Server():t([this]{Run();}) {}
    ~Server(){quit=true;if(t.joinable()) t.join();}
    std::string Last(){std::lock_guard<std::mutex> l(m);return last;}
    void Run() {
        std::wstring name=L"\\\\.\\pipe\\vicewalker-presence-test-"+std::to_wstring(GetCurrentProcessId());
        HANDLE h=INVALID_HANDLE_VALUE; bool connected=false; std::vector<unsigned char> buf;
        auto close=[&]{if(h!=INVALID_HANDLE_VALUE) {DisconnectNamedPipe(h);CloseHandle(h);} h=INVALID_HANDLE_VALUE;connected=false;buf.clear();};
        auto send=[&](uint32_t op,const std::string& body) {
            uint32_t head[]={op,(uint32_t)body.size()}; DWORD n=0;
            WriteFile(h,head,8,&n,nullptr); WriteFile(h,body.data(),(DWORD)body.size(),&n,nullptr);
        };
        while(!quit) {
            if(drop.exchange(false)) close();
            if(h==INVALID_HANDLE_VALUE) {
                h=CreateNamedPipeW(name.c_str(),PIPE_ACCESS_DUPLEX,PIPE_TYPE_BYTE|PIPE_READMODE_BYTE|PIPE_NOWAIT,1,65536,65536,0,nullptr);
                if(h==INVALID_HANDLE_VALUE) {Sleep(20);continue;}
            }
            if(!connected) {
                if(ConnectNamedPipe(h,nullptr) || GetLastError()==ERROR_PIPE_CONNECTED) {connected=true;++connections;}
                else {Sleep(10);continue;}
            }
            unsigned char tmp[4096]; DWORD n=0;
            if(!ReadFile(h,tmp,sizeof tmp,&n,nullptr)) {
                auto e=GetLastError(); if(e==ERROR_BROKEN_PIPE) {close();continue;}
            }
            if(n) buf.insert(buf.end(),tmp,tmp+n);
            while(buf.size()>=8) {
                uint32_t head[2]; memcpy(head,buf.data(),8);
                if(head[1]>65536) {close();break;}
                if(buf.size()<8+head[1]) break;
                std::string body((char*)buf.data()+8,head[1]);buf.erase(buf.begin(),buf.begin()+8+head[1]);
                if(head[0]==0) {send(3,"ping");send(1,"{\"evt\":\"READY\"}");}
                else if(head[0]==1) {
                    try {
                        auto j=json::Parse(body);
                        if(j["args"]["activity"].isNull()) ++clears;
                        else {std::lock_guard<std::mutex> l(m);last=body;++activities;}
                        send(1,"{\"cmd\":\"SET_ACTIVITY\",\"nonce\":\""+j["nonce"].str()+"\"}");
                    } catch(...) {close();break;}
                }
            }
            Sleep(5);
        }
        close();
    }
};
int main(int argc,char** argv) {
    if(argc>1 && std::string(argv[1])=="--idle-benchmark") {
        presence::Service service;
        service.Start(std::filesystem::temp_directory_path()/("vw-presence-bench-"+std::to_string(GetCurrentProcessId())+".ini"));
        FILETIME c,e,k0,u0,k1,u1; GetProcessTimes(GetCurrentProcess(),&c,&e,&k0,&u0);
        auto begin=steady_clock::now(); Sleep(5000);
        GetProcessTimes(GetCurrentProcess(),&c,&e,&k1,&u1);
        auto ticks=[](FILETIME f){return (uint64_t(f.dwHighDateTime)<<32)|f.dwLowDateTime;};
        PROCESS_MEMORY_COUNTERS mem{};mem.cb=sizeof mem;
        GetProcessMemoryInfo(GetCurrentProcess(),&mem,sizeof mem);
        double wall=duration<double>(steady_clock::now()-begin).count();
        double cpu=(ticks(k1)+ticks(u1)-ticks(k0)-ticks(u0))/1e7;
        std::cout<<"Disabled worker test process: CPU "<<cpu<<" s / "<<wall
                 <<" s, working set "<<mem.WorkingSetSize/1048576.0<<" MiB\n";
        service.Stop();return 0;
    }
    try {
        using namespace presence;
        Check(ValidId("123456789012345678") && !ValidId("C:\\private"),"ID validation");
        const Workspace all[]={Workspace::Idle,Workspace::World,Workspace::Project,Workspace::Interiors,
            Workspace::Vehicles,Workspace::Showroom,Workspace::Clothes,Workspace::Model,Workspace::Textures,Workspace::Archives};
        const char* texts[]={"Coding Leonida","Exploring Leonida","Building Vice City","Crafting Interiors",
            "Exploring Vehicles","Inside the Showroom","Customizing Characters","Inspecting Models","Exploring Textures","Browsing Archives"};
        Preferences p; p.enabled=true;p.applicationId="123456789012345678";
        for(size_t i=0;i<sizeof(all)/sizeof(*all);++i) {
            auto j=json::Parse(BuildActivity({all[i],""},p,123));
            Check(j["state"].str().find(texts[i])!=std::string::npos,"workspace mapping");
            Check(j["timestamps"]["start"].i64()==123,"timer");
            Check(j["buttons"].size()==2,"buttons");
            Check(j["buttons"][size_t(0)]["url"].str()=="https://github.com/SUVYY101/VICEWALKER","download link");
            Check(j["buttons"][size_t(1)]["url"].str()=="https://fluxer.com/channels/1587898844031483908/1587898844031483943","community link");
            Check(j["assets"]["large_image"].str()=="vicewalker","large icon");
        }
        p.asset=true;p.timer=false;p.links=false;p.version=false;p.workspace=false;
        auto safe=BuildActivity({Workspace::World,"C:\\Users\\private"},p,123);
        Check(safe.find("private")==std::string::npos && safe.find("timestamps")==std::string::npos &&
              safe.find("buttons")==std::string::npos,"privacy switches");
        p=Preferences{};p.enabled=true;p.applicationId="123456789012345678";
        auto file=std::filesystem::temp_directory_path()/("vicewalker-presence-test-"+std::to_string(GetCurrentProcessId())+".ini");
        Server server; Service service;service.Start(file);service.SetPreferences(p);
        Check(Wait([&]{return server.activities>=1;}),"initial activity");
        for(size_t i=1;i<sizeof(all)/sizeof(*all);++i) {
            service.Update({all[i],""});
            Check(Wait([&]{return server.Last().find(texts[i])!=std::string::npos;}),"transition");
        }
        service.Update({Workspace::Vehicles,"toros"});
        Check(Wait([&]{return server.Last().find("Exploring Vehicles")!=std::string::npos;}),"vehicle transition");
        server.drop=true;
        Check(Wait([&]{return server.connections>=2 && server.activities>=3;}),"reconnect");
        p.enabled=false;service.SetPreferences(p);
        Check(Wait([&]{return server.clears>=1;}),"disable clears");
        service.Stop(); Service restored;restored.Start(file);
        auto loaded=restored.GetPreferences();
        Check(!loaded.enabled && loaded.applicationId==p.applicationId && loaded.timer,"persistence");
        restored.Stop(); std::filesystem::remove(file);
        std::cout<<"Presence tests passed (local simulated RPC).\n";return 0;
    } catch(const std::exception& e) {std::cerr<<e.what()<<"\n";return 1;}
}
