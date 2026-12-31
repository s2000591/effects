#pragma once
#include <algorithm>
#include <array>
#include "../Common/AutoGain.h"
#include <cmath>
#include "Mastering.h"

namespace mixbus {
inline float amp(float db){return std::pow(10.f,db*.05f);}
inline float db(float x){return 20*std::log10(std::max(1.e-7f,x));}
using Values=std::array<float,8>;
enum Style {clean,fet,allIn,opto,rms160,bus,bridge,variMu,styleCount};
struct Profile {const char* name;const char* hint;float ratio,attack,release,knee;};
constexpr Profile profiles[]={
    {"Puhdas","Tasainen lähtökohta. Kuuntele iskun alkua ja hännän pituutta.",3,12,140,6},
    {"76 / FET","Nopea tartunta. Kokeile virveliin tai lauluun.",4,.4f,100,3},
    {"76 / All Buttons","Puraiseva rinnakkaisääni. Kokeile rummuille pienellä Mix-arvolla.",16,.08f,65,2},
    {"2A / Opto","Pehmeä tasaus. Pitkä ääni jättää vaimennuksen viipymään.",3,10,90,12},
    {"160 / RMS","Selvä kynnys. Kuuntele basson ja bassorummun erottelua.",4,5,120,0},
    {"4000 / Bus","Hitaampi alku päästää iskun läpi. Kokeile koko rumpuryhmälle.",2,30,300,5},
    {"33609 / Diodi","Tukeva runko. Kokeile perkussioille ja bussille.",3,3,400,7},
    {"670 / Vari-Mu","Suhde kiristyy voimakkaissa kohdissa. Kokeile jousille ja padeille.",3,.2f,300,14}
};
inline float compression(float x,const Values& v,int style=clean){
    float above=x-v[0],k=v[4];
    float ratio=v[1];
    if(style==variMu)ratio=1+(ratio-1)*std::clamp(.24f+.055f*above,.16f,1.9f);
    float slope=1-1/ratio;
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
    mixdsp::AutoGain stereoMatch;
    int style=clean;
    kfx::inspect::Ceiling tp;
    int tpMode=0;
    float tpMix=0;
    float rmsPower=0,rmsRate=0,memory=0,charge=0,colour=0,drive=0;
    void prepare(double rate){
        *this=Engine{};sr=float(rate);delay=std::clamp(int(sr*.003f),1,2047);
        stereoMatch.prepare(rate);tp.prepare(rate);
        smoothing=1-std::exp(-200/sr);agc=1-std::exp(-1.6f/sr);
    }
    void configure(const Values& settings,int kind,int selected=clean){
        v=settings;
        auto pole=[&](float ms){return 1-std::exp(-1000/(sr*ms));};
        if(kind==0){
            attack=pole(v[2]);release=pole(v[3]);filter=1-std::exp(-6.283185f*v[5]/sr);
            level=amp(v[7]);
            style=std::clamp(selected,0,int(styleCount)-1);
            rmsRate=pole(style==rms160?8.f:style==opto?4.f:2.f);
            charge=pole(450.f);
            constexpr float driveLevels[]={0,.65f,3.8f,.42f,.25f,.18f,1.65f,.92f};
            drive=driveLevels[style];
        }
        if(kind==1){filter=1-std::exp(-6.283185f*v[1]/sr);level=amp(v[3]);}
        if(kind==2){level=amp(v[0]);limit=amp(v[1]);release=pole(v[2]);}
    }
    void process(float& l,float& r,int kind,bool autoGain,bool difference,bool external=false,float sl=0,float srgt=0){
        if(!std::isfinite(l))l=0;
        if(!std::isfinite(r))r=0;
        if(kind==0){
            float input[2]={external?sl:l,external?srgt:r},peak=0;
            for(int i=0;i<2;i++){
                hp[i]+=filter*(input[i]-hp[i]);
                peak=std::max(peak,std::abs(input[i]-(v[5]>0?hp[i]:0.f)));
            }
            rmsPower+=rmsRate*(peak*peak-rmsPower);
            memory+=charge*(gr-memory);
            float rms=std::sqrt(std::max(0.f,rmsPower));
            float amount=std::clamp(memory*.1f,0.f,1.f);
            float rise=attack,fall=release;
            // Keep the transfer curve controllable while changing the detector,
            // recovery memory and gain cell independently of the starting values.
            switch(style){
                case fet:fall*=1.f+.35f*amount;break;
                case allIn:rise*=.35f+.65f*std::clamp(gr*.2f,0.f,1.f);
                    fall*=1.3f-.8f*amount;break;
                case opto:peak=rms;fall/=(1.f+24.f*amount*amount*
                    std::clamp(memory/(gr+.05f)-.5f,0.f,1.f));break;
                case rms160:peak=rms;rise*=1+std::min(3.f,peak*4);fall*=.7f+amount;break;
                case bus:peak=.55f*peak+.45f*rms;fall/=1+amount;break;
                case bridge:peak=.8f*peak+.2f*rms;fall/=1+2*amount;break;
                case variMu:fall/=1+5*amount;break;
                default:break;
            }
            detector=db(peak);
            float target=compression(detector,v,style);
            gr+=(target-gr)*std::min(1.f,target>gr?rise:fall);
            float gain=amp(-gr),power=(l*l+r*r)*.5f;
            colour+=smoothing*(drive-colour);
            auto cell=[&](float x){
                float y=x*gain;
                return colour<.001f?y:std::tanh(colour*y)/colour;
            };
            float a=cell(l),b=cell(r);
            energy+=agc*(power-energy);compressed+=agc*(.5f*(a*a+b*b)-compressed);
            if(++clock>=64){
                clock=0;
                float wanted=autoGain&&energy>1.e-7f?std::clamp(10*std::log10(energy/std::max(compressed,1.e-12f)),0.f,9.f):0.f;
                makeup+=(wanted-makeup)*(1-std::exp(-64.f/(sr*(autoGain?.45f:.03f))));
                match=amp(makeup);
            }
            mix+=smoothing*(v[6]*.01f-mix);
            delta+=smoothing*(float(difference)-delta);
            auto blend=[&](float x,float wet){
                float normal=(x+mix*(wet*match-x))*level;
                return normal+delta*((x-wet)-normal);
            };
            l=blend(l,a);r=blend(r,b);
        }else if(kind==1){
            float m=.5f*(l+r),s=.5f*(l-r);
            low+=filter*(s-low);
            width+=smoothing*(v[0]*.01f-width);cut+=smoothing*(float(v[1]>0)-cut);
            mono+=smoothing*(float(v[2]==1)-mono);side+=smoothing*(float(v[2]==2)-side);
            s=(s-cut*low)*width;
            // Only measure the normal stereo path. Solo monitoring fades the
            // correction out with the existing mid/side crossfade.
            const float factor=stereoMatch.process(l,r,m+s,m-s,autoGain);
            const float stereo=1.f-std::clamp(mono+side,0.f,1.f);
            const float trim=level*(1.f+stereo*(factor-1.f));
            l=((1-side)*m+(1-mono)*s)*trim;
            r=((1-side)*m-(1-mono)*s)*trim;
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
            auto safe=tp.tick({a,b},limit,release,tpMode==2?8:4);
            tpMix=std::clamp(tpMix+(tpMode?1.f:-1.f)/delay,0.f,1.f);
            l+=tpMix*(safe.l-l);r+=tpMix*(safe.r-r);
            gr=-db(gain+tpMix*(tp.env-gain));
        }
    }
};
}
