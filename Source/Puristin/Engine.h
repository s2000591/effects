#pragma once
#include <algorithm>
#include <array>
#include <cmath>

namespace puristin {
using Bands=std::array<float,4>;
struct Settings {
    int model=1,circuit=0;
    float amount=.4f,punch=.55f,link=.25f,mix=1,output=0;
    bool match=true;
    int solo=-1;
    Bands threshold{-18,-21,-24,-27};
};
struct Model {float ratio,attack,release,drive,lift;};
constexpr Model models[]={{1.7f,15,180,0,0},{3,6,95,0,0},{5,3,68,1.8f,0},{9,1,55,2.8f,1}};
inline float db(float x){return 20.f*std::log10(std::max(x,1.e-7f));}
inline float amp(float x){return std::pow(10.f,x*.05f);}

// Eight seconds of non-silent 10 ms frames. Store distributions, never audio.
struct Listener {
    int hist[4][97]{},count=0;
    double sum=0;
    float peak=0;
    Settings proposal;
    void observe(const Bands& maxima,float power,float crestPeak){
        if(power<1.e-7f||count>=800)return;
        for(int i=0;i<4;i++)++hist[i][std::clamp(int(96+db(maxima[i])),0,96)];
        sum+=power;peak=std::max(peak,crestPeak);
        if(++count!=800)return;
        float crest=db(peak/std::sqrt(float(sum/count)));
        proposal.punch=std::clamp(.85f-.026f*crest,.25f,.8f);
        proposal.amount=std::clamp(.13f+.019f*crest,.22f,.58f);
        proposal.model=crest<9?0:1;
        proposal.link=crest<9?.36f:.18f;
        for(int i=0;i<4;i++){
            int n=0,j=0;
            while(j<96&&(n+=hist[i][j])<720)++j;
            proposal.threshold[i]=std::clamp(float(j-96)-4.f,-54.f,-3.f);
        }
    }
};
class Engine {
    Bands audition{};
    float pole[3]{},low[2][3]{},smooth=0,energyRate=0;
    int tick=0,period=48,frame=0;
    Bands maxima{},blockPeak{},gain{1,1,1,1},goal{1,1,1,1};
    float inEnergy=0,outEnergy=0,framePower=0,framePeak=0,wet=0,drive=0,level=1;
    float step(float ms)const{return 1-std::exp(-1.f/ms);}
    Bands history[6]{},memory[6]{};
    void update(const Settings& s){
        const auto m=models[std::clamp(s.model,0,3)];
        Bands over{};
        for(int i=0;i<4;i++)over[i]=db(blockPeak[i])-s.threshold[i]+(s.amount-.4f)*16;
        // Six detector paths see identical peaks. Only one gain path feeds the output.
        for(int c=0;c<6;c++){
            Bands target{};
            float common=0;
            constexpr float knees[]={6,12,8,2,4,16};
            float k=knees[c];
            for(int i=0;i<4;i++){
                float x=over[i],ratio=m.ratio;
                if(c==1)ratio=1+(ratio-1)*.7f;
                if(c==2)ratio+=.9f;
                if(c==3)ratio+=2;
                if(c==5)ratio=1+(ratio-1)*std::clamp(.24f+.05f*x,.18f,1.5f);
                float knee=x<=-k/2?0:x>=k/2?x:(x+k/2)*(x+k/2)/(2*k);
                float lift=m.lift*std::clamp(-x*.32f,0.f,6.f)*std::clamp((x+45)/20,0.f,1.f);
                target[i]=std::min(24.f,knee*(1-1/ratio)*std::min(1.f,s.amount*2))-lift*s.amount;
                common=std::max(common,target[i]);
            }
            float strongest=0;
            for(int i=0;i<4;i++){
                float wanted=target[i]+s.link*(common-target[i]);
                float& gr=history[c][i];
                float& slow=memory[c][i];
                slow+=.003f*(std::max(gr,0.f)-slow);
                float a=m.attack,r=m.release;
                switch(c){
                    case 1:a*=2.6f;r*=2+std::min(6.f,slow);break; // photocell memory
                    case 2:a*=.55f;r*=1.2f+.18f*slow;break; // bridge
                    case 3:a*=.09f;r*=.53f;break; // fast FET
                    case 4:a*=.75f;r*=.82f;break; // VCA
                    case 5:a*=1.8f;r*=2.4f+.24f*slow;break; // progressive ratio
                }
                float timing=wanted>gr?a*(.15f+2.7f*s.punch):r;
                gr+=step(timing*(1.45f-.24f*i)*(1-s.link)+timing*s.link)*(wanted-gr);
                strongest=std::max(strongest,gr);
            }
            compare[c]=strongest;
        }
        reduction=history[std::clamp(s.circuit,0,5)];
        for(int i=0;i<4;i++)goal[i]=amp(-reduction[i]);
        blockPeak={};
        float correction=s.match&&inEnergy>1.e-7f&&outEnergy>1.e-9f?
            std::clamp(10.f*std::log10(inEnergy/outEnergy),-6.f,6.f):0.f;
        makeup+=step(s.match?450.f:25.f)*(correction-makeup);
        level=amp(s.output);
        matchGain=amp(makeup);
    }
    float outputGain=1,matchGain=1;
public:
    Listener listener;
    bool listening=false;
    Bands reduction{};
    std::array<float,6> compare{};
    float makeup=0;
    void prepare(double rate){
        *this=Engine{};
        float sr=float(rate);
        period=std::max(1,int(sr*.001f+.5f));
        int i=0;
        for(float f:{100.f,500.f,5000.f})pole[i++]=1-std::exp(-6.2831853f*f/sr);
        smooth=1-std::exp(-500.f/sr);energyRate=1-std::exp(-1.25f/sr);
    }
    void start(){listener=Listener{};listening=true;maxima={};frame=0;framePower=framePeak=0;}
    void process(float& left,float& right,const Settings& s){
        float x[2]={left,right},y[2]{};
        const float targetMix=s.mix*std::min(1.f,10*s.amount);
        wet+=smooth*(targetMix-wet);
        if(std::abs(wet-targetMix)<.00001f)wet=targetMix;
        float colour=s.circuit==2?1.9f:s.circuit==3?.6f:s.circuit==5?1.1f:0.f;
        drive+=smooth*((models[std::clamp(s.model,0,3)].drive+colour)*s.amount-drive);
        outputGain+=smooth*(level-outputGain);
        for(int i=0;i<4;i++)gain[i]+=smooth*(goal[i]-gain[i]);
        float amount=0;
        for(int i=0;i<4;i++){
            float target=s.solo==i?1.f:0.f;
            audition[i]+=smooth*(target-audition[i]);
            if(std::abs(audition[i]-target)<.00001f)audition[i]=target;
            amount+=audition[i];
        }
        float monitor[2]{};
        for(int c=0;c<2;c++){
            if(!std::isfinite(x[c]))x[c]=0;
            // Differences of lowpasses telescope to the original at unity.
            float previous=0,v=0;
            for(int i=0;i<4;i++){
                float next=x[c];
                if(i<3){low[c][i]+=pole[i]*(next-low[c][i]);next=low[c][i];}
                const float band=next-previous;previous=next;
                blockPeak[i]=std::max(blockPeak[i],std::abs(band));
                if(listening)maxima[i]=std::max(maxima[i],std::abs(band));
                float a=band*gain[i];
                float processed=drive>.001f?std::tanh(a*drive)/drive:a;
                v+=processed;
                monitor[c]+=audition[i]*(band+wet*(processed*matchGain-band));
            }
            y[c]=v;
        }
        float power=.5f*(x[0]*x[0]+x[1]*x[1]);
        inEnergy+=energyRate*(power-inEnergy);
        outEnergy+=energyRate*(.5f*(y[0]*y[0]+y[1]*y[1])-outEnergy);
        if(listening){
            framePower+=power;framePeak=std::max({framePeak,std::abs(x[0]),std::abs(x[1])});
            if(++frame==period*10){
                listener.observe(maxima,framePower/frame,framePeak);
                maxima={};framePeak=framePower=0;frame=0;
                if(listener.count==800)listening=false;
            }
        }
        if(++tick==period){update(s);tick=0;}
        // Match only the processed branch. Even a recently learned boost
        // must never leak into a dry A/B comparison.
        left=(x[0]+wet*(y[0]*matchGain-x[0]))*outputGain;
        right=(x[1]+wet*(y[1]*matchGain-x[1]))*outputGain;
        if(amount>0){
            left=left*(1-amount)+monitor[0]*outputGain;
            right=right*(1-amount)+monitor[1]*outputGain;
        }
    }
};
}
