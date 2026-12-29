// SPDX-License-Identifier: AGPL-3.0-or-later
#include "PluginEditor.h"
using namespace juce;
namespace {
constexpr int W=1120,H=650;
const Colour darkInk(0xff171b21), ivory(0xfff3e8c9), steel(0xff23313d), burgundy(0xff9f3544), gold(0xffdfb777);
void text(Graphics& g,const String& s,Rectangle<float> r,float size,Colour c,int flags=Justification::centredLeft,bool bold=false) {
    g.setColour(c); g.setFont(FontOptions(size,bold?Font::bold:Font::plain));
    g.drawText(s,r,Justification(flags),true);
}
Point<float> dialPoint(float cx,float cy,float r,float a) { return {cx+r*std::sin(a),cy-r*std::cos(a)}; }
}
Colour EmberEditor::PanelLook::ink() const { return cel?darkInk:Colour(0xffe6e1d3); }
Colour EmberEditor::PanelLook::panel() const { return cel?Colour(0xffdad6c2):steel; }
Colour EmberEditor::PanelLook::paper() const { return cel?Colour(0xffeedfb7):Colour(0xff11191f); }
Colour EmberEditor::PanelLook::accent() const { return cel?Colour(0xffd24f44):burgundy; }
void EmberEditor::PanelLook::applyColours() {
    setColour(Slider::textBoxTextColourId,ink());
    setColour(Slider::textBoxBackgroundColourId,paper());
    setColour(Slider::textBoxOutlineColourId,cel?darkInk:Colour(0xff44515c));
    setColour(Slider::textBoxHighlightColourId,accent());
    setColour(Label::textColourId,ink());
    setColour(ComboBox::backgroundColourId,paper());
    setColour(ComboBox::textColourId,ink());
    setColour(ComboBox::outlineColourId,cel?darkInk:Colour(0xff69757f));
    setColour(ComboBox::arrowColourId,ink());
    setColour(PopupMenu::backgroundColourId,panel());
    setColour(PopupMenu::textColourId,ink());
    setColour(PopupMenu::highlightedBackgroundColourId,accent());
    setColour(PopupMenu::highlightedTextColourId,Colours::white);
}
void EmberEditor::PanelLook::drawRotarySlider(Graphics& g,int x,int y,int w,int h,float pos,float start,float end,Slider& slider) {
    float radius=std::min(w,h)*0.39f, cx=x+w*0.5f, cy=y+h*0.5f;
    const auto angle=start+(end-start)*pos;
    for(int i=0;i<=10;++i) {
        float a=start+(end-start)*i/10.f;
        g.setColour(cel?darkInk:Colour(0xff89959d));
        g.drawLine(Line<float>(dialPoint(cx,cy,radius+4,a),dialPoint(cx,cy,radius+7+(i%5==0?2:0),a)),cel?2.f:1.f);
    }
    Path arc; arc.addCentredArc(cx,cy,radius+9,radius+9,0,start,angle,true);
    g.setColour(cel?Colour(0xffbc2b24):gold); g.strokePath(arc,PathStrokeType(cel?2.8f:1.75f));
    const auto body=Rectangle<float>(cx-radius,cy-radius,2*radius,2*radius);
    bool red=slider.getName()=="drive"||slider.getName()=="reduction"||slider.getName()=="harmonic";
    if(cel) {
        g.setColour(darkInk); g.fillEllipse(body.translated(4,5));
        g.setColour(red?Colour(0xffbc423b):Colour(0xff6d8d96)); g.fillEllipse(body);
        g.setColour(red?Colour(0xffe28067):Colour(0xff9cb9b7));
        g.fillEllipse(body.reduced(radius*.22f).translated(-1.5f,-2.f));
        g.setColour(darkInk); g.drawEllipse(body,2.4f);
        g.drawEllipse(body.reduced(radius*.22f).translated(-1.5f,-2.f),1.6f);
    } else {
        g.setColour(Colours::black.withAlpha(.6f)); g.fillEllipse(body.translated(2,3));
        g.setGradientFill(ColourGradient(Colour(0xff666b6b),cx-radius,cy-radius,Colour(0xff14171b),cx+radius,cy+radius,false));
        g.fillEllipse(body);
        auto top=body.reduced(radius*.14f);
        g.setGradientFill(ColourGradient(red?Colour(0xffbd6770):Colour(0xff8a9192),top.getX(),top.getY(),
                                        red?Colour(0xff5d1d2b):Colour(0xff34383d),top.getRight(),top.getBottom(),false));
        g.fillEllipse(top);g.setColour(Colour(0xff171a1c));g.drawEllipse(top,1.1f);
        g.setColour(Colours::white.withAlpha(.25f));g.drawEllipse(top.reduced(1.7f),1.f);
    }
    g.setColour(cel?darkInk:Colour(0xffffebbc));
    g.drawLine(Line<float>(dialPoint(cx,cy,radius*.32f,angle),dialPoint(cx,cy,radius*.80f,angle)),cel?3.f:2.4f);
    if(slider.isMouseOverOrDragging()) {
        g.setColour(cel?darkInk:gold); g.drawEllipse(body.expanded(2.f),1.5f);
    }
}
void EmberEditor::PanelLook::drawToggleButton(Graphics& g,ToggleButton& b,bool hover,bool down) {
    auto r=b.getLocalBounds().toFloat().reduced(2);
    g.setColour(cel?darkInk:Colour(0xff0c141b));g.fillRoundedRectangle(r.translated(cel?2:1,cel?2:1),4);
    g.setColour(b.getToggleState()?(cel?Colour(0xffefb85d):Colour(0xffa53c49)):(cel?Colour(0xffeee6d0):Colour(0xff364452)));
    if(hover||down) g.setColour((b.getToggleState()?accent():panel()).brighter(.18f));
    g.fillRoundedRectangle(r,4);
    g.setColour(cel?darkInk:Colour(0xff77818a));g.drawRoundedRectangle(r,4,cel?2.f:1.f);
    text(g,b.getButtonText(),r.reduced(4),11.f,cel?darkInk:ink(),Justification::centred,true);
}
EmberEditor::EmberEditor(EmberProcessor& p):AudioProcessorEditor(&p),processor(p) {
    setLookAndFeel(&look); addAndMakeVisible(controls);
    addKnob("input","INPUT"," dB",{43,169,74,119});
    addKnob("drive","DRIVE"," %",{130,169,74,119});
    addKnob("preTrim","TRIM"," dB",{86,315,74,119});
    const char* freq[]{"lf","lmf","hmf","hf"};
    const char* gain[]{"lg","lmg","hmg","hg"};
    for(int i=0;i<4;++i) {
        addKnob(freq[i],"FREQ"," Hz",{247+83*i,184,78,112});
        addKnob(gain[i],"GAIN"," dB",{247+83*i,327,78,112});
    }
    addKnob("reduction","REDUCTION"," %",{619,169,100,119});
    addKnob("makeup","MAKEUP"," dB",{742,169,90,119});
    addKnob("sc","SC HI-PASS"," Hz",{619,315,100,119});
    addSwitch("limit","LIMIT",{740,350,93,35});
    addKnob("even","EVEN / H2"," %",{877,169,100,119});
    addKnob("odd","ODD / H3"," %",{990,169,100,119});
    addKnob("harmonic","BLEND"," %",{934,315,100,119});
    addKnob("mix","WET MIX"," %",{40,529,86,100});
    addKnob("output","OUTPUT"," dB",{148,529,86,100});
    addSwitch("preOn","ON",{159,119,51,26});
    addSwitch("eqOn","ON",{527,119,51,26});
    addSwitch("compOn","ON",{792,119,51,26});
    addSwitch("harmOn","ON",{1038,119,51,26});
    addSwitch("bypass","BYPASS",{1001,33,96,33});
    theme.addItem("Hardware",1); theme.addItem("Cel Shading",2);
    controls.addAndMakeVisible(theme); theme.setBounds(827,33,160,33);
    themeAttachment=std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment>(p.state,"theme",theme);
    theme.onChange=[this]{ updateTheme(); };
    updateTheme();
    setResizable(true,true); setResizeLimits(900,522,1568,910);
    if(auto* c=getConstrainer()) c->setFixedAspectRatio(double(W)/H);
    setSize(W,H); startTimerHz(30);
}
EmberEditor::~EmberEditor() {
    stopTimer(); theme.onChange=nullptr; setLookAndFeel(nullptr);
}
void EmberEditor::addKnob(const char* id,const char* caption,const char* suffix,Rectangle<int> r) {
    auto k=std::make_unique<Knob>();
    k->slider.setName(id); k->slider.setSliderStyle(Slider::RotaryHorizontalVerticalDrag);
    k->slider.setRotaryParameters(1.25f*MathConstants<float>::pi,2.75f*MathConstants<float>::pi,true);
    k->slider.setTextBoxStyle(Slider::TextBoxBelow,false,r.getWidth()-8,21);
    k->slider.setTextValueSuffix(suffix);
    k->slider.setTooltip(String(caption)+" — drag or type a value");
    if(auto* param=processor.state.getParameter(id)) k->slider.setDoubleClickReturnValue(true,param->convertFrom0to1(param->getDefaultValue()));
    k->label.setText(caption,dontSendNotification); k->label.setJustificationType(Justification::centred);
    k->label.setFont(FontOptions(11.5f,Font::bold)); k->label.setBounds(r.removeFromTop(17));
    k->slider.setBounds(r); controls.addAndMakeVisible(k->label); controls.addAndMakeVisible(k->slider);
    k->attachment=std::make_unique<AudioProcessorValueTreeState::SliderAttachment>(processor.state,id,k->slider);
    knobs.push_back(std::move(k));
}
void EmberEditor::addSwitch(const char* id,const char* caption,Rectangle<int> r) {
    auto s=std::make_unique<Switch>();
    s->button.setButtonText(caption); s->button.setTooltip(processor.state.getParameter(id)->getName(64));
    s->button.setBounds(r); controls.addAndMakeVisible(s->button);
    s->attachment=std::make_unique<AudioProcessorValueTreeState::ButtonAttachment>(processor.state,id,s->button);
    switches.push_back(std::move(s));
}
void EmberEditor::updateTheme() {
    look.cel=processor.state.getRawParameterValue("theme")->load()>0.5f;
    lastCel=look.cel; look.applyColours();
    for(auto& k:knobs) {
        k->label.setColour(Label::textColourId,look.ink());
        k->slider.setColour(Slider::textBoxTextColourId,look.ink());
        k->slider.setColour(Slider::textBoxBackgroundColourId,look.paper());
        k->slider.setColour(Slider::textBoxOutlineColourId,look.cel?darkInk:Colour(0xff44515c));
        k->slider.repaint();
    }
    theme.setColour(ComboBox::backgroundColourId,look.paper());
    theme.setColour(ComboBox::textColourId,look.ink());
    theme.setColour(ComboBox::outlineColourId,look.cel?darkInk:Colour(0xff69757f));
    theme.setColour(ComboBox::arrowColourId,look.ink());
    for(auto& s:switches) s->button.repaint();
    repaint();
}
void EmberEditor::resized() {
    controls.setTransform(AffineTransform());
    controls.setBounds(0,0,W,H);
    controls.setTransform(AffineTransform::scale(float(getWidth())/W,float(getHeight())/H));
}
void EmberEditor::panel(Graphics& g,Rectangle<float> r,const String& title,const String& subtitle) {
    if(look.cel) {
        g.setColour(darkInk); g.fillRoundedRectangle(r.translated(4,4),7);
        g.setColour(look.panel()); g.fillRoundedRectangle(r,7);
        g.setColour(darkInk); g.drawRoundedRectangle(r,7,2.6f);
        g.setColour(Colour(0xffbdc7bc));g.fillRect(r.withTrimmedTop(4).withHeight(43).reduced(3,0));
    } else {
        g.setColour(Colours::black.withAlpha(.5f)); g.fillRoundedRectangle(r.translated(0,2),5);
        g.setGradientFill(ColourGradient(Colour(0xff354653),r.getX(),r.getY(),look.panel(),r.getRight(),r.getBottom(),false));
        g.fillRoundedRectangle(r,5);g.setColour(Colour(0xff57636a));g.drawRoundedRectangle(r,5,1.f);
        g.setColour(Colour(0xff1a252f));g.fillRect(r.withHeight(45).reduced(2,2));
    }
    text(g,title,r.withHeight(25).reduced(12,0),17,look.ink(),Justification::centredLeft,true);
    text(g,subtitle,r.withY(r.getY()+25).withHeight(17).reduced(12,0),10.5f,look.cel?darkInk:Colour(0xffb9c4c9));
}
void EmberEditor::meter(Graphics& g,Rectangle<float> r,float level,const String& name) {
    text(g,name,r.removeFromTop(18),11,look.ink(),Justification::centredLeft,true);
    auto bar=r.removeFromTop(19).reduced(1);
    g.setColour(look.paper());g.fillRoundedRectangle(bar,2);
    for(int i=0;i<24;++i) {
        auto seg=bar.withX(bar.getX()+i*bar.getWidth()/24).withWidth(bar.getWidth()/24-2).reduced(0,2);
        float threshold=-60.f+(i+1)*2.5f;
        g.setColour(level>=threshold?(i>21?Colour(0xffe54d43):i>17?Colour(0xffe5b54e):Colour(0xff68ba89)):
                    (look.cel?Colour(0xffa39f8e):Colour(0xff293a44)));
        g.fillRect(seg);
    }
    auto labels=r.removeFromTop(15);
    for(int i=0;i<4;++i) {
        const float frac=i==0?0.f:i==1?0.4f:i==2?0.8f:1.f;
        const auto label=String(i==0?-60:i==1?-36:i==2?-12:0);
        auto x=labels.getX()+frac*(labels.getWidth()-28.f);
        text(g,label,{x,labels.getY(),28.f,15.f},10,look.ink(),i==3?Justification::centredRight:Justification::centredLeft);
    }
}
void EmberEditor::opticalMeter(Graphics& g,Rectangle<float> r) {
    g.setColour(look.cel?darkInk:Colour(0xff0b1115));g.fillRoundedRectangle(r.translated(2,2),5);
    g.setColour(look.cel?ivory:Colour(0xffd8bb79));g.fillRoundedRectangle(r,5);
    g.setColour(darkInk);g.drawRoundedRectangle(r,5,look.cel?2.5f:1.f);
    const float cx=r.getCentreX(), cy=r.getBottom()-22, radius=48;
    for(int i=0;i<=6;++i) {
        float a=-.90f+i*.30f;
        g.setColour(darkInk);g.drawLine(Line<float>(dialPoint(cx,cy,radius-3,a),dialPoint(cx,cy,radius+4,a)),1.6f);
        text(g,String(30-5*i),Rectangle<float>(dialPoint(cx,cy,radius+13,a).x-12,dialPoint(cx,cy,radius+13,a).y-6,24,12),9,darkInk,Justification::centred);
    }
    float a=.90f-1.80f*ember::clamp(gr/30.f,0.f,1.f);
    g.setColour(Colour(0xffab3738));
    g.drawLine(Line<float>({cx,cy},dialPoint(cx,cy,radius-3,a)),2.3f);
    text(g,"GAIN REDUCTION   "+String(gr,1)+" dB",r.withTrimmedTop(r.getHeight()-20),11,darkInk,Justification::centred,true);
}
void EmberEditor::paint(Graphics& g) {
    g.addTransform(AffineTransform::scale(float(getWidth())/W,float(getHeight())/H));
    const Rectangle<float> all(0,0,W,H);
    if(look.cel) {
        g.fillAll(Colour(0xffa9b5b1));
        g.setColour(darkInk);g.drawRect(all.reduced(3),4);
        g.setColour(Colour(0xffebe1c5));g.fillRect(Rectangle<float>(10,10,W-20,80));
        g.setColour(darkInk);g.drawRect(Rectangle<float>(10,10,W-20,80),2);
    } else {
        g.setGradientFill(ColourGradient(Colour(0xff40505c),0,0,Colour(0xff121c26),W,H,false));g.fillRect(all);
        g.setColour(Colour(0xff131c24));g.fillRect(Rectangle<float>(0,0,W,90));
        g.setColour(Colour(0xff63727b));g.drawHorizontalLine(89,0,W);
        for(int x:{10,W-10}) for(int y:{10,H-10}) {
            g.setColour(Colour(0xff6c7980));g.fillEllipse(x-4.f,y-4.f,8,8);
            g.setColour(Colour(0xff151b22));g.drawLine(float(x-2),float(y+2),float(x+2),float(y-2),1.4f);
        }
    }
    text(g,"HARMONIC PREAMP 70",{29,17,770,42},34,look.ink(),Justification::centredLeft,true);
    text(g,"ANALOG CHARACTER  /  FOUR-BAND EQ  /  OPTICAL DYNAMICS",{31,59,760,19},12,look.ink(),Justification::centredLeft);
    panel(g,{18,108,205,397},"PREAMP","CLASS-A CHARACTER");
    panel(g,{235,108,354,397},"EQUALIZER","PROPORTIONAL Q");
    panel(g,{601,108,254,397},"OPTO","PROGRAM-DEPENDENT");
    panel(g,{867,108,235,397},"HARMONICS","EVEN / ODD MATRIX");
    const char* bands[]{"LOW","LOW MID","HIGH MID","HIGH"};
    for(int i=0;i<4;++i) {
        text(g,bands[i],{247.f+83*i,159,78,18},11,look.ink(),Justification::centred,true);
        if(i>0) { g.setColour(look.ink().withAlpha(.2f));g.drawVerticalLine(240+83*i,159,445); }
    }
    text(g,"SHELF                 BELL                 BELL                 SHELF",{247,455,331,21},10,look.ink(),Justification::centred,true);
    text(g,"INPUT COLOR / TRIM",{29,455,182,22},10,look.ink(),Justification::centred,true);
    text(g,"COMPRESS (OFF)  /  LIMIT (ON)",{611,455,233,22},10,look.ink(),Justification::centred,true);
    text(g,"INDEPENDENT COLOR STAGE",{877,455,215,22},10,look.ink(),Justification::centred,true);
    panel(g,{18,520,1084,116},"","");
    meter(g,{270,539,255,86},in,"INPUT  "+String(juce::jmax(-90.f,in),1)+" dBFS");
    meter(g,{555,539,255,86},out,"OUTPUT  "+String(juce::jmax(-90.f,out),1)+" dBFS");
    opticalMeter(g,{844,533,244,93});
}
void EmberEditor::timerCallback() {
    if((processor.state.getRawParameterValue("theme")->load()>0.5f)!=lastCel) updateTheme();
    in=processor.inputMeter.load();out=processor.outputMeter.load();gr=processor.gainReduction.load();
    repaint(0,int(getHeight()*520.f/H),getWidth(),getHeight()-int(getHeight()*520.f/H));
}
