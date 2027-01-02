#include "safe_output.h"
#include <fstream>
#include <iostream>
#include <chrono>
namespace fs=std::filesystem;
int main() {
#ifdef _WIN32
    auto root=fs::temp_directory_path()/("vw-output-test-"+std::to_string(GetCurrentProcessId())+"-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    try {
        if(!fs::create_directory(root)) return 1;
        auto expectReject=[](auto fn){try{fn();}catch(const std::exception&){return;}throw std::runtime_error("Expected rejection");};
        for(auto name:{L"..",L"CON.txt",L"file:stream",L"bad. ",L"LPT1"}) 
            expectReject([&]{safe_output::component(fs::path(name));});
        auto file=root/L"test.txt";
        safe_output::write(file,std::string("first"));
        expectReject([&]{safe_output::write(file,std::string("bad"));});
        safe_output::write(file,std::string("second"),true);
        {
            safe_output::Stream stream(root/L"stream.bin");
            std::string payload(2*1024*1024+17,'a');
            stream.put(payload.data(),payload.size()); stream.rewind();
            char first[32]{};
            if(stream.read(first,sizeof first)!=sizeof first || first[0]!='a') throw std::runtime_error("Stream read failed");
            stream.rewind(); stream.put("test",4); stream.commit(false);
        }
        {
            safe_output::Stream abandoned(root/L"abandoned.bin");
            abandoned.put("discard",7);
        }
        if(fs::exists(root/L"abandoned.bin")) throw std::runtime_error("Abandoned stream published");
        expectReject([&]{safe_output::Stream stream(root/L"stream.bin"); stream.put("bad",3); stream.commit(false);});
        std::ifstream in(file);std::string text;in>>text;in.close();
        if(text!="second") throw std::runtime_error("Replacement failed");
        auto child=root/L"locked";fs::create_directory(child);
        {safe_output::Directories locks;locks.pin(child);
         if(MoveFileExW(child.c_str(),(root/L"moved").c_str(),0)) throw std::runtime_error("Directory could be replaced");}
        {safe_output::Tree tree(root/L"project");safe_output::directory(tree.stage/L"textures");
         safe_output::write(tree.stage/L"textures"/L"test.txt",std::string("ok"));tree.commit();}
        if(!fs::exists(root/L"project"/L"textures"/L"test.txt")) throw std::runtime_error("Tree commit failed");
        std::error_code ec;fs::create_symlink(file,root/L"link",ec);
        if(!ec) expectReject([&]{safe_output::write(root/L"link"/L"child",std::string("bad"));});
        fs::remove_all(root);return 0;
    } catch(const std::exception& e) {std::cerr<<e.what()<<"\n";std::error_code ec;fs::remove_all(root,ec);return 1;}
#else
    return 0;
#endif
}
