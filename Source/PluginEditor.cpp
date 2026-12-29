// SPDX-License-Identifier: AGPL-3.0-or-later
#include "PluginEditor.h"
using namespace juce;
namespace {
constexpr int W=1240,H=805;
const Colour contour(0xff08131f), whiteInk(0xfff0f3f5), gold(0xfff3d288);
void drawText(Graphics& g,const String& s,Rectangle<float> r,float size,Colour c,int flags=Justification::centredLeft,bool bold=false) {
    g.setColour(c); g.setFont(Font(FontOptions(size,bold?Font::bold:Font::plain)));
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
Colour EmberEditor::PanelLook::panel() const { return cel?Colour(0xff263c54):Colour(0xff20344a); }
Colour EmberEditor::PanelLook::paper() const { return cel?Colour(0xff12253a):Colour(0xff101f30); }
Colour EmberEditor::PanelLook::accent() const { return cel?Colour(0xffb74546):Colour(0xff8e293a); }
void EmberEditor::PanelLook::applyColours() {
    setColour(Slider::textBoxTextColourId,whiteInk);
    setColour(Slider::textBoxBackgroundColourId,paper());
    setColour(Slider::textBoxOutlineColourId,cel?contour:Colour(0xff506475));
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
    const float r=std::min(w,h)*.365f,cx=x+w*.5f,cy=y+h*.5f;
    const auto angle=start+(end-start)*pos;
    const auto name=slider.getName();
    const bool pre=name=="input"||name=="drive";
    const bool pointer=name=="preTrim"||name=="makeup"||name=="output"||name=="lg"||name=="lmg"||name=="hmg"||name=="hg";
    for(int i=0;i<=12;++i) {
        const float a=start+(end-start)*i/12.f;
        g.setColour(whiteInk);
        const float len=i%3==0?8.f:4.f;
        g.drawLine(Line<float>(dialPoint(cx,cy,r+5,a),dialPoint(cx,cy,r+5+len,a)),i%3==0?1.8f:1.f);
    }
    // Base skirt + raised upper shape: the same silhouette is lit differently per theme.
    const auto skirt=Rectangle<float>(cx-r,cy-r,r*2,r*2);
    const float rise=r*.12f;
    const float topY=cy-rise;
    if(!cel) {
        for(int i=0;i<5;++i) {g.setColour(Colours::black.withAlpha(.10f));g.fillEllipse(skirt.expanded(i*.9f).translated(2+i*.45f,4+i*.5f));}
        g.setGradientFill(ColourGradient(Colour(0xff82909b),cx-r,cy-r,Colour(0xff0a1018),cx+r,cy+r,false));g.fillEllipse(skirt);
        g.setColour(Colour(0xff080e16));g.drawEllipse(skirt,1.4f);
    } else {
        g.setColour(contour);g.fillEllipse(skirt.translated(5,6));
        g.setColour(Colour(0xff131e2a));g.fillEllipse(skirt);
        g.setColour(Colour(0xff496176));g.drawEllipse(skirt,2.4f);
    }
    Path top=pointer?wing(cx,topY,r*.95f,angle):scallops(cx,topY,r*.91f,pre?10:9,angle,pre?.12f:.14f);
    const Colour baseColour=pre?Colour(0xff982d3d):Colour(0xff19232d);
    if(cel) {
        translatedFill(g,top,pre?Colour(0xff511723):contour,1.5f,5.f);
        g.setColour(pre?Colour(0xffb7494e):Colour(0xff354b5e));g.fillPath(top);
        // Flat directional highlight cut by the real top silhouette.
        Graphics::ScopedSaveState clipped(g);
        g.reduceClipRegion(top);
        Path facet;facet.startNewSubPath(cx-r*1.3f,topY-r);facet.lineTo(cx+r*.7f,topY-r);
        facet.lineTo(cx-r*.3f,topY+r*.2f);facet.lineTo(cx-r*1.3f,topY+r*.2f);facet.closeSubPath();
        g.setColour(pre?Colour(0xffdf7771):Colour(0xff667f92));g.fillPath(facet);
        g.setColour(pre?Colour(0xff7e2631):Colour(0xff142231));
        g.fillRect(Rectangle<float>(cx-r,topY+r*.32f,r*2,r*.8f));
    } else {
        translatedFill(g,top,pre?Colour(0xff3d101b):Colour(0xff080c13),0,4.f);
        g.setGradientFill(ColourGradient(baseColour.brighter(.6f),cx-r,topY-r,baseColour.darker(.7f),cx+r,topY+r,false));
        g.fillPath(top);
        g.setColour(baseColour.brighter(.7f).withAlpha(.6f));g.strokePath(top,PathStrokeType(.9f));
    }
    g.setColour(contour);g.strokePath(top,PathStrokeType(cel?2.3f:1.f));
    if(pre) {
        auto inner=Rectangle<float>(cx-r*.57f,topY-r*.57f,r*1.14f,r*1.14f);
        if(cel) {g.setColour(Colour(0xff8d2736));g.fillEllipse(inner);g.setColour(Colour(0xff4b1924));g.drawEllipse(inner,2);}
        else {
            g.setGradientFill(ColourGradient(Colour(0xff6e1d2c),inner.getX(),inner.getY(),Colour(0xffbb4e56),inner.getRight(),inner.getBottom(),false));g.fillEllipse(inner);
            g.setColour(Colour(0xff541723));g.drawEllipse(inner,1.4f);
        }
        g.setColour(cel?whiteInk:Colour(0xffffe2c6));
        g.drawLine(Line<float>(dialPoint(cx,topY,r*.53f,angle),dialPoint(cx,topY,r*.83f,angle)),cel?3.5f:2.6f);
    } else {
        steelCap(g,cx,topY,r*(pointer?.34f:.55f),cel,angle);
        g.setColour(whiteInk);
        if(pointer) g.drawLine(Line<float>(dialPoint(cx,topY,r*.45f,angle),dialPoint(cx,topY,r*.90f,angle)),cel?3.f:2.6f);
        else {auto dot=dialPoint(cx,topY,r*.73f,angle);g.fillEllipse(dot.x-2.7f,dot.y-2.7f,5.4f,5.4f);}
    }
    if(slider.isMouseOverOrDragging()) {g.setColour(whiteInk.withAlpha(.65f));g.drawEllipse(skirt.expanded(2),1.2f);}
}
void EmberEditor::PanelLook::drawToggleButton(Graphics& g,ToggleButton& b,bool hover,bool) {
    auto r=b.getLocalBounds().toFloat().reduced(2);
    g.setColour(contour);g.fillRoundedRectangle(r.translated(2,3),3);
    const bool active=b.getToggleState();
    if(cel) {g.setColour(active?Colour(0xffb84047):Colour(0xff34495d));g.fillRoundedRectangle(r,3);}
    else {g.setGradientFill(ColourGradient(active?Colour(0xffb84f54):Colour(0xff495d72),r.getX(),r.getY(),active?Colour(0xff541a26):Colour(0xff182738),r.getRight(),r.getBottom(),false));g.fillRoundedRectangle(r,3);}
    g.setColour(hover?whiteInk:Colour(0xff8296a6));g.drawRoundedRectangle(r,3,cel?1.7f:1.f);
    g.setColour(active?Colour(0xfff3d288):Colour(0xff647687));g.fillEllipse(r.getX()+7,r.getCentreY()-3,6,6);
    drawText(g,b.getButtonText(),r.withTrimmedLeft(10).reduced(3),11.5f,whiteInk,Justification::centred,true);
}
EmberEditor::EmberEditor(EmberProcessor& p):AudioProcessorEditor(&p),processor(p) {
    setLookAndFeel(&look); addAndMakeVisible(controls);
    addKnob("input","INPUT GAIN"," dB",{43,188,104,144});
    addKnob("drive","DRIVE"," %",{151,188,104,144});
    addKnob("preTrim","TRIM"," dB",{96,355,105,143});
    const char* freq[]{"lf","lmf","hmf","hf"},*gain[]{"lg","lmg","hmg","hg"};
    for(int i=0;i<4;++i) {
        addKnob(freq[i],"FREQ"," Hz",{280+93*i,197,88,137});
        addKnob(gain[i],"GAIN"," dB",{280+93*i,365,88,137});
    }
    addKnob("reduction","REDUCTION"," %",{670,188,109,144});
    addKnob("makeup","MAKEUP"," dB",{790,188,109,144});
    addKnob("sc","SC HI-PASS"," Hz",{670,355,109,143});
    addSwitch("limit","LIMIT",{796,403,99,36});
    addKnob("even","EVEN / H2"," %",{925,188,128,144});
    addKnob("odd","ODD / H3"," %",{1081,188,128,144});
    addKnob("harmonic","BLEND"," %",{1002,355,128,143});
    addKnob("mix","WET MIX"," %",{50,611,116,158});
    addKnob("output","OUTPUT"," dB",{193,611,116,158});
    addSwitch("preOn","ON",{199,125,56,28});
    addSwitch("eqOn","ON",{594,125,56,28});
    addSwitch("compOn","ON",{841,125,56,28});
    addSwitch("harmOn","ON",{1153,125,56,28});
    addSwitch("bypass","BYPASS",{1110,39,106,35});
    theme.addItem("Hardware",1);theme.addItem("Cel Shading",2);
    controls.addAndMakeVisible(theme);theme.setBounds(941,39,155,35);
    themeAttachment=std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment>(p.state,"theme",theme);
    theme.onChange=[this]{updateTheme();};
    meterMode.addItem("OUT VU",1);meterMode.addItem("IN VU",2);meterMode.addItem("GAIN RED.",3);
    controls.addAndMakeVisible(meterMode);meterMode.setBounds(772,636,166,35);
    meterAttachment=std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment>(p.state,"meterMode",meterMode);
    updateTheme();setResizable(true,true);setResizeLimits(930,604,1612,1047);
    if(auto* c=getConstrainer())c->setFixedAspectRatio(double(W)/H);
    setSize(W,H);startTimerHz(30);
}
EmberEditor::~EmberEditor() {stopTimer();theme.onChange=nullptr;setLookAndFeel(nullptr);}
void EmberEditor::addKnob(const char* id,const char* caption,const char* suffix,Rectangle<int> r) {
    auto k=std::make_unique<Knob>();
    k->slider.setName(id);k->slider.setSliderStyle(Slider::RotaryHorizontalVerticalDrag);
    k->slider.setRotaryParameters(1.25f*MathConstants<float>::pi,2.75f*MathConstants<float>::pi,true);
    k->slider.setTextBoxStyle(Slider::TextBoxBelow,false,r.getWidth()-14,22);
    k->slider.setTextValueSuffix(suffix);
    k->slider.setTooltip(String(caption)+" — drag or type a value");
    if(auto* param=processor.state.getParameter(id))k->slider.setDoubleClickReturnValue(true,param->convertFrom0to1(param->getDefaultValue()));
    k->label.setText(caption,dontSendNotification);k->label.setJustificationType(Justification::centred);
    k->label.setFont(Font(FontOptions(12.f,Font::bold)));k->label.setBounds(r.removeFromTop(20));
    k->slider.setBounds(r);controls.addAndMakeVisible(k->label);controls.addAndMakeVisible(k->slider);
    k->attachment=std::make_unique<AudioProcessorValueTreeState::SliderAttachment>(processor.state,id,k->slider);
    knobs.push_back(std::move(k));
}
void EmberEditor::addSwitch(const char* id,const char* caption,Rectangle<int> r) {
    auto s=std::make_unique<Switch>();
    s->button.setButtonText(caption);s->button.setTooltip(processor.state.getParameter(id)->getName(64));
    s->button.setBounds(r);controls.addAndMakeVisible(s->button);
    s->attachment=std::make_unique<AudioProcessorValueTreeState::ButtonAttachment>(processor.state,id,s->button);
    switches.push_back(std::move(s));
}
void EmberEditor::updateTheme() {
    look.cel=processor.state.getRawParameterValue("theme")->load()>0.5f;lastCel=look.cel;look.applyColours();
    for(auto& k:knobs) {
        k->label.setColour(Label::textColourId,whiteInk);
        k->slider.setColour(Slider::textBoxTextColourId,whiteInk);
        k->slider.setColour(Slider::textBoxBackgroundColourId,look.paper());
        k->slider.setColour(Slider::textBoxOutlineColourId,look.cel?contour:Colour(0xff506475));k->slider.repaint();
    }
    for(auto* combo:{&theme,&meterMode}) {combo->setColour(ComboBox::backgroundColourId,look.paper());combo->setColour(ComboBox::textColourId,whiteInk);
        combo->setColour(ComboBox::outlineColourId,Colour(0xff7c92a5));combo->setColour(ComboBox::arrowColourId,whiteInk);}
    for(auto& s:switches)s->button.repaint();
    repaint();
}
void EmberEditor::resized() {
    controls.setTransform(AffineTransform());controls.setBounds(0,0,W,H);
    controls.setTransform(AffineTransform::scale(float(getWidth())/W,float(getHeight())/H));
}
void EmberEditor::panel(Graphics& g,Rectangle<float> r,const String& title,const String& subtitle) {
    if(look.cel) {
        g.setColour(contour);g.fillRoundedRectangle(r.translated(3,4),2);
        g.setColour(look.panel());g.fillRoundedRectangle(r,2);g.setColour(contour);g.drawRoundedRectangle(r,2,2.4f);
        g.setColour(Colour(0xff304c66));g.fillRect(r.withHeight(45).reduced(3,2));
    } else {
        g.setColour(Colours::black.withAlpha(.45f));g.fillRoundedRectangle(r.translated(1,2),2);
        g.setGradientFill(ColourGradient(Colour(0xff2e465d),r.getX(),r.getY(),Colour(0xff172c42),r.getRight(),r.getBottom(),false));
        g.fillRoundedRectangle(r,2);g.setColour(Colour(0xff63788b));g.drawRoundedRectangle(r,2,1.2f);
        g.setColour(Colour(0xff1a2e42));g.fillRect(r.withHeight(45).reduced(2,2));
    }
    g.setColour(Colour(0xff9caab5).withAlpha(.42f));g.drawHorizontalLine(int(r.getY()+46),r.getX()+10,r.getRight()-10);
    drawText(g,title,r.withHeight(26).reduced(13,0),17,whiteInk,Justification::centredLeft,true);
    drawText(g,subtitle,r.withY(r.getY()+26).withHeight(17).reduced(13,0),10.5f,whiteInk.withAlpha(.85f));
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
    if(look.cel) {g.setColour(Colour(0xffe9cf70));g.fillEllipse(face);g.setColour(Colour(0xfff8e6a3));g.fillEllipse(face.reduced(10).translated(-3,-2));}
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
void EmberEditor::paint(Graphics& g) {
    g.addTransform(AffineTransform::scale(float(getWidth())/W,float(getHeight())/H));
    const Rectangle<float> all(0,0,W,H);
    if(look.cel) {g.fillAll(Colour(0xff142c45));g.setColour(contour);g.drawRect(all.reduced(2),4);g.setColour(Colour(0xff203e5b));g.fillRect(Rectangle<float>(12,13,W-24,85));}
    else {
        g.setGradientFill(ColourGradient(Colour(0xff34516c),0,0,Colour(0xff101f34),W,H,false));g.fillRect(all);
        // Fine anodised-metal streaks, not a copied photo/texture.
        for(int i=5;i<H;i+=5){g.setColour(Colours::white.withAlpha((i%15==0)?.018f:.008f));g.drawHorizontalLine(i,5,W-5);}
        g.setGradientFill(ColourGradient(Colour(0xff2b4157),0,0,Colour(0xff14263b),W,100,false));g.fillRect(Rectangle<float>(0,0,W,100));
    }
    g.setColour(Colour(0xff718698));g.drawHorizontalLine(99,16,W-16);
    for(float x:{12.f,W-12.f})for(float y:{12.f,H-12.f})screw(g,x,y,5.4f,look.cel);
    drawText(g,"HARMONIC PREAMP 70",{29,16,885,52},38,whiteInk,Justification::centredLeft,true);
    drawText(g,"CLASS A CHARACTER  /  FOUR-BAND EQ  /  OPTICAL DYNAMICS  /  HARMONIC MATRIX",{32,69,890,19},12,whiteInk.withAlpha(.85f));
    panel(g,{22,110,244,432},"PREAMP","INPUT STAGE");
    panel(g,{276,110,384,432},"EQUALIZER","PROPORTIONAL Q");
    panel(g,{670,110,234,432},"OPTO","DYNAMIC LEVELING");
    panel(g,{914,110,304,432},"HARMONICS","EVEN / ODD MATRIX");
    const char* bands[]{"LOW","LOW MID","HIGH MID","HIGH"};
    for(int i=0;i<4;++i) {
        drawText(g,bands[i],{280.f+93*i,164,88,21},12,whiteInk,Justification::centred,true);
        if(i>0){g.setColour(whiteInk.withAlpha(.17f));g.drawVerticalLine(277+93*i,163,512);}
    }
    drawText(g,"SHELF                BELL                BELL                SHELF",{280,509,367,21},10.5f,whiteInk,Justification::centred,true);
    drawText(g,"INPUT COLOR / TRIM",{34,509,220,21},11,whiteInk,Justification::centred,true);
    drawText(g,"COMPRESS (OFF) / LIMIT (ON)",{676,509,222,21},10.5f,whiteInk,Justification::centred,true);
    drawText(g,"INDEPENDENT COLOR STAGE",{927,509,278,21},11,whiteInk,Justification::centred,true);
    panel(g,{22,554,1196,231},"MASTER","PARALLEL MIX / OUTPUT");
    meter(g,{344,611,386,64},in,"INPUT PEAK   "+String(jmax(-90.f,in),1)+" dBFS");
    meter(g,{344,697,386,64},out,"OUTPUT PEAK   "+String(jmax(-90.f,out),1)+" dBFS");
    drawText(g,"METER SOURCE",{773,610,165,20},12,whiteInk,Justification::centred,true);
    drawText(g,"0 VU = -18 dBFS RMS",{762,690,187,19},11,whiteInk,Justification::centred);
    drawText(g,"GR  "+String(gr,1)+" dB",{772,721,166,25},15,whiteInk,Justification::centred,true);
    opticalMeter(g,{985,567,213,213});
}
void EmberEditor::timerCallback() {
    if((processor.state.getRawParameterValue("theme")->load()>0.5f)!=lastCel)updateTheme();
    in=processor.inputMeter.load();out=processor.outputMeter.load();gr=processor.gainReduction.load();
    vuIn=processor.inputVU.load();vuOut=processor.outputVU.load();
    meterSource=int(processor.state.getRawParameterValue("meterMode")->load());
    repaint(0,int(getHeight()*554.f/H),getWidth(),getHeight()-int(getHeight()*554.f/H));
}
