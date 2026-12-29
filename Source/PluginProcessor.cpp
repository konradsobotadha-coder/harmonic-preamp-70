// SPDX-License-Identifier: AGPL-3.0-or-later
#include "PluginProcessor.h"
#include "PluginEditor.h"

using APVTS=juce::AudioProcessorValueTreeState;
APVTS::ParameterLayout EmberProcessor::makeLayout() {
    APVTS::ParameterLayout l;
    auto f=[&](const char* id,const char* name,float lo,float hi,float def,float step,const char* unit="",float centre=0.f) {
        juce::NormalisableRange<float> r(lo,hi,step);
        if(centre>lo && centre<hi) r.setSkewForCentre(centre);
        l.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID(id,1),name,r,def,
            juce::AudioParameterFloatAttributes().withLabel(unit)));
    };
    auto b=[&](const char* id,const char* name,bool def) {
        l.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID(id,1),name,def));
    };
    f("input","Input",-24,24,0,.1f,"dB"); f("drive","Preamp Drive",0,100,22,.1f,"%");
    f("preTrim","Preamp Trim",-18,18,0,.1f,"dB"); b("preOn","Preamp Enabled",true);
    f("lf","Low Frequency",35,350,100,1,"Hz",100); f("lg","Low Gain",-15,15,0,.1f,"dB");
    f("lmf","Low Mid Frequency",150,3000,450,1,"Hz",700); f("lmg","Low Mid Gain",-15,15,0,.1f,"dB");
    f("hmf","High Mid Frequency",700,9000,2500,1,"Hz",2400); f("hmg","High Mid Gain",-15,15,0,.1f,"dB");
    f("hf","High Frequency",3000,18000,10000,1,"Hz",8000); f("hg","High Gain",-15,15,0,.1f,"dB");
    b("eqOn","Equalizer Enabled",true);
    f("reduction","Peak Reduction",0,100,0,.1f,"%"); f("makeup","Makeup",-12,24,0,.1f,"dB");
    b("limit","Limit Mode",false); f("sc","Sidechain High Pass",20,350,80,1,"Hz",80); b("compOn","Opto Enabled",true);
    f("even","Even Harmonics",0,100,0,.1f,"%"); f("odd","Odd Harmonics",0,100,0,.1f,"%");
    f("harmonic","Harmonic Blend",0,100,0,.1f,"%"); b("harmOn","Harmonic Matrix Enabled",true);
    f("mix","Wet Mix",0,100,100,.1f,"%"); f("output","Output",-24,12,0,.1f,"dB");
    b("bypass","Bypass",false);
    l.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID("theme",1),"Panel",
        juce::StringArray{"Hardware","Cel Shading"},1));
    l.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID("meterMode",1),"Meter Source",
        juce::StringArray{"OUT VU","IN VU","GAIN RED."},0));
    return l;
}
EmberProcessor::EmberProcessor() :
    AudioProcessor(BusesProperties().withInput("Input",juce::AudioChannelSet::stereo(),true)
                                     .withOutput("Output",juce::AudioChannelSet::stereo(),true)),
    state(*this,nullptr,"EmberlineState",makeLayout()) {}
ember::Params EmberProcessor::readParams() const {
    ember::Params p;
#define EMBER_READ(id) p.id=state.getRawParameterValue(#id)->load(std::memory_order_relaxed)
    EMBER_READ(input); EMBER_READ(drive); EMBER_READ(preTrim); EMBER_READ(preOn);
    EMBER_READ(lf); EMBER_READ(lg); EMBER_READ(lmf); EMBER_READ(lmg); EMBER_READ(hmf); EMBER_READ(hmg);
    EMBER_READ(hf); EMBER_READ(hg); EMBER_READ(eqOn); EMBER_READ(reduction); EMBER_READ(makeup);
    EMBER_READ(limit); EMBER_READ(sc); EMBER_READ(compOn); EMBER_READ(even); EMBER_READ(odd);
    EMBER_READ(harmonic); EMBER_READ(harmOn); EMBER_READ(mix); EMBER_READ(output); EMBER_READ(bypass);
#undef EMBER_READ
    return p;
}
void EmberProcessor::prepareToPlay(double fs,int) {
    engine.prepare(fs,readParams());
    setLatencySamples(ember::Engine::latency);
    inputMeter.store(-90); outputMeter.store(-90); gainReduction.store(0);
    inputVU.store(-60); outputVU.store(-60); inputBallistics.reset();outputBallistics.reset();
}
bool EmberProcessor::isBusesLayoutSupported(const BusesLayout& l) const {
    auto o=l.getMainOutputChannelSet();
    return (o==juce::AudioChannelSet::mono()||o==juce::AudioChannelSet::stereo())
        && l.getMainInputChannelSet()==o;
}
void EmberProcessor::processBlock(juce::AudioBuffer<float>& b,juce::MidiBuffer&) { render(b,false); }
void EmberProcessor::processBlockBypassed(juce::AudioBuffer<float>& b,juce::MidiBuffer&) { render(b,true); }
void EmberProcessor::render(juce::AudioBuffer<float>& b,bool hostBypassed) {
    juce::ScopedNoDenormals noDenormals;
    const auto channels=juce::jmin(2,getTotalNumInputChannels(),b.getNumChannels());
    for(int c=channels;c<b.getNumChannels();++c) b.clear(c,0,b.getNumSamples());
    if(channels<1) return;
    auto p=readParams(); if(hostBypassed) p.bypass=1;
    engine.setParams(p);
    float* ptr[2]{b.getWritePointer(0),channels>1?b.getWritePointer(1):nullptr};
    float in=0,out=0; double inEnergy=0,outEnergy=0;
    for(int i=0;i<b.getNumSamples();++i) {
        float frame[2]{};
        for(int c=0;c<channels;++c) { frame[c]=ptr[c][i];const float clean=ember::sane(frame[c]); in=std::max(in,std::abs(clean)); inEnergy+=double(clean)*clean; }
        engine.processFrame(frame,channels);
        for(int c=0;c<channels;++c) { ptr[c][i]=frame[c];out=std::max(out,std::abs(frame[c]));outEnergy+=double(frame[c])*frame[c]; }
    }
    // Time-consistent meter fall, audio-rate state not accessed from UI.
    const double rate=std::max(1.0,getSampleRate());
    const float fall=18.f*float(b.getNumSamples()/rate);
    auto update=[&](std::atomic<float>& meter,float level) {
        meter.store(std::max(ember::toDb(level),meter.load(std::memory_order_relaxed)-fall),std::memory_order_relaxed);
    };
    update(inputMeter,in); update(outputMeter,out);
    // RMS/VU-style display. 0 VU = -18 dBFS RMS, ~300 ms settling.
    const int count=b.getNumSamples()*channels;
    inputVU.store(inputBallistics.update(inEnergy,count,b.getNumSamples(),rate),std::memory_order_relaxed);
    outputVU.store(outputBallistics.update(outEnergy,count,b.getNumSamples(),rate),std::memory_order_relaxed);
    gainReduction.store(engine.reductionDb()*(1.f-p.bypass),std::memory_order_relaxed);
}
void EmberProcessor::getStateInformation(juce::MemoryBlock& block) {
    if(auto xml=state.copyState().createXml()) copyXmlToBinary(*xml,block);
}
void EmberProcessor::setStateInformation(const void* data,int size) {
    if(auto xml=getXmlFromBinary(data,size))
        if(xml->hasTagName(state.state.getType())) state.replaceState(juce::ValueTree::fromXml(*xml));
}
juce::AudioProcessorEditor* EmberProcessor::createEditor() { return new EmberEditor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new EmberProcessor; }
