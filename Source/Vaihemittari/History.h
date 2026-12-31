#pragma once
#include "Engine.h"
#include <atomic>
#include <deque>
#include <numeric>

namespace vaihe {
// One producer (audio), one consumer (editor). Never overwrite unread frames.
struct Sample { double bar=0;float kick=0,bass=0;int epoch=0; };
struct Queue {
    static constexpr unsigned mask=16383;
    std::array<Sample,mask+1> data{};
    std::atomic<unsigned> head{0},tail{0};
    std::atomic<bool> enabled{false};
    int epoch=0,stride=24,counter=0;
    double k=0,b=0;
    void restart() { ++epoch; k=b=0;counter=0; }
    void feed(double bar,Pair drum,Pair dry) {
        k+=.5*(drum.l+drum.r); b+=.5*(dry.l+dry.r);
        if(++counter<stride)return;
        auto i=head.load(std::memory_order_relaxed),next=(i+1)&mask;
        if(next!=tail.load(std::memory_order_acquire)) {
            data[i]={bar,(float)(k/counter),(float)(b/counter),epoch};
            head.store(next,std::memory_order_release);
        } else ++epoch;
        k=b=0;counter=0;
    }
    bool pop(Sample& value) {
        auto i=tail.load(std::memory_order_relaxed);
        if(i==head.load(std::memory_order_acquire))return false;
        value=data[i];tail.store((i+1)&mask,std::memory_order_release);
        return true;
    }
};
struct Metric {
    double x=0,y=0,z=0;
    void add(float a,float b){x+=a*a;y+=b*b;z+=2*a*b;}
    bool valid()const{return std::min(x,y)>1e-8 && std::min(x,y)>.001*std::max(x,y);}
    float value()const{return valid()?(float)std::clamp(z/(x+y),-1.,1.):0;}
};
struct Filter {
    double a=0,b=0,c=0,x1=0,x2=0,y1=0,y2=0;
    void setup(double hz,double sr){
        double w=2*pi*hz/sr,d=std::sin(w)/3.;
        a=d/(1+d);b=2*std::cos(w)/(1+d);c=(1-d)/(1+d);
    }
    float tick(float x) {
        double y=a*(x-x2)+b*y1-c*y2;
        x2=x1;x1=x;y2=y1;y1=y;return (float)y;
    }
};
constexpr int bands=6;
constexpr int centres[bands]={160,110,80,60,45,32};
struct Cell {Metric a,b,band[bands];};
struct Hit {int at;Metric a,b;};
struct Suggestion {int count=0;float ms=0,score=0,base=0;bool invert=false;};
struct Analysis {
    std::deque<Sample> samples;
    std::vector<float> kick,dry,test;
    std::vector<Cell> cells;
    std::vector<Hit> hits;
    double rate=2000,start=0,end=0;
    int bars=8;
    static constexpr int cols=32;
    void append(Sample v) {
        if(!samples.empty() && (v.epoch!=samples.back().epoch || v.bar<samples.back().bar))samples.clear();
        samples.push_back(v);
        while(samples.size()>240000 || samples.front().bar<v.bar-17) samples.pop_front();
    }
    int size()const{return (int)samples.size();}
    float shifted(int i,double shift)const{
        double p=i-shift;
        if(p<0 || p>size()-1)return 0;
        if(p==size()-1)return samples.back().bass;
        int j=(int)p;
        return samples[(size_t)j].bass*(float)(1-(p-j))+samples[(size_t)j+1].bass*(float)(p-j);
    }
    void analyse(Settings s,int span) {
        bars=span;
        cells.assign((size_t)bars*cols,Cell{});hits.clear();
        const int n=size();
        kick.resize(n);dry.resize(n);test.resize(n);
        if(!n){start=0;end=span;return;}
        end=std::max((double)span,std::floor(samples.back().bar)+1);
        start=end-bars;
        Allpass ap;
        Filter filters[2][bands];
        for(auto& row:filters) for(int j=0;j<bands;++j)row[j].setup(centres[j],rate);
        double pole=coefficient(s.hz,rate),slow=0,fast=0;
        int last=-n-1;
        float states[3][2]={};
        float alpha=(float)(1-std::exp(-2*pi*180/rate));
        for(int i=0;i<n;++i) {
            const auto& v=samples[(size_t)i];
            float t=shifted(i,s.ms*.001*rate);
            if(s.rotate)t=ap.tick(t,pole);
            float signal[]={v.kick,v.bass,s.invert?-t:t};
            for(int j=0;j<3;++j) {
                auto& f=states[j]; f[0]+=alpha*(signal[j]-f[0]);f[1]+=alpha*(f[0]-f[1]);
                signal[j]=f[1];
            }
            kick[i]=signal[0]; dry[i]=signal[1]; test[i]=signal[2];
            int col=(int)std::floor((v.bar-start)*cols);
            Cell* cell=col>=0 && col<(int)cells.size()?&cells[(size_t)col]:nullptr;
            if(cell){cell->a.add(kick[i],dry[i]);cell->b.add(kick[i],test[i]);}
            for(int j=0;j<bands;++j){
                float kf=filters[0][j].tick(kick[i]),bf=filters[1][j].tick(test[i]);
                if(cell)cell->band[j].add(kf,bf);
            }
            double a=std::abs(v.kick);
            fast+=(a-fast)*.22;slow+=(a-slow)*.007;
            if(fast>.001+3*slow && i-last>.095*rate){
                last=i;if(cell)hits.push_back({i,{},{}});
            }
        }
        for(auto& h:hits)for(int j=h.at;j<std::min(n,h.at+(int)(rate*.1));++j){
            h.a.add(kick[j],dry[j]); h.b.add(kick[j],test[j]);
        }
    }
    // Same time shift and sign for all hits. Penalise ambiguous, inconsistent matches.
    Suggestion suggest()const {
        Suggestion result;
        int radius=(int)std::floor(.012*rate),length=(int)(.10*rate);
        std::vector<int> usable;
        for(auto& h:hits)if(h.at>=radius && h.at+length+radius<size() && h.a.valid())usable.push_back(h.at);
        result.count=(int)usable.size();
        if(result.count<3)return result;
        double best=-10;
        for(int shift=-radius;shift<=radius;++shift){
            double val=0,sq=0;
            for(int i:usable) {
                Metric m;
                for(int j=i;j<i+length;++j)m.add(kick[j],dry[j-shift]);
                double v=m.value();val+=v;sq+=v*v;
            }
            val/=result.count;
            if(shift==0)result.base=(float)val;
            double score=std::abs(val)-.4*std::sqrt(std::max(0.,sq/result.count-val*val))-.04*std::abs(shift)/radius;
            if(score>best){
                best=score; result.ms=(float)(1000.*shift/rate);result.invert=val<0;result.score=(float)std::abs(val);
            }
        }
        return result;
    }
};
}
