#pragma once
#include <algorithm>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <functional>
#include <future>
#include <memory>
#include <mutex>
#include <stdexcept>
#include <string>
#include <thread>
#include <type_traits>
#include <vector>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace background_jobs {
enum class State {Queued,Running,Cancelling,Completed,Failed,Cancelled};
inline bool terminal(State s) {return s==State::Completed || s==State::Failed || s==State::Cancelled;}
struct Context {
    std::atomic_bool cancel{false};
    std::atomic_bool sealed{false};
    std::mutex cancellationMutex;
    // Once publication starts, cancellation must not race a committed output.
    void seal() {std::lock_guard<std::mutex> lock(cancellationMutex); check(); sealed=true;}
    bool requestCancel() {std::lock_guard<std::mutex> lock(cancellationMutex); if(sealed) return false; cancel=true; return true;}
    // Stage names must have static storage duration.
    std::atomic<const char*> operation{"Queued"};
    void stage(const char* name) {operation.store(name);}
    std::atomic<uint64_t> completed{0}, total{0};
    void check() const {if(cancel.load()) throw std::runtime_error("Job cancelled");}
};
struct Job : Context {
    uint64_t id=0, bytes=0;
    int priority=0;
    std::string key,name,error;
    std::atomic<State> state{State::Queued};
    std::chrono::steady_clock::time_point started=std::chrono::steady_clock::now();
    std::atomic<int64_t> finishedNs{0};
    void finish(State s) {finishedNs=std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now()-started).count(); state.store(s);}
    std::vector<std::shared_ptr<Job>> dependencies;
};
template<class T> struct Ticket {std::shared_ptr<Job> job; std::future<T> result;};
class Pool {
    struct Work {std::shared_ptr<Job> job; std::function<void()> run;};
    std::mutex mutex;
    std::condition_variable cv;
    std::vector<Work> queue;
    std::vector<std::shared_ptr<Job>> history;
    std::vector<std::thread> workers;
    uint64_t next=1, reserved=0, budget;
    bool stopping=false;
    bool ready(const Work& w) const {
        if(w.job->cancel) return true;
        for(auto& d:w.job->dependencies) if(!terminal(d->state.load())) return false;
        return true;
    }
    void worker() {
        for(;;) {
            Work w;
            {
                std::unique_lock<std::mutex> l(mutex);
                cv.wait(l,[&]{return stopping || std::any_of(queue.begin(),queue.end(),[&](const Work& x){return ready(x);});});
                auto best=queue.end();
                for(auto i=queue.begin();i!=queue.end();++i)
                    if(ready(*i) && (best==queue.end() || i->job->priority>best->job->priority)) best=i;
                if(best==queue.end()) {if(stopping) return; continue;}
                w=std::move(*best); queue.erase(best);
                w.job->state=w.job->cancel?State::Cancelling:State::Running; w.job->stage("Starting");
            }
            w.run();
            {
                std::lock_guard<std::mutex> l(mutex);
                reserved-=w.job->bytes;
            }
            cv.notify_all();
        }
    }
public:
    explicit Pool(size_t count=std::max(1u,std::min(4u,std::thread::hardware_concurrency())),uint64_t memory=512ull<<20)
        :budget(memory) {
        for(size_t i=0;i<std::max<size_t>(1,std::min<size_t>(count,8));++i) workers.emplace_back([this]{worker();});
    }
    Pool(const Pool&)=delete;
    ~Pool() {shutdown();}
    template<class F> auto submit(std::string key,std::string name,int priority,uint64_t bytes,F fn,
                                   std::vector<std::shared_ptr<Job>> deps={}) {
        using T=std::invoke_result_t<F,Context&>;
        std::lock_guard<std::mutex> l(mutex);
        if(stopping) throw std::runtime_error("Job system is stopping");
        if(queue.size()>=32 || bytes>budget-reserved) throw std::runtime_error("Job queue or memory budget exceeded");
        for(auto& j:history) if(j->key==key && !terminal(j->state.load())) throw std::runtime_error("Job already active");
        auto j=std::make_shared<Job>(); j->id=next++; j->key=std::move(key); j->name=std::move(name);
        j->priority=priority; j->bytes=bytes; j->dependencies=std::move(deps);
        auto task=std::make_shared<std::packaged_task<T()>>([j,fn=std::move(fn)]() mutable -> T {
            try {
                j->check();
                for(auto& d:j->dependencies) if(d->state!=State::Completed) throw std::runtime_error("Dependency failed");
                if constexpr(std::is_void_v<T>) {fn(*j); j->check(); j->finish(State::Completed); return;}
                else {T value=fn(*j); j->check(); j->finish(State::Completed); return value;}
            } catch(const std::exception& e) {
                j->error=e.what(); j->finish(j->cancel?State::Cancelled:State::Failed); throw;
            } catch(...) {j->error="Unknown job error"; j->finish(State::Failed); throw;}
        });
        auto future=task->get_future();
        queue.push_back({j,[task]{(*task)();}}); reserved+=bytes; history.push_back(j);
        while(history.size()>128) {
            auto old=std::find_if(history.begin(),history.end(),[](const auto& x){return terminal(x->state.load());});
            if(old==history.end()) break;
            history.erase(old);
        }
        cv.notify_all(); return Ticket<T>{j,std::move(future)};
    }
    void cancel(const std::shared_ptr<Job>& j) {
        if(!j || terminal(j->state.load())) return;
        if(!j->requestCancel()) return;
        auto s=j->state.load();
        while(!terminal(s) && !j->state.compare_exchange_weak(s,State::Cancelling)) {}
        cv.notify_all();
    }
    struct Row {uint64_t id,completed,total; State state; std::string name,error,operation; double seconds; bool cancellable;};
    std::vector<Row> rows() {
        std::lock_guard<std::mutex> l(mutex); std::vector<Row> out;
        for(auto& j:history) {
            auto s=j->state.load();
            // Error is written before the terminal state is published.
            out.push_back({j->id,j->completed.load(),j->total.load(),s,j->name,terminal(s)?j->error:"",j->operation.load(),
                terminal(s)?j->finishedNs.load()*1e-9:std::chrono::duration<double>(std::chrono::steady_clock::now()-j->started).count(),!j->sealed.load()});
        }
        return out;
    }
    void cancel(uint64_t id) {std::lock_guard<std::mutex> l(mutex); for(auto& j:history) if(j->id==id) cancel(j);}
    void shutdown() {
        {std::lock_guard<std::mutex> l(mutex); if(stopping) return; stopping=true;
         for(auto& j:history) cancel(j);}
        cv.notify_all(); for(auto& t:workers) if(t.joinable()) t.join();
    }
};
inline uint64_t memoryBudget() {
#ifdef _WIN32
    MEMORYSTATUSEX status{}; status.dwLength=sizeof(status);
    if(GlobalMemoryStatusEx(&status)) return std::clamp<uint64_t>(status.ullAvailPhys/8,64ull<<20,512ull<<20);
#endif
    return 512ull<<20;
}
inline Pool& instance() {static Pool p(std::max(1u,std::min(4u,std::thread::hardware_concurrency())),memoryBudget()); return p;}
}
