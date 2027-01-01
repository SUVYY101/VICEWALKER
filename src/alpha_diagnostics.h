#pragma once
#include <string>

namespace alpha {
inline constexpr const char* Version = "0.2.0-alpha";
enum class Workspace { Textures, Archives, World, Model, Vehicles, Clothes, Media };
enum class Backend { Unknown, D3D11, D3D12 };
inline const char* Name(Workspace w) {
    switch (w) {
    case Workspace::Textures: return "textures";
    case Workspace::Archives: return "archives";
    case Workspace::World: return "world";
    case Workspace::Model: return "model";
    case Workspace::Vehicles: return "vehicles";
    case Workspace::Clothes: return "clothes";
    case Workspace::Media: return "media";
    }
    return "unknown";
}
inline const char* Name(Backend b) {
    switch (b) {
    case Backend::D3D11: return "Direct3D 11";
    case Backend::D3D12: return "Direct3D 12";
    default: return "unknown";
    }
}
// Only enumerated values and counters enter reports. No paths, filenames,
// environment variables, device names or raw error messages are accepted.
inline std::string Report(Workspace w, Backend b, unsigned long long uptimeSeconds) {
    return std::string("ViceWalker diagnostic report\nversion: ") + Version +
        "\nworkspace: " + Name(w) + "\nrenderer: " + Name(b) +
        "\nuptime_seconds: " + std::to_string(uptimeSeconds) +
        "\nnative_resource_writing: disabled\n";
}
}
