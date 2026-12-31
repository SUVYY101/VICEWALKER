#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <istream>
#include <ostream>

namespace panels {
enum class Workspace : int { Textures, Archives, Model, Vehicles, Clothes, Count };
struct Layout {
    float left=340, right=330;
    bool leftClosed=false, rightClosed=false, focus=false;
};
struct Layouts {
    std::array<Layout, (int)Workspace::Count> items {{
        {340,330}, {400,300}, {330,330}, {340,300}, {430,400}
    }};
    Layout& Get(Workspace w) { return items[(int)w]; }
    void Reset(Workspace w) { Get(w)=Layouts{}.Get(w); }
    bool Read(std::istream& in) {
        Layouts next; int version=0;
        if (!(in>>version) || version!=1) return false;
        for(auto& p:next.items) {
            int l,r,f;
            if(!(in>>p.left>>p.right>>l>>r>>f) || !std::isfinite(p.left) || !std::isfinite(p.right) ||
                p.left<120 || p.left>900 || p.right<120 || p.right>900 ||
                (l!=0 && l!=1) || (r!=0 && r!=1) || (f!=0 && f!=1)) return false;
            p.leftClosed=l!=0; p.rightClosed=r!=0; p.focus=f!=0;
        }
        *this=next; return true;
    }
    void Write(std::ostream& out) const {
        out<<1<<'\n';
        for(auto& p:items) out<<p.left<<' '<<p.right<<' '<<p.leftClosed<<' '<<p.rightClosed<<' '<<p.focus<<'\n';
    }
};
struct Widths { float left, right; };
// Leave room for the viewport and splitters even on small windows.
inline Widths Measure(const Layout& p,float width) {
    if(p.focus) return {0,0};
    float l=p.leftClosed?34.f:std::clamp(p.left,120.f,900.f);
    float r=p.rightClosed?34.f:std::clamp(p.right,120.f,900.f);
    float budget=std::max(0.f,width-180.f);
    if(l+r>budget && l+r>0) {float scale=budget/(l+r); l*=scale; r*=scale;}
    return {std::max(1.f,l),std::max(1.f,r)};
}
}
