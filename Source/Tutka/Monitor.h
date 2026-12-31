#pragma once
#include "MixTools.h"
#include <utility>
namespace tutka {
using namespace kfx::inspect;
struct Range {double low,centre,high;};
// Half-power edges of the prewarped constant-peak SVF used by Band::pass.
inline Range passband(double rate,double freq,double q){
    const double scale=rate/kfx::rv::kPi;
    freq=std::clamp(freq,10.,rate*.45);
    const double k=.5/std::clamp(q,.15,40.),ratio=std::hypot(1.,k)+k;
    const double w=std::tan(freq/scale);
    return {scale*std::atan(w/ratio),freq,scale*std::atan(w*ratio)};
}
struct Monitor {
    static constexpr int bins=400;
    std::array<Stereo,bins> trend{};
    std::vector<Stereo> wave;
    float input=0,output=0,a=0,b=0,maxGr=0;
    bool right=false;
    int64_t start=0,peakAt=0;
    // The processor writes stereo input and processed output separately.
    // Present the strongest channel, aligning the 32-sample filter delay.
    void capture(const History& main,const History& side,int64_t end){
        const int64_t window=(int64_t)(main.sr*.1);
        if(end<window+32)return;
        int64_t begin=std::max<int64_t>(32,end-int64_t(main.sr*.35));
        input=output=0;peakAt=begin;right=false;
        for(auto i=begin;i<end;++i){
            auto x=main.at(i-32);
            if(peak(x)>input){input=peak(x);peakAt=i;right=std::abs(x.r)>std::abs(x.l);}
        }
        start=std::clamp(peakAt-window/2,int64_t(32),end-window);
        wave.resize((size_t)window);
        for(int64_t i=0;i<window;++i){
            auto x=main.at(start+i-32),y=side.at(start+i);
            wave[(size_t)i]={right?x.r:x.l,right?y.r:y.l};
            output=std::max(output,std::abs(wave[(size_t)i].r));
        }
    }
    std::pair<int,int> zoom(double rate,int ms)const{
        if(wave.size()<2)return {0,0};
        const int n=std::clamp(int(rate*ms*.001),2,int(wave.size()));
        return {std::clamp(int(peakAt-start)-n/2,0,int(wave.size())-n),n};
    }
    void update(const History& main,const History& side,int64_t end,bool duck){
        const auto count=main.capacity;
        double sumA=0,sumB=0;
        int samples=0;maxGr=0;
        for(int j=0;j<bins;++j){
            int64_t first=std::max<int64_t>(0,end-count+j*count/bins);
            const auto stop=end-count+(j+1)*count/bins;
            double left=0,rightValue=0;
            for(auto i=first;i<stop;++i){
                auto key=side.at(i);
                if(duck){
                    left=std::max(left,double(key.l));rightValue=std::max(rightValue,double(key.r));
                }else{
                    left+=energy(main.at(i));rightValue+=energy(key);
                }
            }
            if(duck){
                trend[j]={db(float(left)),float(rightValue)};
                maxGr=std::max(maxGr,float(rightValue));
            }else{
                auto n=std::max<int64_t>(1,stop-first);
                trend[j]={db(float(std::sqrt(left/n))),db(float(std::sqrt(rightValue/n)))};
                if(j>=bins-80&&stop>first){sumA+=left;sumB+=rightValue;samples+=int(stop-first);}
            }
        }
        a=db(float(std::sqrt(sumA/std::max(1,samples))));
        b=db(float(std::sqrt(sumB/std::max(1,samples))));
    }
};
}
