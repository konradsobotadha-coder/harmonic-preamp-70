// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include "PluginProcessor.h"

class EmberEditor final : public juce::AudioProcessorEditor, private juce::Timer {
public:
    explicit EmberEditor(EmberProcessor&);
    ~EmberEditor() override;
    void paint(juce::Graphics&) override;
    void resized() override;
private:
    class PanelLook final : public juce::LookAndFeel_V4 {
    public:
        bool cel=false;
        juce::Colour ink() const;
        juce::Colour panel() const;
        juce::Colour paper() const;
        juce::Colour accent() const;
        void applyColours();
        void drawRotarySlider(juce::Graphics&,int,int,int,int,float,float,float,juce::Slider&) override;
        void drawToggleButton(juce::Graphics&,juce::ToggleButton&,bool,bool) override;
        void drawLinearSlider(juce::Graphics&,int,int,int,int,float,float,float,const juce::Slider::SliderStyle,juce::Slider&) override;
    };
    class HardwareSlider final : public juce::Slider {
    public:
        void setGainStep(double db) { step=db; }
        double snapValue(double attempted,DragMode mode) override;
        void mouseDown(const juce::MouseEvent&) override;
        void mouseWheelMove(const juce::MouseEvent&,const juce::MouseWheelDetails&) override;
        bool keyPressed(const juce::KeyPress&) override;
    private:
        bool isGain() const { return getName()=="input" || getName()=="output"; }
        void nudge(int direction);
        double step=1.,origin=0.;
        float wheelAmount=0.f;
        juce::Time lastWheelTime{};
    };
    struct Knob {
        HardwareSlider slider;
        juce::Label label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    };
    struct Switch {
        juce::ToggleButton button;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> attachment;
    };
    EmberProcessor& processor;
    PanelLook look;
    juce::Component controls;
    std::vector<std::unique_ptr<Knob>> knobs;
    std::vector<std::unique_ptr<Switch>> switches;
    juce::ComboBox theme,gainStep;
    juce::Slider meterMode;
    std::unique_ptr<juce::Drawable> logo;
    juce::Image staticPanel;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> themeAttachment,gainStepAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> meterAttachment;
    bool lastCel=false;
    float in=-90,out=-90,gr=0,vuIn=-60,vuOut=-60;
    int meterSource=0;
    void addKnob(const char* parameter,const char* caption,const char* suffix,juce::Rectangle<int>);
    void addSwitch(const char* parameter,const char* caption,juce::Rectangle<int>);
    void updateTheme();
    void updateGainStep();
    void timerCallback() override;
    void drawStaticPanel(juce::Graphics&);
    void panel(juce::Graphics&,juce::Rectangle<float>,const juce::String&,const juce::String&);
    void meter(juce::Graphics&,juce::Rectangle<float>,float,const juce::String&);
    void opticalMeter(juce::Graphics&,juce::Rectangle<float>);
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(EmberEditor)
};

