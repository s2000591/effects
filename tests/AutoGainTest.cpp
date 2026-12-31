#include "../Source/Common/AutoGain.h"
#include "../Source/Mix/Bus.h"
#include "../Source/Mix/Quick.h"
#include "../Source/Spektrip/Spectrum.h"
#include "../Source/Studio/Modulation.h"
#include <iostream>
#include <cstdlib>

static void check(bool valid,const char* message) {
    if(!valid){std::cerr << message << std::endl; std::exit(1);}
}
struct Levels {
    double in=0,out=0;
    void add(float dry,float processed){in+=dry*dry;out+=processed*processed;}
    double change()const{return 10*std::log10(out/in);}
};
static void detector(int rate) {
    mixdsp::AutoGain ag;ag.prepare(rate);
    float last=1;
    for(int i=0;i<5*rate;++i){
        float g=ag.process(.2f,-.2f,.1f,-.1f,true);
        check(std::abs(g-last)<.001f,"gain step");last=g;
    }
    check(std::abs(last-2)<.001f,"6 dB cut");
    for(int i=0;i<rate;++i)last=ag.process(1.e-6f,0,1.e-8f,0,true);
    check(std::abs(last-1)<.0001f,"silence must release gain");
    for(float ratio:{.01f,10.f}){
        ag.reset();
        for(int i=0;i<5*rate;++i)ag.process(.1f,0,.1f*ratio,0,true);
        check(std::abs(ag.correctionDb()-(ratio<1?9:-12))<.01,"gain cap");
        for(int i=0;i<rate/2;++i)last=ag.process(.1f,0,.1f*ratio,0,false);
        check(std::abs(last-1)<.0001f,"switch off");
    }
}
static void transient(int rate) {
    fxp::TransientProcessor a,b;
    a.prepare(rate);b.prepare(rate);
    const float on[]={.8f,-.15f,0,1},off[]={.8f,-.15f,0,0};
    a.apply(on,{});b.apply(off,{});
    Levels matched,raw;float minDb=0,maxDb=-100;
    for(int i=0;i<7*rate;++i){
        double t=(i%(rate/2))/double(rate);
        float x=float(.22*std::exp(-20*t)*std::cos(560*t));
        float l=x,r=-x,u=x,v=-x;
        a.process(l,r);b.process(u,v);
        check(l==-r,"stereo link");
        if(i>=5*rate){
            raw.add(x,u);matched.add(x,l);
            minDb=std::min(minDb,a.correctionDb());maxDb=std::max(maxDb,a.correctionDb());
        }
    }
    std::cout << "Isku raw / matched dB " <<raw.change()<<" / "<<matched.change()<<std::endl;
    check(raw.change()>1&&std::abs(matched.change())<.6,"drum match");
    check(maxDb-minDb<.6,"must not flatten transients");
    a.reset();check(a.correctionDb()==0,"reset");
}
static void spectral(int rate) {
    spectrum::Engine e;e.prepare(rate);
    spectrum::Params p;p.match=true;p.frozen=true;p.target.fill(-100);
    p.depth=.07f;p.neighbour=p.tame=p.detail=0;
    auto input=[rate](int t){return t<0?0.f:.3f*float(std::sin(t*6200./rate));};
    Levels wet,trim;
    for(int i=0;i<8*rate;++i){
        if(i==6*rate)p.output=.5f;
        if(i==7*rate)p.mix=0;
        float l=input(i),r=-l;e.process(l,r,p);
        float dry=input(i-e.N);
        if(i>=5*rate&&i<6*rate)wet.add(dry,l);
        if(i>=6.5*rate&&i<7*rate)trim.add(dry,l);
        if(i>7.5*rate)check(std::abs(l-dry*.5f)<.0001f,"dry timing and output gain");
    }
    std::cout<<"Spektriprassi correction / residual dB "<<e.compensation.correctionDb()<<" / "<<wet.change()<<std::endl;
    check(e.compensation.correctionDb()>4&&std::abs(wet.change())<.15,"spectral match");
    check(std::abs(trim.change()+6.02)<.15,"manual output");
    // A deeper cut must hit the cap instead of chasing unity without limit.
    p.depth=.25f;p.mix=1;p.output=1;
    for(int i=0;i<5*rate;++i){float l=input(i),r=-l;e.process(l,r,p);}
    check(std::abs(e.compensation.correctionDb()-9)<.02,"spectral gain cap");
}
static void stereo(int rate) {
    mixbus::Engine e;e.prepare(rate);e.configure({200,0,0,0},1);
    Levels s;
    for(int i=0;i<6*rate;++i){
        float l=.3f,r=-.1f;
        e.process(l,r,1,true,false);
        if(i>=5*rate){s.add(.3f,l);s.add(-.1f,r);}
    }
    std::cout<<"Vaakataso correction / residual dB "<<e.stereoMatch.correctionDb()<<" / "<<s.change()<<std::endl;
    check(std::abs(s.change())<.05,"width match");
    for(int mode:{1,2}){
        e.configure({200,0,float(mode),0},1);
        for(int i=0;i<rate/2;++i){
            float l=.3f,r=-.1f;e.process(l,r,1,true,false);
            if(i>rate/4)check(std::abs(l-(mode==1?.1f:.4f))<.0001f,"monitor gain");
        }
    }
    e.prepare(rate);e.configure({100,250,0,0},1);
    for(int i=0;i<6*rate;++i){
        float l=.1f+.12f*float(std::sin(300.*i/rate)),r=.2f-l;
        e.process(l,r,1,true,false);
    }
    check(e.stereoMatch.correctionDb()>1,"mono bass match");
}
static void compression(int rate) {
    mixbus::Quick q;q.prepare(rate);q.configure(.4f,.5f,.3f,1,1);
    mixbus::Engine e;e.prepare(rate);e.configure({-16,3,10,120,0,0,100,0},0);
    Levels fast,standard;
    for(int i=0;i<6*rate;++i){
        float x=.36f*float(std::sin(2600.*i/rate));
        float l=x,r=-x,u=x,v=-x;
        q.process(l,r,true,false);e.process(u,v,0,true,false);
        if(i>=5*rate){fast.add(x,l);standard.add(x,u);}
    }
    std::cout<<"Punnus Pika / full residual dB "<<fast.change()<<" / "<<standard.change()<<std::endl;
    check(q.correctionDb()>1&&std::abs(fast.change())<.15&&std::abs(standard.change())<.15,"compressor match");
    q.configure(.4f,.5f,.3f,0,.5f);
    float l=.34f,r=-l;q.process(l,r,true,false);
    check(l==.17f&&r==-l,"dry must bypass compensation");
    mixbus::Quick other;other.prepare(rate);q.prepare(rate);
    other.configure(.4f,.5f,.3f,1,1);
    for(int i=0;i<rate;++i){
        float a=.34f,b=-a,c=a,d=b;
        q.process(a,b,true,true);other.process(c,d,false,false);
        check(std::abs(a+c-.34f)<.00001f,"difference must exclude compensation");
    }
}
int main(){
    for(int rate:{44100,48000,96000}){
        std::cout<<rate<<" Hz"<<std::endl;
        detector(rate);transient(rate);spectral(rate);stereo(rate);compression(rate);
    }
}
