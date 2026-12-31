// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include <algorithm>
#include <cmath>

namespace hp70ref {
// Measured interior of the HARMONICS module. The outer brass rim, adjacent
// panels, floor strip and every other module remain the original photograph.
inline constexpr int harmonicsLeft=1019,harmonicsTop=5;
inline constexpr int harmonicsWidth=207,harmonicsHeight=502;
inline bool isHarmonicsPlate(int x,int y) {
    return x>=harmonicsLeft&&x<harmonicsLeft+harmonicsWidth&&
           y>=harmonicsTop&&y<harmonicsTop+harmonicsHeight;
}
struct FinishRGB {float r,g,b;};
inline FinishRGB mixFinish(FinishRGB a,FinishRGB b,float t) {
    t=std::clamp(t,0.f,1.f);
    return {a.r+(b.r-a.r)*t,a.g+(b.g-a.g)*t,a.b+(b.b-a.b)*t};
}
inline float finishLuma(FinishRGB c) { return .2126f*c.r+.7152f*c.g+.0722f*c.b; }
inline float smoothFinish(float a,float b,float v) {
    const auto t=std::clamp((v-a)/(b-a),0.f,1.f);
    return t*t*(3.f-2.f*t);
}
inline bool isHarmonicsInkZone(int x,int y) {
    const auto in=[&](int l,int t,int r,int b){return x>=l&&x<=r&&y>=t&&y<=b;};
    if(in(1041,9,1203,35)||in(1042,38,1204,45))return true;
    // 50, zero/maximum scales and all parameter captions, with margins
    // around the original anti-aliased glyphs. No text is re-typeset.
    for(const int dy:{0,112,222}) {
        if(in(1114,57+dy,1140,77+dy) ||
           in(1075,96+dy,1103,121+dy) ||
           in(1150,96+dy,1190,121+dy) ||
           in(1090,129+dy,1165,164+dy))return true;
    }
    return in(1083,407,1121,428)||in(1141,407,1177,428);
}
inline bool isHarmonicsInkCore(int x,int y,FinishRGB src) {
    return isHarmonicsInkZone(x,y)&&finishLuma(src)>=168.f;
}
struct HardwareDisc {float x,y,r,feather,shadow;};
inline constexpr HardwareDisc harmonicsHardware[] {
    {1026,15,9.7f,1.9f,4.0f},{1220,15,9.7f,1.9f,4.0f},
    {1026,498,9.7f,1.9f,4.0f},{1220,498,9.7f,1.9f,4.0f},
    {1127,104,25.f,2.1f,9.f},{1127,216,25.f,2.1f,9.f},{1127,326,25.f,2.1f,9.f},
    {1101,453,17.4f,3.8f,9.f},{1160,450,9.f,2.2f,6.f}
};
inline float harmonicsHardwareMatte(int x,int y) {
    float a=0;
    for(const auto& part:harmonicsHardware) {
        const float d=std::hypot(float(x)-part.x,float(y)-part.y);
        a=std::max(a,1.f-smoothFinish(part.r,part.r+part.feather,d));
    }
    return a;
}
inline float harmonicsSocketMatte(float dx,float dy) {
    return 1.f-smoothFinish(17.4f,21.2f,std::hypot(dx,dy));
}
inline bool isHarmonicsProtectedPixel(int x,int y,FinishRGB src) {
    return !isHarmonicsPlate(x,y)||isHarmonicsInkCore(x,y,src)||
           harmonicsHardwareMatte(x,y)>=.99999f;
}
inline FinishRGB harmonicsEnamelPixel(int x,int y,FinishRGB source,FinishRGB material) {
    if(!isHarmonicsPlate(x,y)||isHarmonicsInkCore(x,y,source))return source;
    const auto hardware=harmonicsHardwareMatte(x,y);
    if(hardware>=.99999f)return source;
    // Preserve the photographed contact shadows on the new painted metal
    // without retaining black rectangles around rotating hardware.
    const float luma=finishLuma(source);
    float contact=0;
    for(const auto& part:harmonicsHardware) {
        const float d=std::hypot(float(x)-part.x,float(y)-part.y);
        const float proximity=1.f-smoothFinish(part.r,part.r+part.shadow,d);
        contact=std::max(contact,proximity*std::clamp((32.f-luma)/29.f,0.f,1.f));
    }
    const float shade=1.f-contact*.57f;
    FinishRGB base{material.r*shade,material.g*shade,material.b*shade};
    // Keep the original label ink. Only the anti-aliased pixels are
    // recomposited against the new olive enamel, rather than black paint.
    // The bright core of each glyph and line is returned unchanged above.
    if(isHarmonicsInkZone(x,y)&&luma>32.f) {
        const float a=std::clamp((luma-32.f)/(168.f-32.f),0.f,1.f);
        base={
            std::clamp(source.r+(base.r-32.f)*(1.f-a),0.f,255.f),
            std::clamp(source.g+(base.g-32.f)*(1.f-a),0.f,255.f),
            std::clamp(source.b+(base.b-32.f)*(1.f-a),0.f,255.f)
        };
    }
    // A sub-three-pixel transition keeps the physical border intact.
    const float edge=std::min({float(x-harmonicsLeft),
        float(harmonicsLeft+harmonicsWidth-1-x),
        float(y-harmonicsTop),float(harmonicsTop+harmonicsHeight-1-y)});
    const float enamelAlpha=smoothFinish(0.f,2.4f,edge)*(1.f-hardware);
    return mixFinish(source,base,enamelAlpha);
}
}
