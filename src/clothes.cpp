#include "safe_output.h"
#include "app_common.h"

#include <commdlg.h>
#include <d3dcompiler.h>
#include <dxgi1_4.h>
#include <wincodec.h>
#include <algorithm>
#include <array>
#include <atomic>
#include <cfloat>
#include <cmath>
#include <deque>
#include <filesystem>
#include <fstream>
#include <functional>
#include <future>
#include <map>
#include <set>

#include "atlas.h"
#include "clothes.h"
#include "clothes_data.h"
#include "clothes_capture_selection.h"
#include "hair.h"
#include "preview_hdr.h"
#include "preview_shadow.h"
#include "rig.h"
#include "panel_layout_ui.h"


namespace clothes {
namespace {
template <class T> void Drop(T*& p) { if (p) { p->Release(); p = nullptr; } }
std::string Narrow(const std::wstring& w) { std::string s(WideCharToMultiByte(CP_UTF8, 0, w.c_str(), (int)w.size(), nullptr, 0, nullptr, nullptr), 0); WideCharToMultiByte(CP_UTF8, 0, w.c_str(), (int)w.size(), s.data(), (int)s.size(), nullptr, nullptr); return s; }
std::wstring Widen(const std::string& s) { std::wstring w(MultiByteToWideChar(CP_UTF8, 0, s.c_str(), (int)s.size(), nullptr, 0), 0); MultiByteToWideChar(CP_UTF8, 0, s.c_str(), (int)s.size(), w.data(), (int)w.size()); return w; }
const ImVec4 C_DIM(0.55f, 0.58f, 0.63f, 1), C_WARN(1, 0.72f, 0.3f, 1), C_ACC(0.31f, 0.63f, 1, 1);

// ------------------------------------------------------------ what is what
// Where a piece sits. A garment takes the place of the one that is there; of Other each category is a place of its own
enum Place { None, Body, Face, Hat, Glasses, Mask, Neck, Ears, Top, Outer, Full, Bottom, UnderTop, UnderBottom, Socks, Shoes, Gloves, Fingers, Wrist, Belt, Other };
constexpr uint32_t HAIR = 0x864B03AE;
struct Category { uint32_t hash; const char* label; Place place; bool listed; };
const Category kCategories[] = {
    {0xB7174333, "T-shirts", Top, true}, {0x1B3E549C, "Shirts", Top, true}, {0x3F50F104, "Tank tops", Top, true}, {0x70D4BE6A, "Hoodies", Top, true}, {0x690FFEE0, "Sweatshirts", Top, true},
    {0x34596CE1, "Base layer tops", Top, true}, {0x96B79275, "Bodices", Top, true}, {0xB82D0DBA, "Jackets", Outer, true}, {0xE06D30CE, "Coats", Outer, true}, {0xAC641C9A, "Gilets", Outer, true}, {0x485EE834, "Vests", Outer, true},
    {0x1D4C528A, "Trousers", Bottom, true}, {0x917311A8, "Shorts", Bottom, true}, {0xA0E3AB7F, "Skirts", Bottom, true}, {0x4E347DC1, "Base layer bottoms", Bottom, true},
    {0xE067789F, "Dresses", Full, true}, {0xAC82AD6B, "Full body", Full, true}, {0x1FA32872, "Swimsuits", Full, true}, {0xA997270C, "Bras and bikini tops", UnderTop, true}, {0x768BC00A, "Underwear and swim briefs", UnderBottom, true},
    {0xD7C6BADD, "Shoes", Shoes, true}, {0x777EC6EF, "Boots", Shoes, true}, {0x7B420F92, "Socks", Socks, true}, {0x9925C067, "Hats", Hat, true}, {0x119F1244, "Helmets", Hat, true}, {0xB8F8D0AE, "Bandanas", Hat, true}, {0xB0BE5649, "Caps, fitted", Hat, true},
    {0xD49A5421, "Sunglasses", Glasses, true}, {0xAA762282, "Glasses", Glasses, true}, {0x7A4CDFC3, "Goggles", Glasses, true}, {0x7505EF42, "Masks", Mask, true}, {0xBF718B3A, "Wraps", Mask, true},
    {0x284F1925, "Necklaces", Neck, true}, {0x5FC29285, "Ties and neckwear", Other, true}, {0x1B2AE76C, "Earrings and piercings", Ears, true}, {0xEABE0032, "Gloves", Gloves, true}, {0x7939AA29, "Rings", Fingers, true},
    {0x7FE84E9E, "Watches", Wrist, true}, {0xE42FA6F7, "Bracelets", Other, true}, {0x192E2C0B, "Bracelets, other wrist", Other, true}, {0xC612EE21, "Anklets", Other, true}, {0xCB9390D3, "Belt attachments", Belt, true}, {0x2BBA24D3, "Belt buckles", Other, true},
    {0xF8BB65BE, "Body armour", Other, true}, {0x8E88BCDE, "Leg armour", Other, true}, {0x23858DCE, "Arm armour", Other, true}, {0x62835DE4, "Armour loadouts", Other, true}, {0xE193801E, "Leg holsters", Other, true}, {0x9BD332FB, "Shoulder holsters", Other, true}, {0x0BEFAAF4, "Waist holsters", Other, true},
    {0x3F7F3587, "Badges", Other, true}, {0xF964BFB7, "Name tags", Other, true}, {0x5374A87E, "Patches", Other, true}, {0xF833735A, "Pins", Other, true}, {0xBCC9A791, "Headphones", Other, true}, {0x76F0E272, "Aprons", Other, true}, {0x877A2CF7, "Braces", Other, true},
    {0x36F78B53, "Backpacks", Other, true}, {0xA0D27180, "Tanks", Other, true}, {0x93D8D754, "Towels", Other, true}, {0xBC87A0F7, "Slings", Other, true}, {0xA618C5C9, "Dressings", Other, true}, {0x5438003C, "Hair bands", Other, true}, {0xA478703E, "Lights", Other, true}, {0x25584DB6, "Cameras", Other, true}, {0x30A19102, "Body chains", Other, true},
    {HAIR, "Hair", Other, true}, {0x44D2709F, "Beards", Other, true}, {0x7C50AD43, "Brows", Other, true}, {0x0242A48F, "Brows, second", Other, false}, {0x83A664E7, "Lashes", Face, false}, {0x637BC818, "Lashes, second", Face, false},
    {0x3817131D, "Upper body", Body, false}, {0x44925BFD, "Legs", Body, false}, {0x378AD10C, "Head", Face, false}, {0xEA24B45E, "Eyes", Face, false}, {0x96EDAE5C, "Teeth", Face, false},
};
bool Grows(uint32_t c) { return c == HAIR || c == 0x44D2709F || c == 0x7C50AD43 || c == 0x0242A48F || c == 0x83A664E7 || c == 0x637BC818; }       // made of strands
const Category* CategoryOf(uint32_t h) { for (auto& c : kCategories) if (c.hash == h) return &c; return nullptr; }
bool Has(const std::string& s, const char* w) { return s.find(w) != std::string::npos; }
// Models this tool leaves out: animals, children's sizes, and what is not clothing to look at
bool LeftOut(const std::string& n, const std::string& type) {
    if (n.size() < 5 || (n[0] == 'c' && n[1] == 'r' && n[3] == '_')) return true;
    // A hash is a valid resource name even when its original spelling is unknown.
    if (n[0] == '#') return false;
    if (type.size() == 3 && (type[1] == 'i' || type[1] == 'c')) return true;
    for (const char* w : {"lingerie", "pasties", "bondage", "gstring", "thong", "tanga", "genital", "nude", "stripper", "hiddenpoly"}) if (Has(n, w)) return true;
    return false;
}
// "fr1" (woman, regular), "mb1" (man, big) ...: the build a model is made for; empty: none in its name
std::string TypeOf(const std::string& n) {
    for (size_t i = 0; i + 4 < n.size(); i++) if (n[i] == '_' && (n[i + 1] == 'f' || n[i + 1] == 'm') && isalpha((uint8_t)n[i + 2]) && isdigit((uint8_t)n[i + 3]) && n[i + 4] == '_') return n.substr(i + 1, 3);
    return "";
}
std::string Short(std::string n) { if (n.size() > 5 && !n.compare(n.size() - 5, 5, "_full")) n.resize(n.size() - 5); return n; }

// ------------------------------------------------------------ on the card
struct Part {
    ID3D11Buffer *vb = nullptr, *ib = nullptr; uint32_t count = 0; bool cloth = false, cut = false, lens = false, vertexIds = false; uint64_t colour = 0, normal = 0, mask = 0, ids = 0, spec = 0, fabricSpec = 0;
    raw::Worn mesh;
    std::vector<int> nearest; bool wasPosed = false;
    bool boundsReady = false; float lo[3] = {}, hi[3] = {};
};
struct Piece {                       // something worn
    uint32_t kit = 0, category = 0, state = BASE; Place place = Other; uint64_t model = 0, colour = 0, normal = 0; uint32_t preset = 0, palette = 0; uint8_t tint[3] = {255, 255, 255}; std::string name, path; bool visible = true, base = false;
    int id = 0; bool ready = false; std::string error; std::vector<Part> parts; std::shared_ptr<Cloth> cloth; std::shared_ptr<hair::Strands> strands; std::vector<raw::Bone> bones; uint32_t gloss = 0, usual = 0, shave = 0, mix = 0, own = 0;
    void Release() { strands.reset(); for (auto& p : parts) { Drop(p.vb); Drop(p.ib); } parts.clear(); }
};
struct Loaded { int id; std::vector<raw::Worn> parts; std::shared_ptr<Cloth> cloth; std::shared_ptr<hair::Strands> strands; std::vector<raw::Bone> bones; std::string error; };
struct Item { uint32_t model, category; std::string name, type; std::vector<std::pair<uint32_t, uint32_t>> kits, rawKits; };        // a model and its colour variants: kit and state

struct Vertex { float p[3], n[3], uv[2], uv1[2], green, bind[3]; };
struct Frame { float m[4][4]; float eye[4], key[4]; float bake[4], preview[4], effects[4], floorInfo[4], lightColor[4], envInfo[4], shadowM[4][4]; };
struct Material { ClothSlot slot[8]; float all[4]; float mode[4]; float what[4]; float back[4]; float tint[4], surface[4], extra[4]; };

const char* kShaderPart1 = R"(
struct Tones { float4 low, mid, high; };
struct Pattern { float4 u, v; Tones face, back; };
struct Slot { float4 weaveU, weaveV; Tones face, back; Pattern pattern[4]; float4 shade; float4 printU, printV; Tones printTint[6]; };
cbuffer Frame : register(b0) { row_major float4x4 viewProj; float4 eye, key, bake, preview, effects, floorInfo, lightColor, envInfo; row_major float4x4 shadowM; };
cbuffer Material : register(b1) { Slot slots[8]; float4 all; float4 mode; float4 what; float4 back; float4 tint, surface, extra; };
Texture2D colourTex : register(t0); Texture2D normalTex : register(t1); Texture2D maskTex : register(t2); Texture2D idTex : register(t3);
Texture2D weaveTex[8] : register(t4); Texture2D patternTex[32] : register(t12); Texture2D tintTex : register(t44);
Texture2D environmentTex : register(t45);
Texture2D shadowTex : register(t46);
Texture2D specTex : register(t47);
Texture2D printTex[8] : register(t48);
Texture2D fabricSpecTex : register(t56);
SamplerState wrap : register(s0); SamplerState points : register(s1); SamplerState border : register(s2); SamplerState mirrored : register(s3);
struct VI { float3 p : POSITION; float3 n : NORMAL; float2 uv : TEXCOORD0; float2 uv1 : TEXCOORD1; float green : TEXCOORD2; float3 bind : TEXCOORD3; };
struct VO { float4 p : SV_POSITION; float3 w : WORLD; float3 n : NORMAL; float2 uv : TEXCOORD0; float2 uv1 : TEXCOORD1; float green : TEXCOORD2; float3 bind : TEXCOORD3; };
VO vs(VI i) {
    VO o; o.p = mul(float4(i.p, 1), viewProj); o.w = i.p;
    // The preview's layer ordering is camera dependent. Shadow depth must
    // represent the actual geometry in light space.
    if (back.x > 0 && envInfo.z >= 0) { const float4 q = mul(float4(i.p + normalize(i.p - eye.xyz) * back.x, 1), viewProj); o.p.z = q.z / q.w * o.p.w; } o.n = i.n; o.uv = i.uv; o.uv1 = i.uv1; o.green = i.green; o.bind = i.bind;
    if (bake.x > 0.5) { const float2 at = i.uv - bake.yz; o.p = float4(at.x * 2 - 1, 1 - at.y * 2, 0.5, 1); }
    return o;
}
float3 ToLinear(float3 c) { return c <= 0.04045 ? c / 12.92 : pow((c + 0.055) / 1.055, 2.4); }
float3 ToSrgb(float3 c) { c = saturate(c); return c <= 0.0031308 ? c * 12.92 : 1.055 * pow(c, 1 / 2.4) - 0.055; }
float3 Environment(float3 d, float level) {
    float a=envInfo.y, cs=cos(a), sn=sin(a);
    d=float3(cs*d.x-sn*d.y,sn*d.x+cs*d.y,d.z);
    float u=atan2(d.y,d.x)/6.2831853+0.5;
    float v=acos(clamp(d.z,-1,1))/3.14159265;
    v=clamp(v,0.5/32,1-0.5/32);
    float lo=floor(level), hi=min(lo+1,6);
    float3 a0=environmentTex.SampleLevel(wrap,float2(u,(lo+v)/7),0).rgb;
    float3 a1=environmentTex.SampleLevel(wrap,float2(u,(hi+v)/7),0).rgb;
    return lerp(a0,a1,frac(level));
}
void shadowPS(VO i) {
    if (mode.y > 0.5) clip(colourTex.Sample(wrap, i.uv).a - 0.35);
}
float Shadow(float3 p, float3 n, float3 l) {
    if (envInfo.z < 0.5) return 1;
    // Offset along the geometric normal, independent of normal-map detail.
    float4 q = mul(float4(p + n * 0.0004,1), shadowM);
    float2 uv = q.xy * float2(0.5,-0.5) + 0.5;
    float3 dx=ddx(float3(uv,q.z)), dy=ddy(float3(uv,q.z));
    float det=dx.x*dy.y-dx.y*dy.x;
    float2 slope=abs(det)>1e-10 ? float2(dx.z*dy.y-dy.z*dx.y,dy.z*dx.x-dx.z*dy.x)/det : 0;
    slope=clamp(slope,-2,2);
    if (any(uv < 0) || any(uv > 1) || q.z < 0 || q.z > 1) return 1;
    float bias = 0.00065 + 0.0015 * (1-saturate(dot(n,l)));
    float s = 0, weight = 0;
    int radius = envInfo.w > 0.5 ? 2 : 1;
    for (int y=-radius;y<=radius;y++) for (int x=-radius;x<=radius;x++) {
        // Compare at the actual nearest depth texel centre.
        float2 offset=(floor(uv*1024)+0.5+float2(x,y))/1024-uv;
        float d = shadowTex.SampleLevel(points, uv + offset, 0).r;
        float w=(radius+1-abs(x))*(radius+1-abs(y));
        s += step(q.z+dot(slope,offset)-bias,d)*w;
        weight += w;
    }
    return s / weight;
}
float3 Ramp(Tones t, float h) { return h < 0.5 ? lerp(t.low.rgb, t.mid.rgb, 2 * h) : lerp(t.mid.rgb, t.high.rgb, 2 * h - 1); }
float4 PatternAt(int slot, int i, float2 uv, float2 dx, float2 dy, int flags) {
    float4 c = 0; const int at = slot * 4 + i;
    [unroll] for (int k = 0; k < 32; k++) { [branch] if (k == at) {
        if (flags & 0xB0) c = patternTex[k].SampleGrad(border, uv, dx, dy); else if (flags & 0x40) c = patternTex[k].SampleGrad(mirrored, uv, dx, dy); else c = patternTex[k].SampleGrad(wrap, uv, dx, dy); } }
    return c;
}
)";
const char* kShaderCloth = R"(
// One face of the cloth (docs/TECHNICAL.md, "Clothes"): the yarn's colour by the height of the weave, then four patterns or one print
float3 Face(Slot s, bool back, float h, float4 p[4], float4 pr) {
    Tones yarn = s.face; if (back) yarn = s.back;
    float3 c = lerp(h.xxx, Ramp(yarn, h), yarn.mid.a);
    Tones t[4]; [unroll] for (int k = 0; k < 4; k++) { t[k] = s.pattern[k].face; if (back) t[k] = s.pattern[k].back; }


    // The full-colour graphic is a separate texture from the four red-channel tint masks.
    int printIndex = back && s.printTint[3].mid.a > 0 ? 3 : 0;
    float3 q = ToLinear(pr.rgb);
    if (s.printTint[printIndex].mid.a > 0) {
        float g = h < 0.5 ? 2 * h * pr.g : 1 - 2 * (1 - h) * (1 - pr.g);
        q = lerp(pr.rgb, Ramp(s.printTint[printIndex], g), s.printTint[printIndex].mid.a);
        q = lerp(q, Ramp(s.printTint[printIndex+1], g), saturate(s.printTint[printIndex+1].mid.a * pr.r));
        q = lerp(q, Ramp(s.printTint[printIndex+2], g), saturate(s.printTint[printIndex+2].mid.a * pr.b));
    } else q = h < 0.5 ? 2 * h * q : 1 - 2 * (1 - h) * (1 - q);
    c = lerp(c, q, saturate(pr.a * s.printV.w));
    [unroll] for (int i = 0; i < 4; i++) c = lerp(c, Ramp(t[i], h), saturate(p[i].r * s.pattern[i].v.w * t[i].mid.a));
    return c;
}
float3 Cloth(float2 uv, float2 uv1, float2 dx, float2 dy, float green) {
    const int id = what.x > 1.5 ? min(7, max(0, (int)floor((green * 255 + 0.5) / 4))) :
        what.x > 0.5 ? min(7, (int)(idTex.Sample(points, uv).r * 63 + 0.001)) : 0; const Slot s = slots[id];
    float h = 0.5;
    if (s.weaveU.w > 0.5) {
        const float2 at = float2(dot(s.weaveU.xyz, float3(uv1, 1)), dot(s.weaveV.xyz, float3(uv1, 1))), gx = float2(dot(s.weaveU.xy, dx), dot(s.weaveV.xy, dx)), gy = float2(dot(s.weaveU.xy, dy), dot(s.weaveV.xy, dy));
        [unroll] for (int k = 0; k < 8; k++) { [branch] if (k == id) h = weaveTex[k].SampleGrad(wrap, at, gx, gy).g; }
    }
    float4 p[4];
    [unroll] for (int i = 0; i < 4; i++) {
        const Pattern q = s.pattern[i]; const int flags = (int)q.u.w; p[i] = 0;
        const float2 at = float2(dot(q.u.xyz, float3(uv1, 1)), dot(q.v.xyz, float3(uv1, 1))), gx = float2(dot(q.u.xy, dx), dot(q.v.xy, dx)), gy = float2(dot(q.u.xy, dy), dot(q.v.xy, dy));
        [branch] if (q.v.w > 0) p[i] = PatternAt(id, i, at, gx, gy, flags);
        if (flags & 4) p[i].r = 1 - p[i].r;
    }
    float4 pr = 0;
    const float2 puv = float2(dot(s.printU.xyz, float3(uv1,1)), dot(s.printV.xyz, float3(uv1,1)));
    const float2 pdx = float2(dot(s.printU.xy,dx), dot(s.printV.xy,dx)), pdy = float2(dot(s.printU.xy,dy), dot(s.printV.xy,dy));
    [unroll] for (int k = 0; k < 8; k++) { [branch] if (k == id && s.printV.w > 0) pr = printTex[k].SampleGrad(wrap, puv, pdx, pdy); }
    float3 c = Face(s, false, h, p, pr);
    // The first specular texture supplies the colour-set blend and
    // curvature channels. speculartex2 contains different surface data.
    const float3 m = extra.w > 0.5 ? fabricSpecTex.Sample(wrap, uv).rgb : float3(0, 0.5, 0.5);
    if (s.back.mid.a > 0 && all.x > 0) c = lerp(c, Face(s, true, h, p, pr), saturate(m.r * all.x));
    if (extra.w > 0.5) {
        if (s.shade.y > 0) {
            float g = m.g < 0.5 ? 0.5 * pow(max(2 * m.g, 1e-5), s.shade.x) : 1 - 0.5 * pow(max(2 - 2 * m.g, 1e-5), s.shade.x); g = ToLinear(g.xxx).x;
            const float3 q = c < all.z ? c * g / max(all.z, 1e-4) : 1 - (1 - g) * (1 - c) / max(1 - all.z, 1e-4); c = lerp(c, q, s.shade.y);
        }
        c = lerp(c, saturate(c + 2 * m.b - 2 * all.w), s.shade.z);
    }
    return c;
}
struct PO { float4 colour : SV_TARGET0; float4 normal : SV_TARGET1; };
// GGX distribution and Smith visibility for a dielectric surface.
float3 Specular(float3 n, float3 v, float3 l, float rough, float3 f0) {
    float3 h = normalize(v + l + 1e-6); float nv = max(dot(n,v), 0.001), nl = saturate(dot(n,l));
    float nh = saturate(dot(n,h)), vh = saturate(dot(v,h));
    float a = max(rough * rough, 0.025), a2 = a*a;
    float d = a2 / max(3.14159265 * pow(nh*nh*(a2-1)+1,2), 1e-5);
    float vis = 0.5 / max(nl * sqrt(nv*nv*(1-a2)+a2) + nv * sqrt(nl*nl*(1-a2)+a2), 1e-4);
    return d * vis * (f0 + (1-f0) * pow(1-vh,5)) * nl;
}
PO ps(VO i, bool front : SV_IsFrontFace) {
    float3 c = 0.55; float alpha = 1;
    const float2 dx = ddx(i.uv1), dy = ddy(i.uv1);
    if (mode.x > 0.5) {
        c = Cloth(i.uv, i.uv1, dx, dy, i.green);
    }
    else if (what.z > 0.5) { const float4 t = colourTex.Sample(wrap, i.uv); c = ToLinear(t.rgb); alpha = t.a;
        // coded for a table of tints (PS_DeferredPedTextured_*_Tint): green is the place in it, red and blue how much of the second and third tint
        if (back.z > 2.5) {
            c = ToLinear(t.rgb); if (tint.x > 0) c = tintTex.SampleLevel(mirrored, float2(t.g, tint.x), 0).rgb;
            if (tint.y > 0 && tint.y != tint.x) c = lerp(c, tintTex.SampleLevel(mirrored, float2(t.g, tint.y), 0).rgb, t.r);
            if (tint.z > 0) c = lerp(c, tintTex.SampleLevel(mirrored, float2(t.g, tint.z), 0).rgb, t.b);
        } else if (back.z > 1.5 || (back.z > 0.5 && min(abs(t.r - 0.5), abs(t.b - 0.5)) > 0.47)) c = ToLinear(t.ggg);
    }
    if (extra.y > 0.5 && what.y > 0.5) alpha = maskTex.Sample(wrap, i.uv).a;
    // the body always has plain underwear on, whatever is worn over it
    const bool plain = back.y > 0.5 && abs(i.bind.x) < 0.19 && ((i.bind.z > (back.y > 1.5 ? -0.2 : -0.25) && i.bind.z < 0.0) || (back.y > 1.5 && i.bind.z > 0.12 && i.bind.z < 0.285)); if (plain) c = 0.09;
    float coverage = 1;
    if (mode.y > 0.5) {
        if (floorInfo.w > 0.5) {
            float width = max(fwidth(alpha), 0.01);
            coverage = saturate((alpha - 0.35) / width + 0.5);
            clip(coverage - 0.01);
        } else clip(alpha - 0.35);
    }
    float3 t = float3(0, 0, 1);
    if (mode.z > 0.5) { t.xy = normalTex.Sample(wrap, i.uv).rg * 2 - 1; t.z = sqrt(saturate(1 - dot(t.xy, t.xy))); if (plain) t = float3(0, 0, 1); }
    PO o; o.normal = float4(t * 0.5 + 0.5, 1);
    if (bake.x > 0.5) { o.colour = float4(ToSrgb(c), mode.y > 0.5 ? alpha : 1); return o; }
    float3 n = normalize(i.n); const float3 v = normalize(eye.xyz - i.w); if (dot(n, v) < 0) n = -n;
    const float3 geometricNormal = n;
    const float3 px = ddx(i.w), py = ddy(i.w); const float2 ux = ddx(i.uv), uy = ddy(i.uv);
    if (lightColor.w > 0.5 && extra.y < 0.5 && extra.z < 0.5) {
        const float3 a = cross(py,n), b = cross(n,px);
        float3 T = a*ux.x + b*uy.x, B = a*ux.y + b*uy.y;
        float inv = rsqrt(max(max(dot(T,T),dot(B,B)),1e-20));
        if (mode.z > 0.5) n = normalize(T*inv*t.x + B*inv*t.y*bake.w + n*t.z);
        float wrapped = saturate((dot(n,key.xyz)+0.25)/1.25), sky = 0.5+0.5*n.z;
        float3 light = float3(1,0.97,0.92)*wrapped*1.25 + lerp(float3(0.16,0.15,0.15),float3(0.42,0.46,0.54),sky);
        float3 old = c*light + pow(saturate(dot(n,normalize(key.xyz+v))),lerp(18,34,what.w))*0.06*wrapped + pow(1-saturate(dot(n,v)),3)*0.05*sky;
        old = lerp(old,float3(1,0.6,0.15),mode.w*0.25);
        old = old*1.15/(1+0.3*max(old.r,max(old.g,old.b)));
        o.colour = float4(ToSrgb(old),coverage); return o;
    }
    float det = ux.x * uy.y - ux.y * uy.x;
    if (mode.z > 0.5 && abs(det) > 1e-10) {
        float3 T = (px * uy.y - py * ux.y) / det;
        float3 B = (py * ux.x - px * uy.x) / det;
        T = normalize(T - n * dot(n,T) + 1e-9);
        B = normalize(cross(n,T)) * (dot(cross(n,T), B) < 0 ? -1 : 1);
        n = normalize(T*t.x + B*t.y*bake.w + n*t.z);
    }
    const float3 l = normalize(key.xyz); const float skin = back.w == 1 ? 1 : 0;
    const float eyeSurface = back.w == 2 ? 1 : 0;
    const float nl = saturate(dot(n,l)), sky = saturate(0.5 + 0.5*n.z);
    float diffuse = nl;
    if (effects.x > 0.5 && skin > 0.5) diffuse = lerp(nl, saturate((dot(n,l)+0.35)/1.35), 0.7);
    float2 packed = extra.x > 0.5 ? specTex.Sample(wrap, i.uv).rg : float2(0,0);
    float rough = extra.x > 0.5 ? max(0.04,packed.y) : eyeSurface ? 0.12 : skin ? 0.48 : surface.x > 0.5 ? 0.24 : preview.w;
    // Preserve the normal map while broadening highlights on subpixel detail.
    float normalVariance = dot(ddx(t),ddx(t)) + dot(ddy(t),ddy(t));
    rough = sqrt(saturate(rough*rough + min(normalVariance*0.12,0.12)));
    float3 env = lerp(float3(0.055,0.045,0.045), float3(0.32,0.38,0.48), sky) * preview.x;
    if (envInfo.x > 0.5) env = Environment(n,6) * preview.x;
    float metal = extra.x > 0.5 ? packed.x : surface.x;
    float3 f0 = lerp(float3(0.04,0.04,0.04), saturate(c), metal);
    float visibility = Shadow(i.w,geometricNormal,l);
    float3 r = c * (1-metal) * (env + lightColor.rgb * diffuse * key.w * visibility);
    if (effects.x > 0.5 && skin > 0.5) {
        // Approximate wavelength-dependent scattering at the terminator.
        float facing = dot(n,l);
        float3 scatter = saturate((facing + float3(0.40,0.19,0.09)) / float3(1.40,1.19,1.09));
        r += c * lightColor.rgb * key.w * (scatter - diffuse) * float3(0.38,0.22,0.12) * visibility;
        // Thin-surface transmission approximation at the light terminator.
        float backlit = pow(saturate(dot(-l,v)),4) * saturate(1-abs(facing));
        r += c * lightColor.rgb * key.w * backlit * float3(0.09,0.027,0.014) * visibility;
    }
    float specularSide = skin > 0.5 && !front ? 0.1 : 1;
    if (effects.y > 0.5) r += Specular(n,v,l,rough,f0) * key.w * lightColor.rgb * visibility * specularSide;
    if (effects.y > 0.5) {
        float3 reflected = reflect(-v,n);
        // Rough surfaces lose the sharp grazing reflection of a smooth conductor.
        float3 fresnel = f0 + (max(1-rough, f0)-f0) * pow(1-saturate(dot(n,v)),5);
        float3 skyLight = lerp(float3(0.045,0.035,0.03),float3(0.38,0.46,0.58),saturate(reflected.z*0.5+0.5));
        float softLight = pow(saturate(dot(reflected,l)),lerp(64,4,rough));
        float3 reflection = skyLight + lightColor.rgb*softLight*key.w*0.3;
        if (envInfo.x > 0.5) reflection = Environment(reflected,rough*5);
        r += reflection * fresnel * preview.x * (1-rough*0.55) * specularSide;
    }
    if (effects.y > 0.5 && eyeSurface > 0.5) {
        // A soft rectangular light reflected in the eye surface.
        float3 refl = reflect(-v,n);
        float fresnel = 0.04 + 0.96 * pow(1-saturate(dot(n,v)),5);
        float3 right = normalize(cross(l, abs(l.z) > 0.95 ? float3(0,1,0) : float3(0,0,1)));
        float3 up = cross(right,l);
        float facing = dot(refl,l);
        float2 projected = float2(dot(refl,right),dot(refl,up)) / max(facing,0.01);
        float2 edge = 1 - smoothstep(float2(0.14,0.23),float2(0.21,0.30),abs(projected));
        float box = edge.x * edge.y * step(0.1,facing);
        float skyReflection = lerp(0.025,0.11,saturate(0.5+0.5*refl.z)) * preview.x;
        r += lightColor.rgb * box * fresnel * key.w * 1.5 * visibility;
        r += skyReflection * fresnel;
    }
    if (effects.z > 0.5 && mode.x > 0.5) r += c * pow(1-saturate(dot(n,v)), 4) * surface.y * sky * visibility;
    if (extra.y > 0.5) {
        // Preview approximation for the alpha variant. A lens reflects light
        // instead of receiving the opaque cloth diffuse contribution.
        float fresnel = 0.04 + 0.96 * pow(1-saturate(dot(n,v)),5);
        coverage = saturate(alpha + (1-alpha)*fresnel);
        float3 reflected = reflect(-v,n);
        float3 reflection = lerp(float3(0.045,0.035,0.03),float3(0.38,0.46,0.58),saturate(reflected.z*0.5+0.5));
        if (envInfo.x > 0.5) reflection = Environment(reflected,rough*5);
        r = reflection * fresnel * preview.x;
        if (effects.y > 0.5)
            r += Specular(n,v,l,rough,float3(0.04,0.04,0.04)) * key.w * lightColor.rgb * visibility;
        r /= max(coverage, 0.001);
    }
    r = lerp(r, float3(1, 0.6, 0.15), mode.w * 0.25);
    r *= exp2(preview.y);
    if (preview.z > 1.5) {
        // Fitted filmic shoulder in linear light.
        r = saturate((r*(2.51*r+0.03))/(r*(2.43*r+0.59)+0.14));
    }
    else if (preview.z > 0.5) r = r / (1 + max(r.r, max(r.g, r.b)));
    else r = r * 1.15 / (1 + 0.3 * max(r.r, max(r.g, r.b)));
    // The alpha shader's mask alpha is a provisional transmission source.
    // Opaque materials retain their original coverage and depth writes.
    int inspect = (int)extra.z;
    if (inspect > 0) {
        float3 value = inspect == 1 ? c : inspect == 2 ? t*0.5+0.5 :
            inspect == 3 ? rough.xxx : inspect == 4 ? metal.xxx : alpha.xxx;
        o.colour = float4(ToSrgb(value),1); return o;
    }
    o.colour = float4(ToSrgb(r), coverage); return o;
}
)";
const char* kShaderPart2 = R"(
struct FloorVO { float4 p : SV_POSITION; float2 xy : TEXCOORD0; };
FloorVO floorVS(uint id : SV_VertexID) {
    float2 q = float2((id == 1 || id == 2 || id == 4) ? 1 : -1, (id == 2 || id == 4 || id == 5) ? 1 : -1);
    FloorVO o; float3 p = float3(floorInfo.xy + q * 8, floorInfo.z);
    o.p = mul(float4(p,1), viewProj); o.xy = p.xy - floorInfo.xy; return o;
}
float4 floorPS(FloorVO i) : SV_TARGET {
    float shadow = effects.w > 0.5 ? exp(-dot(i.xy * float2(2,2), i.xy * float2(2,2))) : 0;
    float fade = smoothstep(4,7.8,length(i.xy));
    return float4(lerp(float3(0.19,0.20,0.22) * (1 - 0.7 * shadow),float3(0.135,0.145,0.165),fade),1);
}
)";

// Screen-space occlusion from the preview's multisampled depth buffer.
const char* kPostShader = R"(
cbuffer Frame : register(b0) { row_major float4x4 viewProj; float4 eye, key, bake, preview, effects, floorInfo, lightColor; };
Texture2D<float4> image : register(t0);
Texture2DMS<float,4> depth : register(t1);
Texture2D<float4> occlusion : register(t2);
float4 postVS(uint id : SV_VertexID) : SV_POSITION {
    return float4(id == 2 ? 3 : -1, id == 1 ? 3 : -1, 0, 1);
}
float Z(int2 p) {
    float d = depth.Load(p,0);
    if (d >= 0.999999) return 1e6;
    return bake.y * bake.z / min(d + bake.z, -1e-7);
}
float3 Position(int2 p, float z, int w, int h) {
    float2 uv = (float2(p)+0.5)/float2(w,h);
    return float3((uv.x*2-1)*z*bake.w*w/h,(1-uv.y*2)*z*bake.w,z);
}
float4 postPS(float4 pos : SV_POSITION) : SV_TARGET {
    int w,h; image.GetDimensions(w,h);
    int2 p = clamp(int2(pos.xy),int2(0,0),int2(w-1,h-1));
    float z = Z(p);
    if (z > 10000) return 1;
    // Reconstruct a view-space normal from the closest depth neighbors.
    int2 limit = int2(w-1,h-1);
    int2 a=max(p-int2(1,0),int2(0,0)), b=min(p+int2(1,0),limit);
    int2 d=max(p-int2(0,1),int2(0,0)), e=min(p+int2(0,1),limit);
    float za=Z(a), zb=Z(b), zd=Z(d), ze=Z(e);
    float3 centre=Position(p,z,w,h);
    float3 dx=abs(za-z)<abs(zb-z) ? centre-Position(a,za,w,h) : Position(b,zb,w,h)-centre;
    float3 dy=abs(zd-z)<abs(ze-z) ? centre-Position(d,zd,w,h) : Position(e,ze,w,h)-centre;
    float3 normal=normalize(cross(dx,dy)+1e-12);
    if(dot(normal,-centre)<0) normal=-normal;
    float radius=clamp(0.045*h/(2*bake.w*max(z,0.01)),2,40);
    static const float2 dirs[8] = {float2(1,0),float2(.707,.707),float2(0,1),float2(-.707,.707),
        float2(-1,0),float2(-.707,-.707),float2(0,-1),float2(.707,-.707)};
    float ao=0;
    [unroll] for(int i=0;i<8;i++) {
        float2 off = dirs[i] * radius * (i%2 ? 0.5 : 1);
        int2 q = p + int2(round(off));
        if (q.x<0 || q.y<0 || q.x>=w || q.y>=h) continue;
        float sampleZ = Z(q);
        if (sampleZ>10000) continue;
        float3 delta=Position(q,sampleZ,w,h)-centre;
        float len=length(delta);
        float angle=dot(normal,delta)/max(len,1e-5);
        ao += saturate((angle-0.12)*2) * (1-smoothstep(0.012,0.06,len));
    }
    return 1 - bake.x * (ao/8);
}
float4 compositePS(float4 pos : SV_POSITION) : SV_TARGET {
    int w,h; image.GetDimensions(w,h);
    int2 p=clamp(int2(pos.xy),int2(0,0),int2(w-1,h-1));
    float4 c=image.Load(int3(p,0)); float z=Z(p);
    if(z>10000) return c;
    float sum=0, weights=0;
    [unroll] for(int y=-2;y<=2;y++) [unroll] for(int x=-2;x<=2;x++) {
        int2 q=clamp(p+int2(x,y),int2(0,0),int2(w-1,h-1));
        float qz=Z(q);
        float weight=exp(-0.45*(x*x+y*y))*exp(-abs(qz-z)/max(0.002,z*0.0015));
        sum+=occlusion.Load(int3(q,0)).r*weight; weights+=weight;
    }
    c.rgb *= sum/max(weights,1e-5);
    return c;
}
)";

bool Compile(const char* entry, const char* target, ID3DBlob** out, std::string& error) {
    static const std::string shader = std::string(kShaderPart1) + kShaderCloth + kShaderPart2;
    ID3DBlob* e = nullptr; const HRESULT hr = D3DCompile(shader.data(), shader.size(), nullptr, nullptr, nullptr, entry, target, D3DCOMPILE_OPTIMIZATION_LEVEL2, 0, out, &e);
    if (FAILED(hr) && e) error.assign((const char*)e->GetBufferPointer(), e->GetBufferSize()); Drop(e); return SUCCEEDED(hr);
}
bool CompilePost(const char* entry, const char* target, ID3DBlob** out, std::string& error) {
    ID3DBlob* e = nullptr;
    HRESULT hr = D3DCompile(kPostShader, strlen(kPostShader), nullptr, nullptr, nullptr, entry, target,
        D3DCOMPILE_OPTIMIZATION_LEVEL2, 0, out, &e);
    if (FAILED(hr) && e) error.assign((const char*)e->GetBufferPointer(), e->GetBufferSize());
    Drop(e); return SUCCEEDED(hr);
}

// ------------------------------------------------------------ the state of the mode
struct App {
    std::shared_ptr<NativeMeshes> meshes; world_index::Paths paths;
    std::shared_ptr<Library> lib; std::shared_ptr<Cloths> cloths; std::shared_ptr<hair::Files> hair; std::string hairError; std::map<uint32_t, uint32_t> dyes; std::future<std::tuple<std::shared_ptr<Library>, std::shared_ptr<Cloths>, std::shared_ptr<hair::Files>, std::string>> loading; std::atomic<int> progress[2] = {}; std::string error, status; std::vector<Item> items;
    std::string person, loadingPerson, requestedPerson; std::shared_ptr<Kits> own; std::future<std::shared_ptr<Kits>> ownLoading; std::vector<int> outfits; int outfit = -1; std::string type; bool man = false;
    std::vector<Piece> worn; int nextId = 1; std::vector<std::future<Loaded>> jobs; std::deque<std::function<Loaded()>> queue;
    // the list
    char find[128] = ""; char findPerson[96] = ""; uint32_t category = 0; bool every = false, hideFaceless = true, showPersonHashes = false, showClothesHashes = true, showUnresolvedKits = false; int item = -1, researchItem = -1, researchKit = 0; std::vector<int> shown; std::string shownFor; int hover = -1;
    std::map<uint32_t, ID3D11ShaderResourceView*> tints;
    // what the command line asked for
    std::string wantPerson = "player_story000_00", wantWear; int wantOutfit = -1; std::wstring wantSave; bool camSet = false;
    // saving: waits until every texture it needs is there
    std::vector<int> saving; std::wstring saveTo;
    // drawing
    ID3D11VertexShader* vs = nullptr; ID3D11PixelShader* ps = nullptr; ID3D11InputLayout* layout = nullptr; ID3D11Buffer *frame = nullptr, *material = nullptr; ID3D11SamplerState* samplers[4] = {};
    ID3D11VertexShader* floorVs = nullptr; ID3D11PixelShader* floorPs = nullptr;
    ID3D11VertexShader* postVs = nullptr; ID3D11PixelShader* postPs = nullptr; ID3D11PixelShader* compositePs = nullptr;
    ID3D11Texture2D* post = nullptr; ID3D11RenderTargetView* postRtv = nullptr;
    ID3D11ShaderResourceView *postSrv = nullptr, *depthSrv = nullptr;
    ID3D11Texture2D* ao = nullptr; ID3D11RenderTargetView* aoRtv = nullptr; ID3D11ShaderResourceView* aoSrv = nullptr;
    ID3D11ShaderResourceView* hdrSrv = nullptr;
    ID3D11Texture2D* shadowMap = nullptr;
    ID3D11DepthStencilView* shadowDsv = nullptr;
    ID3D11ShaderResourceView* shadowSrv = nullptr;
    ID3D11PixelShader* shadowPs = nullptr;
    int fidelity = 1, materialView = 0;
    bool selfShadow = true, metalPreview = true, lensPreview = false, packedPreview = false;
    float metalStrength = 0.85f;
    std::future<std::pair<std::vector<float>,std::string>> hdrJob;
    std::string hdrName, hdrStatus;
    float hdrRotation = 0;
    bool hdrEnabled = true;
    ID3D11BlendState *coverage = nullptr, *transmission = nullptr;
    ID3D11DepthStencilState* readDepth = nullptr;
    int lighting = 0, fabric = 0, tone = 2;
    float exposure = 0, environment = 1, fov = 34.38f, keyIntensity = 1.25f, lightYaw = -35, lightHeight = 0.55f;
    bool skinWrap = true, pbr = true, sheen = true, ground = false, contact = true, coverageEnabled = true;
    bool occlusion = false, postUsed = false; float aoStrength = 0.25f;
    bool hairFilter = getenv("TTPF_CLOTHES_HAIR_LEGACY") == nullptr;
    bool legacy = getenv("TTPF_CLOTHES_LEGACY") != nullptr;
    bool floorReady = false; float floorInfo[4] = {};
    ID3D11RasterizerState *solid = nullptr; ID3D11DepthStencilState *depth = nullptr, *noDepth = nullptr; ID3D11ShaderResourceView* white = nullptr; bool made = false; std::string shaderError;
    ID3D11Texture2D *msaa = nullptr, *zbuf = nullptr, *flat = nullptr; ID3D11RenderTargetView* rtv = nullptr; ID3D11DepthStencilView* dsv = nullptr; ID3D11ShaderResourceView* srv = nullptr; int w = 0, h = 0; bool waiting = false;
    float yaw = -1.35f, pitch = 0.06f, dist = 3.6f, target[3] = {0, 0, -0.1f};
} A;
PoseProvider poseProvider;
rig::M4 headPose = {1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1};


void ReleaseTargets() { Drop(A.msaa); Drop(A.zbuf); Drop(A.flat); Drop(A.rtv); Drop(A.dsv); Drop(A.srv); Drop(A.post); Drop(A.postRtv); Drop(A.postSrv); Drop(A.depthSrv); Drop(A.ao); Drop(A.aoRtv); Drop(A.aoSrv); A.w = A.h = 0; }
void MakePipeline() {
    if (A.made) return; A.made = true; ID3DBlob *v = nullptr, *p = nullptr;
    if (!Compile("vs", "vs_5_0", &v, A.shaderError) || !Compile("ps", "ps_5_0", &p, A.shaderError)) { Drop(v); return; }
    g_dev->CreateVertexShader(v->GetBufferPointer(), v->GetBufferSize(), nullptr, &A.vs); g_dev->CreatePixelShader(p->GetBufferPointer(), p->GetBufferSize(), nullptr, &A.ps);
    ID3DBlob *fv = nullptr, *fp = nullptr;
    if (Compile("floorVS", "vs_5_0", &fv, A.shaderError) && Compile("floorPS", "ps_5_0", &fp, A.shaderError)) {
        g_dev->CreateVertexShader(fv->GetBufferPointer(), fv->GetBufferSize(), nullptr, &A.floorVs);
        g_dev->CreatePixelShader(fp->GetBufferPointer(), fp->GetBufferSize(), nullptr, &A.floorPs);
    }
    Drop(fv); Drop(fp);
    ID3DBlob* sp = nullptr;
    if (Compile("shadowPS", "ps_5_0", &sp, A.shaderError))
        g_dev->CreatePixelShader(sp->GetBufferPointer(), sp->GetBufferSize(), nullptr, &A.shadowPs);
    Drop(sp);
    D3D11_TEXTURE2D_DESC sd = {};
    sd.Width = sd.Height = 1024; sd.MipLevels = sd.ArraySize = 1;
    sd.Format = DXGI_FORMAT_R32_TYPELESS; sd.SampleDesc.Count = 1;
    sd.BindFlags = D3D11_BIND_DEPTH_STENCIL | D3D11_BIND_SHADER_RESOURCE;
    if (SUCCEEDED(g_dev->CreateTexture2D(&sd, nullptr, &A.shadowMap))) {
        D3D11_DEPTH_STENCIL_VIEW_DESC dv = {}; dv.Format = DXGI_FORMAT_D32_FLOAT; dv.ViewDimension = D3D11_DSV_DIMENSION_TEXTURE2D;
        D3D11_SHADER_RESOURCE_VIEW_DESC sv = {}; sv.Format = DXGI_FORMAT_R32_FLOAT; sv.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D; sv.Texture2D.MipLevels = 1;
        g_dev->CreateDepthStencilView(A.shadowMap, &dv, &A.shadowDsv);
        g_dev->CreateShaderResourceView(A.shadowMap, &sv, &A.shadowSrv);
    }
    ID3DBlob *pv = nullptr, *pp = nullptr;
    if (CompilePost("postVS","vs_5_0",&pv,A.shaderError) && CompilePost("postPS","ps_5_0",&pp,A.shaderError)) {
        g_dev->CreateVertexShader(pv->GetBufferPointer(),pv->GetBufferSize(),nullptr,&A.postVs);
        g_dev->CreatePixelShader(pp->GetBufferPointer(),pp->GetBufferSize(),nullptr,&A.postPs);
    }
    Drop(pv); Drop(pp);
    ID3DBlob* cp=nullptr;
    if(CompilePost("compositePS","ps_5_0",&cp,A.shaderError)) g_dev->CreatePixelShader(cp->GetBufferPointer(),cp->GetBufferSize(),nullptr,&A.compositePs);
    Drop(cp);
    const D3D11_INPUT_ELEMENT_DESC il[] = {{"POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0}, {"NORMAL", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 12, D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 24, D3D11_INPUT_PER_VERTEX_DATA, 0}, {"TEXCOORD", 1, DXGI_FORMAT_R32G32_FLOAT, 0, 32, D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"TEXCOORD", 2, DXGI_FORMAT_R32_FLOAT, 0, 40, D3D11_INPUT_PER_VERTEX_DATA, 0}, {"TEXCOORD", 3, DXGI_FORMAT_R32G32B32_FLOAT, 0, 44, D3D11_INPUT_PER_VERTEX_DATA, 0}};
    g_dev->CreateInputLayout(il, 6, v->GetBufferPointer(), v->GetBufferSize(), &A.layout); Drop(v); Drop(p);
    D3D11_BUFFER_DESC bd = {}; bd.Usage = D3D11_USAGE_DYNAMIC; bd.BindFlags = D3D11_BIND_CONSTANT_BUFFER; bd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    bd.ByteWidth = sizeof(Frame); g_dev->CreateBuffer(&bd, nullptr, &A.frame); bd.ByteWidth = sizeof(Material); g_dev->CreateBuffer(&bd, nullptr, &A.material);
    const D3D11_TEXTURE_ADDRESS_MODE how[] = {D3D11_TEXTURE_ADDRESS_WRAP, D3D11_TEXTURE_ADDRESS_WRAP, D3D11_TEXTURE_ADDRESS_BORDER, D3D11_TEXTURE_ADDRESS_MIRROR};
    for (int i = 0; i < 4; i++) { D3D11_SAMPLER_DESC s = {}; s.Filter = i == 1 ? D3D11_FILTER_MIN_MAG_MIP_POINT : D3D11_FILTER_ANISOTROPIC; s.MaxAnisotropy = 8; s.AddressU = s.AddressV = s.AddressW = how[i]; s.MaxLOD = i == 1 ? 0 : D3D11_FLOAT32_MAX; g_dev->CreateSamplerState(&s, &A.samplers[i]); }
    D3D11_RASTERIZER_DESC r = {}; r.FillMode = D3D11_FILL_SOLID; r.CullMode = D3D11_CULL_NONE; r.DepthClipEnable = TRUE; r.MultisampleEnable = TRUE; g_dev->CreateRasterizerState(&r, &A.solid);
    D3D11_DEPTH_STENCIL_DESC d = {}; d.DepthEnable = TRUE; d.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ALL; d.DepthFunc = D3D11_COMPARISON_LESS_EQUAL; g_dev->CreateDepthStencilState(&d, &A.depth); d.DepthEnable = FALSE; g_dev->CreateDepthStencilState(&d, &A.noDepth);
    D3D11_BLEND_DESC blend = {}; blend.AlphaToCoverageEnable = TRUE;
    blend.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
    g_dev->CreateBlendState(&blend, &A.coverage);
    blend.AlphaToCoverageEnable = FALSE;
    auto& rt = blend.RenderTarget[0]; rt.BlendEnable = TRUE;
    rt.SrcBlend = D3D11_BLEND_SRC_ALPHA; rt.DestBlend = D3D11_BLEND_INV_SRC_ALPHA; rt.BlendOp = D3D11_BLEND_OP_ADD;
    rt.SrcBlendAlpha = D3D11_BLEND_ONE; rt.DestBlendAlpha = D3D11_BLEND_INV_SRC_ALPHA; rt.BlendOpAlpha = D3D11_BLEND_OP_ADD;
    g_dev->CreateBlendState(&blend, &A.transmission);
    d.DepthEnable = TRUE; d.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ZERO;
    g_dev->CreateDepthStencilState(&d, &A.readDepth);
}

// ------------------------------------------------------------ dressing
const Kits& Own() { static const Kits none; return A.own ? *A.own : none; }
const Kit* FindKit(uint32_t name) { const Kit* k = Own().Find(name); return k ? k : A.lib->all.Find(name); }

struct { std::mutex m; std::array<uint64_t, 4> of{}; std::shared_ptr<hair::Strands> strands; } grown;        // for pictures of one hair in many colours: it is grown once
std::function<Loaded()> Reader(const Piece& p, bool worn = false, bool again = false) {
    return [id = p.id, path = p.path, preset = p.preset, meshes = A.meshes, cloths = A.cloths, grow = Grows(p.category) ? A.hair : nullptr, model = p.model, gloss = p.gloss, shave = p.shave, mix = p.mix, again, watch = worn && p.place == Wrist, man = A.man] {
        Loaded l; l.id = id;
        try {
            rpf9::Entry e; auto d = meshes->files().Read(path, &e); const rpf9::Resource r(std::move(d), e.system); l.parts = raw::Wearable(r, &l.bones);
            l.cloth = std::make_shared<Cloth>(cloths->Make(preset)); if (grow && again) {
                std::lock_guard<std::mutex> lock(grown.m); const std::array<uint64_t, 4> of = {model, gloss, shave, mix}; if (!grown.strands || grown.of != of) { grown.strands = grow->Grow(meshes->files(), model, gloss, shave, mix); grown.of = of; } l.strands = grown.strands;
            } else if (grow) l.strands = grow->Grow(meshes->files(), model, gloss, shave, mix);
            if (watch) {        // kept about a point of its own, where the game's skeleton has the bone Watch_Root; the watch says by its bone Watch_L_Wrist where on the wrist that bone goes
                rig::Skeleton s = rig::Main(meshes->files(), man); s.Add(l.bones); rig::M4 to; if (s.Wrist(to)) for (auto& m : l.parts) for (size_t k = 0; k + 2 < m.pos.size(); k += 3) {
                    const float q[3] = {m.pos[k], m.pos[k + 1], m.pos[k + 2]}, n[3] = {m.nrm[k], m.nrm[k + 1], m.nrm[k + 2]};
                    for (int j = 0; j < 3; j++) { m.pos[k + j] = (float)(q[0] * to[j] + q[1] * to[4 + j] + q[2] * to[8 + j] + to[12 + j]); m.nrm[k + j] = (float)(n[0] * to[j] + n[1] * to[4 + j] + n[2] * to[8 + j]); }
                }
            }
        } catch (std::exception& x) { l.error = x.what(); }
        return l;
    };
}
void Enqueue(Piece& p) { p.id = A.nextId++; p.ready = false; p.error.clear(); A.queue.push_back(Reader(p, true)); }
// what was read goes to the card
void Fill(Piece& p, Loaded& l) {
    p.ready = true; p.error = l.error; p.cloth = l.cloth; p.bones = std::move(l.bones); p.Release(); if (l.strands && !l.strands->points.empty()) p.strands = l.strands;
    for (auto& m : l.parts) {
        if (const char* path = getenv("TTPF_CLOTHES_MATERIAL_LOG")) {
            if (p.place == Glasses || p.place == Wrist || p.place == Bottom || p.place == UnderBottom || p.place == Outer) {
                if (FILE* log = fopen(path, "a")) {
                    fprintf(log, "%s shader=%08x vertices=%zu", p.name.c_str(), m.shader, m.pos.size()/3);
                    for (auto& [slot, hash] : m.tex) fprintf(log, " %08x=%016llx:%s", slot, (unsigned long long)hash, atlas::Has(hash) ? "found" : "missing"); fprintf(log, " kit=%08x preset=%08x colour=%016llx:%s", p.kit, p.preset, (unsigned long long)p.colour, atlas::Has(p.colour) ? "found" : "missing");
                    fprintf(log, "\n"); fclose(log);
                }
            }
        }
        if (p.place == Place::Wrist && m.shader == 0x1F747353) continue;       // the glass over a watch's face
        if (m.idx.size() < 12) continue;                 // a stand-in for strands
        Part x; const size_t n = m.pos.size() / 3; std::vector<Vertex> v(n);
        for (size_t k = 0; k < n; k++) { memcpy(v[k].p, &m.pos[k * 3], 12); memcpy(v[k].bind, &m.pos[k * 3], 12); memcpy(v[k].n, &m.nrm[k * 3], 12); memcpy(v[k].uv, &m.uv[k * 2], 8); memcpy(v[k].uv1, &m.uv1[k * 2], 8); v[k].green = m.colourGreen.empty() ? 0 : m.colourGreen[k]; }
        x.vertexIds = !m.colourGreen.empty();
        D3D11_BUFFER_DESC bd = {}; bd.Usage = D3D11_USAGE_DYNAMIC; bd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE; bd.BindFlags = D3D11_BIND_VERTEX_BUFFER; bd.ByteWidth = (UINT)(n * sizeof(Vertex)); D3D11_SUBRESOURCE_DATA sd = {v.data()}; g_dev->CreateBuffer(&bd, &sd, &x.vb);
        bd.Usage = D3D11_USAGE_IMMUTABLE; bd.CPUAccessFlags = 0; bd.BindFlags = D3D11_BIND_INDEX_BUFFER; bd.ByteWidth = (UINT)(m.idx.size() * 4); sd.pSysMem = m.idx.data(); g_dev->CreateBuffer(&bd, &sd, &x.ib); x.count = (uint32_t)m.idx.size();
        auto tex = [&](uint32_t name) { auto t = m.tex.find(name); return t != m.tex.end() && atlas::Has(t->second) ? t->second : 0ull; };
        constexpr uint64_t PLAIN = 0x2E67967223889F9Dull;       // the kits' "no colour of its own"
        const uint64_t own = p.colour != PLAIN && atlas::Has(p.colour) ? p.colour : 0;
        // Some multi-UV garments have a fabric preset but no material-ID
        // texture. They use slot zero of the preset for their prints.
        const bool fabricShader = m.shader == 0xD5ED50F4 || m.shader == 0x39DDB9CA ||
            m.shader == 0x73055D06 || m.shader == 0xEA8D09D0 ||
            m.shader == 0xC78A3E26 || m.shader == 0x6F3C7994 ||
            m.shader == 0x6BBCFEDA || m.shader == 0x1DF84FEF ||
            m.shader == 0x1C43A65B || m.shader == 0x10CDEB80 ||
            m.shader == 0x9880A0C9 || m.shader == 0xFF74D1AD;
        x.cloth = m.tex.count(0x8ADB8480) != 0 || (fabricShader && p.cloth && p.cloth->found);
        x.normal = atlas::Has(p.normal) ? p.normal : tex(0x1E77BF4C);
        if (x.cloth) { x.ids = tex(0x8ADB8480); x.mask = tex(0x739E3D0D); if (!x.mask) x.mask = own; } else { x.colour = own ? own : tex(0xC8E8C282); }
        if (x.cloth) x.fabricSpec = tex(0xC6F46E79);
        // ped_standard_muv_alpha is used by the inspected lens geometry.
        // Its mask alpha interpretation remains a preview approximation.
        x.lens = p.place == Glasses && x.cloth && m.shader == 0x1C43A65B && tex(0x739E3D0D);
        if (x.lens || p.place == Fingers || p.place == Neck || p.place == Ears || p.place == Wrist)
            x.spec = tex(0xC6F46E79);
        x.cut = m.shader == 0xA9DFB1E7 || m.shader == 0x81153BCC || m.shader == 0xC78A3E26; if (x.ids) atlas::KeepMips(x.ids); if (x.normal) atlas::AsNormal(x.normal);
        x.mesh = std::move(m); p.parts.push_back(std::move(x));
    }
}
void Take() {
    while (!A.queue.empty() && A.jobs.size() < 6) { A.jobs.push_back(std::async(std::launch::async, std::move(A.queue.front()))); A.queue.pop_front(); }
    std::vector<Loaded> done;
    for (size_t i = 0; i < A.jobs.size();) {
        if (A.jobs[i].wait_for(std::chrono::seconds(0)) != std::future_status::ready) { i++; continue; }
        done.push_back(A.jobs[i].get()); A.jobs.erase(A.jobs.begin() + i);
    }
    for (Loaded& l : done) {
        for (auto& p : A.worn) if (p.id == l.id) Fill(p, l);
    }
}

bool Covers(const Piece& p, bool top) {
    if (p.place == Full) return true; if (top ? p.place == Top : p.place == Bottom) return true;
    return top ? p.place == UnderTop && (Has(p.name, "bikini") || Has(p.name, "sports")) : p.place == UnderBottom && Has(p.name, "swimming");
}
uint32_t PresetOf(const Kit& kit) {        // its own or its parents'
    const Kit* k = &kit; for (int d = 0; k && !k->preset && k->parent && k->parent != k->name && d < 8; d++) k = FindKit(k->parent); return k ? k->preset : 0;
}
uint32_t PaletteOf(const Kit& kit) { const Kit* k = &kit; for (int d = 0; k && !k->palette && k->parent && k->parent != k->name && d < 8; d++) k = FindKit(k->parent); return k ? k->palette : 0; }
// its three rows of that table; without a table of its own nor rows, those of the kit the table is from
void TintOf(const Kit& kit, uint8_t* o) {
    const Kit* k = &kit; for (int d = 0; k && !k->palette && k->tint[0] == 255 && k->tint[1] == 255 && k->tint[2] == 255 && k->parent && k->parent != k->name && d < 8; d++) k = FindKit(k->parent); if (!k) k = &kit; memcpy(o, k->tint, 3);
}
uint32_t Inherited(const Kit& kit, uint32_t Kit::*what) { const Kit* k = &kit; for (int d = 0; k && !(k->*what) && k->parent && k->parent != k->name && d < 8; d++) k = FindKit(k->parent); return k ? k->*what : 0; }
// The colour of what grows: what the person's outfit says for its kind, else the one the game's shops show it in
uint32_t DyeOf(const Piece& p) { auto d = A.dyes.find(p.category); if (d == A.dyes.end() && p.own) return p.own; if (d == A.dyes.end()) d = A.dyes.find(HAIR); return d == A.dyes.end() ? p.usual : d->second; }
bool MakePiece(const Kit& k, uint32_t state, Piece& p, bool shop = false) {        // shop: as it is for anyone, not as this person has it
    const Look l = LookOf(shop ? A.lib->all : Own(), A.lib->all, k, state); const Model* m = A.lib->Find(l.model); if (!m) return false;
    p.kit = k.name; p.category = k.category; p.state = state; p.model = l.model; p.colour = l.colour; p.normal = l.normal; p.preset = k.preset; p.path = m->path; p.name = m->name();
    p.preset = PresetOf(k); p.palette = PaletteOf(k); TintOf(k, p.tint); if (Grows(k.category)) p.gloss = Inherited(k, &Kit::gloss), p.usual = Inherited(k, &Kit::usual), p.shave = Inherited(k, &Kit::shave), p.mix = Inherited(k, &Kit::mix), p.own = Inherited(k, &Kit::own);
    const Category* c = CategoryOf(k.category); p.place = c ? c->place : None; return true;
}
void Remove(size_t i) { A.worn[i].Release(); A.worn.erase(A.worn.begin() + i); }
void Put(Piece p, bool over) {
    if (p.place == None) return;
    if (!over) for (size_t i = A.worn.size(); i--;) {
        const Piece& w = A.worn[i]; bool away = p.place == Other || p.place == Body || p.place == Face ? w.category == p.category : w.place == p.place;
        if (p.place == Full) away |= w.place == Top || w.place == Outer || w.place == Bottom || w.place == UnderTop || w.place == UnderBottom;
        if (p.place == Top || p.place == Bottom) away |= w.place == Full;
        if (p.place == UnderTop) away |= w.place == Top || w.place == Outer || w.place == Full; if (p.place == UnderBottom) away |= w.place == Bottom || w.place == Full;
        if (away) Remove(i);
    }
    Enqueue(p); A.worn.push_back(std::move(p));
}
// The character always keeps something on: a plain top and shorts take the place of what is taken off
void Cover() {
    for (int top = 0; top < 2; top++) {
        if (top && A.man) continue; bool any = false; for (auto& p : A.worn) any |= Covers(p, top == 1) && p.visible; if (any) continue;
        const Item* best = nullptr; int score = -1;
        for (auto& i : A.items) if (i.type == A.type || i.type == (A.man ? "mr1" : "fr1")) {
            int s = top ? (Has(i.name, "tanktopcasual") ? 3 : i.category == 0xB7174333 ? 2 : -1) : Has(i.name, "shortssports") ? 3 : i.category == 0x917311A8 ? 2 : -1; if (s < 0) continue; s = s * 2 + (i.type == A.type);
            if (s > score) { score = s; best = &i; }
        }
        if (best) if (const Kit* k = FindKit(best->kits[0].first)) { Piece p; if (MakePiece(*k, best->kits[0].second, p)) { p.base = true; Put(p, false); } }
    }
}
void Expand(uint32_t name, uint32_t state, int depth, std::vector<std::pair<const Kit*, uint32_t>>& out) {
    if (auto o = Own().outfitAt.find(name); o != Own().outfitAt.end() && depth < 5) { for (auto& [n, s] : Own().outfits[o->second].parts) Expand(n, s, depth + 1, out); return; }
    if (const Kit* k = FindKit(name)) out.push_back({k, state});
}
void WearOutfit(int which) {
    if (which < 0 || which >= (int)A.outfits.size()) return; A.outfit = which;
    std::vector<std::pair<const Kit*, uint32_t>> parts; Expand(Own().outfits[A.outfits[which]].name, 0, 0, parts);
    for (auto& p : A.worn) p.Release(); A.worn.clear(); A.type.clear(); bool child = false;
    A.dyes.clear(); for (auto& [k, s] : parts) if (const uint32_t of = Inherited(*k, &Kit::dyes)) A.dyes[of] = Inherited(*k, &Kit::dye);
    std::vector<Piece> ps; for (auto& [k, s] : parts) { Piece p; if (MakePiece(*k, s, p) && p.place != None) ps.push_back(std::move(p)); }
    for (auto& p : ps) { const std::string t = TypeOf(p.name); if ((p.place == Body || A.type.empty()) && !t.empty()) A.type = t; child |= t.size() == 3 && (t[1] == 'i' || t[1] == 'c'); }
    if (child || A.type.empty()) { A.status = "This one cannot be dressed here."; A.type.clear(); return; }
    A.man = A.type[0] == 'm';
    for (auto& p : ps) {
        if (p.place != Body && p.place != Face && LeftOut(p.name, TypeOf(p.name))) continue;
        if (p.category == 0x378AD10C && !p.name.compare(0, 5, "head_")) {        // the common head stands for the person's own
            const Model* best = nullptr; const std::string own = A.person + "_head_";
            for (auto& m : A.lib->models) { const std::string n = m.name(); if (!n.compare(0, own.size(), own) && !Has(n, "_eyes") && (!best || n.size() < best->name().size())) best = &m; }
            if (best) { p.path = best->path; p.name = best->name(); }
        }
        Put(std::move(p), true);
    }
    Cover();
}
void Wear(const std::pair<uint32_t, uint32_t>& what, bool over) { if (const Kit* k = FindKit(what.first)) { Piece p; if (MakePiece(*k, what.second, p)) { if (p.own) A.dyes.erase(p.category); Put(std::move(p), over); Cover(); } } }

void OpenPerson(const std::string& name) {
    A.requestedPerson = name;
    if (A.ownLoading.valid()) return;
    A.loadingPerson = name;
    A.floorReady = false;
    A.ownLoading = std::async(std::launch::async, [name, m = A.meshes] { return Person(m->files(), name); });
}

void MakeItems() {
    std::map<std::pair<uint32_t, uint32_t>, Item> by; const Kits& all = A.lib->all;
    for (auto& k : all.kits) {
        const Category* c = CategoryOf(k.category); if (!c || !c->listed) continue;
        for (uint32_t state : StatesOf(all, k)) {
            const Look l = LookOf(all, all, k, state); auto m = A.lib->modelAt.find(l.model); if (m == A.lib->modelAt.end()) continue; Item& i = by[{k.category, m->second}];
            if (i.kits.empty()) { i.model = m->second; i.category = k.category; i.name = A.lib->models[m->second].name(); i.type = TypeOf(i.name); }
            i.kits.push_back({k.name, state});
        }
    }
    for (auto& [k, i] : by) if (!LeftOut(i.name, i.type)) {
        i.rawKits = i.kits;
        // one of each colour: many kits differ only in their tags
        std::set<std::tuple<uint32_t, uint64_t, uint32_t, uint32_t>> seen; std::vector<std::pair<uint32_t, uint32_t>> kits; bool any = false; for (auto& n : i.kits) any |= PresetOf(*all.Find(n.first)) != 0;
        for (auto& n : i.kits) { const Kit* x = all.Find(n.first); const uint32_t preset = PresetOf(*x); if (any && !preset) continue; uint8_t t[3]; TintOf(*x, t); if (Grows(i.category)) { if (seen.insert({Inherited(*x, &Kit::shave), Inherited(*x, &Kit::mix), Inherited(*x, &Kit::own), Inherited(*x, &Kit::gloss)}).second) kits.push_back(n); continue; } if (seen.insert({preset, LookOf(all, all, *x, n.second).colour, PaletteOf(*x), t[0] | t[1] << 8 | t[2] << 16}).second) kits.push_back(n); }
        // patterns the others are made from: without rows of the tint table the coded map itself would show; with rows 0, 0, 0 they come last
        auto rows = [&](const std::pair<uint32_t, uint32_t>& n) { const Kit& x = *all.Find(n.first); if (Grows(i.category)) return Inherited(x, &Kit::shave) || Inherited(x, &Kit::mix) || Inherited(x, &Kit::own) ? 2 : 1; const uint32_t table = PaletteOf(x); if (!table || table == UNTINTED) return 2; uint8_t t[3]; TintOf(x, t); return t[0] == 255 && t[1] == 255 && t[2] == 255 ? 0 : t[0] || t[1] || t[2] ? 1 : 3; };
        std::stable_sort(kits.begin(), kits.end(), [&](auto& a, auto& b) { const int x = rows(a), y = rows(b); return (x ? x : 4) < (y ? y : 4); }); if (rows(kits[0]) == 1) kits.erase(std::remove_if(kits.begin(), kits.end(), [&](auto& n) { return !rows(n); }), kits.end());
        i.kits = std::move(kits); A.items.push_back(std::move(i));
    }
    auto order = [](uint32_t c) { return (int)(CategoryOf(c) - kCategories); };
    std::sort(A.items.begin(), A.items.end(), [&](const Item& a, const Item& b) { return a.category != b.category ? order(a.category) < order(b.category) : a.name < b.name; });

}

// ------------------------------------------------------------ drawing
ID3D11ShaderResourceView* White() {
    if (!A.white) { GpuTex t; const uint8_t w[4] = {255, 255, 255, 255}; t.Upload(w, 1, 1); A.white = t.srv; }
    return A.white;
}
float Behind(const Piece& w) {          // so that nothing shows through what is worn over it
    switch (w.place) { case Body: return 0.03f; case UnderTop: case UnderBottom: case Socks: return 0.022f; case Bottom: return 0.014f; case Top: return Has(w.name, "_tu_") ? 0.018f : 0.007f; case Full: return 0.01f; case Neck: case Face: return 0.004f; default: return 0; }      // tu: tucked in
}
// sets a part's textures and values; false: a texture is still on its way
ID3D11ShaderResourceView* TintTable(uint32_t name) {
    if (auto i = A.tints.find(name); i != A.tints.end()) return i->second; ID3D11ShaderResourceView*& v = A.tints[name]; v = nullptr; auto t = A.cloths->tints.find(name); if (t == A.cloths->tints.end() || t->second.size() < 64 * 256 * 4) return nullptr;
    D3D11_TEXTURE2D_DESC d = {}; d.Width = 64; d.Height = 256; d.MipLevels = d.ArraySize = 1; d.Format = DXGI_FORMAT_R8G8B8A8_UNORM_SRGB; d.SampleDesc.Count = 1; d.Usage = D3D11_USAGE_IMMUTABLE; d.BindFlags = D3D11_BIND_SHADER_RESOURCE; const D3D11_SUBRESOURCE_DATA q = {t->second.data(), 64 * 4};
    ID3D11Texture2D* x = nullptr; if (SUCCEEDED(g_dev->CreateTexture2D(&d, &q, &x))) { g_dev->CreateShaderResourceView(x, nullptr, &v); x->Release(); } return v;
}
constexpr int kFine = 256;              // the size of the textures for the small pictures
bool Bind(const Piece& p, const Part& x, bool lit, bool brief = false) {
    // Diagnostic capture only. Leave the normal print binding enabled by default.
    static const bool omitPrint = getenv("TTPF_CAPTURE_OMIT_PRINT") != nullptr;
    bool all = true; atlas::SetPriority(brief ? 50.0f : 1.0f, brief ? 125.0f : 1e9f);
    auto get = [&](uint64_t h) -> ID3D11ShaderResourceView* { if (!h) return nullptr; bool failed = false; auto* v = brief ? atlas::GetFrom(h, kFine, &failed) : atlas::GetWhole(h, &failed); if (!v && !failed) { all = false; v = atlas::Get(h); } return v; };
    ID3D11ShaderResourceView* t[56] = {}; t[0] = get(x.colour); t[1] = get(x.normal); t[2] = get(x.mask); t[3] = get(x.ids);
    ID3D11ShaderResourceView* fabricSpec = get(x.fabricSpec);
    D3D11_MAPPED_SUBRESOURCE m; if (FAILED(g_ctx->Map(A.material, 0, D3D11_MAP_WRITE_DISCARD, 0, &m))) return false;
    Material& c = *(Material*)m.pData; memset(&c, 0, sizeof c);
    const bool cloth = x.cloth && p.cloth && p.cloth->found;
    if (cloth) {
        memcpy(c.slot, p.cloth->slot, sizeof c.slot); memcpy(c.all, p.cloth->all, sizeof c.all);
        for (int s = 0; s < 8; s++) {
            t[48 + s] = omitPrint ? nullptr : get(p.cloth->print[s]); if (!t[48 + s]) c.slot[s].printV[3] = 0; t[4 + s] = get(p.cloth->weave[s]); if (!t[4 + s]) c.slot[s].weaveU[3] = 0;
            for (int i = 0; i < 4; i++) { if (p.cloth->slot[s].pattern[i].face.mid[3] > 0 || p.cloth->slot[s].pattern[i].back.mid[3] > 0 || (!i && c.all[1] > 0)) t[12 + s * 4 + i] = get(p.cloth->pattern[s][i]); if (!t[12 + s * 4 + i]) c.slot[s].pattern[i].v[3] = 0; }
        }
    }
    c.mode[0] = cloth; c.mode[1] = x.cut && t[0]; c.mode[2] = t[1] != nullptr; c.mode[3] = lit; c.what[0] = x.vertexIds ? 2 : t[3] != nullptr ? 1 : 0; c.what[1] = t[2] != nullptr; c.what[2] = t[0] != nullptr; c.what[3] = p.place == Body || p.place == Face;
    const bool jewelry = p.place == Fingers || p.place == Wrist || p.place == Ears || p.place == Neck;
    ID3D11ShaderResourceView* spec = nullptr;
    if (x.spec && !A.legacy && A.packedPreview && A.metalPreview) {
        bool failed = false, none = false;
        spec = atlas::Metal(x.spec, &failed, &none);
        if (!spec && !failed && !none) all = false;
    }
    c.extra[0] = spec != nullptr;
    c.extra[3] = fabricSpec != nullptr;
    c.extra[1] = x.lens && !A.legacy && A.lensPreview && A.transmission && A.readDepth;
    c.extra[2] = (float)A.materialView;
    c.surface[0] = A.metalPreview && jewelry ? A.metalStrength : 0;
    const float sheen[] = {0.12f, 0.18f, 0.10f, 0.04f, 0.25f};
    c.surface[1] = sheen[A.fabric];
    // Preview classifications use known editor categories only.
    c.back[3] = p.category == 0xEA24B45E ? 2.0f :
        (p.place == Body || p.category == 0x378AD10C ? 1.0f : 0.0f);
    c.back[0] = Behind(p); c.back[2] = p.place == Body || p.place == Face || p.palette == UNTINTED || (x.colour && atlas::Srgb(x.colour)) ? 0.0f : p.palette ? 2.0f : 1.0f;
    if (c.back[2] > 1) if (auto* v = TintTable(p.palette)) { t[44] = v; c.back[2] = 3; for (int i = 0; i < 3; i++) c.tint[i] = p.tint[i] == 255 ? -1.0f : (p.tint[i] + 0.5f) / 256; }
    c.back[1] = p.place != Body ? 0.0f : p.name.find("_mr") != std::string::npos || A.man ? 1.0f : 2.0f; g_ctx->Unmap(A.material, 0); g_ctx->PSSetShaderResources(0, 45, t); g_ctx->PSSetShaderResources(47,1,&spec); g_ctx->PSSetShaderResources(48,8,t+48); g_ctx->PSSetShaderResources(56,1,&fabricSpec); return all;
}
void Common(const Frame& f) {
    D3D11_MAPPED_SUBRESOURCE m; if (SUCCEEDED(g_ctx->Map(A.frame, 0, D3D11_MAP_WRITE_DISCARD, 0, &m))) { memcpy(m.pData, &f, sizeof f); g_ctx->Unmap(A.frame, 0); }
    ID3D11Buffer* cb[2] = {A.frame, A.material}; g_ctx->VSSetConstantBuffers(0, 2, cb); g_ctx->PSSetConstantBuffers(0, 2, cb); g_ctx->PSSetSamplers(0, 4, A.samplers);
    g_ctx->PSSetShaderResources(45,1,&A.hdrSrv);
    g_ctx->IASetInputLayout(A.layout); g_ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST); g_ctx->VSSetShader(A.vs, nullptr, 0); g_ctx->PSSetShader(A.ps, nullptr, 0);
    g_ctx->GSSetShader(nullptr, nullptr, 0); g_ctx->HSSetShader(nullptr, nullptr, 0); g_ctx->DSSetShader(nullptr, nullptr, 0); const float b[4] = {}; g_ctx->OMSetBlendState(f.floorInfo[3] > 0 ? A.coverage : nullptr, b, ~0u);
}
void DrawPart(const Part& x) { const UINT stride = sizeof(Vertex), off = 0; g_ctx->IASetVertexBuffers(0, 1, &x.vb, &stride, &off); g_ctx->IASetIndexBuffer(x.ib, DXGI_FORMAT_R32_UINT, 0); g_ctx->DrawIndexed(x.count, 0, 0); }
void Unbind() { ID3D11ShaderResourceView* none[56] = {}; g_ctx->PSSetShaderResources(0, 56, none); }

struct View { float yaw, pitch, dist, target[3]; };
void Matrices(const View& A, int w, int h, Frame& f, float halfFov = 0.3f) {
    const float cp = cosf(A.pitch), z[3] = {cp * cosf(A.yaw), cp * sinf(A.yaw), sinf(A.pitch)}, x[3] = {-sinf(A.yaw), cosf(A.yaw), 0}, y[3] = {z[1] * x[2] - z[2] * x[1], z[2] * x[0] - z[0] * x[2], z[0] * x[1] - z[1] * x[0]};
    float eye[3]; for (int i = 0; i < 3; i++) eye[i] = A.target[i] + A.dist * z[i];
    auto dot = [&](const float* a) { return a[0] * eye[0] + a[1] * eye[1] + a[2] * eye[2]; };
    const float s = 1 / tanf(halfFov), a = s * h / w, zn = std::max(0.01f, A.dist * 0.05f), zf = A.dist + 30, q = zf / (zn - zf);
    for (int i = 0; i < 3; i++) { f.m[i][0] = x[i] * a; f.m[i][1] = y[i] * s; f.m[i][2] = z[i] * q; f.m[i][3] = -z[i]; f.eye[i] = eye[i]; }
    f.m[3][0] = -dot(x) * a; f.m[3][1] = -dot(y) * s; f.m[3][2] = -dot(z) * q + zn * q; f.m[3][3] = dot(z);
    float k[3]; float n = 0; for (int i = 0; i < 3; i++) { k[i] = z[i] * 0.75f - x[i] * 0.45f + (i == 2 ? 0.55f : 0); n += k[i] * k[i]; } for (int i = 0; i < 3; i++) f.key[i] = k[i] / sqrtf(n);
    f.key[3] = 1.25f; f.preview[0] = 1; f.preview[3] = 0.75f;
    f.effects[0] = f.effects[1] = f.effects[2] = 1;
    f.lightColor[0]=1; f.lightColor[1]=0.97f; f.lightColor[2]=0.92f;
}
// Optional nonblocking GPU timestamps for the character preview.
struct PreviewBench {
    struct Slot { ID3D11Query *disjoint=nullptr, *begin=nullptr, *end=nullptr; double cpu=0, frame=0; bool pending=false; } slots[8];
    FILE* file=nullptr; IDXGIAdapter3* adapter=nullptr; unsigned at=0, samples=0, warm=0; bool initialized=false, active=false;
    std::chrono::steady_clock::time_point started;
    unsigned Limit() const {
        const char* n=getenv("TTPF_CLOTHES_SAMPLES");
        return n ? (unsigned)std::clamp(atoi(n),120,3600) : 120u;
    }
    void Begin() {
        const char* path=getenv("TTPF_CLOTHES_BENCH"); if (!path || samples>=Limit()) return;
        if (!initialized) {
            initialized=true; fopen_s(&file,path,"w"); if (!file) return;
            for (auto& s:slots) {
                D3D11_QUERY_DESC d={D3D11_QUERY_TIMESTAMP_DISJOINT,0}; g_dev->CreateQuery(&d,&s.disjoint);
                d.Query=D3D11_QUERY_TIMESTAMP; g_dev->CreateQuery(&d,&s.begin); g_dev->CreateQuery(&d,&s.end);
            }
            IDXGIDevice* dev=nullptr; IDXGIAdapter* base=nullptr;
            if (SUCCEEDED(g_dev->QueryInterface(IID_PPV_ARGS(&dev)))) {
                if (SUCCEEDED(dev->GetAdapter(&base))) { base->QueryInterface(IID_PPV_ARGS(&adapter)); base->Release(); } dev->Release();
            }
            fprintf(file,"frame_ms,preview_cpu_ms,preview_gpu_ms,local_vram_bytes\n");
        }
        if (!file || ++warm<30) return;
        auto& s=slots[at%8];
        if (!s.disjoint || !s.begin || !s.end) return;
        if (s.pending) {
            D3D11_QUERY_DATA_TIMESTAMP_DISJOINT d={}; UINT64 a=0,b=0;
            if (g_ctx->GetData(s.disjoint,&d,sizeof d,D3D11_ASYNC_GETDATA_DONOTFLUSH)!=S_OK ||
                g_ctx->GetData(s.begin,&a,sizeof a,D3D11_ASYNC_GETDATA_DONOTFLUSH)!=S_OK ||
                g_ctx->GetData(s.end,&b,sizeof b,D3D11_ASYNC_GETDATA_DONOTFLUSH)!=S_OK) return;
            if (!d.Disjoint && d.Frequency && b>=a) {
                DXGI_QUERY_VIDEO_MEMORY_INFO mem={}; if (adapter) adapter->QueryVideoMemoryInfo(0,DXGI_MEMORY_SEGMENT_GROUP_LOCAL,&mem);
                fprintf(file,"%.4f,%.4f,%.4f,%llu\n",s.frame,s.cpu,(b-a)*1000.0/d.Frequency,(unsigned long long)mem.CurrentUsage);
                fflush(file); ++samples;
            }
            s.pending=false; if (samples>=Limit()) return;
        }
        started=std::chrono::steady_clock::now(); s.frame=ImGui::GetIO().DeltaTime*1000.0;
        g_ctx->Begin(s.disjoint); g_ctx->End(s.begin); active=true;
    }
    void End() {
        if (!active) return; active=false;
        auto& s=slots[at%8]; g_ctx->End(s.end); g_ctx->End(s.disjoint);
        s.cpu=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-started).count(); s.pending=true; ++at;
    }
    void Close() { if(file) {fclose(file); file=nullptr;} Drop(adapter); for(auto& s:slots) {Drop(s.disjoint); Drop(s.begin); Drop(s.end);} }
} previewBench;
float Green() { static const float g = getenv("TTPF_GREEN") ? (float)atof(getenv("TTPF_GREEN")) : 1.0f; return g; }       // testing aid: the way a normal map's green points

void Fidelity(int preset) {
    A.fidelity = preset;
    A.legacy = preset == 0;
    A.selfShadow = A.metalPreview = A.skinWrap = A.pbr = A.sheen = preset != 0;
    A.coverageEnabled = A.hairFilter = preset != 0;
    A.occlusion = false;
    A.tone = preset == 0 ? 0 : 2;
}

void PreviewConfiguration() {
    static bool once = false;
    if (once) return;
    once = true;
    if (const char* p = getenv("TTPF_CLOTHES_MATERIAL_VIEW")) A.materialView = std::clamp(atoi(p),0,5);
    if (const char* p = getenv("TTPF_CLOTHES_FIDELITY")) Fidelity(std::clamp(atoi(p),0,2));
    if (getenv("TTPF_CLOTHES_PACKED_PREVIEW")) A.packedPreview = true;
    if (getenv("TTPF_CLOTHES_LENS_PREVIEW")) A.lensPreview = true;
    if (const char* feature = getenv("TTPF_CLOTHES_DISABLE")) {
        const std::string s = feature;
        if (s == "shadow") A.selfShadow = false;
        if (s == "metal") A.metalPreview = false;
        if (s == "skin") A.skinWrap = false;
        if (s == "sheen") A.sheen = false;
        if (s == "hair") A.hairFilter = false;
    }
}

// Fit a directional shadow map to the visible static preview meshes.
bool ShadowMatrix(Frame& f, bool covered) {
    float lo[3] = {FLT_MAX,FLT_MAX,FLT_MAX}, hi[3] = {-FLT_MAX,-FLT_MAX,-FLT_MAX};
    bool any = false;
    for (auto& p : A.worn) if (p.ready && p.visible && (p.place != Body || covered))
        for (auto& x : p.parts) {
            if (!x.boundsReady) {
                for (int k=0;k<3;k++) x.lo[k]=FLT_MAX, x.hi[k]=-FLT_MAX;
                for (size_t i=0;i+2<x.mesh.pos.size();i+=3) for (int k=0;k<3;k++)
                    x.lo[k]=std::min(x.lo[k],x.mesh.pos[i+k]), x.hi[k]=std::max(x.hi[k],x.mesh.pos[i+k]);
                x.boundsReady = true;
            }
            if (x.lo[0] > x.hi[0]) continue;
            any = true;
            for (int k=0;k<3;k++) lo[k]=std::min(lo[k],x.lo[k]), hi[k]=std::max(hi[k],x.hi[k]);
        }
    if (!any) return false;
    return preview_shadow::Fit(lo,hi,f.key,f.shadowM);
}

void RenderShadows(Frame& f, bool covered, const D3D11_VIEWPORT& viewport) {
    if (!A.selfShadow || A.legacy || !A.shadowDsv || !A.shadowSrv || !A.shadowPs || !ShadowMatrix(f,covered)) return;
    Unbind();
    g_ctx->OMSetRenderTargets(0,nullptr,A.shadowDsv);
    g_ctx->ClearDepthStencilView(A.shadowDsv,D3D11_CLEAR_DEPTH,1,0);
    D3D11_VIEWPORT sv={0,0,1024,1024,0,1}; g_ctx->RSSetViewports(1,&sv);
    Frame light=f; memcpy(light.m,f.shadowM,sizeof light.m); light.envInfo[2]=-1;
    Common(light); g_ctx->OMSetBlendState(nullptr,nullptr,~0u);
    g_ctx->OMSetDepthStencilState(A.depth,0); g_ctx->RSSetState(A.solid);
    g_ctx->PSSetShader(A.shadowPs,nullptr,0);
    for (auto& p : A.worn) if (p.ready && p.visible && (p.place != Body || covered))
        for (auto& x : p.parts) { if (x.lens && !A.legacy && A.lensPreview && A.transmission && A.readDepth) continue; Bind(p,x,false); DrawPart(x); }
    g_ctx->OMSetRenderTargets(1,&A.rtv,A.dsv); g_ctx->RSSetViewports(1,&viewport);
    f.envInfo[2]=1;
    Common(f); g_ctx->PSSetShaderResources(46,1,&A.shadowSrv);
}

void UpdatePose() {
    headPose = {1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1};
    bool needsRestore=false;
    for (auto& p:A.worn) for(auto& x:p.parts) needsRestore |= x.wasPosed;
    if(!poseProvider && !needsRestore) return;
    rig::Skeleton skeleton;
    std::vector<rig::M4> skin;
    if(poseProvider) {
        try {
            skeleton=rig::Main(A.meshes->files(),A.man);
            for(auto& p:A.worn) skeleton.Add(p.bones);
            // Watch meshes are fitted to the wrist when loaded. Reparent the
            // corresponding bind skeleton before evaluating animation too.
            for(auto& p:A.worn) if(p.place==Wrist) { rig::M4 move; skeleton.Wrist(move); }
            skin=poseProvider(skeleton);
            int head=skeleton.Find("SKEL_Head");
            if(head>=0 && (size_t)head<skin.size()) headPose=skin[head];
        } catch(const std::exception&) { skin.clear(); }
    }
    for(auto& p:A.worn) for(auto& x:p.parts) {
        const auto& m=x.mesh;
        if(!x.vb || (skin.empty() && !x.wasPosed)) continue;
        std::vector<int> map(m.bones.size(),-1);
        for(size_t i=0;i<m.bones.size();++i) {
            auto it=skeleton.at.find(m.bones[i]);
            if(it!=skeleton.at.end() && (size_t)it->second<skin.size()) map[i]=it->second;
        }
        D3D11_MAPPED_SUBRESOURCE out{};
        if(FAILED(g_ctx->Map(x.vb,0,D3D11_MAP_WRITE_DISCARD,0,&out))) continue;
        auto* dst=static_cast<Vertex*>(out.pData);
        const size_t n=m.pos.size()/3;
        for(size_t v=0;v<n;++v) {
            Vertex& d=dst[v];
            memcpy(d.p,&m.pos[v*3],12); memcpy(d.bind,&m.pos[v*3],12); memcpy(d.n,&m.nrm[v*3],12);
            memcpy(d.uv,&m.uv[v*2],8); memcpy(d.uv1,&m.uv1[v*2],8);
            d.green=m.colourGreen.empty()?0:m.colourGreen[v];
            if(skin.empty()) continue;
            double pos[3]={}, norm[3]={}, total=0;
            for(int k=0;k<8 && m.joints.size()>=n*8 && m.weights.size()>=n*8;++k) {
                const size_t a=v*8+k; int j=m.joints[a]<map.size()?map[m.joints[a]]:-1;
                if(j<0 || !m.weights[a]) continue;
                double w=m.weights[a]; const auto& t=skin[j]; total+=w;
                for(int c=0;c<3;++c) {
                    pos[c]+=w*(m.pos[v*3]*t[c]+m.pos[v*3+1]*t[4+c]+m.pos[v*3+2]*t[8+c]+t[12+c]);
                    norm[c]+=w*(m.nrm[v*3]*t[c]+m.nrm[v*3+1]*t[4+c]+m.nrm[v*3+2]*t[8+c]);
                }
            }
            if(total<=0) {
                // Native rigid or incomplete skin bindings use the closest
                // skeletal joint in bind space, as in the outfit GLB export.
                if(x.nearest.size()!=n) x.nearest.assign(n,-2);
                int& j=x.nearest[v];
                if(j==-2) {
                    double best=1e30; j=-1;
                    for(size_t b=0;b<skeleton.bones.size();++b) {
                        const auto& bone=skeleton.bones[b];
                        if(bone.name.compare(0,5,"SKEL_")) continue;
                        double d2=0;
                        for(int c=0;c<3;++c) {
                            double delta=m.pos[v*3+c]-bone.world[12+c]; d2+=delta*delta;
                        }
                        if(d2<best) best=d2,j=(int)b;
                    }
                }
                if(j>=0 && (size_t)j<skin.size()) {
                    const auto& t=skin[j]; total=1;
                    for(int c=0;c<3;++c) {
                        pos[c]=m.pos[v*3]*t[c]+m.pos[v*3+1]*t[4+c]+m.pos[v*3+2]*t[8+c]+t[12+c];
                        norm[c]=m.nrm[v*3]*t[c]+m.nrm[v*3+1]*t[4+c]+m.nrm[v*3+2]*t[8+c];
                    }
                }
            }
            if(total>0) {
                double len=sqrt(norm[0]*norm[0]+norm[1]*norm[1]+norm[2]*norm[2]);
                for(int c=0;c<3;++c) {d.p[c]=(float)(pos[c]/total); if(len>1e-8) d.n[c]=(float)(norm[c]/len);}
            }
        }
        g_ctx->Unmap(x.vb,0); x.wasPosed=!skin.empty();
    }
}
void Render(int w, int h) {
    UpdatePose();
    PreviewConfiguration();
    // Deterministic inspection path for repeatable motion benchmarks.
    if (const char* motion=getenv("TTPF_CLOTHES_MOTION")) {
        static int tick=0;
        static View origin={};
        if (A.own && !A.waiting && !A.worn.empty()) {
            if (!tick) origin={A.yaw,A.pitch,A.dist,{A.target[0],A.target[1],A.target[2]}};
            float phase=(tick++ % 360) * 0.01745329252f;
            if (!strcmp(motion,"orbit")) A.yaw=origin.yaw+0.65f*sinf(phase);
            if (!strcmp(motion,"zoom")) {
                float t=0.5f-0.5f*cosf(phase);
                A.dist=origin.dist*(1-t)+0.95f*t;
                A.target[2]=origin.target[2]*(1-t)+0.65f*t;
            }
        }
    }
    if (A.own && !A.worn.empty() && !A.waiting && !A.hdrJob.valid()) previewBench.Begin();
    if (w != A.w || h != A.h) {
        ReleaseTargets(); D3D11_TEXTURE2D_DESC d = {}; d.Width = w; d.Height = h; d.MipLevels = d.ArraySize = 1; d.Format = DXGI_FORMAT_R8G8B8A8_UNORM; d.SampleDesc.Count = 4; d.BindFlags = D3D11_BIND_RENDER_TARGET;
        g_dev->CreateTexture2D(&d, nullptr, &A.msaa); d.Format = DXGI_FORMAT_R32_TYPELESS; d.BindFlags = D3D11_BIND_DEPTH_STENCIL | D3D11_BIND_SHADER_RESOURCE; g_dev->CreateTexture2D(&d, nullptr, &A.zbuf);
        d.Format = DXGI_FORMAT_R8G8B8A8_UNORM; d.SampleDesc.Count = 1; d.BindFlags = D3D11_BIND_SHADER_RESOURCE; g_dev->CreateTexture2D(&d, nullptr, &A.flat);
        if (!A.msaa || !A.zbuf || !A.flat) { ReleaseTargets(); return; }
        g_dev->CreateRenderTargetView(A.msaa, nullptr, &A.rtv);
        D3D11_DEPTH_STENCIL_VIEW_DESC dv = {}; dv.Format = DXGI_FORMAT_D32_FLOAT; dv.ViewDimension = D3D11_DSV_DIMENSION_TEXTURE2DMS;
        D3D11_SHADER_RESOURCE_VIEW_DESC sv = {}; sv.Format = DXGI_FORMAT_R32_FLOAT; sv.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2DMS;
        g_dev->CreateDepthStencilView(A.zbuf, &dv, &A.dsv);
        g_dev->CreateShaderResourceView(A.zbuf, &sv, &A.depthSrv);
        g_dev->CreateShaderResourceView(A.flat, nullptr, &A.srv);
        d.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
        if (SUCCEEDED(g_dev->CreateTexture2D(&d,nullptr,&A.post))) {
            g_dev->CreateRenderTargetView(A.post,nullptr,&A.postRtv);
            g_dev->CreateShaderResourceView(A.post,nullptr,&A.postSrv);
        }
        if (SUCCEEDED(g_dev->CreateTexture2D(&d,nullptr,&A.ao))) {
            g_dev->CreateRenderTargetView(A.ao,nullptr,&A.aoRtv);
            g_dev->CreateShaderResourceView(A.ao,nullptr,&A.aoSrv);
        }
        if (!A.rtv || !A.dsv || !A.srv) { ReleaseTargets(); return; }
        A.w = w; A.h = h;
    }
    ID3D11RenderTargetView* oldR = nullptr; ID3D11DepthStencilView* oldD = nullptr; g_ctx->OMGetRenderTargets(1, &oldR, &oldD); UINT n = 1; D3D11_VIEWPORT oldV; g_ctx->RSGetViewports(&n, &oldV);
    const float bg[4] = {0.135f, 0.145f, 0.165f, 1}; g_ctx->ClearRenderTargetView(A.rtv, bg); g_ctx->ClearDepthStencilView(A.dsv, D3D11_CLEAR_DEPTH, 1, 0); g_ctx->OMSetRenderTargets(1, &A.rtv, A.dsv);
    const D3D11_VIEWPORT vp = {0, 0, (float)w, (float)h, 0, 1}; g_ctx->RSSetViewports(1, &vp);
    Frame f = {}; Matrices({A.yaw, A.pitch, A.dist, {A.target[0], A.target[1], A.target[2]}}, w, h, f, A.fov * 0.0087266463f);
    f.bake[3] = Green(); f.preview[0] = A.environment; f.preview[1] = A.exposure;
    f.preview[2] = (float)A.tone; const float rough[] = {0.75f, 0.8f, 0.85f, 0.3f, 0.22f};
    f.preview[3] = rough[A.fabric]; f.effects[0] = A.skinWrap; f.effects[1] = A.pbr; f.effects[2] = A.sheen; f.effects[3] = A.contact;
    f.envInfo[0] = A.hdrEnabled && A.hdrSrv ? 1.0f : 0.0f;
    f.envInfo[1] = A.hdrRotation * 0.01745329252f;
    f.envInfo[3] = A.fidelity == 2 ? 1.0f : 0.0f;
    f.key[3] = A.keyIntensity;
    f.lightColor[3] = A.legacy ? 1.0f : 0.0f;
    f.floorInfo[3] = A.coverageEnabled && !A.legacy ? 1.0f : 0.0f;
    if (A.lighting != 0) {
        const float yaw[] = {0, -35, 35, 145, A.lightYaw};
        const float height[] = {0, 0.65f, 1.0f, 0.3f, A.lightHeight};
        float a = yaw[A.lighting] * 0.0174532925f, z = height[A.lighting];
        float len = sqrtf(1 + z*z); f.key[0] = cosf(a)/len; f.key[1] = sinf(a)/len; f.key[2] = z/len;
        if (A.lighting == 2) { f.lightColor[0]=1; f.lightColor[1]=1; f.lightColor[2]=0.98f; }
        if (A.lighting == 3) { f.lightColor[0]=0.55f; f.lightColor[1]=0.68f; f.lightColor[2]=1; }
    }
    Common(f); g_ctx->OMSetDepthStencilState(A.depth, 0); A.waiting = false;
    if (A.ground && A.floorVs && A.floorPs) {
        if (!A.floorReady) for (auto& p : A.worn) if (p.place == Body && p.ready) {
            float lo[3] = {FLT_MAX,FLT_MAX,FLT_MAX}, hi[3] = {-FLT_MAX,-FLT_MAX,-FLT_MAX};
            for (auto& part : p.parts) for (size_t i=0; i+2<part.mesh.pos.size(); i+=3)
                for (int k=0;k<3;++k) {lo[k]=std::min(lo[k],part.mesh.pos[i+k]); hi[k]=std::max(hi[k],part.mesh.pos[i+k]);}
            if (lo[2] < hi[2]) { A.floorInfo[0]=(lo[0]+hi[0])*0.5f; A.floorInfo[1]=(lo[1]+hi[1])*0.5f; A.floorInfo[2]=lo[2]-0.005f; A.floorReady=true; }
            break;
        }
        if (A.floorReady) {
            memcpy(f.floorInfo,A.floorInfo,3*sizeof(float)); Common(f);
            g_ctx->RSSetState(A.solid); g_ctx->IASetInputLayout(nullptr);
            g_ctx->VSSetShader(A.floorVs,nullptr,0); g_ctx->PSSetShader(A.floorPs,nullptr,0); g_ctx->Draw(6,0);
            Common(f);
        }
    }
    bool covered = true; for (auto& p : A.worn) if (p.place == Full || p.place == Top || p.place == Bottom || p.place == UnderTop || p.place == UnderBottom) covered &= p.ready && !p.parts.empty();     // the body waits for its clothes
    bool top = A.man, bottom = false; for (auto& p : A.worn) { top |= Covers(p, true) && p.visible; bottom |= Covers(p, false) && p.visible; } covered &= top && bottom;
    RenderShadows(f,covered,vp);
    std::vector<hair::Strands::Shell> hats; uint64_t hatted = 0; for (auto& p : A.worn) if (p.ready && p.visible && p.place == Hat) { hatted = hatted * 100003 + p.id; for (auto& x : p.parts) hats.push_back({&x.mesh.pos, &x.mesh.idx}); }
    for (auto& p : A.worn) if (p.ready && p.visible && (p.place != Body || covered)) {
        g_ctx->RSSetState(A.solid);
        if (p.parts.size()) Common(f); for (auto& x : p.parts) {
            if (x.lens && !A.legacy && A.lensPreview && A.transmission && A.readDepth && A.materialView == 0) continue;
            if (!Bind(p, x, A.hover == p.id)) A.waiting = true; DrawPart(x);
        }
        if (p.strands) {
            if (p.category == HAIR) p.strands->Press(hats, hatted);
            hair::Lighting l; memcpy(l.m, f.m, 96);
            if(poseProvider) for(int r=0;r<4;++r) for(int c=0;c<4;++c) l.pose[r][c]=(float)headPose[r*4+c];
            l.height = 2 * tanf(A.fov * 0.0087266463f) / h; l.lit = A.hover == p.id;
            l.preview[0]=A.environment; l.preview[1]=A.exposure; l.preview[2]=(float)A.tone;
            l.preview[3]=A.hairFilter && !A.legacy ? 1.0f : 0.0f;
            memcpy(l.envInfo,f.envInfo,sizeof l.envInfo);
            memcpy(l.tint,f.lightColor,3*sizeof(float)); l.tint[3]=f.key[3];
            hair::Draw(*p.strands, *A.hair, DyeOf(p), l);
        }
    } else if (!p.ready) A.waiting = true;
    // Transparent lens geometry follows opaque meshes, with depth testing
    // retained and depth writes disabled. Sort separate lenses back to front.
    if (!A.legacy && A.lensPreview && A.materialView == 0 && A.transmission && A.readDepth) {
        struct Lens { const Piece* p; const Part* x; float distance; };
        std::vector<Lens> lenses;
        for (auto& p : A.worn) if (p.ready && p.visible)
            for (auto& x : p.parts) if (x.lens && !x.mesh.pos.empty()) {
                float center[3]={}; size_t count=x.mesh.pos.size()/3;
                for (size_t i=0;i<count;i++) for(int k=0;k<3;k++) center[k]+=x.mesh.pos[i*3+k]/(float)count;
                float dist=0; for(int k=0;k<3;k++) dist+=(center[k]-f.eye[k])*(center[k]-f.eye[k]);
                lenses.push_back({&p,&x,dist});
            }
        std::sort(lenses.begin(),lenses.end(),[](const Lens& a,const Lens& b){return a.distance>b.distance;});
        if (!lenses.empty()) {
            Common(f); g_ctx->OMSetBlendState(A.transmission,nullptr,~0u);
            g_ctx->OMSetDepthStencilState(A.readDepth,0); g_ctx->RSSetState(A.solid);
            for (auto& lens : lenses) {
                if (!Bind(*lens.p,*lens.x,A.hover==lens.p->id)) A.waiting=true;
                DrawPart(*lens.x);
            }
            g_ctx->OMSetDepthStencilState(A.depth,0);
        }
    }
    Unbind(); g_ctx->OMSetRenderTargets(0,nullptr,nullptr);
    g_ctx->ResolveSubresource(A.flat, 0, A.msaa, 0, DXGI_FORMAT_R8G8B8A8_UNORM);
    bool post = A.occlusion && !A.legacy && A.postVs && A.postPs && A.compositePs && A.postRtv && A.postSrv && A.depthSrv && A.aoRtv && A.aoSrv;
    A.postUsed = post;
    if (post) {
        float zn = std::max(0.01f,A.dist*0.05f), zf = A.dist+30;
        f.bake[0]=A.aoStrength; f.bake[1]=zn; f.bake[2]=zf/(zn-zf); f.bake[3]=tanf(A.fov*0.0087266463f);
        Common(f);
        g_ctx->OMSetRenderTargets(1,&A.aoRtv,nullptr);
        g_ctx->OMSetDepthStencilState(A.noDepth,0);
        g_ctx->OMSetBlendState(nullptr,nullptr,~0u);
        g_ctx->RSSetState(A.solid);
        g_ctx->IASetInputLayout(nullptr); g_ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        g_ctx->VSSetShader(A.postVs,nullptr,0); g_ctx->PSSetShader(A.postPs,nullptr,0);
        ID3D11ShaderResourceView* inputs[] = {A.srv,A.depthSrv};
        g_ctx->PSSetShaderResources(0,2,inputs); g_ctx->Draw(3,0);
        g_ctx->OMSetRenderTargets(1,&A.postRtv,nullptr);
        g_ctx->PSSetShader(A.compositePs,nullptr,0); g_ctx->PSSetShaderResources(2,1,&A.aoSrv); g_ctx->Draw(3,0);
        ID3D11ShaderResourceView* none[3] = {}; g_ctx->PSSetShaderResources(0,3,none);
    }
    g_ctx->OMSetRenderTargets(1, &oldR, oldD); if (n) g_ctx->RSSetViewports(1, &oldV); Drop(oldR); Drop(oldD);
    previewBench.End();
}

// ------------------------------------------------------------ the small pictures of the list
// Each is drawn once, from the piece itself, and kept in the cache folder (clothes_pictures.bin: a stamp, then key, size and a JPEG of each)
constexpr int kPic = 192, kFiner = 3; constexpr uint32_t kMark = 0x43495043;
struct Record { uint32_t mark, size; uint64_t key; };
struct Picture { GpuTex tex; int seen = 0; bool bad = false; };
struct Id { int item = -1, kit = 0; uint32_t dye = 0, head = 0; Id(int i = -1, int k = 0, uint32_t d = 0, uint32_t h = 0) : item(i), kit(k), dye(d), head(h) {} bool operator<(const Id& o) const { return std::tie(item, kit, dye, head) < std::tie(o.item, o.kit, o.dye, o.head); } bool operator==(const Id& o) const { return item == o.item && kit == o.kit && dye == o.dye && head == o.head; } };      // a model, which of its colours, and for hair the colour it is dyed and whose head it is shown on
struct Making { Id item; Piece piece; std::future<Loaded> job; ID3D11Texture2D* copy = nullptr; int frames = 0; bool whole = true; double since = 0; };
struct Pictures {
    std::map<Id, Picture> have; std::vector<Making> making; std::vector<Id> asked, wanted; int missing = 0, reads = 0; size_t rest = 0; int frames = 0, slow = 0; float worst = 0;      // asked: of the colours at the right; wanted: of the items in sight without one, then of those next to them
    std::wstring file; std::map<uint64_t, std::pair<uint64_t, uint32_t>> kept; bool opened = false;
    ID3D11Texture2D *msaa = nullptr, *z = nullptr, *flat = nullptr; ID3D11RenderTargetView* rtv = nullptr; ID3D11DepthStencilView* dsv = nullptr;
} P;

IWICImagingFactory* Wic() { static IWICImagingFactory* f = [] { IWICImagingFactory* x = nullptr; CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&x)); return x; }(); return f; }
bool ToJpeg(const std::vector<uint8_t>& bgr, std::vector<uint8_t>& out) {
    IStream* s = nullptr; IWICBitmapEncoder* e = nullptr; IWICBitmapFrameEncode* f = nullptr; IPropertyBag2* bag = nullptr; WICPixelFormatGUID pf = GUID_WICPixelFormat24bppBGR; bool ok = false;
    if (Wic() && SUCCEEDED(CreateStreamOnHGlobal(nullptr, TRUE, &s)) && SUCCEEDED(Wic()->CreateEncoder(GUID_ContainerFormatJpeg, nullptr, &e)) && SUCCEEDED(e->Initialize(s, WICBitmapEncoderNoCache)) && SUCCEEDED(e->CreateNewFrame(&f, &bag))) {
        PROPBAG2 o = {}; o.pstrName = const_cast<wchar_t*>(L"ImageQuality"); VARIANT v; VariantInit(&v); v.vt = VT_R4; v.fltVal = 0.92f; bag->Write(1, &o, &v);
        if (SUCCEEDED(f->Initialize(bag)) && SUCCEEDED(f->SetSize(kPic, kPic)) && SUCCEEDED(f->SetPixelFormat(&pf)) && SUCCEEDED(f->WritePixels(kPic, kPic * 3, (UINT)bgr.size(), const_cast<BYTE*>(bgr.data()))) && SUCCEEDED(f->Commit()) && SUCCEEDED(e->Commit())) {
            HGLOBAL g; STATSTG st = {}; if (SUCCEEDED(GetHGlobalFromStream(s, &g)) && SUCCEEDED(s->Stat(&st, STATFLAG_NONAME))) { const uint8_t* p = (const uint8_t*)GlobalLock(g); out.assign(p, p + st.cbSize.QuadPart); GlobalUnlock(g); ok = true; }
        }
    }
    Drop(bag); Drop(f); Drop(e); Drop(s); return ok;
}
bool FromJpeg(std::vector<uint8_t>& in, std::vector<uint8_t>& rgba) {
    IWICStream* s = nullptr; IWICBitmapDecoder* d = nullptr; IWICBitmapFrameDecode* f = nullptr; IWICFormatConverter* c = nullptr; UINT w = 0, h = 0; bool ok = false;
    if (Wic() && SUCCEEDED(Wic()->CreateStream(&s)) && SUCCEEDED(s->InitializeFromMemory(in.data(), (DWORD)in.size())) && SUCCEEDED(Wic()->CreateDecoderFromStream(s, nullptr, WICDecodeMetadataCacheOnDemand, &d)) && SUCCEEDED(d->GetFrame(0, &f)) && SUCCEEDED(f->GetSize(&w, &h)) && w == kPic && h == kPic &&
        SUCCEEDED(Wic()->CreateFormatConverter(&c)) && SUCCEEDED(c->Initialize(f, GUID_WICPixelFormat32bppRGBA, WICBitmapDitherTypeNone, nullptr, 0, WICBitmapPaletteTypeCustom))) { rgba.resize(kPic * kPic * 4); ok = SUCCEEDED(c->CopyPixels(nullptr, kPic * 4, (UINT)rgba.size(), rgba.data())); }
    Drop(c); Drop(f); Drop(d); Drop(s); return ok;
}
uint64_t KeyOf(const Id& id) { const Item& x = A.items[id.item]; uint64_t h = 0xCBF29CE484222325ull; auto add = [&](const void* p, size_t n) { for (size_t i = 0; i < n; i++) h = (h ^ ((const uint8_t*)p)[i]) * 0x100000001B3ull; }; add(x.name.data(), x.name.size()); add(&x.category, 4); add(&x.kits[id.kit].first, 4); add(&x.kits[id.kit].second, 4); if (id.dye) add(&id.dye, 4); if (id.head) add(&id.head, 4); return h; }
void OpenPictures() {
    if (P.opened) return; P.opened = true; namespace fs = std::filesystem; const fs::path path = fs::path(A.paths.cache) / "clothes_pictures.bin"; P.file = path.wstring(); std::error_code ec;
    std::string stamp = "clothes pictures 9 " + world_index::Stamp(A.paths); stamp.resize(256); uint64_t at = 256; const uint64_t size = fs::exists(path, ec) ? fs::file_size(path, ec) : 0; bool good = false;
    if (size >= 256) { std::ifstream in(path, std::ios::binary); std::string s(256, 0); in.read(s.data(), 256); good = in && s == stamp; Record r; while (good && at + sizeof r <= size) { in.seekg(at); in.read((char*)&r, sizeof r); if (!in || r.mark != kMark || at + sizeof r + r.size > size) break; P.kept[r.key] = {at + sizeof r, r.size}; at += sizeof r + r.size; } }
    if (!good) { std::ofstream o(path, std::ios::binary | std::ios::trunc); o.write(stamp.data(), 256); } else if (at < size) fs::resize_file(path, at, ec);        // the last one was not written to its end
}
void Keep(uint64_t key, const std::vector<uint8_t>& jpeg) {
    std::ofstream o(P.file, std::ios::binary | std::ios::app); o.seekp(0, std::ios::end); const uint64_t at = (uint64_t)o.tellp(); const Record r = {kMark, (uint32_t)jpeg.size(), key};
    o.write((const char*)&r, sizeof r); o.write((const char*)jpeg.data(), jpeg.size()); o.flush(); if (o) P.kept[key] = {at + sizeof r, r.size};
}
// the side a thing is looked at from
View Looking(const Piece& p) {
    float yaw = -1.2f, pitch = 0.08f; const uint32_t c = p.category;
    if (p.place == Shoes) yaw = -0.45f, pitch = 0.3f; else if (p.place == Hat) yaw = -1.0f, pitch = 0.15f; else if (p.place == Wrist) yaw = -1.1f, pitch = 0.3f; else if (p.place == Ears) yaw = -0.35f; else if (c == 0x36F78B53 || c == 0xA0D27180) yaw = 1.95f, pitch = 0.1f; else if (c == HAIR) yaw = -0.9f;
    const float cp = cosf(pitch), z[3] = {cp * cosf(yaw), cp * sinf(yaw), sinf(pitch)}, x[3] = {-sinf(yaw), cosf(yaw), 0}, y[3] = {z[1] * x[2] - z[2] * x[1], z[2] * x[0] - z[0] * x[2], z[0] * x[1] - z[1] * x[0]}; const float* ax[3] = {x, y, z};
    auto each = [&](auto&& f) { for (auto& m : p.parts) for (size_t i = 0; i + 2 < m.mesh.pos.size(); i += 3) f(&m.mesh.pos[i]); if (p.strands) for (size_t i = 0; i < p.strands->points.size(); i += 7) f(p.strands->points[i].p); };
    float far_ = 0, near_ = 9; bool left = false; each([&](const float* q) { left |= q[0] > 0; far_ = std::max(far_, fabsf(q[0])); near_ = std::min(near_, fabsf(q[0])); }); const bool pair = left && near_ > far_ * 0.25f && p.place != Wrist;       // one on each side: the left one fills the picture
    float lo[3] = {99, 99, 99}, hi[3] = {-99, -99, -99}; each([&](const float* q) { if (pair && q[0] < 0) return; for (int k = 0; k < 3; k++) { const float v = q[0] * ax[k][0] + q[1] * ax[k][1] + q[2] * ax[k][2]; lo[k] = std::min(lo[k], v); hi[k] = std::max(hi[k], v); } });
    if (lo[0] > hi[0]) for (int k = 0; k < 3; k++) lo[k] = -0.1f, hi[k] = 0.1f;
    View v = {yaw, pitch, std::max(0.012f, std::max(hi[0] - lo[0], hi[1] - lo[1]) * 0.53f) / tanf(0.3f) + (hi[2] - lo[2]) / 2, {}}; for (int i = 0; i < 3; i++) for (int k = 0; k < 3; k++) v.target[i] += (lo[k] + hi[k]) / 2 * ax[k][i]; return v;
}
bool DrawPicture(Making& m, bool anyway) {
    Piece& p = m.piece; bool all = true; for (auto& x : p.parts) all &= Bind(p, x, false, true); if (m.item.head) for (auto& q : A.worn) if (q.place == Face) { all &= q.ready; for (auto& x : q.parts) all &= Bind(q, x, false, true); } if (!all && !anyway) return false; m.whole = all;
    if (!P.msaa) {
        D3D11_TEXTURE2D_DESC d = {}; d.Width = d.Height = kPic * kFiner; d.MipLevels = d.ArraySize = 1; d.Format = DXGI_FORMAT_R8G8B8A8_UNORM; d.SampleDesc.Count = 4; d.BindFlags = D3D11_BIND_RENDER_TARGET; g_dev->CreateTexture2D(&d, nullptr, &P.msaa);
        d.Format = DXGI_FORMAT_D32_FLOAT; d.BindFlags = D3D11_BIND_DEPTH_STENCIL; g_dev->CreateTexture2D(&d, nullptr, &P.z); d.Format = DXGI_FORMAT_R8G8B8A8_UNORM; d.SampleDesc.Count = 1; d.BindFlags = D3D11_BIND_SHADER_RESOURCE; g_dev->CreateTexture2D(&d, nullptr, &P.flat);
        if (!P.msaa || !P.z || !P.flat) return false; g_dev->CreateRenderTargetView(P.msaa, nullptr, &P.rtv); g_dev->CreateDepthStencilView(P.z, nullptr, &P.dsv);
    }
    D3D11_TEXTURE2D_DESC d = {}; d.Width = d.Height = kPic * kFiner; d.MipLevels = d.ArraySize = 1; d.Format = DXGI_FORMAT_R8G8B8A8_UNORM; d.SampleDesc.Count = 1; d.Usage = D3D11_USAGE_STAGING; d.CPUAccessFlags = D3D11_CPU_ACCESS_READ; if (FAILED(g_dev->CreateTexture2D(&d, nullptr, &m.copy))) return false;
    ID3D11RenderTargetView* oldR = nullptr; ID3D11DepthStencilView* oldD = nullptr; g_ctx->OMGetRenderTargets(1, &oldR, &oldD); UINT n = 1; D3D11_VIEWPORT oldV; g_ctx->RSGetViewports(&n, &oldV);
    const float bg[4] = {0.30f, 0.32f, 0.355f, 1}; g_ctx->ClearRenderTargetView(P.rtv, bg); g_ctx->ClearDepthStencilView(P.dsv, D3D11_CLEAR_DEPTH, 1, 0); g_ctx->OMSetRenderTargets(1, &P.rtv, P.dsv);
    const D3D11_VIEWPORT vp = {0, 0, (float)(kPic * kFiner), (float)(kPic * kFiner), 0, 1}; g_ctx->RSSetViewports(1, &vp); Frame f = {}; Matrices(Looking(p), kPic, kPic, f); f.bake[3] = Green(); Common(f); g_ctx->OMSetDepthStencilState(A.depth, 0); g_ctx->RSSetState(A.solid);
    if (m.item.head) for (auto& q : A.worn) if (q.place == Face) for (auto& x : q.parts) { Bind(q, x, false, true); DrawPart(x); }        // hair on the head it is for: what is shaved into it shows by the skin
    for (auto& x : p.parts) { Bind(p, x, false, true); DrawPart(x); }
    if (p.strands && A.hair) { hair::Lighting l; memcpy(l.m, f.m, 96); l.height = 2 * tanf(0.3f) / (kPic * kFiner); l.lit = false; hair::Draw(*p.strands, *A.hair, p.own ? p.own : p.usual, l); }
    Unbind(); g_ctx->ResolveSubresource(P.flat, 0, P.msaa, 0, DXGI_FORMAT_R8G8B8A8_UNORM); g_ctx->CopyResource(m.copy, P.flat); g_ctx->OMSetRenderTargets(1, &oldR, oldD); if (n) g_ctx->RSSetViewports(1, &oldV); Drop(oldR); Drop(oldD);
    p.Release(); return true;
}
// The picture of an item, or null: then it is asked for
ID3D11ShaderResourceView* PictureOf(const Id& item, bool ask = false) {
    Picture& x = P.have[item]; x.seen = ImGui::GetFrameCount(); if (x.tex.srv || x.bad) return x.tex.srv;
    auto k = P.kept.find(KeyOf(item)); if (k != P.kept.end()) {
        if (P.reads >= 12) { P.missing++; return nullptr; } P.reads++; std::vector<uint8_t> j(k->second.second), px; std::ifstream in(P.file, std::ios::binary); in.seekg(k->second.first); in.read((char*)j.data(), j.size());
        if (in && FromJpeg(j, px)) { x.tex.Upload(px.data(), kPic, kPic); return x.tex.srv; } P.kept.erase(k);
    }
    P.missing++; (ask ? P.asked : P.wanted).push_back(item); return nullptr;
}
void MakePictures() {
    { const float t = ImGui::GetIO().DeltaTime * 1000; if (ImGui::GetTime() > 3) P.frames++, P.slow += t > 25, P.worst = std::max(P.worst, t); } P.reads = 0; if (atlas::state() != atlas::Ready && atlas::state() != atlas::Failed) return; const double now = ImGui::GetTime(); int drawn = 0;
    for (size_t i = 0; i < P.making.size();) {
        Making& m = P.making[i]; bool done = false, bad = false;
        if (m.job.valid()) { if (m.job.wait_for(std::chrono::seconds(0)) == std::future_status::ready) { Loaded l = m.job.get(); Fill(m.piece, l); m.since = now; bad = m.piece.parts.empty() && !m.piece.strands; } }
        else if (!m.copy) { if (drawn < 3 && DrawPicture(m, now - m.since > 8)) drawn++; }
        else {
            D3D11_MAPPED_SUBRESOURCE r; const HRESULT hr = g_ctx->Map(m.copy, 0, D3D11_MAP_READ, D3D11_MAP_FLAG_DO_NOT_WAIT, &r);
            if (SUCCEEDED(hr)) {
                std::vector<uint8_t> px(kPic * kPic * 4), bgr(kPic * kPic * 3), j; for (int y = 0; y < kPic; y++) for (int x = 0; x < kPic * 4; x++) { int all = 0; for (int v = 0; v < kFiner; v++) for (int u = 0; u < kFiner; u++) all += ((const uint8_t*)r.pData)[(size_t)(y * kFiner + v) * r.RowPitch + (x / 4 * kFiner + u) * 4 + x % 4]; px[y * kPic * 4 + x] = (uint8_t)((all + kFiner * kFiner / 2) / (kFiner * kFiner)); }
                g_ctx->Unmap(m.copy, 0);
                for (int k = 0; k < kPic * kPic; k++) bgr[k * 3] = px[k * 4 + 2], bgr[k * 3 + 1] = px[k * 4 + 1], bgr[k * 3 + 2] = px[k * 4], px[k * 4 + 3] = 255;
                Picture& x = P.have[m.item]; x.tex.Upload(px.data(), kPic, kPic); if (m.whole && ToJpeg(bgr, j)) Keep(KeyOf(m.item), j); done = true;
            } else if (hr != DXGI_ERROR_WAS_STILL_DRAWING) bad = true;
        }
        if (bad) P.have[m.item].bad = true; if (done || bad) { m.piece.Release(); Drop(m.copy); P.making.erase(P.making.begin() + i); } else i++;
    }
    if (A.queue.empty() && A.jobs.empty()) for (auto* list : {&P.asked, &P.wanted}) for (const Id& item : *list) {           // (what is put on comes first)
        if (P.making.size() >= (P.missing ? 10u : 4u)) break; bool has = false; for (auto& m : P.making) has |= m.item == item; if (has) continue;
        Making m; m.item = item; const Kit* k = A.lib->all.Find(A.items[item.item].kits[item.kit].first); if (!k || !MakePiece(*k, A.items[item.item].kits[item.kit].second, m.piece, true)) { P.have[item].bad = true; continue; }
        if (item.dye) m.piece.own = item.dye;
        if (m.piece.category == HAIR) { int heavy = 0; for (auto& o : P.making) heavy += o.piece.category == HAIR && !(item.dye && o.item.item == item.item && o.item.kit == item.kit); if (heavy >= 6) continue; }       // up to 45 MB each
        m.job = std::async(std::launch::async, Reader(m.piece, false, item.dye != 0)); P.making.push_back(std::move(m));
    }
    P.asked.clear(); if (P.have.size() > 400) for (auto i = P.have.begin(); i != P.have.end();) if (!i->second.bad && i->second.seen < ImGui::GetFrameCount() - 200) { i->second.tex.Release(); i = P.have.erase(i); } else ++i;
}
// testing aid: how long the pictures took
void Told(const char* what) { if (const char* f = getenv("TTPF_PICTURES")) if (FILE* o = fopen(f, "a")) { fprintf(o, "%.2f %s have %d kept %d, frames %d, over 25 ms %d, longest %.0f ms\n", ImGui::GetTime(), what, (int)P.have.size(), (int)P.kept.size(), P.frames, P.slow, P.worst); fclose(o); } }
void DropPictures() { Told("end"); for (auto& m : P.making) { if (m.job.valid()) m.job.wait(); m.piece.Release(); Drop(m.copy); } P.making.clear(); { std::lock_guard<std::mutex> l(grown.m); grown.strands.reset(); } for (auto& [i, x] : P.have) x.tex.Release(); P.have.clear(); Drop(P.msaa); Drop(P.z); Drop(P.flat); Drop(P.rtv); Drop(P.dsv); }

// ------------------------------------------------------------ out of the program: GLB, its colours baked into pictures
bool Png(int w, int h, const std::vector<uint8_t>& rgba, std::vector<uint8_t>& out) {
    IWICImagingFactory* f = nullptr; IStream* s = nullptr; IWICBitmapEncoder* e = nullptr; IWICBitmapFrameEncode* fr = nullptr; bool ok = false; WICPixelFormatGUID pf = GUID_WICPixelFormat32bppBGRA;
    std::vector<uint8_t> b(rgba); for (size_t i = 0; i < b.size(); i += 4) std::swap(b[i], b[i + 2]);
    if (SUCCEEDED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&f))) && SUCCEEDED(CreateStreamOnHGlobal(nullptr, TRUE, &s)) && SUCCEEDED(f->CreateEncoder(GUID_ContainerFormatPng, nullptr, &e)) &&
        SUCCEEDED(e->Initialize(s, WICBitmapEncoderNoCache)) && SUCCEEDED(e->CreateNewFrame(&fr, nullptr)) && SUCCEEDED(fr->Initialize(nullptr)) && SUCCEEDED(fr->SetSize(w, h)) && SUCCEEDED(fr->SetPixelFormat(&pf)) &&
        SUCCEEDED(fr->WritePixels(h, w * 4, w * h * 4, b.data())) && SUCCEEDED(fr->Commit()) && SUCCEEDED(e->Commit())) {
        HGLOBAL g; STATSTG st = {}; if (SUCCEEDED(GetHGlobalFromStream(s, &g)) && SUCCEEDED(s->Stat(&st, STATFLAG_NONAME))) { const uint8_t* p = (const uint8_t*)GlobalLock(g); out.assign(p, p + st.cbSize.QuadPart); GlobalUnlock(g); ok = true; }
    }
    Drop(fr); Drop(e); Drop(s); Drop(f); return ok;
}
// colour spreads over the seams into the empty texels, so that no gap shows between the pieces
void Spread(std::vector<uint8_t>& c, std::vector<uint8_t>& n, int w, int h, int rounds) {
    std::vector<uint32_t> edge, next; auto full = [&](size_t i) { return n[i * 4 + 3] != 0; };
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { const size_t i = (size_t)y * w + x; if (full(i) && ((x && !full(i - 1)) || (x + 1 < w && !full(i + 1)) || (y && !full(i - w)) || (y + 1 < h && !full(i + w)))) edge.push_back((uint32_t)i); }
    for (int r = 0; r < rounds; r++, edge.swap(next)) { next.clear(); for (uint32_t i : edge) { const int x = i % w, y = i / w; auto to = [&](uint32_t j) { if (full(j)) return; memcpy(&c[j * 4ull], &c[i * 4ull], 4); memcpy(&n[j * 4ull], &n[i * 4ull], 4); next.push_back(j); }; if (x) to(i - 1); if (x + 1 < w) to(i + 1); if (y) to(i - w); if (y + 1 < h) to(i + w); } }
}
// The skeleton that goes into a file: the game's own, the bones of all that is saved, and of those what is needed
struct Bones {
    rig::Skeleton all; std::vector<int> to, joints; bool any = false;        // to: a bone's place among the joints, -1: left out
    void Collect(const std::vector<int>& ids) {
        try { all = rig::Main(A.meshes->files(), A.man); } catch (...) { return; } std::vector<char> keep;
        for (int id : ids) for (auto& p : A.worn) if (p.id == id) { all.Add(p.bones); if (p.place == Wrist) { rig::M4 m; all.Wrist(m); } } keep.assign(all.bones.size(), 0);
        for (int id : ids) for (auto& p : A.worn) if (p.id == id) for (auto& x : p.parts) for (uint32_t h : x.mesh.bones) if (auto k = all.at.find(h); k != all.at.end()) keep[k->second] = 1;
        for (size_t i = 0; i < keep.size(); i++) if (keep[i] || !all.bones[i].name.compare(0, 5, "SKEL_")) for (int k = (int)i, d = 0; k >= 0 && d < 200; k = all.bones[k].parent, d++) keep[k] = 1;
        to.assign(keep.size(), -1); for (size_t i = 0; i < keep.size(); i++) if (keep[i]) to[i] = (int)joints.size(), joints.push_back((int)i); any = !joints.empty();
    }
    // the joints and weights of a vertex, heaviest first and together 255
    void Vertex(const raw::Worn& m, size_t v, uint16_t* j, uint8_t* w) const {
        std::pair<int, int> x[8]; int n = 0, sum = 0; memset(j, 0, 16); memset(w, 0, 8);
        if (!m.weights.empty()) for (int k = 0; k < 8; k++) if (const int g = m.weights[v * 8 + k]) { auto b = all.at.find(m.bones[m.joints[v * 8 + k]]); if (b == all.at.end()) continue; const int t = to[b->second]; int i = 0; while (i < n && x[i].second != t) i++; if (i == n) x[n++] = {0, t}; x[i].first += g; sum += g; }
        if (!sum) { const float* q = &m.pos[v * 3]; double best = 1e9; int t = 0; for (size_t i = 0; i < joints.size(); i++) { const auto& b = all.bones[joints[i]]; if (b.name.compare(0, 5, "SKEL_")) continue; double d = 0; for (int k = 0; k < 3; k++) d += (q[k] - b.world[12 + k]) * (q[k] - b.world[12 + k]); if (d < best) best = d, t = (int)i; } j[0] = (uint16_t)t; w[0] = 255; return; }       // bones the file names but nobody has: the nearest one
        std::sort(x, x + n, [](auto& a, auto& b) { return a.first > b.first; }); int left = 255; for (int i = 0; i < n; i++) { const int g = std::min(left, (x[i].first * 255 + sum / 2) / sum); j[i] = g ? (uint16_t)x[i].second : 0; w[i] = (uint8_t)g; left -= g; } w[0] = (uint8_t)(w[0] + left);
    }
};
bool SaveGlb(const std::vector<int>& ids, const std::wstring& path, std::string& said) {
    const int N = 2048; ID3D11Texture2D *t[2] = {}, *back = nullptr; ID3D11RenderTargetView* v[2] = {};
    D3D11_TEXTURE2D_DESC d = {}; d.Width = d.Height = N; d.MipLevels = d.ArraySize = 1; d.Format = DXGI_FORMAT_R8G8B8A8_UNORM; d.SampleDesc.Count = 1; d.BindFlags = D3D11_BIND_RENDER_TARGET;
    for (int i = 0; i < 2; i++) { g_dev->CreateTexture2D(&d, nullptr, &t[i]); if (t[i]) g_dev->CreateRenderTargetView(t[i], nullptr, &v[i]); } d.BindFlags = 0; d.Usage = D3D11_USAGE_STAGING; d.CPUAccessFlags = D3D11_CPU_ACCESS_READ; g_dev->CreateTexture2D(&d, nullptr, &back);
    auto end = [&](bool ok, const std::string& s) { for (int i = 0; i < 2; i++) { Drop(v[i]); Drop(t[i]); } Drop(back); said = s; return ok; }; if (!v[0] || !v[1] || !back) return end(false, "The graphics card has no room for the pictures.");
    std::vector<uint8_t> bin; std::string views, accessors, images, textures, materials, meshes, nodes, roots; int nv = 0, na = 0, ni = 0, nm = 0, nn = 0, skipped = 0; char b[600];
    auto view = [&](const void* p, size_t n, int target) { while (bin.size() % 4) bin.push_back(0); snprintf(b, sizeof b, "%s{\"buffer\":0,\"byteOffset\":%zu,\"byteLength\":%zu%s}", nv ? "," : "", bin.size(), n, target == 1 ? ",\"target\":34962" : target == 2 ? ",\"target\":34963" : ""); views += b; bin.insert(bin.end(), (const uint8_t*)p, (const uint8_t*)p + n); return nv++; };
    Bones rig; rig.Collect(ids);
    // joints and weights as two sets of four; gives what to add to the attributes
    auto skin = [&](const std::vector<uint16_t>& J, const std::vector<uint8_t>& W) {
        std::string o; const size_t n = W.size() / 8; bool more = false; for (size_t i = 0; i < W.size() && !more; i += 8) more = W[i + 4] != 0;
        for (int set = 0; set < 1 + more; set++) {
            std::vector<uint16_t> j(n * 4); std::vector<uint8_t> w(n * 4); for (size_t i = 0; i < n * 4; i++) j[i] = J[i / 4 * 8 + set * 4 + i % 4], w[i] = W[i / 4 * 8 + set * 4 + i % 4]; const int a = view(j.data(), j.size() * 2, 1), c = view(w.data(), w.size(), 1);
            snprintf(b, sizeof b, ",{\"bufferView\":%d,\"componentType\":5123,\"count\":%zu,\"type\":\"VEC4\"},{\"bufferView\":%d,\"componentType\":5121,\"normalized\":true,\"count\":%zu,\"type\":\"VEC4\"}", a, n, c, n); accessors += b; snprintf(b, sizeof b, ",\"JOINTS_%d\":%d,\"WEIGHTS_%d\":%d", set, na, set, na + 1); o += b; na += 2;
        }
        return o;
    };
    ID3D11RenderTargetView* oldR = nullptr; ID3D11DepthStencilView* oldD = nullptr; g_ctx->OMGetRenderTargets(1, &oldR, &oldD); UINT k = 1; D3D11_VIEWPORT oldV; g_ctx->RSGetViewports(&k, &oldV);
    for (int id : ids) for (auto& p : A.worn) if (p.id == id) {
        std::string prims; std::map<std::array<uint64_t, 5>, std::vector<const Part*>> groups;       // parts of the same material share their pictures
        for (auto& x : p.parts) groups[{x.cloth, x.colour, x.normal, x.mask, x.ids}].push_back(&x);
        for (auto& [key, list] : groups) {
            float low[2] = {FLT_MAX, FLT_MAX}, high[2] = {-FLT_MAX, -FLT_MAX}; for (auto* x : list) for (size_t i = 0; i < x->mesh.uv.size(); i++) low[i & 1] = std::min(low[i & 1], x->mesh.uv[i]), high[i & 1] = std::max(high[i & 1], x->mesh.uv[i]);
            for (float& l : low) l = floorf(l + 1e-3f); int tiles[2]; for (int i = 0; i < 2; i++) tiles[i] = std::clamp((int)ceilf(high[i] - 1e-3f - low[i]), 1, 4);        // the picture repeats: what lies beyond it is drawn into it too
            Frame f = {}; f.bake[0] = 1; f.bake[3] = 1;
            const float zero[4] = {}; for (auto* x : v) g_ctx->ClearRenderTargetView(x, zero); g_ctx->OMSetRenderTargets(2, v, nullptr); const D3D11_VIEWPORT vp = {0, 0, (float)N, (float)N, 0, 1}; g_ctx->RSSetViewports(1, &vp); g_ctx->OMSetDepthStencilState(A.noDepth, 0); g_ctx->RSSetState(A.solid);
            for (int t = tiles[0] * tiles[1]; t--;) { f.bake[1] = low[0] + t % tiles[0]; f.bake[2] = low[1] + t / tiles[0]; Common(f); for (auto* x : list) { Bind(p, *x, false); DrawPart(*x); } } Unbind();
            std::vector<uint8_t> px[2]; for (int i = 0; i < 2; i++) { g_ctx->CopyResource(back, t[i]); D3D11_MAPPED_SUBRESOURCE m; if (FAILED(g_ctx->Map(back, 0, D3D11_MAP_READ, 0, &m))) continue; px[i].resize((size_t)N * N * 4); for (int y = 0; y < N; y++) memcpy(&px[i][(size_t)y * N * 4], (uint8_t*)m.pData + (size_t)y * m.RowPitch, N * 4); g_ctx->Unmap(back, 0); }
            if (px[0].empty() || px[1].empty()) continue; Spread(px[0], px[1], N, N, 12);
            const bool cut = list[0]->cut && list[0]->colour; for (size_t i = 0; i < px[0].size(); i += 4) { if (!cut) px[0][i + 3] = 255; if (!px[1][i + 3]) px[1][i] = px[1][i + 1] = 128, px[1][i + 2] = 255; if (Green() > 0) px[1][i + 1] = 255 - px[1][i + 1]; px[1][i + 3] = 255; }        // glTF: green points up the picture
            std::vector<uint8_t> png; int tex[2]; for (int i = 0; i < 2; i++) { if (!Png(N, N, px[i], png)) return end(false, "Could not write a picture."); const int w = view(png.data(), png.size(), 0); snprintf(b, sizeof b, "%s{\"bufferView\":%d,\"mimeType\":\"image/png\"}", ni ? "," : "", w); images += b; snprintf(b, sizeof b, "%s{\"source\":%d}", ni ? "," : "", ni); textures += b; tex[i] = ni++; }
            snprintf(b, sizeof b, "%s{\"name\":\"%s_%d\",\"pbrMetallicRoughness\":{\"baseColorTexture\":{\"index\":%d},\"metallicFactor\":0,\"roughnessFactor\":%s},\"normalTexture\":{\"index\":%d},\"doubleSided\":true%s}", nm ? "," : "", Short(p.name).c_str(), nm, tex[0], p.place == Body || p.place == Face ? "0.55" : "0.8", tex[1], cut ? ",\"alphaMode\":\"MASK\",\"alphaCutoff\":0.35" : ""); materials += b; const int mat = nm++;
            for (auto* x : list) {
                const raw::Worn& m = x->mesh; const size_t n = m.pos.size() / 3; std::vector<float> P(n * 3), Q(n * 3), U(n * 2); float lo[3] = {FLT_MAX, FLT_MAX, FLT_MAX}, hi[3] = {-FLT_MAX, -FLT_MAX, -FLT_MAX};
                for (size_t i = 0; i < n; i++) {
                    const float *a = &m.pos[i * 3], *c = &m.nrm[i * 3]; const float q[3] = {a[0], a[2], -a[1]}; float r[3] = {c[0], c[2], -c[1]}; const float l = sqrtf(r[0] * r[0] + r[1] * r[1] + r[2] * r[2]); for (float& y : r) y = l > 1e-9f ? y / l : 0; if (!(l > 1e-9f)) r[1] = 1;
                    for (int j = 0; j < 3; j++) { P[i * 3 + j] = q[j]; Q[i * 3 + j] = r[j]; lo[j] = std::min(lo[j], q[j]); hi[j] = std::max(hi[j], q[j]); } U[i * 2] = m.uv[i * 2] - low[0]; U[i * 2 + 1] = m.uv[i * 2 + 1] - low[1];
                }
                double way = 0; std::vector<uint32_t> I = m.idx; for (size_t i = 0; i + 2 < I.size(); i += 3) { const float *a = &P[I[i] * 3], *c = &P[I[i + 1] * 3], *e = &P[I[i + 2] * 3], *q = &Q[I[i] * 3]; for (int j = 0; j < 3; j++) { const int s = (j + 1) % 3, y = (j + 2) % 3; way += ((c[s] - a[s]) * (e[y] - a[y]) - (c[y] - a[y]) * (e[s] - a[s])) * q[j]; } }
                if (way < 0) for (size_t i = 0; i + 2 < I.size(); i += 3) std::swap(I[i + 1], I[i + 2]);
                const int vP = view(P.data(), P.size() * 4, 1), vN = view(Q.data(), Q.size() * 4, 1), vU = view(U.data(), U.size() * 4, 1), vI = view(I.data(), I.size() * 4, 2);
                snprintf(b, sizeof b, "%s{\"bufferView\":%d,\"componentType\":5126,\"count\":%zu,\"type\":\"VEC3\",\"min\":[%.7g,%.7g,%.7g],\"max\":[%.7g,%.7g,%.7g]},{\"bufferView\":%d,\"componentType\":5126,\"count\":%zu,\"type\":\"VEC3\"},{\"bufferView\":%d,\"componentType\":5126,\"count\":%zu,\"type\":\"VEC2\"},{\"bufferView\":%d,\"componentType\":5125,\"count\":%zu,\"type\":\"SCALAR\"}",
                    na ? "," : "", vP, n, lo[0], lo[1], lo[2], hi[0], hi[1], hi[2], vN, n, vU, n, vI, I.size()); accessors += b; const int p0 = na; na += 4; std::string more; if (rig.any) { std::vector<uint16_t> J(n * 8); std::vector<uint8_t> W(n * 8); for (size_t i = 0; i < n; i++) rig.Vertex(m, i, &J[i * 8], &W[i * 8]); more = skin(J, W); }
                snprintf(b, sizeof b, "%s{\"attributes\":{\"POSITION\":%d,\"NORMAL\":%d,\"TEXCOORD_0\":%d", prims.empty() ? "" : ",", p0, p0 + 1, p0 + 2); prims += b + more; snprintf(b, sizeof b, "},\"indices\":%d,\"material\":%d}", p0 + 3, mat); prims += b;
            }
        }
        if (p.strands) {          // strands as thin ribbons that face away from the middle; fewer and wider than those on the screen, for other programs' sake
            const hair::Strands& h = *p.strands; const uint32_t each = (uint32_t)std::max<size_t>(1, (h.count + 24999) / 25000); const float wider = sqrtf((float)each) * 1.15f;
            uint8_t ramp[4][16][3]; hair::Ramp(A.hair->tables, DyeOf(p), ramp); const int W = 64, H = 32; std::vector<uint8_t> px(W * H * 4), png;
            for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { const float a = x * 15.0f / (W - 1); const int i = std::min(14, (int)a); for (int k = 0; k < 3; k++) px[(y * W + x) * 4 + k] = (uint8_t)(ramp[y / 8][i][k] + (ramp[y / 8][i + 1][k] - ramp[y / 8][i][k]) * (a - i) + 0.5f); px[(y * W + x) * 4 + 3] = 255; }
            if (!Png(W, H, px, png)) return end(false, "Could not write a picture."); const int w = view(png.data(), png.size(), 0);
            snprintf(b, sizeof b, "%s{\"bufferView\":%d,\"mimeType\":\"image/png\"}", ni ? "," : "", w); images += b; snprintf(b, sizeof b, "%s{\"source\":%d}", ni ? "," : "", ni); textures += b;
            snprintf(b, sizeof b, "%s{\"name\":\"%s_%d\",\"pbrMetallicRoughness\":{\"baseColorTexture\":{\"index\":%d},\"metallicFactor\":0,\"roughnessFactor\":0.6},\"doubleSided\":true}", nm ? "," : "", Short(p.name).c_str(), nm, ni++); materials += b; const int mat = nm++;
            // strands go with the skin of the head they stand on
            std::vector<uint16_t> SJ; std::vector<uint8_t> SW; std::vector<std::pair<const raw::Worn*, size_t>> skinAt; std::vector<float> skinPos; if (rig.any) for (auto& q : A.worn) if (q.category == 0x378AD10C) for (auto& y : q.parts) for (size_t i = 0; i < y.mesh.pos.size(); i += 3) { skinAt.push_back({&y.mesh, i / 3}); skinPos.insert(skinPos.end(), &y.mesh.pos[i], &y.mesh.pos[i] + 3); }
            const int head = rig.any ? rig.all.Find("SKEL_Head") : -1;
            std::vector<float> P, Q, U; std::vector<uint32_t> I; float lo[3] = {FLT_MAX, FLT_MAX, FLT_MAX}, hi[3] = {-FLT_MAX, -FLT_MAX, -FLT_MAX}; uint32_t turn = 0;
            for (auto& g : h.groups) for (uint32_t i = 0; i < g.strands; i++) {
                if (turn++ % each) continue; const hair::Point* s = &h.shown()[g.first + (size_t)i * g.points]; const uint32_t n = std::min(g.points, 20u);
                if (fabsf(s[0].p[0] - s[g.points - 1].p[0]) + fabsf(s[0].p[1] - s[g.points - 1].p[1]) + fabsf(s[0].p[2] - s[g.points - 1].p[2]) < 1e-4f) continue; const uint32_t first = (uint32_t)(P.size() / 3);
                uint16_t sj[8] = {}; uint8_t sw[8] = {255}; if (rig.any) { float best = 1e9f; size_t k = 0; for (size_t v = 0; v < skinAt.size(); v++) { const float *y = &skinPos[v * 3], x0 = y[0] - s[0].p[0], x1 = y[1] - s[0].p[1], x2 = y[2] - s[0].p[2], d = x0 * x0 + x1 * x1 + x2 * x2; if (d < best) best = d, k = v; } if (!skinAt.empty()) rig.Vertex(*skinAt[k].first, skinAt[k].second, sj, sw); else if (head >= 0) sj[0] = (uint16_t)rig.to[head]; }
                for (uint32_t j = 0; j < n; j++) {
                    const uint32_t at = j * (g.points - 1) / (n - 1), a0 = j ? (j - 1) * (g.points - 1) / (n - 1) : 0, a1 = std::min(j + 1, n - 1) * (g.points - 1) / (n - 1); const float* q = s[at].p; float t[3], o[3], c[3], l = 0, d = 0;
                    for (int k = 0; k < 3; k++) { t[k] = s[a1].p[k] - s[a0].p[k]; l += t[k] * t[k]; o[k] = q[k] - h.centre[k]; } l = l > 0 ? 1 / sqrtf(l) : 0; for (int k = 0; k < 3; k++) { t[k] *= l; d += t[k] * o[k]; } l = 0; for (int k = 0; k < 3; k++) { o[k] -= t[k] * d; l += o[k] * o[k]; } l = l > 1e-12f ? 1 / sqrtf(l) : 0; for (float& x : o) x *= l; if (!l) o[2] = 1;
                    for (int k = 0; k < 3; k++) c[k] = t[(k + 1) % 3] * o[(k + 2) % 3] - t[(k + 2) % 3] * o[(k + 1) % 3]; const float half = std::max((s[at].what & 0xFFFF) * 1e-8f, 2e-5f) * wider;
                    for (int side = -1; side < 2; side += 2) { const float v[3] = {q[0] + c[0] * half * side, q[2] + c[2] * half * side, -(q[1] + c[1] * half * side)}, m[3] = {o[0], o[2], -o[1]}; for (int k = 0; k < 3; k++) { P.push_back(v[k]); Q.push_back(m[k]); lo[k] = std::min(lo[k], v[k]); hi[k] = std::max(hi[k], v[k]); } U.push_back((s[at].what >> 16 & 255) / 255.0f * 63 / 64 + 0.5f / 64); U.push_back(((s[0].what >> 24 & 3) + 0.5f) / 4); SJ.insert(SJ.end(), sj, sj + 8); SW.insert(SW.end(), sw, sw + 8); }
                    if (j) for (uint32_t k : {0u, 1u, 2u, 2u, 1u, 3u}) I.push_back(first + (j - 1) * 2 + k);
                }
            }
            if (!I.empty()) {
                const size_t n = P.size() / 3; const int vP = view(P.data(), P.size() * 4, 1), vN = view(Q.data(), Q.size() * 4, 1), vU = view(U.data(), U.size() * 4, 1), vI = view(I.data(), I.size() * 4, 2);
                snprintf(b, sizeof b, "%s{\"bufferView\":%d,\"componentType\":5126,\"count\":%zu,\"type\":\"VEC3\",\"min\":[%.7g,%.7g,%.7g],\"max\":[%.7g,%.7g,%.7g]},{\"bufferView\":%d,\"componentType\":5126,\"count\":%zu,\"type\":\"VEC3\"},{\"bufferView\":%d,\"componentType\":5126,\"count\":%zu,\"type\":\"VEC2\"},{\"bufferView\":%d,\"componentType\":5125,\"count\":%zu,\"type\":\"SCALAR\"}", na ? "," : "", vP, n, lo[0], lo[1], lo[2], hi[0], hi[1], hi[2], vN, n, vU, n, vI, I.size()); accessors += b; const int p0 = na; na += 4; std::string more; if (rig.any) more = skin(SJ, SW);
                snprintf(b, sizeof b, "%s{\"attributes\":{\"POSITION\":%d,\"NORMAL\":%d,\"TEXCOORD_0\":%d", prims.empty() ? "" : ",", p0, p0 + 1, p0 + 2); prims += b + more; snprintf(b, sizeof b, "},\"indices\":%d,\"material\":%d}", p0 + 3, mat); prims += b;
            }
        }
        if (prims.empty()) { skipped++; continue; }
        const std::string name = Short(p.name); meshes += std::string(nn ? "," : "") + "{\"name\":\"" + name + "\",\"primitives\":[" + prims + "]}"; snprintf(b, sizeof b, "%s{\"name\":\"%s\",\"mesh\":%d%s}", nn ? "," : "", name.c_str(), nn, rig.any ? ",\"skin\":0" : ""); nodes += b; roots += (nn ? "," : "") + std::to_string(nn); nn++;
    }
    g_ctx->OMSetRenderTargets(1, &oldR, oldD); if (k) g_ctx->RSSetViewports(1, &oldV); Drop(oldR); Drop(oldD); if (!nn) return end(false, "There is nothing to save.");
    std::string skins;
    if (rig.any) {       // the bones as nodes after the models', under one of their own; Y is up in the file, so what has no parent is turned
        const size_t n = rig.joints.size(); std::vector<rig::M4> rest(n); std::vector<std::vector<int>> below(n + 1); std::vector<float> back_(n * 16); std::string list; const rig::M4 up = {1, 0, 0, 0, 0, 0, -1, 0, 0, 1, 0, 0, 0, 0, 0, 1};
        for (size_t i = 0; i < n; i++) { const auto& x = rig.all.bones[rig.joints[i]]; rest[i] = rig::Mul(x.world, up); below[x.parent < 0 ? n : rig.to[x.parent]].push_back((int)i); }
        auto kids = [&](size_t i) { std::string o; for (int k : below[i]) o += (o.empty() ? "" : ",") + std::to_string(nn + k); return o.empty() ? o : ",\"children\":[" + o + "]"; };
        for (size_t i = 0; i < n; i++) {
            const auto& x = rig.all.bones[rig.joints[i]]; const rig::M4 l = x.parent < 0 ? rest[i] : rig::Mul(rest[i], rig::Inverse(rest[rig.to[x.parent]])), v = rig::Inverse(rest[i]); for (int k = 0; k < 16; k++) back_[i * 16 + k] = (float)v[k];
            double s[3], m[9], q[4]; for (int a = 0; a < 3; a++) { s[a] = sqrt(l[a * 4] * l[a * 4] + l[a * 4 + 1] * l[a * 4 + 1] + l[a * 4 + 2] * l[a * 4 + 2]); for (int c = 0; c < 3; c++) m[a * 3 + c] = l[a * 4 + c] / (s[a] > 1e-12 ? s[a] : 1); }
            const double t = m[0] + m[4] + m[8]; if (t > 0) { const double r = sqrt(t + 1) * 2; q[3] = r / 4; q[0] = (m[5] - m[7]) / r; q[1] = (m[6] - m[2]) / r; q[2] = (m[1] - m[3]) / r; }
            else { const int a = m[0] > m[4] && m[0] > m[8] ? 0 : m[4] > m[8] ? 1 : 2, c = (a + 1) % 3, e = (a + 2) % 3; const double r = sqrt(std::max(1e-12, 1 + m[a * 4] - m[c * 4] - m[e * 4])) * 2; q[a] = r / 4; q[3] = (m[c * 3 + e] - m[e * 3 + c]) / r; q[c] = (m[a * 3 + c] + m[c * 3 + a]) / r; q[e] = (m[a * 3 + e] + m[e * 3 + a]) / r; }
            const double w = 1 / sqrt(q[0] * q[0] + q[1] * q[1] + q[2] * q[2] + q[3] * q[3]);
            snprintf(b, sizeof b, ",{\"name\":\"%s\",\"translation\":[%.8g,%.8g,%.8g],\"rotation\":[%.8g,%.8g,%.8g,%.8g]", x.name.c_str(), l[12], l[13], l[14], q[0] * w, q[1] * w, q[2] * w, q[3] * w); nodes += b;
            if (fabs(s[0] - 1) + fabs(s[1] - 1) + fabs(s[2] - 1) > 1e-4) { snprintf(b, sizeof b, ",\"scale\":[%.8g,%.8g,%.8g]", s[0], s[1], s[2]); nodes += b; } nodes += kids(i) + "}"; list += (i ? "," : "") + std::to_string(nn + i);
        }
        nodes += ",{\"name\":\"skeleton\"" + kids(n) + "}"; roots += "," + std::to_string(nn + n); const int at = view(back_.data(), back_.size() * 4, 0); snprintf(b, sizeof b, ",{\"bufferView\":%d,\"componentType\":5126,\"count\":%zu,\"type\":\"MAT4\"}", at, n); accessors += b;
        skins = "\"skins\":[{\"name\":\"skeleton\",\"inverseBindMatrices\":" + std::to_string(na++) + ",\"skeleton\":" + std::to_string(nn + n) + ",\"joints\":[" + list + "]}],";
    }
    while (bin.size() % 4) bin.push_back(0);
    std::string js = "{\"asset\":{\"version\":\"2.0\",\"generator\":\"LeonidaWalker\"},\"scene\":0,\"scenes\":[{\"nodes\":[" + roots + "]}],\"nodes\":[" + nodes + "]," + skins + "\"meshes\":[" + meshes + "],\"materials\":[" + materials + "],\"textures\":[" + textures + "],\"images\":[" + images + "],\"accessors\":[" + accessors + "],\"bufferViews\":[" + views + "],\"buffers\":[{\"byteLength\":" + std::to_string(bin.size()) + "}]}";
    while (js.size() % 4) js += ' ';
    const uint32_t head[5] = {0x46546C67, 2, (uint32_t)(28 + js.size() + bin.size()), (uint32_t)js.size(), 0x4E4F534A}, second[2] = {(uint32_t)bin.size(), 0x004E4942};
    bool ok=false;
    try {
        std::vector<uint8_t> bytes;
        auto append=[&](const void* p,size_t n){auto q=(const uint8_t*)p; bytes.insert(bytes.end(),q,q+n);};
        append(head,sizeof head); append(js.data(),js.size()); append(second,sizeof second); append(bin.data(),bin.size());
        safe_output::write(std::filesystem::path(path),bytes.data(),bytes.size(),true); ok=true;
    } catch(const std::exception&) {}
    snprintf(b, sizeof b, " (%d %s, %.1f MB)", nn, nn == 1 ? "model" : "models", (28 + js.size() + bin.size()) / 1048576.0); return end(ok, ok ? "Saved: " + Narrow(path) + b : "Could not write " + Narrow(path));
}
void AskSave(std::vector<int> ids, const std::string& name) {
    const std::wstring to = SaveFileDialog(Widen(name) + L".glb", L"glTF model (*.glb)\0*.glb\0", L"glb"); if (to.empty()) return; A.saving = std::move(ids); A.saveTo = to; A.status = "Reading the textures at their full size ...";
}
std::vector<int> Everything(bool body) { std::vector<int> o; for (auto& p : A.worn) if (p.visible && (body || (p.place != Body && p.place != Face))) o.push_back(p.id); return o; }

// ------------------------------------------------------------ panels
// a picture to click on; over: the mouse is on it
bool Cell(const Id& id, float side, bool on, bool chosen, bool ask, bool* over) {
    ImDrawList* dl = ImGui::GetWindowDrawList(); const ImVec2 a = ImGui::GetCursorScreenPos(), b(a.x + side, a.y + side); const bool hit = ImGui::InvisibleButton("##p", ImVec2(side, side)); *over = ImGui::IsItemHovered();
    dl->AddRectFilled(a, b, IM_COL32(77, 82, 91, 255), 5); if (auto* v = PictureOf(id, ask)) dl->AddImageRounded(ImTextureRef((ImTextureID)(intptr_t)v), a, b, ImVec2(0, 0), ImVec2(1, 1), IM_COL32_WHITE, 5);
    else if (P.have[id].bad) dl->AddText(nullptr, 0, ImVec2(a.x + 6, a.y + 6), ImGui::GetColorU32(C_DIM), Short(A.items[id.item].name).c_str(), nullptr, side - 12);
    else { const float t = (float)ImGui::GetTime() * 5; dl->PathArcTo(ImVec2(a.x + side / 2, a.y + side / 2), 9, t, t + 4.2f); dl->PathStroke(IM_COL32(150, 158, 170, 200), 2.0f); }
    if (on || *over || chosen) dl->AddRect(a, b, on ? ImGui::GetColorU32(C_ACC) : IM_COL32(200, 208, 220, *over ? 200 : 130), 5, 0, on ? 3.0f : 1.5f);
    return hit;
}
const char* PersonLabel(const std::string& n) { return n == "player_story000_00" ? "Lucia" : n == "player_story000_01" ? "Jason" : n.c_str(); }

void DrawList() {
    ImGui::SeparatorText("Character"); ImGui::SetNextItemWidth(-1);
    if (ImGui::BeginCombo("##who", PersonLabel(A.person), ImGuiComboFlags_HeightLarge)) {
        for (const char* n : {"player_story000_00", "player_story000_01"}) if (ImGui::Selectable(PersonLabel(n), A.person == n)) OpenPerson(n);
        ImGui::Separator(); ImGui::SetNextItemWidth(-1); ImGui::InputTextWithHint("##findwho", "Search character name or hash", A.findPerson, sizeof A.findPerson);
        ImGui::Checkbox("Show unresolved hashes", &A.showPersonHashes);
        if (A.lib) for (auto& n : A.lib->people) { if (n.empty() || (!A.showPersonHashes && n[0] == '#') || !n.compare(0, 13, "player_story0") || (A.findPerson[0] && !Has(n, A.findPerson))) continue; if (ImGui::Selectable(n.c_str(), A.person == n)) OpenPerson(n); }
        ImGui::EndCombo();
    }
    if (!A.lib) { ImGui::Spacing(); if (!A.error.empty()) ImGui::TextWrapped("%s", A.error.c_str()); else { if (A.progress[1]) ImGui::TextColored(C_WARN, "Reading the clothes: %d of %d", (int)A.progress[0], (int)A.progress[1]); else ImGui::TextColored(C_WARN, "Listing the clothes ..."); } if (A.error.empty()) ImGui::TextWrapped("The first time this takes a little longer; the list is kept."); return; }
    if (!A.outfits.empty()) {
        ImGui::AlignTextToFramePadding(); ImGui::Text("Outfit"); ImGui::SameLine(); if (ImGui::ArrowButton("##prev", ImGuiDir_Left)) WearOutfit((A.outfit + (int)A.outfits.size() - 1) % (int)A.outfits.size()); ImGui::SameLine(); if (ImGui::ArrowButton("##next", ImGuiDir_Right)) WearOutfit((A.outfit + 1) % (int)A.outfits.size());
        ImGui::SameLine(); int n = A.outfit + 1; ImGui::SetNextItemWidth(70); if (ImGui::InputInt("##n", &n, 0, 0, ImGuiInputTextFlags_EnterReturnsTrue)) WearOutfit(std::clamp(n - 1, 0, (int)A.outfits.size() - 1)); ImGui::SameLine(); ImGui::TextColored(C_DIM, "of %d", (int)A.outfits.size());
    }
    ImGui::SeparatorText("Clothes"); ImGui::SetNextItemWidth(-1); ImGui::InputTextWithHint("##find", "search, e.g. jacketdenim", A.find, sizeof A.find);
    ImGui::SetNextItemWidth(-1); const Category* c = CategoryOf(A.category);
    if (ImGui::BeginCombo("##cat", c ? c->label : "Everything", ImGuiComboFlags_HeightLargest)) { if (ImGui::Selectable("Everything", !A.category)) A.category = 0; for (auto& k : kCategories) if (k.listed && ImGui::Selectable(k.label, A.category == k.hash)) A.category = k.hash; ImGui::EndCombo(); }
    ImGui::Checkbox("Every build", &A.every); if (ImGui::IsItemHovered()) ImGui::SetTooltip("Also show clothing made for other body builds.");
    ImGui::SameLine();
    ImGui::Checkbox("Show unresolved hashes", &A.showClothesHashes); if (ImGui::IsItemHovered()) ImGui::SetTooltip("Include resources whose original names are unknown.");
    ImGui::Checkbox("Show unresolved kits", &A.showUnresolvedKits);
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("Inspect all indexed kit records for a selected model, including filtered and duplicate configurations.");
    const std::string key = std::string(A.find) + "|" + std::to_string(A.category) + (A.every ? "|1|" : "|0|") + (A.showClothesHashes ? "hash|" : "") + A.type;
    if (key != A.shownFor) { A.shownFor = key; A.shown.clear(); P.rest = 0; for (int i = 0; i < (int)A.items.size(); i++) { const Item& x = A.items[i]; if ((!A.showClothesHashes && !x.name.empty() && x.name[0] == '#') || (A.category && x.category != A.category) || (!A.every && !A.type.empty() && !x.type.empty() && x.type != A.type) || (A.find[0] && !Has(x.name, A.find))) continue; A.shown.push_back(i); } }
    ImGui::SameLine(); ImGui::TextColored(C_DIM, "%d models", (int)A.shown.size());
    // Reserve the scrollbar gutter even when the list just fits. Otherwise
    // its appearance changes the column count and row height on the next frame.
    if (ImGui::BeginChild("list", ImVec2(0, 0), ImGuiChildFlags_None, ImGuiWindowFlags_AlwaysVerticalScrollbar)) {
        OpenPictures(); MakePictures(); P.wanted.clear(); P.missing = 0; const float gap = 6, room = ImGui::GetContentRegionAvail().x; const int across = std::max(2, (int)((room + gap) / (120 + gap))), count = (int)A.shown.size(), rows = (count + across - 1) / across; const float side = floorf((room - gap * (across - 1)) / across);
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(gap, gap)); ImGuiListClipper clip; clip.Begin(rows, side + gap); int first = count, last = 0; ImDrawList* dl = ImGui::GetWindowDrawList();
        while (clip.Step()) for (int row = clip.DisplayStart; row < clip.DisplayEnd; ++row) {
          const ImVec2 rowStart = ImGui::GetCursorScreenPos();
          for (int i = row * across; i < std::min(count, (row + 1) * across); i++) {
            ImGui::SetCursorScreenPos(ImVec2(rowStart.x + (i % across) * (side + gap), rowStart.y));
            first = std::min(first, i); last = std::max(last, i + 1); const int at = A.shown[i]; const Item& x = A.items[at]; ImGui::PushID(i); bool on = false; for (auto& p : A.worn) on |= p.name == x.name;
            const ImVec2 a = ImGui::GetCursorScreenPos(), b(a.x + side, a.y + side); bool over; if (Cell(at, side, on, A.item == at, false, &over)) { A.item = at; Wear(x.kits[0], ImGui::GetIO().KeyCtrl); }
            if (x.kits.size() > 1) { const std::string n = std::to_string(x.kits.size()); const ImVec2 z = ImGui::CalcTextSize(n.c_str()); dl->AddRectFilled(ImVec2(b.x - z.x - 12, b.y - z.y - 6), ImVec2(b.x - 3, b.y - 3), IM_COL32(20, 23, 28, 190), 4); dl->AddText(ImVec2(b.x - z.x - 7.5f, b.y - z.y - 4.5f), IM_COL32(225, 230, 238, 255), n.c_str()); }
            if (over) ImGui::SetTooltip("%s\n%s, %d colour%s\nclick: put on (Ctrl: over what is worn)", Short(x.name).c_str(), CategoryOf(x.category)->label, (int)x.kits.size(), x.kits.size() == 1 ? "" : "s");
            ImGui::PopID();
          }
          // Advance exactly one row, independent of SameLine wrapping and
          // the last row's number of cells, as required by the clipper.
          ImGui::SetCursorScreenPos(rowStart);
          ImGui::Dummy(ImVec2(0, side));
        }
        const int seen = P.missing; static int was = -1; if (!!seen != was) { was = !!seen; Told(seen ? "wanted" : "all"); } if (first < last && P.wanted.size() < 10) { for (int i = last; i < std::min(count, last + across * 8); i++) PictureOf(A.shown[i]); for (int i = first - 1; i >= std::max(0, first - across * 3); i--) PictureOf(A.shown[i]); } P.missing = seen;      // the rows next to them
        // then the rest of the list, a few at a time, so that later all is there at once (hair takes far longer: only what is looked at)
        if (P.wanted.empty() && !ImGui::IsMouseDown(ImGuiMouseButton_Left) && !ImGui::IsMouseDown(ImGuiMouseButton_Right)) {
            auto done = [&](int at) { return A.items[at].category == HAIR || P.have.count(at) || P.kept.count(KeyOf(at)); }; for (int n = 0; n < 200 && P.rest < A.shown.size() && done(A.shown[P.rest]); n++) P.rest++;
            for (size_t i = P.rest; i < std::min(A.shown.size(), P.rest + 24) && P.wanted.size() < 8; i++) if (!done(A.shown[i])) P.wanted.push_back(A.shown[i]);
        }
        ImGui::PopStyleVar();
    }
    ImGui::EndChild();
}

void UpdateHdr() {
    if (!A.hdrJob.valid() || A.hdrJob.wait_for(std::chrono::seconds(0)) != std::future_status::ready) return;
    try {
        auto result=A.hdrJob.get();
        if(result.first.empty()) { A.hdrStatus=result.second; return; }
        D3D11_TEXTURE2D_DESC d={}; d.Width=preview_hdr::Width; d.Height=preview_hdr::Height*preview_hdr::Levels;
        d.MipLevels=d.ArraySize=1; d.Format=DXGI_FORMAT_R32G32B32A32_FLOAT; d.SampleDesc.Count=1;
        d.Usage=D3D11_USAGE_IMMUTABLE; d.BindFlags=D3D11_BIND_SHADER_RESOURCE;
        D3D11_SUBRESOURCE_DATA data={result.first.data(),preview_hdr::Width*4*sizeof(float),0};
        ID3D11Texture2D* tex=nullptr; ID3D11ShaderResourceView* view=nullptr;
        if(SUCCEEDED(g_dev->CreateTexture2D(&d,&data,&tex))) {
            g_dev->CreateShaderResourceView(tex,nullptr,&view); Drop(tex);
        }
        if(!view) { A.hdrStatus="Could not upload HDR environment"; return; }
        Drop(A.hdrSrv); A.hdrSrv=view; A.hdrEnabled=true; A.hdrStatus="HDR environment ready";
    } catch(const std::exception& e) { A.hdrStatus=e.what(); }
}
void StartHdr(std::wstring file) {
    if(A.hdrJob.valid()) return;
    A.hdrName=std::filesystem::path(file).filename().u8string();
    A.hdrStatus="Preparing HDR irradiance and reflections...";
    A.hdrJob=std::async(std::launch::async,[file] {
        preview_hdr::Image image; std::string error;
        if(!preview_hdr::Read(file,image,error)) return std::make_pair(std::vector<float>{},error);
        return std::make_pair(preview_hdr::Bake(image),std::string("HDR bake failed"));
    });
}
void ChooseHdr() {
    wchar_t path[32768]={}; OPENFILENAMEW dlg={}; dlg.lStructSize=sizeof(dlg);
    dlg.lpstrFilter=L"Radiance HDR (*.hdr)\0*.hdr\0\0"; dlg.lpstrFile=path;
    dlg.nMaxFile=32768; dlg.Flags=OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
    if(!GetOpenFileNameW(&dlg)) return;
    StartHdr(path);
}
void PreviewOptions() {
    PreviewConfiguration();
    static bool requested=false;
    if(!requested) {
        requested=true;
        if(const wchar_t* path=_wgetenv(L"TTPF_CLOTHES_HDR")) StartHdr(path);
        if(getenv("TTPF_CLOTHES_AO")) A.occlusion=true;
    }
    UpdateHdr();
    if (!ImGui::CollapsingHeader("Preview lighting")) return;
    if (ImGui::Combo("Fidelity preset", &A.fidelity, "Legacy\0Natural\0High Fidelity\0")) Fidelity(A.fidelity);
    if (ImGui::Combo("Lighting", &A.lighting, "Original\0Studio\0Daylight\0Nighttime\0Custom\0")) {
        if (A.lighting != 4) {
            A.environment = A.lighting == 3 ? 0.45f : 1.0f;
            A.keyIntensity = A.lighting == 3 ? 0.8f : 1.25f;
        }
    }
    ImGui::SliderFloat("Environment", &A.environment, 0.0f, 2.0f, "%.2f");
    ImGui::BeginDisabled(A.hdrJob.valid());
    if(ImGui::Button("Load HDR environment...")) ChooseHdr();
    ImGui::EndDisabled();
    if(!A.hdrStatus.empty()) ImGui::TextWrapped("%s",A.hdrStatus.c_str());
    if(A.hdrSrv) {
        ImGui::TextWrapped("%s",A.hdrName.c_str());
        ImGui::Checkbox("Use HDR environment",&A.hdrEnabled);
        ImGui::SliderFloat("Environment rotation",&A.hdrRotation,-180,180,"%.0f deg");
        if(ImGui::Button("Unload HDR")) { Drop(A.hdrSrv); A.hdrStatus.clear(); A.hdrName.clear(); }
    }
    ImGui::SliderFloat("Key intensity", &A.keyIntensity, 0.0f, 3.0f, "%.2f");
    if (A.lighting == 4) {
        ImGui::SliderFloat("Light angle", &A.lightYaw, -180, 180, "%.0f deg");
        ImGui::SliderFloat("Light height", &A.lightHeight, -1, 2, "%.2f");
    }
    ImGui::SliderFloat("Exposure", &A.exposure, -3, 3, "%+.1f EV");
    ImGui::SliderFloat("Vertical FOV", &A.fov, 20, 70, "%.1f deg");
    ImGui::Checkbox("Legacy shading comparison", &A.legacy);
    ImGui::Combo("Tone mapping", &A.tone, "Original curve\0Reinhard\0Filmic\0");
    ImGui::Combo("Material inspection", &A.materialView, "Rendered\0Albedo\0Normal\0Roughness\0Metallic\0Opacity\0");
    ImGui::Checkbox("Experimental packed accessory maps", &A.packedPreview);
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("Assumes red metalness and green roughness for accessory shaders; native semantics are unverified.");
    ImGui::Checkbox("Experimental eyewear transmission", &A.lensPreview);
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("Preview alpha-shader eyewear using inferred mask opacity. Native semantics are unverified.");
    ImGui::Checkbox("Experimental screen-space occlusion", &A.occlusion);
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("May introduce bands on layered character meshes.");
    ImGui::BeginDisabled(!A.occlusion);
    ImGui::SliderFloat("Occlusion strength", &A.aoStrength, 0.0f, 1.0f, "%.2f");
    ImGui::EndDisabled();
    ImGui::Combo("Fabric preview", &A.fabric, "Generic\0Denim\0Cotton\0Leather\0Silk\0");
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("Manual roughness preview for clothing and accessories.");
    ImGui::Checkbox("Skin wrap", &A.skinWrap);
    ImGui::Checkbox("PBR highlights", &A.pbr);
    ImGui::Checkbox("Character self-shadowing", &A.selfShadow);
    ImGui::Checkbox("Jewelry metal approximation", &A.metalPreview);
    ImGui::BeginDisabled(!A.metalPreview);
    ImGui::SliderFloat("Metal strength", &A.metalStrength, 0, 1, "%.2f");
    ImGui::EndDisabled();
    ImGui::Checkbox("Fabric sheen", &A.sheen);
    ImGui::Checkbox("Alpha edge smoothing", &A.coverageEnabled);
    ImGui::Checkbox("Filtered hair coverage", &A.hairFilter);
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("Filter subpixel strands before MSAA coverage. Disable to compare the previous sampling.");
    ImGui::Checkbox("Ground plane", &A.ground);
    ImGui::BeginDisabled(!A.ground); ImGui::Checkbox("Contact shadow", &A.contact); ImGui::EndDisabled();
}

void ResearchKits(const Item& item) {
    if (!A.showUnresolvedKits || !A.lib || !A.cloths) return;
    ImGui::SeparatorText("Kit research");
    ImGui::TextWrapped("Raw indexed records, including records excluded from the colour picker. Missing resources are not substituted here.");
    if (item.rawKits.empty()) return;
    if (A.researchItem != A.item) { A.researchItem = A.item; A.researchKit = 0; }
    A.researchKit = std::clamp(A.researchKit, 0, (int)item.rawKits.size() - 1);
    for (int i = 0; i < (int)item.rawKits.size(); ++i) {
        const auto [id, state] = item.rawKits[i]; char label[64];
        snprintf(label, sizeof label, "%08X  state %08X", id, state);
        if (ImGui::Selectable(label, A.researchKit == i)) A.researchKit = i;
    }
    const auto [id, state] = item.rawKits[A.researchKit];
    const Kits& all = A.lib->all; const Kit* k = all.Find(id); if (!k) return;
    const Look l = LookOf(all, all, *k, state);
    ImGui::Text("Effective preset %08X  palette %08X", PresetOf(*k), PaletteOf(*k));
    uint8_t tint[3]; TintOf(*k, tint);
    ImGui::Text("Effective tint rows %u / %u / %u", tint[0], tint[1], tint[2]);
    ImGui::Text("Model %016llX", (unsigned long long)l.model);
    if (ImGui::TreeNode("Palette samples")) {
        const auto table = A.cloths->tints.find(PaletteOf(*k));
        if (table == A.cloths->tints.end() || table->second.size() < 256 * 64 * 4)
            ImGui::TextDisabled("Palette table unavailable");
        else for (int channel = 0; channel < 3; ++channel) {
            ImGui::PushID(channel);
            ImGui::Text("Channel %d, row %u", channel, tint[channel]);
            for (int col = 0; col < 64; ++col) {
                const auto* rgba = &table->second[((size_t)tint[channel] * 64 + col) * 4];
                ImGui::PushID(col);
                ImGui::ColorButton("##sample", ImVec4(rgba[0]/255.f,rgba[1]/255.f,rgba[2]/255.f,rgba[3]/255.f),
                    ImGuiColorEditFlags_NoTooltip, ImVec2(12, 12));
                ImGui::PopID();
                if (col % 16 != 15) ImGui::SameLine();
            }
            ImGui::PopID();
        }
        ImGui::TreePop();
    }
    if (ImGui::TreeNode("Current character outfit references")) {
        bool found = false;
        if (A.own) for (const auto& outfit : A.own->outfits)
            for (const auto& part : outfit.parts) if (part.first == id) {
                found = true; ImGui::Text("Outfit %08X, state %08X", outfit.name, part.second);
            }
        if (!found) ImGui::TextDisabled("No direct reference in the current character file");
        ImGui::TreePop();
    }
    if (ImGui::TreeNode("Worn drawable shader bindings")) {
        bool found = false;
        for (const auto& p : A.worn) if (p.kit == id && p.state == state) {
            found = true;
            for (size_t j = 0; j < p.parts.size(); ++j) {
                ImGui::PushID((int)j); const auto& m = p.parts[j].mesh;
                ImGui::Text("Part %zu, shader %08X", j, m.shader);
                for (const auto& [slot, hash] : m.tex) {
                    ImGui::PushID((int)slot); char binding[16], shader[16];
                    snprintf(binding,sizeof binding,"%08X",slot); snprintf(shader,sizeof shader,"%08X",m.shader);
                    ImGui::Text("%s: %016llX",binding,(unsigned long long)hash);
                    if (!atlas::Has(hash)) ImGui::TextColored(C_WARN,"Unresolved");
                    else if (ImGui::SmallButton("Inspect binding")) RequestTextureInspector(hash,item.name,shader,binding);
                    ImGui::PopID();
                }
                ImGui::PopID();
            }
        }
        if (!found) ImGui::TextDisabled("Preview this kit to inspect its decoded drawable");
        ImGui::TreePop();
    }
    if (ImGui::Button("Preview this kit")) Wear(item.rawKits[A.researchKit], false);
    if (ImGui::TreeNode("Parent chain and raw overrides")) {
        const Kit* cur = k;
        for (int depth = 0; cur && depth < 8; ++depth) {
            ImGui::PushID(depth);
            ImGui::Text("%08X -> %08X", cur->name, cur->parent);
            ImGui::Text("Preset %08X  palette %08X", cur->preset, cur->palette);
            ImGui::Text("Tint %u / %u / %u", cur->tint[0], cur->tint[1], cur->tint[2]);
            for (uint32_t j = 0; j < cur->count; ++j) {
                const Look& v = all.looks[cur->first + j];
                ImGui::Text("State %08X", v.state);
                ImGui::Text("Model %016llX", (unsigned long long)v.model);
                ImGui::Text("Colour %016llX", (unsigned long long)v.colour);
                ImGui::Text("Normal %016llX", (unsigned long long)v.normal);
            }
            ImGui::PopID();
            if (!cur->parent || cur->parent == cur->name) break;
            cur = all.Find(cur->parent);
            if (!cur) ImGui::TextColored(C_WARN, "Parent not indexed");
        }
        ImGui::TreePop();
    }
    auto texture = [&](const char* label, uint64_t hash) {
        if (!hash) { ImGui::TextDisabled("%s: none", label); return; }
        const std::string where = atlas::Where(hash);
        ImGui::Text("%s %016llX", label, (unsigned long long)hash);
        if (where.empty()) ImGui::TextColored(C_WARN, "Unresolved in texture index");
        else {
            ImGui::TextWrapped("%s", where.c_str());
            ImGui::PushID(label);
            if (ImGui::SmallButton("Inspect texture")) RequestTextureInspector(hash, item.name, "", label);
            ImGui::PopID();
        }
    };
    if (ImGui::TreeNode("Resolved look and garment layers")) {
        texture("Colour", l.colour); texture("Normal", l.normal);
        const uint32_t preset = PresetOf(*k);
        if (preset) {
            const Cloth cloth = A.cloths->Make(preset);
            if (!cloth.found) ImGui::TextColored(C_WARN, "Preset not found");
            else for (int s = 0; s < 8; ++s) {
                ImGui::PushID(s);
                if (ImGui::TreeNode("slot", "Slot %d", s)) {
                    texture("Weave", cloth.weave[s]); texture("Print", cloth.print[s]);
                    const auto& slot = cloth.slot[s];
                    ImGui::Text("Face mid RGB %.3f %.3f %.3f", slot.face.mid[0], slot.face.mid[1], slot.face.mid[2]);
                    ImGui::Text("Print UV %.3f %.3f %.3f / %.3f %.3f %.3f", slot.printU[0],slot.printU[1],slot.printU[2],slot.printV[0],slot.printV[1],slot.printV[2]);
                    for (int j = 0; j < 4; ++j) {
                        ImGui::PushID(j); const auto& p = slot.pattern[j];
                        texture("Mask", cloth.pattern[s][j]);
                        ImGui::Text("UV %.3f %.3f %.3f / %.3f %.3f %.3f",p.u[0],p.u[1],p.u[2],p.v[0],p.v[1],p.v[2]);
                        ImGui::Text("Weight %.3f flags %.0f, tint %.3f %.3f %.3f",p.v[3],p.u[3],p.face.mid[0],p.face.mid[1],p.face.mid[2]);
                        ImGui::PopID();
                    }
                    ImGui::TreePop();
                }
                ImGui::PopID();
            }
        }
        ImGui::TreePop();
    }
}

void DrawWorn() {
    PreviewOptions();
    if (!A.lib) return; ImGui::SeparatorText("Worn"); int away = -1; A.hover = -1; bool cover = false;
    for (int i = 0; i < (int)A.worn.size(); i++) {
        Piece& p = A.worn[i]; if (p.place == Body || p.place == Face) continue; ImGui::PushID(p.id);
        if (ImGui::Checkbox("##v", &p.visible)) cover = true; ImGui::SameLine(); if (ImGui::SmallButton("x")) away = i; if (ImGui::IsItemHovered()) ImGui::SetTooltip("Take off"); ImGui::SameLine(); if (ImGui::SmallButton("Save")) AskSave({p.id}, Short(p.name)); if (ImGui::IsItemHovered()) ImGui::SetTooltip("Save this one as a model (GLB)"); ImGui::SameLine();
        const Category* c = CategoryOf(p.category); if (!p.error.empty()) ImGui::TextColored(C_WARN, "%s: %s", Short(p.name).c_str(), p.error.c_str()); else { ImGui::Selectable(Short(p.name).c_str()); if (ImGui::IsItemClicked()) for (int k = 0; k < (int)A.items.size(); k++) if (A.items[k].name == p.name) A.item = k; }
        if(ImGui::BeginPopupContextItem("bindings")) {
            ImGui::TextUnformatted("Texture bindings");
            for(size_t j=0;j<p.parts.size();j++) {
                auto& part=p.parts[j]; ImGui::PushID((int)j);
                for(auto& [slot,hash]:part.mesh.tex) {
                    ImGui::PushID((int)slot);
                    char label[80]; snprintf(label,sizeof label,"%08X  %016llX",slot,(unsigned long long)hash);
                    char shader[16],binding[16]; snprintf(shader,sizeof shader,"%08X",part.mesh.shader); snprintf(binding,sizeof binding,"%08X",slot);
                    if(ImGui::MenuItem(label,nullptr,false,atlas::Has(hash))) RequestTextureInspector(hash,p.path,shader,binding);
                    ImGui::PopID();
                }
                ImGui::PopID();
            }
            ImGui::EndPopup();
        }
        if (ImGui::IsItemHovered()) { A.hover = p.id; ImGui::SetTooltip("%s\n%s", c ? c->label : "", p.path.c_str()); } ImGui::PopID();
    }
    if (away >= 0) { Remove(away); cover = true; } if (cover) { for (size_t i = A.worn.size(); i--;) if (!A.worn[i].visible && (A.worn[i].place == Top || A.worn[i].place == Bottom || A.worn[i].place == Full || A.worn[i].place == UnderTop || A.worn[i].place == UnderBottom)) Remove(i); Cover(); }
    ImGui::Spacing(); if (ImGui::Button("Save the outfit...")) AskSave(Everything(false), "outfit"); ImGui::SameLine(); if (ImGui::Button("With the character...")) AskSave(Everything(true), PersonLabel(A.person));
    if (!A.status.empty()) { ImGui::Spacing(); ImGui::PushTextWrapPos(0); ImGui::TextColored(C_ACC, "%s", A.status.c_str()); ImGui::PopTextWrapPos(); }
    if (A.item >= 0 && A.item < (int)A.items.size()) {
        const Item& x = A.items[A.item]; ResearchKits(x); ImGui::Spacing(); ImGui::SeparatorText("Colours"); ImGui::TextWrapped("%s", Short(x.name).c_str()); ImGui::TextColored(C_DIM, "%s, %d", CategoryOf(x.category)->label, (int)x.kits.size());
        const float gap = 5, room = ImGui::GetContentRegionAvail().x; const int across = std::max(3, (int)((room + gap) / (92 + gap))); const float side = floorf((room - gap * (across - 1)) / across); int kit = 0; for (int i = 0; i < (int)x.kits.size(); i++) for (auto& p : A.worn) if (p.kit == x.kits[i].first && p.state == x.kits[i].second && p.name == x.name) kit = i;
        // rows of pictures, only those in sight
        auto grid = [&](int count, auto&& one) {
            ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(gap, gap));
            ImGuiListClipper clip; clip.Begin((count + across - 1) / across, side + gap);
            while (clip.Step()) for (int row = clip.DisplayStart; row < clip.DisplayEnd; row++) {
                const ImVec2 start = ImGui::GetCursorScreenPos();
                for (int i = row * across; i < std::min(count, (row + 1) * across); i++) {
                    ImGui::SetCursorScreenPos(ImVec2(start.x + (i % across) * (side + gap), start.y));
                    ImGui::PushID(i); one(i); ImGui::PopID();
                }
                ImGui::SetCursorScreenPos(start); ImGui::Dummy(ImVec2(0, side));
            }
            ImGui::PopStyleVar();
        };
        auto worn = [&](int i) { for (auto& p : A.worn) if (p.kit == x.kits[i].first && p.state == x.kits[i].second && p.name == x.name) return true; return false; };
        const uint32_t head = rpf9::Joaat(A.person);
        if (Grows(x.category) && A.hair) {          // the colours the game's people have their hair in
            struct Dye { uint32_t name; std::array<float, 3> c; const char* label; float order; }; static std::vector<Dye> dyes;
            if (dyes.empty()) { std::set<std::array<uint8_t, 12>> seen; for (auto& p : A.hair->tables.presets) {
                uint8_t r[4][16][3]; hair::Ramp(A.hair->tables, p.name, r); std::array<uint8_t, 12> key; for (int i = 0; i < 4; i++) memcpy(&key[i * 3], r[i][9], 3); if (Has(p.label, "Fur") || Has(p.label, "_M_0") || Has(p.label, "_F_0") || Has(p.label, "Eyelash") || !seen.insert(key).second) continue;
                Dye d{p.name, {r[0][9][0] / 255.0f, r[0][9][1] / 255.0f, r[0][9][2] / 255.0f}, p.label.c_str(), 0}; const float hi = std::max({d.c[0], d.c[1], d.c[2]}), lo = std::min({d.c[0], d.c[1], d.c[2]}); const bool vivid = hi > 0 && (hi - lo) / hi > 0.62f; float h = 0, h2, h3; if (vivid) ImGui::ColorConvertRGBtoHSV(d.c[0], d.c[1], d.c[2], h, h2, h3); d.order = vivid ? 10 + h : hi; for (int i = 1; i < 4; i++) for (int k = 0; k < 3; k++) if (abs(r[i][9][k] - r[0][9][k]) > 50) { d.order += 100; i = 4; break; } /* those of several tones come last */ dyes.push_back(d); }
                std::sort(dyes.begin(), dyes.end(), [](const Dye& a, const Dye& b) { return a.order < b.order; }); }
            if (x.kits.size() > 1) {        // the same hair with patterns shaved into it or strands of other colours
                ImGui::TextUnformatted("Cuts and highlights"); ImGui::PushID("cuts"); grid((int)x.kits.size(), [&](int i) {
                    bool over; if (Cell(Id(A.item, i, 0, head), side, worn(i), false, true, &over)) Wear(x.kits[i], ImGui::GetIO().KeyCtrl); const Kit* k = FindKit(x.kits[i].first); if (!over || !k) return;
                    auto name = [&](uint32_t h) { auto m = A.hair->tables.mapAt.find(h); return m == A.hair->tables.mapAt.end() ? "" : A.hair->tables.maps[m->second].label.c_str(); }; const uint32_t shave = Inherited(*k, &Kit::shave), mix = Inherited(*k, &Kit::mix), own = Inherited(*k, &Kit::own); const auto* c = A.hair->tables.Find(own);
                    ImGui::SetTooltip("%s", !shave && !mix && !own ? "plain" : (std::string(name(shave)) + (shave && (mix || c) ? "\n" : "") + name(mix) + (mix && c ? "\n" : "") + (c ? c->label : "")).c_str());
                }); ImGui::PopID(); ImGui::Spacing(); ImGui::TextUnformatted("Dyed");
            }
            uint32_t now = 0; for (auto& p : A.worn) if (p.category == x.category) now = DyeOf(p);
            grid((int)dyes.size(), [&](int i) { const Dye& d = dyes[i]; bool over; if (Cell(Id(A.item, kit, d.name, head), side, d.name == now, false, true, &over)) A.dyes[x.category] = d.name; if (over) ImGui::SetTooltip("%s", d.label); });
        } else grid((int)x.kits.size(), [&](int i) { bool over; if (Cell(Id(A.item, i), side, worn(i), false, true, &over)) Wear(x.kits[i], ImGui::GetIO().KeyCtrl); if (over) ImGui::SetTooltip("%d of %d\nclick: put on (Ctrl: over what is worn)", i + 1, (int)x.kits.size()); });
    }
    ImGui::Spacing(); ImGui::SeparatorText("About"); if (!A.hairError.empty()) ImGui::TextWrapped("No hair: %s", A.hairError.c_str());
}

void DrawView() {
    const ImVec2 at = ImGui::GetCursorScreenPos(), room = ImGui::GetContentRegionAvail(); const int w = std::max(16, (int)room.x), h = std::max(16, (int)room.y);
    if (!A.shaderError.empty()) { ImGui::TextWrapped("%s", A.shaderError.c_str()); return; }
    ImGui::InvisibleButton("##view", ImVec2((float)w, (float)h), ImGuiButtonFlags_MouseButtonLeft | ImGuiButtonFlags_MouseButtonRight | ImGuiButtonFlags_MouseButtonMiddle); const ImGuiIO& io = ImGui::GetIO();
    if (ImGui::IsItemActive()) {
        if (ImGui::IsMouseDown(ImGuiMouseButton_Left) && !io.KeyShift) { A.yaw -= io.MouseDelta.x * 0.008f; A.pitch = std::clamp(A.pitch + io.MouseDelta.y * 0.008f, -1.5f, 1.5f); }
        else { const float s = A.dist * 0.62f / h; A.target[0] += sinf(A.yaw) * io.MouseDelta.x * s; A.target[1] -= cosf(A.yaw) * io.MouseDelta.x * s; A.target[2] += io.MouseDelta.y * s; }
    }
    if (ImGui::IsItemHovered()) { if (io.MouseWheel != 0) A.dist = std::clamp(A.dist * powf(0.88f, io.MouseWheel), 0.25f, 8.0f); if (ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left) || ImGui::IsKeyPressed(ImGuiKey_F)) { A.dist = 3.6f; A.target[0] = A.target[1] = 0; A.target[2] = -0.1f; } }
    if (A.vs && A.ps) { Render(w, h); auto* shown = A.postUsed ? A.postSrv : A.srv; if (shown) ImGui::GetWindowDrawList()->AddImage(ImTextureRef((ImTextureID)(intptr_t)shown), at, ImVec2(at.x + w, at.y + h)); }
    ImGui::GetWindowDrawList()->AddText(ImVec2(at.x + 10, at.y + h - 24), ImGui::GetColorU32(C_DIM), A.waiting ? "loading ..." : "drag: turn   right drag: move   wheel: closer   F: whole");
}

void Step() {
    if (!A.lib && A.error.empty() && !A.loading.valid()) A.loading = std::async(std::launch::async, [m = A.meshes, p = A.paths] {
        auto lib = Load(m->files(), p, A.progress); auto c = std::make_shared<Cloths>(); c->Read(m->files());
        auto hr = std::make_shared<hair::Files>(); std::string bad; try { hr->Read(m->files(), ([] { wchar_t b[MAX_PATH]; GetModuleFileNameW(nullptr, b, MAX_PATH); return std::filesystem::path(b).parent_path() / L"data" / L"hair.bin"; }()).wstring(), p.game); } catch (std::exception& e) { bad = e.what(); hr.reset(); } return std::tuple(lib, c, hr, bad); });
    if (A.loading.valid() && A.loading.wait_for(std::chrono::seconds(0)) == std::future_status::ready) {
        try { std::tie(A.lib, A.cloths, A.hair, A.hairError) = A.loading.get(); MakeItems(); OpenPerson(A.wantPerson); } catch (std::exception& e) { A.error = std::string("Could not read the clothes: ") + e.what(); }
    }
    if (A.ownLoading.valid() && A.ownLoading.wait_for(std::chrono::seconds(0)) == std::future_status::ready) {
        try {
            auto loaded = A.ownLoading.get();
            if (A.requestedPerson != A.loadingPerson) { OpenPerson(A.requestedPerson); return; }
            loaded->Link();
            for (auto& p : A.worn) p.Release();
            A.worn.clear(); A.outfits.clear(); A.dyes.clear();
            A.own = std::move(loaded); A.person = A.loadingPerson; A.outfit = -1; A.type.clear(); A.status.clear();
            const Kits& o = *A.own; for (int i = 0; i < (int)o.outfits.size(); i++) if (o.outfits[i].person) A.outfits.push_back(i);
            if (A.outfits.empty()) for (int i = 0; i < (int)o.outfits.size(); i++) if (o.outfits[i].parts.size() > 5) A.outfits.push_back(i);
            if (A.outfits.empty()) A.status = "No outfits in this one's file."; else WearOutfit(std::clamp(A.wantOutfit, 0, (int)A.outfits.size() - 1));
            for (size_t f = 0, e; f < A.wantWear.size(); f = e + 1) {
                e = std::min(A.wantWear.find(',', f), A.wantWear.size());
                std::string n = A.wantWear.substr(f, e - f), dye;
                uint32_t exact = 0;
                const bool byKit = ParseCaptureKit(n, exact);
                size_t v = 0;
                if (!byKit) if (auto c = n.find('#'); c != std::string::npos) {
                    dye = n.substr(c + 1); v = atoi(dye.c_str()); n.resize(c);
                }
                for (int i = 0; i < (int)A.items.size(); ++i) if (Short(A.items[i].name) == n) {
                    A.item = i;
                    if (byKit) {
                        const auto& raw = A.items[i].rawKits;
                        auto it = std::find_if(raw.begin(), raw.end(), [exact](const auto& k) { return k.first == exact; });
                        if (it != raw.end()) {
                            if (const char* path = getenv("TTPF_CAPTURE_KIT_LOG")) {
                                const auto& visible = A.items[i].kits;
                                const auto pos = std::find(visible.begin(), visible.end(), *it);
                                std::ofstream log(path, std::ios::app);
                                log << n << " kit=" << std::hex << it->first << " state=" << it->second
                                    << std::dec << " visible_index=" << (pos == visible.end() ? -1 : int(pos - visible.begin())) << "\n";
                            }
                            Wear(*it, false);
                        }
                        else A.status = "Requested capture kit was not found for this garment.";
                    } else {
                        Wear(A.items[i].kits[v % A.items[i].kits.size()], false);
                        if (Grows(A.items[i].category) && A.hair && A.hair->tables.Find(rpf9::Joaat(dye)))
                            A.dyes[A.items[i].category] = rpf9::Joaat(dye);
                    }
                    break;
                }
            }
            A.wantWear.clear(); A.wantOutfit = -1;
        } catch (std::exception& e) {
            A.status = std::string("Could not read the character: ") + e.what();
            if (A.requestedPerson != A.loadingPerson) OpenPerson(A.requestedPerson);
        }
    }
    if (atlas::state() == atlas::Ready || atlas::state() == atlas::Failed) Take();        // the parts ask which textures there are
    if (!A.wantSave.empty() && A.own && A.saveTo.empty()) { A.saving = Everything(true); A.saveTo = A.wantSave; A.wantSave.clear(); }
}
void FinishSaving() {
    if (A.saveTo.empty() || A.waiting) return; for (int id : A.saving) for (auto& p : A.worn) if (p.id == id && !p.ready) return;
    SaveGlb(A.saving, A.saveTo, A.status); A.saving.clear(); A.saveTo.clear();
}
}

void SetPoseProvider(PoseProvider p) { poseProvider=std::move(p); }
PreviewCamera GetPreviewCamera() {
    return {A.yaw,A.pitch,A.dist,A.fov,A.exposure,{A.target[0],A.target[1],A.target[2]}};
}
void SetPreviewCamera(const PreviewCamera& c) {
    A.yaw=c.yaw; A.pitch=c.pitch; A.dist=c.distance; A.fov=c.fov; A.exposure=c.exposure;
    for(int i=0;i<3;++i) A.target[i]=c.target[i];
}
void Draw(float height, const std::shared_ptr<NativeMeshes>& meshes, const world_index::Paths& paths) {
    if (!meshes) { ImGui::BeginChild("cnone", ImVec2(0, height), ImGuiChildFlags_Borders); ImGui::TextWrapped("The game's files are not open. RPF9 > Settings says where they are."); ImGui::EndChild(); return; }
    if (A.meshes != meshes) { A.meshes = meshes; A.paths = paths; } MakePipeline(); Step();
    auto& layout=panels::State().Get(panels::Workspace::Clothes);
    auto widths=panels::Measure(layout,ImGui::GetContentRegionAvail().x);
    if(!layout.focus) {
        if(panels::BeginSide("cleft",widths.left,height,layout,true)) DrawList();
        panels::EndSide(); panels::Gap(layout,true);
    }
    ImGui::BeginChild("ccenter",ImVec2(panels::CenterWidth(layout,widths.right),height),ImGuiChildFlags_Borders,ImGuiWindowFlags_NoScrollbar|ImGuiWindowFlags_NoScrollWithMouse);
    DrawView(); ImGui::EndChild();
    if(!layout.focus) {
        panels::Gap(layout,false);
        if(panels::BeginSide("cright",widths.right,height,layout,false)) DrawWorn();
        panels::EndSide();
    }
    FinishSaving();
}
void CommandLine(const std::wstring& person, const std::wstring& outfit, const std::wstring& wear, const std::wstring& cam, const std::wstring& save) {
    if (!person.empty()) A.wantPerson = person == L"lucia" ? "player_story000_00" : person == L"jason" ? "player_story000_01" : Narrow(person); if (!outfit.empty()) A.wantOutfit = _wtoi(outfit.c_str()) - 1; A.wantWear = Narrow(wear); A.wantSave = save;
    if (const char* l = getenv("TTPF_CLOTHES_LIST")) for (auto& k : kCategories) if (!strcmp(k.label, l)) A.category = k.hash;       // testing aid: the kind the list opens with
    if (!cam.empty()) swscanf_s(cam.c_str(), L"%f,%f,%f,%f,%f,%f", &A.yaw, &A.pitch, &A.dist, &A.target[0], &A.target[1], &A.target[2]);
}
bool Busy() { return A.meshes && A.error.empty() && (!A.lib || A.ownLoading.valid() || !A.jobs.empty() || !A.queue.empty() || A.waiting || !A.saveTo.empty() || P.missing); }
void Shutdown() {
    previewBench.Close();
    if (A.loading.valid()) A.loading.wait(); if (A.ownLoading.valid()) A.ownLoading.wait(); for (auto& j : A.jobs) j.wait(); A.jobs.clear(); A.queue.clear(); DropPictures();
    for (auto& p : A.worn) p.Release(); A.worn.clear(); ReleaseTargets(); Drop(A.shadowPs); Drop(A.shadowSrv); Drop(A.shadowDsv); Drop(A.shadowMap); Drop(A.vs); Drop(A.ps); Drop(A.floorVs); Drop(A.floorPs); Drop(A.postVs); Drop(A.postPs); Drop(A.compositePs); Drop(A.hdrSrv); Drop(A.coverage); Drop(A.transmission); Drop(A.readDepth); Drop(A.layout); Drop(A.frame); Drop(A.material); for (auto& s : A.samplers) Drop(s); Drop(A.solid); Drop(A.depth); Drop(A.noDepth); Drop(A.white); for (auto& [n, v] : A.tints) Drop(v); A.tints.clear(); A.cloths.reset(); A.hair.reset(); hair::Shutdown(); A.lib.reset(); A.own.reset(); A.meshes.reset();
}
}
