#pragma once
#include <juce_dsp/juce_dsp.h>
namespace lab {
enum Kind { Bass,Width,Tail,Gate,Smooth,Ess,Ride,Split,Anchor,Dry,Clean };
constexpr int N=2048,H=N/4;
using Frame=std::array<float,N>;
inline float db(float x){return 20*std::log10(std::max(x,1e-6f));}
inline float amp(float x){return std::pow(10.f,x*.05f);}
struct Spectral {
    juce::dsp::FFT fft{11};
    Frame ring[2]{},ola[2]{},window{},gain{},noise{},peak{},mean{};
    std::array<float,2*N> buf[2]{};
    int pos=0,learned=0;
    bool learning=false;
    Spectral(){for(int j=0;j<N;j++)window[j]=.5f-.5f*std::cos(6.2831853f*j/N);}
    void clear(){
        for(auto& a:ring)a.fill(0);
        for(auto& a:ola)a.fill(0);
        gain.fill(1);peak.fill(0);pos=0;
    }
    void process(int kind,float amount,float sensitivity,float rate,bool learn){
        for(int c=0;c<2;c++){
            for(int j=0;j<N;j++)buf[c][j]=ring[c][(pos+j)%N]*window[j];
            fft.performRealOnlyForwardTransform(buf[c].data(),true);
        }
        if(learn&&!learning){noise.fill(0);learned=0;}
        learning=learn;
        if(learn)learned=std::min(learned+1,1000);
        for(int k=0;k<=N/2;k++){
            float power=0;
            for(auto& b:buf)power+=b[2*k]*b[2*k]+b[2*k+1]*b[2*k+1];
            mean[k]=std::sqrt(power*.5f);
        }
        float decay=std::exp(-H/(rate*(.04f+.5f*sensitivity)));
        for(int k=0;k<=N/2;k++){
            float x=mean[k],g=1;
            if(learn)noise[k]+=(x-noise[k])/learned;
            else if(kind==Clean)g=std::max(.03f,1-noise[k]*(.5f+3*sensitivity)/(x+1e-7f));
            else if(kind==Dry){
                peak[k]=std::max(x,peak[k]*decay);
                g=std::clamp(x/(peak[k]+1.e-7f),.05f,1.f);
            }else if(kind==Smooth){
                int width=4+k/18,lo=std::max(0,k-width),hi=std::min(N/2,k+width);
                float sum=0;
                for(int j=lo;j<=hi;j++)sum+=mean[j];
                g=std::clamp((sum-x)/(hi-lo)*(4-3*sensitivity)/(x+1.e-6f),.12f,1.f);
            }
            gain[k]+=(g-gain[k])*(g<gain[k]?.52f:.16f);
            for(auto& b:buf)for(int j=0;j<2;j++)b[2*k+j]*=1+amount*(gain[k]-1);
        }
        for(int c=0;c<2;c++){
            fft.performRealOnlyInverseTransform(buf[c].data());
            for(int j=0;j<N;j++)ola[c][(pos+j)%N]+=buf[c][j]*window[j]*(2.f/3);
        }
    }
};
struct Engine {
    Spectral st;
    float sr=48000,fast=0,slow=0,g=1,bottom[2]{},dc[2]{},hi[2]{},focus[2]{},upper[2]{};
    int hold=0,clock=0;
    bool open=false;
    float reduction=0;
    void reset(float rate){
        sr=rate;fast=slow=0;g=1;hold=clock=0;open=false;st.clear();
        for(auto a:{bottom,dc,hi,focus,upper})a[0]=a[1]=0;
    }
    static bool spectral(int k){return k==Clean||k==Dry||k==Smooth;}
    void run(int k,float* l,float* r,const float* sc,int n,float a,float b,float mix,bool diff,bool learn,
             int monitor,float centre,float ratio){
        auto coef=[&](float f){return 1-std::exp(-6.2831853f*f/sr);};
        float omega=6.2831853f*std::min(centre,sr*.45f)/sr;
        float alpha=.5f*std::sin(omega)*(ratio-1/ratio);
        float b0=alpha/(1+alpha),a1=-2*std::cos(omega)/(1+alpha),a2=(1-alpha)/(1+alpha);
        float bass=coef(45+135*b),top=coef(3000+7000*b);
        float threshold=amp(-65+55*b),release=1/(sr*.09f);
        reduction=0;
        for(int i=0;i<n;i++){
            float in[]={l[i],r[i]},out[]={l[i],r[i]};
            if(k<=Tail){
                for(int c=0;c<2;c++){
                    float band=b0*in[c]+focus[c];
                    focus[c]=upper[c]-a1*band;upper[c]=-b0*in[c]-a2*band;
                    if(monitor==1)out[c]=band;
                    if(monitor==2)out[c]=(in[0]+in[1])*.5f;
                    if(monitor==3)out[c]=(in[0]-in[1])*.5f;
                }
            }else if(spectral(k)){
                int j=st.pos;
                for(int c=0;c<2;c++){
                    out[c]=st.ola[c][j];st.ola[c][j]=0;
                    float dry=st.ring[c][j];st.ring[c][j]=in[c];in[c]=dry;
                }
                st.pos=(j+1)%N;
                if(st.pos%H==0)st.process(k,a,b,sr,learn);
            }else{
                float level=std::max(std::abs(in[0]),std::abs(in[1]));
                if(k==Gate&&sc)level=std::abs(sc[i]);
                if(k==Ess){
                    level=0;
                    for(int c=0;c<2;c++){hi[c]+=top*(in[c]-hi[c]);level=std::max(level,std::abs(in[c]-hi[c]));}
                }
                fast+=(level-fast)*(level>fast?std::min(1.f,2000/sr):45/sr);
                slow+=(level-slow)*(k==Ride?4.f:12.f)/sr;
                float target=1,speed=release;
                if(k==Gate){
                    if(fast>threshold){hold=int(.04f*sr);open=true;}
                    else if(hold>0)--hold;
                    else if(fast<threshold*.55f)open=false;
                    target=open?1:1-a;speed=open?1100/sr:release;
                }
                if(k==Ride){
                    target=slow<.001f?1:std::clamp(threshold/(slow+1.e-6f),.25f,3.f);
                    target=1+a*(target-1);speed=3/sr;
                }
                if(k==Ess){target=1-a*std::clamp((fast-.012f)*13,0.f,.97f);speed=target<g?1400/sr:release;}
                if(k==Split){target=std::clamp((fast/(slow+.0001f)-1)*(.35f+2*b),0.f,1.f);speed=500/sr;}
                g+=speed*(target-g);
                for(int c=0;c<2;c++){
                    float x=in[c];
                    if(k==Anchor){
                        bottom[c]+=bass*(x-bottom[c]);
                        float sat=std::tanh(bottom[c]*5);float harmonic=sat*sat;
                        dc[c]+=bass*.35f*(harmonic-dc[c]);
                        out[c]=x+a*.48f*(harmonic-dc[c]);
                    }else if(k==Ess)out[c]=hi[c]+g*(x-hi[c]);
                    else if(k==Split)out[c]=x*(a*g+(1-a)*(1-g));
                    else out[c]=x*g;
                }
            }
            for(int c=0;c<2;c++){
                float value=diff?in[c]-out[c]:in[c]+mix*(out[c]-in[c]);
                (c?r:l)[i]=std::isfinite(value)?value:0;
                reduction=std::max(reduction,std::abs(in[c]-out[c]));
            }
        }
    }
};
}
