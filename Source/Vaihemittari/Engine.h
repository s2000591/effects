#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace vaihe {
constexpr double pi=3.141592653589793;
struct Settings {
    float ms=0, hz=60;
    bool invert=false, rotate=false, useB=false;
};
inline float clean(float x) { return std::isfinite(x)?x:0.f; }
inline double coefficient(double hz,double rate) {
    double t=std::tan(pi*hz/rate);
    return (t-1)/(t+1);
}
struct Allpass {
    double x=0,y=0;
    float tick(float v,double a) {
        y=a*(v-y)+x;
        x=v;
        return (float)y;
    }
};
struct Pair { float l=0,r=0; };
inline Pair blend(Pair x,Pair y,float f) {
    return {x.l+(y.l-x.l)*f,x.r+(y.r-x.r)*f};
}
struct Frame { Pair dry,kick,out; };
struct Engine {
    std::vector<Pair> bass,key;
    int pos=0, latency=0;
    double rate=48000, energyA=0,energyB=0;
    float slew=0, rms=0, advance=0, sign=1, phase=0, select=0, monitor=0, delta=0, gain=1;
    double pole=0,target=0;
    Allpass left,right;
    Settings s;
    bool difference=false,sum=false,match=true,initial=true;

    void prepare(double sr) {
        rate=sr; latency=(int)std::ceil(.012*sr);
        bass.resize(2*latency+4); key.resize(bass.size());
        slew=(float)(1-std::exp(-1/(.004*sr)));
        rms=(float)(1-std::exp(-1/(.45*sr)));
        reset();
    }
    void reset() {
        std::fill(bass.begin(),bass.end(),Pair{});
        std::fill(key.begin(),key.end(),Pair{});
        pos=0; left={}; right={}; energyA=energyB=0; gain=1; initial=true;
    }
    void configure(Settings cfg,bool listen,bool compensate,bool diff=false) {
        s=cfg; sum=listen; match=compensate; difference=diff;
        target=coefficient(s.hz,rate);
        if(initial) {
            sign=s.invert?-1.f:1.f; phase=s.rotate; pole=target;
            advance=s.ms; select=s.useB; monitor=sum; delta=difference; initial=false;
        }
    }
    int index(int age) const { int i=pos-age;return i<0?i+(int)bass.size():i; }
    Frame tick(Pair x,Pair k,bool bypass=false) {
        bass[(size_t)pos]={clean(x.l),clean(x.r)};
        key[(size_t)pos]={clean(k.l),clean(k.r)};
        Pair a=bass[(size_t)index(latency)], drum=key[(size_t)index(latency)];
        auto smooth=[&](float& v,float t){ float old=v; v+=slew*(t-v); if(v==old || std::abs(v-t)<.00002f)v=t; };
        smooth(advance,s.ms); smooth(sign,s.invert?-1.f:1.f);
        smooth(phase,s.rotate); smooth(select,s.useB); smooth(monitor,sum); smooth(delta,difference);
        pole+=slew*(target-pole);
        double delay=std::clamp(latency+advance*.001*rate,0.,2.*latency);
        int n=(int)delay;
        auto raw=blend(bass[(size_t)index(n)],bass[(size_t)index(n+1)],(float)(delay-n));
        Pair b=blend(raw,{left.tick(raw.l,pole),right.tick(raw.r,pole)},phase);
        b.l*=sign;b.r*=sign;
        if(++pos==(int)bass.size()) pos=0;
        auto power=[drum](Pair t){
            double l=t.l+drum.l,r=t.r+drum.r;return l*l+r*r;
        };
        energyA+=rms*(power(a)-energyA); energyB+=rms*(power(b)-energyB);
        float g=1;
        if(match && energyA>1e-8 && energyB>1e-8)
            g=(float)std::sqrt(std::clamp(energyA/energyB,.25,4.));
        gain+=rms*4*(g-gain);
        auto channel=[&](float dry,float test,float kick){
            float normal=dry+select*(test-dry);
            float ref=dry+kick;
            float preview=.5f*(ref+select*((test+kick)*gain-ref));
            // Null the time-aligned dry path, independent of audition gain and kick.
            const float regular=normal+monitor*(preview-normal);
            const float residual=.5f*(test-dry);
            return clean(delta==1.f ? residual : regular+delta*(residual-regular));
        };
        Pair out=bypass?a:Pair{channel(a.l,b.l,drum.l),channel(a.r,b.r,drum.r)};
        return {a,drum,out};
    }
};
}
