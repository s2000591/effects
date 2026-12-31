#include "EffectTrace.h"
#include "../Source/Puristin/Engine.h"
#include <iostream>
int main(){
    kfx::EffectTrace trace;
    float l[3]={1,2,3},r[3]={2,3,4};
    trace.begin(l,r,3);trace.end(l,r);
    if(trace.head!=0)return 1;
    trace.enabled=true;
    trace.head=trace.tail=0xfffffff0u;
    for(int i=0;i<6000;i++){
        trace.begin(l,r,3,r);
        trace.end(r,l);
    }
    unsigned n=0;bool ok=true;
    trace.drain([&](auto v){
        int i=n++%3;
        ok&=v.in==1.5f+i&&v.rawL==l[i]&&v.key==r[i]&&v.left==r[i]&&v.right==l[i];
    });
    if(!ok||n!=trace.size)return 2;
    trace.begin(l,r,3);trace.end(l,r);
    if(trace.head-trace.tail!=3)return 3;
    puristin::Engine normal,listen;
    normal.prepare(48000);listen.prepare(48000);
    puristin::Settings s;
    bool different=false;
    for(int i=0;i<6000;++i){
        float a=.4f*std::sin(.1f*i),b=-a,x=a,y=b;
        s.solo=-1;normal.process(a,b,s);
        s.solo=i<2000?2:-1;listen.process(x,y,s);
        if(!std::isfinite(x+y))return 4;
        if(i<2000&&std::abs(a-x)>.01f)different=true;
        if(i>4000&&(a!=x||b!=y))return 5;
    }
    if(!different)return 6;
    std::cout<<"OK\n";
}
