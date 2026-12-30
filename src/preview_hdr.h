#pragma once
#include <string>
#include <vector>

namespace preview_hdr {
struct Image {
    int width = 0, height = 0;
    std::vector<float> rgb;
};
// Reads a Radiance RGBE equirectangular image with -Y +X orientation.
bool Read(const std::wstring& path, Image& image, std::string& error);
constexpr int Width = 64, Height = 32, Levels = 7;
// Six GGX roughness levels followed by cosine-weighted diffuse irradiance / pi.
std::vector<float> Bake(const Image& image);
}
