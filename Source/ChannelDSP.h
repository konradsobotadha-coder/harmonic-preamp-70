// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>

namespace ember {
constexpr float pi = 3.14159265358979323846f;
inline float clamp(float x, float lo, float hi) { return std::clamp(x, lo, hi); }
inline float db(float x) { return std::pow(10.f, x * 0.05f); }
inline float toDb(float x) { return 20.f * std::log10(std::max(x, 1.e-9f)); }
inline float sane(float x) { return std::isfinite(x) ? clamp(x,-64.f,64.f) : 0.f; }
inline float pole(float seconds, float fs) { return std::exp(-1.f / (seconds * fs)); }

struct Params {
    float input=0, drive=22, preTrim=0, preOn=1;
    float lf=100, lg=0, lmf=450, lmg=0, hmf=2500, hmg=0, hf=10000, hg=0, eqOn=1;
    float hpFreq=60, hpOn=0, lpFreq=16000, lpOn=0;
    float reduction=0, makeup=0, limit=0, sc=80, compOn=1;
    float even=0, odd=0, harmonic=0, harmOn=1;
    float mix=100, output=0, bypass=0, agc=0;
};

// Host parameters should already obey these limits. Validate also restored or malformed state
// so a NaN/Inf or out-of-range value cannot poison persistent filter state.
inline Params bounded(Params p) {
    const Params defaults{};
    auto f=[](float v,float lo,float hi,float fallback) { return std::isfinite(v)?clamp(v,lo,hi):fallback; };
#define HP_BOUND(id,lo,hi) p.id=f(p.id,lo,hi,defaults.id)
    HP_BOUND(input,-24,24); HP_BOUND(drive,0,100); HP_BOUND(preTrim,-18,18); HP_BOUND(preOn,0,1);
    HP_BOUND(lf,35,350); HP_BOUND(lg,-15,15); HP_BOUND(lmf,150,3000); HP_BOUND(lmg,-15,15);
    HP_BOUND(hmf,700,9000); HP_BOUND(hmg,-15,15); HP_BOUND(hf,3000,18000); HP_BOUND(hg,-15,15); HP_BOUND(eqOn,0,1);
    HP_BOUND(hpFreq,20,500); HP_BOUND(hpOn,0,1); HP_BOUND(lpFreq,2000,20000); HP_BOUND(lpOn,0,1);
    HP_BOUND(reduction,0,100); HP_BOUND(makeup,-12,24); HP_BOUND(limit,0,1); HP_BOUND(sc,20,350); HP_BOUND(compOn,0,1);
    HP_BOUND(even,0,100); HP_BOUND(odd,0,100); HP_BOUND(harmonic,0,100); HP_BOUND(harmOn,0,1);
    HP_BOUND(mix,0,100); HP_BOUND(output,-24,24); HP_BOUND(bypass,0,1); HP_BOUND(agc,0,1);
#undef HP_BOUND
    return p;
}

// RMS-based VU display ballistics: nominal 0 VU = -18 dBFS RMS.
struct VuMeter {
    double power=0;
    void reset() { power=0; }
    float update(double energy,int count,int frames,double fs) {
        if(count>0 && fs>0) {
            const double a=std::exp(-double(frames)/(0.1303*fs));
            power=a*power+(1.0-a)*energy/count;
        }
        return float(10*std::log10(std::max(power,1.e-12))+18);
    }
};
struct OnePole {
    float z=0;
    float low(float x, float a) { z = (1.f-a)*x+a*z; return z; }
    float high(float x, float a) { return x-low(x,a); }
};

struct Biquad {
    double b0=1,b1=0,b2=0,a1=0,a2=0,z1=0,z2=0;
    enum Type { lowShelf, bell, highShelf, highPass, lowPass };
    // During parameter ramps, unchanged bands need no transcendental work.
    // The delay state is never reset by a coefficient update.
    bool configure(Type type, float freq, float gain, float fs) {
        if(configured && type==lastType && freq==lastFreq && gain==lastGain && fs==lastRate)
            return false;
        configured=true;lastType=type;lastFreq=freq;lastGain=gain;lastRate=fs;
        const double A=std::pow(10.0, double(gain)/40.0);
        const double w=2.0*3.141592653589793*clamp(freq,10.f,fs*0.45f)/fs;
        const double c=std::cos(w), s=std::sin(w);
        double n0,n1,n2,d0,d1,d2;
        if(type==highPass || type==lowPass) {
            const double al=s/std::sqrt(2.0); // Butterworth 12 dB/octave, Q = 1/sqrt(2)
            n0=(type==highPass?1+c:1-c)*0.5;
            n1=(type==highPass?-2:2)*n0; n2=n0;
            d0=1+al;d1=-2*c;d2=1-al;
        } else if(type==bell) {
            // Proportional Q: gentle broad corrections, tighter at strong boosts/cuts.
            const float q=0.55f+0.085f*std::abs(gain);
            const double al=s/(2*q);
            n0=1+al*A; n1=-2*c; n2=1-al*A;
            d0=1+al/A; d1=-2*c; d2=1-al/A;
        } else {
            const double al=s*0.5f*std::sqrt(2.f); // RBJ shelf, slope S=1
            const double t=2*std::sqrt(A)*al;
            if(type==lowShelf) {
                n0=A*((A+1)-(A-1)*c+t); n1=2*A*((A-1)-(A+1)*c);
                n2=A*((A+1)-(A-1)*c-t);
                d0=(A+1)+(A-1)*c+t; d1=-2*((A-1)+(A+1)*c);
                d2=(A+1)+(A-1)*c-t;
            } else {
                n0=A*((A+1)+(A-1)*c+t); n1=-2*A*((A-1)+(A+1)*c);
                n2=A*((A+1)+(A-1)*c-t);
                d0=(A+1)-(A-1)*c+t; d1=2*((A-1)-(A+1)*c);
                d2=(A+1)-(A-1)*c-t;
            }
        }
        b0=n0/d0;b1=n1/d0;b2=n2/d0;a1=d1/d0;a2=d2/d0;
        return true;
    }
    void copyCoefficientsFrom(const Biquad& src) {
        b0=src.b0;b1=src.b1;b2=src.b2;a1=src.a1;a2=src.a2;
    }
    float tick(float x) {
        double y=b0*x+z1; z1=b1*x-a1*y+z2; z2=b2*x-a2*y; return float(y);
    }
private:
    bool configured=false;
    Type lastType=bell;
    float lastFreq=0,lastGain=0,lastRate=0;
};

// Gain matching: compare time-aligned input and pre-output mixed signal, using a
// stable RMS window after control changes. Freeze when calibrated, rather than
// continuously riding the music. One gain for both channels preserves image.
class AutoGain {
public:
    void prepare(float rate,bool on) {
        window=std::max(1,int(rate*1.5f));delay=std::max(1,int(rate*.25f));
        coefficient=1.f-pole(.25f,rate); enabled=on;valid=false;
        current=goal=1; heldDb=0;count=wait=0;inSum=outSum=0;learning=false;
        if(enabled)rearm();
    }
    void setEnabled(bool on) {
        if(on==enabled)return;
        enabled=on;
        if(on)rearm();else { learning=false;valid=false;heldDb=0;goal=1; }
    }
    void rearm() { if(enabled){learning=true;wait=delay;count=0;inSum=outSum=0;} }
    void restore(float saved,bool immediate=true) {
        if(!enabled || !std::isfinite(saved))return;
        heldDb=clamp(saved,-18,18); goal=db(heldDb); if(immediate)current=goal;valid=true;learning=false;
        count=wait=0;inSum=outSum=0;
    }
    void clearEstimate() {heldDb=0;goal=1;valid=false;rearm();}
    float tick(double inPower,double outPower,bool paused) {
        if(enabled&&learning&&!paused) {
            if(wait>0)--wait;
            else {
                inSum+=inPower;outSum+=outPower;
                if(++count>=window) {
                    const double a=inSum/count,b=outSum/count;
                    // Never learn from silence or an essentially muted output.
                    if(a>3.16227766e-6 && b>3.16227766e-8) {
                        heldDb=clamp(float(10*std::log10(a/b)),-18,18);
                        goal=db(heldDb);valid=true;learning=false;
                    }
                    count=0;inSum=outSum=0;
                }
            }
        }
        current+=(goal-current)*coefficient;
        if(std::abs(goal-current)<1.e-6f)current=goal;
        return current;
    }
    float appliedDb() const{return toDb(current);}
    float savedDb() const{return heldDb;}
    bool hasEstimate() const{return valid;}
    bool isLearning() const{return learning;}
private:
    bool enabled=false,valid=false,learning=false;
    int window=1,delay=1,count=0,wait=0;
    double inSum=0,outSum=0;
    float coefficient=1,current=1,goal=1,heldDb=0;
};

inline bool toneControlsChanged(const Params& a,const Params& b) {
#define HP_CHANGED(id) (a.id!=b.id)
    return HP_CHANGED(input)||HP_CHANGED(drive)||HP_CHANGED(preTrim)||HP_CHANGED(preOn)||
        HP_CHANGED(lf)||HP_CHANGED(lg)||HP_CHANGED(lmf)||HP_CHANGED(lmg)||HP_CHANGED(hmf)||HP_CHANGED(hmg)||HP_CHANGED(hf)||HP_CHANGED(hg)||HP_CHANGED(eqOn)||
        HP_CHANGED(hpFreq)||HP_CHANGED(hpOn)||HP_CHANGED(lpFreq)||HP_CHANGED(lpOn)||
        HP_CHANGED(reduction)||HP_CHANGED(makeup)||HP_CHANGED(limit)||HP_CHANGED(sc)||HP_CHANGED(compOn)||
        HP_CHANGED(even)||HP_CHANGED(odd)||HP_CHANGED(harmonic)||HP_CHANGED(harmOn)||HP_CHANGED(mix);
#undef HP_CHANGED
}

// Fixed 4x, linear phase: two 129-tap FIRs, each delayed 64 high-rate samples.
// Decimator evaluated only once per base-rate sample. No heap/locks on audio thread.
struct Oversampler {
    static constexpr int factor=4, taps=129, history=33, latency=32;
    std::array<float,taps> h{};
    std::array<std::array<float,history>,factor> phases{};
    struct Ch {
        std::array<float,2*history> up{};
        std::array<float,2*taps> down{};
        int ui=0,di=0;
        void pushUp(float x) {
            if(--ui<0) ui=history-1;
            up[ui]=up[ui+history]=x;
        }
        void pushDown(float x) {
            if(--di<0) di=taps-1;
            down[di]=down[di+taps]=x;
        }
    };
    std::array<Ch,2> ch{};
    void prepare() {
        ch={}; h={}; phases={};
        constexpr double fc=0.11875, center=(taps-1)/2.0;
        double sum=0;
        for(int i=0;i<taps;++i) {
            double n=i-center;
            double sinc=std::abs(n)<1e-10?2*fc:std::sin(2.0*pi*fc*n)/(pi*n);
            double w=0.42-0.5*std::cos(2.0*pi*i/(taps-1))+0.08*std::cos(4.0*pi*i/(taps-1));
            h[i]=float(sinc*w); sum+=h[i];
        }
        for(int i=0;i<taps;++i) { h[i]/=float(sum); phases[i%factor][i/factor]=factor*h[i]; }
    }
    // Independent accumulator chains let compilers use portable SIMD without
    // enabling unsafe fast-math. All taps, coefficients and delay remain intact.
    template<int N>
    static float dot(const float* coefficients,const float* x) {
        float a=0,b=0,c=0,d=0;
        int j=0;
        for(;j+3<N;j+=4) {
            a+=coefficients[j]*x[j];
            b+=coefficients[j+1]*x[j+1];
            c+=coefficients[j+2]*x[j+2];
            d+=coefficients[j+3]*x[j+3];
        }
        float y=(a+b)+(c+d);
        for(;j<N;++j)y+=coefficients[j]*x[j];
        return y;
    }
    float interpolate(int c,int p) const {
        const auto& a=ch[c];
        return dot<history>(phases[p].data(),a.up.data()+a.ui);
    }
    float decimate(int c) const {
        const auto& a=ch[c];
        return dot<taps>(h.data(),a.down.data()+a.di);
    }
};

class Engine {
public:
    static constexpr int latency=Oversampler::latency;
    void prepare(double sampleRate, const Params& initial={}) {
        fs=float(std::isfinite(sampleRate)?std::clamp(sampleRate,8000.0,768000.0):48000.0)*Oversampler::factor;
        os.prepare(); channel={}; dry={}; dryIndex=0;
        p=target=bounded(initial); smooth=std::pow(pole(0.018f,fs),32.f); fastAttack=pole(0.010f,fs);
        fastRelease=pole(0.065f,fs); slowAttack=pole(0.40f,fs);
        slowReleaseShort=pole(1.0f,fs); slowReleaseLong=pole(7.5f,fs);
        detectorAttack=pole(0.0015f,fs); detectorRelease=pole(0.045f,fs);
        bassPole=pole(1.f/(2*pi*155.f),fs); dcPole=pole(1.f/(2*pi*8.f),fs);
        colorPole=pole(1.f/(2*pi*18000.f),fs);
        fast=tail=detector=gr=0; tick=0; configure();
        agc.prepare(fs/Oversampler::factor, target.agc>.5f);
    }
    void setParams(const Params& next) {
        const auto v=bounded(next);
        agc.setEnabled(v.agc>.5f);
        if(v.agc>.5f && toneControlsChanged(v,target))agc.rearm();
        target=v;
    }
    void restoreAgc(float saved,bool immediate=true){agc.restore(saved,immediate);}
    void clearAgc(){agc.clearEstimate();}
    float agcAppliedDb() const{return agc.appliedDb();}
    float agcSavedDb() const{return agc.savedDb();}
    bool agcHasEstimate() const{return agc.hasEstimate();}
    bool agcLearning() const{return agc.isLearning();}
    float reductionDb() const { return gr; }
    void processFrame(float* samples, int channels) {
        channels=std::clamp(channels,1,2);
        float aligned[2]{}, processed[2]{};
        for(int c=0;c<channels;++c) {
            float x=sane(samples[c]); aligned[c]=dry[c][dryIndex];
            dry[c][dryIndex]=x; os.ch[c].pushUp(x);
        }
        for(int phase=0;phase<Oversampler::factor;++phase) {
            if((tick++&31)==0) { if(stepParams()) configure(); }
            float x[2]{}, peak=0;
            for(int c=0;c<channels;++c) {
                auto& s=channel[c];
                float a=os.interpolate(c,phase)*inputGain;
                // Independent broadband Class-A-inspired biased soft transfer and LF core color.
                float lo=s.bass.low(a,bassPole);
                float y=a;
                if(preWet>1.e-5f) {
                    const float t=std::tanh(a*preK+preBias);
                    const float soft=(t-preBiasT)*preNorm;
                    const float core=std::tanh(lo*preK*1.35f)/(preK*1.35f)-lo;
                    float residual=s.preDc.high((soft-a)+0.23f*core,dcPole);
                    residual=s.preColor.low(residual,colorPole);
                    y=a+preWet*residual;
                } else {
                    s.preDc.high(0,dcPole); s.preColor.low(0,colorPole);
                }
                y*=preGain;
                const float hp=s.hp.tick(y); y+=hpWet*(hp-y);
                for(auto& f:s.eq) y=f.tick(y);
                const float lp=s.lp.tick(y); y+=lpWet*(lp-y);
                x[c]=y;
                float side=s.side.high(y,scPole);
                peak=std::max(peak,std::abs(side));
            }
            // Shared stereo detector keeps image stable. Optical modeling from response behavior.
            detector=slew(detector,peak,peak>detector?detectorAttack:detectorRelease);
            const float over=toDb(detector)-threshold;
            const float desired=clamp(knee(over,8.f)*(1.f-1.f/ratio),0,40);
            fast=slew(fast,desired,desired>fast?fastAttack:fastRelease);
            float memory=clamp(tail/24.f,0,1);
            // Longer release when held in gain reduction.
            const float slowRel=slowReleaseShort+(slowReleaseLong-slowReleaseShort)*memory;
            tail=slew(tail,desired,desired>tail?slowAttack:slowRel);
            gr=std::max(fast,0.50f*fast+0.50f*tail)*compWet;
            const float gain=gr==0.f?compGain:db(-gr)*compGain;
            for(int c=0;c<channels;++c) {
                auto& s=channel[c];
                float y=x[c]*gain;
                if(harmWet>1.e-5f) {
                    // Independent even and odd nonlinear residuals, not an FFT harmonic extractor.
                    const float u=std::tanh(harmK*y);
                    const float evenTerm=s.harmDc.high(u*u,dcPole) / harmK;
                    const float oddTerm=u/harmK-y;
                    y+=harmWet*(evenAmt*evenTerm+oddAmt*oddTerm);
                } else s.harmDc.high(0,dcPole);
                os.ch[c].pushDown(sane(y));
                if(phase==0) processed[c]=os.decimate(c);
            }
        }
        float mixed[2]{}; double a=0,b=0;
        for(int c=0;c<channels;++c) {
            mixed[c]=sane(aligned[c]+wetMix*(processed[c]-aligned[c]));
            if(agc.isLearning()){a+=double(aligned[c])*aligned[c];b+=double(mixed[c])*mixed[c];}
        }
        const float compensation=agc.tick(a/channels,b/channels,target.bypass>.5f);
        for(int c=0;c<channels;++c)
            samples[c]=sane((1.f-bypassWet)*mixed[c]*compensation*outputGain+bypassWet*aligned[c]);
        if(++dryIndex==latency) dryIndex=0;
    }
private:
    struct Channel {
        OnePole bass,preDc,preColor,side,harmDc;
        std::array<Biquad,4> eq{};
        Biquad hp,lp;
    };
    std::array<Channel,2> channel{};
    std::array<std::array<float,latency>,2> dry{};
    Oversampler os;
    AutoGain agc;
    Params p{},target{};
    float fs=192000,smooth=0,fastAttack=0,fastRelease=0,slowAttack=0,slowReleaseShort=0,slowReleaseLong=0;
    float detectorAttack=0,detectorRelease=0,bassPole=0,dcPole=0,colorPole=0,scPole=0;
    float fast=0,tail=0,detector=0,gr=0;
    float hpWet=0,lpWet=0;
    float inputGain=1,preGain=1,preWet=0,preK=1,preBias=0,preBiasT=0,preNorm=1;
    float threshold=0,ratio=3,compWet=0,compGain=1,harmWet=0,harmK=1,evenAmt=0,oddAmt=0,wetMix=1,outputGain=1,bypassWet=0;
    int dryIndex=0;
    unsigned tick=0;
    static float slew(float prev,float next,float a) { return next+(prev-next)*a; }
    static float knee(float x,float width) {
        if(x<=-width*0.5f) return 0;
        if(x>= width*0.5f) return x;
        x+=width*0.5f; return x*x/(2*width);
    }
    bool stepParams() {
        bool changed=false;
        const float a=smooth;
#define EMBER_SMOOTH(v) if(p.v!=target.v) { changed=true; const float next=slew(p.v,target.v,a); p.v=(std::abs(p.v-target.v)<1.e-4f || next==p.v)?target.v:next; }
        EMBER_SMOOTH(input); EMBER_SMOOTH(drive); EMBER_SMOOTH(preTrim); EMBER_SMOOTH(preOn);
        EMBER_SMOOTH(lf); EMBER_SMOOTH(lg); EMBER_SMOOTH(lmf); EMBER_SMOOTH(lmg);
        EMBER_SMOOTH(hmf); EMBER_SMOOTH(hmg); EMBER_SMOOTH(hf); EMBER_SMOOTH(hg); EMBER_SMOOTH(eqOn);
        EMBER_SMOOTH(hpFreq); EMBER_SMOOTH(hpOn); EMBER_SMOOTH(lpFreq); EMBER_SMOOTH(lpOn);
        EMBER_SMOOTH(reduction); EMBER_SMOOTH(makeup); EMBER_SMOOTH(limit); EMBER_SMOOTH(sc); EMBER_SMOOTH(compOn);
        EMBER_SMOOTH(even); EMBER_SMOOTH(odd); EMBER_SMOOTH(harmonic); EMBER_SMOOTH(harmOn);
        EMBER_SMOOTH(mix); EMBER_SMOOTH(output); EMBER_SMOOTH(bypass);
#undef EMBER_SMOOTH
        return changed;
    }
    void configure() {
        inputGain=db(p.input*clamp(p.preOn,0,1));
        preGain=db(p.preTrim*clamp(p.preOn,0,1));
        const float d=clamp(p.drive*0.01f,0,1);
        preWet=d*clamp(p.preOn,0,1);
        preK=1.5f+6.f*d; preBias=0.18f+0.10f*d; preBiasT=std::tanh(preBias);
        preNorm=1.f/(preK*(1.f-preBiasT*preBiasT));
        const float eq=clamp(p.eqOn,0,1);
        hpWet=eq*clamp(p.hpOn,0,1); lpWet=eq*clamp(p.lpOn,0,1);
        auto updatePair=[&](Biquad& left,Biquad& right,Biquad::Type type,float freq,float gain) {
            if(left.configure(type,freq,gain,fs))right.copyCoefficientsFrom(left);
        };
        updatePair(channel[0].hp,channel[1].hp,Biquad::highPass,p.hpFreq,0);
        updatePair(channel[0].lp,channel[1].lp,Biquad::lowPass,p.lpFreq,0);
        updatePair(channel[0].eq[0],channel[1].eq[0],Biquad::lowShelf,p.lf,p.lg*eq);
        updatePair(channel[0].eq[1],channel[1].eq[1],Biquad::bell,p.lmf,p.lmg*eq);
        updatePair(channel[0].eq[2],channel[1].eq[2],Biquad::bell,p.hmf,p.hmg*eq);
        updatePair(channel[0].eq[3],channel[1].eq[3],Biquad::highShelf,p.hf,p.hg*eq);
        threshold=-48.f*clamp(p.reduction*0.01f,0,1);
        // No reduction at zero; ramp in smoothly at the first 3 percent.
        compWet=clamp(p.compOn,0,1)*clamp(p.reduction/3.f,0,1);
        ratio=3.f+17.f*clamp(p.limit,0,1);
        compGain=db(p.makeup*clamp(p.compOn,0,1));
        scPole=pole(1.f/(2*pi*clamp(p.sc,20,350)),fs);
        harmWet=clamp(p.harmOn,0,1)*clamp(p.harmonic*0.01f,0,1);
        harmK=2.3f;
        evenAmt=0.65f*clamp(p.even*0.01f,0,1);
        oddAmt=0.72f*clamp(p.odd*0.01f,0,1);
        wetMix=clamp(p.mix*0.01f,0,1); outputGain=db(p.output);
        bypassWet=clamp(p.bypass,0,1);
    }
};
}

