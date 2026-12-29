// SPDX-License-Identifier: AGPL-3.0-or-later
// Native AUv2 in-process test, independent of global component discovery.
// This does not replace auval or the user's DAW scan.
#include <AudioToolbox/AudioToolbox.h>
#include <CoreFoundation/CoreFoundation.h>
#include <dlfcn.h>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <array>
#include <algorithm>
#include <vector>

static bool check(OSStatus status,const char* operation) {
    std::printf("%s %s (OSStatus %d)\n",status==noErr?"PASS":"FAIL",operation,int(status));
    std::fflush(stdout);
    return status==noErr;
}
struct Input {
    std::array<std::vector<float>,2> data;
    double rate=48000;
};
static OSStatus inputCallback(void* ref,AudioUnitRenderActionFlags*,const AudioTimeStamp* ts,
                              UInt32,UInt32 frames,AudioBufferList* list) {
    auto& input=*static_cast<Input*>(ref);
    if(!list || list->mNumberBuffers!=2 || frames>input.data[0].size())return OSStatus(-50);
    for(UInt32 c=0;c<2;++c) {
        auto& b=list->mBuffers[c];
        if(b.mData==nullptr){b.mData=input.data[c].data();b.mDataByteSize=frames*sizeof(float);}
        if(b.mDataByteSize<frames*sizeof(float))return OSStatus(-50);
        auto* samples=static_cast<float*>(b.mData);
        for(UInt32 i=0;i<frames;++i)samples[i]=float(.1*std::sin(2*3.141592653589793*1000*(ts->mSampleTime+i)/input.rate));
        b.mDataByteSize=frames*sizeof(float);
    }
    return noErr;
}
static bool run(AudioComponent component,double rate,UInt32 frames) {
    AudioUnit unit=nullptr;
    if(!check(AudioComponentInstanceNew(component,&unit),"AudioComponentInstanceNew")||!unit)return false;
    bool ok=true;
    AudioStreamBasicDescription format{};
    format.mSampleRate=rate;format.mFormatID=kAudioFormatLinearPCM;
    format.mFormatFlags=kAudioFormatFlagsNativeFloatPacked|kAudioFormatFlagIsNonInterleaved;
    format.mBytesPerPacket=sizeof(float);format.mFramesPerPacket=1;format.mBytesPerFrame=sizeof(float);
    format.mChannelsPerFrame=2;format.mBitsPerChannel=32;
    ok=check(AudioUnitSetProperty(unit,kAudioUnitProperty_StreamFormat,kAudioUnitScope_Input,0,&format,sizeof(format)),"Stereo input format")&&ok;
    ok=check(AudioUnitSetProperty(unit,kAudioUnitProperty_StreamFormat,kAudioUnitScope_Output,0,&format,sizeof(format)),"Stereo output format")&&ok;
    ok=check(AudioUnitSetProperty(unit,kAudioUnitProperty_MaximumFramesPerSlice,kAudioUnitScope_Global,0,&frames,sizeof(frames)),"MaximumFramesPerSlice")&&ok;
    Input input;input.rate=rate;for(auto& channel:input.data)channel.resize(frames);
    AURenderCallbackStruct cb{inputCallback,&input};
    ok=check(AudioUnitSetProperty(unit,kAudioUnitProperty_SetRenderCallback,kAudioUnitScope_Input,0,&cb,sizeof(cb)),"Input render callback")&&ok;
    const bool ready=ok&&check(AudioUnitInitialize(unit),"AudioUnitInitialize");
    ok=ok&&ready;
    if(ready) {
        Float64 latency=0;UInt32 size=sizeof(latency);
        ok=check(AudioUnitGetProperty(unit,kAudioUnitProperty_Latency,kAudioUnitScope_Global,0,&latency,&size),"AU latency property")&&ok;
        const bool latencyMatches=std::abs(latency*rate-32.)<.1;
        std::printf("%s reported latency %.4f samples\n",latencyMatches?"PASS":"FAIL",latency*rate);
        ok=ok&&latencyMatches;
        struct StereoBuffers {UInt32 mNumberBuffers;AudioBuffer mBuffers[2];} buffers{};
        buffers.mNumberBuffers=2;
        std::array<std::vector<float>,2> output;
        for(auto& channel:output)channel.resize(frames);
        float peak=0;bool finite=true,rendered=true;
        for(int block=0;block<32;++block) {
            for(UInt32 c=0;c<2;++c)buffers.mBuffers[c]={1,frames*UInt32(sizeof(float)),output[c].data()};
            AudioTimeStamp timestamp{};timestamp.mSampleTime=double(block)*frames;timestamp.mFlags=kAudioTimeStampSampleTimeValid;
            AudioUnitRenderActionFlags flags=0;
            const auto code=AudioUnitRender(unit,&flags,&timestamp,0,frames,reinterpret_cast<AudioBufferList*>(&buffers));
            if(code!=noErr){check(code,"AudioUnitRender");rendered=false;break;}
            for(const auto& channel:output)for(float x:channel){finite=finite&&std::isfinite(x);peak=std::max(peak,std::abs(x));}
        }
        const bool signalOK=rendered&&finite&&peak>.001f&&peak<64.f;
        std::printf("%s render %.0f Hz / %u frames, peak %.6f\n",signalOK?"PASS":"FAIL",rate,unsigned(frames),peak);
        ok=ok&&signalOK;
        ok=check(AudioUnitUninitialize(unit),"AudioUnitUninitialize")&&ok;
    }
    ok=check(AudioComponentInstanceDispose(unit),"AudioComponentInstanceDispose")&&ok;
    return ok;
}
int main(int argc,char** argv) {
    if(argc!=3){std::fprintf(stderr,"Usage: au-smoke <bundle executable> <factory symbol>\n");return EXIT_FAILURE;}
    auto* handle=dlopen(argv[1],RTLD_NOW|RTLD_LOCAL);
    if(!handle){std::fprintf(stderr,"FAIL dlopen: %s\n",dlerror());return EXIT_FAILURE;}
    std::puts("PASS AU bundle loaded");std::fflush(stdout);
    auto factory=reinterpret_cast<AudioComponentFactoryFunction>(dlsym(handle,argv[2]));
    if(!factory){std::fprintf(stderr,"FAIL factory: %s\n",dlerror());return EXIT_FAILURE;}
    std::puts("PASS AU factory symbol");std::fflush(stdout);
    // Four-character component IDs match the checked Info.plist.
    AudioComponentDescription desc{kAudioUnitType_Effect,0x45626c6e,0x456d6272,0,0};
    auto component=AudioComponentRegister(&desc,CFSTR("HP70 CI direct AU"),0x00000400,factory);
    if(!component){std::fprintf(stderr,"FAIL in-process AudioComponentRegister\n");return EXIT_FAILURE;}
    std::puts("PASS in-process registration");std::fflush(stdout);
    const bool a=run(component,48000,128);
    const bool b=run(component,96000,512);
    // Keep the registered factory's code loaded until this short-lived process exits.
    return a&&b?EXIT_SUCCESS:EXIT_FAILURE;
}
