#pragma once
#include <atomic>
#include <chrono>
#include <filesystem>
#include <stdexcept>
#include <string>

// Reserve a fresh directory atomically, including when tests run in parallel.
inline std::filesystem::path CreateTestDirectory(const char* prefix) {
    static std::atomic<unsigned> serial{0};
    auto root=std::filesystem::temp_directory_path();
    for(int attempt=0;attempt<100;attempt++) {
        auto stamp=std::chrono::steady_clock::now().time_since_epoch().count();
        auto path=root/(std::string(prefix)+std::to_string(stamp)+"-"+std::to_string(++serial));
        std::error_code error;
        if(std::filesystem::create_directory(path,error)) return path;
        if(error && error!=std::errc::file_exists) throw std::filesystem::filesystem_error("Create test directory",path,error);
    }
    throw std::runtime_error("Cannot reserve test directory");
}
