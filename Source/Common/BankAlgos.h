#pragma once
#include "AlgoCore.h"
#include "Efektiketju.h"

namespace fxp {
class BankAlgo final : public Algo {
    const kfx::EfektiKuvaus& spec;
    std::unique_ptr<kfx::Efekti> fx;
    kfx::EfektiKello clock;
    std::array<bool,128> held{};
    double trim=1;
    double values[4]{},amount=1;
    bool freeze=false,changed=true;
    void updateNotes(){
        clock.n=0;
        for(int i=0;i<128 && clock.n<8;++i)
            if(held[size_t(i)])clock.nuotti[clock.n++]=i;
        clock.muutos=(clock.muutos+1)&65535; changed=true;
    }
public:
    explicit BankAlgo(const kfx::EfektiKuvaus& d):spec(d),fx(d.tee()){
        std::string id=d.tunnus;
        if(id=="kuiskaaja")trim=.65;
        if(id=="varjo")trim=.74;
    }
    void prepare(double fs) override { clock={};clock.fs=fs;held.fill(false);fx->prepare(fs); }
    void reset() override {fx->reset();changed=true;}
    void noteOn(int n) override {if(n>=0&&n<128){held[size_t(n)]=true;clock.uusin=n;updateNotes();}}
    void noteOff(int n) override {if(n>=0&&n<128&&held[size_t(n)]){held[size_t(n)]=false;updateNotes();}}
    void position(double ppq) override {clock.ppq=ppq;}
    void apply(const float* v,const Ctx& c) override {
        clock.bpm=c.bpm;freeze=c.freeze&&spec.jaatyy;
        amount=spec.taysi?*v++:1.;
        for(int i=0;i<4;++i){
            auto& knob=spec.nuppi[i];
            if(!*knob.nimi)continue;
            double x=*v++;
            if(knob.laji[0]=='b'&&!knob.laji[1])x=.5+.5*x;
            else if(knob.laji[0]=='s'&&!knob.laji[1])x=.5+x/24.;
            else if(knob.laji[0]=='t'&&!knob.laji[1])x/=12.;
            else if(*knob.laji!='%'){
                int count=1;for(auto t=knob.laji;*t;++t)if(*t=='|')++count;
                x=(x+.5)/count;
            }
            values[i]=x;
        }
        changed=true;
    }
    void process(float& l,float& r) override {
        if(changed){fx->aseta(amount,values,freeze,clock);changed=false;}
        double a=l,b=r;
        fx->aja(a,b,clock);
        clock.ppq+=clock.bpm/(60.*clock.fs);
        double gain=trim*(1.+amount*(spec.taso-1.));
        auto protect=[](double x){
            if(std::abs(x)<=1.)return x;
            return std::copysign(1.+.25*std::tanh(4.*(std::abs(x)-1.)),x);
        };
        l=float(protect(a*gain));r=float(protect(b*gain));
    }
};
inline std::vector<AlgoDef> bankAlgos(int group){
    std::vector<AlgoDef> out;
    // Frozen 0.8 host choice ranges, independent of additions to the synth rack.
    constexpr size_t counts[] = {16,9,11};
    if(group<0 || group>=3) return out;
    for(const auto& e:kfx::efektit(group)){
        if(out.size()==counts[group])break;
        AlgoDef d;d.id=e.tunnus;d.name=e.nimi;d.freeze=e.jaatyy;
        d.make=[spec=&e]{return std::make_unique<BankAlgo>(*spec);};
        if(e.taysi)d.params.push_back(pf("amount","Määrä",0,1,.65f,"%","Efektin sisäinen voimakkuus ennen Mix-säädintä"));
        for(int i=0;i<4;++i){
            auto& knob=e.nuppi[i];
            if(!*knob.nimi)continue;
            std::string type=knob.laji,id="p"+std::to_string(i+1);
            auto key=id.c_str(),name=knob.nimi;
            float a=float(knob.oletus);
            if(type=="%")d.params.push_back(pf(key,name,0,1,a,"%",name));
            else if(type=="b")d.params.push_back(pf(key,name,-1,1,2*a-1,"%",name));
            else if(type=="s")d.params.push_back(pi(key,name,-12,12,int(kfx::ek::st(a)),"Puolisävelaskelia"));
            else if(type=="t")d.params.push_back(pc(key,name,"1/32|1/16T|1/16|1/8T|1/16.|1/8|1/4T|1/8.|1/4|1/4.|1/2|1/2.|1/1",int(std::lround(12*a)),"Isännän tempo"));
            else d.params.push_back(pc(key,name,knob.laji,kfx::ek::lista(a,1+int(std::count(type.begin(),type.end(),'|'))),name));
        }
        d.desc=group==0?"Särö ja sävy. Määrä ohjaa mallia, Mix sekoittaa alkuperäistä signaalia.":group==1?
            "Liike ja tilavaikutelma. Rytmiset efektit seuraavat isännän tempoa.":"Kokeellinen muunnos. Aloita pienellä Mix-arvolla.";
        if(d.id=="moodit"||d.id=="sointukielet"||d.id=="raepilvi"){
            d.notes=true; d.desc="Soitetut MIDI-nuotit voivat ohjata resonansseja tai rakeiden sävelkorkeutta.";
        }
        if(d.id=="hajoava")d.desc="Nauhoittaa ensin yhden silmukan. Ääni kuluu jokaisella toistolla.";
        for(const auto& p:d.params){
            if(p.type==PType::Choice){
                if(d.params.size()==1)d.macroB.emplace_back(p.id,p.max);
            }else if(p.name!="Lähtö")d.macroB.emplace_back(p.id,p.min+.8f*(p.max-p.min));
        }
        out.push_back(std::move(d));
    }
    return out;
}
}
