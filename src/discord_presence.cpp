#include "safe_output.h"
#include "discord_presence.h"
#include "json.h"
#include "alpha_diagnostics.h"
#include <algorithm>
#include <chrono>
#include <cctype>
#include <cstdint>
#include <fstream>
#include <sstream>
#include <utility>
#include <vector>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#else
#include <sys/socket.h>
#include <sys/un.h>
#include <fcntl.h>
#include <poll.h>
#include <unistd.h>
#include <cerrno>
#include <cstring>
#include <cstdlib>
#endif

namespace presence {
using namespace std::chrono;
static std::string Quote(const std::string& s) {
    std::string out="\"";
    const char hex[]="0123456789abcdef";
    for(unsigned char c:s) {
        if(c=='"' || c=='\\') {out+='\\';out+=(char)c;}
        else if(c<32) {out+="\\u00";out+=hex[c>>4];out+=hex[c&15];}
        else out+=(char)c;
    }
    return out+'"';
}
const char* WorkspaceText(Workspace w) {
    switch(w) {
    case Workspace::World:return "Exploring Leonida";
    case Workspace::Project:return "Building Vice City";
    case Workspace::Interiors:return "Crafting Interiors";
    case Workspace::Vehicles:return "Exploring Vehicles";
    case Workspace::Showroom:return "Inside the Showroom";
    case Workspace::Clothes:return "Customizing Characters";
    case Workspace::Model:return "Inspecting Models";
    case Workspace::Textures:return "Exploring Textures";
    case Workspace::Archives:return "Browsing Archives";
    default:return "Coding Leonida";
    }
}
// Optional asset keys. Upload only those that have been registered in the application.
const char* WorkspaceIcon(Workspace w) {
    switch(w) {
    case Workspace::World:return "world";
    case Workspace::Project:return "project";
    case Workspace::Interiors:return "interiors";
    case Workspace::Vehicles:return "vehicles";
    case Workspace::Showroom:return "showroom";
    case Workspace::Clothes:return "clothes";
    case Workspace::Model:return "model";
    case Workspace::Textures:return "textures";
    case Workspace::Archives:return "archives";
    default:return "";
    }
}
bool ValidId(const std::string& s) {
    return s.size()>=17 && s.size()<=20 && s[0]!='0' &&
        std::all_of(s.begin(),s.end(),[](unsigned char c){return c>='0' && c<='9';});
}
static bool SafeAsset(const std::string& s) {
    return !s.empty() && s.size()<=48 &&
        std::all_of(s.begin(),s.end(),[](unsigned char c){return (c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='_';});
}
std::string BuildActivity(const Activity& a,const Preferences& p,std::time_t start) {
    std::string state=p.workspace?WorkspaceText(a.workspace):"";
    if(p.asset && SafeAsset(a.publicAsset)) state+=(state.empty()?"":" | ")+a.publicAsset;
    if(p.version) state+=(state.empty()?"":" | ")+std::string("v")+alpha::Version;
    std::string out="{\"type\":0,\"details\":\"Coding Leonida\"";
    if(!state.empty()) out+=",\"state\":"+Quote(state);
    out+=",\"assets\":{\"large_image\":\"vicewalker\",\"large_text\":\"ViceWalker — World & Resource Editor\"";
    if(p.workspace && p.workspaceIcons && *WorkspaceIcon(a.workspace)) {
        out+=",\"small_image\":"+Quote(WorkspaceIcon(a.workspace));
        out+=",\"small_text\":"+Quote(WorkspaceText(a.workspace));
    }
    out+="}";
    if(p.timer && start>0) out+=",\"timestamps\":{\"start\":"+std::to_string((long long)start)+"}";
    if(p.links) out+=",\"buttons\":[{\"label\":\"Download ViceWalker\",\"url\":\"https://github.com/SUVYY101/VICEWALKER\"},{\"label\":\"Fluxer Community\",\"url\":\"https://fluxer.com/channels/1587898844031483908/1587898844031483943\"}]";
    return out+"}";
}
static Preferences Load(const std::filesystem::path& file) {
    Preferences p; p.applicationId="1588421235631718443"; std::ifstream in(file); std::string key,value;
    while(in>>key>>value) {
        bool b=value=="1";
        if(key=="enabled") p.enabled=b;
        else if(key=="workspace") p.workspace=b;
        else if(key=="asset") p.asset=b;
        else if(key=="version") p.version=b;
        else if(key=="timer") p.timer=b;
        else if(key=="links") p.links=b;
        else if(key=="icons") p.workspaceIcons=b;
        else if(key=="application_id" && ValidId(value)) p.applicationId=value;
    }
    return p;
}
static void Save(const std::filesystem::path& file,const Preferences& p) {
    std::ostringstream out;
    out<<"enabled "<<p.enabled<<"\nworkspace "<<p.workspace<<"\nasset "<<p.asset
       <<"\nversion "<<p.version<<"\ntimer "<<p.timer<<"\nlinks "<<p.links<<"\nicons "<<p.workspaceIcons
       <<"\napplication_id "<<(ValidId(p.applicationId)?p.applicationId:"unset")<<"\n";
    try {safe_output::directory(file.parent_path()); safe_output::write(file,out.str(),true);} catch(const std::exception&) {}
}
// Discord RPC framing uses little-endian uint32 opcode and length. All I/O is
// confined to the worker and bounded so shutdown cannot wait on Discord.
class Pipe {
#ifdef _WIN32
    HANDLE h=INVALID_HANDLE_VALUE;
    bool Transfer(bool write,void* data,size_t size) {
        auto* p=static_cast<unsigned char*>(data);
        while(size) {
            OVERLAPPED ov{}; ov.hEvent=CreateEventW(nullptr,TRUE,FALSE,nullptr);
            if(!ov.hEvent) return false;
            DWORD n=0; BOOL ok=write?WriteFile(h,p,(DWORD)size,&n,&ov):ReadFile(h,p,(DWORD)size,&n,&ov);
            if(!ok && GetLastError()==ERROR_IO_PENDING) {
                if(WaitForSingleObject(ov.hEvent,400)!=WAIT_OBJECT_0) {
                    CancelIoEx(h,&ov); GetOverlappedResult(h,&ov,&n,TRUE); CloseHandle(ov.hEvent); return false;
                }
                ok=GetOverlappedResult(h,&ov,&n,FALSE);
            }
            CloseHandle(ov.hEvent);
            if(!ok || !n) return false;
            p+=n;size-=n;
        }
        return true;
    }
#else
    int fd=-1;
    bool Transfer(bool write,void* data,size_t size) {
        auto* p=static_cast<unsigned char*>(data);
        while(size) {
            pollfd f{fd,(short)(write?POLLOUT:POLLIN),0};
            if(poll(&f,1,400)<=0) return false;
            auto n=write?send(fd,p,size,MSG_NOSIGNAL):recv(fd,p,size,0);
            if(n<=0) return false;
            p+=n;size-=(size_t)n;
        }
        return true;
    }
#endif
public:
    ~Pipe(){Close();}
    void Close() {
#ifdef _WIN32
        if(h!=INVALID_HANDLE_VALUE) {CloseHandle(h);h=INVALID_HANDLE_VALUE;}
#else
        if(fd>=0) {close(fd);fd=-1;}
#endif
    }
    bool Open() {
        Close();
        for(int i=0;i<10;++i) {
#ifdef _WIN32
#ifdef VICEWALKER_PRESENCE_TEST_PIPE
            if(i) return false;
            std::wstring path=L"\\\\?\\pipe\\vicewalker-presence-test-"+std::to_wstring(GetCurrentProcessId());
#else
            std::wstring path=L"\\\\?\\pipe\\discord-ipc-"+std::to_wstring(i);
#endif
            h=CreateFileW(path.c_str(),GENERIC_READ|GENERIC_WRITE,0,nullptr,OPEN_EXISTING,FILE_FLAG_OVERLAPPED,nullptr);
            if(h!=INVALID_HANDLE_VALUE) return true;
#else
            const char* dirs[]={getenv("XDG_RUNTIME_DIR"),getenv("TMPDIR"),getenv("TMP"),getenv("TEMP"),"/tmp"};
            for(auto dir:dirs) if(dir && *dir) {
                std::string path=std::string(dir)+"/discord-ipc-"+std::to_string(i);
                sockaddr_un addr{}; addr.sun_family=AF_UNIX;
                if(path.size()>=sizeof(addr.sun_path)) continue;
                std::copy(path.begin(),path.end(),addr.sun_path);
                fd=socket(AF_UNIX,SOCK_STREAM,0); if(fd<0) continue;
                fcntl(fd,F_SETFL,O_NONBLOCK);
                if(connect(fd,(sockaddr*)&addr,sizeof(addr))==0) return true;
                if(errno==EINPROGRESS) {
                    pollfd f{fd,POLLOUT,0}; int err=0; socklen_t len=sizeof(err);
                    if(poll(&f,1,100)>0 && getsockopt(fd,SOL_SOCKET,SO_ERROR,&err,&len)==0 && !err) return true;
                }
                close(fd);fd=-1;
            }
#endif
        }
        return false;
    }
    bool Alive() const {
#ifdef _WIN32
        return h!=INVALID_HANDLE_VALUE && PeekNamedPipe(h,nullptr,0,nullptr,nullptr,nullptr);
#else
        pollfd f{fd,0,0};
        return fd>=0 && poll(&f,1,0)>=0 && !(f.revents&(POLLERR|POLLHUP|POLLNVAL));
#endif
    }
    bool Pending() const {
#ifdef _WIN32
        DWORD available=0;
        return h!=INVALID_HANDLE_VALUE && PeekNamedPipe(h,nullptr,0,nullptr,&available,nullptr) && available>0;
#else
        pollfd f{fd,POLLIN,0}; return fd>=0 && poll(&f,1,0)>0 && (f.revents&POLLIN);
#endif
    }
    bool Reply(uint32_t& op,std::string& body) {
        for(int i=0;i<8;++i) {
            if(!Receive(op,body)) return false;
            if(op!=3) return true;
            if(!Send(4,body)) return false;
        }
        return false;
    }
    bool Send(uint32_t op,const std::string& body) {
        uint32_t header[2]={op,(uint32_t)body.size()};
        return Transfer(true,header,sizeof header) &&
            (body.empty() || Transfer(true,const_cast<char*>(body.data()),body.size()));
    }
    bool Receive(uint32_t& op,std::string& body) {
        uint32_t header[2]{};
        if(!Transfer(false,header,sizeof header) || header[1]>65536) return false;
        op=header[0];body.resize(header[1]);
        return body.empty() || Transfer(false,body.data(),body.size());
    }
};
Service& Instance(){static Service s;return s;}
Service::~Service(){Stop();}
void Service::Start(const std::filesystem::path& settings) {
    if(worker.joinable()) return;
    file=settings;prefs=Load(file);started=std::time(nullptr);stopping=false;
    worker=std::thread(&Service::Run,this);
}
void Service::Stop() {
    {std::lock_guard<std::mutex> l(mutex);stopping=true;} wake.notify_all();
    if(worker.joinable()) worker.join();
    status=0;
}
Preferences Service::GetPreferences(){std::lock_guard<std::mutex> l(mutex);return prefs;}
void Service::SetPreferences(const Preferences& p) {
    {std::lock_guard<std::mutex> l(mutex);prefs=p;++revision;} wake.notify_all();
}
void Service::Update(const Activity& a) {
    {std::lock_guard<std::mutex> l(mutex);
     if(activity.workspace==a.workspace && activity.publicAsset==a.publicAsset) return;
     activity=a;++revision;} wake.notify_all();
}
const char* Service::Status() const {
    switch(status.load()) {case 1:return "Disabled";case 2:return "Application ID required";
    case 3:return "Discord unavailable";case 4:return "Connected";case 5:return "Discord rejected activity";default:return "Starting";}
}
void Service::Run() {
    Pipe pipe; std::string connectedId, lastPayload;
    auto nextSend=steady_clock::now(), retry=nextSend;
    unsigned long long sentRevision=~0ull; unsigned nonce=0;
    Preferences saved=Load(file);
    for(;;) {
        Preferences p; Activity a; unsigned long long rev; bool done;
        {std::unique_lock<std::mutex> l(mutex);
         wake.wait_for(l,milliseconds(250),[&]{return stopping;});
         done=stopping;p=prefs;a=activity;rev=revision;}
        if(p.enabled!=saved.enabled || p.workspace!=saved.workspace || p.asset!=saved.asset ||
           p.version!=saved.version || p.timer!=saved.timer || p.links!=saved.links ||
           p.workspaceIcons!=saved.workspaceIcons || p.applicationId!=saved.applicationId) {
            Save(file,p); saved=p;
        }
        if(done) break;
        if(!p.enabled || !ValidId(p.applicationId)) {
            if(!connectedId.empty()) {
                #ifdef _WIN32
                auto pid=GetCurrentProcessId();
#else
                auto pid=getpid();
#endif
                pipe.Send(1,"{\"cmd\":\"SET_ACTIVITY\",\"args\":{\"pid\":"+std::to_string(pid)+",\"activity\":null},\"nonce\":\"clear\"}");
                uint32_t op=0; std::string reply;
                pipe.Receive(op,reply);
                pipe.Close();connectedId.clear();lastPayload.clear();
            }
            status=p.enabled?2:1; continue;
        }
        if(!connectedId.empty() && connectedId!=p.applicationId) {
            pipe.Close();connectedId.clear();lastPayload.clear();
        }
        if(!connectedId.empty() && pipe.Pending()) {
            uint32_t op=0;std::string message;
            if(!pipe.Reply(op,message) || op==2) {
                pipe.Close();connectedId.clear();lastPayload.clear();status=3;
            }
        }
        if(!connectedId.empty() && !pipe.Alive()) {
            pipe.Close();connectedId.clear();lastPayload.clear();status=3;
        }
        auto now=steady_clock::now();
        if(connectedId.empty()) {
            if(now<retry) continue;
            status=3;
            retry=now+seconds(5);
            uint32_t op=0;std::string msg;
            try {
                if(!pipe.Open() || !pipe.Send(0,"{\"v\":1,\"client_id\":"+Quote(p.applicationId)+"}") ||
                   !pipe.Reply(op,msg) || op!=1 || json::Parse(msg)["evt"].str()!="READY") {pipe.Close();continue;}
            } catch(...) {pipe.Close();continue;}
            connectedId=p.applicationId;sentRevision=~0ull;status=4;nextSend=now;
        }
        if(rev!=sentRevision && now>=nextSend) {
            std::string payload=BuildActivity(a,p,started);
            if(payload==lastPayload) {sentRevision=rev;continue;}
#ifdef _WIN32
            auto pid=GetCurrentProcessId();
#else
            auto pid=getpid();
#endif
            std::string cmd="{\"cmd\":\"SET_ACTIVITY\",\"args\":{\"pid\":"+std::to_string(pid)+",\"activity\":"+payload+"},\"nonce\":"+Quote(std::to_string(++nonce))+"}";
            uint32_t op=0;std::string msg;
            bool ok=pipe.Send(1,cmd) && pipe.Reply(op,msg);
            if(ok && op==1) {
                try {auto response=json::Parse(msg);ok=response["evt"].str()!="ERROR" && response["nonce"].str()==std::to_string(nonce);}
                catch(...) {ok=false;}
            } else ok=false;
            if(!ok) {pipe.Close();connectedId.clear();lastPayload.clear();status=5;retry=now+seconds(5);continue;}
            lastPayload=payload;sentRevision=rev;status=4;nextSend=now+
#ifdef VICEWALKER_PRESENCE_TEST_PIPE
                milliseconds(100);
#else
                seconds(15);
#endif
        }
        // A closed client is detected on the next activity update or keepalive.
        if(!connectedId.empty() && now>=nextSend+seconds(30)) {
            sentRevision=~0ull;lastPayload.clear();
        }
    }
    if(!connectedId.empty()) {
#ifdef _WIN32
        auto pid=GetCurrentProcessId();
#else
        auto pid=getpid();
#endif
        pipe.Send(1,"{\"cmd\":\"SET_ACTIVITY\",\"args\":{\"pid\":"+std::to_string(pid)+",\"activity\":null},\"nonce\":\"shutdown\"}");
        uint32_t op=0; std::string reply; pipe.Receive(op,reply);
    }
    pipe.Close();
}
}
