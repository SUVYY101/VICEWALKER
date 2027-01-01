#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include "service.h"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <map>
#include <set>

#include "crypt.h"
#include "texdict.h"
#include "vehicle_preview.h"
#include "atlas.h"
#include "hashes.h"
#include "wheel_fit.h"

namespace fs = std::filesystem;
using J = json::Value; using tree::HexOf; using tree::Commas;
constexpr size_t kText = 400000, kHead = 256 * 1024, kFound = 5000;

static J Num(double v) { J j; j.type = J::Number; j.n = v; return j; }
static J Yes(bool v) { J j; j.type = J::Bool; j.b = v; return j; }
static J Str(std::string v) { J j; j.type = J::String; j.s = std::move(v); return j; }
static J Arr() { J j; j.type = J::Array; return j; }
static J Obj(std::vector<std::pair<std::string, J>> v = {}) { J j; j.type = J::Object; j.obj = std::move(v); return j; }
static std::string Lower(std::string s) { for (char& c : s) if (c >= 'A' && c <= 'Z') c += 32; return s; }
static std::string Last(const std::string& p) { return p.substr(p.rfind('/') + 1); }
static bool IsModel(int v) { return v == 2 || v == 3 || v == 4; }
template <class T> static void Put(std::vector<uint8_t>& b, const std::vector<T>& v) { const size_t at = b.size(); b.resize(at + v.size() * sizeof(T)); if (!v.empty()) memcpy(&b[at], v.data(), v.size() * sizeof(T)); }

Service::Service(std::shared_ptr<NativeMeshes> meshes, const world_index::Paths& paths) : meshes_(std::move(meshes)), paths_(paths), data_(fs::path(paths.names).parent_path().wstring()) {
    for (Queue* q : {&quick_, &slow_, &thumbs_}) threads_.emplace_back([this, q] { Loop(*q); });
}
Service::~Service() { { std::lock_guard<std::mutex> l(m_); quit_ = true; } cv_.notify_all(); for (auto& t : threads_) t.join(); }

// What takes a while does not hold up the tree and its previews
static bool Slow(const std::string& c) { for (const char* s : {"media_catalog", "shared", "world_water", "world_tiles", "search", "model_find", "model_mesh", "vehicles", "vehicle_thumb", "vehicle_info"}) if (c == s) return true; return false; }

void Service::Ask(const std::string& cmd, const std::string& args, Callback cb, const std::string& tag) {
    { std::lock_guard<std::mutex> l(m_); auto& q = (cmd == "vehicle_thumb" ? thumbs_ : Slow(cmd) ? slow_ : quick_).jobs; if (!tag.empty()) q.erase(std::remove_if(q.begin(), q.end(), [&](const Job& j) { return j.tag == tag; }), q.end()); q.push_back({cmd, args, tag, std::move(cb)}); }
    cv_.notify_all();
}
void Service::Loop(Queue& q) {
    SetThreadPriority(GetCurrentThread(), &q == &thumbs_ ? THREAD_PRIORITY_LOWEST : THREAD_PRIORITY_BELOW_NORMAL);
    for (;;) {
        Job j; { std::unique_lock<std::mutex> l(m_); q.now.clear(); cv_.wait(l, [&] { return quit_ || !q.jobs.empty(); }); if (quit_) return; j = std::move(q.jobs.front()); q.jobs.pop_front(); q.now = j.cmd; }
        Reply r; try { r = Answer(j.cmd, json::Parse("{" + j.args + "}")); r.ok = true; } catch (std::exception& e) { r = {}; r.error = e.what(); }
        std::lock_guard<std::mutex> l(m_); done_.emplace_back(std::move(j.cb), std::move(r));
    }
}
void Service::Poll() { std::vector<std::pair<Callback, Reply>> d; { std::lock_guard<std::mutex> l(m_); d.swap(done_); } for (auto& [cb, r] : d) if (cb) cb(r); }
bool Service::busy() const { std::lock_guard<std::mutex> l(m_); return !quick_.jobs.empty() || !slow_.jobs.empty() || !thumbs_.jobs.empty() || !quick_.now.empty() || !slow_.now.empty() || !thumbs_.now.empty() || !done_.empty(); }
std::string Service::busyWhat() const { std::lock_guard<std::mutex> l(m_); return !quick_.now.empty() ? quick_.now : !slow_.now.empty() ? slow_.now : thumbs_.now; }

const rpf9::Names& Service::names() { std::call_once(namesOnce_, [&] { names_ = std::make_unique<rpf9::Names>(paths_.names); }); return *names_; }
const decode::Names& Service::words() { std::call_once(wordsOnce_, [&] { words_ = decode::LoadNames((fs::path(data_) / L"pso_names.json").wstring()); }); return words_; }
const rpf9::Archives::Catalogue& Service::everything() { std::call_once(everythingOnce_, [&] { everything_ = meshes_->files().Everything(names()); }); return everything_; }

Reply Service::Answer(const std::string& cmd, const J& a) {
    std::call_once(refreshOnce_, [&] { meshes_->files().Refresh(); });
    Reply r;
    if (cmd == "roots") r = Roots(); else if (cmd == "ls") r = Children(a); else if (cmd == "preview") r = Preview(a); else if (cmd == "texture") r = Texture(a); else if (cmd == "mesh") r = Mesh(a);
    else if (cmd == "media_catalog") r = MediaCatalog(a); else if (cmd == "search") r = Search(a); else if (cmd == "model_find") r = Find(a); else if (cmd == "model_mesh") r = Model(a); else if (cmd == "shared") r = Shared(); else if (cmd == "world_water") r = Water(); else if (cmd == "world_tiles") r = Tiles();
    else if (cmd == "vehicles") r = Vehicles(); else if (cmd == "vehicle_thumb") r = VehicleThumb(a); else if (cmd == "vehicle_info") r = VehicleInfo(a);
    else if (cmd == "open_path") { const std::string p = a["path"].str(); std::string q = p; while (!q.empty() && q.back() == '/') q.pop_back(); r.head = Obj({{"row", Row(Last(q), meshes_->files().Find(p, names()))}}); }
    else if (cmd == "types") { J t = Obj(); for (auto& id : a["nodes"].arr) { std::string s; try { s = Type(Node(id)); } catch (std::exception&) { s = "unreadable"; } t.obj.push_back({std::to_string(id.i64()), Str(s)}); } r.head = Obj({{"types", t}}); }
    else if (cmd == "media_bytes") { const Place p=Node(a["node"]); if(!p.member || p.e.decoded>512ull*1024*1024) throw std::runtime_error("Media member unavailable or exceeds 512 MiB"); const Bytes d=Data(a["node"],p); r.bin.assign(d->begin(),d->end()); }
    else if (cmd == "extract") { const Place p = Node(a["node"]); const Bytes d = Data(a["node"], p); std::ofstream f(fs::u8path(a["out"].str()), std::ios::binary); f.write((const char*)d->data(), (std::streamsize)d->size()); f.close(); if (!f) throw std::runtime_error("could not write the file"); r.head = Obj({{"written", Num((double)d->size())}}); }
    else throw std::runtime_error("unknown question " + cmd);
    r.ok = true; return r;
}

// ============================================================ the tree
J Service::Row(const std::string& label, const Place& p) {
    int id; { std::lock_guard<std::mutex> l(nodesM_); id = (int)nodes_.size(); nodes_.push_back(p); }
    J r = Obj({{"id", Num(id)}, {"label", Str(label)}}); if (!p.member) { r.obj.push_back({"kind", Str("folder")}); return r; }
    r.obj.push_back({"kind", Str(meshes_->files().IsArchive(p.archive, p.e) ? "archive" : "member")}); r.obj.push_back({"size", Num((double)p.e.decoded)}); r.obj.push_back({"version", p.e.version < 0 ? J() : Num(p.e.version)}); return r;
}
Service::Place Service::Node(const J& id) { std::lock_guard<std::mutex> l(nodesM_); const int i = id.i32(-1); if (i < 0 || i >= (int)nodes_.size()) throw std::runtime_error("no such entry"); return nodes_[i]; }
Service::Bytes Service::Data(const J& id, const Place& p) {
    { std::lock_guard<std::mutex> l(nodesM_); if (keptId_ == id.i32() && kept_) return kept_; } if (!p.member) throw std::runtime_error("a folder has no data");
    auto d = std::make_shared<const std::vector<uint8_t>>(meshes_->files().Read(p.archive, p.e)); std::lock_guard<std::mutex> l(nodesM_); keptId_ = id.i32(); kept_ = d; return d;
}
Reply Service::Roots() { Reply r; J rows = Arr(); for (auto& n : meshes_->files().List()) { Place p; p.archive = n; J q = Row(n, p); q.obj.back().second = Str("root"); rows.arr.push_back(std::move(q)); } r.head = Obj({{"rows", rows}, {"game", Str(fs::path(paths_.game).u8string())}}); return r; }
Reply Service::Children(const J& a) { Reply r; J rows = Arr(); for (auto& [label, p] : meshes_->files().Children(Node(a["node"]), names())) rows.arr.push_back(Row(label, p)); r.head = Obj({{"rows", rows}}); return r; }

static std::string TypeOf(const std::vector<uint8_t>& h, int version) {
    auto starts = [&](const char* m, size_t n) { return h.size() >= n && !memcmp(h.data(), m, n); };
    if (version >= 0) {
        if (h.size() >= 20 && !memcmp(&h[16], "0DRP", 4)) return "pres.v" + std::to_string(version);
        switch (version) { case 5: return "texdict"; case 15: case 16: case 17: return "bvh"; case 67: return "clipdict"; case 72: return "ptfx"; case 89: return "script"; } return "res.v" + std::to_string(version);
    }
    static const std::pair<const char*, const char*> magics[] = {{"9FPR", "rpf9"}, {"PSIN", "pso"}, {"PSCH", "pso"}, {"ADAT", "adat"}, {"KB2", "bink2"}, {"RBF0", "rbf"}, {"GFX", "gfx"}, {"DDS ", "dds"}, {"\x89PNG", "png"}, {"OggS", "ogg"}, {"RIFF", "riff"}};
    for (auto& [m, label] : magics) if (starts(m, strlen(m))) return label;
    auto isText = [](const uint8_t* p, size_t n) { size_t k = 0; for (size_t i = 0; i < n; i++) k += (p[i] >= 0x20 && p[i] < 0x7F) || p[i] == 9 || p[i] == 10 || p[i] == 13; return n && k >= 0.95 * n; };
    const size_t bom = starts("\xEF\xBB\xBF", 3) ? 3 : 0; std::string t((const char*)h.data() + bom, h.size() - bom); const size_t first = t.find_first_not_of(" \t\n\r\v\f");
    if (first != std::string::npos && t[first] == '<' && isText((const uint8_t*)t.data(), t.size())) {
        for (size_t i = 0; i < t.size();) { const size_t e = t[i] == '<' && i + 1 < t.size() && (t[i + 1] == '?' || t[i + 1] == '!') ? t.find('>', i) : std::string::npos; if (e != std::string::npos) t.erase(i, e + 1 - i); else i++; }
        for (size_t i = 0; i + 1 < t.size(); i++) if (t[i] == '<' && (isalpha((uint8_t)t[i + 1]) || t[i + 1] == '_')) { size_t e = i + 1; while (e < t.size() && (isalnum((uint8_t)t[e]) || strchr("_.:-", t[e]))) e++; return "xml:" + t.substr(i + 1, e - i - 1); } return "xml";
    }
    if (isText(h.data() + bom, h.size() - bom)) return "text"; if (h.empty()) return "empty"; return "bin:" + tree::RawHex(h.data(), std::min<size_t>(4, h.size()));
}
std::string Service::Type(const Place& p) { if (!p.member) return "folder"; auto& f = meshes_->files(); return f.IsArchive(p.archive, p.e) ? "rpf9" : TypeOf(f.Head(p.archive, p.e), p.e.version); }

Reply Service::MediaCatalog(const J& a) {
    std::call_once(mediaOnce_, [&] {
        const auto& all=everything();const auto& dictionary=names();
        for(const auto& i:all.items) {
            if(i.archive) continue;
            const char* known=i.named?dictionary.Find(i.hash):nullptr;
            std::string label=known?known:dictionary.Label(i.hash,i.named,i.hash);
            auto dot=label.rfind('.');if(dot==std::string::npos) continue;
            auto ext=Lower(label.substr(dot));
            if(ext!=".bk2" && ext!=".awc" && ext!=".adat" && ext!=".wav") continue;
            auto path=all.tables[i.table].head+label;
            mediaPaths_.push_back(path);mediaSizes_[path]=i.decoded;
            if(i.named) mediaHashes_[path]=HexOf(_byteswap_uint64(i.hash),"%016llx");
        }
        std::sort(mediaPaths_.begin(),mediaPaths_.end());
        mediaPaths_.erase(std::unique(mediaPaths_.begin(),mediaPaths_.end()),mediaPaths_.end());
    });
    size_t start=std::min(mediaPaths_.size(),size_t(std::max(0,a["offset"].i32())));
    size_t end=std::min(mediaPaths_.size(),start+1000);J rows=Arr(),sizes=Arr(),hashes=Arr();
    for(size_t i=start;i<end;++i) {rows.arr.push_back(Str(mediaPaths_[i]));sizes.arr.push_back(Num((double)mediaSizes_[mediaPaths_[i]]));hashes.arr.push_back(Str(mediaHashes_[mediaPaths_[i]]));}
    Reply r;r.head=Obj({{"paths",rows},{"sizes",sizes},{"hashes",hashes},{"next",Num((double)end)},{"total",Num((double)mediaPaths_.size())}});return r;
}
Reply Service::Search(const J& a) {
    const auto& all = everything(); const std::string low = Lower(a["text"].str()); J rows = Arr(); std::vector<std::string> heads; for (auto& t : all.tables) heads.push_back(Lower(t.head));
    for (auto& i : all.items) {
        const char* known = i.named ? names().Find(i.hash) : nullptr; std::string label = known ? known : names().Label(i.hash, i.named, i.hash); if (Lower(heads[i.table] + label).find(low) == std::string::npos) continue;
        const Place p = meshes_->files().At(all, i); int id; { std::lock_guard<std::mutex> l(nodesM_); id = (int)nodes_.size(); nodes_.push_back(p); }
        rows.arr.push_back(Obj({{"id", Num(id)}, {"path", Str(all.tables[i.table].head + label)}, {"kind", Str(i.archive ? "archive" : "member")}, {"size", Num((double)i.decoded)}, {"version", i.version < 0 ? J() : Num(i.version)}})); if (rows.arr.size() >= kFound) break;
    }
    Reply r; r.head = Obj({{"rows", rows}, {"total_indexed", Num((double)all.items.size())}}); return r;
}

// ============================================================ one member
Reply Service::Preview(const J& a) {
    const Place p = Node(a["node"]); const Bytes data = Data(a["node"], p); const auto& d = *data; const auto& e = p.e; Reply r; J errors = Obj(), decoded, name, text, textures = Arr(); std::string type; try { type = Type(p); } catch (std::exception&) { type = "unreadable"; }
    std::string info = a["path"].str() + "\nname: " + a["label"].str() + "\ntype: " + type + "\noffset: " + HexOf(e.offset) + "\nstored: " + Commas(e.stored) + " bytes\ndecoded: " + Commas(e.decoded) + " bytes\nencrypted: " + (e.crypt ? "True" : "False");
    if (e.version >= 0) info += "\nresource version: " + std::to_string(e.version) + "\nsystem part: " + Commas(e.system) + " bytes\ngraphics part: " + Commas(e.decoded - e.system) + " bytes"; if (p.named) info += "\nname hash: " + HexOf(_byteswap_uint64(p.hash), "%016llx");
    try {
        tree::V v; if (decode::Decode(d, e.version, e.system, words(), data_, v)) { const std::string t = tree::Text(v, kText); const char* start = "{\n \"name\": \""; if (!t.compare(0, 12, start)) if (const size_t q = t.find('"', 12); q != std::string::npos) name = Str(t.substr(12, q - 12)); decoded = Str(t); }
    } catch (std::exception& x) { errors.obj.push_back({"decoded", Str(x.what())}); }
    { const size_t n = std::min<size_t>(4096, d.size()); size_t k = 0; for (size_t i = 0; i < n; i++) k += (d[i] >= 0x20 && d[i] != 0x7F) || d[i] == 9 || d[i] == 10 || d[i] == 13; if (n && k >= 0.95 * n) text = Str(tree::Replace(std::string(d.begin(), d.begin() + std::min(d.size(), kText)))); }
    int lods = 1; if (IsModel(e.version)) try { lods = raw::Lods(rpf9::Resource(d, e.system), e.version); } catch (std::exception&) {}
    if (e.version == 5) try { int i = 0; for (auto& t : texdict::List(d, e.system)) textures.arr.push_back(Obj({{"index", Num(i++)}, {"name", Str(t.name.empty() ? HexOf(t.hash, "%08llx") : t.name)}, {"width", Num(t.width)}, {"height", Num(t.height)}, {"dxgi", Num(t.dxgi)}, {"levels", Num(t.levels)}, {"kind", Str(t.kind)}})); } catch (std::exception& x) { textures = Arr(); errors.obj.push_back({"textures", Str(x.what())}); }
    else if (d.size() >= 4 && (!memcmp(d.data(), "DDS ", 4) || !memcmp(d.data(), "\x89PNG", 4))) textures.arr.push_back(Obj({{"index", Num(-1)}, {"name", Str("image")}, {"width", Num(0)}, {"height", Num(0)}, {"dxgi", Num(0)}, {"levels", Num(1)}, {"kind", Str("file")}}));
    r.head = Obj({{"errors", errors}, {"type", Str(type)}, {"info", Str(info)}, {"size", Num((double)d.size())}, {"decoded", decoded}, {"text", text}, {"lods", Num(lods)}, {"is_mesh", Yes(IsModel(e.version) || e.version == 6 || e.version == 79 || e.version == 18)}, {"is_script", Yes(e.version == 89)}, {"textures", textures}});
    if (!name.isNull()) r.head.obj.push_back({"display_name", name}); r.bin.assign(d.begin(), d.begin() + std::min(d.size(), kHead)); return r;
}
Reply Service::Texture(const J& a) {
    const Place p = Node(a["node"]); const Bytes d = Data(a["node"], p); const int i = a["index"].i32(); texdict::Picture pic;
    if (i < 0) pic = texdict::ShowFile(*d); else { const auto l = texdict::List(*d, p.e.system); if (i >= (int)l.size()) throw std::runtime_error("no such texture"); pic = texdict::Show(*d, l[i]); }
    Reply r; r.head = Obj({{"width", Num(pic.width)}, {"height", Num(pic.height)}}); r.bin = std::move(pic.rgba); return r;
}
Reply Service::Mesh(const J& a) {
    const Place p = Node(a["node"]); const Bytes d = Data(a["node"], p); const int v = p.e.version; Reply r; J parts = Arr();
    auto add = [&](const std::string& name, const std::vector<float>& pos, const std::vector<float>& nrm, const std::vector<float>& uv, const std::vector<uint32_t>& idx, uint64_t diffuse) {
        const bool has = !uv.empty(); J q = Obj({{"name", Str(name)}, {"vertices", Num((double)(pos.size() / 3))}, {"triangles", Num((double)(idx.size() / 3))}, {"uv", Yes(has)}}); if (diffuse) q.obj.push_back({"diffuse", Str(HexOf(diffuse, "%016llx"))}); parts.arr.push_back(std::move(q));
        Put(r.bin, pos); Put(r.bin, nrm.size() == pos.size() ? nrm : raw::Normals(pos, idx)); if (has) Put(r.bin, uv); Put(r.bin, idx);
    };
    auto plain = [&](const decode::Mesh& m) { add(m.name, m.pos, {}, {}, m.idx, 0); };
    if (IsModel(v)) {
        for (auto& m : raw::Models(rpf9::Resource(*d, p.e.system), v, a["lod"].i32(), true)) for (auto& q : m.parts) add((m.named ? HexOf(m.hash, "%08llx ") : "") + "model " + std::to_string(q.model) + " / geometry " + std::to_string(q.geometry), q.pos, q.nrm, q.uv, q.idx, q.diffuse);
        decode::Mesh m; if (v == 3 && decode::HolderCollision(*d, p.e.system, m)) plain(m);
    } else if (v == 6) plain(decode::Collision(*d, p.e.system)); else if (v == 79) plain(decode::Navmesh(*d, p.e.system));
    else if (v == 18) { int i = 0; for (auto& [pos, slots] : raw::VertexSets(rpf9::Resource(*d, p.e.system))) add("vertices " + std::to_string(i++), pos, {}, {}, {}, 0); }
    r.head = Obj({{"parts", parts}}); return r;
}

// ============================================================ the model viewer
// Include drawables in explicit vehicle asset directories even when no paint
// kit is available. Directory membership identifies candidates, not car metadata.
Reply Service::Vehicles() {
    const auto kits = special::Vehicles(meshes_->files(), paths_);
    const auto& all = everything();
    J rows = Arr();
    std::set<std::string> seen;
    for (const auto& i : all.items) {
        if (!IsModel(i.version) || i.archive) continue;
        const std::string label = names().Label(i.hash, i.named, i.hash);
        const std::string path = all.tables[i.table].head + label;
        const bool paintKit = special::Find(*kits, path) != nullptr;
        const std::string lower = Lower(path);
        const bool fullVehicle = lower.find("/vehicles/vehicles_") != std::string::npos;
        // Vehicle directories also contain thousands of tuning parts and LODs.
        // Base names are the available naming convention for assembled drawables.
        const std::string base = Lower(Last(label));
        const bool baseVehicle = fullVehicle && !base.empty() && base[0] != '#' &&
                                 base.find('_') == std::string::npos;
        const bool car = baseVehicle && lower.find("/vehicles/vehicles_cars_") != std::string::npos;
        const bool vehiclePath = fullVehicle || lower.find("_vehicle_discoverables/") != std::string::npos ||
            lower.find("/am_cars/") != std::string::npos ||
            lower.find("/cars/") != std::string::npos ||
            lower.find("/am_boats/") != std::string::npos ||
            lower.find("/boats/") != std::string::npos ||
            lower.find("/motorcycles/") != std::string::npos ||
            lower.find("/aircraft/") != std::string::npos;
        // Paint kits also occur on non-vehicle props. Require a vehicle folder.
        if (!vehiclePath || (fullVehicle && base.find("_batchlod") != std::string::npos) ||
            !seen.insert(path).second) continue;
        char hash[24]; snprintf(hash, sizeof hash, "%016llx", (unsigned long long)(i.named ? _byteswap_uint64(i.hash) : rpf9::NameHash(Last(label))));
        rows.arr.push_back(Obj({{"name", Str(Last(label))}, {"path", Str(path)}, {"hash", Str(hash)}, {"category", Num(car ? 0 : baseVehicle ? 1 : 2)}, {"paintKit", Yes(paintKit)}}));
    }
    std::sort(rows.arr.begin(), rows.arr.end(), [](const J& x, const J& y) { return x["name"].str() < y["name"].str(); });
    Reply r; r.head = Obj({{"rows", rows}}); return r;
}

Reply Service::VehicleThumb(const J& a) {
    const std::string path = a["path"].str();
    if (path.empty()) throw std::runtime_error("No vehicle path");
    // Cache only derived geometry thumbnails, keyed by the local archive stamp.
    const int yaw = ((a["yaw"].i32() % 360) + 360) % 360;
    std::call_once(thumbStampOnce_, [this] { thumbStamp_ = world_index::Stamp(paths_); });
    const std::string key = "vehicle-thumb-v4|" + thumbStamp_ + "|" + path +
        (yaw ? "|yaw=" + std::to_string(yaw) : "");
    uint64_t hash = 14695981039346656037ull;
    for (unsigned char c : key) hash = (hash ^ c) * 1099511628211ull;
    char name[40]; snprintf(name, sizeof name, "%016llx.rgba", (unsigned long long)hash);
    const fs::path file = fs::path(paths_.cache) / L"vehicle-thumbs" / name;
    constexpr size_t bytes = vehicle_preview::Width * vehicle_preview::Height * 4;
    Reply r;
    { std::ifstream in(file, std::ios::binary); if (in) {
        r.bin.resize(bytes); in.read((char*)r.bin.data(), bytes);
        if (in && in.peek() == EOF) return r;
        r.bin.clear();
    } }
    rpf9::Entry e;
    auto data = meshes_->files().Read(path, &e);
    if (!IsModel(e.version)) throw std::runtime_error("Not a supported drawable");
    rpf9::Resource resource(std::move(data), e.system);
    auto models = raw::Models(resource, e.version, 0, false);
    std::vector<vehicle_preview::Part> parts;
    std::vector<vehicle_preview::Texture> textures;
    std::map<uint64_t,int> decoded;
    for (auto& model : models) {
        for (auto& p : model.parts) if (p.lod == 0) {
            int ti=-1;
            if(p.diffuse && !p.uv.empty()) {
                auto it=decoded.find(p.diffuse);
                if(it==decoded.end()) {
                    auto t=atlas::ReadThumb(p.diffuse);
                    ti=-1;
                    if(t.width>0) { ti=(int)textures.size(); textures.push_back({t.width,t.height,std::move(t.rgba)}); }
                    decoded[p.diffuse]=ti;
                } else ti=it->second;
            }
            vehicle_preview::Part part{&p.pos,&p.idx,&p.uv,ti};
            parts.push_back(part);
        }
        if (!parts.empty()) break;
    }
    r.bin = vehicle_preview::Thumbnail(parts, yaw * 0.017453292519943295f, textures);
    if (r.bin.size() != bytes) throw std::runtime_error("No supported geometry for thumbnail");
    std::error_code ec; fs::create_directories(file.parent_path(), ec);
    if (!ec && atlas::state()==atlas::Ready) { std::ofstream out(file, std::ios::binary); out.write((const char*)r.bin.data(), r.bin.size()); }
    return r;
}

Reply Service::VehicleInfo(const J& a) {
    rpf9::Entry e;
    auto data=meshes_->files().Read(a["path"].str(), &e);
    if(!IsModel(e.version)) throw std::runtime_error("Not a supported drawable");
    rpf9::Resource r(std::move(data), e.system);
    size_t d=rpf9::Resource::None;
    if(e.version==2) d=0;
    else if(e.version==3) d=r.deref(0x18);
    else { auto ds=r.array(0x30); for(auto x:ds) if(x!=rpf9::Resource::None) { d=x; break; } }
    J bones=Arr();
    std::vector<raw::Bone> readBones;
    if(d!=rpf9::Resource::None) try { readBones=raw::Bones(r,d); } catch(std::exception&) {}
    for(auto& b:readBones) {
        char hash[16]; snprintf(hash,sizeof hash,"%08x",b.hash);
        bones.arr.push_back(Obj({{"name",Str(b.name)},{"hash",Str(hash)},{"parent",Num(b.parent)}}));
    }
    J levels=Arr();
    const auto inspected=raw::InspectVehicle(r,e.version);
    size_t bestCount=0; std::string preferred;
    for (auto& l : inspected) if(l.drawable==0 && !l.unreadable) bestCount=std::max(bestCount,l.triangles);
    for (auto& l : inspected) {
        J shaders=Arr(), textures=Arr();
        for (auto& [id,n] : l.shaders) {
            char h[16]; snprintf(h,sizeof h,"%08x",id);
            shaders.arr.push_back(Obj({{"id",Str(h)},{"parts",Num((double)n)}}));
        }
        for (auto& [slot,id] : l.textures) {
            char s[16],h[24]; snprintf(s,sizeof s,"%08x",slot); snprintf(h,sizeof h,"%016llx",(unsigned long long)id);
            textures.arr.push_back(Obj({{"slot",Str(s)},{"id",Str(h)}}));
        }
        levels.arr.push_back(Obj({{"drawable",Num(l.drawable)},{"lod",Num(l.lod)},
            {"vertices",Num((double)l.vertices)},{"triangles",Num((double)l.triangles)},
            {"unreadable",Num((double)l.unreadable)},{"shaders",shaders},{"textures",textures}}));
    }
    // Name matches are discovery hints only. They do not establish a component relationship.
    J candidates=Arr(); const std::string path=a["path"].str();
    const auto slash=path.find_last_of('/');
    if(slash!=std::string::npos && path.substr(slash+1).find('_')==std::string::npos) {
        const std::string base=path.substr(slash+1);
        for(const char* suffix : {"_hi","_mid","_batchlod"}) try {
            const std::string p=path+suffix;
            auto found=meshes_->files().Find(p,names());
            if(found.member && IsModel(found.e.version)) {
                size_t triangles=0;
                if(std::string(suffix)!="_batchlod") try {
                    rpf9::Entry ce; auto bytes=meshes_->files().Read(p,&ce);
                    rpf9::Resource cr(std::move(bytes),ce.system);
                    for(auto& l:raw::InspectVehicle(cr,ce.version))
                        if(l.drawable==0 && !l.unreadable) triangles=std::max(triangles,l.triangles);
                } catch(std::exception&) {}
                candidates.arr.push_back(Obj({{"path",Str(p)},{"name",Str(base+suffix)},{"version",Num(found.e.version)},{"triangles",Num((double)triangles)}}));
                if(triangles>bestCount) { bestCount=triangles; preferred=p; }
            }
        } catch(std::exception&) {}
    }
    J bounds=Arr(), rimAt=Arr(), tyreAt=Arr();
    for (auto& b:raw::WheelBounds(r,e.version)) {
        char hash[16]; snprintf(hash,sizeof hash,"%08x",b.bone);
        bounds.arr.push_back(Obj({{"bone",Str(hash)},{"radius",Num(b.radius)},{"halfWidth",Num(b.halfWidth)}}));
    }
    auto recipe=meshes_->special().Recipe(a["path"].str());
    auto attachments=[](const std::vector<special::WheelAttachment>& src) {
        J a=Arr();
        for (auto& w:src) {
            char hash[16]; snprintf(hash,sizeof hash,"%08x",w.bone);
            J turn=Arr(); for (float v:w.turn) turn.arr.push_back(Num(v));
            a.arr.push_back(Obj({{"bone",Str(hash)},{"turn",turn},{"left",Yes(w.left)},{"turned",Yes(w.turned)}}));
        }
        return a;
    };
    auto hex=[](uint64_t v) { char b[24]; snprintf(b,sizeof b,"%016llx",(unsigned long long)v); return Str(b); };
    auto wheelResource=[&](uint64_t id) -> J {
        if (!id) return Str("");
        const std::string prefix="levels/levels/americas/vehicles/vehicles_wheels/";
        std::vector<std::string> candidates;
        if (const char* name=names().Find(id)) candidates.push_back(prefix+name+"_hi");
        char hash[24]; snprintf(hash,sizeof hash,"#%016llx",(unsigned long long)_byteswap_uint64(id));
        candidates.push_back(prefix+hash);
        for (auto& path:candidates) try {
            auto e=meshes_->files().Resolve(path);
            if (IsModel(e.version)) return Str(path);
        } catch (const std::exception&) {}
        return Str("");
    };
    J wheel=Obj({{"found",Yes(recipe.found)},{"rim",hex(recipe.rim)},{"tyre",hex(recipe.tyre)},
        {"rimPath",wheelResource(recipe.rim)},{"tyrePath",wheelResource(recipe.tyre)},
        {"rimAt",attachments(recipe.rimAt)},{"tyreAt",attachments(recipe.tyreAt)},
        {"front",Num(recipe.front)},{"rear",Num(recipe.rear)},{"middle",Num(recipe.middle)},
        {"unresolved",Num((double)recipe.unresolved)},{"bounds",bounds}});
    auto inspectWheel = [&](const char* key) -> J {
        const std::string path=wheel[key].str();
        if (path.empty()) return Obj({{"error",Str("Resource not resolved")}});
        try {
            rpf9::Entry e;
            auto bytes=meshes_->files().Read(path,&e);
            rpf9::Resource res(std::move(bytes),e.system);
            auto levels=raw::InspectVehicle(res,e.version);
            J rows=Arr();
            for (auto& l:levels) rows.arr.push_back(Obj({{"lod",Num(l.lod)},
                {"triangles",Num((double)l.triangles)},{"unreadable",Num((double)l.unreadable)}}));
            // Geometry bounds are in the resource's own model space.
            auto models=raw::Models(res,e.version,0,false);
            float lo[3]={1e30f,1e30f,1e30f}, hi[3]={-1e30f,-1e30f,-1e30f};
            size_t vertices=0;
            for (auto& model:models) for (auto& p:model.parts)
                for (size_t i=0;i<p.pos.size();++i) {
                    float v=p.pos[i]; if (!std::isfinite(v)) continue;
                    int axis=(int)(i%3); lo[axis]=std::min(lo[axis],v); hi[axis]=std::max(hi[axis],v);
                    if (!axis) ++vertices;
                }
            J low=Arr(), high=Arr();
            if (vertices) for (int i=0;i<3;++i) { low.arr.push_back(Num(lo[i])); high.arr.push_back(Num(hi[i])); }
            return Obj({{"levels",rows},{"vertices",Num((double)vertices)},{"min",low},{"max",high}});
        } catch (const std::exception& ex) { return Obj({{"error",Str(ex.what())}}); }
    };
    wheel.obj.push_back({"rimResource",inspectWheel("rimPath")});
    wheel.obj.push_back({"tyreResource",inspectWheel("tyrePath")});
    Reply out; out.head=Obj({{"bones",bones},{"levels",levels},{"candidates",candidates},{"preferred",Str(preferred)},{"version",Num(e.version)},{"wheel",wheel}}); return out;
}

Reply Service::Find(const J& a) {
    std::string text = a["text"].str(); while (!text.empty() && isspace((uint8_t)text.back())) text.pop_back(); while (!text.empty() && isspace((uint8_t)text[0])) text.erase(0, 1); J rows = Arr(); bool more = false;
    auto put = [&](const Placed& p) { rows.arr.push_back(Obj({{"name", Str(p.name)}, {"path", Str(p.path)}, {"drawable", Num(p.drawable)}})); };
    if (text.find('/') != std::string::npos) put({Last(text), text, -1});
    else {
        const std::string low = Lower(text); std::vector<Placed> found;
        if (!a["all"].boolean()) {
            std::call_once(placedOnce_, [&] { const Reply k = world_index::Kept(paths_); std::map<std::string, size_t> order; for (auto& m : k.head["models"].arr) { Placed p{Last(m["path"].str()), m["path"].str(), m["drawable"].i32(-1)}; if (p.drawable >= 0) p.name += ":" + m["name"].str(); order.try_emplace(p.name, order.size()); placed_.push_back(std::move(p)); }
                std::stable_sort(placed_.begin(), placed_.end(), [&](auto& x, auto& y) { return order[x.name] < order[y.name]; }); std::set<std::string> seen; placed_.erase(std::remove_if(placed_.begin(), placed_.end(), [&](auto& x) { return !seen.insert(x.name + "|" + x.path + "|" + std::to_string(x.drawable)).second; }), placed_.end()); });      // (signs with other texts are models of their own there)
            for (auto& p : placed_) if (Lower(p.name).find(low) != std::string::npos) found.push_back(p);
        }
        if (found.empty()) { const auto& all = everything(); for (auto& i : all.items) if (IsModel(i.version)) { std::string label = names().Label(i.hash, i.named, i.hash), name = Last(label); if (Lower(name).find(low) != std::string::npos) found.push_back({name, all.tables[i.table].head + label, -1}); } }
        auto key = [&](const Placed& p) { const std::string l = Lower(p.name); return std::make_tuple(l != low, l.compare(0, low.size(), low) != 0, p.name.size()); };
        std::stable_sort(found.begin(), found.end(), [&](auto& x, auto& y) { const auto p = key(x), q = key(y); return p != q ? p < q : x.name < y.name; }); more = found.size() > 300; for (size_t i = 0; i < found.size() && i < 300; i++) put(found[i]);
    }
    Reply r; r.head = Obj({{"rows", rows}, {"more", Yes(more)}}); return r;
}
void Service::AddEstimatedWheels(Reply& reply, const std::string& source, const std::string& target) {
    try {
        rpf9::Entry se,te;
        auto sb=meshes_->files().Read(source,&se), tb=meshes_->files().Read(target,&te);
        rpf9::Resource sr(std::move(sb),se.system), tr(std::move(tb),te.system);
        auto recipe=meshes_->special().Recipe(source);
        if (!recipe.found) throw std::runtime_error("No vehicle recipe");
        auto bounds=raw::WheelBounds(sr,se.version);
        size_t drawable=te.version==2 ? 0 : te.version==3 ? tr.deref(0x18) : rpf9::Resource::None;
        if (drawable==rpf9::Resource::None) throw std::runtime_error("Unsupported vehicle container");
        auto bones=raw::Bones(tr,drawable);
        std::vector<DirectX::XMFLOAT4X4> globals;
        if (!wheel_fit::Globals(bones,globals)) throw std::runtime_error("Unsupported bone hierarchy");
        auto resolve=[&](uint64_t id) -> std::string {
            if (!id) return {};
            const std::string prefix="levels/levels/americas/vehicles/vehicles_wheels/";
            std::vector<std::string> paths;
            if (const char* n=names().Find(id)) paths.push_back(prefix+n+"_hi");
            char h[24]; snprintf(h,sizeof h,"#%016llx",(unsigned long long)_byteswap_uint64(id));
            paths.push_back(prefix+h);
            for (auto& p:paths) try { if (IsModel(meshes_->files().Resolve(p).version)) return p; }
                catch (const std::exception&) {}
            return {};
        };
        auto rim=resolve(recipe.rim), tyre=resolve(recipe.tyre);
        if (rim.empty() || tyre.empty()) throw std::runtime_error("Rim or tire resource unresolved");
        auto read=[&](const std::string& path) {
            rpf9::Entry e; auto b=meshes_->files().Read(path,&e);
            rpf9::Resource res(std::move(b),e.system);
            return raw::Models(res,e.version,0,true);
        };
        auto rims=read(rim), tires=read(tyre);
        auto dimensions=[](const std::vector<raw::Model>& models, float center[3], float& radius, float& halfWidth) {
            float lo[3]={1e30f,1e30f,1e30f}, hi[3]={-1e30f,-1e30f,-1e30f};
            for (auto& m:models) for (auto& p:m.parts) for (size_t i=0;i<p.pos.size();++i) {
                if (!std::isfinite(p.pos[i])) throw std::runtime_error("Nonfinite wheel geometry");
                int a=(int)(i%3); lo[a]=std::min(lo[a],p.pos[i]); hi[a]=std::max(hi[a],p.pos[i]);
            }
            for (int i=0;i<3;++i) {
                if (hi[i]<=lo[i]) throw std::runtime_error("Empty wheel bounds");
                center[i]=(lo[i]+hi[i])*.5f;
            }
            radius=std::max(hi[1]-lo[1],hi[2]-lo[2])*.5f;
            halfWidth=(hi[0]-lo[0])*.5f;
        };
        float rc[3],tc[3],rr,rw,rad,width;
        dimensions(rims,rc,rr,rw); dimensions(tires,tc,rad,width);
        // Decode through the normal material pipeline, including its per-part
        // texture, vertex colour and shader constants.
        auto rimMesh=meshes_->Mesh({rim,-1,0,"",true,false});
        auto tireMesh=meshes_->Mesh({tyre,-1,0,"",true,false});
        J added=Arr(); std::vector<uint8_t> binary;
        auto attached=[](const std::vector<special::WheelAttachment>& list,uint32_t hash) {
            return std::any_of(list.begin(),list.end(),[&](auto& a){return a.bone==hash;});
        };
        for (auto& bound:bounds) for (size_t i=0;i<bones.size();++i) {
            if (bones[i].hash!=bound.bone || !wheel_fit::IsWheel(bones[i].name) ||
                !attached(recipe.rimAt,bound.bone) || !attached(recipe.tyreAt,bound.bone)) continue;
            float c[3]={globals[i]._41,globals[i]._42,globals[i]._43};
            bool mirror=bones[i].name[6]=='r';
            auto append=[&](const Reply& mesh,const float origin[3],const char* kind) {
                size_t offset=0;
                for (auto info:mesh.head["parts"].arr) {
                    size_t n=(size_t)info["vertices"].i64(), t=(size_t)info["triangles"].i64();
                    size_t bytes=(size_t)info["bytes"].i64();
                    if (!n || !t || bytes<n*24+t*12 || offset>mesh.bin.size() || bytes>mesh.bin.size()-offset)
                        throw std::runtime_error("Unsupported wheel material mesh layout");
                    raw::Part p{}; p.pos.resize(n*3); p.nrm.resize(n*3); p.idx.resize(t*3);
                    memcpy(p.pos.data(),mesh.bin.data()+offset,n*12);
                    memcpy(p.nrm.data(),mesh.bin.data()+offset+n*12,n*12);
                    memcpy(p.idx.data(),mesh.bin.data()+offset+bytes-t*12,t*12);
                    if (!wheel_fit::Estimate(p,c,origin,bound.radius/rad,bound.halfWidth/width,mirror))
                        throw std::runtime_error("Invalid estimated wheel scale");
                    info.obj.push_back({"wheelComponent",Str(kind)});
                    info.obj.push_back({"estimated",Yes(true)});
                    size_t start=binary.size();
                    binary.insert(binary.end(),mesh.bin.begin()+offset,mesh.bin.begin()+offset+bytes);
                    memcpy(binary.data()+start,p.pos.data(),n*12);
                    memcpy(binary.data()+start+n*12,p.nrm.data(),n*12);
                    memcpy(binary.data()+start+bytes-t*12,p.idx.data(),t*12);
                    added.arr.push_back(std::move(info));
                    offset+=bytes;
                }
            };
            append(rimMesh,rc,"rim"); append(tireMesh,tc,"tire");
        }
        if (added.arr.empty()) throw std::runtime_error("No matching wheel bounds and attachment bones");
        bool foundParts=false;
        for (auto& [key,value]:reply.head.obj) if (key=="parts") {
            for (auto& p:added.arr) value.arr.push_back(std::move(p));
            foundParts=true; break;
        }
        if (!foundParts) throw std::runtime_error("Missing model parts");
        reply.bin.insert(reply.bin.end(),binary.begin(),binary.end());
        reply.head.obj.push_back({"wheelFitParts",Num((double)added.arr.size())});
    } catch (const std::exception& e) { reply.head.obj.push_back({"wheelFitError",Str(e.what())}); }
}
Reply Service::Model(const J& a) {
    const std::string path = a["path"].str(), given = a["sign"].str();
    // Unnamed vehicle discoverables can contain large, unusually complex
    // material graphs. Use the bounded geometry reader for their preview.
    if (a["vehiclePreview"].boolean() && !Last(path).empty() && Last(path)[0] == '#') {
        rpf9::Entry e;
        auto data = meshes_->files().Read(path, &e);
        if (!IsModel(e.version)) throw std::runtime_error("Not a supported drawable");
        rpf9::Resource resource(std::move(data), e.system);
        Reply r; J parts = Arr();
        for (auto& model : raw::Models(resource, e.version, a["lod"].i32(), true)) {
            for (auto& p : model.parts) {
                if (p.pos.empty() || p.idx.empty()) continue;
                auto normals = p.nrm.size() == p.pos.size() ? p.nrm : raw::Normals(p.pos, p.idx);
                bool uv = p.uv.size() == p.pos.size() / 3 * 2;
                parts.arr.push_back(Obj({{"vertices", Num(p.pos.size()/3)}, {"triangles", Num(p.idx.size()/3)}, {"uv", Yes(uv)}}));
                Put(r.bin, p.pos); Put(r.bin, normals); if (uv) Put(r.bin, p.uv); Put(r.bin, p.idx);
            }
        }
        r.head = Obj({{"parts", parts}, {"lod", Num(a["lod"].i32())}, {"geometryPreview", Yes(true)}});
        return r;
    }
    auto& sp = meshes_->special(); std::vector<J> samples = sp.Texts(path); int sample = a["sample"].i32(); std::string sign; const special::Kit* kit = samples.empty() && !a["vehiclePreview"].boolean() ? sp.Vehicle(path) : nullptr;
    if (kit) { sample = std::clamp(given.empty() ? sample : atoi(given.c_str()), 0, (int)kit->sets.size() - 1); sign = std::to_string(sample); }                       // a vehicle prop: which of its colour sets
    else if (!given.empty()) { const J want = json::Parse(given); size_t i = 0; while (i < samples.size() && !special::Same(samples[i], want)) i++; if (i == samples.size()) { samples.insert(samples.begin(), want); i = 0; } sample = (int)i; }        // the texts of an object chosen in the world view
    if (!samples.empty()) {
        J s = samples[std::clamp(sample, 0, (int)samples.size() - 1)]; const std::string t = a["text"].str(); size_t at = 0;
        if (!t.empty()) for (auto& board : s.arr) { const size_t e = t.find('|', at); if (!board.arr.empty()) board.arr[0] = Str(t.substr(at, e == std::string::npos ? e : e - at)); if (e == std::string::npos) break; at = e + 1; }
        json::Write(s, sign);
    }
    NativeMeshes::Want w{path, a["drawable"].i32(-1), a["lod"].i32(), sign, true, a["standins"].boolean(), a["vehiclePreview"].boolean()}; Reply r = meshes_->Mesh(w); J texts = Arr();
    // Separate native resources are fitted only on explicit opt-in.
    const std::string wheelSource = a["wheelSource"].str();
    if (a["vehiclePreview"].boolean() && a["experimentalWheelFit"].boolean() &&
        !wheelSource.empty() && r.head["lod"].i32() == 0)
        AddEstimatedWheels(r,wheelSource,path);
    if (kit) for (size_t i = 0; i < kit->sets.size(); i++) texts.arr.push_back(Str("Colour set " + std::to_string(i + 1))); else for (auto& s : samples) { std::string t; for (auto& b : s.arr) t += (t.empty() && &b == &s.arr[0] ? "" : " | ") + b[0].str(); texts.arr.push_back(Str(t)); }
    r.head.obj.push_back({"texts", texts}); r.head.obj.push_back({"sample", Num(sample)}); return r;
}

// ============================================================ for the world
Reply Service::Shared() {      // pairs of texture ids: a copy, the one that is in the atlases; two noise textures and the map of where puddles form, with their smaller sizes
    auto& f = meshes_->files(); Reply r; const auto same = f.Read("textures/#fab49ff13d01e721"); uint32_t n = 0; if (same.size() >= 8) memcpy(&n, &same[4], 4); if (same.size() < 8 || memcmp(same.data(), "EDUP", 4) || same.size() < 8 + 16 * (size_t)n) throw std::runtime_error("unexpected layout of the shared textures' list");
    r.bin.assign(same.begin() + 8, same.begin() + 8 + 16 * (size_t)n); J noise = Arr(); rpf9::Entry e; const auto d = f.Read("textures/textures/graphics/graphics", &e); const auto list = texdict::List(d, e.system);
    for (uint32_t h : {0x83C6939Eu, 0x17A0D013u, 0x375C13DAu}) {
        auto t = std::find_if(list.begin(), list.end(), [&](auto& x) { return x.hash == h; }); if (t == list.end()) throw std::runtime_error("a noise texture is missing"); J levels = Arr();
        for (int l = 0; l < t->levels; l++) { const auto b = texdict::Read(d, *t, 0, l); levels.arr.push_back(Num((double)b.size())); Put(r.bin, b); } noise.arr.push_back(Obj({{"width", Num(t->width)}, {"height", Num(t->height)}, {"dxgi", Num(t->dxgi)}, {"levels", levels}}));
    }
    r.head = Obj({{"same", Num(n)}, {"noise", noise}}); return r;
}
// How much light the water scatters and loses per metre (BC6H, rgb): both in 4 m texels, rows of 512 m tiles 25 to 65 from the north, zero where the game has none; then both in 32 m texels
Reply Service::Water() {
    constexpr int first = 25, last = 66, side = 32; constexpr size_t fine = (size_t)(last - first) * side * side * side * 16, coarse = 512 * 1056; const std::string folder = "textures/textures/waterfogatlas/waterfogatlas/"; const uint32_t names[] = {rpf9::Joaat("waterfog"), rpf9::Joaat("waterfog2")};
    auto& f = meshes_->files(); Reply r; r.bin.assign(2 * fine + 2 * coarse, 0); std::atomic<int> next{first * side}, found{0}; std::vector<std::thread> pool; f.Resolve(folder + "waterfogatlas_gfb");
    for (int k = 0; k < 6; k++) pool.emplace_back([&] {
        for (int n; (n = next++) < last * side;) try {
            rpf9::Entry e; const auto d = f.Read(folder + "waterfogatlas-" + std::to_string(n), &e); const auto l = texdict::List(d, e.system);
            for (int i = 0; i < 2; i++) for (auto& t : l) if (t.hash == names[i]) { const auto b = texdict::Read(d, t); if (b.size() < 16384) continue; for (int y = 0; y < side; y++) memcpy(&r.bin[i * fine + ((((size_t)(n / side - first) * side + y) * side + n % side) * side) * 16], &b[y * side * 16], side * 16); }
            found++;
        } catch (std::exception&) {}
    });
    for (auto& t : pool) t.join(); int i = 0; for (const char* n : {"waterfogatlas_gfb", "waterfogatlas_gfb2"}) { rpf9::Entry e; const auto d = f.Read(folder + n, &e); const auto b = texdict::Read(d, texdict::List(d, e.system).at(0)); if (b.size() < coarse) throw std::runtime_error("the water map's far part is short"); memcpy(&r.bin[2 * fine + i++ * coarse], b.data(), coarse); }
    r.head = Obj({{"tiles", Num(found)}, {"width", Num(side * 128)}, {"height", Num((last - first) * 128)}, {"top", Num(24576.0 - first * 512)}}); return r;
}
Reply Service::Tiles() {
    const std::string way = "/levels/americas/map/terrain/"; std::map<std::string, int> count; const auto& all = everything();         // the packs hold some of the tiles
    for (auto& i : all.items) if (i.version == 73) { const std::string& h = all.tables[i.table].head; const size_t at = h.find(way); if (at != std::string::npos) { const size_t end = h.find('/', at + way.size()); if (end != std::string::npos) count[h.substr(0, end)]++; } }
    J tiles = Arr(); auto span = [](char s, int a, int b) { J v = Arr(); const bool up = s == 'n' || s == 'e'; v.arr = {Num(up ? (a - 1) * 512.0 : -b * 512.0), Num(up ? b * 512.0 : -(a - 1) * 512.0)}; return v; };
    for (auto& [path, n] : count) { const std::string t = Last(path); char c[4]; int v[4], used = 0; if (sscanf(t.c_str(), "%1c%d_%1c%d_%1c%d_%1c%d%n", &c[0], &v[0], &c[1], &v[1], &c[2], &v[2], &c[3], &v[3], &used) != 8 || used != (int)t.size()) continue; const J y = span(c[0], v[0], v[2]), x = span(c[1], v[1], v[3]); J lo = Arr(), hi = Arr(); lo.arr = {x[0], y[0]}; hi.arr = {x[1], y[1]}; tiles.arr.push_back(Obj({{"name", Str(path)}, {"min", lo}, {"max", hi}, {"maps", Num(n)}})); }
    Reply r; r.head = Obj({{"tiles", tiles}}); return r;
}

// ============================================================ a test: the same questions put to tools/python_reference must give the same answers
int ServiceCheck(const world_index::Paths& paths, const std::wstring& list, const std::wstring& out, int threads) {
    const fs::path to(out); fs::create_directories(to); std::ofstream log(to / L"log.txt"); std::vector<std::pair<std::string, int>> rows; { std::ifstream f(list); std::string l; while (std::getline(f, l)) { if (!l.empty() && l.back() == '\r') l.pop_back(); const size_t t = l.find('\t'); if (t != std::string::npos) rows.push_back({l.substr(0, t), atoi(l.c_str() + t + 1)}); } }
    auto save = [&](const std::string& name, const Reply& r) { std::string t; json::Write(r.head, t); std::ofstream(to / (name + ".json"), std::ios::binary) << t; std::ofstream(to / (name + ".bin"), std::ios::binary).write((const char*)r.bin.data(), (std::streamsize)r.bin.size()); };
    std::atomic<size_t> next{0}; std::vector<std::thread> pool; auto meshes = std::make_shared<NativeMeshes>(paths); std::mutex m;
    for (int k = 0; k < threads; k++) pool.emplace_back([&] {
        Service s(meshes, paths);
        for (size_t i; (i = next++) < rows.size();) {
            const std::string id = std::to_string(i); auto ask = [&](const std::string& name, const char* cmd, const std::string& args) { const auto t0 = std::chrono::steady_clock::now(); Reply r; try { r = s.Answer(cmd, json::Parse("{" + args + "}")); } catch (std::exception& e) { r.head = Obj({{"error", Str(e.what())}}); } save(name, r); const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count(); if (ms > 1500) { std::lock_guard<std::mutex> l(m); log << name << " " << cmd << " " << ms << " ms\n"; } return r; };
            const std::string& path = rows[i].first; if (path[0] == '{') { ask(id, json::Parse(path)["cmd"].str().c_str(), path.substr(1, path.size() - 2)); continue; }           // a question of its own
            const Reply o = ask(id, "open_path", "\"path\":" + json::Quote(path)); if (!o.ok) continue; const std::string node = "\"node\":" + std::to_string(o.head["row"]["id"].i64());
            if (o.head["row"]["kind"].str() != "member") { ask(id + "_ls", "ls", node); continue; } const Reply p = ask(id + "_p", "preview", node + ",\"path\":" + json::Quote(path) + ",\"label\":" + json::Quote(Last(path)));
            for (size_t t = 0; t < p.head["textures"].size() && t < 4; t++) ask(id + "_t" + std::to_string(t), "texture", node + ",\"index\":" + std::to_string(p.head["textures"][t]["index"].i64())); if (p.head["is_mesh"].boolean()) ask(id + "_m", "mesh", node + ",\"lod\":0");
        }
    });
    for (auto& t : pool) t.join(); log << "done\n"; return 0;
}
