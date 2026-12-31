// SPDX-License-Identifier: AGPL-3.0-or-later
#include "PluginProcessor.h"
#include "PanelSwitch.h"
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
void snapshot(juce::Component& editor,const char* filename) {
    auto dir=juce::File::getCurrentWorkingDirectory().getChildFile("validation");
    auto result=dir.createDirectory();
    check(result.wasOk(),"Snapshot output directory");
    auto destination=dir.getChildFile(filename);
    if(destination.existsAsFile())destination.deleteFile();
    juce::FileOutputStream stream(destination);
    auto image=editor.createComponentSnapshot(editor.getLocalBounds(),true,1.f);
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
        check(root->getLocalBounds().contains(child->getBounds()),
              juce::String("Inside panel: ")+child->getName());
        for(int j=i+1;j<root->getNumChildComponents();++j) {
            auto* other=root->getChildComponent(j);
            if(child->getBounds().intersects(other->getBounds()))
                check(false,juce::String("Overlapping controls: ")+child->getName()+" / "+other->getName());
        }
    }
}
void testState(bool active,bool eqEnabled,const char* filename,bool geometry) {
    EmberProcessor p;
    for(auto id:{"preOn","compOn","harmOn","hpOn","lpOn","agc"})set(p,id,active?1.f:0.f);
    set(p,"eqOn",eqEnabled?1.f:0.f);
    set(p,"bypass",active?0.f:1.f);
    set(p,"limit",active?0.f:1.f);
    std::unique_ptr<juce::AudioProcessorEditor> editor(p.createEditorIfNeeded());
    check(bool(editor),"Native editor instantiated");
    if(!editor)return;
    editor->setSize(2140,820);
    if(geometry)layout(*editor);
    auto* output=dynamic_cast<juce::Slider*>(find(*editor,"output"));
    check(output && output->getMinimum()==-24 && output->getMaximum()==24 &&
          std::abs(output->valueToProportionOfLength(0.)-.5)<1e-8,"Master physical midpoint and symmetric bounds");
    check(find(*editor,"gainStep")==nullptr,"Gain Step not on panel");
    for(auto id:{"preOn","eqOn","hpOn","lpOn","compOn","harmOn","bypass","agc","limit"}) {
        auto* button=dynamic_cast<juce::ToggleButton*>(find(*editor,id));
        const auto* raw=p.state.getRawParameterValue(id);
        const bool value=raw&&raw->load()>.5f;
        check(button&&button->getToggleState()==value,juce::String(id)+" attached state");
        if(!button)continue;
        auto spec=ember::panelSwitch(id,value,eqEnabled);
        if(!spec.hasLamp)continue;
        // Observe actual rendered pilot-lamp color at its optical centre.
        const auto img=button->createComponentSnapshot(button->getLocalBounds(),true,1.f);
        const int x=button->getWidth()/2+(spec.axis==ember::SwitchAxis::horizontal?32:
                    spec.axis==ember::SwitchAxis::vertical?20:35);
        const int y=button->getHeight()/2+(spec.axis==ember::SwitchAxis::horizontal?8:
                    spec.axis==ember::SwitchAxis::vertical?0:3);
        const auto pixel=img.getPixelAt(x,y);
        const bool lit=pixel.getGreen()>90 && pixel.getGreen()>pixel.getRed() &&
                       pixel.getGreen()>pixel.getBlue();
        check(lit==spec.lampOn,juce::String(id)+" rendered green indicator");
    }
    snapshot(*editor,filename);
}
}
int main() {
    juce::ScopedJuceInitialiser_GUI gui;
    testState(true,true,"native-editor-active.png",true);
    testState(false,false,"native-editor-bypassed.png",false);
    testState(true,false,"native-editor-eq-off.png",false);
    return failures?1:0;
}
