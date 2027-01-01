#pragma once
#include <array>

namespace showroom_materials {
// Presentation assignments are always explicit and never alter native bindings.
enum class Kind { Native, Paint, Glass, Rubber, Chrome, Plastic, Carbon, Lens, Interior, Count };
inline constexpr const char* Names[] = {"Native", "Paint", "Glass", "Rubber", "Chrome", "Plastic", "Carbon fiber", "Light lens", "Interior"};
struct Response { float metal, roughness, coat, coatRoughness; };
inline constexpr std::array<Response,9> Responses = {{
    {0,0,0,0}, {.30f,.28f,1,.16f}, {0,.09f,1,.09f},
    {0,.78f,0,1}, {1,.16f,0,1}, {0,.58f,.15f,.45f}, {.12f,.35f,.65f,.22f},
    {0,.12f,1,.10f}, {0,.64f,.12f,.5f}
}};
inline constexpr bool Valid(int k) { return k>=0 && k<(int)Kind::Count; }
inline constexpr bool VisibleAtLevel(bool hidden, int surfaceLevel, int selectedLevel) {
    return !hidden && surfaceLevel==selectedLevel;
}
}
