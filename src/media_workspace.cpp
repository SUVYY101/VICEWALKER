#ifndef NOMINMAX
#define NOMINMAX
#endif
#include "media_workspace.h"
#include "safe_output.h"
#include "media_core.h"
#include "app_common.h"
#include <windows.h>
#include <d3d11.h>
#include <dxgi1_4.h>
#include <psapi.h>
#pragma comment(lib,"psapi.lib")
#include <mmsystem.h>
#include <commdlg.h>
#include <shlobj.h>
#include <mfapi.h>
#include <mfidl.h>
#include <mfreadwrite.h>
#include <wrl/client.h>
#pragma comment(lib,"mfplat.lib")
#pragma comment(lib,"mfreadwrite.lib")
#pragma comment(lib,"mfuuid.lib")
#include <imgui.h>
#include <algorithm>
#include <atomic>
#include <condition_variable>
#include <filesystem>
#include <fstream>
#include <mutex>
#include <thread>
#include <deque>
#include <memory>
#include <chrono>
#include <map>
#include <set>
#include <sstream>
#include <iomanip>
#include <functional>

extern "C" {
struct MediaInfo {uint32_t width,height,frames,fpsNum,fpsDen,tracks,revision;};
struct MediaTrack {uint32_t rate,channels,supported,id;};
void* vw_media_open(const uint8_t*,size_t,MediaInfo*);
void vw_media_close(void*);
bool vw_media_track(void*,uint32_t,MediaTrack*);
bool vw_media_frame(void*,uint32_t,uint8_t*,size_t);
void* vw_media_audio(void*,uint32_t,uint32_t*,uint32_t*);
void* vw_media_opus(const uint8_t*,size_t,uint32_t,uint32_t*,uint32_t*);
const int16_t* vw_media_pcm(const void*,size_t*);
void vw_media_pcm_close(void*);
void vw_media_error(uint8_t*,size_t);
}
namespace {
using namespace media_core;
namespace fs=std::filesystem;
constexpr size_t MaxFile=512ull*1024*1024;
std::string decoderError() {char b[256]{};vw_media_error((uint8_t*)b,sizeof b);return *b?b:"Decoder failed";}
struct OpenInfo {MediaInfo info{};std::vector<MediaTrack> tracks;std::vector<BankTrack> bank;bool video=false;};
enum class Kind {Open,Frame,Audio,BankTrack,Scan};
struct Job {Kind kind;uint64_t gen=0;uint32_t index=0;std::string name;std::vector<uint8_t> bytes;};
struct Event {
    Kind kind;uint64_t gen=0;uint32_t index=0;OpenInfo info;Pcm pcm;
    std::vector<uint8_t> pixels;std::vector<float> peaks;std::vector<std::vector<float>> channels;std::vector<std::string> files;std::string error;double decodeMs=0;
};
struct Thumb {
    std::string path,error;
    MediaInfo info{};uint64_t bytes=0;
    std::vector<uint8_t> rgba;
    ID3D11Texture2D* texture=nullptr;ID3D11ShaderResourceView* srv=nullptr;
    uint64_t lastUse=0;
    double decodeMs=0;
    void release() {if(srv) srv->Release();if(texture) texture->Release();srv=nullptr;texture=nullptr;}
};
// Uses the Windows H.264 encoder when Media Foundation exposes one.
struct Mp4Writer {
    using Ptr=Microsoft::WRL::ComPtr<IMFMediaType>;
    Microsoft::WRL::ComPtr<IMFSinkWriter> writer;DWORD stream=0;bool started=false;
    uint32_t w=0,h=0,num=0,den=0;
    static void check(HRESULT hr) {
        if(FAILED(hr)) {
            char msg[100];snprintf(msg,sizeof msg,"Windows H.264 encoder failed (HRESULT 0x%08lX)",(unsigned long)hr);
            throw std::runtime_error(msg);
        }
    }
    void open(const std::wstring& path,const MediaInfo& info) {
        check(MFStartup(MF_VERSION));started=true;w=info.width;h=info.height;num=info.fpsNum;den=info.fpsDen;
        check(MFCreateSinkWriterFromURL(path.c_str(),nullptr,nullptr,&writer));
        Ptr out;check(MFCreateMediaType(&out));
        check(out->SetGUID(MF_MT_MAJOR_TYPE,MFMediaType_Video));check(out->SetGUID(MF_MT_SUBTYPE,MFVideoFormat_H264));
        check(out->SetUINT32(MF_MT_AVG_BITRATE,(UINT32)std::clamp<uint64_t>(uint64_t(w)*h*5,2000000,40000000)));
        check(MFSetAttributeSize(out.Get(),MF_MT_FRAME_SIZE,w,h));check(MFSetAttributeRatio(out.Get(),MF_MT_FRAME_RATE,num,den));
        check(MFSetAttributeRatio(out.Get(),MF_MT_PIXEL_ASPECT_RATIO,1,1));check(out->SetUINT32(MF_MT_INTERLACE_MODE,MFVideoInterlace_Progressive));
        check(writer->AddStream(out.Get(),&stream));
        Ptr in;check(MFCreateMediaType(&in));check(in->SetGUID(MF_MT_MAJOR_TYPE,MFMediaType_Video));
        check(in->SetGUID(MF_MT_SUBTYPE,MFVideoFormat_RGB32));check(MFSetAttributeSize(in.Get(),MF_MT_FRAME_SIZE,w,h));
        check(MFSetAttributeRatio(in.Get(),MF_MT_FRAME_RATE,num,den));check(MFSetAttributeRatio(in.Get(),MF_MT_PIXEL_ASPECT_RATIO,1,1));
        check(in->SetUINT32(MF_MT_INTERLACE_MODE,MFVideoInterlace_Progressive));
        check(in->SetUINT32(MF_MT_DEFAULT_STRIDE,(UINT32)(w*4)));
        check(writer->SetInputMediaType(stream,in.Get(),nullptr));check(writer->BeginWriting());
    }
    void frame(const std::vector<uint8_t>& rgba,uint32_t index) {
        Microsoft::WRL::ComPtr<IMFMediaBuffer> buf;check(MFCreateMemoryBuffer(w*h*4,&buf));
        BYTE* data=nullptr;check(buf->Lock(&data,nullptr,nullptr));
        for(size_t i=0;i<rgba.size();i+=4) {data[i]=rgba[i+2];data[i+1]=rgba[i+1];data[i+2]=rgba[i];data[i+3]=255;}
        check(buf->Unlock());check(buf->SetCurrentLength(w*h*4));
        Microsoft::WRL::ComPtr<IMFSample> sample;check(MFCreateSample(&sample));check(sample->AddBuffer(buf.Get()));
        auto tick=[&](uint64_t n)->LONGLONG {return (LONGLONG)(n*10000000ull*den/num);};
        check(sample->SetSampleTime(tick(index)));check(sample->SetSampleDuration(tick(uint64_t(index)+1)-tick(index)));
        check(writer->WriteSample(stream,sample.Get()));
    }
    void finish() {if(writer) {check(writer->Finalize());writer.Reset();}}
    ~Mp4Writer() {writer.Reset();if(started) MFShutdown();}
};
// Thumbnail decoding has its own decoder and never changes playback state.
struct ThumbnailWorker {
    std::mutex m;std::condition_variable cv;std::deque<std::pair<std::string,std::vector<uint8_t>>> jobs;
    std::deque<Thumb> done;std::thread thread;bool quit=false;
    void submit(std::string path,std::vector<uint8_t> bytes) {
        std::lock_guard<std::mutex> l(m);
        if(quit) return;
        if(!thread.joinable()) thread=std::thread([this]{run();});
        jobs.emplace_back(std::move(path),std::move(bytes));cv.notify_one();
    }
    void run() {
        for(;;) {
            std::pair<std::string,std::vector<uint8_t>> job;
            {std::unique_lock<std::mutex> l(m);cv.wait(l,[&]{return quit||!jobs.empty();});if(quit) return;job=std::move(jobs.front());jobs.pop_front();}
            Thumb t;t.path=job.first;
            auto started=std::chrono::steady_clock::now();
            try {
                auto& b=job.second;
                if(b.empty()) {
                    std::ifstream f(std::filesystem::u8path(t.path),std::ios::binary|std::ios::ate);
                    if(!f || f.tellg()<0 || uint64_t(f.tellg())>MaxFile) throw std::runtime_error("Thumbnail unavailable");
                    b.resize((size_t)f.tellg());f.seekg(0);if(!f.read((char*)b.data(),b.size())) throw std::runtime_error("Read failed");
                }
                t.bytes=b.size();std::unique_ptr<void,void(*)(void*)> dec(vw_media_open(b.data(),b.size(),&t.info),vw_media_close);
                if(!dec) throw std::runtime_error("Unsupported video");
                size_t count=size_t(t.info.width)*t.info.height*4;
                if(!count || count>128ull*1024*1024) throw std::runtime_error("Invalid dimensions");
                std::vector<uint8_t> full(count);
                if(!vw_media_frame(dec.get(),0,full.data(),full.size())) throw std::runtime_error("Frame unavailable");
                t.rgba.resize(160*90*4);
                for(size_t y=0;y<90;++y) for(size_t x=0;x<160;++x) {
                    size_t src=((y*t.info.height/90)*t.info.width+x*t.info.width/160)*4;
                    memcpy(t.rgba.data()+(y*160+x)*4,full.data()+src,4);
                }
            } catch(const std::exception& e) {t.error=e.what();}
            t.decodeMs=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-started).count();
            {std::lock_guard<std::mutex> l(m);done.push_back(std::move(t));}
        }
    }
    std::deque<Thumb> poll() {std::lock_guard<std::mutex> l(m);std::deque<Thumb> r;r.swap(done);return r;}
    void stop() {{std::lock_guard<std::mutex> l(m);quit=true;jobs.clear();}cv.notify_one();if(thread.joinable()) thread.join();}
};
struct SequenceExport {
    std::thread thread;std::atomic<bool> cancel{false},running{false};
    std::atomic<uint32_t> progress{0},total{0};std::mutex m;std::string result;
    void start(std::string source,std::vector<uint8_t> bytes,std::wstring folder,uint32_t first,uint32_t count,bool mp4=false) {
        if(running) return;
        if(thread.joinable()) thread.join();
        cancel=false;running=true;progress=0;total=count;
        thread=std::thread([this,source=std::move(source),bytes=std::move(bytes),folder=std::move(folder),first,count,mp4]() mutable {
            CoInitializeEx(nullptr,COINIT_MULTITHREADED);
            std::string msg;
            try {
                if(bytes.empty()) {
                    std::ifstream f(std::filesystem::u8path(source),std::ios::binary|std::ios::ate);
                    if(!f || f.tellg()<0 || uint64_t(f.tellg())>MaxFile) throw std::runtime_error("Cannot read source");
                    bytes.resize((size_t)f.tellg());f.seekg(0);
                    if(!f.read((char*)bytes.data(),bytes.size())) throw std::runtime_error("Read failed");
                }
                MediaInfo info{};std::unique_ptr<void,void(*)(void*)> dec(vw_media_open(bytes.data(),bytes.size(),&info),vw_media_close);
                if(!dec || first>=info.frames) throw std::runtime_error("Invalid video or frame range");
                count=std::min(count,info.frames-first);total=count;
                if(mp4) throw std::runtime_error("MP4 export is disabled until the encoder supports confined output.");
                auto base=std::filesystem::path(folder);std::filesystem::path dir;
                for(int n=1;n<=10000;++n) {
                    auto candidate=base/(L"ViceWalker-frames-"+std::to_wstring(n));
                    std::error_code ec;if(!std::filesystem::exists(candidate,ec) && !std::filesystem::exists(candidate.wstring()+L".partial",ec)) {dir=candidate;break;}
                    if(ec && ec!=std::errc::file_exists) throw std::runtime_error("Cannot create output directory");
                }
                if(dir.empty()) throw std::runtime_error("No available output directory");
                safe_output::Tree tree(dir); dir=tree.stage;
                std::vector<uint8_t> rgba(size_t(info.width)*info.height*4);
                Mp4Writer video;if(mp4) video.open((dir/L"video.mp4").wstring(),info);
                for(uint32_t i=0;i<count && !cancel;++i) {
                    if(!vw_media_frame(dec.get(),first+i,rgba.data(),rgba.size())) throw std::runtime_error("Frame decode failed");
                    if(mp4) video.frame(rgba,i);
                    else {
                        wchar_t name[40];swprintf_s(name,L"frame-%08u.png",first+i);
                        if(!SavePNG((dir/name).wstring(),info.width,info.height,rgba.data())) throw std::runtime_error("PNG write failed");
                    }
                    ++progress;
                }
                if(mp4) video.finish();
                if(!cancel) tree.commit();
                msg=cancel?"Sequence cancelled. Partial frames retained.":"Sequence exported.";
            } catch(const std::exception& e) {msg=e.what();}
            CoUninitialize();
            {std::lock_guard<std::mutex> l(m);result=msg;}running=false;
        });
    }
    std::string status() {std::lock_guard<std::mutex> l(m);return result;}
    void stop() {cancel=true;if(thread.joinable()) thread.join();}
};
struct Worker {
    std::mutex m;std::condition_variable cv;std::deque<Job> jobs;std::deque<Event> events;
    std::thread thread;bool quit=false;uint64_t activeGen=0;uint32_t activeFrame=UINT32_MAX;
    void post(Event e) {
        std::lock_guard<std::mutex> lock(m);
        if(activeGen==e.gen && activeFrame==e.index && e.kind==Kind::Frame) activeFrame=UINT32_MAX;
        if(e.kind==Kind::Frame) {
            events.erase(std::remove_if(events.begin(),events.end(),[&](auto& v){return v.kind==Kind::Frame && v.gen==e.gen && v.index==e.index;}),events.end());
            size_t n=0;for(auto& v:events) n+=v.kind==Kind::Frame;
            if(n>=12) {auto it=std::find_if(events.begin(),events.end(),[](auto& v){return v.kind==Kind::Frame;});if(it!=events.end()) events.erase(it);}
        }
        events.push_back(std::move(e));
    }
    void submit(Job j) {
        std::lock_guard<std::mutex> lock(m);
        if(j.kind==Kind::Open) {jobs.erase(std::remove_if(jobs.begin(),jobs.end(),[](auto& x){return x.kind!=Kind::Scan;}),jobs.end());}
        if(j.kind==Kind::Frame) jobs.erase(std::remove_if(jobs.begin(),jobs.end(),[](auto& x){return x.kind==Kind::Frame;}),jobs.end());
        if(!thread.joinable()) thread=std::thread([this]{run();});
        jobs.push_back(std::move(j));cv.notify_one();
    }
    std::deque<Event> poll() {std::lock_guard<std::mutex> lock(m);std::deque<Event> r;r.swap(events);return r;}
    void buffer(uint64_t gen,uint32_t first,uint32_t end,uint32_t shown,const std::map<uint32_t,std::vector<uint8_t>>& cached) {
        std::lock_guard<std::mutex> l(m);
        jobs.erase(std::remove_if(jobs.begin(),jobs.end(),[](auto& j){return j.kind==Kind::Frame;}),jobs.end());
        if(quit) return;
        if(!thread.joinable()) thread=std::thread([this]{run();});
        for(uint32_t i=first;i<end;++i) {
            bool posted=std::any_of(events.begin(),events.end(),[&](const auto& e) {
                return e.kind==Kind::Frame && e.gen==gen && e.index==i;
            });
            if((shown==UINT32_MAX || i>shown) && !cached.count(i) && !posted && !(activeGen==gen && activeFrame==i))
                jobs.push_back({Kind::Frame,gen,i,{},{}});
        }
        cv.notify_one();
    }
    void stop() {
        {std::lock_guard<std::mutex> lock(m);quit=true;jobs.clear();} cv.notify_one();
        if(thread.joinable()) thread.join();
    }
    void run() {
        std::unique_ptr<void,void(*)(void*)> dec(nullptr,vw_media_close);
        uint64_t current=0;MediaInfo info{};std::vector<uint8_t> bankBytes;std::vector<BankTrack> bank;
        for(;;) {
            Job j;
            {std::unique_lock<std::mutex> lock(m);cv.wait(lock,[&]{return quit||!jobs.empty();});
             if(quit) break; j=std::move(jobs.front());jobs.pop_front();
             activeGen=j.gen;activeFrame=j.kind==Kind::Frame?j.index:UINT32_MAX;}
            Event e;e.kind=j.kind;e.gen=j.gen;e.index=j.index;
            auto started=std::chrono::steady_clock::now();
            try {
                if(j.kind==Kind::Scan) {
                    std::error_code ec;size_t n=0;
                    for(fs::recursive_directory_iterator it(fs::u8path(j.name),fs::directory_options::skip_permission_denied,ec),end;it!=end && n<100000;it.increment(ec),++n) {
                        if(ec) {ec.clear();continue;} if(!it->is_regular_file(ec)) continue;
                        auto ext=it->path().extension().u8string();std::transform(ext.begin(),ext.end(),ext.begin(),[](unsigned char c){return char(std::tolower(c));});
                        if(ext==".bk2" || ext==".wav" || ext==".awc" || ext==".adat") {
                            e.files.push_back(it->path().u8string());if(e.files.size()>=10000) break;
                        }
                    }
                } else if(j.kind==Kind::Open) {
                    dec.reset();bankBytes.clear();bank.clear();current=j.gen;info={};
                    if(j.bytes.empty()) {
                        std::ifstream f(fs::u8path(j.name),std::ios::binary|std::ios::ate);
                        if(!f || f.tellg()<0 || uint64_t(f.tellg())>MaxFile) throw std::runtime_error("Cannot open file or file exceeds 512 MiB");
                        size_t n=(size_t)f.tellg();f.seekg(0);j.bytes.resize(n);if(n && !f.read((char*)j.bytes.data(),n)) throw std::runtime_error("File read failed");
                    }
                    if(j.bytes.size()>=4 && !memcmp(j.bytes.data(),"RIFF",4)) {
                        if(!Wave(j.bytes,e.pcm,e.error)) throw std::runtime_error(e.error);
                        e.peaks=Waveform(e.pcm);e.channels=ChannelWaveform(e.pcm);post(std::move(e));continue;
                    }
                    if(j.bytes.size()>=4 && !memcmp(j.bytes.data(),"ADAT",4)) {
                        if(!Bank(j.bytes,bank,e.error)) throw std::runtime_error(e.error);
                        e.info.bank=bank;bankBytes=std::move(j.bytes);post(std::move(e));continue;
                    }
                    if(j.bytes.size()>=4 && !memcmp(j.bytes.data(),"TADA",4))
                        throw std::runtime_error("Big-endian AWC is unsupported.");                    
dec.reset(vw_media_open(j.bytes.data(),j.bytes.size(),&info));
                    if(!dec) throw std::runtime_error(decoderError());
                    e.info.video=true;e.info.info=info;
                    for(uint32_t i=0;i<info.tracks;++i) {MediaTrack t{};if(vw_media_track(dec.get(),i,&t)) e.info.tracks.push_back(t);else e.info.tracks.push_back({});}
                } else if(j.gen!=current) continue;
                else if(j.kind==Kind::BankTrack) {
                    if(j.index>=bank.size()) throw std::runtime_error("Invalid AWC stream.");
                    const auto& t=bank[j.index];
                    if(t.playable && t.codec==11 && t.offset<=bankBytes.size() && t.size<=bankBytes.size()-t.offset) {
                        uint32_t rate=0,ch=0;
                        std::unique_ptr<void,void(*)(void*)> raw(vw_media_opus(bankBytes.data()+t.offset,t.size,t.samples,&rate,&ch),vw_media_pcm_close);
                        if(!raw) throw std::runtime_error(decoderError());
                        size_t n=0;auto* samples=vw_media_pcm(raw.get(),&n);
                        if(!samples || !n) throw std::runtime_error("Empty Opus audio.");
                        e.pcm.rate=rate;e.pcm.channels=ch;e.pcm.samples.assign(samples,samples+n);
                    } else if(!BankPcm(bankBytes,t,e.pcm))
                        throw std::runtime_error("This AWC stream is encrypted, compressed or unsupported.");
                    e.peaks=Waveform(e.pcm);e.channels=ChannelWaveform(e.pcm);
                } else if(!dec) continue;
                else if(j.kind==Kind::Frame) {
                    e.pixels.resize(size_t(info.width)*info.height*4);
                    if(!vw_media_frame(dec.get(),j.index,e.pixels.data(),e.pixels.size())) throw std::runtime_error(decoderError());
                } else if(j.kind==Kind::Audio) {
                    uint32_t rate=0,ch=0;void* raw=vw_media_audio(dec.get(),j.index,&rate,&ch);
                    if(!raw) throw std::runtime_error(decoderError());
                    std::unique_ptr<void,void(*)(void*)> pcm(raw,vw_media_pcm_close);size_t n=0;auto* p=vw_media_pcm(pcm.get(),&n);
                    if(!p || !n || !rate || !ch) throw std::runtime_error("Empty decoded audio");
                    e.pcm.rate=rate;e.pcm.channels=ch;e.pcm.samples.assign(p,p+n);e.peaks=Waveform(e.pcm);e.channels=ChannelWaveform(e.pcm);
                }
            } catch(const std::exception& ex) {e.error=ex.what();}
            if(j.kind==Kind::Frame) {
                e.decodeMs=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-started).count();
                // Optional timing-only diagnostics. Never write media or paths.
                if(const char* log=std::getenv("VW_MEDIA_TIMINGS")) {
                    std::ofstream f(log,std::ios::app);
                    f << e.index << "," << e.decodeMs << "," << (e.error.empty()?0:1) << "\n";
                }
            }
            post(std::move(e));
        }
    }
};
struct Player {
    Worker worker;uint64_t gen=0;
    ThumbnailWorker thumbnails;
    SequenceExport sequence;
    uint32_t exportFirst=0,exportCount=120;bool exportPending=false;
    std::map<std::string,Thumb> thumbs;std::set<std::string> thumbPending;
    std::map<std::string,uint64_t> fileSizes;uint64_t thumbClock=0;
    std::map<std::string,std::string> hashes;
    std::string folderFilter;
    std::string pendingArchive;bool fullscreenWhenReady=false;
    std::wstring testExportFolder;bool testMp4=false;
    std::map<uint32_t,std::vector<uint8_t>> frames;
    uint64_t dropped=0,decoded=0;bool thumbReading=false;
    double decodeMs=0,uploadMs=0,seekMs=0,seekStart=-1;
    double maxDriftMs=0,processCpu=0,metricsAt=0,thumbMs=0;
    double syncClock=0,syncTime=0;
    uint64_t cpuTicks=0,ram=0,vram=0;std::string deviceStatus="OK";
    std::set<std::string> favorites;
    std::vector<std::string> recent,queue;
    std::string libraryFile;
    bool grid=false,favoritesOnly=false,recentOnly=false,groupParts=false,showSpectrum=true,indexAll=false;
    int category=0,sort=0;float minDuration=0,maxDuration=0;int minHeight=0;
    float loopIn=0,loopOut=0;bool region=false;
    int aspect=0; // 0 fit, 1 native, 2 16:9, 3 4:3
    std::vector<float> spectrum;
    std::vector<std::vector<float>> channelPeaks;
    std::vector<int16_t> channelAudio;
    int channel=-1;
    double spectrumAt=-1;
    Player() {
        if(auto* dir=_wgetenv(L"LOCALAPPDATA")) {
            auto folder=fs::path(dir)/L"ViceWalker";std::error_code ec;fs::create_directories(folder,ec);
            libraryFile=(folder/L"media-library.txt").u8string();
            std::ifstream f(fs::u8path(libraryFile));std::string type,path;
            while(f>>type>>std::quoted(path)) {
                if(type=="F") favorites.insert(path);
                else if(type=="R" && recent.size()<50) recent.push_back(path);
                else if(type=="Q" && queue.size()<100) queue.push_back(path);
            }
        }
    }
    void saveLibrary() {
        if(libraryFile.empty()) return;
        std::ostringstream f;
        for(auto& x:favorites) f<<"F "<<std::quoted(x)<<"\n";
        for(auto& x:recent) f<<"R "<<std::quoted(x)<<"\n";
        for(auto& x:queue) f<<"Q "<<std::quoted(x)<<"\n";
        try {safe_output::write(fs::u8path(libraryFile),f.str(),true);} catch(...) {}
    }
    void markRecent(const std::string& path) {
        recent.erase(std::remove(recent.begin(),recent.end(),path),recent.end());
        recent.insert(recent.begin(),path);if(recent.size()>50) recent.resize(50);saveLibrary();
    }
    std::vector<std::string> catalog,archiveCatalog;std::vector<size_t> filtered;char search[256]{};bool filterDirty=true, catalogLoading=false;std::string catalogStatus;
    std::string name,status="Open a BK2 or PCM WAV file, or scan a folder.";
    OpenInfo info;Pcm pcm;std::vector<float> peaks;bool autoplay=false;bool ready=false,playing=false,loop=false,mute=false,full=false,audioPending=false;
    float volume=0.8f,speed=1;double time=0,duration=0,anchorTime=0,anchorClock=0;
    uint64_t tabGen=UINT64_MAX;char bankSearch[80]{};int track=-1,bankTrack=-1;uint32_t requested=UINT32_MAX,shown=UINT32_MAX;
    bool dirty=false;std::vector<uint8_t> pixels;ID3D11Texture2D* texture=nullptr;ID3D11ShaderResourceView* srv=nullptr;
    uint32_t tw=0,th=0;
    HWAVEOUT audio=nullptr;WAVEHDR hdr{};bool prepared=false;double audioStart=0;
    void releaseTexture() {if(srv) srv->Release();if(texture) texture->Release();srv=nullptr;texture=nullptr;tw=th=0;}
    void stopAudio() {
        if(audio) {waveOutReset(audio);if(prepared) waveOutUnprepareHeader(audio,&hdr,sizeof hdr);waveOutClose(audio);}
        audio=nullptr;prepared=false;hdr={};
    }
    void setVolume() {
        if(audio) {DWORD v=(DWORD)(std::clamp(mute?0.f:volume,0.f,1.f)*65535);waveOutSetVolume(audio,v|(v<<16));}
    }
    void startAudio() {
        stopAudio();if(pcm.samples.empty() || !pcm.rate || !pcm.channels) return;
        size_t offset=SampleOffset(pcm,time);if(offset>=pcm.samples.size()) return;
        WAVEFORMATEX fmt{};fmt.wFormatTag=WAVE_FORMAT_PCM;fmt.nChannels=(WORD)pcm.channels;
        fmt.nSamplesPerSec=(DWORD)std::clamp(double(pcm.rate)*speed,8000.,192000.);
        fmt.wBitsPerSample=16;fmt.nBlockAlign=fmt.nChannels*2;fmt.nAvgBytesPerSec=fmt.nSamplesPerSec*fmt.nBlockAlign;
        if(waveOutOpen(&audio,WAVE_MAPPER,&fmt,0,0,CALLBACK_NULL)!=MMSYSERR_NOERROR) {audio=nullptr;status="Audio device unavailable; video clock continues.";return;}
        const int16_t* samples=pcm.samples.data()+offset;
        if(channel>=0 && pcm.channels>1 && (uint32_t)channel<pcm.channels) {
            channelAudio.assign(samples,static_cast<const int16_t*>(pcm.samples.data())+pcm.samples.size());
            for(size_t i=0;i<channelAudio.size();++i) if(i%pcm.channels!=(size_t)channel) channelAudio[i]=0;
            samples=channelAudio.data();
        }
        hdr.lpData=(LPSTR)samples;hdr.dwBufferLength=(DWORD)((pcm.samples.size()-offset)*2);
        if(waveOutPrepareHeader(audio,&hdr,sizeof hdr)!=MMSYSERR_NOERROR) {stopAudio();return;}
        prepared=true;audioStart=time;syncTime=time;syncClock=ImGui::GetTime();setVolume();if(waveOutWrite(audio,&hdr,sizeof hdr)!=MMSYSERR_NOERROR) {stopAudio();status="Audio playback failed.";}
    }
    void anchor() {anchorTime=time;anchorClock=ImGui::GetTime();}
    bool preroll=false;
    void play(bool on) {
        if(!on) {preroll=false;playing=false;stopAudio();return;}
        if(time>=duration) {time=0;requested=shown=UINT32_MAX;frames.clear();}
        if(info.video) {preroll=true;playing=false;return;}
        playing=true;anchor();startAudio();
    }
    void finishPreroll() {
        if(!preroll || !info.video || !ready) return;
        uint32_t i=FrameAt(time,info.info.fpsNum,info.info.fpsDen,info.info.frames);
        size_t bytes=size_t(info.info.width)*info.info.height*4;
        uint32_t capacity=(uint32_t)std::clamp<size_t>(128ull*1024*1024/std::max<size_t>(1,bytes),1,12);
        uint32_t end=(uint32_t)std::min<uint64_t>(info.info.frames,uint64_t(i)+std::min(4u,capacity));
        for(uint32_t n=i;n<end;++n)
            if(shown!=n && !frames.count(n)) {
                worker.buffer(gen,i,(uint32_t)std::min<uint64_t>(info.info.frames,uint64_t(i)+capacity),shown,frames);
                return;
            }
        preroll=false;playing=true;anchor();startAudio();
    }
    void seek(double t) {
        time=std::clamp(t,0.,duration);seekStart=ImGui::GetTime();
        frames.clear();requested=shown=UINT32_MAX;
        anchor();if(playing) startAudio();
    }
    void open(std::string n,std::vector<uint8_t> bytes={}) {
        play(false);++gen;ready=false;info={};pcm={};peaks.clear();pixels.clear();dirty=false;releaseTexture();
        name=n;markRecent(n);time=duration=0;loopIn=loopOut=0;region=false;spectrum.clear();channelPeaks.clear();channel=-1;spectrumAt=-1;track=bankTrack=-1;requested=shown=UINT32_MAX;frames.clear();dropped=decoded=0;maxDriftMs=0;audioPending=false;status="Opening media...";
        worker.submit({Kind::Open,gen,0,std::move(n),std::move(bytes)});
    }
    void requestFrame() {
        if(!ready || !info.video) return;
        auto i=FrameAt(time,info.info.fpsNum,info.info.fpsDen,info.info.frames);
        if(i!=requested) {
            if(requested!=UINT32_MAX && i>requested+1) dropped+=i-requested-1;
            requested=i;
            size_t frameBytes=size_t(info.info.width)*info.info.height*4;
            uint32_t ahead=(uint32_t)std::clamp<size_t>(128ull*1024*1024/std::max<size_t>(1,frameBytes),1,12);
            for(auto it=frames.begin();it!=frames.end();) {
                if((shown!=UINT32_MAX && it->first<=shown) || it->first>=uint64_t(i)+ahead)
                    it=frames.erase(it);
                else ++it;
            }
            worker.buffer(gen,i,(uint32_t)std::min<uint64_t>(info.info.frames,uint64_t(i)+ahead),shown,frames);
        }
        // A decoder can finish after the presentation clock has advanced.
        // Present the newest available frame instead of discarding every late
        // result and leaving the viewport frozen while audio continues.
        auto end=frames.upper_bound(i);
        if(end!=frames.begin()) {
            auto it=std::prev(end);
            if(shown==UINT32_MAX || it->first>shown) {
                shown=it->first;pixels=std::move(it->second);dirty=true;
                if(seekStart>=0) {seekMs=(ImGui::GetTime()-seekStart)*1000;seekStart=-1;}
            }
            frames.erase(frames.begin(),end);
        }
    }
    void audioTrack(int i) {
        play(false);track=i;pcm={};peaks.clear();audioPending=false;
        if(i>=0 && (size_t)i<info.tracks.size() && info.tracks[i].supported) {
            audioPending=true;status="Decoding audio track...";worker.submit({Kind::Audio,gen,(uint32_t)i,{},{}});
        }
    }
    void selectBank(int i) {
        play(false);bankTrack=i;pcm={};peaks.clear();time=duration=0;audioPending=true;
        worker.submit({Kind::BankTrack,gen,(uint32_t)i,{},{}});
    }
    void poll() {
        for(auto& e:worker.poll()) {
            if(e.kind==Kind::Scan) {
                for(auto& f:e.files) if(std::find(catalog.begin(),catalog.end(),f)==catalog.end()) catalog.push_back(std::move(f));
                if(!e.error.empty()) status=e.error; else status="Folder scan complete.";continue;
            }
            if(e.gen!=gen || (e.kind==Kind::Audio && (int)e.index!=track) || (e.kind==Kind::BankTrack && (int)e.index!=bankTrack)) continue;
            if(!e.error.empty()) {status=e.error;audioPending=false;if(e.kind!=Kind::Audio) play(false);continue;}
            if(e.kind==Kind::Open) {
                info=std::move(e.info);ready=true;status="Ready";
                if(info.video) {
                    duration=double(info.info.frames)*info.info.fpsDen/info.info.fpsNum;
                    requestFrame();for(size_t i=0;i<info.tracks.size();++i) if(info.tracks[i].supported) {audioTrack((int)i);break;}
                } else if(!info.bank.empty()) {
                    for(size_t i=0;i<info.bank.size();++i) if(info.bank[i].playable) {selectBank((int)i);break;}
                    if(bankTrack<0) status="Bank indexed. No supported PCM streams.";
                } else {pcm=std::move(e.pcm);peaks=std::move(e.peaks);channelPeaks=std::move(e.channels);duration=Duration(pcm);}
            } else if(e.kind==Kind::Frame) {
                ++decoded;decodeMs=e.decodeMs;
                if(requested!=UINT32_MAX && (shown==UINT32_MAX || e.index>shown) &&
                   uint64_t(e.index)<uint64_t(requested)+12)
                    frames[e.index]=std::move(e.pixels);
            }
            else if(e.kind==Kind::BankTrack) {pcm=std::move(e.pcm);peaks=std::move(e.peaks);channelPeaks=std::move(e.channels);duration=Duration(pcm);audioPending=false;status="Audio stream ready.";}
            else if(e.kind==Kind::Audio && (int)e.index==track) {
                pcm=std::move(e.pcm);peaks=std::move(e.peaks);channelPeaks=std::move(e.channels);audioPending=false;status="Audio ready";
                if(playing) startAudio();
            }
        }
    }
};
Player& player() {static Player p;return p;}
void pollThumbs(Player& p,ID3D11Device* dev) {
    for(auto& t:p.thumbnails.poll()) {
        p.thumbMs=t.decodeMs;
        p.thumbPending.erase(t.path);
        if(!t.rgba.empty() && dev) {
            size_t count=0;auto victim=p.thumbs.end();
            for(auto it=p.thumbs.begin();it!=p.thumbs.end();++it) if(it->second.srv) {
                ++count;if(victim==p.thumbs.end() || it->second.lastUse<victim->second.lastUse) victim=it;
            }
            if(count>=128 && victim!=p.thumbs.end()) victim->second.release();
            t.lastUse=++p.thumbClock;
            D3D11_TEXTURE2D_DESC d{};d.Width=160;d.Height=90;d.MipLevels=d.ArraySize=1;
            d.Format=DXGI_FORMAT_R8G8B8A8_UNORM;d.SampleDesc.Count=1;d.Usage=D3D11_USAGE_DEFAULT;d.BindFlags=D3D11_BIND_SHADER_RESOURCE;
            D3D11_SUBRESOURCE_DATA data{};data.pSysMem=t.rgba.data();data.SysMemPitch=160*4;
            if(SUCCEEDED(dev->CreateTexture2D(&d,&data,&t.texture)))
                dev->CreateShaderResourceView(t.texture,nullptr,&t.srv);
        }
        t.rgba.clear();auto old=p.thumbs.find(t.path);if(old!=p.thumbs.end()) old->second.release();
        p.thumbs[t.path]=std::move(t);p.filterDirty=true;
    }
}
void metrics(Player& p,ID3D11Device* dev) {
    double now=ImGui::GetTime();if(now-p.metricsAt<1) return;
    FILETIME create{},exit{},kernel{},user{};
    if(GetProcessTimes(GetCurrentProcess(),&create,&exit,&kernel,&user)) {
        auto ticks=[](FILETIME f){return (uint64_t(f.dwHighDateTime)<<32)|f.dwLowDateTime;};
        uint64_t total=ticks(kernel)+ticks(user);
        if(p.cpuTicks && now>p.metricsAt) p.processCpu=100.0*(total-p.cpuTicks)/10000000/(now-p.metricsAt);
        p.cpuTicks=total;
    }
    p.metricsAt=now;PROCESS_MEMORY_COUNTERS_EX mem{};mem.cb=sizeof mem;
    if(GetProcessMemoryInfo(GetCurrentProcess(),(PROCESS_MEMORY_COUNTERS*)&mem,sizeof mem)) p.ram=mem.PrivateUsage;
    if(!dev) return;
    HRESULT removed=dev->GetDeviceRemovedReason();p.deviceStatus=FAILED(removed)?"Device removed":"OK";
    Microsoft::WRL::ComPtr<IDXGIDevice> dx;Microsoft::WRL::ComPtr<IDXGIAdapter> adapter;
    Microsoft::WRL::ComPtr<IDXGIAdapter3> adapter3;
    if(SUCCEEDED(dev->QueryInterface(IID_PPV_ARGS(&dx))) && SUCCEEDED(dx->GetAdapter(&adapter)) &&
       SUCCEEDED(adapter.As(&adapter3))) {
        DXGI_QUERY_VIDEO_MEMORY_INFO info{};
        if(SUCCEEDED(adapter3->QueryVideoMemoryInfo(0,DXGI_MEMORY_SEGMENT_GROUP_LOCAL,&info))) p.vram=info.CurrentUsage;
    }
}
void askThumb(Player& p,const std::string& path,bool archive) {
    auto existing=p.thumbs.find(path);
    if(Lower(fs::u8path(path).extension().u8string())!=".bk2" ||
       (existing!=p.thumbs.end() && (existing->second.srv || !existing->second.error.empty())) ||
       p.thumbPending.count(path) || !p.thumbPending.empty() || p.thumbReading) return;
    p.thumbPending.insert(path);
    if(archive) {
        p.thumbReading=true;
        Rpf9MediaRead(path,[&p,path](std::vector<uint8_t> bytes) {
            p.thumbReading=false;
            if(bytes.empty()) {p.thumbPending.erase(path);Thumb t;t.path=path;t.error="Archive unavailable";p.thumbs[path]=std::move(t);p.filterDirty=true;}
            else p.thumbnails.submit(path,std::move(bytes));
        });
    } else p.thumbnails.submit(path,{});
}
double knownDuration(const Thumb& t) {
    return t.info.fpsNum?double(t.info.frames)*t.info.fpsDen/t.info.fpsNum:0;
}
std::string folderKey(std::string s) {std::replace(s.begin(),s.end(),'\\','/');return Lower(s);}
struct FolderNode {std::map<std::string,FolderNode> children;std::string path;};
void folderTree(FolderNode& node,Player& p) {
    for(auto& [name,child]:node.children) {
        ImGui::PushID(child.path.c_str());
        bool open=ImGui::TreeNodeEx(name.c_str(),ImGuiTreeNodeFlags_OpenOnArrow |
            (child.path==p.folderFilter?ImGuiTreeNodeFlags_Selected:0) |
            (child.children.empty()?ImGuiTreeNodeFlags_Leaf:0));
        if(ImGui::IsItemClicked() && !ImGui::IsItemToggledOpen()) {p.folderFilter=child.path;p.filterDirty=true;}
        if(open) {folderTree(child,p);ImGui::TreePop();}
        ImGui::PopID();
    }
}
void library(Player& p,bool archive) {
    ImGui::Checkbox("Grid",&p.grid);ImGui::SameLine();
    if(ImGui::Checkbox("Parts",&p.groupParts)) p.filterDirty=true;
    if(ImGui::Checkbox("Favorites only",&p.favoritesOnly)) {p.recentOnly=false;p.filterDirty=true;}
    ImGui::SameLine();if(ImGui::Checkbox("Recent only",&p.recentOnly)) {p.favoritesOnly=false;p.filterDirty=true;}
    const char* cats[]={"All","Television","News","Advertisements","Promotional","Cinematics","Other"};
    if(ImGui::Combo("Category",&p.category,cats,7)) p.filterDirty=true;
    const char* sorts[]={"Name","Duration","Resolution","Size"};
    if(ImGui::Combo("Sort",&p.sort,sorts,4)) p.filterDirty=true;
    if(ImGui::TreeNode("Filters")) {
        if(ImGui::DragFloat("Min seconds",&p.minDuration,1,0,86400)) p.filterDirty=true;
        if(ImGui::DragFloat("Max seconds (0 = any)",&p.maxDuration,1,0,86400)) p.filterDirty=true;
        if(ImGui::DragInt("Min height",&p.minHeight,1,0,8192)) p.filterDirty=true;
        ImGui::TextWrapped("Duration, resolution and size are available after thumbnail indexing.");
        if(ImGui::Button("Index video metadata")) {
            // The visible list is indexed incrementally while this mode remains enabled.
            p.indexAll=true;
        }
        ImGui::TreePop();
    }
    auto& paths=archive?p.archiveCatalog:p.catalog;
    if(ImGui::BeginMenu("Folders")) {
        if(ImGui::MenuItem("All folders",nullptr,p.folderFilter.empty())) {p.folderFilter.clear();p.filterDirty=true;}
        FolderNode root;
        for(auto& path:paths) {
            auto key=folderKey(path);auto end=key.rfind('/');if(end==std::string::npos) continue;
            key.resize(end);FolderNode* node=&root;size_t pos=0;
            while(pos<key.size()) {
                auto slash=key.find('/',pos);if(slash==std::string::npos) slash=key.size();
                auto part=key.substr(pos,slash-pos);if(!part.empty()) {
                    node=&node->children[part];node->path=key.substr(0,slash);
                }
                pos=slash+1;
            }
        }
        folderTree(root,p);ImGui::EndMenu();
    }
    if(!p.folderFilter.empty()) {
        ImGui::SameLine();if(ImGui::SmallButton("Clear folder")) {p.folderFilter.clear();p.filterDirty=true;}
    }
    // Keep one cache per source because the user can switch tabs at any time.
    static bool lastArchive=true;static std::vector<std::string> rows;
    if(p.filterDirty || lastArchive!=archive) {
        rows.clear();lastArchive=archive;auto q=Lower(p.search);
        for(const auto& path:paths) {
            if((!p.folderFilter.empty() && folderKey(path).rfind(p.folderFilter+"/",0)!=0) ||
               (Lower(path).find(q)==std::string::npos && (!p.hashes.count(path) || Lower(p.hashes[path]).find(q)==std::string::npos)) ||
               (p.favoritesOnly && !p.favorites.count(path)) ||
               (p.recentOnly && std::find(p.recent.begin(),p.recent.end(),path)==p.recent.end()) ||
               (p.category && Category(path)!=cats[p.category])) continue;
            auto it=p.thumbs.find(path);double dur=it==p.thumbs.end()?0:knownDuration(it->second);
            int h=it==p.thumbs.end()?0:(int)it->second.info.height;
            if((p.minDuration>0 && dur<p.minDuration) || (p.maxDuration>0 && (!dur || dur>p.maxDuration)) ||
               (p.minHeight>0 && h<p.minHeight)) continue;
            rows.push_back(path);
        }
        auto value=[&](const std::string& s)->double {
            auto it=p.thumbs.find(s);if(p.sort==3 && p.fileSizes.count(s)) return double(p.fileSizes[s]);
            if(it==p.thumbs.end()) return 0;
            auto& t=it->second;
            return p.sort==1?knownDuration(t):p.sort==2?double(t.info.width)*t.info.height:double(t.bytes);
        };
        std::stable_sort(rows.begin(),rows.end(),[&](auto& a,auto& b) {
            if(p.groupParts) {auto ka=MultipartKey(a),kb=MultipartKey(b);
                if(ka.empty()) ka=a;if(kb.empty()) kb=b;
                if(ka!=kb) return ka<kb;}
            if(p.sort && value(a)!=value(b)) return value(a)>value(b);
            return Lower(a)<Lower(b);
        });
        p.filterDirty=false;
    }
    if(p.indexAll) {
        for(auto& path:paths) {
            if(Lower(fs::u8path(path).extension().u8string())==".bk2" && !p.thumbs.count(path)) {
                askThumb(p,path,archive);break;
            }
        }
        if(p.thumbPending.empty() && std::all_of(paths.begin(),paths.end(),[&](auto& x){
            return Lower(fs::u8path(x).extension().u8string())!=".bk2" || p.thumbs.count(x);
        })) p.indexAll=false;
    }
    ImGui::TextDisabled("%zu results",rows.size());
    int cols=p.grid?std::max(1,(int)(ImGui::GetContentRegionAvail().x/152)):1;
    float tileW=std::min(144.f,std::max(80.f,ImGui::GetContentRegionAvail().x/cols-8));
    float tileH=tileW*9/16;
    ImGuiListClipper clip;clip.Begin(((int)rows.size()+cols-1)/cols,
        p.grid?tileH+ImGui::GetTextLineHeightWithSpacing()+ImGui::GetStyle().ItemSpacing.y:ImGui::GetTextLineHeightWithSpacing());
    while(clip.Step()) for(int row=clip.DisplayStart;row<clip.DisplayEnd;++row) for(int col=0;col<cols;++col) {
        int j=row*cols+col;if(j>=(int)rows.size()) break;
        if(col) ImGui::SameLine();
        ImGui::BeginGroup();
        const auto& path=rows[j];auto label=fs::u8path(path).filename().u8string();
        ImGui::PushID(path.c_str());bool visible=ImGui::IsRectVisible(ImGui::GetCursorScreenPos(),ImVec2(ImGui::GetContentRegionAvail().x,p.grid?105.f:20.f));
        if(p.grid && visible) askThumb(p,path,archive);
        if(p.grid) {
            auto it=p.thumbs.find(path);
            if(it!=p.thumbs.end() && it->second.srv) {it->second.lastUse=++p.thumbClock;ImGui::Image(ImTextureRef((ImTextureID)(intptr_t)it->second.srv),ImVec2(tileW,tileH));}
            else ImGui::Dummy(ImVec2(tileW,tileH));
            ImGui::SetNextItemWidth(tileW);
        }
        if(ImGui::Selectable(label.c_str(),path==p.name,0,p.grid?ImVec2(tileW,0):ImVec2(0,0))) {if(archive) Rpf9MediaOpen(path);else p.open(path);}
        if(ImGui::BeginPopupContextItem("item")) {
            bool fav=p.favorites.count(path)!=0;
            if(ImGui::MenuItem(fav?"Remove favorite":"Add favorite")) {if(fav) p.favorites.erase(path);else p.favorites.insert(path);p.saveLibrary();p.filterDirty=true;}
            if(ImGui::MenuItem("Add to queue")) {if(p.queue.size()<100) p.queue.push_back(path);p.saveLibrary();}
            ImGui::EndPopup();
        }
        if(ImGui::IsItemHovered()) ImGui::SetTooltip("%s",path.c_str());
        ImGui::PopID();ImGui::EndGroup();
    }
}
std::wstring openDialog() {
    wchar_t path[32768]{};OPENFILENAMEW o{sizeof o};o.lpstrFile=path;o.nMaxFile=32768;
    o.lpstrFilter=L"Media (*.bk2;*.wav;*.awc;*.adat)\0*.bk2;*.wav;*.awc;*.adat\0All files\0*.*\0\0";
    o.Flags=OFN_FILEMUSTEXIST|OFN_NOCHANGEDIR;return GetOpenFileNameW(&o)?path:L"";
}
std::wstring folderDialog() {
    BROWSEINFOW b{};b.lpszTitle=L"Select a local media folder";b.ulFlags=BIF_RETURNONLYFSDIRS|BIF_NEWDIALOGSTYLE;
    auto id=SHBrowseForFolderW(&b);if(!id) return {};
    wchar_t path[MAX_PATH]{};bool ok=SHGetPathFromIDListW(id,path);CoTaskMemFree(id);return ok?path:L"";
}
void remember(Player& p,const std::string& name) {
    if(std::find(p.catalog.begin(),p.catalog.end(),name)==p.catalog.end()) p.catalog.push_back(name);
}
void upload(Player& p,ID3D11Device* dev,ID3D11DeviceContext* ctx) {
    if(!p.dirty || p.pixels.empty() || !dev || !ctx) return;
    auto w=p.info.info.width,h=p.info.info.height;
    if(w!=p.tw || h!=p.th) {
        p.releaseTexture();D3D11_TEXTURE2D_DESC d{};d.Width=w;d.Height=h;d.MipLevels=1;d.ArraySize=1;
        d.Format=DXGI_FORMAT_R8G8B8A8_UNORM;d.SampleDesc.Count=1;d.Usage=D3D11_USAGE_DEFAULT;d.BindFlags=D3D11_BIND_SHADER_RESOURCE;
        if(FAILED(dev->CreateTexture2D(&d,nullptr,&p.texture)) || FAILED(dev->CreateShaderResourceView(p.texture,nullptr,&p.srv))) {
            p.releaseTexture();p.status="GPU texture allocation failed";p.pixels.clear();return;
        }
        p.tw=w;p.th=h;
    }
    auto start=std::chrono::steady_clock::now();
    ctx->UpdateSubresource(p.texture,0,nullptr,p.pixels.data(),w*4,0);p.dirty=false;
    p.uploadMs=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
}
void preview(Player& p,float width,float height,bool audioOnly=false) {
    if(!audioOnly && p.info.video && p.srv) {
        float scale=std::min(width/std::max(1u,p.tw),height/std::max(1u,p.th));
        if(p.aspect==1) scale=std::min(1.f,scale);
        float ratio=p.aspect==2?16.f/9:p.aspect==3?4.f/3:float(p.tw)/std::max(1u,p.th);
        float w=p.tw*scale,h=w/ratio;
        if(h>height) {h=height;w=h*ratio;}
        ImVec2 pos=ImGui::GetCursorScreenPos();
        pos.x+=(width-w)*.5f;pos.y+=(height-h)*.5f;
        ImGui::GetWindowDrawList()->AddImage(ImTextureRef((ImTextureID)(intptr_t)p.srv),pos,ImVec2(pos.x+w,pos.y+h));
        ImGui::Dummy(ImVec2(width,height));
    } else if(!p.peaks.empty()) {
        ImGui::Checkbox("Spectrum",&p.showSpectrum);
        float waveH=std::max(60.f,(height-ImGui::GetFrameHeightWithSpacing())*(p.showSpectrum?.58f:1.f));
        ImVec2 pos=ImGui::GetCursorScreenPos();auto* dl=ImGui::GetWindowDrawList();
        ImGui::InvisibleButton("##waveform",ImVec2(width,waveH));
        if(ImGui::IsItemActive() && ImGui::IsMouseDown(0))
            p.seek(std::clamp(double(ImGui::GetIO().MousePos.x-pos.x)/width,0.,1.)*p.duration);
        dl->AddRectFilled(pos,ImVec2(pos.x+width,pos.y+waveH),IM_COL32(20,24,32,255));
        auto channels=p.channelPeaks.size();if(!channels) channels=1;
        for(size_t c=0;c<channels;++c) {
            const auto& peaks=p.channelPeaks.empty()?p.peaks:p.channelPeaks[c];
            float chH=waveH/channels,mid=pos.y+chH*(c+.5f);
            for(size_t i=0;i<peaks.size();++i) {
                float x=pos.x+width*i/peaks.size(),a=peaks[i]*chH*.45f;
                dl->AddLine(ImVec2(x,mid-a),ImVec2(x,mid+a),c?IM_COL32(225,145,75,255):IM_COL32(85,200,230,255));
            }
        }
        float cursor=pos.x+width*float(p.time/std::max(.001,p.duration));
        dl->AddLine(ImVec2(cursor,pos.y),ImVec2(cursor,pos.y+waveH),IM_COL32(255,235,110,255),2);
        if(p.showSpectrum && p.pcm.rate) {
            if(p.spectrumAt<0 || std::abs(p.time-p.spectrumAt)>.15) {
                p.spectrum=Spectrum(p.pcm.samples,SampleOffset(p.pcm,p.time),p.pcm.channels);p.spectrumAt=p.time;
            }
            pos=ImGui::GetCursorScreenPos();float sh=std::max(40.f,height-waveH-40);
            dl->AddRectFilled(pos,ImVec2(pos.x+width,pos.y+sh),IM_COL32(20,24,32,255));
            for(size_t i=0;i<p.spectrum.size();++i) {
                float x=pos.x+width*i/p.spectrum.size(),v=std::sqrt(p.spectrum[i])*sh;
                dl->AddRectFilled(ImVec2(x,pos.y+sh-v),ImVec2(x+width/p.spectrum.size()-1,pos.y+sh),IM_COL32(110,210,130,255));
            }
            ImGui::Dummy(ImVec2(width,sh));
        }
    } else {ImGui::TextWrapped("%s",p.status.c_str());ImGui::Dummy(ImVec2(width,std::max(0.f,height-35)));}
}
}
void MediaCatalogReset() {auto& p=player();p.archiveCatalog.clear();p.filtered.clear();p.filterDirty=true;p.catalogStatus.clear();p.catalogLoading=false;}
void MediaCatalogPage(const std::vector<std::string>& paths,const std::vector<uint64_t>& sizes,const std::vector<std::string>& hashes) {
    auto& p=player();p.archiveCatalog.insert(p.archiveCatalog.end(),paths.begin(),paths.end());
    for(size_t i=0;i<paths.size() && i<sizes.size();++i) p.fileSizes[paths[i]]=sizes[i];
    for(size_t i=0;i<paths.size() && i<hashes.size();++i) p.hashes[paths[i]]=hashes[i];
    p.filterDirty=true;
}
void MediaCatalogStatus(std::string status,bool loading) {auto& p=player();p.catalogStatus=std::move(status);p.catalogLoading=loading;}
void MediaAutoplay() {auto& p=player();p.autoplay=true;p.loop=true;p.mute=true;}
void MediaSelectArchive(std::string path) {player().pendingArchive=std::move(path);}
void MediaGridPreview() {player().grid=true;}
void MediaFullscreenPreview() {player().fullscreenWhenReady=true;}
void MediaTestExport(std::wstring folder,bool mp4) {player().testExportFolder=std::move(folder);player().testMp4=mp4;}
void MediaOpenFile(std::string name) {auto& p=player();remember(p,name);p.open(std::move(name));}
void MediaOpenArchive(std::string name,std::vector<uint8_t> bytes) {
    auto& p=player();p.open(std::move(name),std::move(bytes));
}
void MediaSuspend() {auto& p=player();if(p.playing || p.preroll) p.play(false);}
void MediaDraw(ID3D11Device* dev,ID3D11DeviceContext* ctx,float height) {
    auto& p=player();Rpf9MediaCatalogStart();p.poll();pollThumbs(p,dev);upload(p,dev,ctx);
    metrics(p,dev);
    if(!p.pendingArchive.empty() && std::find(p.archiveCatalog.begin(),p.archiveCatalog.end(),p.pendingArchive)!=p.archiveCatalog.end()) {
        auto path=std::move(p.pendingArchive);p.pendingArchive.clear();Rpf9MediaOpen(path);
    }
    if(p.fullscreenWhenReady && p.srv) {p.fullscreenWhenReady=false;p.full=true;}
    if(!p.testExportFolder.empty() && p.ready && p.info.video) {
        auto folder=std::move(p.testExportFolder);p.testExportFolder.clear();
        auto source=p.name;bool mp4=p.testMp4;
        if(std::find(p.archiveCatalog.begin(),p.archiveCatalog.end(),source)!=p.archiveCatalog.end()) {
            p.exportPending=true;
            Rpf9MediaRead(source,[&p,source,folder,mp4](std::vector<uint8_t> bytes) {
                p.exportPending=false;
                if(bytes.empty()) {p.status="Cannot read archive for export.";return;}
                p.sequence.start(source,std::move(bytes),folder,0,12,mp4);
            });
        } else p.sequence.start(source,{},folder,0,12,mp4);
    }
    if(p.autoplay && p.ready && !p.audioPending && p.duration>0) {p.autoplay=false;p.play(true);}
    if(p.playing) {
        p.time=p.anchorTime+(ImGui::GetTime()-p.anchorClock)*p.speed;
        if(p.audio && !(p.hdr.dwFlags & WHDR_DONE)) {
            MMTIME mt{};mt.wType=TIME_SAMPLES;
            if(waveOutGetPosition(p.audio,&mt,sizeof mt)==MMSYSERR_NOERROR && mt.wType==TIME_SAMPLES && p.pcm.rate) {
                double clock=p.syncTime+(ImGui::GetTime()-p.syncClock)*p.speed;p.time=p.audioStart+double(mt.u.sample)/p.pcm.rate;
                p.maxDriftMs=std::max(p.maxDriftMs,std::abs(clock-p.time)*1000);
            }
            p.anchorTime=p.time;p.anchorClock=ImGui::GetTime();
        }
        double end=p.loop && p.region && p.loopOut>p.loopIn?std::min<double>(p.loopOut,p.duration):p.duration;
        if(p.time>=end) {
            if(p.loop && end>0) {
                double begin=p.region?std::clamp<double>(p.loopIn,0,end-.000001):0;
                p.time=begin+std::fmod(std::max(0.,p.time-begin),end-begin);p.anchor();p.startAudio();
            } else {
                p.time=p.duration;p.play(false);
                if(!p.queue.empty()) {
                    auto path=p.queue.front();p.queue.erase(p.queue.begin());p.saveLibrary();p.autoplay=true;
                    if(std::find(p.archiveCatalog.begin(),p.archiveCatalog.end(),path)!=p.archiveCatalog.end()) {
                        p.ready=false;Rpf9MediaOpen(path);
                    } else p.open(path);
                }
            }
        }
    }
    if(!ImGui::GetIO().WantTextInput && !ImGui::IsAnyItemActive() && p.ready) {
        if(ImGui::IsKeyPressed(ImGuiKey_Space) && p.duration>0 && !p.audioPending) p.play(!(p.playing || p.preroll));
        if(ImGui::IsKeyPressed(ImGuiKey_LeftArrow)) p.seek(p.time-5);
        if(ImGui::IsKeyPressed(ImGuiKey_RightArrow)) p.seek(p.time+5);
        if(ImGui::IsKeyPressed(ImGuiKey_M)) {p.mute=!p.mute;p.setVolume();}
        if(ImGui::IsKeyPressed(ImGuiKey_F) && p.info.video) p.full=!p.full;
        if(ImGui::IsKeyPressed(ImGuiKey_Escape)) p.full=false;
    }
    p.requestFrame();
    p.finishPreroll();
    ImGui::TextUnformatted("Media");ImGui::SameLine();
    if(ImGui::Button("Open file")) {
        auto w=openDialog();if(!w.empty()) {auto n=fs::path(w).u8string();remember(p,n);p.open(n);}
    }
    ImGui::SameLine();if(ImGui::Button("Scan folder")) {auto w=folderDialog();if(!w.empty()) p.worker.submit({Kind::Scan,0,0,fs::path(w).u8string(),{}});}
    ImGui::SameLine();ImGui::TextDisabled("%s",p.status.c_str());
    float body=std::max(110.f,height-96);
    if(ImGui::BeginTable("media-layout",3,ImGuiTableFlags_Resizable|ImGuiTableFlags_BordersInnerV|ImGuiTableFlags_SizingStretchProp)) {
        ImGui::TableSetupColumn("Browser",ImGuiTableColumnFlags_WidthStretch,.23f);
        ImGui::TableSetupColumn("Preview",ImGuiTableColumnFlags_WidthStretch,.54f);
        ImGui::TableSetupColumn("Inspector",ImGuiTableColumnFlags_WidthStretch,.23f);
        ImGui::TableNextColumn();ImGui::BeginChild("media-browser",ImVec2(0,body),ImGuiChildFlags_Borders);
        ImGui::TextUnformatted("Media library");
        if(ImGui::InputTextWithHint("##search","Search filename, path or hash",p.search,sizeof p.search)) p.filterDirty=true;
        if(ImGui::BeginTabBar("media-sources")) {
            if(ImGui::BeginTabItem("Game archives")) {
                ImGui::TextWrapped("%s",p.catalogStatus.c_str());
                ImGui::BeginDisabled(p.catalogLoading);if(ImGui::Button("Refresh index")) Rpf9MediaCatalogRefresh();ImGui::EndDisabled();
                ImGui::SameLine();if(ImGui::Button("Game settings")) Rpf9MediaSettings();
                library(p,true);ImGui::EndTabItem();
            }
            if(ImGui::BeginTabItem("Local files")) {library(p,false);ImGui::EndTabItem();}
            if(ImGui::BeginTabItem("Queue")) {
                for(size_t i=0;i<p.queue.size();++i) {
                    ImGui::PushID((int)i);auto path=p.queue[i];
                    if(ImGui::Selectable(fs::u8path(path).filename().u8string().c_str())) {
                        if(std::find(p.archiveCatalog.begin(),p.archiveCatalog.end(),path)!=p.archiveCatalog.end()) Rpf9MediaOpen(path);else p.open(path);
                    }
                    if(ImGui::BeginPopupContextItem()) {
                        if(ImGui::MenuItem("Remove")) {p.queue.erase(p.queue.begin()+i);p.saveLibrary();ImGui::EndPopup();ImGui::PopID();break;}
                        ImGui::EndPopup();
                    }
                    ImGui::PopID();
                }
                ImGui::EndTabItem();
            }
            ImGui::EndTabBar();
        }
        ImGui::EndChild();ImGui::TableNextColumn();
        ImGui::BeginChild("media-preview",ImVec2(0,body),ImGuiChildFlags_Borders);
        if(ImGui::BeginTabBar("media-tabs")) {
            if(ImGui::BeginTabItem("Video")) {
                float w=std::max(1.f,ImGui::GetContentRegionAvail().x),h=std::max(40.f,ImGui::GetContentRegionAvail().y-8);
                if(p.info.video) preview(p,w,h); else ImGui::TextDisabled("Open a BK2 video to preview.");
                ImGui::EndTabItem();
            }
            if(ImGui::BeginTabItem("Audio",nullptr,(p.ready && !p.info.video && p.tabGen!=p.gen)?ImGuiTabItemFlags_SetSelected:0)) {
                float w=std::max(1.f,ImGui::GetContentRegionAvail().x),h=std::max(40.f,ImGui::GetContentRegionAvail().y-8);
                if(!p.peaks.empty()) preview(p,w,h,true); else ImGui::TextDisabled("No decoded PCM audio available.");
                ImGui::EndTabItem();
            }
            if(p.ready) p.tabGen=p.gen;
            ImGui::EndTabBar();
        }
        ImGui::EndChild();ImGui::TableNextColumn();ImGui::BeginChild("media-inspector",ImVec2(0,body),ImGuiChildFlags_Borders);
        ImGui::TextUnformatted("Metadata inspector");ImGui::TextWrapped("%s",p.name.empty()?"No media selected":fs::u8path(p.name).filename().u8string().c_str());
        if(!p.name.empty() && std::find(p.archiveCatalog.begin(),p.archiveCatalog.end(),p.name)!=p.archiveCatalog.end()) {
            if(ImGui::Button("Locate in RPF9")) Rpf9MediaLocate(p.name);
            if(ImGui::TreeNode("Archive metadata")) {
                ImGui::TextWrapped("%s",p.name.c_str());
                if(p.hashes.count(p.name)) ImGui::Text("Entry hash: %s",p.hashes[p.name].c_str());
                if(p.fileSizes.count(p.name)) ImGui::Text("Decoded bytes: %llu",p.fileSizes[p.name]);
                ImGui::TreePop();
            }
        }
        if(p.info.video) {
            auto v=p.info.info;ImGui::Text("%u x %u | %.3f fps",v.width,v.height,double(v.fpsNum)/v.fpsDen);
            ImGui::Text("Revision %c | %u frames",(char)v.revision,v.frames);
            ImGui::Text("%.3f seconds",p.duration);
            ImGui::TextDisabled("Bink 2 | %u audio tracks",v.tracks);
            if(ImGui::TreeNode("Resource dependencies")) {
                for(size_t i=0;i<p.info.tracks.size();++i)
                    ImGui::Text("Embedded audio %zu | ID %u%s",i,p.info.tracks[i].id,p.info.tracks[i].supported?"":" (unsupported)");
                ImGui::TextWrapped("External subtitle and scene references are not resolved.");
                ImGui::TreePop();
            }
            const char* aspects[]={"Fit","Native pixels","16:9","4:3"};
            ImGui::Combo("Display",&p.aspect,aspects,4);
            if(ImGui::TreeNode("Playback diagnostics")) {
                ImGui::Text("Decoded: %llu | skipped clock frames: %llu",p.decoded,p.dropped);
                ImGui::Text("Decode %.2f ms",p.decodeMs);
                ImGui::Text("GPU submit %.2f ms",p.uploadMs);
                ImGui::Text("Last seek %.2f ms",p.seekMs);
                ImGui::Text("Last thumbnail %.2f ms",p.thumbMs);
                ImGui::Text("Max clock difference %.2f ms",p.maxDriftMs);
                ImGui::Text("CPU %.1f%% of one core",p.processCpu);
                ImGui::Text("Private RAM %.1f MiB",p.ram/1048576.0);
                ImGui::Text("GPU local usage %.1f MiB",p.vram/1048576.0);
                ImGui::Text("Device: %s",p.deviceStatus.c_str());
                ImGui::TreePop();
            }
            if(ImGui::BeginCombo("Audio track",p.track<0?"None":"Selected")) {
                if(ImGui::Selectable("None",p.track<0)) p.audioTrack(-1);
                for(size_t i=0;i<p.info.tracks.size();++i) {auto t=p.info.tracks[i];char label[100];
                    snprintf(label,sizeof label,"Track %zu | %u Hz | %u ch%s",i,t.rate,t.channels,t.supported?"":" (unsupported)");
                    ImGui::BeginDisabled(!t.supported);if(ImGui::Selectable(label,(int)i==p.track)) p.audioTrack((int)i);ImGui::EndDisabled();}
                ImGui::EndCombo();
            }
        }
        if(!p.info.bank.empty()) {
            ImGui::Text("%zu AWC streams",p.info.bank.size());
            const char* label=p.bankTrack<0?"Choose stream":"Selected stream";
            ImGui::InputTextWithHint("##banksearch","Search stream ID",p.bankSearch,sizeof p.bankSearch);
            if(ImGui::BeginCombo("Bank stream",label)) {
                for(size_t i=0;i<p.info.bank.size();++i) {
                    const auto& t=p.info.bank[i];char text[128];
                    snprintf(text,sizeof text,"%08X | %u Hz | codec %u%s",t.id,t.rate,t.codec,t.playable?"":" (unsupported)");
                    if(p.bankSearch[0] && std::string(text).find(p.bankSearch)==std::string::npos) continue;
                    ImGui::BeginDisabled(!t.playable);
                    if(ImGui::Selectable(text,(int)i==p.bankTrack)) p.selectBank((int)i);
                    ImGui::EndDisabled();
                }
                ImGui::EndCombo();
            }
        }
        if(p.pcm.rate) {
            ImGui::Text("%u Hz | %u channels",p.pcm.rate,p.pcm.channels);
            ImGui::Text("PCM output: %.0f kbps",double(p.pcm.rate)*p.pcm.channels*16/1000);
            ImGui::Text("%.3f seconds",p.duration);
            if(p.pcm.channels==2) {
                const char* channels[]={"Stereo","Left only","Right only"};int selected=p.channel+1;
                if(ImGui::Combo("Channels",&selected,channels,3)) {p.channel=selected-1;if(p.playing) p.startAudio();}
            }
            float peak=0;
            size_t at=SampleOffset(p.pcm,p.time),end=std::min(p.pcm.samples.size(),at+size_t(p.pcm.channels)*512);
            for(size_t i=at;i<end;++i) peak=std::max(peak,std::abs((int)p.pcm.samples[i])/32768.f);
            ImGui::ProgressBar(peak,ImVec2(-1,0),"Peak");
        }
        if(p.info.video && ImGui::Button("Fullscreen")) p.full=true;
        ImGui::BeginDisabled(!p.srv || p.pixels.empty());
        if(p.info.video && ImGui::Button("Capture frame...")) {
            auto path=SaveFileDialog(L"frame.png",L"PNG images\0*.png\0\0",L"png");
            if(!path.empty()) {
                std::error_code ec;
                if(fs::equivalent(fs::path(path),fs::u8path(p.name),ec)) p.status="Source file cannot be overwritten.";
                else p.status=SavePNG(path,p.tw,p.th,p.pixels.data())?"Frame saved.":"Frame capture failed.";
            }
        }
        if(p.info.video) {
            ImGui::InputScalar("First frame",ImGuiDataType_U32,&p.exportFirst);
            ImGui::InputScalar("Frame count",ImGuiDataType_U32,&p.exportCount);
            auto exportVideo=[&](bool mp4) {
                auto folder=folderDialog();if(folder.empty()) return;
                auto source=p.name;auto first=p.exportFirst,count=p.exportCount;
                bool archive=std::find(p.archiveCatalog.begin(),p.archiveCatalog.end(),source)!=p.archiveCatalog.end();
                if(archive) {
                    p.exportPending=true;
                    Rpf9MediaRead(source,[&p,source,folder,first,count,mp4](std::vector<uint8_t> bytes) {
                        p.exportPending=false;
                        if(bytes.empty()) {p.status="Cannot read archive for export.";return;}
                        p.sequence.start(source,std::move(bytes),folder,first,count,mp4);
                    });
                } else p.sequence.start(source,{},folder,first,count,mp4);
            };
            ImGui::BeginDisabled(p.sequence.running || p.exportPending || !p.exportCount);
            if(ImGui::Button("Export PNG sequence...")) exportVideo(false);
            ImGui::BeginDisabled(); ImGui::Button("Export H.264 MP4 (video only)..."); ImGui::EndDisabled();
            if(ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("Disabled until encoder output can be safely confined.");
            ImGui::EndDisabled();
        }
        if(p.sequence.running) {
            ImGui::ProgressBar(float(p.sequence.progress)/std::max(1u,p.sequence.total.load()));
            if(ImGui::Button("Cancel export")) p.sequence.cancel=true;
        } else if(!p.sequence.status().empty()) ImGui::TextWrapped("%s",p.sequence.status().c_str());
        ImGui::EndDisabled();
        ImGui::BeginDisabled(p.pcm.samples.empty());
        if(ImGui::Button("Export WAV...")) {
            auto path=SaveFileDialog(L"audio.wav",L"WAV audio\0*.wav\0\0",L"wav");
            if(!path.empty()) {
                std::error_code ec;bool same=fs::equivalent(fs::path(path),fs::u8path(p.name),ec);
                if(same) p.status="Source file cannot be overwritten.";
                else try {auto b=WaveBytes(p.pcm);safe_output::write(fs::path(path),b.data(),b.size(),true);p.status="WAV exported.";} catch(const std::exception& e) {p.status=e.what();}
            }
        }
        ImGui::EndDisabled();ImGui::EndChild();ImGui::EndTable();
    }
    ImGui::Separator();
    ImGui::BeginDisabled(!p.ready || p.duration<=0 || p.audioPending);
    if(ImGui::Button(p.preroll?"Cancel buffer":p.playing?"Pause":"Play")) p.play(!(p.playing || p.preroll));
    ImGui::SameLine();if(ImGui::Button("Stop")) {p.play(false);p.seek(0);}
    ImGui::SameLine();if(ImGui::Button("< frame")) {p.play(false);p.seek(p.time-(p.info.video?double(p.info.info.fpsDen)/p.info.info.fpsNum:0.01));}
    ImGui::SameLine();if(ImGui::Button("frame >")) {p.play(false);p.seek(p.time+(p.info.video?double(p.info.info.fpsDen)/p.info.info.fpsNum:0.01));}
    ImGui::SameLine();ImGui::Checkbox("Loop",&p.loop);
    if(p.loop) {
        ImGui::SameLine();ImGui::Checkbox("Region",&p.region);
        if(p.region) {
            if(p.loopOut<=p.loopIn) p.loopOut=(float)p.duration;
            ImGui::SetNextItemWidth(110);ImGui::DragFloat("In",&p.loopIn,.05f,0,p.loopOut);
            ImGui::SameLine();ImGui::SetNextItemWidth(110);ImGui::DragFloat("Out",&p.loopOut,.05f,p.loopIn,(float)p.duration);
        }
    }
    ImGui::SameLine();if(ImGui::Checkbox("Mute",&p.mute)) p.setVolume();
    ImGui::SameLine();ImGui::SetNextItemWidth(100);if(ImGui::SliderFloat("Volume",&p.volume,0,1)) p.setVolume();
    ImGui::SameLine();ImGui::SetNextItemWidth(100);if(ImGui::SliderFloat("Speed",&p.speed,.25f,2.f) && p.playing) {p.anchor();p.startAudio();}
    float t=(float)p.time;
    if(ImGui::SliderFloat("Timeline",&t,0,(float)std::max(.001,p.duration),"%.3f s")) p.seek(t);
    ImGui::EndDisabled();
    if(p.full) {
        auto* vp=ImGui::GetMainViewport();ImGui::SetNextWindowPos(vp->Pos);ImGui::SetNextWindowSize(vp->Size);
        ImGui::Begin("Media fullscreen",&p.full,ImGuiWindowFlags_NoDecoration|ImGuiWindowFlags_NoSavedSettings);
        if(ImGui::IsKeyPressed(ImGuiKey_Escape)) p.full=false;
        preview(p,ImGui::GetContentRegionAvail().x,std::max(1.f,ImGui::GetContentRegionAvail().y-30));
        if(ImGui::Button("Exit fullscreen (Esc)")) p.full=false;ImGui::End();
    }
}
void MediaShutdown() {auto& p=player();p.stopAudio();p.worker.stop();p.thumbnails.stop();p.sequence.stop();for(auto& x:p.thumbs) x.second.release();p.releaseTexture();}
