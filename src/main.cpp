// LeonidaWalker - .ttpf doku paketlerini incelemek için masaüstü programı (Win32 + DirectX 11 + Dear ImGui)
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include "safe_output.h"
#include <shellapi.h>
#include <shobjidl.h>
#include <commdlg.h>
#include <wincodec.h>
#include <d3d11.h>
#include <dxgi1_6.h>
#include <filesystem>
#include <algorithm>
#include <thread>
#include <condition_variable>
#include <deque>
#include <unordered_map>
#include <cmath>
#include <cstring>
#include <map>
#include <fstream>

#include "alpha_diagnostics.h"
#include "native_animation_ui.h"
#include "clothes.h"
#include "media_workspace.h"
#include "discord_presence.h"
#include "discord_presence_ui.h"
#include "perf.h"
#include "toolbar_performance.h"
#include "workspace_commands.h"
#include "recent_folders.h"
#include "panel_layout_ui.h"
#include "world_workspace.h"
#include "viewport_navigation.h"
#include "imgui.h"
#include "ui_theme.h"
#include "imgui_impl_win32.h"
#include "imgui_impl_dx11.h"
#include "d3d12_layer.h"
#include "collision_gpu.h"
#include "native_mesh.h"
#include "service.h"
#include "timecycle_files.h"
#include <fstream>
#include "pres.h"
#include "world_index.h"
#include "ttpf.h"
#include "texture_inspector.h"
#include "atlas.h"
#include "app_common.h"
#include "clothes.h"
#include "rt_shadow.h"

using namespace ttpf;
namespace fs = std::filesystem;

// ============================================================ D3D
// The program draws with Direct3D 12 through a layer of its own (d3d12_layer.h); --dx11, or a card without it: the system's
// Direct3D 11 and no ray traced shadows. (Microsoft's D3D11On12 cost some 11 ms a frame.)
ID3D11Device* g_dev = nullptr;
ID3D11DeviceContext* g_ctx = nullptr;
static IDXGISwapChain* g_swap = nullptr;
static ID3D11RenderTargetView* g_rtv = nullptr;
static UINT g_resizeW = 0, g_resizeH = 0;
static bool g_occluded = false;
HWND g_hwnd = nullptr;
static bool g_rpf9 = false;     // RPF9 archive browser mode
static bool g_world = false;    // world (map) viewer mode
static bool g_model = false;    // single model viewer mode (g_world is off)
static bool g_clothes = false;  // the clothes (g_world and g_model are off)
static bool g_vehicles = false;
static bool g_animation = false;
static bool g_media = false;
void MediaActivate() { g_media=true; g_animation=g_rpf9=g_world=g_model=g_clothes=g_vehicles=false; }
void MediaShowArchives() {g_media=g_animation=g_world=g_model=g_clothes=g_vehicles=false;g_rpf9=true;}
bool g_modelRequest = false;
static std::vector<std::wstring> g_dropped;
std::vector<std::wstring> g_projectDrops;
std::string g_gpuName, g_apiName;

// on laptops with two GPUs, ask for the fast one
extern "C" { __declspec(dllexport) DWORD NvOptimusEnablement = 1; __declspec(dllexport) int AmdPowerXpressRequestHighPerformance = 1; }

Made g_made;
static void CreateRT() {
    ID3D11Texture2D* bb; g_swap->GetBuffer(0, IID_PPV_ARGS(&bb)); g_dev->CreateRenderTargetView(bb, nullptr, &g_rtv); bb->Release();
}
static void CleanupRT() { if (g_rtv) { g_rtv->Release(); g_rtv = nullptr; } }
static bool CreateDevice(HWND h, bool allow12) {
    DXGI_SWAP_CHAIN_DESC sd = {};
    sd.BufferCount = 2; sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM; sd.BufferDesc.RefreshRate = {60, 1};
    sd.Flags = DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH; sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.OutputWindow = h; sd.SampleDesc.Count = 1; sd.Windowed = TRUE; sd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;
    D3D_FEATURE_LEVEL fl; const D3D_FEATURE_LEVEL fls[2] = {D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_0};
    IDXGIFactory6* fac = nullptr; IDXGIAdapter1* fast = nullptr;          // of a laptop's two cards the fast one
    if (SUCCEEDED(CreateDXGIFactory2(0, IID_PPV_ARGS(&fac)))) { fac->EnumAdapterByGpuPreference(0, DXGI_GPU_PREFERENCE_HIGH_PERFORMANCE, IID_PPV_ARGS(&fast)); fac->Release(); }
    HRESULT r = E_FAIL; static const bool software = getenv("TTPF_WARP") != nullptr;      // testing aid: as on a computer without a graphics card
    // Opt-in SDK validation. The debug layer is optional on Windows.
    const bool debugGpu=getenv("TTPF_D3D_DEBUG")!=nullptr;
    if(debugGpu) {
        allow12=false;
        if(fast) { fast->Release(); fast=nullptr; }
        r=D3D11CreateDeviceAndSwapChain(nullptr,D3D_DRIVER_TYPE_HARDWARE,nullptr,D3D11_CREATE_DEVICE_DEBUG,
            fls,2,D3D11_SDK_VERSION,&sd,&g_swap,&g_dev,&fl,&g_ctx);
        if(FAILED(r)) OutputDebugStringA("D3D11 debug layer unavailable; falling back to normal device.\n");
    }
    if (fast && software) { fast->Release(); fast = nullptr; }
    std::string why; g_apiName = "Direct3D 11";
    if (allow12 && (fast || software) && dx12::Create(h, fast, &g_dev, &g_ctx, &g_swap, why)) { g_apiName = "Direct3D 12"; if (fast) fast->Release(); fast = nullptr; r = S_OK; }
    if (fast) { r = D3D11CreateDeviceAndSwapChain(fast, D3D_DRIVER_TYPE_UNKNOWN, nullptr, 0, fls, 2, D3D11_SDK_VERSION, &sd, &g_swap, &g_dev, &fl, &g_ctx); fast->Release(); }
    if (r != S_OK && !software) r = D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0, fls, 2, D3D11_SDK_VERSION, &sd, &g_swap, &g_dev, &fl, &g_ctx);
    if (r == DXGI_ERROR_UNSUPPORTED || (software && r != S_OK)) r = D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, 0, fls, 2, D3D11_SDK_VERSION, &sd, &g_swap, &g_dev, &fl, &g_ctx);
    if (r != S_OK) return false;
    IDXGIDevice* dd = nullptr; IDXGIAdapter* ad = nullptr;
    if (SUCCEEDED(g_dev->QueryInterface(IID_PPV_ARGS(&dd))) && SUCCEEDED(dd->GetAdapter(&ad))) {
        DXGI_ADAPTER_DESC desc; ad->GetDesc(&desc);
        char nm[256]; WideCharToMultiByte(CP_UTF8, 0, desc.Description, -1, nm, sizeof nm, nullptr, nullptr); g_gpuName = nm;
        if (dx12::On()) rt::Init(g_dev, desc.Description);
    }
    if (ad) ad->Release(); if (dd) dd->Release();
    CreateRT(); return true;
}
static void CleanupDevice() {
    collision_gpu::Shutdown();
    rt::Shutdown();
    CleanupRT();
    if (g_swap) g_swap->Release();
    if (g_ctx) g_ctx->Release(); if (g_dev) g_dev->Release();
    dx12::Shutdown();
}



// ============================================================ WIC (PNG kaydetme)
bool SavePNG(const std::wstring& path, int w, int h, const uint8_t* rgba) {
    IWICImagingFactory* f = nullptr; IWICStream* st = nullptr; IStream* mem=nullptr; IWICBitmapEncoder* enc = nullptr; IWICBitmapFrameEncode* fr = nullptr;
    bool ok = false;
    if (SUCCEEDED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&f))) &&
        SUCCEEDED(CreateStreamOnHGlobal(nullptr,TRUE,&mem)) && SUCCEEDED(f->CreateStream(&st)) && SUCCEEDED(st->InitializeFromIStream(mem)) &&
        SUCCEEDED(f->CreateEncoder(GUID_ContainerFormatPng, nullptr, &enc)) && SUCCEEDED(enc->Initialize(st, WICBitmapEncoderNoCache)) &&
        SUCCEEDED(enc->CreateNewFrame(&fr, nullptr)) && SUCCEEDED(fr->Initialize(nullptr)) && SUCCEEDED(fr->SetSize(w, h))) {
        WICPixelFormatGUID pf = GUID_WICPixelFormat32bppRGBA;
        if (SUCCEEDED(fr->SetPixelFormat(&pf))) {
            std::vector<uint8_t> conv;
            const uint8_t* data = rgba;
            if (!IsEqualGUID(pf, GUID_WICPixelFormat32bppRGBA)) { // genellikle BGRA'ya düşer
                conv.assign(rgba, rgba + (size_t)w * h * 4);
                for (size_t i = 0; i < conv.size(); i += 4) std::swap(conv[i], conv[i + 2]);
                data = conv.data();
            }
            ok = SUCCEEDED(fr->WritePixels(h, w * 4, w * h * 4, (BYTE*)data)) && SUCCEEDED(fr->Commit()) && SUCCEEDED(enc->Commit());
        }
    }
    if (fr) fr->Release(); if (enc) enc->Release(); if (st) st->Release(); if (f) f->Release();
    if(ok && mem) {
        try { STATSTG stat{}; HGLOBAL global=nullptr;
            if(FAILED(mem->Stat(&stat,STATFLAG_NONAME)) || FAILED(GetHGlobalFromStream(mem,&global))) throw std::runtime_error("PNG stream");
            void* data=GlobalLock(global); if(!data) throw std::runtime_error("PNG memory");
            try {safe_output::write(path,data,(size_t)stat.cbSize.QuadPart,true);} catch(...) {GlobalUnlock(global); throw;}
            GlobalUnlock(global);
        } catch(...) {ok=false;}
    }
    if(mem) mem->Release(); return ok;
}

// ============================================================ dosya diyalogları
static std::vector<std::wstring> OpenFilesDialog() {
    std::vector<std::wstring> out;
    std::vector<wchar_t> buf(65536, 0);
    OPENFILENAMEW o = {sizeof o}; o.hwndOwner = g_hwnd;
    o.lpstrFilter = L"TTPF texture packs (*.ttpf)\0*.ttpf\0All files\0*.*\0";
    o.lpstrFile = buf.data(); o.nMaxFile = (DWORD)buf.size();
    o.Flags = OFN_ALLOWMULTISELECT | OFN_EXPLORER | OFN_FILEMUSTEXIST | OFN_NOCHANGEDIR;
    o.lpstrTitle = L"Open .ttpf file";
    if (!GetOpenFileNameW(&o)) return out;
    std::wstring dir = buf.data();
    const wchar_t* p = buf.data() + dir.size() + 1;
    if (!*p) { out.push_back(dir); return out; }
    while (*p) { out.push_back(dir + L"\\" + p); p += wcslen(p) + 1; }
    return out;
}
std::wstring PickFolderDialog(const wchar_t* title) {
    std::wstring res; IFileOpenDialog* d = nullptr;
    if (SUCCEEDED(CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_ALL, IID_PPV_ARGS(&d)))) {
        DWORD fl; d->GetOptions(&fl); d->SetOptions(fl | FOS_PICKFOLDERS); d->SetTitle(title);
        if (SUCCEEDED(d->Show(g_hwnd))) { IShellItem* it; if (SUCCEEDED(d->GetResult(&it))) { PWSTR s; if (SUCCEEDED(it->GetDisplayName(SIGDN_FILESYSPATH, &s))) { res = s; CoTaskMemFree(s); } it->Release(); } }
        d->Release();
    }
    return res;
}
static std::wstring SavePngDialog(const std::wstring& def) {
    wchar_t buf[MAX_PATH]; wcsncpy_s(buf, def.c_str(), _TRUNCATE);
    OPENFILENAMEW o = {sizeof o}; o.hwndOwner = g_hwnd; o.lpstrFilter = L"PNG image (*.png)\0*.png\0"; o.lpstrFile = buf; o.nMaxFile = MAX_PATH;
    o.lpstrDefExt = L"png"; o.Flags = OFN_OVERWRITEPROMPT | OFN_NOCHANGEDIR; o.lpstrTitle = L"Save as PNG";
    return GetSaveFileNameW(&o) ? std::wstring(buf) : std::wstring();
}

// ============================================================ uygulama durumu
struct FileEntry {
    std::wstring path; std::string name; uint64_t size = 0;
    std::unique_ptr<Archive> archive; std::string error;
};
struct Thumb { GpuTex tex; int state = 0; std::string err; }; // 0 bekliyor, 1 hazır, 2 hata
struct ThumbResult { int gen; int tex; std::vector<uint8_t> rgba; int w = 0, h = 0; std::string err; };

enum Tab { TAB_PREVIEW, TAB_GRID, TAB_HEX, TAB_STRUCT };

struct App {
    std::vector<std::unique_ptr<FileEntry>> files;
    int cur = -1;
    std::vector<int> rows;
    char search[128] = "";
    int fCodec = 0, fSize = 0; bool fSupported = false;
    int sortCol = 0; bool sortAsc = true;
    bool rowsDirty = true;
    int sel = -1; bool scrollToSel = false;

    // önizleme
    Decoded img; bool hasImg = false; std::string err; GpuTex tex;
    int mipSel = 0, codecSel = 0, swzSel = 0; char customPat[64] = "";
    int sliceSel = 0, colorView = 0; bool cubeCross=false;
    float exposure = 0;
    std::vector<uint16_t> hdr;
    struct PreviewJob { Archive* ar=nullptr; int index=0, mip=0, generation=0; DecodeOptions options; bool cross=false; };
    std::mutex previewMutex; std::condition_variable previewCv;
    PreviewJob pendingPreview; bool previewQuit=false, previewReady=false, previewFit=false;
    int previewGeneration=0;
    Decoded previewResult; std::vector<uint16_t> previewHdr; std::string previewError;
    std::thread previewWorker;
    bool chans[4] = {true, true, true, true}; int bg = 0;
    float zoom = 1, panX = 0, panY = 0; int rot = 0; bool flip = false; bool fitNext = false;
    bool texDirty = false;

    int tab = TAB_PREVIEW, forceTab = -1;
    std::string status;

    // hex
    int hexSrc = -2; bool hexRaw = false; std::vector<uint8_t> hexData; uint64_t hexBase = 0; bool hexDirty = true; char hexGo[24] = ""; int hexJump = -1; std::string hexErr;

    // desen arama
    std::thread finder; std::atomic<bool> finding{false}, findCancel{false}, findDone{false};
    std::atomic<float> findProg{0}; std::mutex findMutex; std::string findPat, findErr; FindResult findRes; std::string findKey;

    // küçük resimler
    std::unordered_map<int, Thumb> thumbs; int gen = 0;
    std::mutex qMutex; std::condition_variable qCv; std::deque<std::pair<int, int>> queue; // (gen, tex)
    std::vector<ThumbResult> results; bool quit = false; std::thread worker; Archive* workerArchive = nullptr;

    std::wstring patternsFile;
    ImFont* mono = nullptr;
};
static App A;
static std::wstring inspectorGpuReport;
static std::vector<int> inspectorGpuIds;
static int inspectorGpuStep=0;
static UINT64 InspectorGpuMemory() {
    if(!g_dev) return 0;
    IDXGIDevice* d=nullptr; IDXGIAdapter* a=nullptr; IDXGIAdapter3* a3=nullptr;
    UINT64 usage=0;
    if(SUCCEEDED(g_dev->QueryInterface(IID_PPV_ARGS(&d)))) {
        if(SUCCEEDED(d->GetAdapter(&a)) && SUCCEEDED(a->QueryInterface(IID_PPV_ARGS(&a3)))) {
            DXGI_QUERY_VIDEO_MEMORY_INFO info{};
            if(SUCCEEDED(a3->QueryVideoMemoryInfo(0,DXGI_MEMORY_SEGMENT_GROUP_LOCAL,&info))) usage=info.CurrentUsage;
        }
    }
    if(a3) a3->Release(); if(a) a->Release(); if(d) d->Release(); return usage;
}
static std::wstring inspectorPath;
static int inspectorIndex=-1;
static std::string inspectorModel,inspectorShader,inspectorSlot;
static std::string activeModel,activeShader,activeSlot;
bool RequestTextureInspector(uint64_t hash,const std::string& model,const std::string& shader,const std::string& slot) {
    if(!atlas::Locate(hash,inspectorPath,inspectorIndex)) return false;
    inspectorModel=model; inspectorShader=shader; inspectorSlot=slot; return true;
}
#ifdef TTPF_HAVE_BCPACK
extern "C" int bcpack_bc6h_half(const uint8_t*,size_t,size_t,size_t,size_t,size_t,int,uint16_t*,size_t);
#endif
ImFont* MonoFont() { return A.mono; }

static Archive* CurArchive() { return (A.cur >= 0 && A.files[A.cur]->archive) ? A.files[A.cur]->archive.get() : nullptr; }

// ---- küçük resim işçisi ----
static void WorkerLoop() {
    for (;;) {
        std::pair<int, int> job; Archive* ar;
        {
            std::unique_lock<std::mutex> l(A.qMutex);
            A.qCv.wait(l, [] { return A.quit || !A.queue.empty(); });
            if (A.quit) return;
            job = A.queue.back(); A.queue.pop_back(); // en son istenen (görünen) önce
            ar = A.workerArchive;
        }
        ThumbResult r; r.gen = job.first; r.tex = job.second;
        try {
            if (!ar) throw std::runtime_error("no file");
            const Texture& t = ar->textures[job.second];
            if (!CodecSupported(t.guess)) throw std::runtime_error(CodecName(t.guess));
            Decoded d = ar->Thumbnail(t, 128);
            r.rgba = std::move(d.rgba); r.w = d.width; r.h = d.height;
        } catch (std::exception& e) { r.err = e.what(); }
        std::lock_guard<std::mutex> l(A.qMutex);
        A.results.push_back(std::move(r));
    }
}
static void ResetThumbs() {
    { std::lock_guard<std::mutex> l(A.previewMutex); ++A.previewGeneration; A.pendingPreview.ar=nullptr; A.previewReady=false;
      A.previewResult=Decoded(); std::vector<uint16_t>().swap(A.previewHdr); }
    A.img=Decoded(); std::vector<uint16_t>().swap(A.hdr);
    std::lock_guard<std::mutex> l(A.qMutex);
    A.gen++; A.queue.clear(); A.results.clear();
    for (auto& [k, t] : A.thumbs) t.tex.Release();
    A.thumbs.clear();
    A.workerArchive = CurArchive();
}
static void PumpThumbResults() {
    std::vector<ThumbResult> res;
    { std::lock_guard<std::mutex> l(A.qMutex); res.swap(A.results); }
    for (auto& r : res) {
        if (r.gen != A.gen) continue;
        Thumb& t = A.thumbs[r.tex];
        if (r.err.empty()) { t.tex.Upload(r.rgba.data(), r.w, r.h); t.state = 1; } else { t.state = 2; t.err = r.err; }
    }
}
static void RequestThumb(int tex) {
    if (A.thumbs.count(tex)) return;
    A.thumbs[tex].state = 0;
    std::lock_guard<std::mutex> l(A.qMutex);
    A.queue.emplace_back(A.gen, tex);
    A.qCv.notify_one();
}

// ---- dosya açma ----
static fs::path RecentFoldersFile() {
    const wchar_t* base=_wgetenv(L"LOCALAPPDATA");
    return (base?fs::path(base):fs::temp_directory_path())/L"LeonidaWalker"/L"recent-folders-v1.bin";
}
static std::vector<std::wstring>& RecentFolders() {
    static std::vector<std::wstring> paths=[] {
        std::vector<std::wstring> p;
        try {std::ifstream in(RecentFoldersFile(),std::ios::binary); if(in) recent_folders::Read(in,p);} catch(...) {}
        return p;
    }();
    return paths;
}
static void RememberFolder(const std::wstring& path) {
    recent_folders::Remember(RecentFolders(),path);
    try {
        auto file=RecentFoldersFile(); safe_output::directory(file.parent_path());
        std::ostringstream out(std::ios::binary|std::ios::out); recent_folders::Write(out,RecentFolders());
        if(out) safe_output::write(file,out.str(),true);
    } catch(...) {}
}
static void AddPaths(const std::vector<std::wstring>& paths) {
    std::vector<std::wstring> list;
    for (auto& p : paths) {
        std::error_code ec;
        if (fs::is_directory(p, ec)) {
            for (auto it = fs::recursive_directory_iterator(p, fs::directory_options::skip_permission_denied, ec); it != fs::recursive_directory_iterator(); it.increment(ec)) {
                if (ec) break;
                if (it->is_regular_file(ec) && _wcsicmp(it->path().extension().c_str(), L".ttpf") == 0) list.push_back(it->path().wstring());
            }
        } else list.push_back(p);
    }
    std::sort(list.begin(), list.end());
    int first = -1;
    for (auto& p : list) {
        bool dup = false;
        for (size_t i = 0; i < A.files.size(); i++) if (_wcsicmp(A.files[i]->path.c_str(), p.c_str()) == 0) { dup = true; if (first < 0) first = (int)i; }
        if (dup) continue;
        auto f = std::make_unique<FileEntry>();
        f->path = p; f->name = Utf8(fs::path(p).filename().wstring());
        try { f->archive = Archive::Open(p); f->size = f->archive->fileSize; } catch (std::exception& e) { f->error = e.what(); }
        A.files.push_back(std::move(f));
        if (first < 0) first = (int)A.files.size() - 1;
    }
    if (list.empty()) A.status = "No .ttpf files in the selection.";
    if (first >= 0) {
        A.cur = first; A.sel = -1; A.hasImg = false; A.err.clear(); A.tex.Release();
        A.rowsDirty = true; A.hexDirty = true; ResetThumbs();
    }
}

static void SelectFile(int i) {
    if (i == A.cur) return;
    activeModel.clear(); activeShader.clear(); activeSlot.clear();
    A.cur = i; A.sel = -1; A.hasImg = false; A.err.clear(); A.tex.Release(); A.rowsDirty = true; A.hexDirty = true;
    ResetThumbs();
}

// ---- filtre ----
static std::string Lower(std::string s) { for (auto& c : s) c = (char)tolower((unsigned char)c); return s; }
static void RebuildRows() {
    A.rows.clear();
    Archive* ar = CurArchive(); if (!ar) return;
    std::string q = Lower(A.search);
    std::vector<std::string> words; { size_t s = 0; while (s < q.size()) { size_t e = q.find(' ', s); if (e == std::string::npos) e = q.size(); if (e > s) words.push_back(q.substr(s, e - s)); s = e + 1; } }
    static const Codec codecs[] = {Codec::BC1, Codec::BC3, Codec::BC5, Codec::BC6H, Codec::BC7, Codec::BC4, Codec::Raw};
    for (auto& t : ar->textures) {
        if (A.fCodec && t.guess != codecs[A.fCodec - 1]) continue;
        if (A.fSupported && !t.supported) continue;
        int m = std::max(t.width, t.height);
        if (A.fSize == 1 && m < 2048) continue;
        if (A.fSize == 2 && m < 1024) continue;
        if (A.fSize == 3 && m < 512) continue;
        if (A.fSize == 4 && m >= 256) continue;
        if (!words.empty()) {
            std::string hay = Lower(std::to_string(t.index) + " " + std::to_string(t.width) + "x" + std::to_string(t.height) + " " + Hex(t.fmt, 3) + " " + CodecName(t.guess));
            bool ok = true; for (auto& w : words) if (hay.find(w) == std::string::npos) { ok = false; break; }
            if (!ok) continue;
        }
        A.rows.push_back(t.index);
    }
    auto key = [&](const Texture& t) -> int64_t {
        switch (A.sortCol) { case 1: return (int64_t)t.width * t.height; case 2: return t.fmt; case 3: return (int)t.guess; case 4: return (int64_t)t.chunks.size(); }
        return t.index;
    };
    std::stable_sort(A.rows.begin(), A.rows.end(), [&](int a, int b) {
        int64_t ka = key(ar->textures[a]), kb = key(ar->textures[b]);
        if (ka != kb) return A.sortAsc ? ka < kb : ka > kb;
        return a < b;
    });
    A.rowsDirty = false;
}

// Build display values without changing the decoded source or DDS blocks.
static void PreviewSample(size_t i,uint8_t* sample) {
    const uint8_t* s=&A.img.rgba[i*4]; memcpy(sample,s,4);
    if(A.hdr.size()==(size_t)A.img.width*A.img.height*3) {
        for(int c=0;c<3;c++) sample[c]=texture_inspector::HdrDisplay(texture_inspector::Half(A.hdr[i*3+c]),A.exposure);
        sample[3]=255;
    } else if(A.colorView==1) {
        for(int c=0;c<3;c++) sample[c]=texture_inspector::LinearDisplay(s[c]);
    } else if(A.colorView==2) {
        float x=s[0]/127.5f-1.f,y=s[1]/127.5f-1.f;
        sample[2]=(uint8_t)(127.5f*(1.f+sqrtf(std::max(0.f,1.f-x*x-y*y))));
    } else if(A.colorView==3) {
        for(int c=0;c<3;c++) sample[c]=texture_inspector::SrgbToLinear(s[c]);
    }
}
static void UploadDisplay() {
    A.texDirty = false;
    if (!A.hasImg) { A.tex.Release(); return; }
    const auto& src = A.img.rgba; size_t n = (size_t)A.img.width * A.img.height;
    std::vector<uint8_t> out(n * 4);
    int on = A.chans[0] + A.chans[1] + A.chans[2] + A.chans[3];
    int only = -1; if (on == 1) for (int c = 0; c < 4; c++) if (A.chans[c]) only = c;
    for (size_t i = 0; i < n; i++) {
        uint8_t sample[4]; PreviewSample(i,sample); const uint8_t* s=sample; uint8_t* d=&out[i*4];
        if (only >= 0) { d[0] = d[1] = d[2] = s[only]; d[3] = 255; continue; }
        d[0] = A.chans[0] ? s[0] : 0; d[1] = A.chans[1] ? s[1] : 0; d[2] = A.chans[2] ? s[2] : 0; d[3] = A.chans[3] ? s[3] : 255;
    }
    A.tex.Upload(out.data(), A.img.width, A.img.height);
}
static void PreviewLoop() {
    for (;;) {
        App::PreviewJob job;
        { std::unique_lock<std::mutex> l(A.previewMutex);
          A.previewCv.wait(l,[]{ return A.previewQuit || A.pendingPreview.ar; });
          if(A.previewQuit) return;
          job=std::move(A.pendingPreview); A.pendingPreview.ar=nullptr; }
        Decoded d; std::vector<uint16_t> hdr; std::string error;
        try {
            const auto& texture=job.ar->textures.at(job.index);
            d=job.ar->DecodeMip(texture,job.mip,job.options);
#ifdef TTPF_HAVE_BCPACK
            if(d.codec==Codec::BC6H) {
                hdr.resize((size_t)d.width*d.height*3);
                size_t bw=(d.width+3)/4,bh=(d.height+3)/4;
                if(bcpack_bc6h_half(d.blocks.data(),d.blocks.size(),bw,bh,d.width,d.height,
                    job.ar->textures[job.index].dxgi==96,hdr.data(),hdr.size())!=0) hdr.clear();
            }
#endif
            if(job.cross) {
                const int w=d.width,h=d.height;
                if((uint64_t)w*h*12>16ull*1024*1024) throw std::runtime_error("Cube cross exceeds preview limit");
                std::vector<uint8_t> cross((size_t)w*h*12*4);
                std::vector<uint16_t> crossHdr;
                if(!hdr.empty()) crossHdr.resize((size_t)w*h*12*3);
                const int xy[6][2]={{2,1},{0,1},{1,0},{1,2},{1,1},{3,1}};
                for(int face=0;face<6;face++) {
                    job.options.slice=face;
                    auto f=job.ar->DecodeMip(texture,job.mip,job.options);
                    if(f.width!=w||f.height!=h) throw std::runtime_error("Invalid cube face size");
                    std::vector<uint16_t> faceHdr;
#ifdef TTPF_HAVE_BCPACK
                    if(!crossHdr.empty()) {
                        faceHdr.resize((size_t)w*h*3);
                        if(bcpack_bc6h_half(f.blocks.data(),f.blocks.size(),(w+3)/4,(h+3)/4,w,h,
                            texture.dxgi==96,faceHdr.data(),faceHdr.size())!=0) throw std::runtime_error("HDR face decode failed");
                    }
#endif
                    for(int y=0;y<h;y++) {
                        size_t dst=((size_t)(xy[face][1]*h+y)*w*4+xy[face][0]*w);
                        memcpy(cross.data()+dst*4,f.rgba.data()+(size_t)y*w*4,(size_t)w*4);
                        if(!faceHdr.empty()) memcpy(crossHdr.data()+dst*3,faceHdr.data()+(size_t)y*w*3,(size_t)w*3*sizeof(uint16_t));
                    }
                }
                d.width=w*4; d.height=h*3; d.rgba=std::move(cross); hdr=std::move(crossHdr);
            }
        } catch(const std::exception& e) { error=e.what(); }
        { std::lock_guard<std::mutex> l(A.previewMutex);
          if(job.generation==A.previewGeneration) {
              A.previewResult=std::move(d); A.previewHdr=std::move(hdr);
              A.previewError=std::move(error); A.previewReady=true;
          } }
    }
}
static void PumpPreview() {
    Decoded d; std::vector<uint16_t> hdr; std::string error; bool fit;
    { std::lock_guard<std::mutex> l(A.previewMutex);
      if(!A.previewReady) return;
      d=std::move(A.previewResult); hdr=std::move(A.previewHdr);
      error=std::move(A.previewError); fit=A.previewFit; A.previewReady=false; }
    A.img=std::move(d); A.hdr=std::move(hdr); A.err=std::move(error);
    A.hasImg=A.err.empty() && !A.img.rgba.empty();
    if(A.hasImg) { strncpy_s(A.customPat,A.img.pattern.c_str(),_TRUNCATE); A.texDirty=true; }
    if(fit) A.fitNext=true;
}
static void DecodeCurrent(bool fit) {
    Archive* ar = CurArchive();
    if (!ar || A.sel < 0) return;
    const Texture& t = ar->textures[A.sel];
    DecodeOptions o;
    static const Codec codecs[] = {Codec::BC1, Codec::BC3, Codec::BC4, Codec::BC5, Codec::BC7};
    if (A.codecSel > 0) { o.codecOverride = true; o.codec = codecs[A.codecSel - 1]; }
    o.swizzle = A.swzSel; o.pattern = A.customPat; o.slice=A.sliceSel; o.normalZ=false;
    { std::lock_guard<std::mutex> l(A.previewMutex);
      ++A.previewGeneration; A.pendingPreview.ar=nullptr; A.previewReady=false;
      A.previewResult=Decoded(); std::vector<uint16_t>().swap(A.previewHdr); }
    A.img=Decoded(); A.hasImg=false; std::vector<uint16_t>().swap(A.hdr); A.err.clear(); A.tex.Release();
    try {
        A.img.mips=ar->MipLayout(t,o.codecOverride?o.codec:ar->ResolveCodec(t));
        std::lock_guard<std::mutex> l(A.previewMutex);
        A.pendingPreview={ar,A.sel,A.mipSel,A.previewGeneration,std::move(o),A.cubeCross && t.bTop>8 && t.bTop<16 && t.arraySize==6};
        A.previewReady=false; A.previewFit=fit; A.previewCv.notify_one();
    } catch (std::exception& e) {
        A.hasImg = false; A.err = e.what(); A.img.rgba.clear();
    }
}
static void SelectTex(int idx) {
    activeModel.clear(); activeShader.clear(); activeSlot.clear();
    A.sel = idx; A.mipSel = 0; A.sliceSel=0; A.cubeCross=false; A.codecSel = 0; A.hexSrc = -2; A.hexDirty = true; A.img = Decoded(); A.scrollToSel = true;
    DecodeCurrent(true);
}
static void InspectorGpuSmoke() {
    if(inspectorGpuReport.empty()) return;
    auto* ar=CurArchive();
    if(!ar) { PostQuitMessage(1); return; }
    static DWORD started=GetTickCount();
    static UINT64 peak=0;
    static bool released=true;
    if(GetTickCount()-started>90000) {
        std::ofstream{fs::path(inspectorGpuReport)}<<"FAIL timeout\n";
        PostQuitMessage(1); return;
    }
    if(inspectorGpuIds.empty()) {
        for(auto& t:ar->textures) if(t.supported && t.arraySize==1 && t.width>=512 && t.height>=512 && t.width<=2048 && t.height<=2048)
            inspectorGpuIds.push_back(t.index);
        std::stable_sort(inspectorGpuIds.begin(),inspectorGpuIds.end(),[&](int a,int b) {
            return (int64_t)ar->textures[a].width*ar->textures[a].height >
                   (int64_t)ar->textures[b].width*ar->textures[b].height;
        });
        if(inspectorGpuIds.size()>3) inspectorGpuIds.resize(3);
        if(inspectorGpuIds.size()<2) {
            std::ofstream{fs::path(inspectorGpuReport)}<<"FAIL insufficient textures\n";
            PostQuitMessage(1); return;
        }
        SelectTex(inspectorGpuIds[0]); return;
    }
    if(!A.hasImg || !A.tex.srv) return;
    peak=std::max(peak,InspectorGpuMemory());
    if(++inspectorGpuStep<9) {
        SelectTex(inspectorGpuIds[inspectorGpuStep%inspectorGpuIds.size()]);
        released &= A.tex.srv==nullptr && A.img.rgba.empty();
        return;
    }
    A.tex.Release(); A.hasImg=false; ResetThumbs(); g_ctx->Flush();
    released &= A.tex.srv==nullptr && A.img.rgba.capacity()==0;
    std::ofstream out{fs::path(inspectorGpuReport)};
    out<<"gpu_resource_release="<<(released?"PASS":"FAIL")<<" switches="<<inspectorGpuStep-1
       <<" peak_process_local_bytes="<<peak<<" after_release_bytes="<<InspectorGpuMemory();
    for(int id:inspectorGpuIds) out<<" texture="<<ar->textures[id].width<<"x"<<ar->textures[id].height;
    out<<"\n";
    inspectorGpuReport.clear(); PostQuitMessage(released?0:1);
}

// Ekranda görünen (döndürülmüş/çevrilmiş, kanal maskeli) görüntüyü üretir
static std::vector<uint8_t> DisplayedRGBA(int& W, int& H) {
    int w = A.img.width, h = A.img.height; bool r90 = A.rot % 2 == 1;
    W = r90 ? h : w; H = r90 ? w : h;
    std::vector<uint8_t> out((size_t)W * H * 4);
    int on = A.chans[0] + A.chans[1] + A.chans[2] + A.chans[3], only = -1;
    if (on == 1) for (int c = 0; c < 4; c++) if (A.chans[c]) only = c;
    for (int v = 0; v < H; v++) for (int u0 = 0; u0 < W; u0++) {
        int u = A.flip ? W - 1 - u0 : u0, x, y;
        switch (A.rot) { case 1: x = v; y = h - 1 - u; break; case 2: x = w - 1 - u; y = h - 1 - v; break; case 3: x = w - 1 - v; y = u; break; default: x = u; y = v; }
        uint8_t sample[4]; PreviewSample((size_t)y*w+x,sample);
        const uint8_t* s=sample; uint8_t* d = &out[((size_t)v * W + u0) * 4];
        if (only >= 0) { d[0] = d[1] = d[2] = s[only]; d[3] = 255; }
        else { d[0] = A.chans[0] ? s[0] : 0; d[1] = A.chans[1] ? s[1] : 0; d[2] = A.chans[2] ? s[2] : 0; d[3] = A.chans[3] ? s[3] : 255; }
    }
    return out;
}
static void ExportPNG() {
    Archive* ar = CurArchive(); if (!ar || !A.hasImg) return;
    int W, H; auto px = DisplayedRGBA(W, H);
    std::wstring stem = fs::path(A.files[A.cur]->path).stem().wstring();
    wchar_t def[260]; swprintf_s(def, L"%s_%d_%dx%d_%S.png", stem.c_str(), A.sel, W, H, CodecName(A.img.codec));
    std::wstring p = SavePngDialog(def);
    if (p.empty()) return;
    A.status = SavePNG(p, W, H, px.data()) ? "Saved: " + Utf8(p) : "Could not save PNG.";
}
static std::vector<uint8_t> BuildDDS(Archive* ar,const Texture& t) {
    if(t.width<=0 || t.height<=0 || t.mipCount<=0 || t.arraySize<=0)
        throw std::runtime_error("Invalid DDS dimensions");
    const bool cube=t.bTop>8 && t.bTop<16 && t.arraySize==6;
    const bool compressed=t.guess!=Codec::Raw;
    int bytes=compressed?BlockBytes(t.guess):RawBytes(t.dxgi);
    if(bytes<=0 || !t.supported) throw std::runtime_error("Unsupported texture");
        auto layout=texture_inspector::DdsLayout(t.width,t.height,t.mipCount,t.arraySize,bytes,compressed);
        uint64_t row=layout[0].rowBytes, top=layout[0].bytes;
        if(top>UINT32_MAX || row>UINT32_MAX) throw std::runtime_error("DDS size overflow");
        auto data=texture_inspector::DdsHeader(t.width,t.height,t.mipCount,t.arraySize,t.dxgi,
            (uint32_t)top,cube,compressed,(uint32_t)row);
        uint64_t total=data.size();
        for(const auto& mip:layout) total+=mip.bytes*(uint64_t)t.arraySize;
        data.reserve((size_t)total);
        DecodeOptions opt; opt.blocksOnly=true;
        for(int slice=0;slice<t.arraySize;slice++) for(int mip=0;mip<t.mipCount;mip++) {
            opt.slice=slice; auto d=ar->DecodeMip(t,mip,opt);
            const auto& mipLayout=layout[mip];
            uint64_t expected=mipLayout.bytes;
            if(d.width!=(int)mipLayout.width || d.height!=(int)mipLayout.height || d.blocks.size()!=expected)
                throw std::runtime_error("DDS subresource size invalid or export exceeds 1 GiB");
            data.insert(data.end(),d.blocks.begin(),d.blocks.end());
        }
        return data;
}
static void ExportDDS() {
    Archive* ar=CurArchive(); if(!ar || A.sel<0) return;
    const Texture& t=ar->textures[A.sel];
    try {
        auto data=BuildDDS(ar,t);
        wchar_t buf[MAX_PATH]; swprintf_s(buf,L"texture_%d.dds",t.index);
        OPENFILENAMEW dlg={sizeof dlg}; dlg.hwndOwner=g_hwnd; dlg.lpstrFilter=L"DX10 DDS (*.dds)\0*.dds\0";
        dlg.lpstrFile=buf; dlg.nMaxFile=MAX_PATH; dlg.lpstrDefExt=L"dds";
        dlg.Flags=OFN_OVERWRITEPROMPT|OFN_NOCHANGEDIR; dlg.lpstrTitle=L"Export native texture blocks";
        if(!GetSaveFileNameW(&dlg)) return;
        safe_output::write(fs::path(buf),data.data(),data.size(),true);
        A.status="Saved DDS: "+Utf8(buf);
    } catch(const std::exception& e) { A.status=std::string("DDS: ")+e.what(); }
}

// ---- desen arama ----
static void StartFind() {
    if (A.finding || !A.hasImg) return;
    if (A.finder.joinable()) A.finder.join();
    Archive* ar = CurArchive();
    A.findKey = LearnKey(ar->textures[A.sel], A.img.bb, A.img.bw, A.img.bh);
    A.finding = true; A.findCancel = false; A.findDone = false; A.findProg = 0; A.findErr.clear();
    auto raw = A.img.raw; Codec c = A.img.codec; int w = A.img.pw, h = A.img.ph; std::string cur = A.img.pattern;
    A.finder = std::thread([raw, c, w, h, cur] {
        try {
            A.findRes = FindPattern(raw, c, w, h, {cur}, [](float p, const std::string& pat) {
                A.findProg = p; std::lock_guard<std::mutex> l(A.findMutex); A.findPat = pat; }, A.findCancel);
        } catch (std::exception& e) { std::lock_guard<std::mutex> l(A.findMutex); A.findErr = e.what(); }
        A.findDone = true;
    });
}
static void PollFind() {
    if (!A.finding || !A.findDone) return;
    A.finder.join(); A.finding = false;
    if (A.findErr.empty()) {
        LearnSet(A.findKey, A.findRes.pattern); LearnSave(A.patternsFile);
        A.swzSel = 0; DecodeCurrent(false);
        A.status = "Found pattern: " + A.findRes.pattern + " (saved for textures of the same size and tile mode)";
    } else A.status = A.findErr;
}

// ============================================================ arayüz parçaları
static const ImVec4 C_DIM(0.55f, 0.58f, 0.63f, 1), C_OK(0.30f, 0.76f, 0.54f, 1), C_BAD(0.90f, 0.39f, 0.42f, 1), C_ACC(0.31f, 0.63f, 1.0f, 1), C_WARN(0.88f, 0.70f, 0.32f, 1);

static void SectionTitle(const char* s) { ImGui::PushStyleColor(ImGuiCol_Text, C_DIM); ImGui::SeparatorText(s); ImGui::PopStyleColor(); }
static void KV(const char* k, const char* fmt, ...) {
    ImGui::TableNextRow(); ImGui::TableNextColumn(); ImGui::TextColored(C_DIM, "%s", k); ImGui::TableNextColumn();
    va_list a; va_start(a, fmt); ImGui::TextWrappedV(fmt, a); va_end(a);
}
static void PushMono() { if (A.mono) ImGui::PushFont(A.mono, ImGui::GetStyle().FontSizeBase - 2.5f); }
static void PopMono() { if (A.mono) ImGui::PopFont(); }
static void Mono(const char* fmt, ...) {
    PushMono();
    va_list a; va_start(a, fmt); ImGui::TextV(fmt, a); va_end(a);
    PopMono();
}
static void CenterMessage(ImDrawList* dl, ImVec2 p0, ImVec2 sz, const std::string& msg, ImU32 col) {
    float wrap = std::min(560.0f, sz.x - 40);
    ImVec2 ts = ImGui::CalcTextSize(msg.c_str(), nullptr, false, wrap);
    ImVec2 c(p0.x + (sz.x - ts.x) / 2, p0.y + (sz.y - ts.y) / 2);
    dl->AddRectFilled(ImVec2(c.x - 16, c.y - 12), ImVec2(c.x + ts.x + 16, c.y + ts.y + 12), IM_COL32(0, 0, 0, 170), 8);
    dl->AddText(ImGui::GetFont(), ImGui::GetFontSize(), c, col, msg.c_str(), nullptr, wrap);
}

// ---- sol panel ----
static void DrawLeft() {
    SectionTitle("FILES");
    float fh = std::min(140.0f, std::max(1, (int)A.files.size()) * ImGui::GetTextLineHeightWithSpacing() + 8);
    ImGui::BeginChild("files", ImVec2(0, fh));
    if (A.files.empty()) ImGui::TextColored(C_DIM, "No file opened yet.");
    for (int i = 0; i < (int)A.files.size(); i++) {
        auto& f = *A.files[i];
        ImGui::PushID(i);
        float right = ImGui::GetCursorPosX() + ImGui::GetContentRegionAvail().x;
        if (ImGui::Selectable(f.name.c_str(), i == A.cur, ImGuiSelectableFlags_AllowOverlap)) SelectFile(i);
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s%s%s", Utf8(f.path).c_str(), f.error.empty() ? "" : "\nError: ", f.error.c_str());
        if (!f.error.empty()) { const char* s = "error"; ImGui::SameLine(right - ImGui::CalcTextSize(s).x); ImGui::TextColored(C_BAD, "%s", s); }
        else if (f.archive) { char b[32]; snprintf(b, sizeof b, "%u textures", (unsigned)f.archive->textures.size()); ImGui::SameLine(right - ImGui::CalcTextSize(b).x); ImGui::TextColored(C_DIM, "%s", b); }
        ImGui::PopID();
    }
    ImGui::EndChild();

    SectionTitle("TEXTURES");
    ImGui::SetNextItemWidth(-1);
    if (ImGui::InputTextWithHint("##s", "Search: index, 1024x512, 0x23B, BC7...", A.search, sizeof A.search)) A.rowsDirty = true;
    float half = (ImGui::GetContentRegionAvail().x - ImGui::GetStyle().ItemSpacing.x) / 2;
    ImGui::SetNextItemWidth(half);
    if (ImGui::Combo("##c", &A.fCodec, "All formats\0BC1\0BC3\0BC5\0BC6H\0BC7\0BC4\0Uncompressed\0")) A.rowsDirty = true;
    ImGui::SameLine(); ImGui::SetNextItemWidth(half);
    if (ImGui::Combo("##z", &A.fSize, "All sizes\0>= 2048\0>= 1024\0>= 512\0< 256\0")) A.rowsDirty = true;
    if (ImGui::Checkbox("Decodable only", &A.fSupported)) A.rowsDirty = true;
    if (A.rowsDirty) RebuildRows();

    Archive* ar = CurArchive();
    ImGuiTableFlags tf = ImGuiTableFlags_ScrollY | ImGuiTableFlags_RowBg | ImGuiTableFlags_Sortable | ImGuiTableFlags_BordersInnerV | ImGuiTableFlags_SizingFixedFit;
    if (ImGui::BeginTable("tex", 5, tf, ImVec2(0, 0))) {
        ImGui::TableSetupScrollFreeze(0, 1);
        ImGui::TableSetupColumn("#", ImGuiTableColumnFlags_DefaultSort, 48);
        ImGui::TableSetupColumn("Size", ImGuiTableColumnFlags_WidthStretch);
        ImGui::TableSetupColumn("Code", 0, 46);
        ImGui::TableSetupColumn("Type", 0, 40);
        ImGui::TableSetupColumn("Ch", 0, 22);
        ImGui::TableHeadersRow();
        if (ImGuiTableSortSpecs* ss = ImGui::TableGetSortSpecs()) if (ss->SpecsDirty && ss->SpecsCount) {
            A.sortCol = ss->Specs[0].ColumnIndex; A.sortAsc = ss->Specs[0].SortDirection == ImGuiSortDirection_Ascending;
            ss->SpecsDirty = false; RebuildRows();
        }
        // klavye ile gezinme
        int selRow = -1;
        for (int i = 0; i < (int)A.rows.size(); i++) if (A.rows[i] == A.sel) { selRow = i; break; }
        if (ar && ImGui::IsWindowFocused(ImGuiFocusedFlags_ChildWindows) && !ImGui::GetIO().WantTextInput && !A.rows.empty()) {
            int d = ImGui::IsKeyPressed(ImGuiKey_DownArrow) ? 1 : ImGui::IsKeyPressed(ImGuiKey_UpArrow) ? -1 : ImGui::IsKeyPressed(ImGuiKey_PageDown) ? 20 : ImGui::IsKeyPressed(ImGuiKey_PageUp) ? -20 : 0;
            if (d) { int n = std::clamp(selRow < 0 ? 0 : selRow + d, 0, (int)A.rows.size() - 1); SelectTex(A.rows[n]); selRow = n; }
        }
        if (ar) {
            if (A.scrollToSel && selRow >= 0) {
                float rh = ImGui::GetTextLineHeightWithSpacing();
                float y = selRow * rh, top = ImGui::GetScrollY(), hh = ImGui::GetWindowHeight() - rh * 2;
                if (y < top) ImGui::SetScrollY(y); else if (y > top + hh) ImGui::SetScrollY(y - hh);
                A.scrollToSel = false;
            }
            PushMono();
            ImGuiListClipper clip; clip.Begin((int)A.rows.size());
            while (clip.Step()) for (int r = clip.DisplayStart; r < clip.DisplayEnd; r++) {
                const Texture& t = ar->textures[A.rows[r]];
                ImGui::TableNextRow(); ImGui::TableNextColumn();
                char id[32]; snprintf(id, sizeof id, "%d##r", t.index);
                if (ImGui::Selectable(id, t.index == A.sel, ImGuiSelectableFlags_SpanAllColumns)) { SelectTex(t.index); A.scrollToSel = false; }
                ImGui::TableNextColumn(); ImGui::Text("%dx%d", t.width, t.height);
                ImGui::TableNextColumn(); ImGui::Text("%03X", t.fmt);
                ImGui::TableNextColumn(); if (t.supported) ImGui::TextUnformatted(CodecName(t.guess)); else ImGui::TextColored(C_BAD, "%s", CodecName(t.guess));
                ImGui::TableNextColumn(); ImGui::Text("%d", (int)t.chunks.size());
            }
            PopMono();
        }
        ImGui::EndTable();
    }
}

// ---- önizleme ----
static void DrawPreview() {
    Archive* ar = CurArchive();
    bool have = ar && A.sel >= 0;
    ImGui::BeginDisabled(!have);
    // satır 1
    ImGui::AlignTextToFramePadding(); ImGui::TextColored(C_DIM, "Mip"); ImGui::SameLine();
    ImGui::SetNextItemWidth(150);
    char prev[64] = "-";
    if (have && A.mipSel < (int)A.img.mips.size()) snprintf(prev, sizeof prev, "%d: %dx%d", A.mipSel, A.img.mips[A.mipSel].w, A.img.mips[A.mipSel].h);
    if (ImGui::BeginCombo("##mip", prev)) {
        const auto mips=A.img.mips;
        for (auto& m : mips) {
            char b[64]; snprintf(b, sizeof b, "%d: %dx%d%s", m.level, m.w, m.h, m.packed ? "  (tail)" : "");
            ImGui::BeginDisabled(m.chunk < 0);
            if (ImGui::Selectable(b, m.level == A.mipSel)) { A.mipSel = m.level; DecodeCurrent(true); }
            ImGui::EndDisabled();
        }
        ImGui::EndCombo();
    }
    if(have && ar->textures[A.sel].arraySize>1) {
        const auto& t=ar->textures[A.sel];
        ImGui::SameLine(); ImGui::SetNextItemWidth(115);
        if(t.bTop>8 && t.bTop<16 && t.arraySize==6) {
            const char* faces[]={"+X","-X","+Y","-Y","+Z","-Z"};
            if(ImGui::Checkbox("Cube cross",&A.cubeCross)) DecodeCurrent(true);
            ImGui::SameLine(); ImGui::BeginDisabled(A.cubeCross); ImGui::SetNextItemWidth(90);
            if(ImGui::Combo("Face",&A.sliceSel,faces,6)) DecodeCurrent(true);
            ImGui::EndDisabled();
        } else if(ImGui::SliderInt("Slice",&A.sliceSel,0,t.arraySize-1)) DecodeCurrent(true);
    }
    ImGui::TextColored(C_DIM, "Decoder"); ImGui::SameLine(); ImGui::SetNextItemWidth(105);
    if (ImGui::Combo("##codec", &A.codecSel, "Auto\0BC1\0BC3\0BC4\0BC5\0BC7\0")) DecodeCurrent(false);
    ImGui::SameLine(); ImGui::TextColored(C_DIM, "Swizzle"); ImGui::SameLine(); ImGui::SetNextItemWidth(120);
    if (ImGui::Combo("##swz", &A.swzSel, "Auto\0None (linear)\0Custom pattern\0")) DecodeCurrent(false);
    if (A.swzSel == 2) {
        ImGui::SameLine(); ImGui::SetNextItemWidth(200);
        PushMono();
        if (ImGui::InputText("##pat", A.customPat, sizeof A.customPat, ImGuiInputTextFlags_EnterReturnsTrue | ImGuiInputTextFlags_CharsNoBlank)) DecodeCurrent(false);
        PopMono();
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("Block index bits, lowest first: x or y. Press Enter to apply.");
    }
    ImGui::SameLine();
    ImGui::BeginDisabled(!A.hasImg && !A.finding);
    if (A.finding) { if (ImGui::Button("Stop")) A.findCancel = true; }
    else if (ImGui::Button("Find pattern")) StartFind();
    ImGui::EndDisabled();
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("Tries to find the block order by looking at the image.\nThe pattern found is saved for textures of the same size and tile mode.");

    // satır 2
    if(ImGui::SmallButton("RGBA")) { for(bool& c:A.chans) c=true; A.texDirty=true; }
    ImGui::SameLine(); if(ImGui::SmallButton("RGB")) { A.chans[0]=A.chans[1]=A.chans[2]=true; A.chans[3]=false; A.texDirty=true; }
    ImGui::SameLine();
    const char* cn[4] = {"R", "G", "B", "A"};
    const ImVec4 cc[4] = {ImVec4(1, .48f, .48f, 1), ImVec4(.48f, 1, .61f, 1), ImVec4(.48f, .72f, 1, 1), ImVec4(1, 1, 1, 1)};
    for (int c = 0; c < 4; c++) {
        if (c) ImGui::SameLine(0, 3);
        ImGui::PushStyleColor(ImGuiCol_Text, A.chans[c] ? cc[c] : C_DIM);
        ImGui::PushStyleColor(ImGuiCol_Button, A.chans[c] ? ImVec4(.15f, .25f, .37f, 1) : ImGui::GetStyle().Colors[ImGuiCol_Button]);
        if (ImGui::Button(cn[c], ImVec2(28, 0))) {
            if (ImGui::GetIO().KeyShift || ImGui::GetIO().KeyCtrl) for (int k = 0; k < 4; k++) A.chans[k] = k == c;
            else A.chans[c] = !A.chans[c];
            A.texDirty = true;
        }
        ImGui::PopStyleColor(2);
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("Click: toggle channel\nShift+click: show only this channel as grayscale");
    }
    ImGui::SameLine(); ImGui::SetNextItemWidth(85); ImGui::Combo("##bg", &A.bg, "Checker\0Black\0Gray\0White\0");
    ImGui::SameLine(); ImGui::SetNextItemWidth(125);
    if(ImGui::Combo("##colorview",&A.colorView,"Stored values\0Linear to sRGB\0Normal XY\0sRGB to linear\0")) A.texDirty=true;
    if(!A.hdr.empty()) {
        ImGui::SetNextItemWidth(160);
        if(ImGui::SliderFloat("HDR exposure",&A.exposure,-12,12,"%.1f EV")) A.texDirty=true;
    }
    ImGui::NewLine();
    bool zoomOut = ImGui::Button("-"); ImGui::SameLine(0, 3);
    ImGui::AlignTextToFramePadding(); ImGui::Text("%4d%%", (int)std::lround(A.zoom * 100)); ImGui::SameLine(0, 3);
    bool zoomIn = ImGui::Button("+"); ImGui::SameLine();
    if (ImGui::Button("Fit")) A.fitNext = true; ImGui::SameLine();
    bool one = ImGui::Button("1:1"); ImGui::SameLine();
    if (ImGui::Button("Rotate")) { A.rot = (A.rot + 1) % 4; A.fitNext = true; } ImGui::SameLine();
    if (ImGui::Button(A.flip ? "Flip *" : "Flip")) A.flip = !A.flip; ImGui::SameLine(0, 14);
    ImGui::BeginDisabled(!A.hasImg); if (ImGui::Button("Save PNG")) ExportPNG();
    ImGui::SameLine(); if(ImGui::Button("Save DDS")) ExportDDS(); ImGui::EndDisabled();
    ImGui::EndDisabled();
    if (A.texDirty) UploadDisplay();

    // ilerleme çubuğu
    if (A.finding) { ImGui::ProgressBar(A.findProg, ImVec2(-1, 3), ""); } else ImGui::Dummy(ImVec2(0, 3));

    // görüntü alanı
    ImVec2 p0 = ImGui::GetCursorScreenPos(), sz = ImGui::GetContentRegionAvail();
    if (sz.x < 10 || sz.y < 10) return;
    ImGui::InvisibleButton("##vp", sz, ImGuiButtonFlags_MouseButtonLeft | ImGuiButtonFlags_MouseButtonMiddle);
    bool hovered = ImGui::IsItemHovered();
    ImDrawList* dl = ImGui::GetWindowDrawList();
    dl->PushClipRect(p0, ImVec2(p0.x + sz.x, p0.y + sz.y), true);
    // arka plan
    if (A.bg == 0) {
        dl->AddRectFilled(p0, ImVec2(p0.x + sz.x, p0.y + sz.y), IM_COL32(31, 34, 39, 255));
        const float s = 10;
        for (float y = 0; y < sz.y; y += s) for (float x = (fmodf(y / s, 2) < 1 ? 0 : s); x < sz.x; x += 2 * s)
            dl->AddRectFilled(ImVec2(p0.x + x, p0.y + y), ImVec2(p0.x + x + s, p0.y + y + s), IM_COL32(42, 45, 51, 255));
    } else {
        ImU32 c = A.bg == 1 ? IM_COL32(0, 0, 0, 255) : A.bg == 2 ? IM_COL32(128, 128, 128, 255) : IM_COL32(255, 255, 255, 255);
        dl->AddRectFilled(p0, ImVec2(p0.x + sz.x, p0.y + sz.y), c);
    }
    bool r90 = A.rot % 2 == 1;
    float dw = (float)(r90 ? A.img.height : A.img.width), dh = (float)(r90 ? A.img.width : A.img.height);
    if (A.hasImg && A.tex.srv) {
        if (A.fitNext) {
            A.zoom = std::min(64.0f, std::min((sz.x - 20) / dw, (sz.y - 20) / dh));
            if (A.zoom <= 0) A.zoom = 1;
            A.panX = (sz.x - dw * A.zoom) / 2; A.panY = (sz.y - dh * A.zoom) / 2; A.fitNext = false;
        }
        auto zoomAt = [&](float f, float cx, float cy) {
            float nz = std::clamp(A.zoom * f, 0.05f, 64.0f);
            A.panX = cx - (cx - A.panX) * nz / A.zoom; A.panY = cy - (cy - A.panY) * nz / A.zoom; A.zoom = nz;
        };
        if (zoomIn) zoomAt(1.25f, sz.x / 2, sz.y / 2);
        if (zoomOut) zoomAt(0.8f, sz.x / 2, sz.y / 2);
        if (one) { A.zoom = 1; A.panX = (sz.x - dw) / 2; A.panY = (sz.y - dh) / 2; }
        ImVec2 m = ImGui::GetIO().MousePos;
        if (hovered && ImGui::GetIO().MouseWheel != 0) zoomAt(ImGui::GetIO().MouseWheel > 0 ? 1.15f : 1 / 1.15f, m.x - p0.x, m.y - p0.y);
        if (ImGui::IsItemActive() && (ImGui::IsMouseDragging(ImGuiMouseButton_Left, 0) || ImGui::IsMouseDragging(ImGuiMouseButton_Middle, 0))) {
            A.panX += ImGui::GetIO().MouseDelta.x; A.panY += ImGui::GetIO().MouseDelta.y;
        }
        if (hovered && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) A.fitNext = true;

        ImVec2 a(p0.x + A.panX, p0.y + A.panY), b(a.x + dw * A.zoom, a.y + dh * A.zoom);
        ImVec2 corners[4] = {a, ImVec2(b.x, a.y), b, ImVec2(a.x, b.y)};
        ImVec2 base[4] = {ImVec2(0, 0), ImVec2(1, 0), ImVec2(1, 1), ImVec2(0, 1)};
        ImVec2 uv[4];
        for (int i = 0; i < 4; i++) uv[i] = base[((i - A.rot) % 4 + 4) % 4];
        if (A.flip) { std::swap(uv[0], uv[1]); std::swap(uv[2], uv[3]); }
        // küçültürken yumuşak, büyütürken keskin örnekleme
        static ID3D11SamplerState* pointSampler = nullptr;
        if (!pointSampler) {
            D3D11_SAMPLER_DESC sd = {}; sd.Filter = D3D11_FILTER_MIN_MAG_MIP_POINT;
            sd.AddressU = sd.AddressV = sd.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP; sd.ComparisonFunc = D3D11_COMPARISON_ALWAYS;
            g_dev->CreateSamplerState(&sd, &pointSampler);
        }
        if (A.zoom >= 1.0f) dl->AddCallback([](const ImDrawList*, const ImDrawCmd*) { g_ctx->PSSetSamplers(0, 1, &pointSampler); }, nullptr);
        dl->AddImageQuad(A.tex.Ref(), corners[0], corners[1], corners[2], corners[3], uv[0], uv[1], uv[2], uv[3]);
        if (A.zoom >= 1.0f) dl->AddCallback(ImDrawCallback_ResetRenderState, nullptr);
        dl->AddRect(ImVec2(a.x - 1, a.y - 1), ImVec2(b.x + 1, b.y + 1), IM_COL32(0, 0, 0, 120));

        // piksel bilgisi
        if (hovered) {
            int u = (int)floorf((m.x - a.x) / A.zoom), v = (int)floorf((m.y - a.y) / A.zoom);
            int W = (int)dw, Hh = (int)dh, w = A.img.width, h = A.img.height;
            if (u >= 0 && v >= 0 && u < W && v < Hh) {
                if (A.flip) u = W - 1 - u;
                int x, y;
                switch (A.rot) { case 1: x = v; y = h - 1 - u; break; case 2: x = w - 1 - u; y = h - 1 - v; break; case 3: x = w - 1 - v; y = u; break; default: x = u; y = v; }
                size_t pos=(size_t)y*w+x;
                const uint8_t* px = &A.img.rgba[pos*4];
                char b2[160];
                if(A.hdr.size()==(size_t)w*h*3)
                    snprintf(b2,sizeof b2,"x %d y %d  HDR %.4g %.4g %.4g",x,y,
                        texture_inspector::Half(A.hdr[pos*3]),texture_inspector::Half(A.hdr[pos*3+1]),texture_inspector::Half(A.hdr[pos*3+2]));
                else snprintf(b2,sizeof b2,"x %d y %d  R %d G %d B %d A %d",x,y,px[0],px[1],px[2],px[3]);
                ImVec2 ts = ImGui::CalcTextSize(b2);
                ImVec2 q(p0.x + sz.x - ts.x - 14, p0.y + sz.y - ts.y - 12);
                dl->AddRectFilled(ImVec2(q.x - 6, q.y - 4), ImVec2(q.x + ts.x + 6, q.y + ts.y + 4), IM_COL32(0, 0, 0, 190), 4);
                dl->AddText(q, IM_COL32(230, 230, 230, 255), b2);
            }
        }
    }
    if (A.finding) {
        std::string pat; { std::lock_guard<std::mutex> l(A.findMutex); pat = A.findPat; }
        char b[160]; snprintf(b, sizeof b, "Searching pattern... %%%d\n%s", (int)(A.findProg * 100), pat.c_str());
        CenterMessage(dl, p0, sz, b, IM_COL32(220, 225, 235, 255));
    } else if (!ar) {
        CenterMessage(dl, p0, sz, "ViceWalker\n\nUse \"Open file\" above to pick a .ttpf file (e.g. game\\data\\ttdb\\props\\ttdb_props_0_3.ttpf),\n"
            "\"Open folder\" to load every .ttpf file in a folder, or drop files onto the window.\n\n"
            "Mouse wheel: zoom  -  drag: pan  -  double-click: fit  -  up/down arrows: browse textures", IM_COL32(200, 205, 215, 255));
    } else if (A.sel < 0) CenterMessage(dl, p0, sz, "Pick a texture from the list on the left.", IM_COL32(200, 205, 215, 255));
    else if (!A.err.empty()) CenterMessage(dl, p0, sz, A.err, IM_COL32(230, 100, 107, 255));
    dl->PopClipRect();
}

// ---- ızgara ----
static void DrawGrid() {
    Archive* ar = CurArchive();
    if (!ar) { ImGui::TextColored(C_DIM, "Open a file."); return; }
    PumpThumbResults();
    ImGui::TextColored(C_DIM, "%d textures. Visible thumbnails decode in the background; click one to open it in Preview.", (int)A.rows.size());
    ImGui::BeginChild("grid", ImVec2(0, 0));
    const float cw = 150, ch = 172, sp = 8;
    int cols = std::max(1, (int)((ImGui::GetContentRegionAvail().x + sp) / (cw + sp)));
    int nrows = ((int)A.rows.size() + cols - 1) / cols;
    ImGuiListClipper clip; clip.Begin(nrows, ch + sp);
    while (clip.Step()) for (int r = clip.DisplayStart; r < clip.DisplayEnd; r++) {
        for (int c = 0; c < cols; c++) {
            int i = r * cols + c; if (i >= (int)A.rows.size()) break;
            const Texture& t = ar->textures[A.rows[i]];
            if (c) ImGui::SameLine(0, sp);
            ImGui::PushID(t.index);
            ImVec2 p = ImGui::GetCursorScreenPos();
            if (ImGui::InvisibleButton("cell", ImVec2(cw, ch))) { SelectTex(t.index); A.forceTab = TAB_PREVIEW; }
            bool hov = ImGui::IsItemHovered();
            ImDrawList* dl = ImGui::GetWindowDrawList();
            dl->AddRectFilled(p, ImVec2(p.x + cw, p.y + ch), t.index == A.sel ? IM_COL32(38, 64, 95, 255) : IM_COL32(27, 30, 36, 255), 6);
            dl->AddRect(p, ImVec2(p.x + cw, p.y + ch), hov || t.index == A.sel ? IM_COL32(78, 161, 255, 255) : IM_COL32(46, 51, 60, 255), 6);
            ImVec2 ip(p.x + 7, p.y + 7), is(cw - 14, 128);
            dl->AddRectFilled(ip, ImVec2(ip.x + is.x, ip.y + is.y), IM_COL32(36, 39, 45, 255), 4);
            RequestThumb(t.index);
            Thumb& th = A.thumbs[t.index];
            if (th.state == 1 && th.tex.srv) {
                float s = std::min(is.x / th.tex.w, is.y / th.tex.h);
                float w = th.tex.w * s, h = th.tex.h * s;
                ImVec2 q(ip.x + (is.x - w) / 2, ip.y + (is.y - h) / 2);
                dl->AddImage(th.tex.Ref(), q, ImVec2(q.x + w, q.y + h));
            } else {
                const char* m = th.state == 2 ? (th.err.size() < 24 ? th.err.c_str() : "failed") : "...";
                ImVec2 ts = ImGui::CalcTextSize(m);
                dl->AddText(ImVec2(ip.x + (is.x - ts.x) / 2, ip.y + (is.y - ts.y) / 2), th.state == 2 ? IM_COL32(230, 100, 107, 255) : IM_COL32(140, 145, 155, 255), m);
            }
            char l1[32], l2[48]; snprintf(l1, sizeof l1, "#%d", t.index); snprintf(l2, sizeof l2, "%dx%d %s", t.width, t.height, CodecName(t.guess));
            dl->AddText(ImVec2(p.x + 8, p.y + 140), IM_COL32(215, 219, 226, 255), l1);
            dl->AddText(ImVec2(p.x + 8, p.y + 155 - 2), IM_COL32(140, 145, 155, 255), l2);
            ImGui::PopID();
        }
    }
    ImGui::EndChild();
}

// ---- hex ----
static void LoadHex() {
    A.hexDirty = false; A.hexData.clear(); A.hexErr.clear(); A.hexBase = 0;
    Archive* ar = CurArchive(); if (!ar || A.sel < 0) return;
    const Texture& t = ar->textures[A.sel];
    if (A.hexSrc == -2) A.hexSrc = t.chunks.empty() ? -1 : (int)t.chunks.size() - 1;
    try {
        if (A.hexSrc < 0) { A.hexData.assign(t.raw, t.raw + 16); A.hexBase = ar->etpf.offset + 16 + (uint64_t)t.index * 16; }
        else {
            const Chunk& c = ar->chunks[t.chunks[A.hexSrc]];
            if (A.hexRaw || !c.zlib) { A.hexData = ar->ReadRaw(c.offset, (size_t)std::min<uint64_t>(c.csize, 64ull << 20)); A.hexBase = c.offset; }
            else { auto d = ar->ReadChunk(t.chunks[A.hexSrc]); A.hexData = *d; }
        }
    } catch (std::exception& e) { A.hexErr = e.what(); }
}
static void DrawHex() {
    Archive* ar = CurArchive();
    if (!ar || A.sel < 0) { ImGui::TextColored(C_DIM, "Pick a texture."); return; }
    const Texture& t = ar->textures[A.sel];
    if (A.hexDirty) LoadHex();
    ImGui::AlignTextToFramePadding(); ImGui::TextColored(C_DIM, "Source"); ImGui::SameLine(); ImGui::SetNextItemWidth(300);
    auto label = [&](int s) {
        if (s < 0) return std::string("ETPF record (16 bytes)");
        const Chunk& c = ar->chunks[t.chunks[s]];
        return "Chunk " + std::to_string(s) + " @ " + Hex(c.offset) + (c.zlib ? "" : std::string("  (") + ChunkCodecName(c.flags) + ")");
    };
    if (ImGui::BeginCombo("##hs", label(A.hexSrc).c_str())) {
        for (int s = -1; s < (int)t.chunks.size(); s++) if (ImGui::Selectable(label(s).c_str(), s == A.hexSrc)) { A.hexSrc = s; A.hexDirty = true; }
        ImGui::EndCombo();
    }
    ImGui::SameLine(); if (ImGui::Checkbox("Compressed raw bytes", &A.hexRaw)) A.hexDirty = true;
    ImGui::SameLine(); ImGui::TextColored(C_DIM, "Go to"); ImGui::SameLine(); ImGui::SetNextItemWidth(100);
    if (ImGui::InputTextWithHint("##go", "0x1A00", A.hexGo, sizeof A.hexGo, ImGuiInputTextFlags_EnterReturnsTrue)) {
        unsigned long long v = strtoull(A.hexGo, nullptr, 16);
        if (v >= A.hexBase) v -= A.hexBase;
        A.hexJump = (int)(v / 16);
    }
    ImGui::SameLine(); ImGui::TextColored(C_DIM, "%s", FmtBytes(A.hexData.size()).c_str());
    if (!A.hexErr.empty()) { ImGui::TextColored(C_BAD, "%s", A.hexErr.c_str()); return; }
    ImGui::BeginChild("hex", ImVec2(0, 0), ImGuiChildFlags_Borders, ImGuiWindowFlags_HorizontalScrollbar);
    PushMono();
    float lh = ImGui::GetTextLineHeightWithSpacing();
    if (A.hexJump >= 0) { ImGui::SetScrollY(A.hexJump * lh); A.hexJump = -1; }
    int lines = (int)((A.hexData.size() + 15) / 16);
    ImGuiListClipper clip; clip.Begin(lines, lh);
    while (clip.Step()) for (int L = clip.DisplayStart; L < clip.DisplayEnd; L++) {
        size_t o = (size_t)L * 16;
        char hx[64] = {}, tx[17] = {}; int p = 0;
        for (int k = 0; k < 16; k++) {
            if (o + k < A.hexData.size()) { uint8_t b = A.hexData[o + k]; p += snprintf(hx + p, sizeof hx - p, "%02X ", b); tx[k] = (b >= 32 && b < 127) ? (char)b : '.'; }
            else { p += snprintf(hx + p, sizeof hx - p, "   "); tx[k] = ' '; }
            if (k == 7) hx[p++] = ' ';
        }
        ImGui::TextColored(C_DIM, "%08llX", (unsigned long long)(A.hexBase + o)); ImGui::SameLine();
        ImGui::TextUnformatted(hx); ImGui::SameLine();
        ImGui::TextColored(ImVec4(.62f, .72f, .83f, 1), "%s", tx);
    }
    PopMono();
    ImGui::EndChild();
}

// ---- dosya yapısı ----
static void DrawStruct() {
    Archive* ar = CurArchive();
    if (A.cur >= 0 && !A.files[A.cur]->error.empty()) { ImGui::TextColored(C_BAD, "Could not open file: %s", A.files[A.cur]->error.c_str()); return; }
    if (!ar) { ImGui::TextColored(C_DIM, "Open a file."); return; }
    ImGui::BeginChild("st", ImVec2(0, 0));
    ImGui::Text("%s", A.files[A.cur]->name.c_str()); ImGui::SameLine(); ImGui::TextColored(C_DIM, "%s", FmtBytes(ar->fileSize).c_str());
    // yerleşim çubuğu
    uint64_t tblEnd = 0x18 + (uint64_t)ar->header.count * 8, eEnd = ar->etpf.offset + ar->etpf.size, dStart = UINT64_MAX;
    for (auto& c : ar->chunks) dStart = std::min(dStart, c.offset);
    struct Seg { const char* n; uint64_t a, b; ImU32 c; } segs[3] = {
        {"Header + directory", 0, tblEnd, IM_COL32(91, 75, 138, 255)}, {"ETPF", ar->etpf.offset, eEnd, IM_COL32(47, 122, 90, 255)}, {"Data chunks", dStart, ar->fileSize, IM_COL32(47, 95, 149, 255)}};
    ImVec2 p = ImGui::GetCursorScreenPos(); float W = ImGui::GetContentRegionAvail().x, H = 30, x = p.x;
    ImDrawList* dl = ImGui::GetWindowDrawList();
    for (auto& s : segs) {
        float w = std::max(4.0f, (float)((double)(s.b - s.a) / ar->fileSize * W));
        if (&s == &segs[2]) w = p.x + W - x;
        dl->AddRectFilled(ImVec2(x, p.y), ImVec2(x + w, p.y + H), s.c);
        if (w > 120) dl->AddText(ImVec2(x + 8, p.y + 7), IM_COL32_WHITE, s.n);
        x += w;
    }
    ImGui::Dummy(ImVec2(W, H + 4));
    for (auto& s : segs) { ImGui::ColorButton(s.n, ImGui::ColorConvertU32ToFloat4(s.c), ImGuiColorEditFlags_NoTooltip, ImVec2(10, 10)); ImGui::SameLine(); ImGui::TextColored(C_DIM, "%s (%s, %s)", s.n, Hex(s.a).c_str(), FmtBytes(s.b - s.a).c_str()); ImGui::SameLine(0, 16); }
    ImGui::NewLine();

    auto table = [](const char* id) { return ImGui::BeginTable(id, 2, ImGuiTableFlags_RowBg | ImGuiTableFlags_SizingFixedFit); };
    SectionTitle("RDS5 HEADER");
    if (table("h")) {
        ImGui::TableSetupColumn("k", 0, 170); ImGui::TableSetupColumn("v", ImGuiTableColumnFlags_WidthStretch);
        KV("Signature", "\"RDS5\""); KV("Directory entries", "%u  (last entry zero = end)", ar->header.count);
        KV("Virtual size", "%s  (+0x08 low 32 bits, +0x0C high 24 bits)", FmtBytes(ar->header.unk08 | ((uint64_t)(ar->header.unk0C & 0xFFFFFF) << 32)).c_str());
        KV("ETPF offset", "%s  (value at +0x10 x 256)", Hex(ar->etpf.offset).c_str());
        ImGui::EndTable();
    }
    SectionTitle("DIRECTORY ENTRY (64 BIT)");
    if (table("d")) {
        ImGui::TableSetupColumn("k", 0, 170); ImGui::TableSetupColumn("v", ImGuiTableColumnFlags_WidthStretch);
        KV("Bit 0-25", "File offset / 256"); KV("Bit 26-29", "Codec (24-29 & 0x3C): 0x00 raw, 0x20 zlib, 0x04-0x1C BCPack (BC1..BC7)");
        KV("Bit 30-51", "Virtual address of the unpacked data (4 KB pages)"); KV("Bit 52-63", "Trailing zero padding (bytes)");
        KV("Length", "Each entry runs up to the next; the last entry marks the end");
        ImGui::EndTable();
    }
    SectionTitle("ETPF BLOCK");
    if (table("e")) {
        ImGui::TableSetupColumn("k", 0, 170); ImGui::TableSetupColumn("v", ImGuiTableColumnFlags_WidthStretch);
        KV("Texture count", "%u", ar->etpf.count); KV("+0x04", "%u  (unknown)", ar->etpf.unk04); KV("Block size", "%s", FmtBytes(ar->etpf.size).c_str());
        KV("Hash section", "%u x 8 bytes  (the first %u map to the textures in order; likely name hashes)", ar->etpf.hashCount, ar->etpf.count);
        KV("Texture record", "A: width-1 (14 bits), height-1 (14 bits), tail mip count (4 bits)  |  B: non-tail mips (3 bits), DXGI format (7 bits), array size-1 (11 bits), dimension (2 bits), tile mode (4 bits)  |  P: virtual page (21 bits)  |  Q: unknown");
        ImGui::EndTable();
    }
    SectionTitle("CHUNKS");
    if (table("p")) {
        ImGui::TableSetupColumn("k", 0, 170); ImGui::TableSetupColumn("v", ImGuiTableColumnFlags_WidthStretch);
        KV("Total", "%d", (int)ar->chunks.size()); KV("zlib", "%d", ar->stats.zlib); KV(HaveBCPack() ? "BCPack" : "BCPack (cannot decode)", "%d", ar->stats.other); KV("Not linked to a texture", "%d", ar->stats.orphan);
        ImGui::EndTable();
    }
    SectionTitle("FORMAT CODES");
    std::map<std::pair<int, int>, int> cnt;
    for (auto& t : ar->textures) cnt[{t.fmt, (int)t.guess}]++;
    std::vector<std::pair<int, std::pair<int, int>>> v; for (auto& [k, n] : cnt) v.push_back({n, k});
    std::sort(v.rbegin(), v.rend());
    if (ImGui::BeginTable("f", 3, ImGuiTableFlags_RowBg | ImGuiTableFlags_SizingFixedFit)) {
        ImGui::TableSetupColumn("Code", 0, 80); ImGui::TableSetupColumn("Guess", 0, 80); ImGui::TableSetupColumn("Count", 0, 80); ImGui::TableHeadersRow();
        for (auto& [n, k] : v) { ImGui::TableNextRow(); ImGui::TableNextColumn(); Mono("%s", Hex(k.first, 3).c_str()); ImGui::TableNextColumn(); ImGui::TextUnformatted(CodecName((Codec)k.second)); ImGui::TableNextColumn(); ImGui::Text("%d", n); }
        ImGui::EndTable();
    }
    ImGui::EndChild();
}

// ---- sağ panel ----
static void DrawRight() {
    Archive* ar = CurArchive();
    if (!ar || A.sel < 0) { SectionTitle("TEXTURE INFO"); ImGui::TextColored(C_DIM, "Pick a texture from the list."); return; }
    const Texture& t = ar->textures[A.sel];
    char title[48]; snprintf(title, sizeof title, "TEXTURE #%d", t.index);
    SectionTitle(title);
    if(!activeModel.empty() || !activeShader.empty()) {
        ImGui::TextWrapped("Opened from: %s",activeModel.c_str());
        ImGui::Text("Shader %s",activeShader.c_str());
        ImGui::Text("Binding %s",activeSlot.c_str());
    }
    if (ImGui::BeginTable("info", 2, ImGuiTableFlags_SizingFixedFit)) {
        ImGui::TableSetupColumn("k", 0, 112); ImGui::TableSetupColumn("v", ImGuiTableColumnFlags_WidthStretch);
        KV("Size", "%d x %d", t.width, t.height);
        KV("Format code", "%s", Hex(t.fmt, 3).c_str());
        KV("DXGI format", "%s  (%d)", DxgiName(t.dxgi), t.dxgi);
        ImGui::TableNextRow(); ImGui::TableNextColumn(); ImGui::TextColored(C_DIM, "Type"); ImGui::TableNextColumn();
        ImGui::Text("%s ", CodecName(t.guess)); ImGui::SameLine(0, 0);
        if (t.supported) ImGui::TextColored(C_OK, "(decodable)"); else ImGui::TextColored(C_BAD, CodecSupported(t.guess) ? "(some chunks BCPack)" : "(no decoder)");
        if (A.hasImg) {
            KV("Used", "%s, %d bytes/block", CodecName(A.img.codec), A.img.bb);
            KV("Swizzle", "%s", A.img.pattern.empty() ? "linear" : A.img.pattern.c_str());
        }
        KV("Tile mode", "%d  (%s)", t.bTop, t.bTop == 0 ? "64 KB tiles" : t.bTop <= 3 ? "4 KB tiles" : "cube/other");
        KV("Mip count", "%d  (%d non-tail + %d)", t.mipCount, t.nonTail, t.aTop);
        if (t.arraySize > 1) KV("Array size", "%d", t.arraySize);
        uint64_t total=0;
        for(int i=0;i<t.mipCount;i++) {
            uint64_t w=std::max(1,t.width>>i),h=std::max(1,t.height>>i);
            total+=(t.guess==Codec::Raw?w*h*RawBytes(t.dxgi):((w+3)/4)*((h+3)/4)*BlockBytes(t.guess))*t.arraySize;
        }
        KV("Block/texel size","%s",FmtBytes(total).c_str());
        KV("Subresource","Mip %d, slice %d",A.mipSel,A.sliceSel);
        KV("Channel meaning","Unknown without shader mapping");
        KV("Hash", "%s", Hex(t.hash, 16).c_str());
        KV("Virtual page", "%s  (x 4 KB)", Hex(t.vpage).c_str());
        ImGui::EndTable();
    }
    SectionTitle("RAW ETPF RECORD (16 BYTES)");
    const ImVec4 fc[4] = {ImVec4(.75f, .62f, 1, 1), ImVec4(.45f, .85f, .62f, 1), ImVec4(.45f, .7f, 1, 1), ImVec4(1, .72f, .4f, 1)};
    PushMono();
    for (int i = 0; i < 16; i++) { if (i % 8) ImGui::SameLine(0, 5); ImGui::TextColored(fc[i / 4], "%02X", t.raw[i]); }
    PopMono();
    ImGui::TextColored(fc[0], "A"); ImGui::SameLine(); ImGui::TextColored(C_DIM, "dimensions"); ImGui::SameLine(0, 12);
    ImGui::TextColored(fc[1], "B"); ImGui::SameLine(); ImGui::TextColored(C_DIM, "format+tiling");
    ImGui::TextColored(fc[2], "P"); ImGui::SameLine(); ImGui::TextColored(C_DIM, "virtual page"); ImGui::SameLine(0, 12);
    ImGui::TextColored(fc[3], "Q"); ImGui::SameLine(); ImGui::TextColored(C_DIM, "unknown");

    char pt[48]; snprintf(pt, sizeof pt, "CHUNKS (%d)", (int)t.chunks.size());
    SectionTitle(pt);
    if (ImGui::BeginTable("ch", 5, ImGuiTableFlags_RowBg | ImGuiTableFlags_SizingFixedFit)) {
        ImGui::TableSetupColumn("#"); ImGui::TableSetupColumn("Offset"); ImGui::TableSetupColumn("Packed"); ImGui::TableSetupColumn("Unpacked"); ImGui::TableSetupColumn("Codec");
        ImGui::TableHeadersRow();
        int used = A.hasImg && A.img.level < (int)A.img.mips.size() ? A.img.mips[A.img.level].chunk : -2;
        for (int i = 0; i < (int)t.chunks.size(); i++) {
            const Chunk& c = ar->chunks[t.chunks[i]];
            ImGui::TableNextRow(); ImGui::TableNextColumn();
            char id[24]; snprintf(id, sizeof id, "%d%s##c%d", i, t.chunks[i] == used ? " <" : "", i);
            if (ImGui::Selectable(id, false, ImGuiSelectableFlags_SpanAllColumns)) { A.hexSrc = i; A.hexDirty = true; A.forceTab = TAB_HEX; }
            if (ImGui::IsItemHovered()) ImGui::SetTooltip("Open in Hex");
            ImGui::TableNextColumn(); Mono("%s", Hex(c.offset).c_str());
            ImGui::TableNextColumn(); ImGui::TextUnformatted(FmtBytes(c.csize).c_str());
            ImGui::TableNextColumn(); ImGui::TextUnformatted(c.usize >= 0 ? FmtBytes(c.usize).c_str() : "-");
            ImGui::TableNextColumn(); if (c.zlib) ImGui::TextUnformatted(ChunkCodecName(c.flags)); else ImGui::TextColored(C_BAD, "%s", ChunkCodecName(c.flags));
        }
        ImGui::EndTable();
    }
    ImGui::PushTextWrapPos(0); ImGui::TextColored(C_DIM, "In virtual address order: first the tail tile shared by the small mips, then the other mips from small to large. The largest mip is last."); ImGui::PopTextWrapPos();
    if (!A.img.mips.empty()) {
        SectionTitle("MIP LEVELS");
        if (ImGui::BeginTable("mp", 4, ImGuiTableFlags_RowBg | ImGuiTableFlags_SizingFixedFit)) {
            ImGui::TableSetupColumn("Lv"); ImGui::TableSetupColumn("Size"); ImGui::TableSetupColumn("Bytes"); ImGui::TableSetupColumn("Location");
            ImGui::TableHeadersRow();
            for (auto& m : A.img.mips) {
                ImGui::TableNextRow(); ImGui::TableNextColumn(); ImGui::Text("%d", m.level);
                ImGui::TableNextColumn(); ImGui::Text("%dx%d", m.w, m.h);
                ImGui::TableNextColumn(); ImGui::TextUnformatted(FmtBytes(m.bytes).c_str());
                ImGui::TableNextColumn();
                int ci = -1; for (int k = 0; k < (int)t.chunks.size(); k++) if (t.chunks[k] == m.chunk) ci = k;
                if (m.chunk < 0) ImGui::TextColored(C_DIM, "-");
                else if (m.packed) ImGui::Text("chunk %d, tail (%d,%d)", ci, m.ox, m.oy);
                else ImGui::Text("chunk %d", ci);
            }
            ImGui::EndTable();
        }
    }
}

// ============================================================ ana çerçeve
static void ProcessInspectorRequest() {
    if(inspectorIndex>=0) {
        int index=inspectorIndex; inspectorIndex=-1;
        AddPaths({inspectorPath});
        if(CurArchive() && index<(int)CurArchive()->textures.size()) {
            g_rpf9=g_world=g_model=g_clothes=g_vehicles=false;
            SelectTex(index); A.forceTab=TAB_PREVIEW;
            activeModel=inspectorModel; activeShader=inspectorShader; activeSlot=inspectorSlot;
        } else A.status="Texture index could not be opened.";
    }
}

static panels::Workspace ActivePanels();
static void ProjectMenuAction(WorldAction action,const std::wstring& path);
static std::wstring OpenProjectDialog();
static void SaveMenuProject(bool as);
static void OpenLocalDoc(const wchar_t* relative);
static const ULONGLONG alphaStart = GetTickCount64();
static void ExportAlphaDiagnostics() {
    auto w = g_media ? alpha::Workspace::Media : !g_rpf9 ? alpha::Workspace::Textures : g_world ? alpha::Workspace::World :
        g_model ? alpha::Workspace::Model : g_vehicles ? alpha::Workspace::Vehicles :
        g_clothes ? alpha::Workspace::Clothes : alpha::Workspace::Archives;
    auto b = g_apiName == "Direct3D 12" ? alpha::Backend::D3D12 :
        g_apiName == "Direct3D 11" ? alpha::Backend::D3D11 : alpha::Backend::Unknown;
    auto path = SaveFileDialog(L"ViceWalker-diagnostics.txt", L"Text files (*.txt)\0*.txt\0\0", L"txt");
    if (path.empty()) return;
    try {safe_output::write(path,alpha::Report(w,b,(GetTickCount64()-alphaStart)/1000),true);}
    catch(...) {MessageBoxW(g_hwnd,L"Could not save the diagnostic report.",L"ViceWalker",MB_OK|MB_ICONWARNING);}
}
static void AboutAlpha() {
    MessageBoxW(g_hwnd,L"ViceWalker 0.2.0-alpha\nPrivate alpha candidate\nUnofficial research tool. Native resource writing is disabled.",L"About ViceWalker",MB_OK|MB_ICONINFORMATION);
}
static void RunCommand(commands::Id id) {
    using commands::Id;
    if(id==Id::Media) {MediaActivate();return;}
    if(id==Id::Textures || id==Id::Archives || id==Id::World || id==Id::Model || id==Id::Vehicles || id==Id::Clothes || id==Id::Animation || id==Id::Showroom || id==Id::Interiors || id==Id::Collision || id==Id::Palette) g_media=false;
    if(id==Id::Textures || id==Id::Archives || id==Id::World || id==Id::Model || id==Id::Vehicles || id==Id::Clothes || id==Id::Showroom || id==Id::Interiors || id==Id::Collision || id==Id::Palette) g_animation=false;
    switch (id) {
    case Id::Animation: g_animation=true; g_rpf9=g_world=g_model=g_clothes=g_vehicles=false; break;
    case Id::Textures: g_rpf9 = g_world = g_model = g_clothes = g_vehicles = false; break;
    case Id::Archives: g_rpf9 = true; g_world = g_model = g_clothes = g_vehicles = false; break;
    case Id::World: g_rpf9 = g_world = true; g_model = g_clothes = g_vehicles = false; break;
    case Id::Model: g_rpf9 = g_model = true; g_world = g_clothes = g_vehicles = false; break;
    case Id::Vehicles: g_rpf9 = g_vehicles = true; g_world = g_model = g_clothes = false; break;
    case Id::Showroom:
        g_rpf9=g_vehicles=true; g_world=g_model=g_clothes=false; Rpf9ShowroomCommand(0); break;
    case Id::ShowroomCamera: Rpf9ShowroomCommand(1); break;
    case Id::ShowroomLighting: Rpf9ShowroomCommand(2); break;
    case Id::ShowroomMaterials: Rpf9ShowroomCommand(3); break;
    case Id::HeroA: Rpf9ShowroomCommand(4); break;
    case Id::HeroB: Rpf9ShowroomCommand(5); break;
    case Id::HeroDetail: Rpf9ShowroomCommand(6); break;
    case Id::ShowroomSave: Rpf9ShowroomCommand(7); break;
    case Id::ShowroomDefaults: Rpf9ShowroomCommand(8); break;
    case Id::Clothes: g_rpf9 = g_clothes = true; g_world = g_model = g_vehicles = false; break;
    case Id::Interiors: case Id::Collision:
        g_rpf9=g_world=true; g_model=g_clothes=g_vehicles=false;
        Rpf9OpenWorldTool(id==Id::Collision); break;
    case Id::Focus:
        if(g_world) {auto& p=world_workspace::Get(); p.focus=!p.focus;}
        else {auto& p=panels::State().Get(ActivePanels()); p.focus=!p.focus;} break;
    case Id::ResetLayout:
        if(g_world) {auto& p=world_workspace::Get(); p=world_workspace::Layout{}; p.Save(true);}
        else panels::State().Reset(ActivePanels()); break;
    case Id::Open: AddPaths(OpenFilesDialog()); break;
    case Id::Folder: { auto f = PickFolderDialog(); if (!f.empty()) { RememberFolder(f); AddPaths({f}); } break; }
    case Id::SavePng: if (A.hasImg) ExportPNG(); break;
    case Id::NewProject: ProjectMenuAction(WorldAction::NewProject,L""); break;
    case Id::OpenProject: {auto p=OpenProjectDialog(); if(!p.empty()) ProjectMenuAction(WorldAction::OpenProject,p); break;}
    case Id::SaveProject: if(g_world) SaveMenuProject(false); break;
    case Id::SaveProjectAs: if(g_world) SaveMenuProject(true); break;
    case Id::Undo: if(g_world) ProjectMenuAction(WorldAction::Undo,L""); break;
    case Id::Redo: if(g_world) ProjectMenuAction(WorldAction::Redo,L""); break;
    case Id::Duplicate: if(g_world) ProjectMenuAction(WorldAction::Duplicate,L""); break;
    case Id::Remove: if(g_world) ProjectMenuAction(WorldAction::Remove,L""); break;
    case Id::Move: if(g_world) ProjectMenuAction(WorldAction::Move,L""); break;
    case Id::Rotate: if(g_world) ProjectMenuAction(WorldAction::Rotate,L""); break;
    case Id::Scale: if(g_world) ProjectMenuAction(WorldAction::Scale,L""); break;
    case Id::Palette: g_rpf9=g_model=true; g_world=g_clothes=g_vehicles=false; break;
    case Id::Documentation: OpenLocalDoc(L"README.md"); break;
    case Id::Changelog: OpenLocalDoc(L"docs/CHANGELOG.md"); break;
    case Id::Limitations: OpenLocalDoc(L"docs/LIMITATIONS.md"); break;
    case Id::Exit: PostMessage(g_hwnd, WM_CLOSE, 0, 0); break;
    }
}
static bool CommandAvailable(commands::Id id) {
    using commands::Id;
    if(id==Id::ShowroomCamera || id==Id::ShowroomLighting || id==Id::ShowroomMaterials ||
       id==Id::HeroA || id==Id::HeroB || id==Id::HeroDetail) return g_vehicles;
    if(id==Id::SavePng) return A.hasImg;
    if(id==Id::SaveProject || id==Id::SaveProjectAs) return g_world;
    auto state=Rpf9WorldCommandState();
    if(id==Id::Undo) return g_world && state.undo;
    if(id==Id::Redo) return g_world && state.redo;
    if(id==Id::Duplicate || id==Id::Remove || id==Id::Move || id==Id::Rotate || id==Id::Scale)
        return g_world && state.selected;
    return true;
}
static void CommandPalette(bool& requested) {
    static char query[128] = {};
    static int selected = 0;
    if (requested) {
        ImGui::OpenPopup("Command palette");
        query[0] = 0; selected = 0; requested = false;
        ImGui::SetNextWindowSize(ImVec2(520, 400), ImGuiCond_Appearing);
    }
    if (ImGui::BeginPopupModal("Command palette", nullptr, ImGuiWindowFlags_NoSavedSettings)) {
        const bool appearing = ImGui::IsWindowAppearing();
        if (appearing) ImGui::SetKeyboardFocusHere();
        ImGui::SetNextItemWidth(-1);
        if (ImGui::InputTextWithHint("##command-search", "Search commands and workspaces", query, sizeof query)) selected = 0;
        const bool up = ImGui::IsKeyPressed(ImGuiKey_UpArrow), down = ImGui::IsKeyPressed(ImGuiKey_DownArrow);
        int count = 0;
        for (const auto& c : commands::List) if (commands::Matches(c, query) && CommandAvailable(c.id)) ++count;
        if (count) {
            if (up) selected = (selected + count - 1) % count;
            if (down) selected = (selected + 1) % count;
            selected = std::clamp(selected, 0, count - 1);
        } else selected = 0;
        ImGui::Separator();
        int row = 0; const commands::Command* invoke = nullptr;
        for (const auto& c : commands::List) {
            if (!commands::Matches(c, query) || !CommandAvailable(c.id)) continue;
            ImGui::PushID((int)c.id);
            const std::string label = std::string(c.label) + "    /    " + c.group;
            if (ImGui::Selectable(label.c_str(), row == selected)) invoke = &c;
            ImGui::PopID(); ++row;
        }
        if (!count) ImGui::TextDisabled("No matching commands.");
        if (ImGui::IsKeyPressed(ImGuiKey_Enter) && count)
            for (const auto& c : commands::List) if (commands::Matches(c, query) && CommandAvailable(c.id) && selected-- == 0) { invoke = &c; break; }
        if (invoke) { ImGui::CloseCurrentPopup(); RunCommand(invoke->id); }
        if (ImGui::IsKeyPressed(ImGuiKey_Escape)) ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
    }
}
static bool g_commandPalette = false;
static std::string projectMenuError;
static std::wstring g_helpFile;
static std::string g_helpText;
static bool g_helpOpen = false;
static void OpenLocalDoc(const wchar_t* relative) {
    g_helpFile = relative;
    g_helpText.clear();
    if(g_helpFile != L"navigation") {
        std::error_code ec;
        wchar_t exe[MAX_PATH]; GetModuleFileNameW(nullptr,exe,MAX_PATH);
        auto path=fs::path(exe).parent_path()/relative;
        if(!fs::exists(path,ec)) path=fs::current_path(ec)/relative;
        std::ifstream in(path,std::ios::binary);
        if(in) {
            constexpr size_t limit=8*1024*1024;
            char buf[8192];
            while(in && g_helpText.size()<limit) {
                in.read(buf,sizeof buf);
                g_helpText.append(buf,(size_t)in.gcount());
            }
            if(g_helpText.compare(0,3,"\xEF\xBB\xBF")==0) g_helpText.erase(0,3);
        } else g_helpText="This documentation file was not included with this installation.";
    }
    g_helpOpen=true;
}
static void DrawHelpWindow() {
    if(g_helpOpen) { ImGui::OpenPopup("ViceWalker Help"); g_helpOpen=false; }
    ImGui::SetNextWindowSize(ImVec2(680,540),ImGuiCond_Appearing);
    ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(),ImGuiCond_Appearing,ImVec2(.5f,.5f));
    if(!ImGui::BeginPopupModal("ViceWalker Help",nullptr,ImGuiWindowFlags_NoCollapse)) return;
    if(ImGui::BeginTabBar("help-tabs")) {
        auto tab=[&](const char* title,const wchar_t* file) {
            if(ImGui::TabItemButton(title)) OpenLocalDoc(file);
        };
        tab("Documentation",L"README.md");
        tab("Changelog",L"docs/CHANGELOG.md");
        tab("Limitations",L"docs/LIMITATIONS.md");
        tab("Shortcuts",L"navigation");
        ImGui::EndTabBar();
    }
    ImGui::Separator();
    float footer=ImGui::GetFrameHeightWithSpacing();
    if(ImGui::BeginChild("help-content",ImVec2(0,-footer),ImGuiChildFlags_Borders)) {
        if(g_helpFile==L"navigation") viewport_navigation::DrawSettings();
        else {
            size_t pos=0;
            while(pos<g_helpText.size()) {
                size_t next=g_helpText.find('\n',pos);
                if(next==std::string::npos) next=g_helpText.size();
                std::string line=g_helpText.substr(pos,next-pos);
                if(!line.empty() && line.back()=='\r') line.pop_back();
                size_t heading=0; while(heading<line.size() && line[heading]=='#') ++heading;
                if(heading && heading<line.size() && line[heading]==' ') {
                    ImGui::Spacing();
                    ImGui::TextWrapped("%s",line.c_str()+heading+1);
                    ImGui::Separator();
                } else if(line.empty()) ImGui::Spacing();
                else ImGui::TextWrapped("%s",line.c_str());
                pos=next+1;
            }
        }
    }
    ImGui::EndChild();
    if(ImGui::Button("Close") || ImGui::IsKeyPressed(ImGuiKey_Escape)) ImGui::CloseCurrentPopup();
    ImGui::EndPopup();
}
static void ProjectMenuAction(WorldAction action,const std::wstring& path=L"") {
    g_rpf9=g_world=true; g_model=g_clothes=g_vehicles=false;
    if(!Rpf9WorldAction(action,path)) {
        projectMenuError=Rpf9ProjectError();
        if(projectMenuError.empty()) projectMenuError="The project action could not be completed.";
    }
}
static std::wstring OpenProjectDialog() {
    wchar_t path[32768]={};
    OPENFILENAMEW o={sizeof o}; o.hwndOwner=g_hwnd; o.lpstrFile=path; o.nMaxFile=32768;
    o.lpstrFilter=L"ViceWalker projects (*.lwproj)\0*.lwproj\0\0";
    o.lpstrTitle=L"Open project"; o.Flags=OFN_FILEMUSTEXIST|OFN_NOCHANGEDIR;
    return GetOpenFileNameW(&o)?std::wstring(path):std::wstring();
}
static void SaveMenuProject(bool as) {
    auto path=Rpf9ProjectPath();
    if(as || path.empty()) path=SaveFileDialog(L"world.lwproj",L"ViceWalker projects (*.lwproj)\0*.lwproj\0\0",L"lwproj");
    if(!path.empty()) ProjectMenuAction(WorldAction::SaveProject,path);
}
static panels::Workspace ActivePanels() {
    return !g_rpf9 ? panels::Workspace::Textures : g_model ? panels::Workspace::Model :
        g_vehicles ? panels::Workspace::Vehicles : g_clothes ? panels::Workspace::Clothes : panels::Workspace::Archives;
}


#include "vehicle_porter_ui.h"
#include "background_jobs_ui.h"

void OpenVehiclePorter() { porter_ui::state().visible=true; }

static void DrawFrame() {
    ImGuiIO& io = ImGui::GetIO();
    PumpPreview();
    ProcessInspectorRequest();
    PollFind();
    if (!g_dropped.empty()) {
        auto d = std::move(g_dropped); g_dropped.clear();
        std::vector<std::wstring> other;
        for(auto& path:d) {
            auto ext=fs::path(path).extension().wstring();
            std::transform(ext.begin(),ext.end(),ext.begin(),::towlower);
            if(g_world && (ext==L".obj" || ext==L".gltf" || ext==L".glb" || ext==L".lwresource"))
                g_projectDrops.push_back(path);
            else other.push_back(path);
        }
        if(!other.empty()) AddPaths(other);
    }
    if (io.KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_O)) AddPaths(OpenFilesDialog());
    if (io.KeyCtrl && io.KeyShift && ImGui::IsKeyPressed(ImGuiKey_P)) g_commandPalette = true;

    ImGui::SetNextWindowPos(ImVec2(0, 0)); ImGui::SetNextWindowSize(io.DisplaySize);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0); ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0);
    ImGui::Begin("##root", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_MenuBar | ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoScrollWithMouse);
    ImGui::PopStyleVar(2);

    if (ImGui::BeginMenuBar()) {
        if (ImGui::BeginMenu("File")) {
            if (ImGui::MenuItem("Open...", "Ctrl+O")) AddPaths(OpenFilesDialog());
            if (ImGui::MenuItem("Open folder...")) { auto f = PickFolderDialog(); if (!f.empty()) { RememberFolder(f); AddPaths({f}); } }
            ImGui::Separator();
            if(ImGui::BeginMenu("Recent folders",!RecentFolders().empty())) {
                for(const auto& path:RecentFolders()) {
                    std::error_code ec; bool exists=fs::is_directory(path,ec);
                    auto label=Utf8(path);
                    if(ImGui::MenuItem(label.c_str(),nullptr,false,exists)) {
                        auto copy=path; RememberFolder(copy); AddPaths({copy}); break;
                    }
                }
                ImGui::EndMenu();
            }
            if(ImGui::MenuItem("New project")) ProjectMenuAction(WorldAction::NewProject);
            if(ImGui::MenuItem("Open project...")) {auto p=OpenProjectDialog(); if(!p.empty()) ProjectMenuAction(WorldAction::OpenProject,p);}
            if(ImGui::MenuItem("Save project",nullptr,false,g_world)) SaveMenuProject(false);
            if(ImGui::MenuItem("Save project as...",nullptr,false,g_world)) SaveMenuProject(true);
            ImGui::Separator();
            if (ImGui::MenuItem("Save as PNG...", nullptr, false, A.hasImg)) ExportPNG();
            ImGui::Separator();
            if (ImGui::MenuItem("Exit")) PostMessage(g_hwnd, WM_CLOSE, 0, 0);
            ImGui::EndMenu();
        }
        if(ImGui::BeginMenu("Edit")) {
            auto s=Rpf9WorldCommandState();
            auto action=[](WorldAction a){if(g_world) ProjectMenuAction(a);};
            if(ImGui::MenuItem("Undo",nullptr,false,g_world && s.undo)) action(WorldAction::Undo);
            if(ImGui::MenuItem("Redo",nullptr,false,g_world && s.redo)) action(WorldAction::Redo);
            ImGui::Separator();
            if(ImGui::MenuItem("Duplicate",nullptr,false,g_world && s.selected)) action(WorldAction::Duplicate);
            if(ImGui::MenuItem("Remove selection",nullptr,false,g_world && s.selected)) action(WorldAction::Remove);
            if(ImGui::BeginMenu("Transform",g_world && s.selected)) {
                if(ImGui::MenuItem("Move")) action(WorldAction::Move);
                if(ImGui::MenuItem("Rotate")) action(WorldAction::Rotate);
                if(ImGui::MenuItem("Scale")) action(WorldAction::Scale);
                ImGui::EndMenu();
            }
            ImGui::EndMenu();
        }
        if (ImGui::BeginMenu("Workspace")) {
            for (const auto& c : commands::List) if (!std::strcmp(c.group, "Workspace")) {
                const bool active = c.id == commands::Id::Textures ? !g_rpf9 && !g_animation && !g_media :
                    c.id == commands::Id::Archives ? g_rpf9 && !g_world && !g_model && !g_clothes && !g_vehicles :
                    c.id == commands::Id::World ? g_world : c.id == commands::Id::Model ? g_model :
                    c.id == commands::Id::Vehicles ? g_vehicles : c.id == commands::Id::Clothes ? g_clothes : c.id == commands::Id::Animation ? g_animation : c.id == commands::Id::Media ? g_media : false;
                if (ImGui::MenuItem(c.label, nullptr, active)) RunCommand(c.id);
            }
            ImGui::EndMenu();
        }
        if (ImGui::BeginMenu("View")) {
            if (!g_world) {
                auto& p=panels::State().Get(ActivePanels());
                ImGui::MenuItem("Focus viewport", "F11", &p.focus);
                ImGui::MenuItem("Collapse browser", nullptr, &p.leftClosed, !p.focus);
                ImGui::MenuItem("Collapse properties", nullptr, &p.rightClosed, !p.focus);
                if(ImGui::MenuItem("Reset workspace layout")) panels::State().Reset(ActivePanels());
            } else {
                auto& p=world_workspace::Get();
                ImGui::MenuItem("Focus viewport", "F11", &p.focus);
                ImGui::MenuItem("Collapse hierarchy", nullptr, &p.collapsed[0], !p.focus && p.panels[0].dock<2);
                ImGui::MenuItem("Collapse properties", nullptr, &p.collapsed[1], !p.focus && p.panels[1].dock<2);
                if(ImGui::MenuItem("Reset workspace layout")) {p=world_workspace::Layout{}; p.Save(true);}
            }
            if(ImGui::MenuItem("Reset all panel layouts")) {
                panels::State()=panels::Layouts{};
                auto& p=world_workspace::Get(); p=world_workspace::Layout{}; p.Save(true);
            }
            if(!g_rpf9) {
                ImGui::Separator();
                const char* names[]={"Preview","Grid","Hex","File structure"};
                for(int i=0;i<4;i++) if(ImGui::MenuItem(names[i],nullptr,A.tab==i)) A.forceTab=i;
            }
            ImGui::EndMenu();
        }
        if (ImGui::BeginMenu("Tools")) {
            if (ImGui::MenuItem("Jobs")) background_jobs_ui::open();
            if (ImGui::MenuItem("Vehicle Porter Studio")) OpenVehiclePorter();
            if (ImGui::MenuItem("Command palette", "Ctrl+Shift+P")) g_commandPalette = true;
            if(ImGui::MenuItem("Texture Inspector")) RunCommand(commands::Id::Textures);
            if(ImGui::MenuItem("Model Materials and Skeleton")) RunCommand(commands::Id::Model);
            if(ImGui::MenuItem("Interior Editor")) RunCommand(commands::Id::Interiors);
            if(ImGui::MenuItem("Collision Editor")) RunCommand(commands::Id::Collision);
            if(ImGui::MenuItem("Animation workspace")) RunCommand(commands::Id::Animation);
            ImGui::EndMenu();
        }
        ui_theme::Menu();
        if (ImGui::BeginMenu("RPF9")) {
            if (ImGui::MenuItem("RPF9 archive browser", nullptr, g_rpf9 && !g_world && !g_model && !g_clothes && !g_vehicles)) { g_rpf9 = true; g_world = g_model = g_clothes = g_vehicles = false; }
            if (ImGui::MenuItem("World viewer", nullptr, g_world)) { g_rpf9 = true; g_world = true; g_model = g_clothes = g_vehicles = false; }
            if (ImGui::MenuItem("Model viewer", nullptr, g_model)) { g_rpf9 = g_model = true; g_world = g_clothes = g_vehicles = false; }
            if (ImGui::MenuItem("Vehicles", nullptr, g_vehicles)) { g_rpf9 = g_vehicles = true; g_world = g_model = g_clothes = false; }
            if (ImGui::MenuItem("Clothes", nullptr, g_clothes)) { g_rpf9 = g_clothes = true; g_world = g_model = g_vehicles = false; }
            ImGui::Separator();
            Rpf9MenuItems();
            ImGui::EndMenu();
        }
        if (ImGui::BeginMenu("Settings")) {
            Rpf9SettingsMenu();
            if(ImGui::BeginMenu("Discord Rich Presence")) {
                auto p=presence::Instance().GetPreferences();
                if(ImGui::MenuItem("Enable Rich Presence",nullptr,p.enabled)) {
                    p.enabled=!p.enabled; presence::Instance().SetPreferences(p);
                }
                bool changed=false;
                if(ImGui::MenuItem("Show current workspace",nullptr,p.workspace)) {p.workspace=!p.workspace;changed=true;}
                if(ImGui::MenuItem("Show selected asset",nullptr,p.asset)) {p.asset=!p.asset;changed=true;}
                if(ImGui::MenuItem("Show application version",nullptr,p.version)) {p.version=!p.version;changed=true;}
                if(ImGui::MenuItem("Show session timer",nullptr,p.timer)) {p.timer=!p.timer;changed=true;}
                if(ImGui::MenuItem("Show community links",nullptr,p.links)) {p.links=!p.links;changed=true;}
                if(changed) presence::Instance().SetPreferences(p);
                ImGui::Separator();
                if(ImGui::MenuItem("Artwork and connection details...")) presence_ui::Open()=true;
                ImGui::TextDisabled("%s",presence::Instance().Status());
                ImGui::EndMenu();
            }
            if(ImGui::MenuItem("Save Showroom Defaults")) Rpf9ShowroomCommand(7);
            if(ImGui::MenuItem("Load Showroom Defaults")) Rpf9ShowroomCommand(8);
            ImGui::EndMenu();
        }
        if (ImGui::BeginMenu("Help")) {
            if(ImGui::MenuItem("GitHub")) ShellExecuteW(g_hwnd,L"open",L"https://github.com/SUVYY101/VICEWALKER",nullptr,nullptr,SW_SHOWNORMAL);
            if(ImGui::MenuItem("Fluxer Community")) ShellExecuteW(g_hwnd,L"open",L"https://fluxer.com/channels/1587898844031483908/1587898844031483943",nullptr,nullptr,SW_SHOWNORMAL);
            ImGui::Separator();
            if(ImGui::MenuItem("Documentation")) OpenLocalDoc(L"README.md");
            if(ImGui::MenuItem("Changelog")) OpenLocalDoc(L"docs/CHANGELOG.md");
            if(ImGui::MenuItem("Known limitations")) OpenLocalDoc(L"docs/LIMITATIONS.md");
            if(ImGui::MenuItem("Keyboard shortcuts")) OpenLocalDoc(L"navigation");
            ImGui::Separator();
            if (ImGui::MenuItem("About ViceWalker")) AboutAlpha();
            if (ImGui::MenuItem("Export sanitized diagnostics...")) ExportAlphaDiagnostics();
            ImGui::TextColored(C_ACC, "ViceWalker 0.2.0-alpha");
            ImGui::TextColored(C_DIM, "Map, model and texture explorer. Unofficial: not connected to Rockstar Games or Take-Two.");
            ImGui::TextColored(C_DIM, "Contains no game files; needs your own copy of the game.");
            ImGui::Separator();
            ImGui::TextColored(C_DIM, "UI: Dear ImGui (MIT license)");
            ImGui::EndMenu();
        }
        const int loadingPercent=Rpf9LoadingPercent();
        const char* views[]={"TTPF textures","RPF9 archives","World","Model","Clothes","Vehicles","Animation","Media"};
        auto drawViews=[&]() {
            if(ImGui::MenuItem(views[0],nullptr,!g_rpf9 && !g_animation && !g_media)) RunCommand(commands::Id::Textures);
            if(ImGui::MenuItem(views[1],nullptr,g_rpf9 && !g_world && !g_model && !g_clothes && !g_vehicles)) RunCommand(commands::Id::Archives);
            if(ImGui::MenuItem(views[2],nullptr,g_world)) RunCommand(commands::Id::World);
            if(ImGui::MenuItem(views[3],nullptr,g_model)) RunCommand(commands::Id::Model);
            if(ImGui::MenuItem(views[5],nullptr,g_vehicles)) RunCommand(commands::Id::Vehicles);
            if(ImGui::MenuItem(views[4],nullptr,g_clothes)) RunCommand(commands::Id::Clothes);
            if(ImGui::MenuItem(views[6],nullptr,g_animation)) RunCommand(commands::Id::Animation);
            if(ImGui::MenuItem(views[7],nullptr,g_media)) RunCommand(commands::Id::Media);
        };
        float viewsWidth=0;
        for(const char* label:views)
            viewsWidth+=ImGui::CalcTextSize(label).x+2*ImGui::GetStyle().FramePadding.x;
        float start=ImGui::GetWindowWidth()-viewsWidth-ImGui::GetStyle().WindowPadding.x;
        if(start>ImGui::GetCursorPosX()+16) {
            toolbar_performance::Draw(start,loadingPercent);
            ImGui::SameLine(start);
            drawViews();
        } else if(ImGui::BeginMenu("Views")) {
            drawViews();
            ImGui::EndMenu();
        }
        ImGui::EndMenuBar();
    }

    if(!g_world && !io.WantTextInput && ImGui::IsKeyPressed(ImGuiKey_F11,false)) {
        auto& p=panels::State().Get(ActivePanels()); p.focus=!p.focus;
    }
    panels::Persist();
    CommandPalette(g_commandPalette);
    if(!projectMenuError.empty()) {ImGui::OpenPopup("Project error");}
    if(ImGui::BeginPopupModal("Project error",nullptr,ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::TextWrapped("%s",projectMenuError.c_str());
        if(ImGui::Button("Close")) {projectMenuError.clear(); ImGui::CloseCurrentPopup();}
        ImGui::EndPopup();
    }
    float statusH = ImGui::GetFrameHeight();

    float h = ImGui::GetContentRegionAvail().y - statusH - 4;

    Rpf9SettingsWindow();
    if(g_rpf9) {g_animation=false;g_media=false;}
    if(!g_media) MediaSuspend();
    if(g_media) { MediaDraw(g_dev,g_ctx,h); ImGui::End(); return; }
    if(!g_animation) clothes::SetPoseProvider({});
    if(g_animation) {
        NativeAnimationDraw(h);
        ImGui::Separator(); ImGui::TextUnformatted("Animation | Native clip channels");
        ImGui::End(); return;
    }
    if (g_rpf9) {
        if (g_modelRequest) { g_modelRequest = false; g_model = true; g_world = g_clothes = g_vehicles = false; }
        if (g_world) Rpf9WorldDraw(h); else if (g_model) Rpf9ModelDraw(h); else if (g_clothes) Rpf9ClothesDraw(h); else if (g_vehicles) Rpf9VehiclesDraw(h); else Rpf9Draw(h);
        ImGui::Separator();
        Rpf9StatusBar();
        ImGui::End();
        return;
    }
    auto& layout=panels::State().Get(panels::Workspace::Textures);
    auto widths=panels::Measure(layout,ImGui::GetContentRegionAvail().x);
    if(!layout.focus && panels::BeginSide("left",widths.left,h,layout,true)) {
    if (ImGui::Button("Open file")) AddPaths(OpenFilesDialog());
    ImGui::SameLine(); if (ImGui::Button("Open folder")) { auto f = PickFolderDialog(); if (!f.empty()) { RememberFolder(f); AddPaths({f}); } }
    DrawLeft();
    }
    if(!layout.focus) {panels::EndSide(); panels::Gap(layout,true);}

    float cw = panels::CenterWidth(layout,widths.right);
    ImGui::BeginChild("center", ImVec2(cw, h), ImGuiChildFlags_Borders, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
    if (ImGui::BeginTabBar("tabs")) {
        const char* n[4] = {"Preview", "Grid", "Hex", "File structure"};
        for (int i = 0; i < 4; i++) {
            ImGuiTabItemFlags f = A.forceTab == i ? ImGuiTabItemFlags_SetSelected : 0;
            if (ImGui::BeginTabItem(n[i], nullptr, f)) {
                A.tab = i;
                switch (i) { case 0: DrawPreview(); break; case 1: DrawGrid(); break; case 2: DrawHex(); break; case 3: DrawStruct(); break; }
                ImGui::EndTabItem();
            }
        }
        A.forceTab = -1;
        ImGui::EndTabBar();
    }
    ImGui::EndChild();
    if(!layout.focus) {
        panels::Gap(layout,false);
        if(panels::BeginSide("right",widths.right,h,layout,false)) DrawRight();
        panels::EndSide();
    }

    // durum çubuğu
    Archive* ar = CurArchive();
    ImGui::Separator();
    if (ar) {
        ImGui::TextColored(C_DIM, "%s   %s   %d textures   %d chunks (%d zlib, %d BCPack)   %d listed",
            A.files[A.cur]->name.c_str(), FmtBytes(ar->fileSize).c_str(), (int)ar->textures.size(), (int)ar->chunks.size(), ar->stats.zlib, ar->stats.other, (int)A.rows.size());
        if (!A.status.empty()) { ImGui::SameLine(0, 24); ImGui::TextColored(C_ACC, "%s", A.status.c_str()); }
    } else ImGui::TextColored(C_DIM, "%s", A.status.empty() ? "Ready" : A.status.c_str());
    ImGui::End();
}

// ============================================================ tema
static void ApplyStyle(float scale) {
    ImGuiStyle& s = ImGui::GetStyle();
    ImGui::StyleColorsDark();
    s.WindowPadding = ImVec2(10, 8); s.FramePadding = ImVec2(8, 4); s.ItemSpacing = ImVec2(8, 6); s.CellPadding = ImVec2(5, 2);
    s.FrameRounding = 4; s.ChildRounding = 4; s.PopupRounding = 4; s.TabRounding = 4; s.ScrollbarRounding = 6; s.GrabRounding = 4;
    s.ScrollbarSize = 13; s.ChildBorderSize = 1; s.SeparatorTextBorderSize = 1; s.SeparatorTextPadding = ImVec2(0, 3);
    ImVec4* c = s.Colors;
    auto rgb = [](int r, int g, int b, float a = 1) { return ImVec4(r / 255.f, g / 255.f, b / 255.f, a); };
    c[ImGuiCol_WindowBg] = rgb(20, 22, 26); c[ImGuiCol_ChildBg] = rgb(27, 30, 36); c[ImGuiCol_PopupBg] = rgb(30, 33, 40);
    c[ImGuiCol_MenuBarBg] = rgb(27, 30, 36); c[ImGuiCol_Border] = rgb(46, 51, 60); c[ImGuiCol_Separator] = rgb(46, 51, 60);
    c[ImGuiCol_Text] = rgb(215, 219, 226); c[ImGuiCol_TextDisabled] = rgb(110, 116, 126);
    c[ImGuiCol_FrameBg] = rgb(15, 17, 20); c[ImGuiCol_FrameBgHovered] = rgb(32, 40, 52); c[ImGuiCol_FrameBgActive] = rgb(38, 50, 66);
    c[ImGuiCol_Button] = rgb(34, 38, 45); c[ImGuiCol_ButtonHovered] = rgb(42, 58, 80); c[ImGuiCol_ButtonActive] = rgb(47, 111, 184);
    c[ImGuiCol_Header] = rgb(38, 64, 95); c[ImGuiCol_HeaderHovered] = rgb(34, 46, 62); c[ImGuiCol_HeaderActive] = rgb(47, 111, 184);
    c[ImGuiCol_Tab] = rgb(27, 30, 36); c[ImGuiCol_TabHovered] = rgb(42, 58, 80); c[ImGuiCol_TabSelected] = rgb(38, 64, 95);
    c[ImGuiCol_TabSelectedOverline] = rgb(78, 161, 255);
    c[ImGuiCol_TableHeaderBg] = rgb(30, 33, 40); c[ImGuiCol_TableRowBgAlt] = rgb(255, 255, 255, 0.025f);
    c[ImGuiCol_TableBorderStrong] = rgb(46, 51, 60); c[ImGuiCol_TableBorderLight] = rgb(38, 42, 49);
    c[ImGuiCol_CheckMark] = rgb(78, 161, 255); c[ImGuiCol_SliderGrab] = rgb(78, 161, 255); c[ImGuiCol_PlotHistogram] = rgb(78, 161, 255);
    c[ImGuiCol_ScrollbarBg] = rgb(20, 22, 26); c[ImGuiCol_ScrollbarGrab] = rgb(52, 57, 66);
    s.ScaleAllSizes(scale);
    s.FontScaleDpi = scale;
}

// ============================================================ test: ekran görüntüsü alma (--capture)
static bool CaptureBackbuffer(const std::wstring& path) {
    ID3D11Texture2D* bb = nullptr;
    if (!g_swap || !g_dev || !g_ctx || FAILED(g_swap->GetBuffer(0, IID_PPV_ARGS(&bb))) || !bb) return false;
    D3D11_TEXTURE2D_DESC d; bb->GetDesc(&d);
    d.Usage = D3D11_USAGE_STAGING; d.BindFlags = 0; d.CPUAccessFlags = D3D11_CPU_ACCESS_READ; d.MiscFlags = 0;
    ID3D11Texture2D* st = nullptr;
    if (FAILED(g_dev->CreateTexture2D(&d, nullptr, &st)) || !st) { bb->Release(); return false; }
    g_ctx->CopyResource(st, bb);
    D3D11_MAPPED_SUBRESOURCE m;
    bool saved = false;
    if (SUCCEEDED(g_ctx->Map(st, 0, D3D11_MAP_READ, 0, &m))) {
        std::vector<uint8_t> px((size_t)d.Width * d.Height * 4);
        for (UINT y = 0; y < d.Height; y++) memcpy(&px[(size_t)y * d.Width * 4], (uint8_t*)m.pData + (size_t)y * m.RowPitch, d.Width * 4);
        for (size_t i = 3; i < px.size(); i += 4) px[i] = 255;
        g_ctx->Unmap(st, 0);
        saved = SavePNG(path, d.Width, d.Height, px.data());
    }
    st->Release(); bb->Release();
    return saved;
}

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND, UINT, WPARAM, LPARAM);
static LRESULT WINAPI WndProc(HWND h, UINT msg, WPARAM wp, LPARAM lp) {
    if (ImGui_ImplWin32_WndProcHandler(h, msg, wp, lp)) return true;
    switch (msg) {
    case WM_SIZE: if (wp == SIZE_MINIMIZED) return 0; g_resizeW = LOWORD(lp); g_resizeH = HIWORD(lp); return 0;
    case WM_SYSCOMMAND: if ((wp & 0xfff0) == SC_KEYMENU) return 0; break;
    case WM_DROPFILES: {
        HDROP d = (HDROP)wp; UINT n = DragQueryFileW(d, 0xFFFFFFFF, nullptr, 0);
        for (UINT i = 0; i < n; i++) { wchar_t p[MAX_PATH * 4]; DragQueryFileW(d, i, p, MAX_PATH * 4); g_dropped.push_back(p); }
        DragFinish(d); return 0;
    }
    case WM_DESTROY: PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(h, msg, wp, lp);
}

// A crash leaves a note beside the program: what, and where in which module (offsets into LeonidaWalker.map). Names of files only, no folders
static LONG WINAPI Crashed(EXCEPTION_POINTERS*) {
    // Avoid filesystem operations and allocation while the process is corrupt.
    OutputDebugStringW(L"ViceWalker terminated with an unhandled exception.\n");
    return EXCEPTION_CONTINUE_SEARCH;
}

int WINAPI wWinMain(HINSTANCE hInst, HINSTANCE, PWSTR, int) {
    SetUnhandledExceptionFilter(Crashed);
    if (getenv("TTPF_CRASH")) *(volatile int*)16 = 1;      // testing aid
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    ImGui_ImplWin32_EnableDpiAwareness();
    float scale = ImGui_ImplWin32_GetDpiScaleForMonitor(MonitorFromPoint(POINT{0, 0}, MONITOR_DEFAULTTOPRIMARY));

    // komut satırı: dosyalar/klasörler + test seçenekleri
    int argc; wchar_t** argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    std::vector<std::wstring> openPaths; int argSel = -1, argTab = -1, argMip = -1, argScreen = 0, argW = 0, argH = 0; bool argFind = false, argDx11 = false, captureWhileLoading=false; std::wstring capture; int captureFrames = 90; std::vector<std::pair<std::wstring, std::wstring>> shots; size_t shot = 0;
    std::wstring rpf9Open, rpf9Tab, worldTile, worldCam; int rpf9Lod = 0; bool world = false;
    std::wstring clothesOf, clothesOutfit, clothesWear, clothesCam, clothesSave; std::wstring modelName, modelCam, modelSign; int modelLod = 0; bool modelStandins = false;
    for (int i = 1; i < argc; i++) {
        std::wstring a = argv[i];
        if(a==L"--inspector-gpu-smoke" && i+2<argc) {
            openPaths.push_back(argv[++i]); inspectorGpuReport=argv[++i]; continue;
        }
        if(a==L"--export-dds" && i+3<argc) {
            try {
                auto ar=Archive::Open(argv[i+1]); int idx=_wtoi(argv[i+2]);
                if(idx<0 || idx>=(int)ar->textures.size()) return 2;
                auto bytes=BuildDDS(ar.get(),ar->textures[idx]);
                std::ofstream out(fs::path(argv[i+3]),std::ios::binary|std::ios::trunc);
                out.write((const char*)bytes.data(),(std::streamsize)bytes.size()); out.close();
                return out?0:1;
            } catch(...) { return 1; }
        }
        if(a==L"--inspector-hdr-smoke" && i+3<argc) {
            std::ofstream report(fs::path(argv[i+3]),std::ios::binary);
            try {
                auto ar=Archive::Open(argv[i+1]); int idx=_wtoi(argv[i+2]);
                if(idx<0 || idx>=(int)ar->textures.size() || ar->textures[idx].guess!=Codec::BC6H)
                    throw std::runtime_error("Expected BC6H texture");
                DecodeOptions o; o.normalZ=false; A.img=ar->DecodeMip(ar->textures[idx],0,o);
#ifdef TTPF_HAVE_BCPACK
                size_t n=(size_t)A.img.width*A.img.height; A.hdr.resize(n*3);
                if(bcpack_bc6h_half(A.img.blocks.data(),A.img.blocks.size(),(A.img.width+3)/4,(A.img.height+3)/4,
                    A.img.width,A.img.height,ar->textures[idx].dxgi==96,A.hdr.data(),A.hdr.size())!=0)
                    throw std::runtime_error("HDR decode failed");
                auto before=BuildDDS(ar.get(),ar->textures[idx]); size_t changed=0;
                for(size_t p=0;p<n;p++) {
                    uint8_t low[4],high[4]; A.exposure=-4; PreviewSample(p,low); A.exposure=4; PreviewSample(p,high);
                    if(memcmp(low,high,3)) changed++;
                }
                auto after=BuildDDS(ar.get(),ar->textures[idx]);
                report<<"changed_pixels="<<changed<<" unchanged_dds="<<(before==after)<<"\n";
                return changed && before==after?0:1;
#else
                throw std::runtime_error("BCPack bridge unavailable");
#endif
            } catch(const std::exception& e) { report<<"FAIL "<<e.what()<<"\n"; return 1; }
        }
        if(a==L"--inspector-navigation" && i+4<argc) {
            std::ofstream report(fs::path(argv[i+4]),std::ios::binary);
            try {
                auto source=Archive::Open(argv[i+2]); int idx=_wtoi(argv[i+3]);
                if(idx<0 || idx>=(int)source->textures.size() || !source->textures[idx].hash)
                    throw std::runtime_error("Expected indexed texture hash");
                uint64_t hash=source->textures[idx].hash;
                atlas::Start(argv[i+1]); DWORD start=GetTickCount();
                while(atlas::state()==atlas::Scanning && GetTickCount()-start<120000) Sleep(25);
                bool ok=atlas::state()==atlas::Ready;
                for(const char* context:{"Vehicles","Clothes","Model"}) {
                    bool pass=ok && RequestTextureInspector(hash,context,"test shader","test slot");
                    if(pass) { ProcessInspectorRequest(); pass=CurArchive() && A.sel>=0 &&
                        CurArchive()->textures[A.sel].hash==hash && activeModel==context; }
                    report<<context<<"="<<(pass?"PASS":"FAIL")<<"\n"; ok &= pass;
                }
                atlas::Shutdown(); return ok?0:1;
            } catch(const std::exception& e) { atlas::Shutdown(); report<<"FAIL "<<e.what()<<"\n"; return 1; }
        }
        if(a==L"--inspector-smoke" && i+2<argc) {
            std::ofstream report(fs::path(argv[i+2]),std::ios::binary);
            try {
                AddPaths({argv[i+1]}); auto* ar=CurArchive();
                if(!ar) throw std::runtime_error("Cannot open archive");
                std::vector<int> ids;
                for(auto& t:ar->textures) if(t.supported && t.width>=64 && t.height>=64 && t.width<=1024 && t.height<=1024) {
                    ids.push_back(t.index); if(ids.size()==4) break;
                }
                if(ids.size()<2) throw std::runtime_error("Not enough supported textures");
                A.previewWorker=std::thread(PreviewLoop);
                for(int n=0;n<40;n++) { SelectTex(ids[n%ids.size()]); Sleep(2); }
                DWORD start=GetTickCount(); bool ready=false;
                while(GetTickCount()-start<60000) {
                    PumpPreview(); if(A.hasImg || !A.err.empty()) { ready=true; break; } Sleep(10);
                }
                int last=ids.back(); DecodeOptions opt; opt.normalZ=false;
                auto expected=ar->DecodeMip(ar->textures[last],0,opt);
                bool same=ready && A.sel==last && A.img.rgba==expected.rgba && A.img.blocks==expected.blocks;
                report<<"rapid_switch="<<(same?"PASS":"FAIL")<<" final="<<A.sel<<" expected="<<last<<"\n";
                auto before=BuildDDS(ar,ar->textures[last]);
                A.exposure=4; auto after=BuildDDS(ar,ar->textures[last]);
                bool identical=before==after;
                report<<"dds_preview_independence="<<(identical?"PASS":"FAIL")<<" bytes="<<before.size()<<"\n";
                { std::lock_guard<std::mutex> l(A.previewMutex); A.previewQuit=true; } A.previewCv.notify_all();
                A.previewWorker.join();
                ResetThumbs();
                bool released=A.img.rgba.capacity()==0 && A.img.blocks.capacity()==0 && A.hdr.capacity()==0;
                report<<"preview_cpu_buffers_released="<<(released?"PASS":"FAIL")<<"\n";
                return same && identical && released?0:1;
            } catch(const std::exception& e) {
                report<<"FAIL "<<e.what()<<"\n";
                { std::lock_guard<std::mutex> l(A.previewMutex); A.previewQuit=true; } A.previewCv.notify_all();
                if(A.previewWorker.joinable()) A.previewWorker.join();
                return 1;
            }
        }
        if (a == L"--select" && i + 1 < argc) argSel = _wtoi(argv[++i]);
        else if (a == L"--mip" && i + 1 < argc) argMip = _wtoi(argv[++i]);
        else if (a == L"--tab" && i + 1 < argc) { std::wstring t = argv[++i]; argTab = t == L"grid" ? 1 : t == L"hex" ? 2 : t == L"struct" ? 3 : 0; }
        else if (a == L"--capture" && i + 1 < argc) capture = argv[++i];
        else if (a == L"--porter-preview" && i + 1 < argc) {
            porter_ui::state().visible=true;
            porter_ui::state().demo=true;
            porter_ui::start(std::filesystem::path(argv[++i]));
        }
        else if(a==L"--porter-wire") porter_showroom::state().wire=true;
        else if(a==L"--porter-demo-edit") porter_ui::state().demoEdit=true;
        else if(a==L"--porter-components") porter_ui::state().demoTab=1;
        else if(a==L"--porter-collision") {porter_ui::state().demoTab=2; porter_ui::state().demoCollision=true;}
        else if (a == L"--shots" && i + 1 < argc) {
            // testing aid: more captures of the same world after --capture; a text file, "<png path>|<camera>" per line
            std::wifstream f(argv[++i]); std::wstring l;
            while (std::getline(f, l)) if (size_t bar = l.find(L'|'); bar != std::wstring::npos) shots.push_back({l.substr(0, bar), l.substr(bar + 1)});
        }
        else if (a == L"--capture-while-loading") captureWhileLoading=true;
        else if (a == L"--jobs") background_jobs_ui::open();
        else if (a == L"--frames" && i + 1 < argc) captureFrames = _wtoi(argv[++i]);
        else if (a == L"--find") argFind = true;
        else if (a == L"--dx11") argDx11 = true;
        else if (a == L"--load-threads" && i + 1 < argc) { extern int g_loadThreadsArg; g_loadThreadsArg = _wtoi(argv[++i]); }
        else if (a == L"--command-palette") g_commandPalette = true;
        else if (a == L"--rpf9") g_rpf9 = true;
        else if (a == L"--rpf9-open" && i + 1 < argc) { g_rpf9 = true; rpf9Open = argv[++i]; }
        else if (a == L"--rpf9-tab" && i + 1 < argc) rpf9Tab = argv[++i];
        else if (a == L"--rpf9-lod" && i + 1 < argc) rpf9Lod = _wtoi(argv[++i]);
        else if (a == L"--model") { g_rpf9 = g_model = true; if (i + 1 < argc && argv[i + 1][0] != L'-') modelName = argv[++i]; }
        else if (a == L"--media-play") { MediaAutoplay(); }
          else if (a == L"--media") { MediaActivate(); }
          else if (a == L"--media-file" && i+1<argc) { MediaActivate(); MediaOpenFile(std::filesystem::path(argv[++i]).u8string()); }
        else if (a == L"--media-archive" && i+1<argc) {MediaActivate();MediaSelectArchive(std::filesystem::path(argv[++i]).u8string());}
        else if (a == L"--media-grid") {MediaActivate();MediaGridPreview();}
        else if (a == L"--media-fullscreen") {MediaActivate();MediaFullscreenPreview();}
        else if (a == L"--media-test-export" && i+2<argc) {
            std::wstring folder=argv[++i];bool mp4=std::wstring(argv[++i])==L"mp4";MediaTestExport(folder,mp4);
        }
        else if (a == L"--animation-autoload") { g_animation=true; g_rpf9=g_world=g_model=g_clothes=g_vehicles=false; NativeAnimationAutoload(); }
        else if (a == L"--animation") { g_animation=true; g_rpf9=g_world=g_model=g_clothes=g_vehicles=false; }
        else if (a == L"--vehicles") { g_rpf9 = g_vehicles = true; }
        else if (a == L"--clothes") { g_rpf9 = g_clothes = true; if (i + 1 < argc && argv[i + 1][0] != L'-') clothesOf = argv[++i]; }      // lucia, jason or a kit file's name
        else if (a == L"--clothes-outfit" && i + 1 < argc) clothesOutfit = argv[++i];
        else if (a == L"--clothes-wear" && i + 1 < argc) clothesWear = argv[++i];                    // models, with commas; "#3" after one: its fourth colour
        else if (a == L"--clothes-cam" && i + 1 < argc) clothesCam = argv[++i];                      // yaw, pitch, distance, x, y, z
        else if (a == L"--clothes-save" && i + 1 < argc) clothesSave = argv[++i];
        else if (a == L"--model-lod" && i + 1 < argc) modelLod = _wtoi(argv[++i]);
        else if (a == L"--model-cam" && i + 1 < argc) modelCam = argv[++i];
        else if (a == L"--model-standins") modelStandins = true;
        else if (a == L"--sign" && i + 1 < argc) modelSign = argv[++i];
        else if (a == L"--world") { g_rpf9 = g_world = world = true; }
        else if (a == L"--world-tile" && i + 1 < argc) { g_rpf9 = g_world = world = true; worldTile = argv[++i]; }
        else if (a == L"--world-cam" && i + 1 < argc) { g_rpf9 = g_world = world = true; worldCam = argv[++i]; }
        else if (a == L"--export-png" && i + 3 < argc) {
            // Test: bir dokunun mip 0'ını PNG olarak yazar (dosya, doku numarası, çıktı)
            try {
                auto ar = Archive::Open(argv[i + 1]); int idx = _wtoi(argv[i + 2]);
                if (idx < 0 || idx >= (int)ar->textures.size()) return 2;
                DecodeOptions o; o.normalZ = false;
                if (i + 4 < argc && iswdigit(argv[i + 4][0])) o.slice = _wtoi(argv[i + 4]);   // array layer
                Decoded d = ar->DecodeMip(ar->textures[idx], getenv("TTPF_MIP") ? atoi(getenv("TTPF_MIP")) : 0, o);
                return SavePNG(argv[i + 3], d.width, d.height, d.rgba.data()) ? 0 : 3;
            } catch (...) { return 4; }
        }
        else if (a == L"--animation-check" && i + 3 < argc) return NativeAnimationCheck(argv[i+1],NativeMeshes::TocDir(),argv[i+2],argv[i+3]);
        else if (a == L"--native-world" && i + 3 < argc) {      // <game> <names.tsv> <folder> [round]: makes the whole map's index there; round: four decimals, as the Python scripts
            pres::g_round = i + 4 < argc && !wcscmp(argv[i + 4], L"round");
            try { return world_index::BuildGeneration({argv[i + 1], NativeMeshes::TocDir(), argv[i + 2], argv[i + 3]}).ok ? 0 : 1; } catch (const std::exception&) { return 1; }
        }
        else if (a == L"--native-files" && i + 3 < argc) {      // <game> <names.tsv> <file>: every encrypted member read here, with a checksum; the weathers and modifiers
            std::ofstream o(argv[i + 3], std::ios::binary);
            try {
                rpf9::Archives f; f.Open(argv[i + 1], NativeMeshes::TocDir());
                std::vector<int> all{-1}; for (int v = 0; v < 256; v++) all.push_back(v);
                for (auto& r : f.All(all, argv[i + 2])) if (r.e.crypt) {
                    o << r.path << "\t" << r.e.offset << "\t";
                    try { const auto d = f.Read(r.archive(), r.e); uint32_t h = 2166136261u; for (uint8_t b : d) h = (h ^ b) * 16777619u; o << d.size() << "\t" << h << "\n"; } catch (std::exception& e) { o << "error " << e.what() << "\n"; }
                }
                std::string t; json::Write(timecycle_files::Weathers(f, argv[i + 2]), t); o << "WEATHERS\t" << t << "\n"; t.clear();
                std::vector<uint32_t> want; if (const char* w = getenv("TTPF_MODS")) for (const char* p = w; *p;) { char* e; want.push_back(strtoul(p, &e, 10)); p = *e ? e + 1 : e; }
                json::Write(timecycle_files::Modifiers(f, argv[i + 2], want), t); o << "MODS\t" << t << "\n"; return 0;
            } catch (std::exception& e) { o << "FAILED\t" << e.what() << "\n"; return 1; }
        }
        else if ((a==L"--import-decoded-toc" && i+5<argc) || (a==L"--check-decoded-toc" && i+4<argc)) {
            bool importing=a==L"--import-decoded-toc";
            std::ofstream out(fs::path(argv[i+(importing?5:4)]),std::ios::binary);
            try {
                rpf9::Archives archives; archives.Open(argv[i+1],NativeMeshes::TocDir());
                std::string archive=ttpf::Utf8(argv[i+2]);
                uint64_t base=_wcstoui64(argv[i+3],nullptr,16);
                if(importing) archives.ImportDecodedColumns(archive,base,argv[i+4]);
                auto s=archives.InspectColumns(archive,base);
                out<<"entries="<<s.entries<<" names64="<<s.names<<" joaat32="<<s.joaats
                   <<" ambiguousNames="<<s.ambiguousNames<<" ambiguousJoaats="<<s.ambiguousJoaats<<"\n";
            } catch(const std::exception& e) { out<<"Error: "<<e.what()<<"\n"; return 1; }
            return out?0:1;
        }
        else if (a == L"--vehicle-material-check" && i + 2 < argc) {
            const std::filesystem::path openvi = getenv("OPENVI_DIR") ? _wgetenv(L"OPENVI_DIR") : L"../OpenVI", home = _wgetenv(L"USERPROFILE");
            world_index::Paths paths{argv[i+1],NativeMeshes::TocDir(),(openvi / L"data" / L"rpf9_names.tsv").wstring(),(home / L".cache" / L"openvi" / L"world").wstring()};
            std::ofstream out(std::filesystem::path(argv[i+2]),std::ios::binary);
            try {
                rpf9::Archives archives; archives.Open(paths.game,paths.toc);
                special::Special metadata(archives,paths);
                for(const char* name:{"carbonizzare","buffalo6","toros","akane","coquette4","italirsx"}) {
                    auto m=metadata.Materials(name);
                    out<<name<<": "<<m->status<<" variation="<<std::hex<<m->variation<<std::dec<<" tables="<<m->tables.size()<<"\n";
                    for(size_t t=0;t<m->tables.size();++t) {
                        size_t resolved=0, paint=0, fixed=0;
                        for(auto& slot:m->tables[t]) { resolved+=slot.found; paint+=slot.found && slot.kind==1; fixed+=slot.found && slot.kind==3; }
                        out<<"  table "<<t<<" slots="<<m->tables[t].size()<<" resolved="<<resolved<<" kind1="<<paint<<" kind3="<<fixed<<"\n";
                    }
                }
            } catch(const std::exception& e) { out<<"Error: "<<e.what()<<"\n"; return 1; }
            return out?0:1;
        }
        else if ((a == L"--native-check" || a == L"--service-check") && i + 3 < argc) {      // <game> <list> <folder> [threads]
            const std::filesystem::path openvi = getenv("OPENVI_DIR") ? _wgetenv(L"OPENVI_DIR") : L"../OpenVI", home = _wgetenv(L"USERPROFILE");
            return (a == L"--native-check" ? NativeCheck : ServiceCheck)({argv[i + 1], NativeMeshes::TocDir(), (openvi / L"data" / L"rpf9_names.tsv").wstring(), (home / L".cache" / L"openvi" / L"world").wstring()}, argv[i + 2], argv[i + 3], i + 4 < argc ? _wtoi(argv[i + 4]) : 8);
        }
        else if (a == L"--check-chunks" && i + 2 < argc) {
            // Test: dosyadaki sıkıştırılmış her parçayı açmayı dener, sonucu bir metin dosyasına yazar
            std::wstring in = argv[i + 1], outp = argv[i + 2];
            std::ofstream out{fs::path(outp)};
            try {
                auto ar = Archive::Open(in);
                std::map<std::string, std::pair<int, int>> res; std::map<std::string, std::string> firstErr;
                for (auto& c : ar->chunks) {
                    std::string k = ChunkCodecName(c.flags);
                    try { auto d = ar->ReadChunk(c.id); if (d->size() != c.vlen) throw std::runtime_error("size " + std::to_string(d->size())); res[k].first++; }
                    catch (std::exception& e) { res[k].second++; if (!firstErr.count(k)) firstErr[k] = "chunk " + std::to_string(c.id) + ": " + e.what(); }
                }
                for (auto& [k, v] : res) out << k << ": " << v.first << " ok, " << v.second << " failed" << (firstErr.count(k) ? "  (first error: " + firstErr[k] + ")" : "") << "\n";
            } catch (std::exception& e) { out << "ERROR: " << e.what() << "\n"; }
            return 0;
        }
        else if (a == L"--screen" && i + 1 < argc) argScreen = _wtoi(argv[++i]);
        else if (a == L"--size" && i + 1 < argc) { swscanf_s(argv[++i], L"%dx%d", &argW, &argH); }
        else openPaths.push_back(a);
    }
    LocalFree(argv);

    wchar_t exe[MAX_PATH]; GetModuleFileNameW(nullptr, exe, MAX_PATH);
    A.patternsFile = (fs::path(exe).parent_path() / L"ttpf_patterns.txt").wstring();
    LearnLoad(A.patternsFile);
    Rpf9Init(fs::path(exe).parent_path().wstring());
    presence::Instance().Start(fs::path(exe).parent_path()/L"vicewalker_presence.ini");
    // Start in the lightweight texture workspace on a clean installation.
    // Opening the world requires an explicitly selected game folder.
    if (!rpf9Open.empty() || !rpf9Tab.empty()) Rpf9CommandLine(rpf9Open, rpf9Tab, rpf9Lod);
    if (world) { g_model = false; Rpf9WorldCommandLine(worldTile, worldCam); }
    if (g_clothes || !clothesOf.empty()) clothes::CommandLine(clothesOf, clothesOutfit, clothesWear, clothesCam, clothesSave);
    if (g_model) Rpf9ModelCommandLine(modelName, modelLod, modelCam, modelSign, modelStandins);

    WNDCLASSEXW wc = {sizeof wc, CS_CLASSDC, WndProc, 0, 0, hInst, LoadIconW(hInst, MAKEINTRESOURCEW(101)), LoadCursor(nullptr, IDC_ARROW), nullptr, nullptr, L"LeonidaWalker", nullptr};
    RegisterClassExW(&wc);
    int W = argW ? argW : (int)(1500 * scale), H = argH ? argH : (int)(900 * scale);
    RECT work; SystemParametersInfoW(SPI_GETWORKAREA, 0, &work, 0);
    if (!argScreen) argScreen = Rpf9Screen();
    if (argScreen > 1) {                                      // 2 ..: the screens that are not the main one, from left to right
        std::vector<RECT> other; EnumDisplayMonitors(nullptr, nullptr, [](HMONITOR m, HDC, LPRECT, LPARAM o) -> BOOL { MONITORINFO i = {sizeof i}; if (GetMonitorInfoW(m, &i) && !(i.dwFlags & MONITORINFOF_PRIMARY)) ((std::vector<RECT>*)o)->push_back(i.rcWork); return TRUE; }, (LPARAM)&other);
        std::sort(other.begin(), other.end(), [](auto& a, auto& b) { return a.left < b.left; }); if (argScreen - 2 < (int)other.size()) { work = other[argScreen - 2]; scale = ImGui_ImplWin32_GetDpiScaleForMonitor(MonitorFromRect(&work, MONITOR_DEFAULTTONEAREST)); }
    }
    int workW = work.right - work.left, workH = work.bottom - work.top;
    bool fill = !argW || W >= workW || H >= workH;            // no --size, or one the screen cannot hold: maximized
    int X = work.left + std::max(0, (workW - W) / 2), Y = work.top + std::max(0, (workH - H) / 2);   // else centred
    g_hwnd = CreateWindowW(wc.lpszClassName, L"ViceWalker", WS_OVERLAPPEDWINDOW, X, Y, std::min(W, workW), std::min(H, workH),
                           nullptr, nullptr, hInst, nullptr);
    if (!CreateDevice(g_hwnd, !argDx11)) { CleanupDevice(); MessageBoxW(nullptr, L"Could not initialize Direct3D.", L"ViceWalker", MB_ICONERROR); return 1; }
    DragAcceptFiles(g_hwnd, TRUE);
    ShowWindow(g_hwnd, fill ? SW_SHOWMAXIMIZED : SW_SHOWNORMAL); UpdateWindow(g_hwnd);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    ApplyStyle(scale);
    ImGui::GetStyle().FontSizeBase = 15.0f;
    ui_theme::Get().Init();
    ImGui_ImplWin32_Init(g_hwnd);
    ImGui_ImplDX11_Init(g_dev, g_ctx);
    wchar_t windowsDir[MAX_PATH] = {};
    GetWindowsDirectoryW(windowsDir, MAX_PATH);
    auto fontDir = fs::path(windowsDir) / L"Fonts";
    auto uiFont = fontDir / L"segoeui.ttf", monoFont = fontDir / L"consola.ttf";
    if (fs::exists(uiFont)) io.Fonts->AddFontFromFileTTF(uiFont.u8string().c_str());
    else io.Fonts->AddFontDefault();
    if (fs::exists(monoFont)) A.mono = io.Fonts->AddFontFromFileTTF(monoFont.u8string().c_str());

    A.worker = std::thread(WorkerLoop);
    A.previewWorker = std::thread(PreviewLoop);
    if (!openPaths.empty()) AddPaths(openPaths);
    if (argSel >= 0 && CurArchive() && argSel < (int)CurArchive()->textures.size()) {
        SelectTex(argSel);
        if (argMip > 0) { A.mipSel = argMip; DecodeCurrent(true); }
    }
    if (argTab >= 0) A.forceTab = argTab;
    if (argFind) StartFind();

    int frame = 0, liveCaptureFrame=0;
    bool done = false;
    int exitCode = 0;
    while (!done) {
        MSG msg;
        while (PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE)) { TranslateMessage(&msg); DispatchMessage(&msg); if (msg.message == WM_QUIT) done = true; }
        if (done) break;
        if (g_occluded && g_swap->Present(0, DXGI_PRESENT_TEST) == DXGI_STATUS_OCCLUDED) { Sleep(10); continue; }
        g_occluded = false;
        if (g_resizeW && g_resizeH) { CleanupRT(); g_swap->ResizeBuffers(0, g_resizeW, g_resizeH, DXGI_FORMAT_UNKNOWN, 0); g_resizeW = g_resizeH = 0; CreateRT(); }
        LARGE_INTEGER tk[5], tf; QueryPerformanceFrequency(&tf); QueryPerformanceCounter(&tk[0]);
        Perf::Get().Begin(g_dev, g_ctx);
        QueryPerformanceCounter(&tk[1]);

        ImGui_ImplDX11_NewFrame(); ImGui_ImplWin32_NewFrame();
        // testing aid: TTPF_FILM=<pictures a second>: each of --shots is the next picture of a film. Drawn a few times (the clouds and the
        // fading models need that), and time stands still while something loads
        static const float film = getenv("TTPF_FILM") ? (float)atof(getenv("TTPF_FILM")) : 0; const int kTakes = 6; static bool rolling = false;
        if (film > 0 && rolling) ImGui::GetIO().DeltaTime = frame >= captureFrames - kTakes ? 1 / film / kTakes : 1e-5f;
        ImGui::NewFrame();
        InspectorGpuSmoke();
        DrawFrame();
        ui_theme::DrawSettings();
        DrawHelpWindow();

        presence_ui::Draw();
        static ULONGLONG presenceTick=0;
        const auto tick=GetTickCount64();
        if(tick-presenceTick>=500) {
            presenceTick=tick;
            auto activity=Rpf9Presence(g_world,g_vehicles,g_model);
            if(g_animation) activity={presence::Workspace::Idle,{}};
            else if(g_clothes) activity={presence::Workspace::Clothes,{}};
            else if(!g_world && !g_vehicles && !g_model)
                activity={g_rpf9?presence::Workspace::Archives:presence::Workspace::Textures,{}};
            presence::Instance().Update(activity);
        }
        QueryPerformanceCounter(&tk[2]);
        PERF("after");
        porter_ui::draw();
        background_jobs_ui::draw();
        ImGui::Render();
        const float clear[4] = {0.08f, 0.09f, 0.1f, 1};
        g_ctx->OMSetRenderTargets(1, &g_rtv, nullptr); g_ctx->ClearRenderTargetView(g_rtv, clear);
        ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
        PERF("ui-draw");
        if (Rpf9SunBench()) done = true;
        if (std::wstring lapse = Rpf9Lapse(); !lapse.empty()) CaptureBackbuffer(lapse);
        static const int asked = getenv("TTPF_QUIET") ? atoi(getenv("TTPF_QUIET")) : 20; const int quiet = rolling ? kTakes : asked;      // testing aid: frames drawn once all is loaded
        if (g_animation && (NativeAnimationBusy() || clothes::Busy())) frame = std::min(frame, captureFrames - quiet);
        if (g_rpf9 && Rpf9Busy()) frame = std::min(frame, captureFrames - quiet);    // until all has been read
        if(porter_ui::state().job.valid()) frame=0;
        if(!capture.empty() && porter_ui::state().demo && porter_ui::state().project &&
           !porter_showroom::state().installed) frame=0;
        if (!capture.empty() && (captureWhileLoading ? ++liveCaptureFrame >= captureFrames : ++frame >= captureFrames) && !A.finding) {
            if (!CaptureBackbuffer(capture)) {
                OutputDebugStringW(L"ViceWalker could not capture the backbuffer.\n");
                exitCode = 2;
                done = true;
            }
            if (shot < shots.size()) { capture = shots[shot].first; Rpf9WorldMoveTo(shots[shot++].second); frame = std::max(0, captureFrames - 90); if (film > 0) { rolling = true; frame = captureFrames - kTakes; } }
            else done = true;
        }
        QueryPerformanceCounter(&tk[3]);
        PERF("imgui"); Perf::Get().EndGpu();
        LARGE_INTEGER beforePresent; QueryPerformanceCounter(&beforePresent);
        HRESULT hr = g_swap->Present(1, 0);
        Perf::Get().Mark("present", false);
        QueryPerformanceCounter(&tk[4]);
        stage_trace::frame((beforePresent.QuadPart-tk[0].QuadPart)*1000.0/tf.QuadPart,(tk[4].QuadPart-beforePresent.QuadPart)*1000.0/tf.QuadPart);
        static FILE* lap = getenv("TTPF_FRAMES") ? fopen(getenv("TTPF_FRAMES"), "w") : nullptr;      // testing aid: slow frames, in ms
        static const bool every = getenv("TTPF_FRAMES_ALL") != nullptr;
        if (lap && (every || (tk[4].QuadPart - tk[0].QuadPart) * 10 > tf.QuadPart * 3)) {
            auto ms = [&](int a) { return (tk[a + 1].QuadPart - tk[a].QuadPart) * 1000.0 / tf.QuadPart; };
            fprintf(lap, "begin %.0f  frame %.0f  render %.0f  present %.0f  textures %d (%.1f MB)  models %d (%.1f MB)  freed %d ", ms(0), ms(1), ms(2), ms(3),
                    g_made.textures, g_made.texBytes / 1048576.0, g_made.models, g_made.modelBytes / 1048576.0, g_made.freed);
            for (auto& [name, took] : Perf::Get().now) if (took > 5) fprintf(lap, " %s %.0f", name, took);
            const double MB = 1048576.0;
            fprintf(lap, " | tex %.0f/%.0f models %.0f rt %.0f in %.0f card %.0f+%.0f all %.0f\n", g_card.textures / MB, g_card.room / MB, g_card.models / MB, g_card.traced / MB, g_card.tracedBlocks / MB, g_card.local / MB, g_card.shared / MB, g_card.all / MB); fflush(lap);
        }
        g_made = {};
        g_occluded = hr == DXGI_STATUS_OCCLUDED;
    }

    if(const char* tracePath=getenv("VICEWALKER_TIMING_CSV")) {
        try {safe_output::write(std::filesystem::u8path(tracePath),stage_trace::csv());}
        catch(const std::exception& e) {OutputDebugStringA(e.what());}
    }
    presence::Instance().Stop();
    presence_ui::ReleaseArtwork();
    panels::Save();
    world_workspace::Get().Save(true);
    porter_showroom::state().shutdown();
    background_jobs::instance().shutdown();
    MediaShutdown();
    NativeAnimationShutdown();
    Rpf9Shutdown();
    { std::lock_guard<std::mutex> l(A.qMutex); A.quit = true; } A.qCv.notify_all();
    if (A.worker.joinable()) A.worker.join();
    { std::lock_guard<std::mutex> l(A.previewMutex); A.previewQuit=true; } A.previewCv.notify_all();
    if(A.previewWorker.joinable()) A.previewWorker.join();
    A.findCancel = true; if (A.finder.joinable()) A.finder.join();
    A.tex.Release(); for (auto& [k, t] : A.thumbs) t.tex.Release();
    ImGui_ImplDX11_Shutdown(); ImGui_ImplWin32_Shutdown(); ImGui::DestroyContext();
    CleanupDevice(); DestroyWindow(g_hwnd); UnregisterClassW(wc.lpszClassName, hInst);
    CoUninitialize();
    return exitCode;
}
