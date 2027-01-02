#include "secure_io.h"
#include <atomic>
#include <thread>
#include <iostream>
#include <chrono>
namespace fs=std::filesystem;
int main() {
    auto dir=fs::temp_directory_path()/("vw-secure-test-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    try {
        if(!fs::create_directory(dir)) return 1;
        auto file=dir/"input.txt";
        {std::ofstream f(file); f<<"safe";}
        if(secure_io::read(file,4)!="safe") throw std::runtime_error("read");
        auto rejected=[&](const fs::path& p,uintmax_t limit) {
            try {secure_io::read(p,limit);} catch(...) {return true;} return false;
        };
        if(!rejected(file,3) || !rejected(file.wstring()+L":stream",100))
            throw std::runtime_error("limit or stream");
        std::error_code ec;
        fs::create_symlink(file,dir/"link",ec);
        if(!ec && !rejected(dir/"link",100)) throw std::runtime_error("symlink");
        std::atomic_bool stop=false;
        std::thread writer([&] {
            while(!stop) {
                std::error_code e;
                fs::rename(file,dir/"moved",e);
                if(!e) fs::rename(dir/"moved",file,e);
            }
        });
        bool bad=false;
        for(int i=0;i<1000;++i) try {
            if(secure_io::read(file,4)!="safe") bad=true;
        } catch(...) {}
        stop=true; writer.join();
        if(bad) throw std::runtime_error("replacement read");
        fs::remove_all(dir); return 0;
    } catch(const std::exception& e) {
        std::cerr<<e.what()<<"\n"; std::error_code ec; fs::remove_all(dir,ec); return 1;
    }
}
