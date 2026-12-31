#pragma once
#include <cmath>

namespace showroom_camera {
enum class Shot { ThreeQuarterA, ThreeQuarterB, Side, Detail };
struct View { float yaw, pitch, fov; };
// The long bounds axis gives a useful composition without assuming which
// end of an unverified drawable is its front.
inline View Preset(const float* mn,const float* mx,Shot shot) {
    float axis=(mx[0]-mn[0] >= mx[1]-mn[1])?0.f:90.f;
    switch(shot) {
    case Shot::ThreeQuarterA: return {axis+38,-12,27};
    case Shot::ThreeQuarterB: return {axis+142,-10,30};
    case Shot::Side: return {axis+90,-6,32};
    case Shot::Detail: return {axis+35,-18,20};
    }
    return {axis+38,-12,27};
}
}
