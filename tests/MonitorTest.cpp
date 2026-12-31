#include "../Source/Tutka/Monitor.h"
#include <iostream>
#include <cstdlib>
using namespace tutka;
void check(bool ok){if(!ok)std::abort();}
int main(){
    for(double rate:{44100.,48000.,96000.,192000.}){
        for(double q:{.25,1.,8.,40.})for(double hz:{32.,3420.,20000.}){
            auto edges=passband(rate,hz,q);
            check(edges.low<edges.centre&&edges.high>edges.centre&&edges.high<rate*.5);
            for(double f:{edges.low,edges.high}){
                Band b;b.set(rate,hz,q);
                double t=std::tan(kfx::rv::kPi*f/rate);
                double dist=(b.g/t-t/b.g)/b.k;
                check(std::abs(1/(1+dist*dist)-.5)<1e-8);
            }
        }
        History main(rate,2),side(rate,2);
        Monitor m;
        m.capture(main,side,0);check(m.wave.empty());
        auto total=int(rate*2.7);
        for(int i=0;i<total;++i){
            main.tick({.2f,.2f},false,false,0,0);
            side.tick({.1f,.1f},false,false,0,0);
        }
        m.update(main,side,total,false);
        check(std::abs(m.a-m.b-6.0206f)<.001f);
        for(int i=0;i<rate;++i){
            main.tick({0,float(i==int(rate*.8))},false,false,0,0);
            side.tick({.5f,i==int(rate*.8)+32?.4f:0.f},false,false,0,0);
        }
        m.capture(main,side,total+(int64_t)rate);
        check(m.right&&m.input==1&&m.output==.4f);
        auto pair=m.wave.at(size_t(m.peakAt-m.start));
        check(pair.l==1&&pair.r==.4f);
        for(int ms:{5,10,25,50,100}){
            auto [begin,n]=m.zoom(rate,ms);
            auto i=m.peakAt-m.start;
            check(begin>=0&&begin+n<=int(m.wave.size())&&i>=begin&&i<begin+n);
        }
        m.update(main,side,total+(int64_t)rate,true);
        check(m.maxGr==.4f&&std::abs(m.trend.back().l+6.0206f)<.001);
        std::cout<<"Monitor OK "<<rate<<" Hz\n";
    }
}
