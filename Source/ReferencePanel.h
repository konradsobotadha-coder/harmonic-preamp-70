// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include <JuceHeader.h>
#include "PanelSwitch.h"
#include "HorizontalLever.h"
#include "HarmonicsPatina.h"
#include <array>
#include <cmath>

namespace hp70ref {
constexpr int width = 1536, height = 591;
inline juce::Image withHarmonicsPatina(const juce::Image& original,const juce::Image& texture) {
    if(!original.isValid()||original.getWidth()!=width||original.getHeight()!=height||
       !texture.isValid()||texture.getWidth()!=harmonicsWidth||texture.getHeight()!=harmonicsHeight)
        return original;
    auto worn=original.createCopy();
    // The embedded, photo-real olive enamel swatch is used only beneath
    // original HARMONICS ink and hardware. No audio-thread texture work.
    for(int y=harmonicsTop;y<harmonicsTop+harmonicsHeight;++y)
        for(int x=harmonicsLeft;x<harmonicsLeft+harmonicsWidth;++x) {
            const auto src=original.getPixelAt(x,y);
            const auto paint=texture.getPixelAt(x-harmonicsLeft,y-harmonicsTop);
            const FinishRGB rgb{float(src.getRed()),float(src.getGreen()),float(src.getBlue())};
            const FinishRGB enamel{float(paint.getRed()),float(paint.getGreen()),float(paint.getBlue())};
            const auto altered=harmonicsEnamelPixel(x,y,rgb,enamel);
            if(altered.r==rgb.r && altered.g==rgb.g && altered.b==rgb.b)continue;
            worn.setPixelAt(x,y,juce::Colour::fromRGBA(
                juce::uint8(juce::roundToInt(altered.r)),
                juce::uint8(juce::roundToInt(altered.g)),
                juce::uint8(juce::roundToInt(altered.b)),src.getAlpha()));
        }
    return worn;
}

struct Knob {
    const char* id;
    int x,y,r;
    float sweep; // degrees from the centre mark to either engraved endpoint
    juce::Rectangle<int> bounds() const { return {x-r-3,y-r-3,2*r+6,2*r+6}; }
};
// Measured directly in the approved image, not a rescaled approximation of
// the old panel. Each rotary control is independently attached to its APVTS ID.
inline constexpr Knob knobs[] {
    {"input",112,113,28,90},{"drive",112,236,28,90},{"preTrim",112,358,28,90},
    {"lf",319,168,28,62},{"lmf",447,168,28,62},{"hmf",575,168,28,62},{"hf",702,168,28,62},
    {"lg",319,288,28,62},{"lmg",447,288,28,62},{"hmg",575,288,28,62},{"hg",702,288,28,62},
    {"hpFreq",368,432,27,84},{"lpFreq",689,432,27,84},
    {"reduction",897,104,25,90},{"makeup",897,217,25,90},{"sc",897,326,25,90},
    {"even",1127,104,25,90},{"odd",1127,216,25,90},{"harmonic",1127,326,25,90},
    {"mix",1295,426,24,90},{"output",1387,309,61,120}
};
inline const Knob* knob(const juce::String& name) {
    for (const auto& k : knobs) if (name == k.id) return &k;
    return nullptr;
}
struct Switch {
    const char* id;
    int x,y,lampX,lampY;
    int left,top,w,h;
    bool large,referenceLamp;
    float photographedTipX=0.f,photographedTipY=0.f;
    juce::Rectangle<int> bounds() const {return {left,top,w,h};}
};
// Exactly separate socket locations for COMP/LIMIT and compressor enable.
// Each lamp is painted from actual parameter state, not the baked photograph.
inline constexpr Switch switches[] {
    {"preOn",84,462,156,462,51,438,121,50,true,true,63.5f,449.0f},
    {"limit",835,453,0,0,806,429,59,48,true,false,815.0f,439.0f},
    {"compOn",934,453,984,449,906,429,94,48,true,true,914.0f,441.0f},
    {"harmOn",1101,453,1160,450,1073,429,101,48,true,true,1082.5f,438.5f},
    {"hpOn",265,443,297,443,248,428,64,32,false,false},
    {"eqOn",481,443,513,443,464,428,64,32,false,true},
    {"lpOn",585,443,617,443,568,428,64,32,false,false},
    {"bypass",1470,444,1501,445,1449,429,72,35,false,true},
    {"agc",1392,473,1391,424,1374,410,36,81,false,true}
};
inline const Switch* sw(const juce::String& name) {
    for (const auto& s : switches) if (name == s.id) return &s;
    return nullptr;
}
inline juce::Rectangle<int> meterSelectorBounds() { return {1335,163,108,44}; }
inline juce::Rectangle<int> movingMeterBounds() { return {1287,62,198,89}; }
inline juce::Rectangle<int> masterLegendBounds() { return {1438,409,83,19}; }

inline void patch(juce::Graphics& g,const juce::Image& image,juce::Rectangle<int> src,
                  juce::Rectangle<int> dst) {
    if (!image.isValid()) return;
    g.drawImage(image,dst.getX(),dst.getY(),dst.getWidth(),dst.getHeight(),
          src.getX(),src.getY(),src.getWidth(),src.getHeight());
}
inline constexpr int largeSpriteHalfWidth=28,largeSpriteHalfHeight=23;
inline juce::Rectangle<int> largeSpriteBounds(const Switch& s) {
    return {s.x-largeSpriteHalfWidth,s.y-largeSpriteHalfHeight,
            2*largeSpriteHalfWidth+1,2*largeSpriteHalfHeight+1};
}
inline juce::Colour samplePhoto(const juce::Image& image,float x,float y) {
    const int ix=int(std::floor(x)),iy=int(std::floor(y));
    const float fx=x-ix,fy=y-iy;
    return image.getPixelAt(ix,iy).interpolatedWith(image.getPixelAt(ix+1,iy),fx)
        .interpolatedWith(image.getPixelAt(ix,iy+1)
        .interpolatedWith(image.getPixelAt(ix+1,iy+1),fx),fy);
}
inline juce::Image makeHorizontalSwitchSprite(const juce::Image& image,const juce::Image& original,
                                                      const Switch& s,bool first) {
    if(!image.isValid()||!original.isValid())return {};
    const auto b=largeSpriteBounds(s);
    juce::Image sprite(juce::Image::ARGB,b.getWidth(),b.getHeight(),true);
    for(int y=0;y<b.getHeight();++y)for(int x=0;x<b.getWidth();++x) {
        const int px=b.getX()+x,py=b.getY()+y;
        const int dx=px-s.x,dy=py-s.y;
        // The photographed shaft occludes the left half of the mount. Its
        // unobstructed right half supplies the same brass ring and panel
        // texture; the socket itself stays identical in both positions.
        const auto socket=juce::String(s.id)=="harmOn"
            ? image.getPixelAt(px,py).interpolatedWith(
                original.getPixelAt(s.x+std::abs(dx),py),harmonicsSocketMatte(float(dx),float(dy)))
            : image.getPixelAt(s.x+std::abs(dx),py);
        const auto mapped=mapHorizontalLever(float(dx),float(dy),
                  s.photographedTipX-float(s.x),s.photographedTipY-float(s.y),first);
        auto colour=socket;
        if(mapped.coverage>0.f) {
            const auto metal=samplePhoto(original,s.x+mapped.sourceX,s.y+mapped.sourceY);
            colour=socket.interpolatedWith(metal,mapped.coverage);
        }
        sprite.setPixelAt(x,y,colour);
    }
    return sprite;
}
using LargeSwitchSprites=std::array<std::array<juce::Image,2>,4>;
inline LargeSwitchSprites makeLargeSwitchSprites(const juce::Image& image,const juce::Image& original) {
    LargeSwitchSprites result;
    for(size_t i=0;i<result.size();++i) {
        result[i][0]=makeHorizontalSwitchSprite(image,original,switches[i],true);
        result[i][1]=makeHorizontalSwitchSprite(image,original,switches[i],false);
    }
    return result;
}
inline void drawKnob(juce::Graphics& g,const juce::Image& image,const Knob& k,float position) {
    if (!image.isValid()) return;
    const auto b=k.bounds();
    const float cx=float(k.x-b.getX()),cy=float(k.y-b.getY());
    const float angle=(position-.5f)*2.f*k.sweep*juce::MathConstants<float>::pi/180.f;
    // The original dial surrounds and engraved scale are stationary. Only
    // the photographed knob body (with its actual index line) rotates.
    const auto r=float(k.r);
    juce::Graphics::ScopedSaveState save(g);
    juce::Path mask;mask.addEllipse(cx-r,cy-r,2*r,2*r);
    g.reduceClipRegion(mask);
    g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
    if (std::abs(angle)<.00001f)
        g.drawImageAt(image,-b.getX(),-b.getY());
    else {
        // Crop the source to the knob, so adjacent legends are never rotated.
        const auto src=juce::Rectangle<int>(k.x-k.r,k.y-k.r,k.r*2,k.r*2);
        auto sprite=image.getClippedImage(src);
        g.drawImageTransformed(sprite,juce::AffineTransform::translation(-r,-r)
            .rotated(angle).translated(cx,cy));
    }
}
inline void drawLamp(juce::Graphics& g,const juce::Image& image,const Switch& s,bool active) {
    if (s.lampX==0) return;
    const auto b=s.bounds();
    const int r=10;
    const juce::Rectangle<int> dst(s.lampX-b.getX()-r,s.lampY-b.getY()-r,2*r+1,2*r+1);
    // Reuse the exact photographed green and dark pilot lenses, including
    // their brass rim. Copy a same-state lamp from its own original location.
    const int sx=active==s.referenceLamp?s.lampX:(active?513:297);
    const int sy=active==s.referenceLamp?s.lampY:443;
    if(juce::String(s.id)=="harmOn"&&!active) {
        juce::Graphics::ScopedSaveState save(g);
        juce::Path lens;lens.addEllipse(dst.toFloat().reduced(.6f));
        g.reduceClipRegion(lens);
        patch(g,image,{sx-r,sy-r,r*2+1,r*2+1},dst);
    } else patch(g,image,{sx-r,sy-r,r*2+1,r*2+1},dst);
}
inline void smallLever(juce::Graphics& g,float x,float y,float dx,float dy,float length=9.0f) {
    using namespace juce;
    const Point<float> base{x,y},tip{x+dx*length,y+dy*length};
    const Colour shadow(0xff211b16), brassDark(0xff6c5439), brassLight(0xffe6caaa);
    g.setColour(shadow.withAlpha(.9f));
    g.drawLine(Line<float>(base.translated(1,2),tip.translated(1,2)),7.0f);
    g.fillEllipse(tip.x-2.7f,tip.y-1.6f,7,7);
    g.setGradientFill(ColourGradient(brassLight,tip.x-3,tip.y-4,brassDark,tip.x+3,tip.y+4,false));
    g.drawLine(Line<float>(base,tip),4.8f);g.fillEllipse(tip.x-3.2f,tip.y-3.2f,6.4f,6.4f);
    g.setColour(Colour(0xfffbdfbc).withAlpha(.9f));
    g.drawLine(Line<float>(base.translated(-1,-1),tip.translated(-1,-1)),1.0f);
    g.fillEllipse(tip.x-2.4f,tip.y-2.4f,2.4f,2.4f);
}
inline void drawSwitch(juce::Graphics& g,const juce::Image& image,const LargeSwitchSprites& largeSprites,
                       const Switch& s,bool value,bool eqEnabled) {
    const auto b=s.bounds();
    const auto state=ember::panelSwitch(s.id,value,eqEnabled);
    g.drawImageAt(image,-b.getX(),-b.getY());
    const float x=float(s.x-b.getX()),y=float(s.y-b.getY());
    if (s.large) {
        // A fixed socket, with the cap exactly on its horizontal centreline.
        // Sprites are prepared once (actual photograph, no mirrored diagonal
        // or per-paint transforms) and selected from the attached parameter.
        for(size_t i=0;i<largeSprites.size();++i)if(juce::String(s.id)==switches[i].id) {
            const auto& sprite=largeSprites[i][state.firstSelected?0:1];
            const auto area=largeSpriteBounds(s).translated(-b.getX(),-b.getY());
            if(sprite.isValid())g.drawImageAt(sprite,area.getX(),area.getY());
            break;
        }
    } else if (state.axis==ember::SwitchAxis::vertical) {
        // These are actual two-position miniature levers; no push switches
        // disguised as toggles. The fixture/engraving remain the exact asset.
        smallLever(g,x,y,0,state.firstSelected?-1.f:1.f,8.5f);
    } else if (state.axis==ember::SwitchAxis::horizontal) {
        smallLever(g,x,y,state.firstSelected?-1.f:1.f,0,8.5f);
    } else {
        // Original rectangular AGC push switch; a recessed lip in the down
        // position, and a distinct LED. No invented round push button.
        if (value) {
            g.setColour(juce::Colour(0xff2e2119).withAlpha(.24f));
            g.drawRoundedRectangle(x-12,y-12,24,24,2.3f,1.7f);
        }
    }
    if(state.hasLamp)drawLamp(g,image,s,state.lampOn);
}
inline void drawSelector(juce::Graphics& g,const juce::Image& image,int mode) {
    const auto b=meterSelectorBounds();
    g.drawImageAt(image,-b.getX(),-b.getY());
    // Engraved order GR | IN | OUT, while parameter values remain OUT=0,
    // IN=1, GR=2 for backwards-compatible DAW sessions and automation.
    const float x=1387.f-b.getX(),y=192.f-b.getY();
    const float dx=mode==0?1.f:mode==2?-1.f:0.f;
    smallLever(g,x,y,dx,mode==1?-1.f:0.f,8.f);
}
inline void drawMasterLegend(juce::Graphics& g,const juce::Image& image) {
    using namespace juce;
    // Replace the single label in the concept with actual IN/BYPASS legends
    // either side of the lever; keep the surrounding photographic plate.
    patch(g,image,{1438,396,83,19},masterLegendBounds());
    g.setFont(Font(FontOptions("Arial",12.f,Font::plain).withHorizontalScale(.83f)));
    g.setColour(Colour(0xfff0e9db));
    g.drawText("IN",Rectangle<int>(1445,410,28,18),Justification::centred,false);
    g.drawText("BYPASS",Rectangle<int>(1475,410,47,18),Justification::centred,false);
}
inline juce::Image clearNeedle(const juce::Image& original) {
    // At runtime derive a clean meter face from the reference, removing only
    // the baked needle. No other artwork is regenerated. The two sides of the
    // narrow line supply the local illuminated face, preserving its gradient.
    auto img=original.createCopy();
    if (!img.isValid()) return img;
    for(int y=95;y<=144;++y) {
        const int centre=juce::roundToInt(1357.f+(y-95)*.47f);
        const auto a=original.getPixelAt(centre-5,y),c=original.getPixelAt(centre+5,y);
        for(int x=centre-3;x<=centre+3;++x)
            img.setPixelAt(x,y,a.interpolatedWith(c,float(x-centre+5)/10.f));
    }
    return img;
}
inline juce::Point<float> meterTip(float value) {
    constexpr float values[]{-20,-10,-7,-5,-3,-1,0,1,2,3};
    constexpr float xx[]{1314,1334,1349,1366,1382,1398,1415,1430,1445,1458};
    constexpr float yy[]{111,103,97,93,91,90,92,95,101,110};
    value=juce::jlimit(-20.f,3.f,value);
    for(int i=1;i<10;++i)if(value<=values[i]){
        float f=(value-values[i-1])/(values[i]-values[i-1]);
        return {xx[i-1]+f*(xx[i]-xx[i-1]),yy[i-1]+f*(yy[i]-yy[i-1])};
    }
    return {xx[9],yy[9]};
}
inline void drawMeter(juce::Graphics& g,const juce::Image& clean,float vu,float gainReduction,int mode) {
    using namespace juce;
    patch(g,clean,movingMeterBounds(),movingMeterBounds());
    auto tip=meterTip(vu);
    if(mode==2) {
        // GR is not VU: reveal a calibrated 30..0 dB scale only in GR mode.
        const Rectangle<float> face(1302,73,170,64);
        g.setGradientFill(ColourGradient(Colour(0xff8fc157),1387,73,Colour(0xffc7ff9a),1387,137,false));
        g.fillRoundedRectangle(face,8.f);
        g.setColour(Colour(0xff243518));g.setFont(Font(FontOptions("Arial",10.f,Font::bold)));
        Path arc;arc.startNewSubPath(meterTip(-20));
        for(int i=1;i<=60;++i)arc.lineTo(meterTip(-20.f+23.f*i/60.f));
        g.strokePath(arc,PathStrokeType(1.2f));
        for(int i=0;i<=6;++i) {
            const auto p=meterTip(-20.f+23.f*i/6.f);
            g.drawLine(p.x,p.y,p.x,p.y-4,1.2f);
            g.drawText(juce::String(30-5*i),Rectangle<float>(p.x-10,p.y-16,20,11),Justification::centred,false);
        }
        g.drawText("GR",Rectangle<float>(1365,108,45,19),Justification::centred,false);
        tip=meterTip(3.f-23.f*juce::jlimit(0.f,30.f,gainReduction)/30.f);
    }
    // Real processor-provided VU/GR value; no needle baked into the final
    // snapshot. The lower mechanical hub remains the original image.
    const Point<float> pivot{1384.f,146.f};
    g.setColour(Colour(0xff24331a));g.drawLine(Line<float>(pivot,tip),1.25f);
}
inline bool isDynamic(int x,int y) {
    const juce::Point<int> p{x,y};
    if(movingMeterBounds().expanded(3).contains(p)||meterSelectorBounds().contains(p)||
       masterLegendBounds().contains(p))return true;
    for(const auto& k:knobs)if(k.bounds().contains(p))return true;
    for(const auto& s:switches)if(s.bounds().contains(p))return true;
    return false;
}
}
