// SPDX-License-Identifier: AGPL-3.0-or-later
#include "ChannelDSP.h"
#include "GainStep.h"
#include "PanelSwitch.h"
#include <chrono>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <random>
#include <limits>
#include <vector>

using namespace ember;
static int fails=0;
void check(bool pass,const char* name,double value=0) {
    std::cout<<(pass?"PASS ":"FAIL ")<<std::left<<std::setw(37)<<name<<" "<<std::right<<value<<"\n";
    if(!pass) ++fails;
}
Params clean() {
    Params p; p.drive=0; p.preOn=0; p.compOn=0; p.harmOn=0; return p;
}
std::vector<float> signal(Params p,float hz,float amp,int fs=48000,int n=48000) {
    Engine e; e.prepare(fs,p); std::vector<float> v(n);
    for(int i=0;i<n;++i) {
        float s=amp*std::sin(2.0*3.141592653589793*hz*i/fs);
        e.processFrame(&s,1); v[i]=s;
    }
    return v;
}
double spectral(const std::vector<float>& x,float hz,int fs=48000,int n=24000) {
    double real=0,imag=0;
    for(int i=int(x.size())-n;i<int(x.size());++i) {
        double a=2.0*3.141592653589793*hz*i/fs; real+=x[i]*std::cos(a); imag+=x[i]*std::sin(a);
    }
    return 2*std::sqrt(real*real+imag*imag)/n;
}
int main() {
    std::cout<<std::fixed<<std::setprecision(5);
    {
        auto p=clean(); p.mix=0; Engine e; e.prepare(48000,p);
        float maxError=0;
        for(int i=0;i<200;++i) {
            float x=i==0?1:0; e.processFrame(&x,1);
            maxError=std::max(maxError,std::abs(x-(i==Engine::latency?1.f:0.f)));
        }
        check(maxError<1e-7,"Dry path exact and latency matched",maxError);
    }
    {
        auto p=clean(); Engine e;e.prepare(48000,p); float max=0; int index=-1;
        for(int i=0;i<200;++i) {
            float x=i==0?1:0; e.processFrame(&x,1);
            if(std::abs(x)>max) { max=std::abs(x);index=i; }
        }
        check(index==Engine::latency,"Wet impulse peak at latency",index);
        auto v=signal(p,1000,0.2f);
        double g=20*std::log10(spectral(v,1000)/0.2);
        check(std::abs(g)<0.04,"Flat 1 kHz gain (dB)",g);
        auto hi=signal(p,18000,0.2f);
        double high=20*std::log10(spectral(hi,18000)/0.2);
        check(high>-1.2 && high<0.1,"Baseband 18 kHz gain (dB)",high);
    }
    {
        auto p=clean();p.eqOn=1;p.lmf=1000;p.lmg=9;
        auto v=signal(p,1000,0.1f); double g=20*std::log10(spectral(v,1000)/0.1);
        check(std::abs(g-9)<.12,"EQ +9 dB at 1 kHz",g);
        p.lmg=-9;v=signal(p,1000,0.1f);g=20*std::log10(spectral(v,1000)/0.1);
        check(std::abs(g+9)<.12,"EQ -9 dB at 1 kHz",g);
    }
    {
        auto p=clean();p.harmOn=1;p.harmonic=100;p.even=100;
        auto v=signal(p,1000,0.3f);
        double h2=spectral(v,2000),h3=spectral(v,3000);
        check(h2>.01&&h2>h3*10,"Even mode produces H2",h2);
        p.even=0;p.odd=100;v=signal(p,1000,0.3f);
        h2=spectral(v,2000);h3=spectral(v,3000);
        check(h3>.003&&h3>h2*10,"Odd mode produces H3",h3);
        double mean=0;for(int i=24000;i<48000;++i) mean+=v[i]/24000.0;
        check(std::abs(mean)<1e-4,"Odd mode no steady DC",mean);
    }
    {
        auto p=clean();p.harmOn=1;p.harmonic=100;p.even=100;
        auto v=signal(p,17000,0.3f);
        const double alias=20*std::log10(std::max(1e-12,spectral(v,14000))/spectral(v,17000));
        check(alias<-60,"17 kHz H2 alias rejection (dBc)",alias);
        double mean=0;for(int i=24000;i<48000;++i) mean+=v[i]/24000.0;
        check(std::abs(mean)<1e-4,"Even mode no steady DC",mean);
    }
    {
        auto p=clean();p.compOn=1;p.reduction=75;Engine e;e.prepare(48000,p);
        for(int i=0;i<48000*3;++i) {
            float s[2]{.7f*std::sin(2*pi*1000*i/48000),.2f*std::sin(2*pi*1000*i/48000)};
            e.processFrame(s,2);
        }
        float top=e.reductionDb();
        for(int i=0;i<48000/10;++i) { float s[2]{};e.processFrame(s,2); }
        float early=e.reductionDb();
        for(int i=0;i<48000*2;++i) { float s[2]{};e.processFrame(s,2); }
        float late=e.reductionDb();
        check(top>10,"Opto long tone reduction (dB)",top);
        check(early<top&&early>late&&late>0.5f,"Opto release tail after 2.1 s (dB)",late);
        p.limit=1;Engine other;other.prepare(48000,p);
        for(int i=0;i<48000;++i) {float s=.7f*std::sin(2*pi*1000*i/48000);other.processFrame(&s,1);}
        check(other.reductionDb()>top,"Limit gives greater reduction (dB)",other.reductionDb());
    }
    {
        auto p=clean();p.compOn=1;p.reduction=80;
        Engine e;e.prepare(48000,p);double err=0;
        for(int i=0;i<48000;++i) {
            float s[2]{float(.6*std::sin(2*pi*1000*i/48000)),float(.15*std::sin(2*pi*1000*i/48000))};
            e.processFrame(s,2);err=std::max(err,double(std::abs(s[0]*.25f-s[1])));
        }
        check(err<1e-6,"Linked stereo gain stays matched",err);
    }
    {
        bool ok=true; float peak=0;std::mt19937 gen(80);std::uniform_real_distribution<float> noise(-1,1);
        for(int fs:{44100,48000,96000,192000}) {
            Params p;p.input=24;p.drive=100;p.preTrim=12;p.lg=15;p.lmg=15;p.hmg=15;p.hg=15;
            p.reduction=90;p.limit=1;p.harmonic=100;p.even=100;p.odd=100;
            Engine e;e.prepare(fs,p);
            for(int i=0;i<fs/4;++i) {
                if(i==fs/8) { p.lf=350;p.lmf=3000;p.hmf=9000;p.hf=18000;p.lg=-15;p.lmg=-15;p.hmg=-15;p.hg=-15;e.setParams(p); }
                float x[2]{noise(gen),noise(gen)}; e.processFrame(x,2);
                for(float a:x) { ok=ok&&std::isfinite(a);peak=std::max(peak,std::abs(a)); }
            }
        }
        check(ok,"Finite automation 44.1/48/96/192k",peak);
    }
    {
        VuMeter meter; const double ref=std::pow(10.,-18./20.);
        float v=meter.update(ref*ref*14400,14400,14400,48000);
        check(v>-0.6f&&v<-.3f,"VU 300 ms settling (VU)",v);
        v=meter.update(ref*ref*96000,96000,96000,48000);
        check(std::abs(v)<0.01f,"VU calibration at -18 dBFS RMS",v);
    }
    {
        auto p=clean(); p.input=24; p.preTrim=18; p.drive=100;
        auto v=signal(p,1000,0.1f);
        double g=20*std::log10(spectral(v,1000)/0.1);
        check(std::abs(g)<.04,"PREAMP OFF bypasses gain and color",g);
        Engine e; p.preOn=1; e.prepare(48000,p);
        p.preOn=0; e.setParams(p); float x=0;
        double amp=0; for(int i=0;i<48000;++i) {
            x=.1f*std::sin(2*pi*1000*i/48000); e.processFrame(&x,1);
            if(i>=24000) amp=std::max(amp,double(std::abs(x)));
        }
        check(std::abs(amp-.1)<.001,"PREAMP automated off settles to unity",amp);
    }
    {
        Params p;p.input=24;p.drive=100;p.reduction=100;p.harmonic=100;p.even=100;p.odd=100;p.output=12;p.bypass=1;
        Engine e;e.prepare(48000,p);float err=0;
        for(int i=0;i<512;++i) { float x=i==0?.5f:0.f;e.processFrame(&x,1);err=std::max(err,std::abs(x-(i==Engine::latency?.5f:0.f))); }
        check(err<1e-7,"Full bypass remains latency aligned",err);
        p.bypass=0;e.setParams(p);
        bool finite=true;for(int i=0;i<48000;++i){float x=.1f*std::sin(2*pi*1000*i/48000);e.processFrame(&x,1);finite=finite&&std::isfinite(x);}
        check(finite,"Bypass automation remains finite");
    }
    {
        const float nan=std::numeric_limits<float>::quiet_NaN(),inf=std::numeric_limits<float>::infinity();
        Params bad; bad.input=nan;bad.lf=inf;bad.hf=-999999;bad.drive=inf;bad.harmonic=nan;bad.reduction=99999;
        Engine e;e.prepare(48000,bad);bool finite=true;float mx=0;
        for(int i=0;i<48000;++i){if(i==12000){bad.lmg=nan;bad.odd=-inf;bad.makeup=inf;e.setParams(bad);}float x[2]{i==0?nan:.1f,i==0?inf:-.1f};e.processFrame(x,2);for(auto v:x){finite=finite&&std::isfinite(v);mx=std::max(mx,std::abs(v));}}
        check(finite&&mx<64,"Non-finite host inputs/state contained",mx);
    }
    {
        auto p=clean(); p.hpOn=1;p.hpFreq=100;
        auto v=signal(p,100,.1f);const double cutoff=20*std::log10(spectral(v,100)/.1);
        v=signal(p,25,.1f);const double stop=20*std::log10(spectral(v,25)/.1);
        check(std::abs(cutoff+3.01)<.15,"HPF 100 Hz Butterworth cutoff",cutoff);
        check(stop<-23,"HPF 25 Hz attenuation (dB)",stop);
        p.hpOn=0;p.lpOn=1;p.lpFreq=4000;
        v=signal(p,4000,.1f);const double lpCut=20*std::log10(spectral(v,4000)/.1);
        v=signal(p,16000,.1f);const double lpStop=20*std::log10(spectral(v,16000)/.1);
        check(std::abs(lpCut+3.01)<.15,"LPF 4 kHz Butterworth cutoff",lpCut);
        check(lpStop<-23,"LPF 16 kHz attenuation (dB)",lpStop);
        p.hpOn=1;p.eqOn=0;v=signal(p,1000,.1f);const double flat=20*std::log10(spectral(v,1000)/.1);
        check(std::abs(flat)<.04,"EQ OFF bypasses both cutoff filters",flat);
    }
    {
        auto p=clean();p.preOn=1;p.input=6;p.agc=1;Engine e;e.prepare(48000,p);
        std::vector<float> v(48000*4);
        for(int i=0;i<int(v.size());++i){float x=.1f*std::sin(2*pi*1000*i/48000);e.processFrame(&x,1);v[i]=x;}
        const double g=20*std::log10(spectral(v,1000)/.1);
        check(std::abs(g)<.15&&!e.agcLearning(),"AGC RMS matching +6dB signal",g);
        check(std::abs(e.agcSavedDb()+6)<.15&&e.agcHasEstimate(),"AGC estimates hold correction",e.agcSavedDb());
        const float held=e.agcSavedDb();
        for(int i=0;i<96000;++i){float x=i<48000?0.f:.3f*std::sin(2*pi*1000*i/48000);e.processFrame(&x,1);}
        check(e.agcSavedDb()==held,"AGC holds across silence and dynamics",e.agcSavedDb());
        p.output=6;e.setParams(p);for(int i=0;i<48000;++i){float x=.1f*std::sin(2*pi*1000*i/48000);e.processFrame(&x,1);}
        check(!e.agcLearning()&&e.agcSavedDb()==held,"Manual Output independent of AGC",e.agcSavedDb());
        p.input=-9;e.setParams(p);p.output=0;e.setParams(p);
        for(int i=0;i<int(v.size());++i){float x=.1f*std::sin(2*pi*1000*i/48000);e.processFrame(&x,1);v[i]=x;}
        check(std::abs(e.agcSavedDb()-9)<.15&&std::abs(20*std::log10(spectral(v,1000)/.1))<.2,"AGC re-learns after tone adjustment",e.agcSavedDb());
        p.agc=0;e.setParams(p);for(int i=0;i<96000;++i){float x=.1f;e.processFrame(&x,1);}
        check(std::abs(e.agcAppliedDb())<.01,"AGC OFF smoothly returns to unity",e.agcAppliedDb());
    }
    {
        auto p=clean();p.agc=1;Engine e;e.prepare(48000,p);
        for(int i=0;i<96000;++i){float x=0;e.processFrame(&x,1);}
        check(e.agcLearning()&&!e.agcHasEstimate()&&std::abs(e.agcAppliedDb())<.001,"No AGC boost on silence",e.agcAppliedDb());
        e.restoreAgc(4);check(e.agcHasEstimate()&&!e.agcLearning()&&std::abs(e.agcAppliedDb()-4)<.001,"AGC recalled trim",e.agcAppliedDb());
    }
    {
        // The AGC toggle, bypass and learning status must not depend on block size,
        // DAW GUI state or nonzero compensation.
        auto p=clean();p.preOn=1;p.input=6;p.agc=1;p.bypass=1;
        Engine e;e.prepare(48000,p);
        float err=0;std::array<float,Engine::latency> dry{};int idx=0;
        for(int i=0;i<144000;++i) {
            const float ref=.1f*std::sin(2*pi*1000*i/48000);
            float x=ref;e.processFrame(&x,1);err=std::max(err,std::abs(x-dry[idx]));
            dry[idx]=ref;idx=(idx+1)%Engine::latency;
        }
        check(err<1e-7f&&e.agcLearning()&&!e.agcHasEstimate(),"AGC pauses during full bypass",err);
        p.bypass=0;e.setParams(p);
        for(int i=0;i<144000;++i){float x=.1f*std::sin(2*pi*1000*i/48000);e.processFrame(&x,1);}
        check(!e.agcLearning()&&std::abs(e.agcSavedDb()+6)<.15f,"AGC resumes after bypass",e.agcSavedDb());
        p.agc=0;e.setParams(p);check(!e.agcLearning()&&!e.agcHasEstimate(),"AGC disables learning and saved estimate");
        p.agc=1;e.setParams(p);check(e.agcLearning(),"AGC re-enable re-arms learning");
    }
    {
        auto p=clean();p.preOn=1;p.input=9;p.agc=1;
        Engine e;e.prepare(44100,p);float err=0;
        for(int i=0;i<44100*4;++i){
            const float z=.1f*std::sin(2*pi*1000*i/44100);float x[2]{z,z*.25f};e.processFrame(x,2);
            err=std::max(err,std::abs(x[0]*.25f-x[1]));
        }
        check(err<1e-6f&&std::abs(e.agcSavedDb()+9)<.15f,"AGC preserves stereo at 44.1 kHz",err);
        e.restoreAgc(99);check(e.agcHasEstimate()&&std::abs(e.agcSavedDb()-18)<.001f,"AGC recall bounded to +18 dB",e.agcSavedDb());
        e.restoreAgc(-99);check(std::abs(e.agcSavedDb()+18)<.001f,"AGC recall bounded to -18 dB",e.agcSavedDb());
        e.restoreAgc(std::numeric_limits<float>::quiet_NaN());
        check(std::abs(e.agcSavedDb()+18)<.001f,"Nonfinite AGC recall ignored",e.agcSavedDb());
        e.clearAgc();check(!e.agcHasEstimate()&&e.agcLearning(),"Invalid AGC estimate clears and learns");
    }
    {
        // Stress the newly added HPF/LPF and AGC automation, also exercising silence,
        // bypass, meter-safe finite samples, and the most extreme filter frequencies.
        bool finite=true;float peak=0;std::mt19937 rng(4882);
        std::uniform_real_distribution<float> noise(-.5f,.5f);
        for(int rate:{44100,48000,88200,96000,192000}) {
            auto p=clean();p.agc=1;p.hpOn=1;p.lpOn=1;Engine e;e.prepare(rate,p);
            for(int i=0;i<rate/3;++i) {
                if(i%257==0) {
                    const bool a=(i/257)%2==0;
                    p.hpFreq=a?20.f:500.f;p.lpFreq=a?20000.f:2000.f;
                    p.hpOn=a;p.lpOn=!a;p.agc=a;p.eqOn=(i/257)%3!=0;
                    p.bypass=(i/257)%4==0;p.input=a?9.f:-9.f;p.preOn=1;e.setParams(p);
                }
                float x[2]{noise(rng),noise(rng)};e.processFrame(x,2);
                for(float v:x){finite=finite&&std::isfinite(v);peak=std::max(peak,std::abs(v));}
            }
        }
        check(finite&&peak<64.f,"Cutoff/AGC automation stress 5 rates",peak);
    }
    {
        // Compare the vectorisation-friendly FIR with the original scalar
        // reduction over every phase and changing circular-buffer positions.
        Oversampler os;os.prepare();
        std::mt19937 rng(719);std::uniform_real_distribution<float> noise(-1,1);
        float err=0;
        for(int i=0;i<4096;++i) {
            for(int c=0;c<2;++c) {
                auto& ch=os.ch[c];ch.pushUp(noise(rng));ch.pushDown(noise(rng));
                for(int phase=0;phase<Oversampler::factor;++phase) {
                    float ref=0;
                    for(int j=0;j<Oversampler::history;++j)ref+=os.phases[phase][j]*ch.up[ch.ui+j];
                    err=std::max(err,std::abs(ref-os.interpolate(c,phase)));
                }
                float ref=0;
                for(int j=0;j<Oversampler::taps;++j)ref+=os.h[j]*ch.down[ch.di+j];
                err=std::max(err,std::abs(ref-os.decimate(c)));
            }
        }
        check(err<2e-6f,"SIMD-friendly FIR vs scalar reference",err);
    }
    {
        Biquad a,b;
        check(a.configure(Biquad::bell,1000,9,192000),"Biquad configures on first call");
        for(int i=0;i<256;++i)a.tick(.3f);
        const auto z1=a.z1,z2=a.z2,b0=a.b0;
        check(!a.configure(Biquad::bell,1000,9,192000)&&a.z1==z1&&a.z2==z2&&a.b0==b0,
              "Unchanged filter avoids recalculation");
        check(a.configure(Biquad::bell,1500,9,192000)&&a.z1==z1&&a.z2==z2&&a.b0!=b0,
              "Filter update preserves delay state");
        b.z1=.123;b.z2=-.456;b.copyCoefficientsFrom(a);
        check(b.b0==a.b0&&b.a2==a.a2&&b.z1==.123&&b.z2==-.456,
              "Stereo coefficient copy preserves state");
    }
    {
        bool symmetric=true,drag=true,limits=true;
        for(int i=0;i<5;++i){
            const auto step=gainStepDb(i);
            // Existing fractional values remain valid and the change is relative.
            const double origin=.7;
            symmetric &= std::abs(gainIncrement(origin,1,step,-24,24)-origin-step)<1e-12;
            symmetric &= std::abs(gainIncrement(origin,-1,step,-24,24)-origin+step)<1e-12;
            drag &= std::abs(gainDetent(origin,origin+step*.8,step,-24,24)-(origin+step))<1e-12;
            drag &= std::abs(gainDetent(origin,origin-step*.8,step,-24,24)-(origin-step))<1e-12;
            limits &= gainIncrement(24,1,step,-24,24)==24;
            limits &= gainIncrement(-24,-1,step,-24,24)==-24;
        }
        check(symmetric,"Gain step +/- symmetric from recall");
        check(drag,"Gain drag detents in both directions");
        check(limits,"Gain steps respect symmetric limits");
    }
    {
        bool symmetric=true;
        for(int i=-24;i<=24;++i) {
            symmetric &= gainDetent(0.,i+.2,1.,-24,24)==i;
            symmetric &= gainDetent(0.,i-.2,1.,-24,24)==i;
        }
        check(symmetric,"Fixed integer gain detents symmetric about zero");
        Params p;p.output=30;check(bounded(p).output==24,"Master positive DSP range +24 dB");
        p.output=-30;check(bounded(p).output==-24,"Master negative DSP range -24 dB");
    }
    {
        bool onOff=true,filter=true;
        for(auto id:{"preOn","compOn","harmOn"}) {
            auto on=panelSwitch(id,true),off=panelSwitch(id,false);
            onOff &= on.axis==SwitchAxis::horizontal && on.firstSelected && on.lampOn &&
                     !off.firstSelected && !off.lampOn && on.hasLamp &&
                     std::string_view(on.first)=="ON" && std::string_view(on.second)=="OFF";
        }
        check(onOff,"PREAMP COMP HARM switch left ON right OFF and lamp");
        auto comp=panelSwitch("limit",false),lim=panelSwitch("limit",true);
        check(comp.axis==SwitchAxis::horizontal && comp.firstSelected && !lim.firstSelected &&
              !comp.hasLamp && std::string_view(comp.first)=="COMP" &&
              std::string_view(comp.second)=="LIMIT","COMP LIMIT independent switch direction");
        for(auto id:{"eqOn","hpOn","lpOn"}) {
            auto on=panelSwitch(id,true),off=panelSwitch(id,false);
            filter &= on.axis==SwitchAxis::vertical && on.firstSelected && on.lampOn &&
                      !off.firstSelected && !off.lampOn &&
                      std::string_view(on.first)=="IN" && std::string_view(on.second)=="OUT";
        }
        check(filter,"EQ HPF LPF switch up IN down OUT and lamp");
        check(!panelSwitch("hpOn",true,false).lampOn && !panelSwitch("lpOn",true,false).lampOn,
              "EQ bypass extinguishes filter lamps");
        auto in=panelSwitch("bypass",false),byp=panelSwitch("bypass",true);
        check(in.axis==SwitchAxis::horizontal && in.firstSelected && in.lampOn &&
              !byp.firstSelected && !byp.lampOn && std::string_view(in.first)=="IN" &&
              std::string_view(in.second)=="BYPASS","Master IN left green BYPASS right dark");
        check(panelSwitch("agc",true).lampOn && !panelSwitch("agc",false).lampOn,
              "AGC lamp follows switch");
    }
    {
        Params p;p.drive=65;p.reduction=50;p.harmonic=85;p.even=60;p.odd=65;
        Engine e;e.prepare(48000,p);auto start=std::chrono::steady_clock::now();
        for(int i=0;i<480000;++i) {float x[2]{.4f*std::sin(2*pi*440*i/48000),.3f};e.processFrame(x,2);}
        auto elapsed=std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count();
        std::cout<<"INFO DSP throughput: "<<10/elapsed<<"x real time, stereo 48 kHz on this host\n";
        // Benchmark is diagnostic rather than timing-flaky pass/fail.
    }
    return fails?EXIT_FAILURE:EXIT_SUCCESS;
}

