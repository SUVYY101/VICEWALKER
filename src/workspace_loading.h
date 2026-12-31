#pragma once
#include <atomic>
namespace workspace_loading {
inline std::atomic<int> progress{-1};
// Initialization stages are weighted estimates. Only the initializing thread
// updates progress, and the UI reads it atomically.
inline thread_local bool tracking=false;
inline void Stage(int percent) {
    if(tracking) progress.store(percent,std::memory_order_relaxed);
}
}