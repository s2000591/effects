#pragma once
#include "ui/EffectView.h"
#include "Mastering.h"

namespace mixbus {
struct Detail final:kfx::EffectView {
    kfx::inspect::TruePeak before,after;
    std::array<float,3> mid{},side{};
    float lp[2][2]{},inPeak=0,outPeak=0,maximum=0;
    Detail():EffectView(C(0xff76dcc7)){
        before.prepare();after.prepare();
    }
    void mouseDown(const juce::MouseEvent&)override{inPeak=outPeak=maximum=0;}
    void update(kfx::EffectTrace& t,double sr,float gr){
        if(sr<=0)return;
        if constexpr(MIX_KIND==2){
            maximum=std::max(maximum,gr);
            t.drain([&](Frame f){
                inPeak=std::max(inPeak,before.tick({f.rawL,f.rawR}));
                outPeak=std::max(outPeak,after.tick({f.left,f.right}));
            });
        }else{
            read(t,sr);
            if constexpr(MIX_KIND==1){
                mid={};side={};
                float a=1-std::exp(-754/rate),b=1-std::exp(-12566/rate);
                for(auto& channel:lp)channel[0]=channel[1]=0;
                for(int i=0;i<N;i++){
                    auto f=samples[(pos+i)%N];
                    for(int j=0;j<2;++j){
                        float x=j?f.left-f.right:f.left+f.right;
                        auto& l=lp[j];auto& sum=j?side:mid;
                        l[0]+=a*(x-l[0]);l[1]+=b*(x-l[1]);
                        sum[0]+=l[0]*l[0];sum[1]+=(l[1]-l[0])*(l[1]-l[0]);sum[2]+=(x-l[1])*(x-l[1]);
                    }
                }
            }
        }
        repaint();
    }
    void paint(G& g)override{
        if constexpr(MIX_KIND==0){
            panel(g,"VIIMEISET 250 ms",S::fromUTF8("Harmaa  /  tulo      Vihreä  /  lähtö      Kulta  /  ulkoinen SC (L)"));
            history(g,0,grey,50);history(g,1,accent,50);history(g,2,gold,50);
            for(int i=0;i<=5;i++)label(g,S(250-i*50)+" ms",box.getX()+i*(box.getWidth()-35)/5,box.getBottom(),grey,55,12);
        }else if constexpr(MIX_KIND==1){
            panel(g,S::fromUTF8("STEREO   /   LÄHTÖ"),"Sivuenergian osuus kaistoittain");
            stereo(g,R(22,26,168,132));
            for(int i=0;i<3;i++){
                float sum=mid[i]+side[i],w=sum>1.e-10f?side[i]/sum:0;
                float y=46.f+i*34;
                label(g,i==0?"< 120 Hz":i==1?S::fromUTF8("120 Hz – 2 kHz"):"> 2 kHz",207,y,grey);
                g.setColour(grey.withAlpha(.2f));g.fillRect(328.f,y+6,200.f,8.f);
                g.setColour(w>.5f?gold:aqua);g.fillRect(328.f,y+6,200*w,8.f);
                label(g,sum>1.e-10f?S(100*w,1)+" %":S::fromUTF8("–"),549,y,white);
            }
        }else{
            panel(g,"TRUE PEAK   /   4x",S::fromUTF8("Huiput näkymän avaamisesta   /   nollaa painamalla"));
            auto peak=[](float x){return x>0?S(db(x),2)+" dBTP":S(S::fromUTF8("–"));};
            label(g,"Tulo   "+peak(inPeak),20,41,grey,200,17);
            label(g,"Ulos   "+peak(outPeak),222,41,outPeak>1?gold:aqua,196,17);
            label(g,"Max GR   "+S(maximum,1)+" dB",430,41,gold,180,17);
        }
    }
};
}
