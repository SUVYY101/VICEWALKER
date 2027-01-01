#pragma once
#include "world_index.h"
world_index::Paths Rpf9AnimationPaths();
void NativeAnimationDraw(float height);
void NativeAnimationShutdown();
world_index::Paths Rpf9AnimationPrepare(world_index::Paths paths);
int NativeAnimationCheck(const std::wstring& game,const std::wstring& toc,const std::wstring& names,const std::wstring& report);

void NativeAnimationAutoload();
bool NativeAnimationBusy();
