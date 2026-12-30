#include "../Source/Spektrip/Spectrum.h"
#include <iostream>
#include <cstdlib>
using namespace spectrum;
void check(bool value){if(!value)std::abort();}
int main(){
    for(int rate:{44100,48000,96000}){
        Engine e;e.prepare(rate);
        Params p;p.depth=p.tame=p.detail=0;
        for(auto n:e.count)check(n>=1);
        auto input=[](int t){return t<0?0.f:.6f*std::sin(.07f*t)+.18f*std::cos(.445f*t);};
        float error=0;
        for(int t=0;t<rate;t++){
            float l=input(t),r=-l;e.process(l,r,p);
            error=std::max(error,std::abs(l-input(t-Engine::N)));
            check(std::abs(l+r)<1.e-5f);
        }
        std::cout<<"rate "<<rate<<" unity error "<<error<<std::endl;
        check(error<2.e-5f&&e.frames>0);
        p.frozen=true;p.target=e.reference;p.depth=1;p.tame=1;
        for(bool fine:{true,false}){
            p.fine=fine;
            for(int t=0;t<rate;t++){
                float l=.5f*std::sin(.65f*t),r=0;e.process(l,r,p);
                check(std::isfinite(l)&&(t<2*Engine::N||r==0));
            }
            std::cout<<"ref "<<(e.reference==p.target)<<" min "<<*std::min_element(e.gain.begin(),e.gain.end())<<std::endl;
            check(e.reference==p.target&&*std::min_element(e.gain.begin(),e.gain.end())<-5);
            if(!fine)for(int i=0;i<64;i+=2)check(e.gain[i]==e.gain[i+1]);
        }
        p.frozen=false;e.resetLearn();
        for(int t=0;t<rate;t++){float l=0,r=0;e.process(l,r,p);check(std::isfinite(l));}
        e.resetLearn();check(e.frames==0);
    }
}
