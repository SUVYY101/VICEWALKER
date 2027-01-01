#include "alpha_diagnostics.h"
#include <cassert>
#include <string>
int main() {
    auto s=alpha::Report(alpha::Workspace::Vehicles, alpha::Backend::D3D12, 42);
    if(s.find("0.2.0-alpha")==std::string::npos ||
       s.find("workspace: vehicles")==std::string::npos ||
       s.find("uptime_seconds: 42")==std::string::npos ||
       s.find("native_resource_writing: disabled")==std::string::npos ||
       s.find(":\\")!=std::string::npos || s.find("@")!=std::string::npos) return 1;
    if(std::string(alpha::Name(static_cast<alpha::Workspace>(99)))!="unknown") return 1;
    return 0;
}
