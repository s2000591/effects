#include "../Source/Puristin/Engine.h"
#include <iostream>
#include <cstdlib>
using namespace puristin;
void check(bool value){if(!value)std::abort();}
float hit(int i,int rate){
    double t=double(i)/rate,env=std::fmod(t,.5);
    return float(.79*std::exp(-13*env)*std::sin(360*t)+.18*std::exp(-90*std::fmod(t,.125))*std::sin(41390*t));
}
int main(){
    { Engine e;e.prepare(48000);Settings s;s.amount=.8f;
      for(int i=0;i<480;i++){float l=.85f,r=.85f;e.process(l,r,s);}
      auto attack=e.compare;
      for(int i=0;i<7200;i++){float l=0,r=0;e.process(l,r,s);}
      for(int i=0;i<6;i++)std::cout<<"circuit "<<i<<" attack "<<attack[i]<<" tail "<<e.compare[i]<<std::endl;
      check(attack[3]>attack[1]&&attack[2]>attack[4]&&e.compare[1]>e.compare[3]);
    }
    for(int rate:{44100,48000,96000}){
        Engine e;e.prepare(rate);e.start();
        Settings s;s.mix=0;
        for(int i=0;i<rate;i++){float l=0,r=0;e.process(l,r,s);check(l==0&&r==0);}
        check(e.listener.count==0);
        for(int i=0;i<9*rate;i++){
            float x=hit(i,rate),l=x,r=-x;e.process(l,r,s);
            check(l==x&&r==-x);
        }
        check(!e.listening&&e.listener.count==800);
        auto learned=e.listener.proposal;
        check(learned.threshold[0]>learned.threshold[3]);
        for(int model=0;model<4;model++){
            e.prepare(rate);s=learned;s.model=model;
            double a=0,b=0;
            for(int i=0;i<7*rate;i++){
                float x=hit(i,rate),l=x,r=-x;
                e.process(l,r,s);check(std::isfinite(l)&&l==-r&&std::abs(e.makeup)<=6.001f);
                if(i>=5*rate){a+=x*x;b+=l*l;}
            }
            double delta=10*std::log10(b/a);
            std::cout<<rate<<" model "<<model<<" RMS delta "<<delta<<" dB, gain "<<e.makeup<<std::endl;
            check(std::abs(delta)<.7&&e.makeup>.05f);
            s.mix=0;
            for(int i=0;i<rate/10;i++){
                float l=.25f,r=-.13f;e.process(l,r,s);
                if(i>rate/20)check(l==.25f&&r==-.13f);
            }
        }
        e.prepare(rate);s.match=false;s.amount=0;
        for(int i=0;i<rate;i++){float l=.3f,r=0;e.process(l,r,s);check(l==.3f&&r==0);}
    }
}
