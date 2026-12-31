#include "panel_layout.h"
#include <sstream>
#include <cstdio>
#define CHECK(x) do {if(!(x)){std::fprintf(stderr,"failed line %d\n",__LINE__);return 1;}}while(0)
int main() {
    panels::Layouts a,b;
    a.Get(panels::Workspace::Clothes).left=512;
    a.Get(panels::Workspace::Vehicles).rightClosed=true;
    a.Get(panels::Workspace::Model).focus=true;
    std::stringstream s; a.Write(s); CHECK(b.Read(s));
    CHECK(b.Get(panels::Workspace::Clothes).left==512);
    CHECK(b.Get(panels::Workspace::Vehicles).rightClosed);
    CHECK(b.Get(panels::Workspace::Model).focus);
    auto w=panels::Measure(a.Get(panels::Workspace::Clothes),500);
    CHECK(w.left>0 && w.right>0 && w.left+w.right<=321);
    CHECK(panels::Measure(a.Get(panels::Workspace::Model),900).left==0);
    std::stringstream invalid("1 9999 300 0 0 0"); CHECK(!b.Read(invalid));
    CHECK(b.Get(panels::Workspace::Clothes).left==512);
    b.Reset(panels::Workspace::Clothes); CHECK(b.Get(panels::Workspace::Clothes).left==430);
    std::puts("panel layout tests passed");
}
