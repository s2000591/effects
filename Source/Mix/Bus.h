#pragma once
#include <algorithm>
#include <array>
#include <cmath>

namespace mixbus {
inline float amp(float db){return std::pow(10.f,db*.05f);}
inline float db(float x){return 20*std::log10(std::max(1.e-7f,x));}
using Values=std::array<float,8>;
inline float compression(float x,const Values& v){
    float above=x-v[0],k=v[4];
    float slope=1-1/v[1];
    if(above<=-k*.5f)return 0;
    if(above>=k*.5f)return slope*above;
    return slope*(above+k*.5f)*(above+k*.5f)/(2*k);
}
struct Engine {
    float gr=0,makeup=0,correlation=0,detector=0;
    float low=0,hp[2]{},ll=0,rr=0,lr=0,energy=0,compressed=0;
    float sr=48000,attack=0,release=0,filter=0,level=1,match=1,smoothing=0,agc=0;
    float mix=1,width=1,cut=0,mono=0,side=0,delta=0,limit=1,fade=0;
    int delay=0,hold=0,pos=0,clock=0;
    float buffer[2][2048]{};
    Values v{};
    void prepare(double rate){
        *this=Engine{};sr=float(rate);delay=std::clamp(int(sr*.003f),1,2047);
        smoothing=1-std::exp(-200/sr);agc=1-std::exp(-1.6f/sr);
    }
    void configure(const Values& settings,int kind){
        v=settings;
        auto pole=[&](float ms){return 1-std::exp(-1000/(sr*ms));};
        if(kind==0){
            attack=pole(v[2]);release=pole(v[3]);filter=1-std::exp(-6.283185f*v[5]/sr);
            level=amp(v[7]);
        }
        if(kind==1){filter=1-std::exp(-6.283185f*v[1]/sr);level=amp(v[3]);}
        if(kind==2){level=amp(v[0]);limit=amp(v[1]);release=pole(v[2]);}
    }
    void process(float& l,float& r,int kind,bool autoGain,bool difference){
        if(!std::isfinite(l))l=0;
        if(!std::isfinite(r))r=0;
        if(kind==0){
            float input[2]={l,r},peak=0;
            for(int i=0;i<2;i++){
                hp[i]+=filter*(input[i]-hp[i]);
                peak=std::max(peak,std::abs(input[i]-(v[5]>0?hp[i]:0.f)));
            }
            detector=db(peak);
            float target=compression(detector,v);
            gr+=(target-gr)*(target>gr?attack:release);
            float gain=amp(-gr),power=(l*l+r*r)*.5f;
            energy+=agc*(power-energy);compressed+=agc*(power*gain*gain-compressed);
            if(++clock>=64){
                clock=0;
                float wanted=autoGain&&energy>1.e-7f?std::clamp(10*std::log10(energy/std::max(compressed,1.e-12f)),0.f,9.f):0.f;
                makeup+=(wanted-makeup)*(1-std::exp(-64.f/(sr*(autoGain?.45f:.03f))));
                match=amp(makeup);
            }
            mix+=smoothing*(v[6]*.01f-mix);
            delta+=smoothing*(float(difference)-delta);
            float normal=(1+mix*(gain*match-1))*level;
            float scale=normal+delta*((1-gain)-normal);
            l*=scale;r*=scale;
        }else if(kind==1){
            float m=.5f*(l+r),s=.5f*(l-r);
            low+=filter*(s-low);
            width+=smoothing*(v[0]*.01f-width);cut+=smoothing*(float(v[1]>0)-cut);
            mono+=smoothing*(float(v[2]==1)-mono);side+=smoothing*(float(v[2]==2)-side);
            s=(s-cut*low)*width;
            l=((1-side)*m+(1-mono)*s)*level;
            r=((1-side)*m-(1-mono)*s)*level;
            ll+=agc*4*(l*l-ll);rr+=agc*4*(r*r-rr);lr+=agc*4*(l*r-lr);
            correlation=std::clamp(lr/std::sqrt(std::max(1.e-18f,ll*rr)),-1.f,1.f);
        }else{
            // Hold gain until the detected peak leaves the lookahead delay.
            float a=l*level,b=r*level;
            float needed=std::min(1.f,limit/std::max(1.e-9f,std::max(std::abs(a),std::abs(b))));
            if(needed<1-fade){fade=1-needed;hold=delay;}
            else if(hold>0)--hold;
            else fade=std::max(1-needed,fade*(1-release));
            float gain=1-fade;gr=-db(gain);
            l=std::clamp(buffer[0][pos]*gain,-limit,limit);
            r=std::clamp(buffer[1][pos]*gain,-limit,limit);
            buffer[0][pos]=a;buffer[1][pos]=b;pos=(pos+1)%delay;
        }
    }
};
}
