#pragma once
#include "Display.h"
#include <array>
#include <vector>
#include <cmath>
#include <algorithm>
#include <cstdint>

namespace hiu {
struct Frame { float l=0,r=0; };
enum Mode { Cloud, Rhythm, Attack, Cells, Weave };
struct Head {
    bool enabled=true, midi=false;
    int mode=Cloud;
    float age=.3f, size=120, density=14, tune=0, reverse=.1f, spread=.6f, gain=.5f;
};
struct Params {
    std::array<Head,4> h{};
    bool freeze=false;
    float mix=.6f, feedback=0, root=60, wear=0, bpm=120;
    int rule=90;
    float temp=0,vapour=0,bolt=0,gravity=0;
    bool cycle=false,collide=false,life=false;
    float bond=.18f;
    float charge=0,field=0;
    std::array<float,4> pan{};
    float rain=0,wind=0,dry=3;
};
class Engine {
    struct Body {
        float x=0,y=0,vx=0,vy=0,hit=0,cool=0;
        float left=0,right=0,targetL=0,targetR=0;
        int bond=-1,sign=1,peer=-1;
        int generation=0,follow=-1;
        bool hunter=false,eaten=false,bred=false;
        float hunt=0;
    };
    struct Cluster {
        int n=0;
        float x=0,y=0,vx=0,vy=0,life=0;
        bool breakUp=false;
    };
    std::array<Cluster,128> clusters{};
    unsigned impacts=0,splits=0;
    float contact=0;
    struct Grain {
        Body body{};
        int left=0, length=0, head=0, kind=0;
        double pos=0, step=1;
        float l=0,r=0;
    };
    std::array<Grain,256> pool{};
    std::vector<Frame> buf;
    std::array<float,128> notes{};
    std::array<double,4> wait{};
    std::array<uint32_t,4> rows{}, steps{};
    uint32_t seed=1;
    int write=0, valid=0;
    double rate=48000;
    float fast=0, slow=0, wet=0;
    int cooldown=0;
    Frame last{};
    std::array<float,1200> peaks{};
    std::array<float,2048> output{};
    std::array<std::array<uint32_t,16>,4> fabric{};
    unsigned peakIndex=0, cursor=0;
    double bucket=0;
    float random() { seed=1664525u*seed+1013904223u; return (seed>>8)/16777216.f; }

    // One spring per head keeps the splash alive across successive short grains.
    struct Motion {
        float x=0,v=0,water=0,pan=0,damp=0;
        Frame low{};
        float ice=0,steam=0,flash=0;
    };
    std::array<Motion,4> motion{};
    std::array<Drop,16> drops{};
    uint32_t weatherSeed=373;
    double clockHz=0;
    float nextRain=0, gust=0, smooth=0, cutoff=0;
    float weatherRandom(){
        weatherSeed=1664525u*weatherSeed+1013904223u;
        return float(weatherSeed>>8)/16777216.f;
    }
    void launch(int head){
        for(auto& d:drops) if(d.time<0){
            d={head,0,2*weatherRandom()-1}; break;
        }
    }
    int season=0;
    float heat=0, nextBolt=0;
    // Weather grains use the same guarded reader and voice limit as normal grains.
    // Respect the MIDI gate and use a held note for the transposed fragments.
    void fragment(int i,int kind,float gain,float side){
        if(!p.h[i].enabled)return;
        int note=-1;
        if(p.h[i].midi){
            for(int j=0;j<128;j++) if(notes[j]>0){note=j;gain*=notes[j];break;}
            if(note<0)return;
        }
        burst(i,note,gain,false,kind,side);
    }
    unsigned polarity=0,discharges=0;
    float potential=0,refractory=0;
    Display::Arc arc{};
    // Local soft-core force, followed by a velocity rotation perpendicular
    // to the field. The latter preserves speed for either sign of charge.
    void fields(){
        constexpr float dt=.005f;
        arc.light=std::max(0.f,arc.light-dt*4.5f);
        refractory=std::max(0.f,refractory-dt);
        if(!p.collide || (p.charge==0 && p.field==0)){
            potential=0;arc.light=0;return;
        }
        float angle=dt*18*p.field, cs=std::cos(angle),sn=std::sin(angle);
        int cells[100]{};
        float work=0,best=0;
        int from=-1,to=-1;
        for(int i=0;i<256;++i){
            auto& g=pool[i]; auto& b=g.body;
            b.peer=-1;
            if(!g.left || g.kind || !p.h[g.head].enabled || b.bond>=0 || motion[g.head].ice>.5f)continue;
            float dx=b.vx;
            b.vx=cs*dx-sn*b.sign*b.vy;
            b.vy=sn*b.sign*dx+cs*b.vy;
            if(!p.charge)continue;
            int cell=11+int((b.x+1)*4)+10*int((b.y+1)*4);
            float rr=.25f*.25f;
            for(int y=-1;y<=1;y++) for(int x=-1;x<=1;x++){
                int k=cells[cell+10*y+x]-1;
                if(k<0)continue;
                auto& a=pool[k].body;
                float r=(b.x-a.x)*(b.x-a.x)+(b.y-a.y)*(b.y-a.y);
                if(r<rr){rr=r;b.peer=k;}
            }
            cells[cell]=i+1;
            if(b.peer<0)continue;
            auto& a=pool[b.peer].body;
            float x=b.x-a.x,y=b.y-a.y;
            float closeness=1-16*rr;
            float kick=dt*4*p.charge*b.sign*a.sign*closeness/(rr+.004f);
            b.vx+=x*kick;b.vy+=y*kick;a.vx-=x*kick;a.vy-=y*kick;
            if(b.sign!=a.sign){
                float friction=closeness*std::min(5.f,std::abs(a.vx-b.vx)+std::abs(a.vy-b.vy));
                work+=friction;
                if(friction>best){best=friction;from=i;to=b.peer;}
            }
        }
        for(auto& g:pool) if(g.left && !g.kind){
            auto& b=g.body;
            b.vx=std::clamp(b.vx,-9.f,9.f);b.vy=std::clamp(b.vy,-9.f,9.f);
        }
        if(!p.charge)potential=0;
        else if(!refractory)
            potential=std::clamp(potential+dt*(p.charge*std::min(3.2f,.17f*work)-.14f),0.f,1.f);
        if(from<0 || potential<1.f)return;
        auto& a=pool[from]; auto& b=pool[to];
        arc={a.body.x,a.body.y,b.body.x,b.body.y,1};
        ++discharges;potential=0;refractory=.24f;
        motion[a.head].flash=motion[b.head].flash=1;
        fragment(a.head,2,.42f,-.91f);fragment(b.head,3,.42f,.91f);
    }
    unsigned births=0,catches=0;
    uint32_t lineage=17;
    float birthWait=0;
    float variation(){
        lineage=1664525u*lineage+1013904223u;
        return float(lineage>>8)/16777216.f-.5f;
    }
    void offspring(Grain& parent){
        if(p.h[parent.head].midi && std::none_of(notes.begin(),notes.end(),[](float v){return v>0;}))return;
        auto& a=parent.body;
        // A child inherits direction, pitch, duration and trajectory. Keep both
        // interpolation taps inside recorded audio, even for reverse grains.
        double speed=parent.step*std::exp2(variation()*.36/12.);
        int length=int(std::clamp(parent.length*(.90f+.2f*variation()),.045f*float(rate),.44f*float(rate)));
        double drift=((p.freeze?0.:1.)-speed)*length;
        double low=2+std::max(0.,-drift),high=valid-2-std::max(0.,drift);
        if(high<low)return;
        for(auto& child:pool)if(!child.left){
            double age=write-parent.pos;
            if(age<0)age+=buf.size();
            child={};child.head=parent.head;child.step=speed;
            child.pos=write-std::clamp(age+variation()*.018*rate,low,high);
            if(child.pos<0)child.pos+=buf.size();
            child.left=child.length=length;
            auto& b=child.body;
            b.generation=a.generation+1;b.sign=a.sign;
            b.x=std::clamp(a.x+.14f*variation(),-.97f,.97f);
            b.y=std::clamp(a.y+.14f*variation(),-.92f,.92f);
            b.vx=a.vx+variation();b.vy=a.vy+variation();b.cool=.035f;
            float v=.58f*std::sqrt(.5f*(parent.l*parent.l+parent.r*parent.r));
            b.left=b.targetL=child.l=v*std::sqrt(1-b.x);
            b.right=b.targetR=child.r=v*std::sqrt(1+b.x);
            ++births;a.bred=true;birthWait=.025f;return;
        }
    }
    void flock(){
        constexpr float dt=.005f;
        int cells[64]{},next[256]{},young=0,active=0;
        auto cell=[](float v){return std::clamp(int(4*(v+1)),0,7);};
        birthWait=std::max(0.f,birthWait-dt);
        for(int i=0;i<256;i++){
            auto& g=pool[i];auto& b=g.body;
            b.follow=-1;
            if(!g.left)continue;
            ++active;young+=b.generation>0;
            b.hunt=std::max(0.f,b.hunt-dt*7);
            if(g.kind || !p.h[g.head].enabled || b.eaten || b.bond>=0 || motion[g.head].ice>.5f)continue;
            int k=cell(b.y)*8+cell(b.x);
            next[i]=cells[k];cells[k]=i+1;
        }
        int parent=-1;
        for(int i=0;i<256;++i){
            auto& g=pool[i];auto& b=g.body;
            if(!g.left || g.kind || !p.h[g.head].enabled || b.eaten || b.bond>=0 || motion[g.head].ice>.5f)continue;
            int x=cell(b.x),y=cell(b.y),nearby=0,prey=-1;
            float dx=0,dy=0,best=.35f*.35f;
            for(int j=std::max(0,y-1);j<=std::min(7,y+1);j++)
            for(int k=std::max(0,x-1);k<=std::min(7,x+1);k++){
                int budget=6;
                for(int n=cells[j*8+k]-1;n>=0 && budget-->0;n=next[n]-1){
                    auto& a=pool[n].body;
                    if(n==i || a.eaten)continue;
                    float u=a.x-b.x,v=a.y-b.y,r=u*u+v*v;
                    if(r>.1225f)continue;
                    if(!a.hunter && r<best){best=r;prey=n;}
                    if(b.hunter)continue;
                    if(a.hunter || r<.0036f){
                        float repel=(a.hunter?2.2f:.25f)/(.01f+r);
                        dx-=repel*u;dy-=repel*v;
                    }else{
                        dx+=24*u+3*(a.vx-b.vx);dy+=24*v+3*(a.vy-b.vy);
                        ++nearby;
                    }
                }
            }
            b.follow=prey;
            if(b.hunter && prey>=0){
                auto& a=pool[prey].body;
                float scale=34.f/std::sqrt(best+.002f);
                dx=(a.x-b.x)*scale;dy=(a.y-b.y)*scale;
                if(best<.0081f && !b.hunt){
                    a.eaten=true;b.hunt=1;++catches;
                }
            }else if(!b.hunter && nearby && !b.bred && b.generation<3 && g.left<.65f*g.length &&
                     !birthWait && young<24 && active<224 && parent<0)parent=i;
            float step=dt/std::max(1,nearby);
            b.vx=std::clamp(b.vx+step*dx,-6.f,6.f);
            b.vy=std::clamp(b.vy+step*dy,-6.f,6.f);
        }
        if(parent>=0 && !pool[parent].body.eaten)offspring(pool[parent]);
    }
    void collisions(){
        constexpr float dt=.005f;
        // Rebuild membership from live voices. A recycled voice has a fresh Body.
        for(auto& c:clusters){
            c.n=0; c.life-=dt; c.breakUp=false;
        }
        for(auto& g:pool){
            auto& b=g.body;
            if(!g.left || !p.h[g.head].enabled || g.kind){b.bond=-1;continue;}
            if(b.bond>=0){
                auto& c=clusters[b.bond];
                ++c.n;
                c.breakUp|=!p.collide || motion[g.head].flash>.96f || motion[g.head].water<.06f;
            }
        }
        for(auto& c:clusters) if(c.n){
            if(c.breakUp || c.life<=0 || c.n<2){++splits;c.breakUp=true;}
            c.x=std::clamp(c.x+dt*c.vx,-.96f,.96f);
            c.vy+=dt*2.f;
            c.y=std::clamp(c.y+dt*c.vy,-.91f,.91f);
        }
        // One representative per spatial cell. At most nine probes per voice.
        std::array<int,18*18> cells{};
        int freeSlot=0;
        for(int i=0;i<256;++i){
            auto& g=pool[i]; auto& b=g.body;
            if(!g.left || g.kind || !p.h[g.head].enabled)continue;
            b.hit=std::max(0.f,b.hit-dt*9);b.cool=std::max(0.f,b.cool-dt);
            if(b.bond>=0){
                auto& c=clusters[b.bond];
                if(c.breakUp){
                    float a=2.4f*i;
                    b.vx=c.vx+3.6f*std::cos(a);b.vy=c.vy+3.6f*std::sin(a);
                    b.bond=-1;b.cool=.06f;b.hit=1;
                }else{b.x=c.x;b.y=c.y;b.vx=c.vx;b.vy=c.vy;}
            }
            if(b.bond<0){
                float dtFree=dt*std::max(0.f,1-1.6f*motion[g.head].ice);
                b.vx+=dtFree*(3*motion[g.head].pan-1.5f*b.vx-2*b.x);
                b.vy+=dtFree*(-2*b.y-b.vy);
                b.x+=dtFree*b.vx;b.y+=dtFree*b.vy;
                if(std::abs(b.x)>.98f){b.x=std::copysign(.98f,b.x);b.vx*=-.75f;}
                if(std::abs(b.y)>.95f){b.y=std::copysign(.95f,b.y);b.vy*=-.75f;}
            }
            if(!p.collide || (p.life&&b.eaten) || b.cool>0 || motion[g.head].ice>.5f)continue;
            int cell=19+int((b.x+1)*8)+18*int((b.y+1)*8);
            int best=-1;float dist=.125f*.125f;
            for(int dy=-1;dy<=1;dy++)for(int dx=-1;dx<=1;dx++){
                int k=cells[cell+dy*18+dx]-1;
                if(k<0)continue;
                auto& other=pool[k].body;
                if(other.cool>0 || (b.bond>=0 && other.bond>=0))continue;
                float r=(b.x-other.x)*(b.x-other.x)+(b.y-other.y)*(b.y-other.y);
                if(r<dist){dist=r;best=k;}
            }
            if(best>=0){
                auto& a=pool[best].body;
                auto& ma=motion[pool[best].head];auto& mb=motion[g.head];
                bool sticky=std::min(ma.water,mb.water)>.14f && std::max(ma.flash,mb.flash)<.65f;
                int id=std::max(a.bond,b.bond);
                if(sticky && id<0){
                    while(freeSlot<128 && clusters[freeSlot].n)++freeSlot;
                    if(freeSlot<128){
                        id=freeSlot++;
                        clusters[id]={1,a.x,a.y,a.vx,a.vy,p.bond,false};
                        a.bond=id;
                    }
                }
                if(sticky && id>=0 && clusters[id].n<6){
                    auto& c=clusters[id];auto& newcomer=a.bond<0?a:b;
                    float f=1.f/++c.n;
                    c.x+=(newcomer.x-c.x)*f;c.y+=(newcomer.y-c.y)*f;
                    c.vx+=(newcomer.vx-c.vx)*f;c.vy+=(newcomer.vy-c.vy)*f;
                    newcomer.bond=id;
                    a.hit=b.hit=.6f;++impacts;
                }else if(id<0){
                    float len=std::sqrt(dist),nx=len>.0001f?(b.x-a.x)/len:1.f,ny=len>.0001f?(b.y-a.y)/len:0.f;
                    float closing=(a.vx-b.vx)*nx+(a.vy-b.vy)*ny;
                    float shove=std::max(.65f,.91f*closing);
                    a.vx-=nx*shove;a.vy-=ny*shove;b.vx+=nx*shove;b.vy+=ny*shove;
                    a.cool=b.cool=.045f;a.hit=b.hit=1;++impacts;
                }
            }
            cells[cell]=i+1;
        }
        for(auto& g:pool)if(g.left && !g.kind){
            auto& b=g.body;
            float gain=std::sqrt(.5f*(g.l*g.l+g.r*g.r))*(1+.25f*b.hit);
            if(p.life)gain*=b.eaten?0.f:1.f+.42f*b.hunt;
            float pan=b.x;
            if(b.bond>=0){
                const auto& c=clusters[b.bond];
                pan=b.x=c.x;b.y=c.y;
                gain*=1.f/std::sqrt(float(c.n));
            }
            b.targetL=gain*std::sqrt(1-pan);b.targetR=gain*std::sqrt(1+pan);
        }
    }
    void physics(){
        constexpr float dt=.005f;
        gust=std::fmod(gust+dt*2,6.2831853f);
        // 16 seconds at 200 Hz. Cycle supplies its own temperature and rain.
        float rain=p.rain, vapour=p.vapour;
        heat=p.temp;
        if(p.cycle){
            rain=season<600?std::max(.65f,rain):0.f;
            heat=season<500?0.f:season<1500?-1.f:season<2700?1.f:0.f;
            vapour=std::max(.7f,vapour);
            season=(season+1)%3200;
        }else season=0;
        for(auto& m:motion) m.flash=std::max(0.f,m.flash-dt*3.5f);
        if(p.bolt>0){
            nextBolt-=dt*p.bolt;
            if(nextBolt<=0){
                int enabled[4],n=0;
                for(int j=0;j<4;j++) if(p.h[j].enabled) enabled[n++]=j;
                if(n){
                    int j=enabled[int(weatherRandom()*n)];
                    motion[j].flash=1;
                    fragment(j,2,.48f,-.95f);
                    fragment(j,3,.48f,.95f);
                }
                nextBolt=.55f+weatherRandom()*.65f;
            }
        }else nextBolt=0;
        if(rain>0){
            nextRain-=dt*12*rain;
            if(nextRain<=0){
                int active[4],n=0;
                for(int i=0;i<4;++i) if(p.h[i].enabled) active[n++]=i;
                if(n) launch(active[int(weatherRandom()*n)]);
                nextRain=.55f+.9f*weatherRandom();
            }
        }else nextRain=0;
        for(auto& d:drops) if(d.time>=0){
            float prev=d.time;
            d.time+=dt;
            if(prev<.36f && d.time>=.36f){
                auto& m=motion[d.head];
                m.v=std::clamp(m.v+(d.side<0?1.f:-1.f)*(6+4*std::abs(d.side)),-14.f,14.f);
                m.water=std::clamp(m.water+.68f,0.f,std::max(0.f,1.f-m.ice));
            }
            if(d.time>.98f) d.time=-1;
        }
        for(int i=0;i<4;i++){
            auto& m=motion[i];
            if(heat<0){
                float frozen=std::min(m.water,-heat*dt*1.35f);
                m.ice+=frozen; m.water-=frozen;
            }else if(m.ice>0){
                float thaw=std::min(m.ice,(.25f+heat*.55f)*dt);
                m.ice-=thaw; m.water+=thaw;
            }
            float before=m.water;
            m.water=std::max(0.f,m.water-(dt/p.dry)*(1+std::min(heat,0.f)+2*std::max(heat,0.f)));
            if(vapour>0 && before>0){
                m.steam+=(before-m.water)*vapour*16;
                if(m.steam>=1){
                    m.steam-=1;
                    fragment(i,1,.42f*vapour,weatherRandom()*1.6f-.8f);
                }
            }else m.steam=0;
            float target=p.wind*(.46f+.22f*std::sin(gust+i*1.5f));
            m.v+=dt*(140*(target-m.x)-(7+6*m.water)*m.v);
            if(m.ice>0) m.v*=1.f-std::min(1.f,m.ice*1.5f);
            m.x+=dt*m.v;
            if(std::abs(m.x)+std::abs(m.v)<1.e-6f && !p.wind) m.x=m.v=0;
        }
        fields();
        if(p.life)flock();
        if(p.collide || p.life) collisions();
    }
    void burst(int i, int note, float vel, bool backwards,int kind=0,float side=0) {
        const auto& h=p.h[i];
        double ratio=std::exp2((h.tune+(note<0?0:note-p.root))/12.);
        if(kind) ratio*=kind==1?2.:kind==2?3.:4.;
        if(p.gravity>0) ratio*=std::exp2(-p.gravity*(.4+.6*std::abs(std::sin(gust+i))));
        int length=int(h.size*.001*rate);
        if(kind) length=int(rate*(kind==1?.24:.076));
        else if(motion[i].ice>0){
            float stretch=1+2*motion[i].ice;
            length=int(length*stretch);
            vel/=std::sqrt(stretch);
        }
        // Keep both interpolation taps in the recorded region for the full grain.
        const double speed=backwards?-ratio:ratio;
        const double drift=((p.freeze?0.:1.)-speed)*length;
        const double low=2+std::max(0.,-drift), high=valid-2-std::max(0.,drift);
        if(high<low) return;
        for(auto& g:pool) if(!g.left) {
            g.kind=kind; g.left=g.length=length; g.head=i; g.step=speed;
            g.pos=write-std::clamp((h.age+.045*h.spread*((kind?weatherRandom():random())-.5))*rate,low,high);
            if(g.pos<0) g.pos+=buf.size();
            float pan=kind?side:h.spread*(2*random()-1);
            if(!kind) pan*=1.f-.9f*p.gravity;
            g.l=vel*std::sqrt(1-pan); g.r=vel*std::sqrt(1+pan);
            auto& b=g.body;b={};
            b.left=b.targetL=g.l;b.right=b.targetR=g.r;
            if(!kind)b.hunter=polarity%7u==3u;
            if(!kind)b.sign=(polarity++ & 1u)?-1:1;
            b.x=pan*.94f;
            b.y=std::clamp(-h.tune/40.f+.24f*std::sin(gust+i*2.f+pan*3),-.85f,.85f);
            b.vx=(backwards?-1.f:1.f)*1.6f-2*pan;
            b.vy=1.6f*std::cos(gust+3*pan+i);
            break;
        }
    }
    void schedule(int i) {
        const auto& h=p.h[i];
        unsigned n=steps[i]++;
        if(h.mode==Cells || h.mode==Weave) {
            unsigned x=n%32;
            auto& line=fabric[i][(n/32)%16];
            if(!x) line=0;
            if(!x) {
                uint32_t a=rows[i], b=0;
                for(unsigned j=0;j<32;j++) {
                    unsigned k=((a>>((j+31)%32))&1)*4+((a>>j)&1)*2+((a>>((j+1)%32))&1);
                    b|=((uint32_t(p.rule)>>k)&1)<<j;
                }
                rows[i]=b?b:(1u<<(12+i));
            }
            if(h.mode==Weave) x=std::min(x,31-x);
            bool edge=h.mode==Weave && (x==0 || x==15);
            if((!edge && !(rows[i]&(1u<<x))) || random()<p.wear) return;
            line |= 1u<<(n%32);
        }
        bool rev=random()<h.reverse;
        if(!h.midi) return burst(i,-1,1,rev);
        int count=0;
        for(float v:notes) count+=v>0;
        if(count) for(int k=0;k<128;k++) if(notes[k]>0)
            burst(i,k,notes[k]/std::sqrt(float(count)),rev);
    }
public:
    Params p;
    void splash(int mask){
        for(int i=0;i<4;i++) if(mask&(1<<i)) launch(i);
    }
    void capture(Display& d) const noexcept {
        d.births=births;d.catches=catches;d.young=d.hunters=0;
        d.potential=potential;d.arc=arc;d.discharges=discharges;
        d.contact=contact;d.impacts=impacts;d.splits=splits;d.clusters=0;
        if(p.collide) for(auto& c:clusters) if(c.n>1&&!c.breakUp)++d.clusters;
        d.heat=heat; d.gravity=p.gravity; d.count=0; d.drops=drops;
        for(int i=0;i<4;i++){
            d.ice[i]=motion[i].ice;d.flash[i]=motion[i].flash;
            d.moisture[i]=motion[i].damp;
            d.offset[i]=motion[i].pan;
        }
        d.seconds=float(valid/rate);
        d.sampleRate=float(rate);
        d.bpm=p.bpm;
        d.steps=steps;
        for(int i=0;i<4;i++) for(unsigned j=0;j<16;j++)
            d.fabric[i][15-j]=fabric[i][(((steps[i]-1u)/32)-j)%16];
        for(unsigned j=0;j<peaks.size();j++)
            d.peaks[j]=peaks[(peakIndex+1+j)%peaks.size()];
        for(unsigned j=0;j<output.size();j++)
            d.output[j]=output[(cursor+j)%output.size()];
        for(const auto& g:pool) {
            if(!g.left || !p.h[g.head].enabled) continue;
            const float pan=motion[g.head].pan;
            const float gl=g.l+contact*(g.body.left-g.l), gr=g.r+contact*(g.body.right-g.r);
            const auto l=gl*gl*(1-pan), r=gr*gr*(1+pan);
            const float t=float(g.left)/g.length, w=4*t*(1-t);
            double distance=write-g.pos;
            if(distance<0) distance+=buf.size();
            if(p.life && !g.kind && !g.body.eaten){
                d.young+=g.body.generation>0;d.hunters+=g.body.hunter;
            }
            d.dots[d.count++]={(r-l)/std::max(l+r,1.e-20f),float(g.step),
                1-t,float(g.length/rate),w*w*p.h[g.head].gain*std::sqrt(.5f*(r+l)),
                float(distance/rate),g.head,g.kind,g.body.x,g.body.y,
                g.body.hit*contact,p.collide?g.body.bond:-1,
                p.collide && !g.kind && (p.charge || p.field)?g.body.sign:0,
                int(&g-pool.data()),p.collide && p.charge?g.body.peer:-1,
                p.life?g.body.generation:0,p.life&&!g.kind?(g.body.hunter?2:1):0,
                p.life?g.body.follow:-1,p.life?g.body.hunt:0};
        }
    }
    void prepare(double sr) {
        *this=Engine{};
        smooth=float(1-std::exp(-110/sr));
        cutoff=float(1-std::exp(-6.2831853*650/sr));
        rate=sr; buf.resize(size_t(sr*30)+8);
        for(unsigned i=0;i<4;i++) rows[i]=1u<<(10+i);
    }
    void silence() { potential=0;arc={};refractory=0;notes.fill(0); pool.fill({}); last={}; }
    void key(int k,float vel) {
        if(k>=0 && k<128) notes[k]=vel;
        if(vel>0) for(int i=0;i<4;i++) if(p.h[i].midi && p.h[i].mode==Cloud) wait[i]=0;
    }
    Frame tick(Frame in) {
        if(!p.freeze) {
            buf[write]={in.l+p.feedback*last.l,in.r+p.feedback*last.r};
            peaks[peakIndex]=std::max({peaks[peakIndex],std::abs(buf[write].l),std::abs(buf[write].r)});
            bucket+=40;
            if(bucket>=rate) {
                bucket-=rate;
                peakIndex=(peakIndex+1)%peaks.size();
                peaks[peakIndex]=0;
            }
            if(++write==int(buf.size())) write=0;
            valid=std::min(valid+1,int(buf.size()));
        }
        float level=std::max(std::abs(in.l),std::abs(in.r));
        fast+=float(800/rate)*(level-fast); slow+=float(18/rate)*(level-slow);
        if(cooldown>0) --cooldown;
        bool hit=!cooldown && fast>.01f+2*slow;
        if(hit) cooldown=int(.06*rate);
        for(int i=0;i<4;i++) {
            const auto& h=p.h[i];
            if(!h.enabled) continue;
            if(h.mode==Attack) { if(hit) schedule(i); continue; }
            if(--wait[i]<=0) {
                schedule(i);
                wait[i]+=h.mode==Cloud?rate/h.density:rate*60/(p.bpm*std::max(1.f,std::round(h.density/4)));
            }
        }
        clockHz+=200;
        if(clockHz>=rate){clockHz-=rate;physics();}
        if(p.collide || p.life || contact>0){
            contact+=smooth*(((p.collide || p.life)?1.f:0.f)-contact);
            if(!p.collide && !p.life && contact<1.e-6f)contact=0;
        }
        Frame sum{}, groups[4]{};
        bool moving=false;
        for(int i=0;i<4;i++){
            auto& m=motion[i];
            float target=std::clamp(p.pan[i]+m.x,-1.f,1.f)*(1-.9f*p.gravity);
            m.pan+=smooth*(target-m.pan);
            m.damp+=smooth*(m.water-m.damp);
            if(!target && std::abs(m.pan)<1.e-6f) m.pan=0;
            if(!m.water && m.damp<1.e-6f) m.damp=0;
            moving|=m.pan!=0 || m.damp!=0;
        }
        for(auto& g:pool) if(g.left) {
            int a=int(g.pos), b=a+1==int(buf.size())?0:a+1;
            float f=float(g.pos-a), t=float(g.left)/g.length;
            float w=4*t*(1-t); w*=w*p.h[g.head].gain;
            if(p.h[g.head].enabled) {
                auto& bus=moving?groups[g.head]:sum;
                float gl=g.l,gr=g.r;
                if(contact>0 && !g.kind){
                    auto& b=g.body;
                    b.left+=smooth*(b.targetL-b.left);b.right+=smooth*(b.targetR-b.right);
                    gl+=contact*(b.left-gl);gr+=contact*(b.right-gr);
                }
                bus.l+=w*gl*(buf[a].l+f*(buf[b].l-buf[a].l));
                bus.r+=w*gr*(buf[a].r+f*(buf[b].r-buf[a].r));
            }
            --g.left; g.pos+=g.step;
            if(g.pos<0) g.pos+=buf.size();
            if(g.pos>=buf.size()) g.pos-=buf.size();
        }
        if(moving) for(int i=0;i<4;i++){
            auto& m=motion[i];
            auto s=groups[i];
            if(m.damp>0){
                m.low.l+=cutoff*(s.l-m.low.l);
                m.low.r+=cutoff*(s.r-m.low.r);
                s.l+=m.damp*(m.low.l-s.l);
                s.r+=m.damp*(m.low.r-s.r);
            }else m.low={};
            sum.l+=s.l*std::sqrt(1-m.pan);
            sum.r+=s.r*std::sqrt(1+m.pan);
        }
        last={std::tanh(sum.l),std::tanh(sum.r)};
        wet+=float(180/rate)*(p.mix-wet);
        Frame out{in.l+wet*(last.l-in.l), in.r+wet*(last.r-in.r)};
        output[cursor]=.5f*(out.l+out.r);
        cursor=(cursor+1)%output.size();
        return out;
    }
};
}
