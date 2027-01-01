#ifndef NOMINMAX
#define NOMINMAX
#endif
#include "media_workspace.h"
#include "media_core.h"
#include "app_common.h"
#include <windows.h>
#include <d3d11.h>
#include <mmsystem.h>
#include <commdlg.h>
#include <shlobj.h>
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
    std::vector<uint8_t> pixels;std::vector<float> peaks;std::vector<std::string> files;std::string error;
};
struct Worker {
    std::mutex m;std::condition_variable cv;std::deque<Job> jobs;std::deque<Event> events;
    std::thread thread;bool quit=false;
    void post(Event e) {
        std::lock_guard<std::mutex> lock(m);
        if(e.kind==Kind::Frame) events.erase(std::remove_if(events.begin(),events.end(),[](auto& v){return v.kind==Kind::Frame;}),events.end());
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
             if(quit) break; j=std::move(jobs.front());jobs.pop_front();}
            Event e;e.kind=j.kind;e.gen=j.gen;e.index=j.index;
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
                        e.peaks=Waveform(e.pcm);post(std::move(e));continue;
                    }
                    if(j.bytes.size()>=4 && !memcmp(j.bytes.data(),"ADAT",4)) {
                        if(!Bank(j.bytes,bank,e.error)) throw std::runtime_error(e.error);
                        e.info.bank=bank;bankBytes=std::move(j.bytes);post(std::move(e));continue;
                    }
                    if(j.bytes.size()>=4 && !memcmp(j.bytes.data(),"TADA",4))
                        throw std::runtime_error("Big-endian AWC is unsupported.");                    dec.reset(vw_media_open(j.bytes.data(),j.bytes.size(),&info));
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
                    e.peaks=Waveform(e.pcm);
                } else if(!dec) continue;
                else if(j.kind==Kind::Frame) {
                    e.pixels.resize(size_t(info.width)*info.height*4);
                    if(!vw_media_frame(dec.get(),j.index,e.pixels.data(),e.pixels.size())) throw std::runtime_error(decoderError());
                } else if(j.kind==Kind::Audio) {
                    uint32_t rate=0,ch=0;void* raw=vw_media_audio(dec.get(),j.index,&rate,&ch);
                    if(!raw) throw std::runtime_error(decoderError());
                    std::unique_ptr<void,void(*)(void*)> pcm(raw,vw_media_pcm_close);size_t n=0;auto* p=vw_media_pcm(pcm.get(),&n);
                    if(!p || !n || !rate || !ch) throw std::runtime_error("Empty decoded audio");
                    e.pcm.rate=rate;e.pcm.channels=ch;e.pcm.samples.assign(p,p+n);e.peaks=Waveform(e.pcm);
                }
            } catch(const std::exception& ex) {e.error=ex.what();}
            post(std::move(e));
        }
    }
};
struct Player {
    Worker worker;uint64_t gen=0;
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
        hdr.lpData=(LPSTR)(pcm.samples.data()+offset);hdr.dwBufferLength=(DWORD)((pcm.samples.size()-offset)*2);
        if(waveOutPrepareHeader(audio,&hdr,sizeof hdr)!=MMSYSERR_NOERROR) {stopAudio();return;}
        prepared=true;audioStart=time;setVolume();if(waveOutWrite(audio,&hdr,sizeof hdr)!=MMSYSERR_NOERROR) {stopAudio();status="Audio playback failed.";}
    }
    void anchor() {anchorTime=time;anchorClock=ImGui::GetTime();}
    void play(bool on) {playing=on;if(on) {if(time>=duration) time=0;anchor();startAudio();} else stopAudio();}
    void seek(double t) {time=std::clamp(t,0.,duration);anchor();if(playing) startAudio();}
    void open(std::string n,std::vector<uint8_t> bytes={}) {
        play(false);++gen;ready=false;info={};pcm={};peaks.clear();pixels.clear();dirty=false;releaseTexture();
        name=n;time=duration=0;track=bankTrack=-1;requested=shown=UINT32_MAX;audioPending=false;status="Opening media...";
        worker.submit({Kind::Open,gen,0,std::move(n),std::move(bytes)});
    }
    void requestFrame() {
        if(!ready || !info.video) return;
        auto i=FrameAt(time,info.info.fpsNum,info.info.fpsDen,info.info.frames);
        if(i!=requested) {requested=i;worker.submit({Kind::Frame,gen,i,{},{}});}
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
                } else {pcm=std::move(e.pcm);peaks=std::move(e.peaks);duration=Duration(pcm);}
            } else if(e.kind==Kind::Frame) {pixels=std::move(e.pixels);dirty=true;shown=e.index;}
            else if(e.kind==Kind::BankTrack) {pcm=std::move(e.pcm);peaks=std::move(e.peaks);duration=Duration(pcm);audioPending=false;status="PCM stream ready.";}
            else if(e.kind==Kind::Audio && (int)e.index==track) {
                pcm=std::move(e.pcm);peaks=std::move(e.peaks);audioPending=false;status="Audio ready";
                if(playing) startAudio();
            }
        }
    }
};
Player& player() {static Player p;return p;}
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
    ctx->UpdateSubresource(p.texture,0,nullptr,p.pixels.data(),w*4,0);p.dirty=false;
}
void preview(Player& p,float width,float height,bool audioOnly=false) {
    if(!audioOnly && p.info.video && p.srv) {
        float scale=std::min(width/std::max(1u,p.tw),height/std::max(1u,p.th));
        float w=p.tw*scale,h=p.th*scale;ImVec2 pos=ImGui::GetCursorScreenPos();
        pos.x+=(width-w)*.5f;pos.y+=(height-h)*.5f;
        ImGui::GetWindowDrawList()->AddImage(ImTextureRef((ImTextureID)(intptr_t)p.srv),pos,ImVec2(pos.x+w,pos.y+h));
        ImGui::Dummy(ImVec2(width,height));
    } else if(!p.peaks.empty()) {
        ImVec2 pos=ImGui::GetCursorScreenPos();auto* dl=ImGui::GetWindowDrawList();
        dl->AddRectFilled(pos,ImVec2(pos.x+width,pos.y+height),IM_COL32(20,24,32,255));
        for(size_t i=0;i<p.peaks.size();++i) {
            float x=pos.x+width*i/p.peaks.size(),a=p.peaks[i]*height*.45f;
            dl->AddLine(ImVec2(x,pos.y+height*.5f-a),ImVec2(x,pos.y+height*.5f+a),IM_COL32(85,200,230,255));
        }
        ImGui::Dummy(ImVec2(width,height));
    } else {ImGui::TextWrapped("%s",p.status.c_str());ImGui::Dummy(ImVec2(width,std::max(0.f,height-35)));}
}
}
void MediaCatalogReset() {auto& p=player();p.archiveCatalog.clear();p.filtered.clear();p.filterDirty=true;p.catalogStatus.clear();p.catalogLoading=false;}
void MediaCatalogPage(const std::vector<std::string>& paths) {auto& p=player();p.archiveCatalog.insert(p.archiveCatalog.end(),paths.begin(),paths.end());p.filterDirty=true;}
void MediaCatalogStatus(std::string status,bool loading) {auto& p=player();p.catalogStatus=std::move(status);p.catalogLoading=loading;}
void MediaAutoplay() {auto& p=player();p.autoplay=true;p.loop=true;p.mute=true;}
void MediaOpenFile(std::string name) {auto& p=player();remember(p,name);p.open(std::move(name));}
void MediaOpenArchive(std::string name,std::vector<uint8_t> bytes) {
    auto& p=player();p.open(std::move(name),std::move(bytes));
}
void MediaSuspend() {auto& p=player();if(p.playing) p.play(false);}
void MediaDraw(ID3D11Device* dev,ID3D11DeviceContext* ctx,float height) {
    auto& p=player();Rpf9MediaCatalogStart();p.poll();upload(p,dev,ctx);
    if(p.autoplay && p.ready && !p.audioPending && p.duration>0) {p.autoplay=false;p.play(true);}
    if(p.playing) {
        p.time=p.anchorTime+(ImGui::GetTime()-p.anchorClock)*p.speed;
        if(p.audio && !(p.hdr.dwFlags & WHDR_DONE)) {
            MMTIME mt{};mt.wType=TIME_SAMPLES;
            if(waveOutGetPosition(p.audio,&mt,sizeof mt)==MMSYSERR_NOERROR && mt.wType==TIME_SAMPLES && p.pcm.rate)
                p.time=p.audioStart+double(mt.u.sample)/p.pcm.rate;
            p.anchorTime=p.time;p.anchorClock=ImGui::GetTime();
        }
        if(p.time>=p.duration) {if(p.loop && p.duration>0) {p.time=std::fmod(p.time,p.duration);p.anchor();p.startAudio();}
            else {p.time=p.duration;p.play(false);}}
    }
    p.requestFrame();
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
        ImGui::TextUnformatted("Resource browser");
        if(ImGui::InputTextWithHint("##search","Search media",p.search,sizeof p.search)) p.filterDirty=true;
        if(ImGui::BeginTabBar("media-sources")) {
            if(ImGui::BeginTabItem("Game archives")) {
                ImGui::TextWrapped("%s",p.catalogStatus.c_str());
                ImGui::BeginDisabled(p.catalogLoading); if(ImGui::Button("Refresh index")) Rpf9MediaCatalogRefresh(); ImGui::EndDisabled();
                ImGui::SameLine();if(ImGui::Button("Game settings")) Rpf9MediaSettings();
                if(p.filterDirty) {
                    p.filtered.clear();std::string q=p.search;
                    std::transform(q.begin(),q.end(),q.begin(),[](unsigned char c){return char(std::tolower(c));});
                    for(size_t i=0;i<p.archiveCatalog.size();++i) {
                        auto t=p.archiveCatalog[i];std::transform(t.begin(),t.end(),t.begin(),[](unsigned char c){return char(std::tolower(c));});
                        if(t.find(q)!=std::string::npos) p.filtered.push_back(i);
                    }
                    p.filterDirty=false;
                }
                ImGuiListClipper clip;clip.Begin((int)p.filtered.size());
                while(clip.Step()) for(int j=clip.DisplayStart;j<clip.DisplayEnd;++j) {
                    const auto& path=p.archiveCatalog[p.filtered[j]];
                    auto label=fs::u8path(path).filename().u8string();
                    ImGui::PushID(path.c_str());
                    if(ImGui::Selectable(label.c_str(),path==p.name)) Rpf9MediaOpen(path);
                    if(ImGui::IsItemHovered()) ImGui::SetTooltip("%s",path.c_str());
                    ImGui::PopID();
                }
                ImGui::EndTabItem();
            }
            if(ImGui::BeginTabItem("Local files")) {
                std::string query=p.search;std::transform(query.begin(),query.end(),query.begin(),[](unsigned char c){return char(std::tolower(c));});
                for(const auto& f:p.catalog) {
                    auto lower=f;std::transform(lower.begin(),lower.end(),lower.begin(),[](unsigned char c){return char(std::tolower(c));});
                    if(lower.find(query)==std::string::npos) continue;
                    auto label=fs::u8path(f).filename().u8string();ImGui::PushID(f.c_str());
                    if(ImGui::Selectable(label.c_str(),f==p.name)) p.open(f);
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
        if(p.info.video) {
            auto v=p.info.info;ImGui::Text("%u x %u | %.3f fps",v.width,v.height,double(v.fpsNum)/v.fpsDen);
            ImGui::Text("Revision %c | %u frames",(char)v.revision,v.frames);
            ImGui::Text("%.3f seconds",p.duration);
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
        if(p.pcm.rate) {ImGui::Text("%u Hz | %u channels",p.pcm.rate,p.pcm.channels);ImGui::Text("%.3f seconds",p.duration);}
        if(p.info.video && ImGui::Button("Fullscreen")) p.full=true;
        ImGui::BeginDisabled(!p.srv || p.pixels.empty());
        if(p.info.video && ImGui::Button("Capture frame...")) {
            auto path=SaveFileDialog(L"frame.png",L"PNG images\0*.png\0\0",L"png");
            if(!path.empty()) p.status=SavePNG(path,p.tw,p.th,p.pixels.data())?"Frame saved.":"Frame capture failed.";
        }
        ImGui::EndDisabled();
        ImGui::BeginDisabled(p.pcm.samples.empty());
        if(ImGui::Button("Export WAV...")) {
            auto path=SaveFileDialog(L"audio.wav",L"WAV audio\0*.wav\0\0",L"wav");
            if(!path.empty()) {auto b=WaveBytes(p.pcm);std::ofstream f(fs::path(path),std::ios::binary);f.write((const char*)b.data(),b.size());p.status=f?"WAV exported.":"Export failed.";}
        }
        ImGui::EndDisabled();ImGui::EndChild();ImGui::EndTable();
    }
    ImGui::Separator();
    ImGui::BeginDisabled(!p.ready || p.duration<=0 || p.audioPending);
    if(ImGui::Button(p.playing?"Pause":"Play")) p.play(!p.playing);
    ImGui::SameLine();if(ImGui::Button("Stop")) {p.play(false);p.seek(0);}
    ImGui::SameLine();if(ImGui::Button("< frame")) {p.play(false);p.seek(p.time-(p.info.video?double(p.info.info.fpsDen)/p.info.info.fpsNum:0.01));}
    ImGui::SameLine();if(ImGui::Button("frame >")) {p.play(false);p.seek(p.time+(p.info.video?double(p.info.info.fpsDen)/p.info.info.fpsNum:0.01));}
    ImGui::SameLine();ImGui::Checkbox("Loop",&p.loop);
    ImGui::SameLine();if(ImGui::Checkbox("Mute",&p.mute)) p.setVolume();
    ImGui::SameLine();ImGui::SetNextItemWidth(100);if(ImGui::SliderFloat("Volume",&p.volume,0,1)) p.setVolume();
    ImGui::SameLine();ImGui::SetNextItemWidth(100);if(ImGui::SliderFloat("Speed",&p.speed,.5f,2.f) && p.playing) {p.anchor();p.startAudio();}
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
void MediaShutdown() {auto& p=player();p.stopAudio();p.worker.stop();p.releaseTexture();}
