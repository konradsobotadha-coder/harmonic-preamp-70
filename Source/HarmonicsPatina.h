// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace hp70ref {
// A strictly local, deterministic finish layer for the HARMONICS faceplate.
// Coordinates are in the measured 1536 x 591 approved photograph.
inline bool isHarmonicsBareMetal(int x,int y) {
    if(x<1022||x>1222||y<50||y>483)return false;
    // The title, rule, screws and all outer rims lie outside this area.
    if(x<=1069 || x>=1193)return true;
    // Only the measured blank gaps between the legend/control rows.
    // Preserve every numeral, printed label, knob, socket and indicator.
    if((y>=50&&y<=55)||(y>=163&&y<=173)||(y>=275&&y<=282)||(y>=389&&y<=402))return true;
    if((x<=1093||x>=1165)&&((y>=134&&y<=165)||(y>=245&&y<=273)||(y>=355&&y<=388)))return true;
    return false;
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
inline float smoothFinish(float a,float b,float v) {
    const float t=std::clamp((v-a)/(b-a),0.f,1.f);
    return t*t*(3.f-2.f*t);
}
struct RustPatch {float x,y,rx,ry,strength;};
// Overlapping, irregular corrosion blooms. Clustering around the edge
// creates areas of peeling paint rather than evenly spaced round spots.
inline constexpr RustPatch rustPatches[] {
    {1026,69,18,27,.91f},{1038,91,20,35,.93f},{1043,125,13,28,.77f},
    {1218,76,15,28,.70f},{1215,108,17,39,.85f},{1205,139,17,23,.72f},
    {1026,191,16,39,.87f},{1043,213,18,32,.75f},{1056,177,12,10,.63f},
    {1219,225,17,63,.97f},{1207,257,17,33,.88f},{1215,305,14,21,.78f},
    {1031,281,15,27,.72f},{1033,330,25,39,.96f},{1049,360,19,24,.78f},
    {1071,396,21,10,.65f},{1036,424,24,44,.89f},{1034,465,16,17,.81f},
    {1218,398,16,32,.85f},{1206,451,22,32,.93f},{1216,468,14,19,.90f}
};
struct Scuff {float x1,y1,x2,y2,bend,width,strength;};
// Uneven scuff clusters caused by abrasion in several directions. Each
// track has its own bend, thickness, break-up and taper, including short
// hairlines, longer gouges, and crossing scratches.
inline constexpr Scuff scuffs[] {
    {1027,61,1052,94,1.3f,1.05f,.90f},{1031,65,1049,89,-.8f,.42f,.65f},
    {1039,76,1057,101,.8f,.54f,.75f},{1038,98,1055,119,-1.3f,.50f,.63f},
    {1025,99,1047,82,1.1f,.66f,.65f},{1033,121,1061,117,1.2f,.85f,.81f},
    {1037,126,1051,124,-.4f,.43f,.65f},{1044,136,1076,154,2.1f,.67f,.83f},
    {1057,146,1084,156,.7f,.45f,.68f},
    {1196,57,1218,52,-.9f,.61f,.72f},{1202,71,1220,66,.5f,.51f,.57f},
    {1200,85,1217,116,1.3f,1.03f,.91f},{1199,89,1213,114,.4f,.46f,.68f},
    {1196,126,1216,110,1.6f,.60f,.80f},{1198,135,1214,143,-.9f,.48f,.63f},
    {1172,153,1214,167,1.7f,.79f,.84f},{1187,158,1211,165,-.4f,.44f,.56f},
    {1033,179,1052,208,-1.5f,.86f,.86f},{1037,184,1051,202,.5f,.46f,.75f},
    {1027,203,1059,193,1.5f,.55f,.70f},{1037,219,1055,253,1.5f,1.02f,.91f},
    {1041,222,1055,244,.6f,.48f,.73f},{1048,250,1078,267,-1.8f,.60f,.75f},
    {1200,197,1220,218,1.8f,.75f,.85f},{1197,204,1213,222,-.8f,.45f,.65f},
    {1208,225,1213,252,1.1f,.58f,.78f},{1195,244,1221,263,-1.6f,1.02f,.95f},
    {1199,249,1218,263,.6f,.49f,.65f},{1207,265,1219,278,-.6f,.42f,.70f},
    {1219,239,1197,259,1.5f,.61f,.78f},{1173,278,1204,279,-.9f,.52f,.73f},
    {1027,278,1047,306,1.4f,.75f,.78f},{1031,289,1049,309,-.4f,.44f,.62f},
    {1025,326,1064,355,-2.1f,1.04f,.93f},{1031,330,1062,355,.3f,.50f,.72f},
    {1036,340,1056,323,1.1f,.63f,.78f},{1030,353,1067,372,1.2f,.60f,.85f},
    {1048,361,1087,377,-2.1f,1.02f,.92f},{1051,365,1080,379,-.7f,.45f,.64f},
    {1199,316,1218,334,-.7f,.48f,.68f},{1202,352,1217,349,1.1f,.75f,.80f},
    {1176,371,1213,364,1.6f,.53f,.78f},{1209,378,1198,392,-.5f,.49f,.72f},
    {1047,392,1087,400,1.6f,.89f,.85f},{1050,396,1073,401,-.9f,.46f,.62f},
    {1025,417,1062,434,-1.5f,.83f,.85f},{1030,423,1047,430,1.0f,.45f,.64f},
    {1028,444,1052,439,1.5f,.69f,.81f},{1039,450,1056,467,-.8f,.58f,.70f},
    {1026,466,1048,459,.8f,.92f,.86f},{1200,412,1220,430,1.2f,.68f,.82f},
    {1201,444,1219,463,1.5f,.86f,.88f},{1206,451,1218,467,-.6f,.46f,.69f},
    {1198,467,1217,480,1.4f,1.02f,.90f},{1202,470,1214,479,-.6f,.45f,.65f},
    {1220,445,1202,464,-1.f,.63f,.76f}
};
inline FinishRGB harmonicsPatinaPixel(int x,int y,FinishRGB original) {
    // Additional luminance guard protects even individual antialiased
    // characters and metal high points if the source artwork ever changes.
    if(!isHarmonicsBareMetal(x,y)||std::max({original.r,original.g,original.b})>48.f)return original;
    // Feather the effects inside the mask so corrosion never ends along a
    // conspicuous rectangular selection edge. Printed pixels stay exact.
    int edgeDistance=7;
    for(int d=1;d<=7;++d) {
        if(!isHarmonicsBareMetal(x-d,y)||!isHarmonicsBareMetal(x+d,y)||
           !isHarmonicsBareMetal(x,y-d)||!isHarmonicsBareMetal(x,y+d)){
            edgeDistance=d-1;break;
        }
    }
    const float rustFeather=smoothFinish(0.f,6.f,float(edgeDistance));
    const float scratchFeather=smoothFinish(0.f,3.f,float(edgeDistance));
    const float px=float(x)+.5f,py=float(y)+.5f;
    const float grain=finishHash(x,y);
    const float broad=finishNoise(px*.065f,py*.065f);
    const float low=finishNoise(px*.18f,py*.18f);
    const float med=finishNoise(px*.48f,py*.48f);
    const float edgeNoise=.42f*broad+.34f*low+.24f*med;
    float rust=0;
    for(const auto& p:rustPatches) {
        const float u=(px-p.x)/p.rx,v=(py-p.y)/p.ry;
        const float radial=1.f-std::hypot(u,v);
        const float ragged=radial+(edgeNoise-.53f)*.95f+(med-.5f)*.25f;
        const float body=smoothFinish(-.16f,.66f,ragged);
        rust=std::max(rust,p.strength*body);
    }
    // Multiple iron-oxide tones from dark umber to reddish and ochre
    // abrasion. Patchy flaking, jagged pitting and directional grain break
    // up the texture, while original brightness still shows through.
    rust*=rustFeather;
    const float crust=smoothFinish(.30f,.68f,.45f*low+.40f*med+.15f*grain);
    const float pit=smoothFinish(.70f,.98f,grain)*smoothFinish(.36f,.72f,med);
    const float fleck=smoothFinish(.62f,.96f,.55f*grain+.45f*med);
    const auto umber=mixFinish({49,27,19},{103,49,26},low);
    const auto sienna=mixFinish({118,48,22},{179,91,37},.50f*med+.50f*grain);
    const auto ochre=mixFinish(sienna,{198,122,60},.48f*fleck);
    const auto oxide=mixFinish(mixFinish(umber,ochre,crust),{28,16,11},pit*.65f);
    const float opacity=rust*(.37f+.54f*crust+.09f*grain);
    auto result=mixFinish(original,oxide,opacity);
    // Fine relief along flaked edges: shadow and bright oxidized chips.
    result=mixFinish(result,{34,20,13},rust*pit*.27f);
    result=mixFinish(result,{168,92,42},rust*fleck*crust*.19f);
    float steel=0,shadow=0,aged=0;
    for(std::size_t i=0;i<sizeof(scuffs)/sizeof(scuffs[0]);++i) {
        const auto& s=scuffs[i];
        // Skip distant tracks; greatly reduces work during editor opening.
        const float pad=std::abs(s.bend)+s.width+3.f;
        if(px<std::min(s.x1,s.x2)-pad||px>std::max(s.x1,s.x2)+pad||
           py<std::min(s.y1,s.y2)-pad||py>std::max(s.y1,s.y2)+pad)continue;
        const float vx=s.x2-s.x1,vy=s.y2-s.y1;
        const float span=std::hypot(vx,vy),nx=-vy/span,ny=vx/span;
        const float t=std::clamp(((px-s.x1)*vx+(py-s.y1)*vy)/(span*span),0.f,1.f);
        // Slight curvature and irregular torn edges along each scratch.
        const float wobble=s.bend*std::sin(3.14159265f*t)
            +(finishNoise(t*span*.77f,float(i)*3.17f)-.5f)*.62f;
        const float cx=s.x1+t*vx+nx*wobble,cy=s.y1+t*vy+ny*wobble;
        const float taper=std::min({1.f,t*7.f,(1.f-t)*7.f});
        const float broken=.28f+.72f*finishNoise(t*span*1.35f,float(i)*7.31f);
        const float halfWidth=s.width*(.72f+.47f*finishNoise(t*span*.42f,float(i)*1.71f));
        const float d=std::hypot(px-cx,py-cy);
        const float cover=smoothFinish(halfWidth+.52f,0.f,d)*taper*broken;
        const float groove=smoothFinish(halfWidth+1.00f,0.f,std::hypot(px-cx,py-cy-.62f))*taper;
        const float lip=smoothFinish(halfWidth+.19f,0.f,std::hypot(px-cx,py-cy+.43f))*taper*broken;
        shadow=std::max(shadow,.54f*s.strength*groove);
        steel=std::max(steel,s.strength*(.78f*cover+.20f*lip)*(.78f+.22f*grain));
        aged=std::max(aged,.16f*s.strength*groove*rust);
    }
    result=mixFinish(result,{16,12,9},shadow*scratchFeather);
    // Exposed metal catching light inside the groove, with tarnished
    // warm edges and small breaks rather than flat white painted lines.
    result=mixFinish(result,{117,67,37},aged*scratchFeather);
    const auto exposed=mixFinish({132,119,99},{202,182,147},.40f+.60f*grain);
    return mixFinish(result,exposed,steel*scratchFeather);
}
}
