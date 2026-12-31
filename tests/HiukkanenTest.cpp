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
    hiu::DisplayPort screen;
    hiu::Display picture;
    require(!screen.poll(picture),"uninitialised display");
    screen.publish(e);
    require(screen.poll(picture),"missing snapshot");
    require(picture.count>=2 && picture.seconds==2.f,"frozen waveform");
    const auto frozen=picture.peaks;
    bool octave=false;
    for(int i=0;i<picture.count;i++){
        auto g=picture.dots[i];
        require(g.head==0 && g.pan==0 && g.age>=0 && g.age<=2,"grain metadata");
        octave |= g.speed==2;
    }
    require(octave,"octave missing");
    e.key(60,0);e.key(72,0);
    for(int i=0;i<6000;i++)e.tick({});
    require(std::abs(e.tick({}).l)<1e-6,"release");
    screen.publish(e);
    require(screen.poll(picture) && picture.count==0 && picture.peaks==frozen,"release/freeze snapshot");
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
        screen.publish(e);
        require(screen.poll(picture) && picture.count<=256,"pool bounds");
        for(auto sample:picture.output) require(std::isfinite(sample),"spectrum");
        if(mode==hiu::Weave){
            require(picture.seconds>=30 && picture.seconds<30.01f,"ring wrap");
            require(picture.fabric[0][14]!=0,"missing weave row");
        }
    }

    hiu::Engine rain;
    rain.prepare(48000);
    for(auto& h:rain.p.h) h.enabled=false;
    rain.p.h[0].enabled=true;rain.p.h[0].spread=0;rain.p.h[0].reverse=0;
    rain.p.dry=1;
    auto run=[&](int n){
        for(int i=0;i<n;++i){
            auto v=rain.tick({.2f,.2f});
            require(std::isfinite(v.l+v.r),"invalid splash");
        }
        rain.capture(picture);
    };
    run(48000);
    screen.splash(0);rain.splash(screen.takeDrops());
    require(!screen.takeDrops(),"manual event repeated");
    run(12000);
    require(!picture.moisture[0] && picture.drops[0].time>0,"fall time");
    run(9600);
    require(picture.moisture[0]>.4f && std::abs(picture.offset[0])>.1f,"impact");
    require(!picture.moisture[1] && !picture.offset[1],"splash leaked");
    run(48000*4);
    require(!picture.moisture[0] && std::abs(picture.offset[0])<.001f,"did not dry");
    rain.p.pan[0]=1;run(48000);
    auto stereo=rain.tick({.2f,.2f});
    require(stereo.r>stereo.l,"pan");
    rain.p.rain=1;rain.p.wind=-1;run(96000);
    require(picture.moisture[0]>.5f,"auto rain");

    rain.p.rain=0;rain.p.wind=0;rain.p.pan[0]=0;
    rain.p.temp=-1;run(96000);
    require(picture.ice[0]>.8f && picture.moisture[0]<.01f,"ice formation");
    require(picture.count && picture.dots[0].duration>.25f,"ice grain length");
    rain.p.temp=1;rain.p.vapour=1;run(24000);
    bool steam=false;
    for(int i=0;i<picture.count;i++)steam|=picture.dots[i].kind==1 && picture.dots[i].speed==2;
    require(steam,"missing vapour");
    run(144000);
    require(picture.ice[0]==0 && picture.moisture[0]==0,"thaw");
    rain.p.gravity=1;rain.p.bolt=1;run(1440);
    int sparks=0;
    for(int i=0;i<picture.count;i++)sparks+=picture.dots[i].kind>=2;
    require(picture.flash[0]>0 && sparks==2,"lightning split");
    run(24000);
    require(picture.count && picture.dots[0].speed<1,"gravity pitch");
    rain.p.gravity=rain.p.bolt=0;rain.p.cycle=true;
    run(48000*6);
    require(picture.ice[0]>.1f,"cycle ice");
    run(48000*9);
    require(!picture.ice[0] && picture.moisture[0]<.01f,"cycle dry");

    rain.prepare(48000);
    rain.p.collide=true;rain.p.bond=.12f;
    for(auto& h:rain.p.h){h.size=440;h.spread=.55f;h.density=54;h.gain=.14f;}
    run(72000);
    require(picture.impacts && !picture.clusters && !picture.splits,"dry bounce");
    rain.p.rain=1;rain.p.dry=4;
    int peak=0;
    for(int step=0;step<150;step++){
        run(960);peak=std::max(peak,picture.clusters);
        int sizes[128]{};
        for(int i=0;i<picture.count;i++){
            const auto& d=picture.dots[i];
            require(d.bond<128 && std::abs(d.x)<=1 && std::abs(d.y)<=1,"collision bounds");
            if(d.bond>=0)require(++sizes[d.bond]<=6,"cluster capacity");
        }
    }
    require(peak>0 && picture.splits>0,"wet coalescence");
    rain.p.collide=false;
    run(48000);
    require(!picture.contact && !picture.clusters,"contact bypass");

    rain.prepare(48000);
    rain.p.collide=true;
    rain.p.charge=1;rain.p.field=-.55f;
    for(auto& h:rain.p.h)h.enabled=false;
    run(48000);
    require(!picture.discharges,"empty space discharged");
    for(auto& h:rain.p.h){h.enabled=true;h.size=440;h.spread=.55f;h.density=48;h.gain=.14f;}
    // No random bolts. Opposite neighbours must generate the first arc.
    bool plus=false,minus=false,pull=false,push=false,heard=false;
    for(int j=0;j<300;j++){
        run(480);
        int signs[256]{};
        for(int i=0;i<picture.count;i++){
            const auto& d=picture.dots[i];
            signs[d.slot]=d.sign;
            plus|=d.sign>0;minus|=d.sign<0;
            heard|=d.kind>=2;
        }
        for(int i=0;i<picture.count;i++){
            const auto& d=picture.dots[i];
            if(d.peer<0)continue;
            pull|=signs[d.peer]*d.sign<0;push|=signs[d.peer]*d.sign>0;
        }
        require(picture.potential>=0 && picture.potential<=1,"charge bounds");
    }
    require(plus && minus && pull && push && heard && picture.discharges,"field interaction");
    auto arcs=picture.discharges;
    rain.p.charge=0;run(96000);
    require(!picture.potential && !picture.arc.light && arcs==picture.discharges,"magnet alone discharged");

    rain.prepare(48000);
    rain.p.life=true;
    for(auto& h:rain.p.h){h.size=360;h.spread=.65f;h.density=38;h.reverse=0;h.gain=.15f;}
    int descendants=0;
    for(int tick=0;tick<400;tick++){
        run(480);
        int kids=0;
        for(int i=0;i<picture.count;i++){
            const auto& d=picture.dots[i];
            if(!d.generation)continue;
            ++kids;
            require(d.generation<=3 && d.role==1,"generation");
            require(std::abs(1200*std::log2(d.speed))<=18.01*d.generation,"pitch mutation");
        }
        require(kids<=24 && picture.count<=256,"population cap");
        descendants=std::max(descendants,kids);
    }
    require(descendants && picture.catches && picture.births && picture.hunters,"no life");
    auto born=picture.births;
    rain.p.life=false;run(48000);
    require(!picture.contact && !picture.young && picture.births==born,"life bypass");
}
