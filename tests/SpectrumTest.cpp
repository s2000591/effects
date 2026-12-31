#include "../Source/Spektrip/Spectrum.h"
#include <iostream>
#include <cstdlib>
using namespace spectrum;
void check(bool value){if(!value)std::abort();}
int main(){
    float low=100,high=-100;
    Engine e;
    for(int rate:{44100,48000,88200,96000,192000}){
        e.prepare(rate);
        check(e.N==(rate==192000?8192:rate>=88200?4096:2048));
        Params active;
        double in=0,out=0;
        for(int i=0;i<rate*2;i++){
            float l=float(.125*std::sin(6.283185307179586*1000*i/rate)),r=l;
            if(i>=rate)in+=l*l;
            e.process(l,r,active);
            if(i>=rate)out+=l*l;
        }
        float db=float(10*std::log10(out/in));
        check(std::isfinite(db)&&db<-3);
        low=std::min(low,db);high=std::max(high,db);
        e.prepare(rate);
        active.output=2;
        for(int i=0;i<3*e.N;i++){
            float l=i==e.N-1?.3f:0,r=-l;
            e.process(l,r,active,i>=e.N);
            if(i>=e.N)check(l==(i==2*e.N-1?.3f:0)&&r==-l);
        }
        e.prepare(rate);
        Params p;p.depth=p.tame=p.detail=0;
        for(auto n:e.count)check(n>0);
        auto input=[](int t){return t<0?0.f:.6f*std::sin(.07f*t)+.18f*std::cos(.445f*t);};
        float error=0;
        for(int t=0;t<rate;t++){
            float l=input(t),r=-l;e.process(l,r,p);
            error=std::max(error,std::abs(l-input(t-e.N)));
            check(std::abs(l+r)<1.e-5f);
        }
        std::cout<<"rate "<<rate<<" unity error "<<error<<std::endl;
        check(error<2.e-5f&&e.frames>0);
        p.frozen=true;p.target=e.reference;p.depth=1;p.tame=1;
        for(bool fine:{true,false}){
            p.fine=fine;
            for(int t=0;t<rate;t++){
                float l=.5f*std::sin(.65f*t),r=0;e.process(l,r,p);
                check(std::isfinite(l)&&(t<2*e.N||r==0));
            }
            std::cout<<"ref "<<(e.reference==p.target)<<" min "<<*std::min_element(e.gain.begin(),e.gain.end())<<std::endl;
            check(e.reference==p.target&&*std::min_element(e.gain.begin(),e.gain.end())<-5);
            if(!fine)for(int i=0;i<64;i+=2)check(e.gain[i]==e.gain[i+1]);
        }
        p.frozen=false;e.resetLearn();
        for(int t=0;t<rate;t++){float l=0,r=0;e.process(l,r,p);check(std::isfinite(l));}
        e.resetLearn();check(e.frames==0);
    }
    std::cout<<"1 kHz spread "<<high-low<<" dB"<<std::endl;
    check(high-low<1);
}
