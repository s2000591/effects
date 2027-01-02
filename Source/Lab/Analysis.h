#pragma once
#include "Engine.h"
namespace lab {
constexpr int B=12,M=16384;
constexpr float edge[]={20,50,80,120,200,350,600,1000,2000,4000,8000,12000,20000};
struct Analysis {
    juce::dsp::FFT fft{14},shortFFT{11};
    float history[2][M]{},buf[2][2*M]{},hann[M]{},rate=48000;
    float level[36]{},count[36]{},last[36]{},corr[B]{},side[B]{},energy[B]{};
    float tail[3][150]{},origin[3]{},previous=0;
    int pos=0,frames=0,elapsed=0,point=150,trigger=0,note=-1;
    Analysis(){for(int i=0;i<M;i++)hann[i]=.5f-.5f*std::cos(6.2831853f*i/M);}
    void tick(float l,float r,int kind){
        history[0][pos]=l;history[1][pos]=r;pos=(pos+1)%M;
        if(++elapsed<int(rate*(kind==Bass?.06:.02)))return;
        elapsed=0;frames++;
        int len=kind==Bass?M:N;
        for(int c=0;c<2;c++){
            for(int j=0;j<len;j++)buf[c][j]=history[c][(pos+M-len+j)%M]*hann[j*M/len];
            (kind==Bass?fft:shortFFT).performRealOnlyForwardTransform(buf[c],true);
        }
        if(kind==Bass){
            auto mag=[&](int i){
                float p=0;for(auto& x:buf)p+=x[2*i]*x[2*i]+x[2*i+1]*x[2*i+1];
                return std::sqrt(p*.5f)*4/M;
            };
            int best=1;
            for(int i=2;i<M/2-1&&i*rate/M<255;i++)if(mag(i)>mag(best))best=i;
            float peak=mag(best),x=db(mag(best-1)),y=db(peak),z=db(mag(best+1));
            float offset=std::clamp(.5f*(x-z)/std::min(-.001f,x+z-2*y),-.5f,.5f);
            float hz=(best+offset)*rate/M;
            int k=int(std::round(12*std::log2(hz/32.7032f)));
            note=(peak>.003f&&k>=0&&k<36)?k:-1;
            if(note>=0){
                level[k]+=(peak*peak-level[k])/++count[k];last[k]=peak;
            }
            return;
        }
        float e[3]{},ll[B]{},rr[B]{},lr[B]{};
        for(int i=1,b=0;i<N/2;i++){
            float freq=i*rate/N;
            while(b<B-1&&freq>=edge[b+1])b++;
            if(freq<20||freq>20000)continue;
            for(int j=2*i;j<2*i+2;j++){
                float a=buf[0][j],d=buf[1][j];
                ll[b]+=a*a;rr[b]+=d*d;lr[b]+=a*d;
            }
        }
        for(int b=0;b<B;b++){
            float p=ll[b]+rr[b];
            corr[b]=std::clamp(lr[b]/std::sqrt(ll[b]*rr[b]+1.e-20f),-1.f,1.f);
            side[b]=std::clamp(.5f-lr[b]/(p+1.e-20f),0.f,1.f);
            energy[b]=std::sqrt(p)*2/N;
            e[b<3?0:b<7?1:2]+=energy[b]*energy[b];
        }
        float sum=e[0]+e[1]+e[2];
        if((sum>.0001f&&sum>previous*3&&point>=20)||trigger){
            point=0;trigger=0;
            for(int j=0;j<3;j++)origin[j]=.00001f;
        }
        previous=sum;
        if(point<150){
            for(int j=0;j<3;j++){
                tail[j][point]=std::sqrt(e[j]);origin[j]=std::max(origin[j],tail[j][point]);
            }
            point++;
        }
    }
};
}
