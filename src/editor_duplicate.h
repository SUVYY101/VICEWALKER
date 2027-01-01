#pragma once
#include "editor_project.h"
#include <unordered_map>

namespace editor {
// Source slots are -1 for native world objects. Selected project parents are
// remapped to their copies; external parents are detached.
inline std::vector<int> AppendDuplicates(Project& project,
        const std::vector<std::pair<int,Item>>& sources) {
    std::vector<int> slots;
    if(sources.empty()) return slots;
    std::unordered_map<int,int> remap;
    const int first=(int)project.items.size();
    for(size_t i=0;i<sources.size();++i) {
        if(sources[i].first>=0) remap[sources[i].first]=first+(int)i;
        slots.push_back(first+(int)i);
    }
    project.Checkpoint();
    for(const auto& source:sources) {
        Item copy=source.second;
        auto parent=remap.find(copy.parent);
        copy.parent=parent==remap.end()?-1:parent->second;
        copy.lodChild=copy.parent>=0 && copy.lodChild;
        copy.source=-1; copy.signature=0; copy.hidden=false; copy.removed=false;
        copy.matrix[3]+=1;
        project.items.push_back(std::move(copy));
    }
    return slots;
}
}
