#pragma once
#include "animation_preview.h"
#include "json.h"
#include <iomanip>
#include <limits>
#include <sstream>
#include <string>

namespace studio {
struct Layer {
    int clip=0;
    float start=0, in=0, length=1, speed=1, weight=1, fadeIn=0, fadeOut=0;
    bool visible=true, additive=false;
};
struct CameraKey {
    float time=0, yaw=-1.35f, pitch=.06f, distance=3.6f, fov=34.38f, exposure=0;
    std::array<float,3> target{{0,0,-.1f}};
};
inline CameraKey CameraAt(const std::vector<CameraKey>& keys,float t) {
    if(keys.empty()) return {};
    if(t<=keys.front().time) return keys.front();
    for(size_t i=1;i<keys.size();++i) if(t<=keys[i].time) {
        const auto& a=keys[i-1]; const auto& b=keys[i];
        float f=b.time>a.time?std::clamp((t-a.time)/(b.time-a.time),0.f,1.f):1;
        auto mix=[&](float x,float y){return x+(y-x)*f;};
        CameraKey c; c.time=t; c.yaw=a.yaw+std::remainder(b.yaw-a.yaw,6.2831853f)*f;
        c.pitch=mix(a.pitch,b.pitch); c.distance=mix(a.distance,b.distance);
        c.fov=mix(a.fov,b.fov); c.exposure=mix(a.exposure,b.exposure);
        for(int j=0;j<3;++j) c.target[j]=mix(a.target[j],b.target[j]);
        return c;
    }
    return keys.back();
}
struct Scene {
    std::string dictionary;
    float fps=30, loopIn=0, loopOut=10;
    bool loop=true, cameraEnabled=false;
    std::vector<CameraKey> cameras;
    std::vector<std::pair<uint32_t,uint32_t>> mappings;
    std::vector<Layer> layers;
};
inline float LocalTime(const Layer& l,float t) { return l.in+(t-l.start)*l.speed; }
inline float Weight(const Layer& l,float t) {
    if(!l.visible || t<l.start || t>=l.start+l.length || l.length<=0) return 0;
    float w=std::clamp(l.weight,0.f,1.f), x=t-l.start;
    if(l.fadeIn>0) w*=std::min(1.f,x/l.fadeIn);
    if(l.fadeOut>0) w*=std::min(1.f,(l.length-x)/l.fadeOut);
    return w;
}
inline std::string Save(const Scene& s) {
    std::ostringstream o; o<<std::setprecision(9);
    o<<"{\"version\":1,\"dictionary\":"<<std::quoted(s.dictionary)
     <<",\"fps\":"<<s.fps<<",\"loop\":"<<(s.loop?"true":"false")
     <<",\"loopIn\":"<<s.loopIn<<",\"loopOut\":"<<s.loopOut<<",\"layers\":[";
    for(size_t i=0;i<s.layers.size();++i) {
        if(i) o<<",";
        const auto& l=s.layers[i];
        o<<"{\"clip\":"<<l.clip<<",\"start\":"<<l.start<<",\"in\":"<<l.in
         <<",\"length\":"<<l.length<<",\"speed\":"<<l.speed<<",\"weight\":"<<l.weight
         <<",\"fadeIn\":"<<l.fadeIn<<",\"fadeOut\":"<<l.fadeOut
         <<",\"additive\":"<<(l.additive?"true":"false")<<",\"visible\":"<<(l.visible?"true":"false")<<"}";
    }
    o<<"],\"cameraEnabled\":"<<(s.cameraEnabled?"true":"false")<<",\"cameras\":[";
    for(size_t i=0;i<s.cameras.size();++i) {
        if(i) o<<",";
        const auto& c=s.cameras[i];
        o<<"{\"time\":"<<c.time<<",\"yaw\":"<<c.yaw<<",\"pitch\":"<<c.pitch
         <<",\"distance\":"<<c.distance<<",\"fov\":"<<c.fov<<",\"exposure\":"<<c.exposure
         <<",\"target\":["<<c.target[0]<<","<<c.target[1]<<","<<c.target[2]<<"]}";
    }
    o<<"],\"mappings\":[";
    for(size_t i=0;i<s.mappings.size();++i) {
        if(i) o<<","; o<<"["<<s.mappings[i].first<<","<<s.mappings[i].second<<"]";
    }
    return o.str()+"]}";
}
inline Scene Load(const std::string& text) {
    if(text.size()>1024*1024) throw std::runtime_error("Scene exceeds size limit");
    auto j=json::Parser(text).Parse();
    if(!j.isObj() || j["version"].i32()!=1 || !j["layers"].isArr() || j["layers"].size()>256)
        throw std::runtime_error("Unsupported scene format");
    auto number=[](const json::Value& v,float lo,float hi) {
        double n=v.num(std::numeric_limits<double>::quiet_NaN());
        if(!std::isfinite(n) || n<lo || n>hi) throw std::runtime_error("Invalid scene value");
        return (float)n;
    };
    Scene s; s.dictionary=j["dictionary"].str();
    s.fps=number(j["fps"],1,120); s.loop=j["loop"].boolean(true);
    s.loopIn=number(j["loopIn"],0,86400); s.loopOut=number(j["loopOut"],s.loopIn,86400);
    for(const auto& v:j["layers"].arr) {
        Layer l; l.clip=(int)number(v["clip"],0,1000000);
        l.start=number(v["start"],0,86400); l.in=number(v["in"],0,86400);
        l.length=number(v["length"],0,86400); l.speed=number(v["speed"],.01f,8);
        l.weight=number(v["weight"],0,1); l.fadeIn=number(v["fadeIn"],0,86400);
        l.fadeOut=number(v["fadeOut"],0,86400); l.visible=v["visible"].boolean(true); l.additive=v["additive"].boolean(false);
        s.layers.push_back(l);
    }
    s.cameraEnabled=j["cameraEnabled"].boolean(false);
    if(j["cameras"].size()>256) throw std::runtime_error("Too many camera keys");
    if(j["cameras"].isArr()) for(const auto& v:j["cameras"].arr) {
        CameraKey c; c.time=number(v["time"],0,86400); c.yaw=number(v["yaw"],-100000,100000);
        c.pitch=number(v["pitch"],-1.5f,1.5f); c.distance=number(v["distance"],.25f,8);
        c.fov=number(v["fov"],20,70); c.exposure=number(v["exposure"],-3,3);
        for(int k=0;k<3;++k) c.target[k]=number(v["target"][(size_t)k],-10000,10000);
        s.cameras.push_back(c);
    }
    std::stable_sort(s.cameras.begin(),s.cameras.end(),[](auto& a,auto& b){return a.time<b.time;});
    if(j["mappings"].size()>1024) throw std::runtime_error("Too many mappings");
    if(j["mappings"].isArr()) for(const auto& m:j["mappings"].arr) {
        if(!m.isArr() || m.size()!=2) throw std::runtime_error("Invalid mapping");
        double a=m[0].num(-1),b=m[1].num(-1);
        if(a<0 || b<0 || a>4294967295. || b>4294967295. || std::floor(a)!=a || std::floor(b)!=b)
            throw std::runtime_error("Invalid bone hash");
        s.mappings.emplace_back((uint32_t)a,(uint32_t)b);
    }
    return s;
}
}
