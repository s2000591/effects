#include "../Source/Hiukkanen/Engine.h"
#include <iostream>
#include <complex>
#include <cstdlib>
void require(bool ok,const char* s) { if(!ok){ std::cerr<<s<<'\n'; std::exit(1); } }
int main(){
    hiu::Engine e;
    e.prepare(16000);
    auto& p=e.p;
    for(auto& h:p.h) h.enabled=false;
    auto& a=p.h[0]; a.enabled=true; a.midi=true;
    a.size=200; a.density=10; a.reverse=0; a.spread=0;
    p.mix=1;
    constexpr double tau=6.283185307179586;
    for(int i=0;i<32000;i++) {
        float s=.3f*float(std::sin(tau*220*i/16000));
        e.tick({s,s});
    }
    p.freeze=true;
    e.key(60,1); e.key(72,1);
    std::complex<double> bins[3]{};
    for(int i=0;i<16000;i++){
        auto v=e.tick({});
        for(int j=0;j<3;j++) bins[j]+=double(v.l)*std::polar(1.,tau*(220+j*110)*i/16000);
    }
    require(std::abs(bins[0])>100 && std::abs(bins[2])>100 && std::abs(bins[1])<10,"MIDI chord");
    e.key(60,0);e.key(72,0);
    for(int i=0;i<6000;i++)e.tick({});
    require(std::abs(e.tick({}).l)<1e-6,"release");
    p.freeze=false; p.feedback=.91f;
    for(int mode=0;mode<=4;mode++){
        for(auto& h:p.h){h.enabled=true;h.mode=mode;h.midi=false;h.reverse=.5f;h.spread=1;}
        double power=0;
        for(int i=0;i<120000;i++){
            float s=i%4000<300?.4f:0;
            auto v=e.tick({s,s});
            require(std::isfinite(v.l+v.r),"invalid output");
            if(i>8000)power+=v.l*v.l;
        }
        require(power>.1,"mode silent");
    }
}
