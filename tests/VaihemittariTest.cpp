#include "../Source/Vaihemittari/Display.h"
#include <iostream>
#include <stdexcept>
using namespace vaihe;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
static void audio(double sr){
    Engine e;e.prepare(sr);
    for(int dir:{-1,0,1}){
        e.reset();Settings p;p.useB=true;p.ms=12.f*dir;e.configure(p,false,true);
        double total=0,moment=0;
        for(int i=0;i<3*e.latency;++i){
            auto f=e.tick({float(i==0),0},{.4f,.5f});
            check(f.out.r==0,"sidechain or stereo leak");
            total+=f.out.l;moment+=i*f.out.l;
        }
        check(std::abs(total-1)<.00001 && std::abs(moment-e.latency-.012*dir*sr)<.001,"PDC");
    }
    for(bool invert:{false,true})for(bool useB:{false,true}){
        e.reset();e.configure({0,60,invert,false,useB},true,true,true);
        for(int i=0;i<e.latency*3;i++){
            auto f=e.tick({.31f,-.21f},{-.44f,.13f});
            check(f.out.l==(invert?-f.dry.l:0.f) && f.out.r==(invert?-f.dry.r:0.f),"B-A null or sign");
        }
        e.configure({0,60,false,false,false},false,true,true);
        for(int i=0;i<sr*.25;i++)e.tick({.3f,.6f},{.9f,-.3f});
        check(e.tick({.5f,.2f},{.1f,.2f}).out.l==0,"live null");
    }
    e.reset();e.configure({-3,55,true,true,true},true,true);
    for(int i=0;i<4000;i++){
        auto v=e.tick({float(i==0),0},{.3f,.1f},true);
        check(v.out.l==float(i==e.latency) && v.out.r==0,"bypass");
    }
    e.reset();e.configure({0,60,false,true,true},false,true);
    double cross=0,ratio=0,energy=0;
    for(int i=0;i<sr;++i){
        float x=(float)std::sin(2*pi*60*i/sr);
        auto v=e.tick({x,-x},{});
        if(i>sr/2){cross+=v.dry.l*v.out.l;ratio+=v.out.l*v.out.l;energy+=v.dry.l*v.dry.l;}
    }
    check(std::abs(cross/energy)<.001 && std::abs(ratio/energy-1)<.001,"allpass");
    e.reset();e.configure({0,60,true,false,true},true,false);
    for(int i=0;i<sr/5;i++)check(e.tick({.4f,.4f},{.4f,.4f}).out.l==0,"polarity cancellation");
    e.reset();e.configure({0,60,true,false,true},true,true);
    for(int i=0;i<sr*4;i++)e.tick({.1f,.1f},{.4f,.4f});
    check(std::abs(e.gain-5.f/3)<.002,"RMS matching");
    e.configure({},false,false);
    for(int i=0;i<sr/2;i++)e.tick({.12f,.1f},{.9f,.3f});
    check(std::abs(e.tick({.12f,.1f},{.9f,.3f}).out.l-.12f)<.0001,"return from preview");
}
int main(){
    for(double rate:{44100.,48000.,96000.,192000.})audio(rate);
    Queue q;
    for(int i=0;i<48000;++i)q.feed(i/96000.,{.1f,.1f},{-.1f,-.1f});
    Sample v;int count=0;while(q.pop(v))++count;
    check(count==2000,"decimation");
    Analysis a;
    for(int i=0;i<32000;++i){
        auto pulse=[](int j){return float(j>=0&&j<280?std::sin(.198*j+.00009*j*j)*std::exp(-.009*j):0);};
        a.append({i/4000.,pulse(i%1000-60),-pulse(i%1000-68),0});
    }
    a.analyse({},8);auto suggestion=a.suggest();
    std::cout<<a.hits.size()<<" hits, "<<suggestion.ms<<" ms, invert="<<suggestion.invert<<"\n";
    check(a.hits.size()==32 && suggestion.invert && suggestion.ms==-4,"common alignment");
    a.analyse({-4,60,true,false,true},4);
    check(a.hits.size()==16 && a.hits[4].b.value()>.999f && a.cells.size()==128,"history");
    for(auto& c:a.cells)for(auto& band:c.band)if(band.valid())check(band.value()>.99,"bands");
    a.append({0,0,0,1});a.analyse({},16);check(a.hits.empty()&&a.suggest().count==0,"reset");
    for(int i=0;i<32000;++i){
        float x=i%1000>100 && i%1000<350?.5f:0;
        a.append({i/4000.,x,(i/4000)%2?-x:x,1});
    }
    a.analyse({},8);
    check(a.suggest().score<.01,"changing polarity");
    check(a.hits[0].a.value()>.99 && a.hits[4].a.value()<-.99,"phase alternation");
    std::cout<<"Vaihemittari OK\n";
}
