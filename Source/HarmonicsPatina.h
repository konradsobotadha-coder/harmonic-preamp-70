// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace hp70ref {
// A strictly local, deterministic finish layer for the HARMONICS faceplate.
// These coordinates are in the measured 1536 x 591 approved photograph.
inline bool isHarmonicsBareMetal(int x,int y) {
    if(x<1022||x>1222||y<50||y>483)return false;
    // The title, rule, screws and all outer rims lie outside this area.
    // Keep ALL of the centre column (legends, scale numerals, knob
    // surrounds, switch, lens and their shadows) bit-for-bit untouched.
    if(x<=1069 || x>=1193)return true;
    // Carefully measured blank band between BLEND (%) and ON/OFF labels.
    return y>=390&&y<=402;
}
struct FinishRGB { float r,g,b; };
inline FinishRGB mixFinish(FinishRGB a,FinishRGB b,float t) {
    t=std::clamp(t,0.f,1.f);
    return {a.r+(b.r-a.r)*t,a.g+(b.g-a.g)*t,a.b+(b.b-a.b)*t};
}
inline float finishHash(int x,int y) {
    std::uint32_t h=std::uint32_t(x)*0x9e3779b9u ^ std::uint32_t(y)*0x85ebca6bu ^ 0x7f4a7c15u;
    h^=h>>16; h*=0x7feb352du; h^=h>>15; h*=0x846ca68bu; h^=h>>16;
    return float(h&65535u)/65535.f;
}
inline float finishNoise(float x,float y) {
    const int ix=int(std::floor(x)),iy=int(std::floor(y));
    float fx=x-ix,fy=y-iy;
    fx=fx*fx*(3.f-2.f*fx);fy=fy*fy*(3.f-2.f*fy);
    const float a=finishHash(ix,iy)+(finishHash(ix+1,iy)-finishHash(ix,iy))*fx;
    const float b=finishHash(ix,iy+1)+(finishHash(ix+1,iy+1)-finishHash(ix,iy+1))*fx;
    return a+(b-a)*fy;
}
struct RustPatch {float x,y,rx,ry,strength;};
// Slight, irregular oxide blooms and pitting, mostly at exposed edges.
inline constexpr RustPatch rustPatches[] {
    {1031,67,13,16,.47f}, {1042,106,13,26,.42f},
    {1214,94,12,24,.46f}, {1208,181,14,21,.34f},
    {1212,244,14,37,.55f}, {1032,286,13,29,.46f},
    {1040,350,18,23,.35f}, {1040,407,15,20,.46f},
    {1212,455,14,27,.56f}, {1030,474,10,13,.44f}
};
struct Scuff {float x1,y1,x2,y2,width,strength;};
// Nonuniform short scratches, occasionally paired with a finer abrasion.
inline constexpr Scuff scuffs[] {
    {1034,76,1050,98,.87f,.62f}, {1036,79,1044,91,.55f,.42f},
    {1199,66,1216,57,.70f,.51f}, {1034,148,1055,145,.73f,.52f},
    {1203,156,1219,177,.79f,.55f}, {1043,214,1051,245,.74f,.60f},
    {1200,266,1220,278,.86f,.58f}, {1208,272,1220,281,.48f,.33f},
    {1027,338,1053,359,.75f,.49f}, {1198,359,1218,352,.69f,.61f},
    {1050,391,1083,399,.65f,.56f}, {1027,460,1048,454,.81f,.47f},
    {1204,469,1218,482,.76f,.58f}
};
inline FinishRGB harmonicsPatinaPixel(int x,int y,FinishRGB original) {
    // Additional luminance guard protects even individual antialiased
    // characters and metal high points if the source artwork ever changes.
    if(!isHarmonicsBareMetal(x,y)||std::max({original.r,original.g,original.b})>48.f)return original;
    const float px=float(x)+.5f,py=float(y)+.5f;
    const float grain=finishHash(x,y);
    const float low=finishNoise(px*.12f,py*.12f),med=finishNoise(px*.37f,py*.37f);
    const float edgeNoise=.42f*low+.35f*med+.23f*grain;
    float rust=0;
    for(const auto& p:rustPatches) {
        const float u=(px-p.x)/p.rx,v=(py-p.y)/p.ry;
        const float radial=1.f-std::hypot(u,v);
        const float ragged=radial+(edgeNoise-.53f)*.75f;
        const float body=std::clamp(ragged*1.6f,0.f,1.f);
        // Patches taper into the intact black coating, with subtle pits.
        rust=std::max(rust,p.strength*body*(.34f+.66f*grain));
    }
    const auto oxide=mixFinish({70,42,29},{139,79,43},std::clamp(.65f*med+.35f*grain,0.f,1.f));
    auto result=mixFinish(original,oxide,rust);
    float scratch=0,shadow=0;
    for(const auto& s:scuffs) {
        const float vx=s.x2-s.x1,vy=s.y2-s.y1;
        const float t=std::clamp(((px-s.x1)*vx+(py-s.y1)*vy)/(vx*vx+vy*vy),0.f,1.f);
        const float cx=s.x1+t*vx,cy=s.y1+t*vy;
        const float taper=std::min({1.f,t*7.f,(1.f-t)*7.f});
        const float broken=.54f+.46f*grain;
        const float d=std::hypot(px-cx,py-cy);
        scratch=std::max(scratch,s.strength*std::clamp(1.f-d/(s.width+.45f),0.f,1.f)*taper*broken);
        const float sd=std::hypot(px-cx,py-cy-.7f);
        shadow=std::max(shadow,.24f*std::clamp(1.f-sd/(s.width+.8f),0.f,1.f)*taper);
    }
    result=mixFinish(result,{14,12,10},shadow);
    // Warm gray exposed steel, not white scratches or painted streaks.
    return mixFinish(result,{132,119,99},scratch);
}
}
