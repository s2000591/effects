#pragma once
#include <array>
#include "../Common/AutoGain.h"
#include <algorithm>
#include <cmath>
#include <complex>
#include <vector>

namespace spectrum {
using Curve=std::array<float,64>;
struct Params {
    float depth=.42f,neighbour=.5f,tame=.4f,detail=.12f,exaggerate=0,mix=1,output=1;
    bool fine=false,frozen=false,match=false;
    Curve target{};
};
struct Engine {
    int N=2048,H=N/4;
    using Pair=std::complex<float>;
    using Frame=std::vector<float>;
    using Bins=std::vector<Pair>;
    Frame window{},input[2]{},acc[2]{};
    Bins bins[2]{};
    Bins rot;
    std::vector<int> rev,band;
    Frame fraction;
    Curve count{},average{},gain{},level{},reference{},mastered{};
    mixdsp::AutoGain compensation;
    int pos=0,frames=0;
    float rate=48000,blend=1,trim=1,weight=0;
    void resetLearn(){average={};weight=0;frames=0;reference={};}
    void prepare(double sr){
        compensation.prepare(sr);
        rate=float(sr);pos=0;gain={};resetLearn();
        // Preserve the window duration across sample-rate families.
        N=sr>=140000?8192:sr>=70000?4096:2048;
        H=N/4;
        window.resize(N);rev.resize(N);rot.resize(N/2);band.resize(N/2+1);fraction.resize(N/2+1);
        for(auto& x:input)x.assign(N,0);
        for(auto& x:acc)x.assign(N,0);
        for(auto& x:bins)x.resize(N);
        count.fill(0);
        for(int i=0;i<N;i++){
            int j=i,r=0;
            for(int q=N;q>1;q>>=1){r=2*r+(j&1);j>>=1;}
            rev[i]=r;
            double phase=6.283185307179586*i/N;
            window[i]=float(.5-.5*std::cos(phase));
            if(i<N/2)rot[i]=Pair(float(std::cos(phase)),float(-std::sin(phase)));
            if(i<=N/2){
                // Linear spacing near DC, progressively wider high bands.
                const double hz=i*sr/N;
                // Split each bin between adjacent centres. Avoid a one-bin jump in
                // the learned curve when the host changes sample rate.
                const double centre=std::clamp(64*std::log1p(hz/375.)/std::log1p(22050./375.)-.5,0.,63.);
                int b=band[i]=std::min(62,int(centre));
                float f=fraction[i]=float(centre-b);
                count[b]+=1-f;count[b+1]+=f;
            }
        }
        slew=1-std::exp(-150.f/rate);trim=blend=1;
    }
    void fft(Bins& x,bool inverse){
        for(int i=0;i<N;i++)if(i<rev[i])std::swap(x[i],x[rev[i]]);
        for(int h=1;h<N;h*=2)for(int start=0;start<N;start+=2*h)
            for(int j=0;j<h;j++){
                Pair w=rot[j*N/(2*h)];
                Pair a=x[start+j],b=x[start+j+h]*(inverse?std::conj(w):w);
                x[start+j]=a+b;x[start+j+h]=a-b;
            }
    }
    void analyse(const Params& p){
        Curve power{};
        float total=0;
        for(int c=0;c<2;c++){
            for(int i=0;i<N;i++)bins[c][i]=window[i]*input[c][(pos+i)%N];
            fft(bins[c],false);
            for(int k=0;k<=N/2;k++){
                float value=std::norm(bins[c][k])/(N*float(N));
                int b=band[k];
                power[b]+=value*(1-fraction[k]);
                power[b+1]+=value*fraction[k];
            }
        }
        for(auto x:power)total+=x;
        bool active=total>1.e-8f;
        float speed=1-std::exp(-H/(2.f*rate));
        if(active&&!p.frozen){weight+=speed*(1-weight);frames=std::min(frames+1,1000000);}
        for(int i=0;i<64;i++){
            float norm=power[i]/std::max(1.f,count[i]);
            level[i]=10*std::log10(norm+1.e-12f);
            float relative=norm/std::max(total,1.e-10f);
            if(active&&!p.frozen)average[i]+=speed*(relative-average[i]);
            reference[i]=p.frozen?p.target[i]:10*std::log10(average[i]/std::max(weight,1.e-6f)+1.e-10f);
            mastered[i]=10*std::log10(relative+1.e-10f);
        }
        int stride=p.fine?1:2;
        Curve desired{};
        auto group=[&](const Curve& x,int i){
            i=std::clamp(i,0,64-stride);
            if(stride==1)return x[i];
            float hi=std::max(x[i],x[i+1]),lo=std::min(x[i],x[i+1]);
            return hi+10*std::log10(.5f+.5f*std::pow(10.f,(lo-hi)*.1f));
        };
        for(int i=0;i<64;i+=stride){
            float now=group(mastered,i);
            float delta=now-group(reference,i);
            float contrast=now-.5f*(group(mastered,i-stride)+group(mastered,i+stride));
            float gate=std::clamp((group(level,i)+88)/22,0.f,1.f);
            float excess=std::max(0.f,delta-2);
            float tail=std::clamp(-delta-2,0.f,15.f);
            float resonant=std::max(0.f,contrast-4);
            desired[i]=active?std::clamp(-p.depth*excess+p.detail*tail
                         -p.tame*resonant+p.exaggerate*std::clamp(contrast,-12.f,12.f),-18.f,9.f)*gate:0;
        }
        Curve linear{};
        for(int i=0;i<64;i+=stride){
            float around=.5f*(desired[std::max(0,i-stride)]+desired[std::min(64-stride,i+stride)]);
            float value=desired[i]+.67f*p.neighbour*(around-desired[i]);
            float time=value<gain[i]?.024f:.16f;
            gain[i]+=(value-gain[i])*(1-std::exp(-H/(rate*time)));
            linear[i]=std::pow(10.f,gain[i]*.05f);
            if(stride==2){gain[i+1]=gain[i];linear[i+1]=linear[i];}
        }
        for(int c=0;c<2;c++){
            for(int k=0;k<N;k++){
                int j=std::min(k,N-k),b=band[j];
                bins[c][k]*=linear[b]+fraction[j]*(linear[b+1]-linear[b]);
            }
            fft(bins[c],true);
            // Four Hann overlaps have a constant squared sum of 1.5.
            for(int i=0;i<N;i++)acc[c][(pos+i)%N]+=bins[c][i].real()*window[i]/(1.5f*N);
        }
    }
    float slew=0;
    void process(float& left,float& right,const Params& p,bool bypass=false){
        float x[2]={left,right},y[2];
        blend+=slew*(p.mix-blend);trim+=slew*(p.output-trim);
        // The circular input buffer holds the dry sample exactly N samples ago.
        const float factor=compensation.process(input[0][pos],input[1][pos],
                                                acc[0][pos],acc[1][pos],p.match);
        for(int c=0;c<2;c++){
            float dry=input[c][pos];
            y[c]=bypass?dry:(dry+blend*(acc[c][pos]*factor-dry))*trim;
            input[c][pos]=std::isfinite(x[c])?x[c]:0;acc[c][pos]=0;
        }
        pos=(pos+1)%N;
        if(pos%H==0)analyse(p);
        left=y[0];right=y[1];
    }
};
}
