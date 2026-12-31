// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include <algorithm>
#include <cmath>

namespace hp70ref {
// A two-position lever travels about its fixed socket on exactly one axis.
// The photograph was taken with its shaft pointed up and left. The texture
// is sampled onto a horizontal capsule instead of reflecting that diagonal.
inline constexpr float horizontalThrow=22.f;
inline constexpr float horizontalTipRadius=5.8f;
inline constexpr float horizontalShaftRadius=4.8f;
struct LeverSample {
    float sourceX,sourceY,coverage;
};
inline LeverSample mapHorizontalLever(float dx,float dy,float originalTipDx,float originalTipDy,bool first) {
    const float u=first?-dx:dx;
    const float v=dy;
    const float originalThrow=std::hypot(originalTipDx,originalTipDy);
    if(originalThrow<1.f)return {0.f,0.f,0.f};
    const float ax=originalTipDx/originalThrow,ay=originalTipDy/originalThrow;
    const float along=u*originalThrow/horizontalThrow;
    // Keep the photographic highlights on the upper side in BOTH positions.
    const float nx=ay,ny=-ax;
    const float shaftDistance=std::hypot(u-std::clamp(u,0.f,horizontalThrow),v);
    const float capDistance=std::hypot(u-horizontalThrow,v);
    const float coverage=std::clamp(std::max(horizontalShaftRadius-shaftDistance,
                         horizontalTipRadius-capDistance)+.5f,0.f,1.f);
    return {ax*along+nx*v,ay*along+ny*v,coverage};
}
}
