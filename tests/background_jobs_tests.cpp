#include "../src/background_jobs.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <chrono>
#include <iostream>
#include <thread>
using namespace background_jobs;
int main() {
    Pool pool(2,100);
    auto first=pool.submit("first","first",1,30,[](Context& c){c.total=2; ++c.completed; ++c.completed; return 42;});
    auto next=pool.submit("next","next",2,20,[](Context&){return 7;},{first.job});
    assert(first.result.get()==42 && next.result.get()==7);
    auto fail=pool.submit("fail","fail",1,1,[](Context&)->int{throw std::runtime_error("test failure");});
    auto dependent=pool.submit("dependent","dependent",1,1,[](Context&){return 1;},{fail.job});
    try {fail.result.get(); assert(false);} catch(const std::runtime_error&) {}
    try {dependent.result.get(); assert(false);} catch(const std::runtime_error&) {}
    auto slow=pool.submit("slow","slow",1,50,[](Context& c){while(!c.cancel) std::this_thread::sleep_for(std::chrono::milliseconds(1)); c.check();});
    try {pool.submit("slow","duplicate",1,0,[](Context&){}); assert(false);} catch(const std::runtime_error&) {}
    try {pool.submit("over","over",1,101,[](Context&){}); assert(false);} catch(const std::runtime_error&) {}
    pool.cancel(slow.job);
    try {slow.result.get(); assert(false);} catch(const std::runtime_error&) {}
    assert(slow.job->state==State::Cancelled);
    assert(pool.rows().size()==5);
    {
        std::atomic_bool sealed{false}, release{false};
        auto commit=pool.submit("commit","commit",1,1,[&](Context& c){
            c.seal(); sealed=true;
            while(!release) std::this_thread::sleep_for(std::chrono::milliseconds(1));
        });
        while(!sealed) std::this_thread::sleep_for(std::chrono::milliseconds(1));
        pool.cancel(commit.job); assert(!commit.job->cancel);
        release=true; commit.result.get(); assert(commit.job->state==State::Completed);
    }
    pool.shutdown();
    try {pool.submit("closed","closed",1,0,[](Context&){}); assert(false);} catch(const std::runtime_error&) {}
    {
        Pool bounded(1,1024);
        std::atomic_bool running{false}, release{false};
        auto gate=bounded.submit("gate","gate",1,1,[&](Context& c){
            running=true;
            while(!release && !c.cancel) std::this_thread::sleep_for(std::chrono::milliseconds(1));
            c.check();
        });
        while(!running) std::this_thread::sleep_for(std::chrono::milliseconds(1));
        std::vector<std::future<void>> pending;
        for(int i=0;i<32;++i) {
            auto ticket=bounded.submit("queued-"+std::to_string(i),"queued",1,1,[](Context&){});
            pending.push_back(std::move(ticket.result));
        }
        try {bounded.submit("overflow","overflow",1,1,[](Context&){}); assert(false);} catch(const std::runtime_error&) {}
        bounded.cancel(gate.job);
        try {gate.result.get(); assert(false);} catch(const std::runtime_error&) {}
        for(auto& f:pending) f.get();
        bounded.shutdown();
    }
    std::cout<<"Background jobs passed\n";
}
