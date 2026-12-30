#include "../Source/Mix/Bus.h"
#include <iostream>
#include <cstdlib>
using namespace mixbus;
void check(bool x){if(!x)std::abort();}
int main(){
    for(double rate:{44100.,48000.,96000.}){
        Engine e;e.prepare(rate);
        Values v{-20,4,3,150,0,0,100,0};
        check(compression(-30,v)==0&&compression(0,v)==15);
        e.configure(v,0);
        for(int i=0;i<rate;i++){
            float l=1,r=-.5f;e.process(l,r,0,false,false);
            check(l==-2*r);
        }
        check(std::abs(e.gr-15)<.01f);
        float impulse[styleCount]{};
        for(int i=0;i<styleCount;i++){
            auto& m=profiles[i];
            e.prepare(rate);e.configure({-18,m.ratio,m.attack,m.release,m.knee,0,100,0},0,i);
            for(int t=0;t<int(rate);t++){
                float l=t<rate*.02?.85f:0,r=-l;
                e.process(l,r,0,false,false);
                check(std::isfinite(l)&&r==-l&&std::isfinite(e.gr)&&e.gr>=0);
                if(t==int(rate*.005))impulse[i]=e.gr;
            }
            std::cout<<m.name<<" 5 ms "<<impulse[i]<<std::endl;
        }
        check(impulse[fet]>impulse[opto]&&impulse[allIn]>impulse[fet]&&impulse[fet]>impulse[bus]);
        e.prepare(rate);e.configure({100,0,0,0},1);
        for(int i=0;i<rate;i++){float l=.35f,r=-l;e.process(l,r,1,false,false);check(l==.35f&&l==-r);}
        check(e.correlation<-.99f);
        e.configure({100,0,1,0},1);
        for(int i=0;i<rate;i++){float l=.35f,r=-l;e.process(l,r,1,false,false);if(i>rate*.5)check(std::abs(l)<.0001f);}
        e.prepare(rate);e.configure({6,-2,80},2);
        for(int i=0;i<rate;i++){
            float l=i%611==0?1:0,r=-l;e.process(l,r,2,false,false);
            check(std::abs(l)<=amp(-2)&&r==-l);
            if(i<e.delay)check(l==0);
            if(i==e.delay)check(std::abs(l-amp(-2))<.0001f);
        }
        std::cout<<"Mix DSP OK "<<rate<<std::endl;
    }
}
