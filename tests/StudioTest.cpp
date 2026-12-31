#include "../Source/Studio/Collection.h"
#include "../Source/Fx/FxEngine.h"
#include <cstdio>
#include <set>
#include <array>
#include <stdexcept>
using namespace fxp;
int main() {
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
