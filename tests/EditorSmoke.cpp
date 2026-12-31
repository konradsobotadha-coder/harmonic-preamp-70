// SPDX-License-Identifier: AGPL-3.0-or-later
#include "PluginProcessor.h"
#include "PanelSwitch.h"
#include "ReferencePanel.h"
#include "BinaryData.h"
#include <iostream>
#include <memory>
#include <cmath>

namespace {
int failures=0;
void check(bool good,const juce::String& text) {
    std::cout<<(good?"PASS ":"FAIL ")<<text.toStdString()<<std::endl;
    if(!good)++failures;
}
juce::Component* find(juce::Component& root,const juce::String& name) {
    if(root.getName()==name)return &root;
    for(int i=0;i<root.getNumChildComponents();++i)
        if(auto* c=find(*root.getChildComponent(i),name))return c;
    return nullptr;
}
void set(EmberProcessor& p,const char* id,float raw) {
    if(auto* param=p.state.getParameter(id))param->setValueNotifyingHost(param->convertTo0to1(raw));
}
void snapshot(const juce::Image& image,const char* filename) {
    auto dir=juce::File::getCurrentWorkingDirectory().getChildFile("validation");
    auto result=dir.createDirectory();
    check(result.wasOk(),"Snapshot output directory");
    auto destination=dir.getChildFile(filename);
    if(destination.existsAsFile())destination.deleteFile();
    juce::FileOutputStream stream(destination);
    check(image.isValid() && stream.openedOk() &&
          juce::PNGImageFormat().writeImageToStream(image,stream),
          juce::String("Native editor PNG: ")+filename);
}
void layout(juce::Component& editor) {
    auto* input=find(editor,"input");
    auto* root=input?input->getParentComponent():nullptr;
    check(root!=nullptr,"Editor control container present");
    if(!root)return;
    for(int i=0;i<root->getNumChildComponents();++i) {
        auto* child=root->getChildComponent(i);
        if(!child->isVisible())continue;
        check(root->getLocalBounds().contains(child->getBounds()),
              juce::String("Inside approved panel: ")+child->getName());
        for(int j=i+1;j<root->getNumChildComponents();++j) {
            auto* other=root->getChildComponent(j);
            if(other->isVisible()&&child->getBounds().intersects(other->getBounds()))
                check(false,juce::String("Overlapping controls: ")+child->getName()+" / "+other->getName());
        }
    }
    for(const auto& k:hp70ref::knobs) {
        auto* slider=dynamic_cast<juce::Slider*>(find(editor,k.id));
        check(slider&&slider->getBounds()==k.bounds(),juce::String("Photograph knob alignment: ")+k.id);
    }
    for(const auto& s:hp70ref::switches) {
        auto* b=dynamic_cast<juce::ToggleButton*>(find(editor,s.id));
        check(b&&b->getBounds()==s.bounds(),juce::String("Independent switch socket: ")+s.id);
    }
    auto* limit=find(editor,"limit"),*comp=find(editor,"compOn");
    check(limit&&comp&&!limit->getBounds().intersects(comp->getBounds()),"Separate COMP/LIMIT and COMP ON/OFF");
    auto* meter=find(editor,"meterMode");
    check(meter&&meter->getBounds()==hp70ref::meterSelectorBounds(),"Meter switch aligned to GR/IN/OUT");
}
void compareStatic(const juce::Image& image) {
    const auto ref=juce::ImageCache::getFromMemory(BinaryData::approved_panel_png,BinaryData::approved_panel_pngSize);
    check(ref.isValid()&&image.getWidth()==hp70ref::width&&image.getHeight()==hp70ref::height,
         "Original approved image dimensions");
    if(!ref.isValid()||!image.isValid())return;
    const auto texture=juce::ImageCache::getFromMemory(BinaryData::harmonics_olive_enamel_png,
        BinaryData::harmonics_olive_enamel_pngSize);
    check(texture.isValid() && texture.getWidth()==hp70ref::harmonicsWidth &&
          texture.getHeight()==hp70ref::harmonicsHeight,"Approved olive-enamel texture dimensions");
    if(!texture.isValid())return;
    const auto expected=hp70ref::withHarmonicsPatina(ref,texture);
    const auto distance=[](juce::Colour a,juce::Colour b) {
        return std::max({std::abs(int(a.getRed())-int(b.getRed())),
            std::abs(int(a.getGreen())-int(b.getGreen())),std::abs(int(a.getBlue())-int(b.getBlue()))});
    };
    int changed=0,protectedChanges=0,outsideChanges=0,peak=0,protectedNativeMismatch=0,inkCore=0;
    for(int y=0;y<hp70ref::height;++y)for(int x=0;x<hp70ref::width;++x) {
        const auto src=ref.getPixelAt(x,y);
        const auto worn=expected.getPixelAt(x,y);
        const hp70ref::FinishRGB rgb{float(src.getRed()),float(src.getGreen()),float(src.getBlue())};
        const bool plate=hp70ref::isHarmonicsPlate(x,y);
        const bool protectedPixel=hp70ref::isHarmonicsProtectedPixel(x,y,rgb);
        if(plate && hp70ref::isHarmonicsInkCore(x,y,rgb))++inkCore;
        if(src!=worn) {
            ++changed;
            peak=std::max(peak,distance(src,worn));
            if(protectedPixel)++protectedChanges;
            if(!plate)++outsideChanges;
        }
        // Every protected non-moving HARMONICS pixel, including original
        // bright ink and stationary hardware, must match the photograph.
        if(plate&&protectedPixel&&!hp70ref::isDynamic(x,y)
           &&distance(src,image.getPixelAt(x,y))>2)++protectedNativeMismatch;
    }
    std::cout<<"HARMONICS olive enamel: "<<changed<<" altered plate pixels; maximum channel delta "<<peak
             <<"; outside module "<<outsideChanges<<"; protected "<<protectedChanges
             <<"; original ink core pixels "<<inkCore
             <<"; native protected mismatches "<<protectedNativeMismatch<<"\n";
    check(changed>=75000&&changed<=105000&&inkCore>=1400,"Approved olive enamel covers the faceplate beneath original ink");
    check(outsideChanges==0 && protectedChanges==0,
          "Only HARMONICS plate altered; original ink cores, hardware and all other modules untouched");
    check(protectedNativeMismatch==0,"All protected HARMONICS static pixels match original in native render");
    int count=0,matches=0;
    for(int y=3;y<hp70ref::height-3;y+=3)for(int x=3;x<hp70ref::width-3;x+=3) {
        if(hp70ref::isDynamic(x,y))continue;
        ++count;if(distance(expected.getPixelAt(x,y),image.getPixelAt(x,y))<=2)++matches;
    }
    const double similarity=count>0?double(matches)/count:0.;
    std::cout<<"Photographic static pixels >= visual tolerance: "<<similarity*100.<<"% ("<<matches<<"/"<<count<<")\n";
    check(similarity>=.999,"Static artwork matches approved image plus localized HARMONICS olive enamel");
}
juce::Image renderState(bool active,bool eqEnabled,bool filters,const char* filename,bool geometry,bool compare) {
    EmberProcessor p;
    // Render the state represented by the approved mock-up, with real
    // APVTS values rather than overwriting graphics to fake positions.
    for(const auto& k:hp70ref::knobs) {
        auto* param=p.state.getParameter(k.id);
        const float centre=juce::String(k.id)=="makeup"?0.f:param->convertFrom0to1(.5f);
        set(p,k.id,centre);
    }
    for(auto id:{"preOn","compOn","harmOn","agc"})set(p,id,active?1.f:0.f);
    set(p,"hpOn",filters?1.f:0.f);set(p,"lpOn",filters?1.f:0.f);
    set(p,"eqOn",eqEnabled?1.f:0.f);set(p,"bypass",active?0.f:1.f);
    set(p,"limit",active?0.f:1.f);set(p,"meterMode",1.f);
    set(p,"theme",0.f);
    // Real signal through the DSP supplies the photographed VU position.
    p.prepareToPlay(48000,256);
    juce::MidiBuffer midi;juce::AudioBuffer<float> buffer(2,256);
    int frame=0;
    for(int block=0;block<220;++block) {
        for(int n=0;n<256;++n,++frame) {
            const float sample=.089f*std::sin(juce::MathConstants<float>::twoPi*440.f*frame/48000.f);
            buffer.setSample(0,n,sample);buffer.setSample(1,n,sample);
        }
        p.processBlock(buffer,midi);
    }
    std::unique_ptr<juce::AudioProcessorEditor> editor(p.createEditorIfNeeded());
    check(bool(editor),"Native editor instantiated");
    if(!editor)return {};
    editor->setSize(hp70ref::width,hp70ref::height);
    if(geometry)layout(*editor);
    auto* output=dynamic_cast<juce::Slider*>(find(*editor,"output"));
    check(output && output->getMinimum()==-24 && output->getMaximum()==24 &&
          std::abs(output->valueToProportionOfLength(0.)-.5)<1e-8,"Master physical midpoint and symmetric bounds");
    auto* makeup=dynamic_cast<juce::Slider*>(find(*editor,"makeup"));
    check(makeup&&std::abs(makeup->valueToProportionOfLength(0.)-.5)<1e-8,"Makeup 0 dB matches engraved midpoint");
    check(find(*editor,"gainStep")==nullptr,"Gain Step not on panel");
    const auto img=editor->createComponentSnapshot(editor->getLocalBounds(),true,1.f);
    for(const auto& s:hp70ref::switches) {
        auto* button=dynamic_cast<juce::ToggleButton*>(find(*editor,s.id));
        const auto* raw=p.state.getRawParameterValue(s.id);
        const bool value=raw&&raw->load()>.5f;
        check(button&&button->getToggleState()==value,juce::String(s.id)+" attached state");
        const auto spec=ember::panelSwitch(s.id,value,eqEnabled);
        const juce::String name(s.id);
        const auto expected=(name=="hpOn"||name=="lpOn"||name=="eqOn")?ember::SwitchAxis::vertical:
                            name=="agc"?ember::SwitchAxis::push:ember::SwitchAxis::horizontal;
        check(spec.axis==expected,name+" physical axis");
        if(spec.hasLamp&&img.isValid()){
            const auto pixel=img.getPixelAt(s.lampX,s.lampY);
            const bool lit=pixel.getGreen()>90 && pixel.getGreen()>pixel.getRed() &&
                           pixel.getGreen()>pixel.getBlue();
            check(lit==spec.lampOn,name+" actual green indicator");
        }
    }
    if(compare)compareStatic(img);
    snapshot(img,filename);
    return img;
}
juce::Image rotaryState(bool high) {
    EmberProcessor p;
    for(const auto& k:hp70ref::knobs) {
        auto* param=p.state.getParameter(k.id);
        set(p,k.id,param->convertFrom0to1(high?1.f:0.f));
    }
    std::unique_ptr<juce::AudioProcessorEditor> editor(p.createEditorIfNeeded());
    if(!editor)return {};
    editor->setSize(hp70ref::width,hp70ref::height);
    return editor->createComponentSnapshot(editor->getLocalBounds(),true,1.f);
}
void verifyRotaries() {
    const auto min=rotaryState(false),max=rotaryState(true);
    check(min.isValid()&&max.isValid(),"Rotary movement snapshots rendered");
    if(!min.isValid()||!max.isValid())return;
    for(const auto& k:hp70ref::knobs) {
        int changed=0;
        for(int y=k.y-k.r/2;y<=k.y+k.r/2;++y)for(int x=k.x-k.r/2;x<=k.x+k.r/2;++x)
            if(min.getPixelAt(x,y)!=max.getPixelAt(x,y))++changed;
        check(changed>12,juce::String(k.id)+" actual photographed knob rotates with attached parameter");
    }
}
void verifyMove(const juce::Image& a,const juce::Image& b,const hp70ref::Switch& s) {
    if(!a.isValid()||!b.isValid())return;
    int changed=0;
    // Test the physical lever, not the nearby status lamp or labels.
    const int radius=s.large?20:12;
    for(int y=s.y-radius;y<=s.y+radius;++y)for(int x=s.x-radius;x<=s.x+radius;++x)
        if(a.getPixelAt(x,y)!=b.getPixelAt(x,y))++changed;
    check(changed>12,juce::String(s.id)+" lever changes actual rendered pixels");
}
void verifyHorizontalTravel(const juce::Image& first,const juce::Image& second,const hp70ref::Switch& s) {
    if(!first.isValid()||!second.isValid())return;
    const auto area=hp70ref::largeSpriteBounds(s);
    int offAxisChanges=0;
    for(int y=area.getY();y<area.getBottom();++y)
        for(int x=area.getX();x<area.getRight();++x)
            if(std::abs(y-s.y)>7 && first.getPixelAt(x,y)!=second.getPixelAt(x,y))
                ++offAxisChanges;
    check(offAxisChanges==0,juce::String(s.id)+" fixed socket; no diagonal or vertical lever travel");
    const auto tipBrightness=[&](const juce::Image& img,int direction){
        int sum=0;
        const int tipX=s.x+direction*int(hp70ref::horizontalThrow);
        for(int y=s.y-3;y<=s.y+3;++y)for(int x=tipX-2;x<=tipX+2;++x) {
            const auto c=img.getPixelAt(x,y);
            sum+=int(c.getRed())+int(c.getGreen())+int(c.getBlue());
        }
        return sum;
    };
    check(tipBrightness(first,-1)>tipBrightness(first,1)+1500 &&
          tipBrightness(second,1)>tipBrightness(second,-1)+1500,
          juce::String(s.id)+" photographed metal cap reaches left/right on the same centreline");
}
}
int main() {
    juce::ScopedJuceInitialiser_GUI gui;
    const auto reference=renderState(true,true,false,"native-editor-reference.png",true,true);
    const auto active=renderState(true,true,true,"native-editor-active.png",false,false);
    const auto disabled=renderState(false,false,false,"native-editor-bypassed.png",false,false);
    renderState(true,false,true,"native-editor-eq-off.png",false,false);
    for(const auto& s:hp70ref::switches) {
        if(juce::String(s.id)=="agc")continue;
        verifyMove(juce::String(s.id)=="hpOn"||juce::String(s.id)=="lpOn"?active:reference,disabled,s);
        if(s.large)verifyHorizontalTravel(reference,disabled,s);
    }
    verifyRotaries();
    return failures?1:0;
}
