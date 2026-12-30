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
};
class Engine {
    struct Grain {
        int left=0, length=0, head=0;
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

    void burst(int i, int note, float vel, bool backwards) {
        const auto& h=p.h[i];
        const double ratio=std::exp2((h.tune+(note<0?0:note-p.root))/12.);
        int length=int(h.size*.001*rate);
        // Keep both interpolation taps in the recorded region for the full grain.
        const double speed=backwards?-ratio:ratio;
        const double drift=((p.freeze?0.:1.)-speed)*length;
        const double low=2+std::max(0.,-drift), high=valid-2-std::max(0.,drift);
        if(high<low) return;
        for(auto& g:pool) if(!g.left) {
            g.left=g.length=length; g.head=i; g.step=speed;
            g.pos=write-std::clamp((h.age+.045*h.spread*(random()-.5))*rate,low,high);
            if(g.pos<0) g.pos+=buf.size();
            float pan=h.spread*(2*random()-1);
            g.l=vel*std::sqrt(1-pan); g.r=vel*std::sqrt(1+pan);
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
    void capture(Display& d) const noexcept {
        d.count=0;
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
            const auto l=g.l*g.l, r=g.r*g.r;
            const float t=float(g.left)/g.length, w=4*t*(1-t);
            double distance=write-g.pos;
            if(distance<0) distance+=buf.size();
            d.dots[d.count++]={(r-l)/std::max(l+r,1.e-20f),float(g.step),
                1-t,float(g.length/rate),w*w*p.h[g.head].gain*std::sqrt(.5f*(r+l)),
                float(distance/rate),g.head};
        }
    }
    void prepare(double sr) {
        *this=Engine{};
        rate=sr; buf.resize(size_t(sr*30)+8);
        for(unsigned i=0;i<4;i++) rows[i]=1u<<(10+i);
    }
    void silence() { notes.fill(0); pool.fill({}); last={}; }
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
        Frame sum{};
        for(auto& g:pool) if(g.left) {
            int a=int(g.pos), b=a+1==int(buf.size())?0:a+1;
            float f=float(g.pos-a), t=float(g.left)/g.length;
            float w=4*t*(1-t); w*=w*p.h[g.head].gain;
            if(p.h[g.head].enabled) {
                sum.l+=w*g.l*(buf[a].l+f*(buf[b].l-buf[a].l));
                sum.r+=w*g.r*(buf[a].r+f*(buf[b].r-buf[a].r));
            }
            --g.left; g.pos+=g.step;
            if(g.pos<0) g.pos+=buf.size();
            if(g.pos>=buf.size()) g.pos-=buf.size();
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
