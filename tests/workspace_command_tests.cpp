#include "workspace_commands.h"
#include "recent_folders.h"
#include <sstream>
#include <cstdlib>
#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "Failed: %s at line %d\n", #x, __LINE__); return 1; } } while (0)
#include <cstdio>
#include <set>
int main() {
    using namespace commands;
    std::set<Id> ids;
    for (const auto& c : List) {
        CHECK(ids.insert(c.id).second);
        CHECK(Matches(c, ""));
        CHECK(Matches(c, c.label));
    }
    bool animation=false; for(const auto& c:List) if(c.id==Id::Animation) animation=Matches(c,"animation workspace");
    CHECK(animation);
    CHECK(Matches(List[4], "cars workspace"));
    CHECK(Matches(List[5], "OUTFITS clothes"));
    CHECK(!Matches(List[4], "cars clothes"));
    CHECK(!Matches(List[0], "missing"));
    CHECK(Matches(List[6], "  ctrl  open "));
    std::vector<std::wstring> folders;
    recent_folders::Remember(folders,L"C:\\Game");
    recent_folders::Remember(folders,L"c:\\game");
    CHECK(folders.size()==1);
    std::stringstream stream;
    recent_folders::Write(stream,folders);
    std::vector<std::wstring> restored;
    CHECK(recent_folders::Read(stream,restored) && restored==folders);
    std::stringstream invalid("bad");
    CHECK(!recent_folders::Read(invalid,restored) && restored==folders);
    std::puts("workspace command tests passed");
}
