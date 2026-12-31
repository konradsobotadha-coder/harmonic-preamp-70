// SPDX-License-Identifier: AGPL-3.0-or-later
#include "PluginEditor.h"
#include "SasLogo.h"
#include "GainStep.h"
using namespace juce;
namespace {
constexpr int W=1820,H=720;
const Colour contour(0xff050b13), whiteInk(0xfff9edd2), gold(0xffffb938);
void drawText(Graphics& g,const String& s,Rectangle<float> r,float size,Colour c,int flags=Justification::centredLeft,bool bold=false) {
    g.setColour(c); g.setFont(Font(FontOptions("Arial",size,bold?Font::bold:Font::plain).withHorizontalScale(.92f)));
    g.drawText(s,r,Justification(flags),true);
}
Point<float> dialPoint(float cx,float cy,float r,float a) { return {cx+r*std::sin(a),cy-r*std::cos(a)}; }
Path scallops(float cx,float cy,float r,int lobes,float rotation,float depth) {
    Path p;
    constexpr int steps=144;
    for(int i=0;i<steps;++i) {
        const float a=2.f*MathConstants<float>::pi*i/steps;
        const float rr=r*(1.f-depth*(0.5f+0.5f*std::cos(lobes*(a-rotation))));
        auto v=dialPoint(cx,cy,rr,a);
        if(i==0) p.startNewSubPath(v);else p.lineTo(v);
    }
    p.closeSubPath();return p;
}
// An original generic pointer-shaped control, shared geometry for both rendering modes.
Path wing(float cx,float cy,float r,float a) {
    const std::array<Point<float>,12> v{{{-.15f,-1.02f},{.15f,-1.02f},{.27f,-.58f},
        {.55f,-.37f},{.63f,.08f},{.51f,.48f},{.25f,.66f},{-.25f,.66f},{-.51f,.48f},
        {-.63f,.08f},{-.55f,-.37f},{-.27f,-.58f}}};
    Path p;
    for(size_t i=0;i<v.size();++i) {
        float x=r*(v[i].x*std::cos(a)-v[i].y*std::sin(a))+cx;
        float y=r*(v[i].x*std::sin(a)+v[i].y*std::cos(a))+cy;
        if(i==0)p.startNewSubPath(x,y);else p.lineTo(x,y);
    }
    p.closeSubPath();return p.createPathWithRoundedCorners(r*.08f);
}
void translatedFill(Graphics& g,const Path& p,Colour c,float x,float y) {
    g.setColour(c);g.fillPath(p,AffineTransform::translation(x,y));
}
void steelCap(Graphics& g,float x,float y,float r,bool cel,float rotation) {
    auto cap=Rectangle<float>(x-r,y-r,2*r,2*r);
    g.setColour(contour);g.fillEllipse(cap.expanded(1.6f));
    if(cel) {
        g.setColour(Colour(0xffa7bccb));g.fillEllipse(cap);
        const std::array<Colour,4> shades{Colour(0xffe7eff3),Colour(0xff688394),Colour(0xffd0dce5),Colour(0xff91a9b8)};
        for(int i=0;i<4;++i) {
            Path sector;
            sector.addPieSegment(cap,rotation+i*MathConstants<float>::halfPi,rotation+(i+1)*MathConstants<float>::halfPi,0);
            g.setColour(shades[i]);g.fillPath(sector);
        }
        g.setColour(contour);g.drawEllipse(cap,1.3f);
    } else {
        g.setGradientFill(ColourGradient(Colour(0xfff4f9fa),x-r,y-r,Colour(0xff728590),x+r,y+r,false));
        g.fillEllipse(cap);
        for(int i=0;i<12;++i) {
            const float a=rotation+i*MathConstants<float>::pi/6.f;
            const float alpha=.05f+.17f*std::abs(std::cos(2*a));
            Path sector;sector.addPieSegment(cap,a,a+MathConstants<float>::pi/6.f,0);
            g.setColour((i%3==0?Colours::black:Colours::white).withAlpha(alpha));g.fillPath(sector);
        }
        g.setColour(Colours::white.withAlpha(.65f));g.drawEllipse(cap.reduced(.7f),1);
        g.setColour(Colour(0xff283a46));g.drawEllipse(cap,1);
    }
}
void screw(Graphics& g,float cx,float cy,float r,bool cel) {
    auto b=Rectangle<float>(cx-r,cy-r,r*2,r*2);
    g.setColour(contour);g.fillEllipse(b.expanded(1.5f));
    if(cel) {g.setColour(Colour(0xffb3c5d1));g.fillEllipse(b);}
    else {g.setGradientFill(ColourGradient(Colour(0xffc7d5de),cx-r,cy-r,Colour(0xff354b5b),cx+r,cy+r,false));g.fillEllipse(b);}
    g.setColour(contour);g.drawLine(cx-r*.65f,cy+r*.32f,cx+r*.65f,cy-r*.32f,2);
}
float vuAngle(float v) {
    // Compressed scale near the bottom, expanded near nominal level.
    constexpr std::array<float,9> val{{-20,-10,-7,-5,-3,-1,0,3,5}};
    constexpr std::array<float,9> angle{{-1.05f,-.76f,-.58f,-.40f,-.22f,-.06f,.04f,.59f,1.05f}};
    v=ember::clamp(v,-20,5);
    for(size_t i=1;i<val.size();++i)
        if(v<=val[i])return angle[i-1]+(angle[i]-angle[i-1])*(v-val[i-1])/(val[i]-val[i-1]);
    return angle.back();
}
}
Colour EmberEditor::PanelLook::ink() const { return whiteInk; }
Colour EmberEditor::PanelLook::panel() const { return cel?Colour(0xff0a2949):Colour(0xff19354b); }
Colour EmberEditor::PanelLook::paper() const { return cel?Colour(0xff12253a):Colour(0xff101f30); }
Colour EmberEditor::PanelLook::accent() const { return cel?Colour(0xffb74546):Colour(0xff8e293a); }
void EmberEditor::PanelLook::applyColours() {
    setColour(Slider::textBoxTextColourId,whiteInk);
    setColour(Slider::textBoxBackgroundColourId,Colours::transparentBlack);
    setColour(Slider::textBoxOutlineColourId,Colours::transparentBlack);
    setColour(Slider::textBoxHighlightColourId,accent());
    setColour(Label::textColourId,whiteInk);
    setColour(ComboBox::backgroundColourId,paper());
    setColour(ComboBox::textColourId,whiteInk);
    setColour(ComboBox::outlineColourId,Colour(0xff7c92a5));
    setColour(ComboBox::arrowColourId,whiteInk);
    setColour(PopupMenu::backgroundColourId,panel());setColour(PopupMenu::textColourId,whiteInk);
    setColour(PopupMenu::highlightedBackgroundColourId,accent());setColour(PopupMenu::highlightedTextColourId,whiteInk);
}
void EmberEditor::PanelLook::drawRotarySlider(Graphics& g,int x,int y,int w,int h,float pos,float start,float end,Slider& slider) {
    const float r=std::min(w,h)*.318f,cx=x+w*.5f,cy=y+h*.52f;
    const auto angle=start+(end-start)*pos;
    const auto name=slider.getName();
    const bool pre=name=="input"||name=="drive";
    const bool pointer=name=="preTrim"||name=="makeup"||name=="output"||name=="lg"||name=="lmg"||name=="hmg"||name=="hg";
    const bool signedDb=name=="input"||name=="output"||name=="preTrim"||name=="makeup"||
        name=="lg"||name=="lmg"||name=="hmg"||name=="hg";
    auto scaleText=[signedDb](double v) { return std::abs(v)>=1000.0?String(v*.001, v==std::round(v/1000.0)*1000.0?0:1)+"k":(signedDb&&v>0?String("+")+String(roundToInt(v)):String(roundToInt(v))); };
    // Scale marks are derived from the same normalisable range as the attached parameter.
    // A frequency with a skewed range therefore uses the correct real centre value.
    for(int i=0;i<=8;++i) {
        const float a=start+(end-start)*i/8.f;
        const float length=i%4==0?6.f:3.f;
        auto p1=dialPoint(cx,cy,r+5,a),p2=dialPoint(cx,cy,r+5+length,a);
        g.setColour(contour);g.drawLine(Line<float>(p1,p2),cel?3.5f:2.f);
        g.setColour(whiteInk);g.drawLine(Line<float>(p1,p2),i%4==0?1.8f:1.f);
        if(i%4==0 && !(signedDb && i==4 && slider.proportionOfLengthToValue(.5)!=0.)) {
            auto q=dialPoint(cx,cy,r+15.f,a);
            auto v=slider.proportionOfLengthToValue(double(i)/8.0);
            drawText(g,scaleText(v),{q.x-18,q.y-7,36,14},10.5f,whiteInk,Justification::centred,true);
        }
    }
    if(signedDb && slider.proportionOfLengthToValue(.5)!=0.) {
        const float a=start+(end-start)*float(slider.valueToProportionOfLength(0.));
        const auto p1=dialPoint(cx,cy,r+5,a),p2=dialPoint(cx,cy,r+11,a),q=dialPoint(cx,cy,r+15,a);
        g.setColour(whiteInk);g.drawLine(Line<float>(p1,p2),1.8f);
        drawText(g,"0",{q.x-18,q.y-7,36,14},10.5f,whiteInk,Justification::centred,true);
    }
    // Orthographic construction: cap, skirt, pointer and centre shaft are concentric.
    const auto skirt=Rectangle<float>(cx-r,cy-r,2*r,2*r);
    if(cel) {
        g.setColour(Colour(0xff020912));g.fillEllipse(skirt.translated(r*.26f,r*.35f));
        g.setColour(Colour(0xff10151c));g.fillEllipse(skirt);
        g.setColour(contour);g.drawEllipse(skirt,4.f);
        g.setColour(Colour(0xff59616a));Path a; a.addCentredArc(cx,cy,r*.91f,r*.91f,0,-1.7f,.55f,true);g.strokePath(a,PathStrokeType(2.4f));
    } else {
        for(int i=0;i<5;++i){g.setColour(Colours::black.withAlpha(.1f));g.fillEllipse(skirt.expanded(i*.9f).translated(2+i*.45f,4+i*.5f));}
        g.setGradientFill(ColourGradient(Colour(0xff68737c),cx-r,cy-r,Colour(0xff080d15),cx+r,cy+r,false));g.fillEllipse(skirt);
        g.setColour(contour);g.drawEllipse(skirt,1.8f);
    }
    Path top=pointer?wing(cx,cy,r*.94f,angle):scallops(cx,cy,r*.91f,pre?10:9,angle,pre?.12f:.14f);
    const Colour baseColour=pre?Colour(0xff922b32):Colour(0xff15191e);
    if(cel) {
        translatedFill(g,top,Colour(0xff02070d),1.2f,3.8f);
        g.setColour(pre?Colour(0xffb33b3d):Colour(0xff252b31));g.fillPath(top);
        {
            Graphics::ScopedSaveState clipped(g);g.reduceClipRegion(top);
            Path light;light.startNewSubPath(cx-r*1.3f,cy-r);light.lineTo(cx+r*.7f,cy-r);light.lineTo(cx-r*.32f,cy+r*.2f);light.lineTo(cx-r*1.3f,cy+r*.2f);light.closeSubPath();
            g.setColour(pre?Colour(0xffe47a67):Colour(0xff59626b));g.fillPath(light);
            g.setColour(pre?Colour(0xff742128):Colour(0xff0d1117));g.fillRect(Rectangle<float>(cx-r,cy+r*.30f,2*r,r*.8f));
        }
        g.setColour(contour);g.strokePath(top,PathStrokeType(3.2f));
    } else {
        translatedFill(g,top,Colour(0xff060b12),0,3.f);
        g.setGradientFill(ColourGradient(baseColour.brighter(.85f),cx-r,cy-r,baseColour.darker(.65f),cx+r,cy+r,false));g.fillPath(top);
        g.setColour(contour);g.strokePath(top,PathStrokeType(1.7f));
    }
    if(pre) {
        auto inner=Rectangle<float>(cx-r*.57f,cy-r*.57f,r*1.14f,r*1.14f);
        if(cel){g.setColour(Colour(0xff691b21));g.fillEllipse(inner);g.setColour(Colour(0xffdc6557));g.drawEllipse(inner.reduced(1.5f),2);g.setColour(contour);g.drawEllipse(inner,2.4f);}
        else{g.setGradientFill(ColourGradient(Colour(0xff5d1720),inner.getX(),inner.getY(),Colour(0xffad4148),inner.getRight(),inner.getBottom(),false));g.fillEllipse(inner);g.setColour(Colour(0xff531e23));g.drawEllipse(inner,1.5f);}
        g.setColour(whiteInk);g.drawLine(Line<float>(dialPoint(cx,cy,r*.59f,angle),dialPoint(cx,cy,r*.88f,angle)),cel?3.7f:2.7f);
    } else {
        steelCap(g,cx,cy,r*(pointer?.34f:.55f),cel,0.f);
        g.setColour(whiteInk);
        if(pointer)g.drawLine(Line<float>(dialPoint(cx,cy,r*.44f,angle),dialPoint(cx,cy,r*.89f,angle)),cel?3.5f:2.5f);
        else{auto dot=dialPoint(cx,cy,r*.75f,angle);g.fillEllipse(dot.x-2.8f,dot.y-2.8f,5.6f,5.6f);}
    }
    if(slider.isMouseOverOrDragging()){g.setColour(whiteInk.withAlpha(.65f));g.drawEllipse(skirt.expanded(1),1.4f);}
}
void EmberEditor::PanelLook::drawLinearSlider(Graphics& g,int x,int y,int w,int h,float pos,float minPos,float maxPos,const Slider::SliderStyle style,Slider& slider) {
    if(slider.getName()!="meterMode") {LookAndFeel_V4::drawLinearSlider(g,x,y,w,h,pos,minPos,maxPos,style,slider);return;}
    auto body=Rectangle<float>(float(x+4),float(y+17),float(w-8),float(h-19));
    g.setColour(contour);g.fillRoundedRectangle(body,5);
    g.setColour(Colour(0xff3f4750));g.drawRoundedRectangle(body.reduced(2),3,1.3f);
    const char* labels[]{"OUT","IN","GR"};
    const float left=float(x+10),right=float(x+w-10),cy=body.getCentreY();
    for(int i=0;i<3;++i) {
        const float q=left+(right-left)*i/2.f;
        drawText(g,labels[i],{q-19,float(y),38,15},11.f,whiteInk,Justification::centred,true);
        g.setColour(Colour(0xff7c858b));g.fillEllipse(q-3,cy-3,6,6);
    }
    const float knob=left+(right-left)*float(slider.getValue())/2.f;
    auto handle=Rectangle<float>(knob-10,cy-9,20,18);
    g.setColour(contour);g.fillRoundedRectangle(handle.expanded(2).translated(2,2),3);
    g.setColour(Colour(0xffd8c6a9));g.fillRoundedRectangle(handle,3);
    g.setColour(Colour(0xff6d6258));g.fillRect(handle.withTrimmedTop(11).reduced(2,0));
    g.setColour(contour);g.drawRoundedRectangle(handle,3,cel?2.5f:1.2f);
}
void EmberEditor::PanelLook::drawToggleButton(Graphics& g,ToggleButton& b,bool hover,bool) {
    const auto bounds=b.getLocalBounds().toFloat();const bool active=b.getToggleState();
    const bool limit=b.getName()=="limit",master=b.getName()=="bypass";
    if(b.getName()=="agc") {
        const float cx=bounds.getCentreX(),cy=bounds.getCentreY()+3.f;
        auto btn=Rectangle<float>(cx-18,cy-18,36,36);
        g.setColour(contour);g.fillEllipse(btn.expanded(3).translated(4,5));
        g.setColour(Colour(0xffb39467));g.fillEllipse(btn.expanded(2));
        g.setColour(contour);g.drawEllipse(btn.expanded(2),3);
        g.setColour(active?Colour(0xfffca51b):Colour(0xff303840));g.fillEllipse(btn.reduced(5));
        g.setColour(active?Colour(0xffffe0a1):Colour(0xff68737c));g.fillEllipse(btn.reduced(10).translated(-2,-2));
        g.setColour(contour);g.drawEllipse(btn.reduced(5),2);
        // Separate pilot lamp indicates the parameter state, not the amount of gain correction.
        const auto lamp=Rectangle<float>(cx+30.f,cy-7.f,14.f,14.f);
        g.setColour(contour);g.fillEllipse(lamp.expanded(3.f).translated(1.f,2.f));
        g.setColour(Colour(0xff9a895f));g.fillEllipse(lamp.expanded(1.7f));
        g.setColour(contour);g.drawEllipse(lamp.expanded(1.7f),1.6f);
        g.setColour(active?Colour(0xff48d36b):Colour(0xff303c37));g.fillEllipse(lamp);
        g.setColour(active?Colour(0xffddffc7):Colour(0xff5d685f));
        g.fillEllipse(lamp.reduced(4.f).translated(-1.f,-1.f));
        g.setColour(contour);g.drawEllipse(lamp,1.3f);
        drawText(g,"AGC",bounds.withHeight(18),13,whiteInk,Justification::centred,true);
        drawText(g,active?"ON":"OFF",{cx-25,cy+21,50,13},10.5f,whiteInk,Justification::centred,true);
        if(hover){g.setColour(whiteInk);g.drawEllipse(btn.expanded(3),1.2f);}
        return;
    }
    const bool up=limit?!active:active;
    const float cx=bounds.getCentreX(),cy=bounds.getCentreY()+(limit?0.f:12.f),r=15.f;
    const auto flange=Rectangle<float>(cx-r,cy-r,r*2,r*2);
    if(!limit) {
        const float ly=cy-35;auto lamp=Rectangle<float>(cx-7.5f,ly-7.5f,15,15);
        g.setColour(contour);g.fillEllipse(lamp.expanded(3));
        g.setColour(active?Colour(0xffff8d09):Colour(0xff424751));g.fillEllipse(lamp);
        g.setColour(active?Colour(0xffffde6d):Colour(0xff89929b));g.fillEllipse(lamp.reduced(4).translated(-1,-1));
    }
    g.setColour(contour);g.fillEllipse(flange.translated(5,7).expanded(2));
    g.setColour(Colour(0xffb28c55));g.fillEllipse(flange.expanded(1));g.setColour(contour);g.drawEllipse(flange.expanded(1),3);
    g.setColour(Colour(0xffe8c690));g.fillEllipse(flange.reduced(3));g.setColour(contour);g.drawEllipse(flange.reduced(3),2);
    g.setColour(Colour(0xff20242c));g.fillEllipse(flange.reduced(7));
    const float ty=cy+(up?-15.f:15.f);
    g.setColour(contour);g.drawLine(cx,cy,cx,ty,13);g.fillEllipse(cx-7,ty-7,14,14);
    g.setColour(Colour(0xffb6a48a));g.drawLine(cx,cy,cx,ty,8);
    g.setColour(Colour(0xfff4e3bf));g.fillEllipse(cx-5,ty-5,10,10);
    if(master)drawText(g,"BYPASS",bounds.withY(0).withHeight(14),11.f,whiteInk,Justification::centred,true);
    drawText(g,limit?"COMP":"ON",{cx-30,cy-26.f,60,12},10.2f,whiteInk,Justification::centred,true);
    drawText(g,limit?"LIMIT":"OFF",{cx-30,cy+18.f,60,12},10.2f,whiteInk,Justification::centred,true);
    if(hover){g.setColour(whiteInk.withAlpha(.55f));g.drawEllipse(flange.expanded(3),1.3f);}
}
double EmberEditor::HardwareSlider::snapValue(double attempted,DragMode mode) {
    if(isGain() && mode!=notDragging)
        return ember::gainDetent(origin,attempted,step,getMinimum(),getMaximum());
    // Direct numeric entry and host automation retain their original resolution.
    return Slider::snapValue(attempted,mode);
}
void EmberEditor::HardwareSlider::mouseDown(const MouseEvent& e) {
    origin=getValue();
    Slider::mouseDown(e);
}
void EmberEditor::HardwareSlider::nudge(int direction) {
    const auto next=ember::gainIncrement(getValue(),direction,step,getMinimum(),getMaximum());
    if(next!=getValue()) {
        Slider::ScopedDragNotification gesture(*this);
        setValue(next,sendNotificationSync);
    }
}
void EmberEditor::HardwareSlider::mouseWheelMove(const MouseEvent& e,const MouseWheelDetails& wheel) {
    if(!isGain() || !isEnabled() || !isScrollWheelEnabled()) {
        Slider::mouseWheelMove(e,wheel);return;
    }
    // Match the native JUCE direction, ignore duplicate/inertial events,
    // and accumulate small trackpad events rather than stepping on every pixel.
    if(e.mods.isAnyMouseButtonDown() || wheel.isInertial || e.eventTime==lastWheelTime)return;
    const auto elapsed=e.eventTime.toMilliseconds()-lastWheelTime.toMilliseconds();
    lastWheelTime=e.eventTime;
    const auto raw=std::abs(wheel.deltaX)>std::abs(wheel.deltaY)?-wheel.deltaX:wheel.deltaY;
    const auto delta=raw*(wheel.isReversed?-1.f:1.f);
    if(delta==0.f)return;
    if(!wheel.isSmooth){nudge(delta>0.f?1:-1);return;}
    if(elapsed>300 || wheelAmount*delta<0.f)wheelAmount=0.f;
    wheelAmount+=delta;
    if(std::abs(wheelAmount)>=.15f){nudge(wheelAmount>0.f?1:-1);wheelAmount=0.f;}
}
bool EmberEditor::HardwareSlider::keyPressed(const KeyPress& key) {
    if(isGain() && isEnabled()) {
        const auto code=key.getKeyCode();
        if(code==KeyPress::upKey || code==KeyPress::rightKey){nudge(1);return true;}
        if(code==KeyPress::downKey || code==KeyPress::leftKey){nudge(-1);return true;}
    }
    return Slider::keyPressed(key);
}
EmberEditor::EmberEditor(EmberProcessor& p):AudioProcessorEditor(&p),processor(p) {
    setLookAndFeel(&look); addAndMakeVisible(controls);
    addKnob("input","INPUT GAIN"," dB",{74,125,142,145});
    addKnob("drive","DRIVE"," %",{74,277,142,145});
    addKnob("preTrim","TRIM"," dB",{88,430,114,128});
    const char* freq[]{"lf","lmf","hmf","hf"},*gain[]{"lg","lmg","hmg","hg"};
    for(int i=0;i<4;++i) {
        addKnob(freq[i],"FREQ"," Hz",{291+158*i,163,126,140});
        addKnob(gain[i],"GAIN"," dB",{291+158*i,306,126,147});
    }
    addKnob("hpFreq","HPF / CUTOFF"," Hz",{286,491,136,135});
    addKnob("lpFreq","LPF / CUTOFF"," Hz",{766,491,136,135});
    addSwitch("hpOn","HPF",{429,534,68,85});
    addSwitch("lpOn","LPF",{690,534,68,85});
    addKnob("reduction","REDUCTION"," %",{985,125,126,145});
    addKnob("makeup","MAKEUP"," dB",{985,278,126,145});
    addKnob("sc","SC FILTER"," Hz",{941,433,115,128});
    addSwitch("limit","COMP / LIMIT",{1080,448,67,86});
    addKnob("even","EVEN / H2"," %",{1218,125,126,145});
    addKnob("odd","ODD / H3"," %",{1218,278,126,145});
    addKnob("harmonic","BLEND"," %",{1218,431,126,128});
    addKnob("mix","WET MIX"," %",{1632,397,136,135});
    addKnob("output","OUTPUT"," dB",{1417,384,190,148});
    addSwitch("preOn","PREAMP",{111,563,68,85});
    addSwitch("eqOn","EQ",{559,534,68,85});
    addSwitch("compOn","OPTO",{1013,563,68,85});
    addSwitch("harmOn","HARM",{1247,563,68,85});
    addSwitch("bypass","BYPASS",{1640,557,76,94});
    addSwitch("agc","AGC",{1480,553,110,75});
    theme.addItem("Hardware",1);theme.addItem("Cel Shading",2);
    controls.addAndMakeVisible(theme);theme.setBounds(1622,22,146,30);
    themeAttachment=std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment>(p.state,"theme",theme);
    theme.onChange=[this]{updateTheme();};
    for(size_t i=0;i<ember::gainStepsDb.size();++i)
        gainStep.addItem(String(int(ember::gainStepsDb[i]))+" dB",int(i)+1);
    controls.addAndMakeVisible(gainStep);gainStep.setBounds(154,22,94,30);
    gainStep.setTooltip("Symmetric detent step for Input Gain and Output");
    gainStepAttachment=std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment>(p.state,"gainStep",gainStep);
    gainStep.onChange=[this]{updateGainStep();};
    updateGainStep();
    meterMode.setName("meterMode");meterMode.setSliderStyle(Slider::LinearHorizontal);
    meterMode.setTextBoxStyle(Slider::NoTextBox,false,0,0);
    meterMode.setSliderSnapsToMousePosition(true);
    meterMode.setTooltip("Select moving-coil meter source: OUT, IN or GR");
    controls.addAndMakeVisible(meterMode);meterMode.setBounds(1498,342,198,39);
    meterAttachment=std::make_unique<AudioProcessorValueTreeState::SliderAttachment>(p.state,"meterMode",meterMode);
    if(auto xml=parseXML(sasLogoSvg)) logo=Drawable::createFromSVG(*xml);
    updateTheme();setResizable(true,true);setResizeLimits(1138,450,2275,900);
    if(auto* c=getConstrainer())c->setFixedAspectRatio(double(W)/H);
    setSize(W,H);startTimerHz(30);
}
EmberEditor::~EmberEditor() {stopTimer();theme.onChange=nullptr;gainStep.onChange=nullptr;setLookAndFeel(nullptr);}
void EmberEditor::addKnob(const char* id,const char* caption,const char* suffix,Rectangle<int> r) {
    auto k=std::make_unique<Knob>();
    k->slider.setName(id);k->slider.setWantsKeyboardFocus(true);k->slider.setSliderStyle(Slider::RotaryHorizontalVerticalDrag);
    k->slider.setRotaryParameters(1.25f*MathConstants<float>::pi,2.75f*MathConstants<float>::pi,true);
    k->slider.setTextBoxStyle(Slider::TextBoxBelow,false,r.getWidth()-14,19);
    k->slider.setTextValueSuffix(suffix);
    k->slider.setTooltip(String(caption)+" — drag or type a value");
    if(auto* param=processor.state.getParameter(id))k->slider.setDoubleClickReturnValue(true,param->convertFrom0to1(param->getDefaultValue()));
    k->label.setText(caption,dontSendNotification);k->label.setJustificationType(Justification::centred);
    k->label.setFont(Font(FontOptions("Arial",13.f,Font::bold).withHorizontalScale(.92f)));k->label.setBounds(r.removeFromTop(20));
    k->slider.setBounds(r);controls.addAndMakeVisible(k->label);controls.addAndMakeVisible(k->slider);
    k->attachment=std::make_unique<AudioProcessorValueTreeState::SliderAttachment>(processor.state,id,k->slider);
    knobs.push_back(std::move(k));
}
void EmberEditor::addSwitch(const char* id,const char* caption,Rectangle<int> r) {
    auto s=std::make_unique<Switch>();
    s->button.setName(id);s->button.setButtonText(caption);s->button.setTooltip(processor.state.getParameter(id)->getName(64));
    s->button.setBounds(r);controls.addAndMakeVisible(s->button);
    s->attachment=std::make_unique<AudioProcessorValueTreeState::ButtonAttachment>(processor.state,id,s->button);
    switches.push_back(std::move(s));
}
void EmberEditor::updateTheme() {
    look.cel=processor.state.getRawParameterValue("theme")->load()>0.5f;lastCel=look.cel;look.applyColours();
    for(auto& k:knobs) {
        k->label.setColour(Label::textColourId,whiteInk);
        k->slider.setColour(Slider::textBoxTextColourId,whiteInk);
        k->slider.setColour(Slider::textBoxBackgroundColourId,Colours::transparentBlack);
        k->slider.setColour(Slider::textBoxOutlineColourId,Colours::transparentBlack);k->slider.repaint();
    }
    for(auto* combo:{&theme,&gainStep}) {combo->setColour(ComboBox::backgroundColourId,look.paper());combo->setColour(ComboBox::textColourId,whiteInk);
        combo->setColour(ComboBox::outlineColourId,Colour(0xff7c92a5));combo->setColour(ComboBox::arrowColourId,whiteInk);}
    meterMode.repaint();
    for(auto& s:switches)s->button.repaint();
    staticPanel=Image();repaint();
}
void EmberEditor::updateGainStep() {
    const double db=ember::gainStepDb(int(processor.state.getRawParameterValue("gainStep")->load()));
    for(auto& k:knobs)k->slider.setGainStep(db);
}
void EmberEditor::resized() {
    staticPanel=Image();
    controls.setTransform(AffineTransform());controls.setBounds(0,0,W,H);
    controls.setTransform(AffineTransform::scale(float(getWidth())/W,float(getHeight())/H));
}
void EmberEditor::panel(Graphics& g,Rectangle<float> r,const String& title,const String&) {
    g.setColour(contour);g.fillRoundedRectangle(r.expanded(2),10);
    if(look.cel) {g.setColour(Colour(0xff0a2747));g.fillRoundedRectangle(r,8);g.setColour(Colour(0xff263f58));g.drawRoundedRectangle(r.reduced(3),6,1.5f);}
    else {g.setGradientFill(ColourGradient(Colour(0xff24435b),r.getX(),r.getY(),Colour(0xff10263b),r.getRight(),r.getBottom(),false));g.fillRoundedRectangle(r,8);g.setColour(Colour(0xff627a90));g.drawRoundedRectangle(r,8,1.2f);}
    g.setColour(contour);g.drawRoundedRectangle(r,8,look.cel?4.7f:2.f);
    drawText(g,title,r.withHeight(38).reduced(18,0),20,whiteInk,Justification::centred,true);
    g.setColour(whiteInk.withAlpha(.85f));g.drawHorizontalLine(int(r.getY()+40),r.getX()+18,r.getRight()-18);
    for(float x:{r.getX()+13,r.getRight()-13})for(float y:{r.getY()+13,r.getBottom()-13})screw(g,x,y,5.f,look.cel);
}
void EmberEditor::meter(Graphics& g,Rectangle<float> r,float level,const String& name) {
    drawText(g,name,r.removeFromTop(20),12,whiteInk,Justification::centredLeft,true);
    auto bar=r.removeFromTop(21).reduced(1);
    g.setColour(look.paper());g.fillRoundedRectangle(bar,2);
    for(int i=0;i<30;++i) {
        auto seg=bar.withX(bar.getX()+i*bar.getWidth()/30).withWidth(bar.getWidth()/30-2).reduced(0,2);
        float threshold=-60.f+(i+1)*2.f;
        g.setColour(level>=threshold?(i>27?Colour(0xffe44b49):i>22?gold:Colour(0xff77c19c)):Colour(0xff33485b));
        g.fillRect(seg);
    }
    const auto labels=r.removeFromTop(16);
    for(int i=0;i<4;++i) {
        float frac=i==0?0.f:i==1?.4f:i==2?.8f:1.f; auto label=String(i==0?-60:i==1?-36:i==2?-12:0);
        drawText(g,label,{labels.getX()+frac*(labels.getWidth()-28),labels.getY(),28,16},10.5f,whiteInk,i==3?Justification::centredRight:Justification::centredLeft);
    }
}
void EmberEditor::opticalMeter(Graphics& g,Rectangle<float> r) {
    // Generic round moving-coil meter with square mounting bezel; neither manufacturer's artwork nor scale copied.
    auto bezel=r.reduced(3);
    g.setColour(contour);g.fillRoundedRectangle(bezel.translated(3,4),10);
    if(look.cel){g.setColour(Colour(0xff1b2531));g.fillRoundedRectangle(bezel,10);}
    else {g.setGradientFill(ColourGradient(Colour(0xff4a5360),bezel.getX(),bezel.getY(),Colour(0xff080c13),bezel.getRight(),bezel.getBottom(),false));g.fillRoundedRectangle(bezel,10);}
    g.setColour(look.cel?contour:Colour(0xff718391));g.drawRoundedRectangle(bezel,10,look.cel?3.f:1.f);
    for(float x:{bezel.getX()+14,bezel.getRight()-14})for(float y:{bezel.getY()+14,bezel.getBottom()-14})screw(g,x,y,5.4f,look.cel);
    const float cx=bezel.getCentreX(),cy=bezel.getCentreY(),radius=std::min(bezel.getWidth(),bezel.getHeight())*.455f;
    auto face=Rectangle<float>(cx-radius,cy-radius,2*radius,2*radius);
    g.setColour(Colour(0xff070e16));g.fillEllipse(face.expanded(5));
    g.setColour(Colour(0xff6b7880));g.drawEllipse(face.expanded(2.6f),look.cel?2.6f:1.5f);
    if(look.cel) {g.setColour(Colour(0xffd98920));g.fillEllipse(face);g.setColour(Colour(0xffffca59));g.fillEllipse(face.reduced(7));g.setColour(Colour(0xffffe5a5));Path light;light.startNewSubPath(cx-radius*.7f,cy-radius*.3f);light.lineTo(cx-radius*.3f,cy-radius*.7f);light.lineTo(cx+radius*.55f,cy-radius*.2f);light.lineTo(cx-radius*.3f,cy+radius*.6f);light.closeSubPath();Graphics::ScopedSaveState ss(g);Path clip;clip.addEllipse(face.reduced(7));g.reduceClipRegion(clip);g.fillPath(light);}
    else {g.setGradientFill(ColourGradient(Colour(0xfff7e0a1),cx-radius*.45f,cy-radius*.8f,Colour(0xffc89d50),cx+radius*.8f,cy+radius*.90f,true));g.fillEllipse(face);}
    g.setColour(contour);g.drawEllipse(face,look.cel?2.8f:1.f);
    const float pivot=cy+radius*.53f,arcR=radius*.91f;
    const Colour tickColour(0xff25201a),red(0xffad282e);
    const bool grMode=meterSource==2;
    const std::array<float,11> vuValues{{-20,-10,-7,-5,-3,-2,-1,0,1,3,5}};
    const std::array<float,7> grValues{{30,25,20,15,10,5,0}};
    auto angleFor=[&](float v){return grMode?1.05f-2.1f*ember::clamp(v/30,0,1):vuAngle(v);};
    Path scale;scale.addCentredArc(cx,pivot,arcR,arcR,0,-1.05f,1.05f,true);
    g.setColour(tickColour);g.strokePath(scale,PathStrokeType(2.f));
    auto tick=[&](float v,bool label) {
        const float a=angleFor(v);
        const Colour c=!grMode&&v>=0?red:tickColour;
        g.setColour(c);g.drawLine(Line<float>(dialPoint(cx,pivot,arcR-3,a),dialPoint(cx,pivot,arcR-(label?12.f:8.f),a)),label?1.8f:1.15f);
        if(label) {const auto q=dialPoint(cx,pivot,arcR+10,a);drawText(g,String(int(v)),{q.x-12,q.y-7,24,14},11,c,Justification::centred,true);}
    };
    if(grMode){for(auto v:grValues)tick(v,true);}
    else {
        Path hot;hot.addCentredArc(cx,pivot,arcR,arcR,0,vuAngle(0),vuAngle(5),true);
        g.setColour(red);g.strokePath(hot,PathStrokeType(2.5f));
        for(auto v:vuValues)tick(v,v!=-2&&v!=-1&&v!=1);
    }
    drawText(g,grMode?"GR":"VU",{cx-40,cy-5,80,30},25,tickColour,Justification::centred,true);
    auto a=angleFor(grMode?gr:(meterSource==1?vuIn:vuOut));
    g.setColour(Colour(0xff5d2527));g.drawLine(Line<float>({cx,pivot},dialPoint(cx,pivot,arcR-1,a)),1.9f);
    auto hub=Rectangle<float>(cx-7,pivot-7,14,14);g.setColour(contour);g.fillEllipse(hub);
    steelCap(g,cx,pivot,5.2f,look.cel,0);
    if(!look.cel){g.setColour(Colours::white.withAlpha(.18f));Path hi;hi.addCentredArc(cx,cy,radius-4,radius-4,0,-1.25f,.6f,true);g.strokePath(hi,PathStrokeType(3.2f));}
    drawText(g,grMode?String(gr,1)+" dB":String(meterSource==1?vuIn:vuOut,1)+" VU",{cx-67,cy+radius*.74f-6,134,15},10.2f,tickColour,Justification::centred,true);
}
namespace {
void responseGlyph(Graphics& g,Rectangle<float> r,int type) {
    auto q=[&](float x,float y){return Point<float>{r.getX()+x*r.getWidth(),r.getY()+y*r.getHeight()};};
    Path p;
    if(type==0) { // high-pass
        p.startNewSubPath(q(.03f,.91f));p.cubicTo(q(.28f,.91f),q(.36f,.15f),q(.57f,.15f));p.lineTo(q(.97f,.15f));
    } else if(type==1) { // low shelf
        p.startNewSubPath(q(.03f,.16f));p.lineTo(q(.32f,.16f));p.cubicTo(q(.48f,.16f),q(.49f,.65f),q(.70f,.65f));p.lineTo(q(.97f,.65f));
    } else if(type==2) { // bell
        p.startNewSubPath(q(.03f,.79f));p.cubicTo(q(.28f,.79f),q(.30f,.13f),q(.50f,.13f));p.cubicTo(q(.70f,.13f),q(.72f,.79f),q(.97f,.79f));
    } else if(type==3) { // high shelf
        p.startNewSubPath(q(.03f,.65f));p.lineTo(q(.30f,.65f));p.cubicTo(q(.51f,.65f),q(.52f,.16f),q(.70f,.16f));p.lineTo(q(.97f,.16f));
    } else { // low-pass
        p.startNewSubPath(q(.03f,.15f));p.lineTo(q(.43f,.15f));p.cubicTo(q(.64f,.15f),q(.72f,.91f),q(.97f,.91f));
    }
    g.setColour(contour);g.strokePath(p,PathStrokeType(4.f,PathStrokeType::curved,PathStrokeType::rounded));
    g.setColour(whiteInk);g.strokePath(p,PathStrokeType(1.7f,PathStrokeType::curved,PathStrokeType::rounded));
}
}
void EmberEditor::drawStaticPanel(Graphics& g) {
    const Rectangle<float> all(0,0,W,H);
    if(look.cel)g.fillAll(Colour(0xff082442));
    else {g.setGradientFill(ColourGradient(Colour(0xff274761),0,0,Colour(0xff101f34),W,H,false));g.fillRect(all);}
    g.setColour(contour);g.drawRoundedRectangle(all.reduced(4),13,8);
    g.setColour(whiteInk);g.drawRoundedRectangle(all.reduced(9),10,look.cel?2.5f:1.f);
    for(float x:{19.f,W-19.f})for(float y:{19.f,H-19.f})screw(g,x,y,7.f,look.cel);
    drawText(g,"GAIN STEP",{48,21,100,31},14,whiteInk,Justification::centredLeft,true);
    panel(g,{30,69,226,581},"PREAMP",{});
    panel(g,{264,69,658,581},"EQ",{});
    panel(g,{930,69,234,581},"OPTO",{});
    panel(g,{1172,69,218,581},"HARMONICS",{});
    panel(g,{1398,69,392,581},"MASTER",{});
    const char* bands[]{"LOW","LOW MID","HIGH MID","HIGH"};
    const int glyphs[]{1,2,2,3};
    for(int i=0;i<4;++i) {
        drawText(g,bands[i],{275.f+158*i,116,158,20},14,whiteInk,Justification::centred,true);
        responseGlyph(g,{338.f+158*i,138,32,19},glyphs[i]);
        if(i>0){g.setColour(whiteInk.withAlpha(.35f));g.drawVerticalLine(275+158*i,117,455);}
    }
    g.setColour(whiteInk.withAlpha(.7f));g.drawHorizontalLine(465,280,906);
    responseGlyph(g,{314,471,32,16},0);
    responseGlyph(g,{842,471,32,16},4);
    drawText(g,"12 dB/OCT",{349,470,95,18},11,whiteInk,Justification::centred);
    drawText(g,"12 dB/OCT",{735,470,95,18},11,whiteInk,Justification::centred);
    drawText(g,"EQ IN",{548,498,90,20},13,whiteInk,Justification::centred,true);
    g.setColour(whiteInk);g.drawHorizontalLine(685,86,816);g.drawHorizontalLine(685,1004,1734);
    if(logo)logo->drawWithin(g,{854,655,112,60},RectanglePlacement::centred,1.f);
}
void EmberEditor::paint(Graphics& g) {
    if(getWidth()<=0||getHeight()<=0)return;
    // Cache immutable panel work. Meter ticks no longer redraw panel textures,
    // screws, typography and band dividers at the display refresh rate.
    if(!staticPanel.isValid()) {
        staticPanel=Image(Image::RGB,getWidth(),getHeight(),true);
        Graphics cached(staticPanel);
        cached.addTransform(AffineTransform::scale(float(getWidth())/W,float(getHeight())/H));
        drawStaticPanel(cached);
    }
    g.drawImageAt(staticPanel,0,0);
    g.addTransform(AffineTransform::scale(float(getWidth())/W,float(getHeight())/H));
    opticalMeter(g,{1484,117,224,224});
    drawText(g,"IN "+String(jmax(-90.f,in),1)+" dBFS   OUT "+String(jmax(-90.f,out),1)+" dBFS",{1424,535,340,19},10.6f,whiteInk,Justification::centred);
    // A parameter may be changed while the transport is stopped; do not show
    // stale LEARN/trim from the last audio block while the AGC lamp is off.
    const bool agcEnabled=processor.state.getRawParameterValue("agc")->load()>0.5f;
    const bool agcBypassed=processor.state.getRawParameterValue("bypass")->load()>0.5f || processor.agcHostBypassed.load();
    const String agcStatus=!agcEnabled?"OFF":agcBypassed?"PAUSE":processor.agcLearning.load()?"LEARN":String(processor.agcCompensation.load(),1)+" dB";
    drawText(g,agcStatus,{1475,632,120,15},10.2f,whiteInk,Justification::centred,true);
 }
void EmberEditor::timerCallback() {
    if((processor.state.getRawParameterValue("theme")->load()>0.5f)!=lastCel)updateTheme();
    in=processor.inputMeter.load();out=processor.outputMeter.load();gr=processor.gainReduction.load();
    vuIn=processor.inputVU.load();vuOut=processor.outputVU.load();
    meterSource=int(processor.state.getRawParameterValue("meterMode")->load());
    repaint(int(getWidth()*1398.f/W),int(getHeight()*114.f/H),int(getWidth()*392.f/W)+2,int(getHeight()*535.f/H));
}

