// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include <JuceHeader.h>
#include "ChannelDSP.h"
#include <atomic>

class EmberProcessor final : public juce::AudioProcessor {
public:
    EmberProcessor();
    void prepareToPlay(double,int) override;
    void releaseResources() override {}
    void processBlock(juce::AudioBuffer<float>&,juce::MidiBuffer&) override;
    void processBlockBypassed(juce::AudioBuffer<float>&,juce::MidiBuffer&) override;
    bool isBusesLayoutSupported(const BusesLayout&) const override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Harmonic Preamp 70"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.25; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int,const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*,int) override;
    juce::AudioProcessorParameter* getBypassParameter() const override {
        return state.getParameter("bypass");
    }
    juce::AudioProcessorValueTreeState state;
    std::atomic<float> agcCompensation{0};
    std::atomic<bool> agcLearning{false}, agcHostBypassed{false};
    std::atomic<float> inputMeter{-90}, outputMeter{-90}, gainReduction{0}, inputVU{-60}, outputVU{-60};
private:
    static juce::AudioProcessorValueTreeState::ParameterLayout makeLayout();
    ember::Params readParams() const;
    // APVTS parameters live for the lifetime of the processor. Resolve IDs
    // only during construction, not on the real-time render path.
    std::array<std::atomic<float>*,30> rawParams{};
    void render(juce::AudioBuffer<float>&, bool hostBypassed);
    ember::Engine engine;
    std::atomic<float> agcEstimate{0}, agcRestoreDb{0};
    std::atomic<bool> agcEstimateValid{false}, agcRestoreValid{false}, agcRestorePending{false};
    ember::VuMeter inputBallistics, outputBallistics;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(EmberProcessor)
};

