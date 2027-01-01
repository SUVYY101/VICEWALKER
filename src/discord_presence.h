#pragma once
#include <atomic>
#include <condition_variable>
#include <ctime>
#include <filesystem>
#include <mutex>
#include <string>
#include <thread>

namespace presence {
enum class Workspace { Idle, World, Project, Interiors, Vehicles, Showroom, Clothes, Model, Textures, Archives };
struct Preferences {
    bool enabled=false, workspace=true, asset=false, version=true, timer=true, links=true, workspaceIcons=false;
    std::string applicationId;
};
struct Activity {
    Workspace workspace=Workspace::Idle;
    // Only names obtained from the built-in game asset index may be supplied.
    std::string publicAsset;
};
const char* WorkspaceText(Workspace);
const char* WorkspaceIcon(Workspace);
bool ValidId(const std::string&);
std::string BuildActivity(const Activity&, const Preferences&, std::time_t start);
class Service {
public:
    ~Service();
    void Start(const std::filesystem::path& settings);
    void Stop();
    Preferences GetPreferences();
    void SetPreferences(const Preferences&);
    void Update(const Activity&);
    const char* Status() const;
private:
    void Run();
    std::mutex mutex;
    std::condition_variable wake;
    Preferences prefs;
    Activity activity;
    std::filesystem::path file;
    std::thread worker;
    bool stopping=false;
    unsigned long long revision=0;
    std::time_t started=0;
    std::atomic<int> status{0};
};
Service& Instance();
}
