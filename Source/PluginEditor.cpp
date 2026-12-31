// SPDX-License-Identifier: AGPL-3.0-or-later
#include "PluginEditor.h"
#include "SasLogo.h"
#include "GainStep.h"
#include "PanelSwitch.h"
#include "ReferencePanel.h"
#include "BinaryData.h"
using namespace juce;
namespace {
constexpr int W=2140,H=820, extraEQ=320;
const Colour contour(0xff080808), whiteInk(0xfff0e9d8), darkInk(0xff251f19), gold(0xffffb938);
bool isEqBand(const String& n) {
    return n=="lf"||n=="lmf"||n=="hmf"||n=="hf"||n=="lg"||n=="lmg"||n=="hmg"||n=="hg";
}
void brushedPlate(Graphics& g,Rectangle<float> r,bool silver,int seed) {
    Graphics::ScopedSaveState save(g);g.reduceClipRegion(r.toNearestInt());
    const Colour light=silver?Colour(0xffd9cdb8):Colour(0xff303030);
    const Colour dark=silver?Colour(0xffb5a58e):Colour(0xff181818);
    g.setGradientFill(ColourGradient(light,r.getX(),r.getY(),dark,r.getRight(),r.getBottom(),false));g.fillRect(r);
    Random rng(seed);
    // Quiet horizontal machining grain, plus sparse wear only in the finish.
    for(int y=int(r.getY())+1;y<int(r.getBottom());++y) {
        const float amount=.014f+.055f*rng.nextFloat();
        g.setColour((rng.nextBool()?Colours::white:Colours::black).withAlpha(amount));
        const float x=r.getX()+rng.nextFloat()*r.getWidth()*.30f;
        g.drawHorizontalLine(y,x,r.getRight()-rng.nextFloat()*r.getWidth()*.17f);
    }
    for(int i=0;i<36;++i) {
        const float x=r.getX()+rng.nextFloat()*r.getWidth(),y=r.getY()+rng.nextFloat()*r.getHeight();
        const float len=3.f+rng.nextFloat()*20.f;
        g.setColour((silver?darkInk:Colours::white).withAlpha(.025f+.045f*rng.nextFloat()));
        g.drawLine(x,y,std::min(r.getRight(),x+len),y+.3f, .5f);
    }
    g.setColour((silver?Colours::white:Colour(0xff948776)).withAlpha(.36f));
    g.drawHorizontalLine(int(r.getY()+1),r.getX()+4,r.getRight()-4);
    g.drawVerticalLine(int(r.getX()+1),r.getY()+4,r.getBottom()-4);
}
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
Colour EmberEditor::PanelLook::panel() const { return cel?Colour(0xff0a2949):Colour(0xff282828); }
Colour EmberEditor::PanelLook::paper() const { return cel?Colour(0xff12253a):Colour(0xff191919); }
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
void EmberEditor::PanelLook::loadHardwareImages() {
    blackKnob=ImageCache::getFromMemory(BinaryData::output_knob_png,BinaryData::output_knob_pngSize);
    redKnob=ImageCache::getFromMemory(BinaryData::red_knob_png,BinaryData::red_knob_pngSize);
    silverKnob=ImageCache::getFromMemory(BinaryData::silver_knob_png,BinaryData::silver_knob_pngSize);
    reference=ImageCache::getFromMemory(BinaryData::approved_panel_png,BinaryData::approved_panel_pngSize);
    jassert(reference.isValid() && reference.getWidth()==hp70ref::width && reference.getHeight()==hp70ref::height);
    const auto rawReference=reference;
    const auto oliveEnamel=ImageCache::getFromMemory(BinaryData::harmonics_olive_enamel_png,
                                                     BinaryData::harmonics_olive_enamel_pngSize);
    jassert(oliveEnamel.isValid());
    reference=hp70ref::withHarmonicsPatina(rawReference,oliveEnamel);
    cleanReferenceMeter=hp70ref::clearNeedle(reference);
    largeSwitchSprites=hp70ref::makeLargeSwitchSprites(reference,rawReference);
}
void EmberEditor::PanelLook::drawRotarySlider(Graphics& g,int x,int y,int w,int h,float pos,float start,float end,Slider& slider) {
    const auto name=slider.getName();
    if(!cel) if(const auto* placement=hp70ref::knob(name)) {
        hp70ref::drawKnob(g,reference,*placement,pos);return;
    }
    const bool output=name=="output";
    const bool pre=name=="input"||name=="drive"||name=="preTrim";
    const bool signedDb=name=="input"||output||name=="preTrim"||name=="makeup"||
        name=="lg"||name=="lmg"||name=="hmg"||name=="hg";
    const auto legend=(!cel&&isEqBand(name))?darkInk:whiteInk;
    const float r=std::min(w,h)*(output?.36f:.316f),cx=x+w*.5f,cy=y+h*.52f;
    const auto angle=start+(end-start)*pos;
    auto scaleText=[signedDb](double v) {
        return std::abs(v)>=1000.0?String(v*.001,v==std::round(v/1000.0)*1000.0?0:1)+"k":
            (signedDb&&v>0?String("+")+String(roundToInt(v)):String(roundToInt(v)));
    };
    auto scaleMark=[&](double value,const String& label,bool marked) {
        const float a=start+(end-start)*float(slider.valueToProportionOfLength(value));
        auto p1=dialPoint(cx,cy,r+5,a),p2=dialPoint(cx,cy,r+(marked?10.f:8.f),a);
        g.setColour(legend);g.drawLine(Line<float>(p1,p2),marked?1.6f:1.f);
        if(label.isNotEmpty()){
            auto q=dialPoint(cx,cy,r+(output?23.f:15.f),a);
            drawText(g,label,{q.x-16,q.y-7,32,14},11.5f,legend,Justification::centred,true);
        }
    };
    // Symmetric printed markings and one-degree-of-freedom detents.
    // The host-attached range determines the pointer and the printed arc.
    if(output||name=="input") {
        for(int db=-24;db<=24;++db) {
            const bool label=db%(output?6:12)==0;
            if(!output&&db%3!=0)continue;
            scaleMark(double(db),label?scaleText(db):String(),label);
        }
    } else {
        for(int i=1;i<8;++i) {
            if(i==4)continue;
            scaleMark(slider.proportionOfLengthToValue(double(i)/8.0),{},false);
        }
        const double lo=slider.getMinimum(),hi=slider.getMaximum();
        scaleMark(lo,scaleText(lo),true);
        if(signedDb)scaleMark(0.,"0",true);
        else {const double v=slider.proportionOfLengthToValue(.5);scaleMark(v,scaleText(v),true);}
        scaleMark(hi,scaleText(hi),true);
    }
    const auto skirt=Rectangle<float>(cx-r,cy-r,2*r,2*r);
    const auto& asset=pre?redKnob:(output?blackKnob:silverKnob);
    if(!cel&&asset.isValid()) {
        for(int i=0;i<6;++i) {
            g.setColour(Colours::black.withAlpha(.08f));
            g.fillEllipse(skirt.expanded(i*.7f).translated(1.7f+i*.55f,4.f+i*.55f));
        }
        // Physical 3D body remains lit from one direction. The unique position
        // indicator rotates with the host's current parameter value.
        g.setImageResamplingQuality(Graphics::highResamplingQuality);
        g.drawImage(asset,Rectangle<float>(cx-r*1.18f,cy-r*1.18f,r*2.36f,r*2.36f));
    } else {
        g.setColour(Colours::black.withAlpha(.52f));g.fillEllipse(skirt.translated(3,5));
        g.setColour(Colour(0xff141414));g.fillEllipse(skirt);
        auto top=scallops(cx,cy,r*.96f,pre?10:12,angle,.07f);
        const auto base=pre?Colour(0xff922b32):Colour(0xff202020);
        g.setGradientFill(ColourGradient(base.brighter(.7f),cx-r,cy-r,base.darker(.7f),cx+r,cy+r,false));g.fillPath(top);
        g.setColour(contour);g.strokePath(top,PathStrokeType(cel?3.2f:1.2f));
        if(!pre&&!output)steelCap(g,cx,cy,r*.57f,cel,0.f);
    }
    // Output uses ONE long radial ivory line on black, without a cap or wing.
    const float inner=output?.12f:pre?.43f:.69f;
    const float outer=output?.86f:.91f;
    const auto p1=dialPoint(cx,cy,r*inner,angle),p2=dialPoint(cx,cy,r*outer,angle);
    g.setColour(Colour(0xff1a1713));g.drawLine(Line<float>(p1,p2),output?3.8f:3.f);
    g.setColour(whiteInk);g.drawLine(Line<float>(p1,p2),output?2.5f:1.9f);
    if(slider.isMouseOverOrDragging()){g.setColour(legend.withAlpha(.5f));g.drawEllipse(skirt.expanded(1),1.2f);}
}
void EmberEditor::PanelLook::drawLinearSlider(Graphics& g,int x,int y,int w,int h,float pos,float minPos,float maxPos,const Slider::SliderStyle style,Slider& slider) {
    if(slider.getName()!="meterMode") {LookAndFeel_V4::drawLinearSlider(g,x,y,w,h,pos,minPos,maxPos,style,slider);return;}
    if(!cel){hp70ref::drawSelector(g,reference,int(slider.getValue()));return;}
    auto body=Rectangle<float>(float(x+4),float(y+17),float(w-8),float(h-19));
    g.setColour(contour);g.fillRoundedRectangle(body,5);
    g.setColour(Colour(0xff3f4750));g.drawRoundedRectangle(body.reduced(2),3,1.3f);
    const char* labels[]{"OUT","IN","GR"};
    const float left=float(x+25),right=float(x+w-25),cy=body.getCentreY();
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
namespace {
void pilotLamp(Graphics& g,float x,float y,bool on) {
    auto lamp=Rectangle<float>(x-6.5f,y-6.5f,13,13);
    if(on) {
        g.setGradientFill(ColourGradient(Colour(0xff47ef75).withAlpha(.28f),x,y,
                          Colours::transparentBlack,x+16,y,true));
        g.fillEllipse(lamp.expanded(11));
    }
    g.setColour(contour);g.fillEllipse(lamp.expanded(3));
    g.setGradientFill(ColourGradient(Colour(0xffc7bca9),x-7,y-7,Colour(0xff403c34),x+7,y+7,false));
    g.fillEllipse(lamp.expanded(1.7f));
    g.setGradientFill(ColourGradient(on?Colour(0xffd5ffc9):Colour(0xff32463a),x-3,y-4,
                      on?Colour(0xff159447):Colour(0xff121d16),x+5,y+5,false));
    g.fillEllipse(lamp);
    g.setColour(contour);g.drawEllipse(lamp,1.f);
}
}
void EmberEditor::PanelLook::drawToggleButton(Graphics& g,ToggleButton& b,bool hover,bool) {
    const auto bounds=b.getLocalBounds().toFloat();const bool active=b.getToggleState();
    const auto name=b.getName();
    if(!cel) if(const auto* placement=hp70ref::sw(name)){
        hp70ref::drawSwitch(g,reference,largeSwitchSprites,*placement,active,eqEnabled);return;
    }
    const auto spec=ember::panelSwitch(name.toRawUTF8(),active,eqEnabled);
    if(spec.axis==ember::SwitchAxis::horizontal) {
        const float cx=bounds.getCentreX()-(spec.hasLamp?7.f:0.f),cy=bounds.getCentreY()+5.f,radius=14.f;
        auto flange=Rectangle<float>(cx-radius,cy-radius,2*radius,2*radius);
        g.setColour(Colours::black.withAlpha(.7f));g.fillEllipse(flange.translated(3,4).expanded(1));
        g.setGradientFill(ColourGradient(Colour(0xffdfd1af),cx-12,cy-12,Colour(0xff574c3b),cx+12,cy+12,false));
        g.fillEllipse(flange);g.setColour(contour);g.drawEllipse(flange,1.3f);
        g.setColour(Colour(0xffb5a68e));g.drawEllipse(flange.reduced(3),2);
        g.setColour(Colour(0xff26221d));g.fillEllipse(flange.reduced(6));
        const bool right=!spec.firstSelected;
        const float tx=cx+(right?13.f:-13.f),ty=cy;
        g.setColour(contour);g.drawLine(cx,cy,tx,ty,10);
        g.setGradientFill(ColourGradient(Colour(0xffeee6d4),cx,cy-4,Colour(0xff816f54),cx,cy+4,false));
        g.drawLine(cx,cy,tx,ty,7);g.fillEllipse(tx-4,ty-4,8,8);
        g.setColour(Colour(0xfff9f0d7));g.fillEllipse(tx-2,ty-3,3,3);
        drawText(g,spec.first,{cx-43,cy-36,42,15},11.f,whiteInk,Justification::centred,true);
        drawText(g,spec.second,{cx+1,cy-36,42,15},11.f,whiteInk,Justification::centred,true);
        if(spec.hasLamp)pilotLamp(g,cx+39,cy+3,spec.lampOn);
        if(hover){g.setColour(whiteInk.withAlpha(.55f));g.drawEllipse(flange.expanded(2),1);}
        return;
    }
    if(spec.axis==ember::SwitchAxis::push) {
        const float cx=bounds.getCentreX(),cy=bounds.getCentreY()+3.f;
        auto btn=Rectangle<float>(cx-18,cy-18,36,36);
        g.setColour(contour);g.fillEllipse(btn.expanded(3).translated(4,5));
        g.setColour(Colour(0xffb39467));g.fillEllipse(btn.expanded(2));
        g.setColour(contour);g.drawEllipse(btn.expanded(2),3);
        g.setColour(active?Colour(0xfffca51b):Colour(0xff303840));g.fillEllipse(btn.reduced(5));
        g.setColour(active?Colour(0xffffe0a1):Colour(0xff68737c));g.fillEllipse(btn.reduced(10).translated(-2,-2));
        g.setColour(contour);g.drawEllipse(btn.reduced(5),2);
        pilotLamp(g,cx+35,cy,spec.lampOn);
        drawText(g,"AGC",bounds.withHeight(18),13,whiteInk,Justification::centred,true);
        drawText(g,spec.firstSelected?spec.first:spec.second,{cx-25,cy+21,50,13},10.5f,whiteInk,Justification::centred,true);
        if(hover){g.setColour(whiteInk);g.drawEllipse(btn.expanded(3),1.2f);}
        return;
    }
    const bool up=spec.firstSelected;
    const float cx=bounds.getCentreX()-9.f,cy=bounds.getCentreY(),r=13.f;
    const auto flange=Rectangle<float>(cx-r,cy-r,r*2,r*2);
    if(spec.hasLamp)pilotLamp(g,cx+29,cy,spec.lampOn);
    g.setColour(contour);g.fillEllipse(flange.translated(5,7).expanded(2));
    g.setColour(Colour(0xffb28c55));g.fillEllipse(flange.expanded(1));g.setColour(contour);g.drawEllipse(flange.expanded(1),3);
    g.setColour(Colour(0xffe8c690));g.fillEllipse(flange.reduced(3));g.setColour(contour);g.drawEllipse(flange.reduced(3),2);
    g.setColour(Colour(0xff20242c));g.fillEllipse(flange.reduced(7));
    const float ty=cy+(up?-15.f:15.f);
    g.setColour(contour);g.drawLine(cx,cy,cx,ty,13);g.fillEllipse(cx-7,ty-7,14,14);
    g.setColour(Colour(0xffb6a48a));g.drawLine(cx,cy,cx,ty,8);
    g.setColour(Colour(0xfff4e3bf));g.fillEllipse(cx-5,ty-5,10,10);
    drawText(g,spec.first,{cx-30,cy-29.f,60,12},10.2f,whiteInk,Justification::centred,true);
    drawText(g,spec.second,{cx-30,cy+21.f,60,12},10.2f,whiteInk,Justification::centred,true);
    if(hover){g.setColour(whiteInk.withAlpha(.55f));g.drawEllipse(flange.expanded(3),1.3f);}
}
// Keep the host range untouched, but make the engraved 0 dB position of
// the asymmetrical -12/+24 dB makeup dial physically the centre.
double EmberEditor::HardwareSlider::valueToProportionOfLength(double v) {
    if(referenceStyle&&getName()=="makeup")return v<=0.?0.5*(v+12.)/12.:0.5+0.5*v/24.;
    return Slider::valueToProportionOfLength(v);
}
double EmberEditor::HardwareSlider::proportionOfLengthToValue(double p) {
    if(referenceStyle&&getName()=="makeup")return p<=.5?-12.+24.*p:48.*(p-.5);
    return Slider::proportionOfLengthToValue(p);
}
void EmberEditor::HardwareSlider::mouseDown(const MouseEvent& e) {
    if(referenceStyle&&e.mods.isPopupMenu()) {
        auto* dialog=new AlertWindow(getName(),"Enter exact value (right-click a knob)",MessageBoxIconType::NoIcon);
        dialog->addTextEditor("value",getTextFromValue(getValue()),"Value");
        dialog->addButton("OK",1,KeyPress(KeyPress::returnKey));
        dialog->addButton("Cancel",0,KeyPress(KeyPress::escapeKey));
        Component::SafePointer<HardwareSlider> safe(this);
        dialog->enterModalState(true,ModalCallbackFunction::create([safe,dialog](int result){
            if(result==1&&safe!=nullptr) {
                const auto v=safe->getValueFromText(dialog->getTextEditorContents("value"));
                Slider::ScopedDragNotification gesture(*safe);
                safe->setValue(v,sendNotificationSync);
            }
        }),true);
        return;
    }
    Slider::mouseDown(e);
}
void EmberEditor::MeterSlider::choose(int x) {
    const auto v=x<getWidth()/3?2:x<2*getWidth()/3?1:0;
    if(v!=getValue()){Slider::ScopedDragNotification gesture(*this);setValue(v,sendNotificationSync);}
}
void EmberEditor::MeterSlider::mouseDown(const MouseEvent& e) {
    if(referenceStyle){grabKeyboardFocus();choose(e.x);}else Slider::mouseDown(e);
}
void EmberEditor::MeterSlider::mouseDrag(const MouseEvent& e) {
    if(referenceStyle)choose(e.x);else Slider::mouseDrag(e);
}
void EmberEditor::MeterSlider::mouseUp(const MouseEvent& e) {
    if(!referenceStyle)Slider::mouseUp(e);
}
bool EmberEditor::MeterSlider::keyPressed(const KeyPress& k) {
    if(referenceStyle&&(k.getKeyCode()==KeyPress::leftKey||k.getKeyCode()==KeyPress::rightKey)){
        const auto v=jlimit(0.,2.,getValue()+(k.getKeyCode()==KeyPress::leftKey?1.:-1.));
        if(v!=getValue()){Slider::ScopedDragNotification gesture(*this);setValue(v,sendNotificationSync);}
        return true;
    }
    return Slider::keyPressed(k);
}
double EmberEditor::HardwareSlider::snapValue(double attempted,DragMode mode) {
    if(isGain() && mode!=notDragging)
        return ember::gainDetent(0.,attempted,1.,getMinimum(),getMaximum());
    // Direct numeric entry and host automation retain their original resolution.
    return Slider::snapValue(attempted,mode);
}
void EmberEditor::HardwareSlider::nudge(int direction) {
    const auto next=ember::gainIncrement(std::round(getValue()),direction,1.,getMinimum(),getMaximum());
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
    look.loadHardwareImages();setLookAndFeel(&look); addAndMakeVisible(controls);
    controls.setInterceptsMouseClicks(false,true);
    addKnob("input","INPUT GAIN"," dB",{74,100,142,170});
    addKnob("drive","DRIVE"," %",{74,286,142,170});
    addKnob("preTrim","TRIM"," dB",{74,472,142,170});
    const char* freq[]{"lf","lmf","hmf","hf"},*gain[]{"lg","lmg","hmg","hg"};
    for(int i=0;i<4;++i) {
        addKnob(freq[i],"FREQ"," Hz",{327+238*i,140,166,166});
        addKnob(gain[i],"GAIN"," dB",{327+238*i,323,166,166});
    }
    addKnob("hpFreq","CUTOFF"," Hz",{365,558,166,148});
    addKnob("lpFreq","CUTOFF"," Hz",{986,558,166,148});
    addSwitch("hpOn","HPF",{292,590,68,85});
    addSwitch("lpOn","LPF",{1160,590,68,85});
    addKnob("reduction","REDUCTION"," %",{975+extraEQ,100,144,170});
    addKnob("makeup","MAKEUP"," dB",{975+extraEQ,285,144,170});
    addKnob("sc","SC FILTER"," Hz",{975+extraEQ,470,144,157});
    addSwitch("limit","COMP / LIMIT",{936+extraEQ,645,105,73});
    addSwitch("compOn","COMP",{1053+extraEQ,645,108,73});
    addKnob("even","EVEN / H2"," %",{1207+extraEQ,100,148,170});
    addKnob("odd","ODD / H3"," %",{1207+extraEQ,286,148,170});
    addKnob("harmonic","BLEND"," %",{1207+extraEQ,472,148,170});
    addKnob("mix","WET MIX"," %",{1415+extraEQ,626,122,108});
    addKnob("output","OUTPUT"," dB",{1451+extraEQ,318,286,300});
    addSwitch("preOn","PREAMP",{83,650,124,80});
    addSwitch("eqOn","EQ",{709,590,86,85});
    addSwitch("harmOn","HARM",{1219+extraEQ,650,124,80});
    addSwitch("bypass","BYPASS",{1669+extraEQ,629,118,94});
    addSwitch("agc","AGC",{1545+extraEQ,633,110,75});
    theme.addItem("Hardware",1);theme.addItem("Cel Shading",2);
    controls.addAndMakeVisible(theme);theme.setBounds(W-202,765,146,30);
    themeAttachment=std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment>(p.state,"theme",theme);
    theme.onChange=[this]{updateTheme();};
    meterMode.setName("meterMode");meterMode.setSliderStyle(Slider::LinearHorizontal);
    meterMode.setTextBoxStyle(Slider::NoTextBox,false,0,0);
    meterMode.setSliderSnapsToMousePosition(true);
    meterMode.setTooltip("Select moving-coil meter source: GR, IN or OUT");
    meterMode.setWantsKeyboardFocus(true);
    controls.addAndMakeVisible(meterMode);meterMode.setBounds(1498+extraEQ,244,198,39);
    meterAttachment=std::make_unique<AudioProcessorValueTreeState::SliderAttachment>(p.state,"meterMode",meterMode);
    if(auto xml=parseXML(sasLogoSvg)) logo=Drawable::createFromSVG(*xml);
    updateTheme();setResizable(true,false);setResizeLimits(1024,394,3072,1182);
    if(auto* c=getConstrainer())c->setFixedAspectRatio(double(hp70ref::width)/hp70ref::height);
    setSize(hp70ref::width,hp70ref::height);timerCallback();startTimerHz(30);
}
EmberEditor::~EmberEditor() {stopTimer();theme.onChange=nullptr;setLookAndFeel(nullptr);}
void EmberEditor::addKnob(const char* id,const char* caption,const char* suffix,Rectangle<int> r) {
    r.translate(0,-12);
    auto k=std::make_unique<Knob>();
    k->slider.setName(id);k->slider.setWantsKeyboardFocus(true);k->slider.setSliderStyle(Slider::RotaryHorizontalVerticalDrag);
    k->slider.setRotaryParameters(1.25f*MathConstants<float>::pi,2.75f*MathConstants<float>::pi,true);
    k->slider.setTextBoxStyle(Slider::TextBoxBelow,false,r.getWidth()-14,19);
    k->slider.setTextValueSuffix(suffix);
    k->slider.setTooltip(String(caption)+(String(id)=="input"||String(id)=="output"?" — 1 dB detents; right-click to enter an exact value":" — drag; right-click to enter an exact value"));
    if(auto* param=processor.state.getParameter(id))k->slider.setDoubleClickReturnValue(true,param->convertFrom0to1(param->getDefaultValue()));
    k->label.setText(caption,dontSendNotification);k->label.setJustificationType(Justification::centred);
    k->label.setFont(Font(FontOptions("Arial",13.f,Font::bold).withHorizontalScale(.92f)));k->label.setBounds(r.removeFromBottom(20));
    k->slider.setBounds(r);k->legacyLabel=k->label.getBounds();k->legacySlider=r;
    controls.addAndMakeVisible(k->label);controls.addAndMakeVisible(k->slider);
    k->attachment=std::make_unique<AudioProcessorValueTreeState::SliderAttachment>(processor.state,id,k->slider);
    knobs.push_back(std::move(k));
}
void EmberEditor::addSwitch(const char* id,const char* caption,Rectangle<int> r) {
    r.translate(0,-12);
    auto s=std::make_unique<Switch>();
    s->button.setName(id);s->button.setButtonText(caption);s->button.setTooltip(String(id)=="bypass"?"IN: processing active (green); BYPASS: dry signal (lamp off)":processor.state.getParameter(id)->getName(64));
    s->button.setBounds(r);s->legacyBounds=r;controls.addAndMakeVisible(s->button);
    s->attachment=std::make_unique<AudioProcessorValueTreeState::ButtonAttachment>(processor.state,id,s->button);
    switches.push_back(std::move(s));
}
void EmberEditor::updateTheme() {
    look.eqEnabled=processor.state.getRawParameterValue("eqOn")->load()>0.5f;
    look.cel=processor.state.getRawParameterValue("theme")->load()>0.5f;lastCel=look.cel;look.applyColours();
    for(auto& k:knobs) {
        const auto legend=(!look.cel&&isEqBand(k->slider.getName()))?darkInk:whiteInk;
        k->label.setColour(Label::textColourId,legend);
        k->slider.setColour(Slider::textBoxTextColourId,legend);
        k->slider.setColour(Slider::textBoxBackgroundColourId,Colours::transparentBlack);
        k->slider.setColour(Slider::textBoxOutlineColourId,Colours::transparentBlack);k->slider.repaint();
    }
    for(auto* combo:{&theme}) {combo->setColour(ComboBox::backgroundColourId,look.paper());combo->setColour(ComboBox::textColourId,whiteInk);
        combo->setColour(ComboBox::outlineColourId,Colour(0xff7c92a5));combo->setColour(ComboBox::arrowColourId,whiteInk);}
    meterMode.repaint();
    for(auto& s:switches)s->button.repaint();
    staticPanel=Image();layoutControls();resized();repaint();
}
void EmberEditor::layoutControls() {
    const bool ref=!look.cel;
    const auto twoPi=MathConstants<float>::twoPi;
    for(auto& k:knobs) {
        k->slider.referenceStyle=ref;
        k->label.setVisible(!ref);
        k->slider.setPopupDisplayEnabled(ref,ref,this);
        if(ref) {
            if(auto* where=hp70ref::knob(k->slider.getName())) {
                k->slider.setBounds(where->bounds());
                const auto halfArc=where->sweep*MathConstants<float>::pi/180.f;
                k->slider.setRotaryParameters(twoPi-halfArc,twoPi+halfArc,true);
                k->slider.setTextBoxStyle(Slider::NoTextBox,false,0,0);
            }
        } else {
            k->slider.setTextBoxStyle(Slider::TextBoxBelow,false,k->legacySlider.getWidth()-14,19);
            k->slider.setBounds(k->legacySlider);k->label.setBounds(k->legacyLabel);
            k->slider.setRotaryParameters(1.25f*MathConstants<float>::pi,2.75f*MathConstants<float>::pi,true);
        }
    }
    for(auto& s:switches) {
        if(auto* where=hp70ref::sw(s->button.getName()))
            s->button.setBounds(ref?where->bounds():s->legacyBounds);
    }
    theme.setVisible(!ref);
    meterMode.referenceStyle=ref;
    meterMode.setBounds(ref?hp70ref::meterSelectorBounds():Rectangle<int>(1498+extraEQ,244,198,39));
}
void EmberEditor::resized() {
    staticPanel=Image();
    const auto w=look.cel?W:hp70ref::width,h=look.cel?H:hp70ref::height;
    if(getWidth()<=0||getHeight()<=0)return;
    controls.setTransform(AffineTransform());controls.setBounds(0,0,w,h);
    controls.setTransform(AffineTransform::scale(float(getWidth())/w,float(getHeight())/h));
}
void EmberEditor::mouseDown(const MouseEvent& e) {
    if(!e.mods.isPopupMenu())return;
    PopupMenu menu;menu.addItem(1,"Hardware — approved panel",true,!look.cel);
    menu.addItem(2,"Cel Shading — legacy panel",true,look.cel);
    Component::SafePointer<EmberEditor> safe(this);
    menu.showMenuAsync(PopupMenu::Options().withTargetComponent(this),[safe](int result){
        if(safe!=nullptr&&result>0)safe->theme.setSelectedId(result,sendNotificationSync);
    });
}
void EmberEditor::panel(Graphics& g,Rectangle<float> r,const String& title,const String&) {
    g.setColour(contour);g.fillRoundedRectangle(r.expanded(1),5);
    const bool silver=!look.cel&&title=="EQ";
    if(look.cel) {g.setColour(Colour(0xff0a2747));g.fillRoundedRectangle(r,4);}
    else {
        brushedPlate(g,r,false,int(r.getX())+70);
        if(silver)brushedPlate(g,r.withHeight(510-r.getY()),true,712);
    }
    g.setColour(contour);g.drawRoundedRectangle(r,4,look.cel?4.7f:1.5f);
    const auto legend=silver?darkInk:whiteInk;
    drawText(g,title,r.withHeight(38).reduced(18,0),20,legend,Justification::centred,true);
    g.setColour(legend.withAlpha(.75f));g.drawHorizontalLine(int(r.getY()+40),r.getX()+18,r.getRight()-18);
    for(float x:{r.getX()+13,r.getRight()-13})for(float y:{r.getY()+13,r.getBottom()-13})screw(g,x,y,5.7f,look.cel);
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
    const auto face=bezel.reduced(15,13);
    const float cx=face.getCentreX(),cy=face.getCentreY(),radius=face.getHeight()*.75f;
    g.setColour(Colour(0xff070e16));g.fillRoundedRectangle(face.expanded(4),8);
    g.setGradientFill(ColourGradient(Colour(0xff39784b),cx,face.getY(),Colour(0xffc1f3a5),cx,face.getBottom(),false));
    g.fillRoundedRectangle(face,7);
    g.setColour(Colour(0xff9cdb95));g.drawRoundedRectangle(face.reduced(1),6,1.5f);
    const float pivot=face.getBottom()-12,arcR=radius;
    const Colour tickColour(0xff152518),red(0xff962327);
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
    drawText(g,grMode?"GR":"VU",{cx-40,cy+1,80,30},22,tickColour,Justification::centred,true);
    auto a=angleFor(grMode?gr:(meterSource==1?vuIn:vuOut));
    g.setColour(Colour(0xff5d2527));g.drawLine(Line<float>({cx,pivot},dialPoint(cx,pivot,arcR-1,a)),1.9f);
    auto hub=Rectangle<float>(cx-7,pivot-7,14,14);g.setColour(contour);g.fillEllipse(hub);
    steelCap(g,cx,pivot,5.2f,look.cel,0);
    if(!look.cel){g.setColour(Colours::white.withAlpha(.13f));g.drawRoundedRectangle(face.reduced(4),6,2);}
    drawText(g,grMode?String(gr,1)+" dB":String(meterSource==1?vuIn:vuOut,1)+" VU",{cx-67,cy+29,134,14},10.2f,tickColour,Justification::centred,true);
}
namespace {
void responseGlyph(Graphics& g,Rectangle<float> r,int type,Colour legend) {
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
    g.setColour(legend);g.strokePath(p,PathStrokeType(2.5f,PathStrokeType::curved,PathStrokeType::rounded));
}
}
void EmberEditor::drawStaticPanel(Graphics& g) {
    const Rectangle<float> all(0,0,W,H);
    if(look.cel)g.fillAll(Colour(0xff082442));
    else brushedPlate(g,all,false,70);
    g.setColour(contour);g.drawRoundedRectangle(all.reduced(4),5,5);
    panel(g,{30,14,226,716},"PREAMP",{});
    panel(g,{264,14,658+extraEQ,716},"EQ",{});
    panel(g,{930+extraEQ,14,234,716},"COMP",{});
    panel(g,{1172+extraEQ,14,218,716},"HARMONICS",{});
    panel(g,{1398+extraEQ,14,392,716},"MASTER",{});
    const auto eqInk=look.cel?whiteInk:darkInk;
    const int glyphs[]{1,2,2,3};
    for(int i=0;i<4;++i) {
        responseGlyph(g,{383.f+238*i,79,54,30},glyphs[i],eqInk);
        if(i>0){g.setColour(eqInk.withAlpha(.42f));g.drawVerticalLine(291+238*i,66,499);}
    }
    g.setColour(contour);g.drawHorizontalLine(510,278,1228);
    responseGlyph(g,{303,521,38,18},0,whiteInk);
    responseGlyph(g,{1151,521,38,18},4,whiteInk);
    drawText(g,"HPF  12 dB/OCT",{350,519,150,22},12,whiteInk,Justification::centred,true);
    drawText(g,"LPF  12 dB/OCT",{982,519,150,22},12,whiteInk,Justification::centred,true);
    drawText(g,"EQ",{706,534,92,22},13,whiteInk,Justification::centred,true);
    g.setColour(contour);g.drawHorizontalLine(736,15,W-15);
    g.setColour(whiteInk.withAlpha(.7f));g.drawHorizontalLine(777,55,982);g.drawHorizontalLine(777,1158,1870);
    if(logo)logo->drawWithin(g,{1008,744,124,66},RectanglePlacement::centred,1.f);
}
void EmberEditor::paint(Graphics& g) {
    if(getWidth()<=0||getHeight()<=0)return;
    if(!look.cel&&look.reference.isValid()){
        g.addTransform(AffineTransform::scale(float(getWidth())/hp70ref::width,float(getHeight())/hp70ref::height));
        g.setImageResamplingQuality(Graphics::highResamplingQuality);
        g.drawImageAt(look.reference,0,0);
        hp70ref::drawMasterLegend(g,look.reference);
        const auto mode=int(processor.state.getRawParameterValue("meterMode")->load());
        hp70ref::drawMeter(g,look.cleanReferenceMeter,mode==1?vuIn:vuOut,gr,mode);
        return;
    }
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
    opticalMeter(g,{1424+extraEQ,61,340,178});
    drawText(g,"IN "+String(jmax(-90.f,in),1)+" dBFS   OUT "+String(jmax(-90.f,out),1)+" dBFS",{1424+extraEQ,287,340,19},10.6f,whiteInk,Justification::centred);
    // A parameter may be changed while the transport is stopped; do not show
    // stale LEARN/trim from the last audio block while the AGC lamp is off.
    const bool agcEnabled=processor.state.getRawParameterValue("agc")->load()>0.5f;
    const bool agcBypassed=processor.state.getRawParameterValue("bypass")->load()>0.5f || processor.agcHostBypassed.load();
    const String agcStatus=!agcEnabled?"OFF":agcBypassed?"PAUSE":processor.agcLearning.load()?"LEARN":String(processor.agcCompensation.load(),1)+" dB";
    drawText(g,agcStatus,{1540+extraEQ,707,120,15},10.2f,whiteInk,Justification::centred,true);
 }
void EmberEditor::timerCallback() {
    if((processor.state.getRawParameterValue("theme")->load()>0.5f)!=lastCel)updateTheme();
    const bool enabled=processor.state.getRawParameterValue("eqOn")->load()>0.5f;
    if(enabled!=look.eqEnabled){look.eqEnabled=enabled;for(auto& sw:switches)sw->button.repaint();}
    in=processor.inputMeter.load();out=processor.outputMeter.load();gr=processor.gainReduction.load();
    vuIn=processor.inputVU.load();vuOut=processor.outputVU.load();
    meterSource=int(processor.state.getRawParameterValue("meterMode")->load());
    for(auto& sw:switches)if(sw->button.getName()=="agc") {
        const bool active=processor.state.getRawParameterValue("agc")->load()>.5f;
        const bool bypass=processor.state.getRawParameterValue("bypass")->load()>.5f||processor.agcHostBypassed.load();
        sw->button.setTooltip(!active?"AGC: OFF":bypass?"AGC: PAUSE":processor.agcLearning.load()?"AGC: LEARN":"AGC: "+String(processor.agcCompensation.load(),1)+" dB");
    }
    if(!look.cel)repaint(int(getWidth()*1280.f/hp70ref::width),int(getHeight()*54.f/hp70ref::height),int(getWidth()*216.f/hp70ref::width)+2,int(getHeight()*108.f/hp70ref::height)+2);
    else repaint(int(getWidth()*(1398.f+extraEQ)/W),int(getHeight()*60.f/H),int(getWidth()*392.f/W)+2,int(getHeight()*670.f/H));
}


