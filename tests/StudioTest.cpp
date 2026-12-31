#include "../Source/Studio/Collection.h"
#include "../Source/Fx/FxEngine.h"
#include <cstdio>
#include <set>
#include <array>
#include <stdexcept>
using namespace fxp;
// Exercise the full wet path, including the 30 ms receiver crossfade.
static void testHairio(double rate){
    auto defs=collection("Hairio").defs;
    FxEngine fx;
    fx.init(defs);
    Globals g;
    auto run=[&](double seconds,float amplitude=0.f){
        float peak=0;
        int n=int(rate*seconds);
        for(int i=0;i<n;i+=197){
            int size=std::min(n-i,197);
            float l[197]{},r[197]{};
            for(int j=0;j<size;j++)l[j]=amplitude*float(std::sin(2770.*(i+j)/rate));
            fx.process(l,r,size,120);
            for(int j=0;j<size;j++){
                if(!std::isfinite(l[j]+r[j]))throw std::runtime_error("Hairio nonfinite");
                if(amplitude!=0 && g.algo==0 && r[j]!=0)throw std::runtime_error("Hairio silent channel");
                peak=std::max({peak,std::abs(l[j]),std::abs(r[j])});
            }
        }
        return peak;
    };
    for(size_t a=0;a<defs.size();++a){
        auto& d=defs[a];
        g.algo=int(a);fx.setGlobals(g);fx.prepare(rate);
        if(run(.2)!=0)throw std::runtime_error(d.id+" generates sound at rest");
        auto& params=fx.values(g.algo);
        for(int k=0;k<8;++k){
            for(size_t i=0;i<params.size();++i){
                const auto& p=d.params[i];
                if(p.type==PType::Choice)params[i]=float(k%(int(p.max)+1));
                else params[i]=k%2?p.min:p.max;
            }
            if(run(.06)!=0)throw std::runtime_error(d.id+" leaks on parameter change");
        }
        for(size_t i=0;i<params.size();++i)params[i]=d.params[i].def;
        fx.reset();
        if(d.id=="tx"){
            float quiet=run(.1,1.e-5f);
            if(!(quiet>0 && quiet<.001f))throw std::runtime_error("Hairio quiet input");
            if(run(.1,.25f)<.01f)throw std::runtime_error("Hairio lost wet output");
            run(.45);
            if(run(.1)!=0)throw std::runtime_error("Hairio carrier persists");
            run(.02,.2f);fx.reset();
            if(run(.05)!=0)throw std::runtime_error("Hairio reset");
        }
        if(d.id=="radio"){
            // EME at its shortest delay (800 ms) must echo across a silent gap.
            params[1]=0;
            run(.05,.2f);run(.65);
            if(run(.25)<.001f)throw std::runtime_error("Hairio missing EME echo");
        }
    }
}

int main() {
    for(double rate:{44100.,48000.,96000.})testHairio(rate);
    int count=0;
    for(const char* target:{"Isku","Vari","Saro","Muotoilija","Keinu","Liike","Avaruus","Suodin","Tulivuori","Silmukka","Kudos","Hairio"}){
        auto product=collection(target);
        std::set<std::string> ids;
        for(auto& d:product.defs) {
            if(!ids.insert(d.id).second||!d.make||d.params.empty())return 1;
            for(auto& p:d.params){
                if(!ids.insert(d.id+"_"+p.id).second||p.min>=p.max||p.def<p.min||p.def>p.max||
                    (p.centre!=0&&(p.centre<=p.min||p.centre>=p.max))){
                    std::printf("Bad parameter %s/%s\n",d.id.c_str(),p.id.c_str());return 2;
                }
            }
            for(double rate:{44100.,48000.,96000.}){
                FxEngine fx;
                std::vector<AlgoDef> defs{d};
                fx.init(defs);fx.prepare(rate);
                Globals g;fx.setGlobals(g);fx.noteOn(45);fx.noteOn(64);
                double energy=0;
                for(int block=0;block<330;++block){
                    if(block==230||block==280) {
                        auto& v=fx.values(0);
                        for(size_t k=0;k<v.size();++k)v[k]=block==230?d.params[k].max:d.params[k].min;
                        g.freeze=g.sync=block==230;
                        g.mix=block==230?.6f:1.f;
                        fx.setGlobals(g);
                    }
                    if(block==160){fx.noteOff(45);fx.noteOff(64);}
                    constexpr int N=197;
                    float a[N],b[N],sc[N];
                    for(int i=0;i<N;i++){
                        double t=(block*N+i)/rate;
                        a[i]=float(.14*std::sin(t*1727)+.09*std::cos(t*721));
                        b[i]=float(.15*std::sin(t*1733));
                        sc[i]=float(.33*std::sin(t*2200));
                    }
                    fx.process(a,b,N,120,block*N*2/rate,sc,sc);
                    if(fx.latency()<0||fx.latency()>rate*.25)return 3;
                    for(int i=0;i<N;i++){
                        if(!std::isfinite(a[i]+b[i])||std::max(std::abs(a[i]),std::abs(b[i]))>100){
                            std::printf("Unstable %s %g %d\n",d.id.c_str(),rate,block);return 4;
                        }
                        if(block<230)energy+=a[i]*a[i]+b[i]*b[i];
                    }
                }
                if(energy<1e-8 && d.id!="hajoava"){std::printf("Silent %s %g\n",d.id.c_str(),rate);return 5;}
            }
            ++count; std::printf("%s/%s ok\n",target,d.id.c_str());
        }
    }
    std::printf("Passed %d algorithms\n",count);
    return count == 49 ? 0 : 6;
}
