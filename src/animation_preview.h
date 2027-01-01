#pragma once
// Original, platform-independent animation preview data. Matrices use row vectors,
// matching rig::M4. This module does not decode or write native resources.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <functional>
#include <utility>
#include <vector>

namespace animation_preview {
using Vec3 = std::array<double, 3>;
using Quat = std::array<double, 4>; // x, y, z, w
using Matrix = std::array<double, 16>;
struct Transform {
    Vec3 translation{{0,0,0}}, scale{{1,1,1}};
    Quat rotation{{0,0,0,1}};
};
struct Key { double seconds=0; Transform value; };
struct Track { std::size_t bone=0; std::vector<Key> keys; };
struct Bone { int parent=-1; Transform bind; };
struct Clip { double duration=0; std::vector<Track> tracks; };
inline double Dot(Quat a, Quat b) {
    double s=0; for(int i=0;i<4;++i) s+=a[i]*b[i]; return s;
}
inline Quat Normalize(Quat q) {
    double n=std::sqrt(Dot(q,q));
    if(!std::isfinite(n) || n<1e-12) return {{0,0,0,1}};
    for(auto& x:q) x/=n;
    return q;
}
inline Quat Slerp(Quat a, Quat b, double t) {
    a=Normalize(a); b=Normalize(b); t=std::clamp(t,0.0,1.0);
    double d=Dot(a,b);
    if(d<0) { for(auto& x:b) x=-x; d=-d; }
    d=std::clamp(d,-1.0,1.0);
    double u=1-t,v=t;
    if(d<0.9995) {
        double angle=std::acos(d), s=std::sin(angle);
        u=std::sin((1-t)*angle)/s; v=std::sin(t*angle)/s;
    }
    Quat q{}; for(int i=0;i<4;++i) q[i]=u*a[i]+v*b[i];
    return Normalize(q);
}
inline Transform Interpolate(const Transform& a,const Transform& b,double t) {
    t=std::clamp(t,0.0,1.0); Transform r;
    for(int i=0;i<3;++i) {
        r.translation[i]=a.translation[i]+t*(b.translation[i]-a.translation[i]);
        r.scale[i]=a.scale[i]+t*(b.scale[i]-a.scale[i]);
    }
    r.rotation=Slerp(a.rotation,b.rotation,t); return r;
}
inline Quat Product(Quat a,Quat b) {
    return Normalize({{a[3]*b[0]+a[0]*b[3]+a[1]*b[2]-a[2]*b[1],
                       a[3]*b[1]-a[0]*b[2]+a[1]*b[3]+a[2]*b[0],
                       a[3]*b[2]+a[0]*b[1]-a[1]*b[0]+a[2]*b[3],
                       a[3]*b[3]-a[0]*b[0]-a[1]*b[1]-a[2]*b[2]}});
}
inline Transform Additive(const Transform& current,const Transform& bind,const Transform& sample,double w) {
    w=std::clamp(w,0.0,1.0); Transform out=current;
    for(int i=0;i<3;++i) {
        out.translation[i]+=w*(sample.translation[i]-bind.translation[i]);
        if(std::abs(bind.scale[i])>1e-9) out.scale[i]*=1+w*(sample.scale[i]/bind.scale[i]-1);
    }
    auto inverse=Normalize(bind.rotation); for(int i=0;i<3;++i) inverse[i]=-inverse[i];
    auto delta=Product(inverse,Normalize(sample.rotation));
    out.rotation=Product(current.rotation,Slerp({{0,0,0,1}},delta,w)); return out;
}
// Reject malformed clips before sampling. Parents must precede children.
inline bool Valid(const Clip& clip,const std::vector<Bone>& bones) {
    if(!std::isfinite(clip.duration) || clip.duration<=0 || bones.empty()) return false;
    for(std::size_t i=0;i<bones.size();++i)
        if(bones[i].parent < -1 || bones[i].parent >= static_cast<int>(i)) return false;
    std::vector<bool> seen(bones.size());
    auto finite=[](const Transform& t) {
        for(double x:t.translation) if(!std::isfinite(x)) return false;
        for(double x:t.scale) if(!std::isfinite(x) || x<=0) return false;
        for(double x:t.rotation) if(!std::isfinite(x)) return false;
        return Dot(t.rotation,t.rotation)>1e-12;
    };
    for(auto& b:bones) if(!finite(b.bind)) return false;
    for(auto& track:clip.tracks) {
        if(track.bone>=bones.size() || seen[track.bone] || track.keys.empty()) return false;
        seen[track.bone]=true; double last=-1;
        for(auto& key:track.keys) {
            if(!std::isfinite(key.seconds) || key.seconds<0 || key.seconds>clip.duration ||
               key.seconds<=last || !finite(key.value)) return false;
            last=key.seconds;
        }
    }
    return true;
}
inline double Time(double seconds,double duration,bool loop) {
    if(!std::isfinite(seconds) || !std::isfinite(duration) || duration<=0) return 0;
    if(!loop) return std::clamp(seconds,0.0,duration);
    double t=std::fmod(seconds,duration); return t<0?t+duration:t;
}
inline Transform Sample(const Track& track,double seconds) {
    const auto& keys=track.keys;
    if(keys.empty()) return {};
    auto next=std::upper_bound(keys.begin(),keys.end(),seconds,
        [](double t,const Key& k){return t<k.seconds;});
    if(next==keys.begin()) return next->value;
    if(next==keys.end()) return keys.back().value;
    const auto& prev=*(next-1);
    return Interpolate(prev.value,next->value,(seconds-prev.seconds)/(next->seconds-prev.seconds));
}
inline Matrix LocalMatrix(const Transform& t) {
    auto q=Normalize(t.rotation); double x=q[0],y=q[1],z=q[2],w=q[3];
    return {{(1-2*(y*y+z*z))*t.scale[0], 2*(x*y+z*w)*t.scale[0], 2*(x*z-y*w)*t.scale[0],0,
             2*(x*y-z*w)*t.scale[1],(1-2*(x*x+z*z))*t.scale[1],2*(y*z+x*w)*t.scale[1],0,
             2*(x*z+y*w)*t.scale[2],2*(y*z-x*w)*t.scale[2],(1-2*(x*x+y*y))*t.scale[2],0,
             t.translation[0],t.translation[1],t.translation[2],1}};
}
inline Matrix Multiply(const Matrix& a,const Matrix& b) {
    Matrix out{}; for(int i=0;i<4;++i) for(int j=0;j<4;++j)
        for(int k=0;k<4;++k) out[i*4+j]+=a[i*4+k]*b[k*4+j];
    return out;
}
inline bool Inverse(const Matrix& m,Matrix& out) {
    double a[4][8]{};
    for(int i=0;i<4;++i) for(int j=0;j<4;++j) {
        a[i][j]=m[i*4+j]; a[i][j+4]=i==j?1:0;
        if(!std::isfinite(a[i][j])) return false;
    }
    for(int i=0;i<4;++i) {
        int pivot=i;
        for(int j=i+1;j<4;++j) if(std::abs(a[j][i])>std::abs(a[pivot][i])) pivot=j;
        if(std::abs(a[pivot][i])<1e-12) return false;
        if(pivot!=i) for(int k=0;k<8;++k) std::swap(a[i][k],a[pivot][k]);
        double d=a[i][i]; for(double& x:a[i]) x/=d;
        for(int j=0;j<4;++j) if(j!=i) {
            double f=a[j][i]; for(int k=0;k<8;++k) a[j][k]-=f*a[i][k];
        }
    }
    for(int i=0;i<4;++i) for(int j=0;j<4;++j) out[i*4+j]=a[i][j+4];
    return true;
}
inline Vec3 Point(const Vec3& p,const Matrix& m) {
    Vec3 r{}; for(int j=0;j<3;++j) r[j]=p[0]*m[j]+p[1]*m[4+j]+p[2]*m[8+j]+m[12+j];
    return r;
}
// Resolve arbitrary joint order, including attachments reparented to a later
// joint. Reject invalid parents and cycles without publishing a partial pose.
inline bool WorldMatrices(const std::vector<Matrix>& local,const std::vector<int>& parent,
                          std::vector<Matrix>& world) {
    world.clear();
    if(local.size()!=parent.size()) return false;
    std::vector<Matrix> result(local.size());
    std::vector<unsigned char> state(local.size(),0);
    std::function<bool(size_t)> visit=[&](size_t i) {
        if(state[i]==2) return true;
        if(state[i]==1) return false;
        state[i]=1;
        int p=parent[i];
        if(p < -1 || p>=static_cast<int>(local.size())) return false;
        if(p>=0) {
            if(!visit(static_cast<size_t>(p))) return false;
            result[i]=Multiply(local[i],result[p]);
        } else result[i]=local[i];
        state[i]=2; return true;
    };
    for(size_t i=0;i<local.size();++i) if(!visit(i)) return false;
    world=std::move(result); return true;
}
// Row-vector skin matrices take bind-space vertices to animated world space.
inline bool SkinMatrices(const std::vector<Matrix>& bind,const std::vector<Matrix>& pose,
                         std::vector<Matrix>& out) {
    out.clear(); if(bind.size()!=pose.size() || bind.empty()) return false;
    std::vector<Matrix> result; result.reserve(bind.size());
    for(std::size_t i=0;i<bind.size();++i) {
        Matrix inverse{}; if(!Inverse(bind[i],inverse)) return false;
        result.push_back(Multiply(inverse,pose[i]));
    }
    out=std::move(result); return true;
}
struct Influence { std::size_t bone; double weight; };
inline bool SkinPoint(const Vec3& point,const std::vector<Influence>& weights,
                      const std::vector<Matrix>& matrices,Vec3& out) {
    out={}; double sum=0;
    for(auto w:weights) {
        if(w.bone>=matrices.size() || !std::isfinite(w.weight) || w.weight<0) return false;
        auto p=Point(point,matrices[w.bone]);
        for(int j=0;j<3;++j) out[j]+=p[j]*w.weight;
        sum+=w.weight;
    }
    if(sum<1e-12) return false;
    for(auto& x:out) x/=sum;
    return true;
}
inline std::vector<Matrix> Pose(const Clip& clip,const std::vector<Bone>& bones,double seconds,bool loop) {
    if(!Valid(clip,bones)) return {};
    double t=Time(seconds,clip.duration,loop);
    std::vector<Transform> local; for(auto& b:bones) local.push_back(b.bind);
    for(auto& track:clip.tracks) local[track.bone]=Sample(track,t);
    std::vector<Matrix> world; world.reserve(bones.size());
    for(std::size_t i=0;i<bones.size();++i) {
        Matrix m=LocalMatrix(local[i]);
        if(bones[i].parent>=0) m=Multiply(m,world[static_cast<std::size_t>(bones[i].parent)]);
        world.push_back(m);
    }
    return world;
}
struct Transport {
    double position=0, speed=1; bool playing=false, loop=true;
    void Seek(double t,double duration) { position=Time(t,duration,false); }
    void Step(int frames,double fps,double duration) {
        playing=false; if(fps>0 && std::isfinite(fps)) Seek(position+frames/fps,duration);
    }
    void Advance(double dt,double duration) {
        if(!playing || !std::isfinite(dt) || dt<0 || !std::isfinite(speed)) return;
        double next=position+dt*speed;
        position=Time(next,duration,loop);
        if(!loop && (next>=duration || next<=0)) playing=false;
    }
};
}
