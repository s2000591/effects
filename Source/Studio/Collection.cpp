// Standalone inserts use library DSP directly. The synth rack has a separate contract.
#include "Collection.h"
#include "Modulation.h"
#include "Transforms.h"
#include "Fx.h"
#include "Saturate.h"
#include "JunoChorus.h"
#include "Muuntajat.h"
#include "Suotimet.h"
#include "LogicRhythm.h"
#include "Rakeet.h"
#include "Stretch.h"
#include "Kohtaaminen.h"
#include "RadioFx.h"
#include "radio/InterstellarRadio.h"
#include <stdexcept>
namespace fxp {
namespace {
using Params = std::vector<PSpec>;
using Defs = std::vector<AlgoDef>;
PSpec unit(const char* id,const char* name,float value=.5f) {return pf(id,name,0,1,value,"%",name);}
PSpec bipolar(const char* id,const char* name,float value=0) {return pf(id,name,-1,1,value,"%",name);}
PSpec hz(const char* id,const char* name,float value,float lo=20,float hi=18000) {
    return pf(id,name,lo,hi,value,"Hz",name,std::sqrt(lo*hi));
}
struct Volcano;
struct Pattern;
template<class T,class Setter>
AlgoDef def(const char* id,const char* name,const char* desc,Params params,Setter setter) {
    AlgoDef d; d.id=id; d.name=name; d.desc=desc; d.params=std::move(params);
    d.make=maker<T>([](T& x,double fs){x.prepare(fs);},setter);
    if constexpr(std::is_same_v<T,struct Volcano> || std::is_same_v<T,struct Pattern>){
        d.make=maker<T>([](T& x,double fs){x.prepare(fs);},setter,nullptr,
            [](const T& x,std::vector<float>& out){out={x.position()};return true;});
    }
    return d;
}
struct DoubleStereo {
    template<class T> static void run(T& e,float& l,float& r) {
        double a=l,b=r;e.process(a,b);l=float(a);r=float(b);
    }
};
template<class T> struct Stereo : T {
    void process(float& l,float& r){DoubleStereo::run(static_cast<T&>(*this),l,r);}
};
using Colour=Stereo<kfx::Saturaatio>;
Defs colour() {
    auto tape=def<Colour>("studio","Saturaatio","Nauhalla nopeus muuttaa bassokumpua ja ylärajaa. Luonne ohjaa mallikohtaista epälineaarisuutta.",
        {pc("model","Malli","Nauha|Putki|Muuntaja|Konsoli",0,"Studion vahvistusaste"),
         unit("drive","Ajo",.3f),bipolar("tone","Sävy"),unit("character","Luonne"),
         pc("speed","Nauhanopeus","7.5 ips|15 ips|30 ips",1,"Vain nauhamallissa"),
         pf("level","Taso",-12,12,0,"dB","Mallin lähtö")},
        [](Colour& x,const float* p,const Ctx&){
            kfx::Saturaatio::Params q;
            q.model=int(p[0]);q.drive=p[1];q.tone=p[2];q.character=p[3];q.speed=int(p[4]);q.outDb=p[5];
            x.setFixedLatency(true);x.set(q);
        });
    return {tape,def<kfx::Exciter>("air","Exciter","Luo yläsäveliä valitun rajataajuuden yläpuolelle.",
        {unit("drive","Määrä",.25f),hz("freq","Raja",3000,500,12000)},
        [](auto& x,const float* p,const Ctx&){x.set(p[0],p[1]);})};
}
struct PairDist {
    kfx::Dist a,b;
    void prepare(double fs){a.prepare(fs);b.prepare(fs);}
    int latency() const {return kfx::Dist::latency();}
    void process(float& l,float& r){l=a.process(l);r=b.process(r);}
};
template<int type> AlgoDef pedal(){
    const char* name=kfx::distTypeName(type);
    auto d=def<PairDist>("pedal",name,"Fokus rajaa säröön menevää kaistaa. Kokeile bassolla suurta fokusta ja nosta keskitaajuutta.",
        {unit("drive","Särö"),unit("tone","Sävy"),hz("band","Kaista",900,40,12000),unit("focus","Fokus",0)},
        [](PairDist& x,const float* p,const Ctx&){
            for(auto* c:{&x.a,&x.b})c->set(p[0],p[1],1,type,p[2],p[3]);
        });
    d.id="dist"+std::to_string(type);
    return d;
}
struct Clock {
    double fs=48000,beat=0;
    void prepare(double rate){fs=rate;beat=0;}
    double next(const Transport& t){
        if(t.playing)beat=t.ppq;
        double b=beat;beat+=t.bpm/(60*fs);return b;
    }
};
struct Phase:Clock {
    kfx::Phaser a,b;
    double offset=.35;
    void prepare(double sr){Clock::prepare(sr);a.prepare(sr);b.prepare(sr);}
    void process(float& l,float& r,const Transport& t){
        double b0=next(t);l=float(a.process(l,b0));r=float(b.process(r,b0+offset));
    }
};
struct Rx:Clock {
    kfx::RxSlot slot;
    kfx::RxContext ctx;
    int mask=0; double step=0;
    void prepare(double sr){Clock::prepare(sr);slot.prepare(sr);}
    void reset(){slot.reset();}
    void process(float& l,float& r,const Transport& t){
        int word=mask;
        if(step>0)word^=int(std::fmod(next(t)/step,8.0));
        ctx.bitA=word&1;ctx.bitB=word&2;ctx.bitC=word&4;
        double a=l,b=r;slot.process(a,b,ctx);l=float(a);r=float(b);
    }
};
AlgoDef demux() {
    return def<Rx>("demux","Demux Phaser","Kolme bittiä valitsee yhden kahdeksasta vaihevasteesta. Kello vaihtaa osoitetta tempon mukaan.",
        {unit("freq","Taajuus"),unit("fb","Palaute"),pt("a","A",false,"Bitti 1"),pt("b","B",false,"Bitti 2"),
         pt("c","C",false,"Bitti 4"),pc("clock","Kello","Pois|1/16|1/8|1/4|1/2",1,"Osoite XOR laskuri")},
        [](Rx& x,const float* p,const Ctx&){
            x.mask=int(p[2])+2*int(p[3])+4*int(p[4]);
            x.step=p[5]?std::exp2(p[5]-3):0;
            x.slot.set(kfx::rxDemux,1,p[0],p[1]);
        });
}
Defs modulation(){
    using Shift=Stereo<kfx::Taajuussiirto>;
    return {
        def<kfx::JunoChorus>("juno","Juno-chorus","Kolme BBD-asetusta ja vastakkaiset modulaatiovaiheet.",
            {pc("mode","Tila","I|II|I+II",0,"Chorus")},[](auto& x,const float* p,const Ctx&){x.setMode(1+int(p[0]));}),
        def<kfx::Ensemble>("ensemble","Ensemble","Leventää pitkiä ääniä.",{unit("amt","Voima",.65f)},
            [](auto& x,const float* p,const Ctx&){x.set(p[0]);}),
        def<Phase>("phase","Phaser","Kuusi allpass-astetta. Nopeus seuraa isännän tempoa.",
            {unit("amt","Voima"),pi("rate","Nopeus",0,4,2,"Viisi nopeutta"),unit("fb","Palaute"),unit("spread","Vaihe",.35f)},
            [](Phase& x,const float* p,const Ctx&){x.offset=p[3];for(auto* f:{&x.a,&x.b})f->set(p[0],int(p[1]),.9*p[2]);}),
        makeFlanger(),demux(),
        def<Shift>("shift","Taajuussiirto","Siirtää osasäveliä hertseinä. Takaisinkytkentä muodostaa nousevia ja laskevia spiraaleja.",
            {pf("hz","Siirto",-1500,1500,32,"Hz","Siirto"),pc("mode","Tila","Ylös|Alas|Rengas|Stereo",3,"Sivukaista"),
             unit("spread","Hajonta"),unit("fb","Palaute",.2f),pf("delay","Viive",2,400,40,"ms","Takaisinkytkentä",40),
             hz("lfo","LFO",.2f,.01f,20),pf("depth","Syvyys",0,500,0,"Hz","LFO")},
            [](Shift& x,const float* p,const Ctx&){x.set(p[0],int(p[1]),p[2],.9*p[3],p[4],p[5],p[6],1);})
    };
}
struct Filter {
    kh::Suodin a,b;
    void prepare(double sr){a.prepare(sr,37);b.prepare(sr,41);}
    void reset(){a.reset();b.reset();}
    int latency()const{return a.latency();}
    void process(float& l,float& r){l=float(a.process(l));r=float(b.process(r));}
};
Defs filters(){
    std::string names,cubes,wah="SVF";
    for(int i=0;i<kh::Suodin::tCount;++i){if(i)names+="|";names+=kh::Suodin::name(i);}
    for(int i=0;i<kh::ZPlane::numCubes();++i){if(i)cubes+="|";cubes+=kh::ZPlane::cube(i).name;}
    for(int i=0;i<kh::cClassicCount;++i){wah+="|";wah+=kh::classicName(i);}
    auto f=def<Filter>("filter","Suodinpankki","Valitse Z-plane, jos haluat käyttää Muoto- ja Y-säätimiä. X ohjaa myös mallikohtaista luonnetta.",
        {pc("model","Malli",names.c_str(),0,"Suodin"),hz("hz","Taajuus",1200),
         unit("res","Resonanssi",.3f),unit("drive","Ajo",.2f),unit("x","X / Luonne"),
         unit("analog","Analogisuus",.25f),pc("z","Muoto",cubes.c_str(),0,"Z-plane"),unit("y","Y",0)},
        [](Filter& x,const float* p,const Ctx&){for(auto* c:{&x.a,&x.b}){
            c->setType(int(p[0]));c->setZPlane(int(p[6]),p[7]);c->set(p[1],p[2],p[3],p[4],p[5]);
        }});
    using Wah=Stereo<kfx::Autowah>;
    auto w=def<Wah>("wah","Autowah","Negatiivinen alue sulkee suodinta iskun aikana. Laji koskee SVF-mallia.",
        {pc("model","Malli",wah.c_str(),0,"Suodin"),pc("mode","Laji","LP|BP|HP",1,"SVF"),
         hz("base","Perustaajuus",300,20,8000),pf("oct","Alue",-6,6,3,"okt","Suunnan vaihto"),
         unit("sens","Herkkyys"),pf("attack","Aluke",.1f,200,6,"ms","Nousu",10),
         pf("release","Palautus",1,2000,180,"ms","Lasku",150),unit("res","Resonanssi"),unit("drive","Ajo",.2f)},
        [](Wah& x,const float* p,const Ctx&){x.set(int(p[0]),int(p[1]),p[2],p[3],p[4],p[5],p[6],p[7],p[8],1);});
    return {f,w,makeLofi(),makeKaaos()};
}
struct Volcano {
    float position()const{return float(t.soundingPosition());}
    kfx::Tulivuori t; int note=-1;
    void prepare(double sr){t.prepare(sr);note=-1;}
    void reset(){t.reset();}
    void noteOn(int n){note=n;t.noteOn(n);}
    void noteOff(int){}
    void process(float& l,float& r){t.process(l,r);}
};
AlgoDef volcano(){
    Params controls={pc("bank","Pankki","Laava|Vokaalit|Kellot|Sointu|Kuilu|Oma",0,"Valitse Oma muokattaville tiloille"),
        unit("macro","Morfaus",.25f),pt("step","Askellus",false,"Lukitse lähimpään tilaan"),
        pf("glide","Liuku",.002f,2,.05f,"s","Vaihtoaika",.08f),
        pc("route","Kytkentä","Rinnan|Sarjassa",0,"Kolmen suotimen reititys"),
        unit("drive","Ajo",.2f),unit("spread","Hajonta",.3f),
        pf("pitch","Vire",-48,48,0,"st","Käsiviritys"),pt("follow","MIDI",false,"Seuraa viimeistä nuottia"),
        pi("count","Tiloja",2,8,8,"Oman pankin pituus")};
    for(int i=0;i<8;i++)for(int k=0;k<3;k++){
        auto id="s"+std::to_string(i)+"f"+std::to_string(k);
        auto n=std::to_string(k+1);
        controls.push_back(hz((id+"hz").c_str(),("Taajuus "+n).c_str(),float((150+55*i)*(1<<k))));
        controls.push_back(unit((id+"res").c_str(),("Reso "+n).c_str(),.55f));
        controls.push_back(pf((id+"mode").c_str(),("Laji "+n).c_str(),0,3,1,"","0 LP, 1 BP, 2 HP, 3 lovi"));
        controls.push_back(pf((id+"gain").c_str(),("Taso "+n).c_str(),0,2,.75f,"x","Suotimen taso"));
    }
    auto d=def<Volcano>("volcano","Tulivuori","Valitse Oma ja muokkaa numeroituja tiloja. Morfaus soittaa pankkia, sivun vaihto vain valitsee muokattavat säätimet.",
        std::move(controls),[](Volcano& x,const float* p,const Ctx&){
            auto& t=x.t;
            if(p[0]<5)t.loadBank(int(p[0]));
            else {
                t.setStates(int(p[9]));
                for(int i=0;i<8;i++){
                    kfx::Tulivuori::Tila state;
                    for(int k=0;k<3;k++){
                        auto v=p+10+i*12+k*4;
                        state.hz[k]=v[0];state.res[k]=v[1];state.mode[k]=v[2];state.gain[k]=v[3];
                    }
                    t.setState(i,state);
                }
            }
            t.setMacro(p[1]);t.setStepMode(p[2]>.5f);t.setGlide(p[3]);t.setRouting(int(p[4]));
            t.setDrive(p[5]);t.setSpread(p[6]);t.setTranspose(p[7]);t.setFollow(p[8]>.5f);t.setMix(1);
            if(x.note>=0)t.noteOn(x.note);
        });
    d.notes=true;
    return d;
}
struct Repeat:Clock {
    kfx::Raerytmi fx;
    void prepare(double rate){Clock::prepare(rate);fx.prepare(rate);}
    void reset(){fx.reset();}
    void process(float& l,float& r,const Transport& t){
        double a=l,b=r;fx.process(a,b,next(t),t.bpm);l=float(a);r=float(b);
    }
};
struct Pattern:Clock {
    float position()const{return float(last);}
    klogic::Machine logic;
    kfx::Askeleet steps;
    kfx::Ketjuverho chain;
    kfx::Kaikuverho echo;
    int mode=0,n=16,last=-1; double interval=.25,sm=1,depth=.9;
    std::array<double,32> levels{};
    void prepare(double rate){Clock::prepare(rate);chain.prepare(rate);echo.prepare(rate);}
    void reset(){chain.reset();echo.reset();last=-1;sm=1;}
    void process(float& l,float& r,const Transport& t){
        double x=std::fmod(next(t)/interval,n);
        int i=std::clamp(int(x),0,n-1);
        if(i!=last){if(i==0||last<0){chain.trigger();echo.trigger();}last=i;}
        double level=mode==0?.5+.5*steps.value(x/n):mode==1?levels[size_t(i)]:mode==2?chain.tick():echo.tick().main;
        sm+=std::min(1.,500/fs)*(1-depth+depth*std::clamp(level,0.,1.)-sm);
        l*=float(sm);r*=float(sm);
    }
};
Defs rhythm(){
    auto repeat=def<Repeat>("repeat","Raerytmi","Tahdin viipaleet toistuvat ja kääntyvät saman siemenen mukaan.",
        {unit("amount","Määrä",.85f),pc("step","Viipale","1/32|1/16|1/8|1/4",1,"Iskun osuus"),
         unit("wild","Villiys"),pi("seed","Siemen",1,999,41,"Arvonta"),pi("len","Jakso",1,128,32,"Viipaleita")},
        [](Repeat& x,const float* p,const Ctx&){x.fx.set(p[0],std::exp2(p[1]-3),p[2],unsigned(p[3]),int(p[4]));});
    Params ps={pc("mode","Lähde","Askeleet|Logiikka|Ketjuverho|Kaikuverho",0,"Tason ohjaus"),
        pi("steps","Pituus",1,32,16,"Askelia"),unit("depth","Syvyys",.8f),unit("glide","Liuku",.1f),
        pi("add","Lisäys",1,255,37,"Logiikan laskuri"),pi("a","Bitti A",0,7,2,"Logiikka"),pi("b","Bitti B",0,7,5,"Logiikka"),
        pc("op","Logiikka","A|AND|OR|XOR|A AND NOT B",3,"Bittien yhdistely"),
        pf("time","Verho",.01f,2,.13f,"s","Verhon kesto",.2f),bipolar("skew","Kaari"),
        pi("rep","Toistot",0,36,6,"Kaikuverho"),unit("fade","Kaikutaso",.8f)};
    for(int i=0;i<32;i++)ps.push_back(styled(unit(("s"+std::to_string(i)).c_str(),std::to_string(i+1).c_str(),i%3?.25f:1.f),PStyle::Fader));
    auto p=def<Pattern>("pattern","Ohjaus","Jako määrää askeleen keston. Oletus on 1/16. Verhot alkavat kierroksen alussa. Liukusäätimet ohjaavat Askeleet-tilaa.",
        std::move(ps),[](Pattern& x,const float* p,const Ctx& c){
            x.mode=int(p[0]);x.n=int(p[1]);x.depth=p[2];x.steps.set(x.n,p[3]);
            x.interval=c.syncSeconds>0?c.syncSeconds*c.bpm/60:.25;
            klogic::Params q;q.add=int(p[4]);q.lane[0].a=klogic::sBit0+int(p[5]);q.lane[0].b=klogic::sBit0+int(p[6]);q.lane[0].op=int(p[7]);
            x.logic.setParams(q);x.logic.reset();
            for(int i=0;i<x.n;i++){x.steps.setStep(i,p[12+i]*2-1);x.levels[i]=x.logic.step().trig&1;}
            x.chain.set(p[8],.25,p[9],0,false);
            x.echo.set(p[8],0,x.interval*60/c.bpm,int(p[10]),p[11],p[9]);
        });
    p.timed=true;
    return {makeGate(),makePump(),repeat,p};
}
struct Cloud:Stereo<kfx::Raepilvi> {
    bool held[128]{};
    void noteOn(int n){held[n]=true;chord();}
    void noteOff(int n){held[n]=false;chord();}
    void chord(){
        int notes[6]{},n=0;
        for(int i=0;i<128&&n<6;i++)if(held[i])notes[n++]=i;
        if(n)setSointu(notes,n);
    }
};
Defs loops(){
    using Stretch=Stereo<kfx::Venytys>;
    auto grain=def<Cloud>("cloud","Raepilvi","Lyhyet, terävät rakeet tuottavat sirpaleita. Sointu käyttää kuutta alinta MIDI-nuottia.",
        {unit("size","Koko"),unit("density","Tiheys"),unit("spray","Hajonta"),unit("env","Verho",.8f),
         pc("mode","Sävel","Ei|Oktaavit|Kvintit|Sointu",1,"Sävelvälit"),unit("rev","Takaperin",.2f),unit("width","Leveys",.8f)},
        [](Cloud& x,const float* p,const Ctx& c){x.set(p[0],p[1],p[2],p[3]);x.setSavel(int(p[4]));x.setKaanteinen(p[5]);x.setLeveys(p[6]);x.setJaada(c.freeze);});
    grain.freeze=true;grain.notes=true;
    return {makeHajoava(),grain,def<Stretch>("stretch","Venytys","Iskun tunnistus palauttaa lukupään. Kokeile 40 ms:n jyvää virveliin.",
        {pf("factor","Venytys",1,16,3,"x","Lukunopeuden käänteisluku",4),pf("grain","Jyvä",5,200,40,"ms","Kaksi päällekkäistä jyvää",40),unit("jitter","Huojunta",.2f)},
        [](Stretch& x,const float* p,const Ctx&){x.set({p[0],p[1],1,p[2]});})};
}
struct Vocoder {
    Kantoaalto carrier;
    kfx::Vokooderi voc;
    int source=1;
    void prepare(double sr){carrier.prepare(sr);voc.prepare(sr);}
    void reset(){voc.reset();}
    void noteOn(int n){carrier.noteOn(n);}
    void noteOff(int n){carrier.noteOff(n);}
    void process(float& l,float& r,const Transport& t){
        float a,b;carrier.tick(a,b);
        if(!source&&t.sidechain){a=t.scL;b=t.scR;}
        double u=0,v=0;voc.process(.5*(l+r),a,b,u,v);l=float(u);r=float(v);
    }
};
struct Encounter {
    kfx::Kohtaaminen fx;
    double threshold=.01;
    void prepare(double sr){fx.prepare(sr);}
    void reset(){fx.reset();}
    void process(float& l,float& r,const Transport& t){
        if(!t.sidechain)return;
        double a=l,b=r;
        double src=.5*(t.scL+t.scR);
        envelope=std::max(std::abs(src),envelope*.9995);
        fx.process(a,b,src,envelope>threshold);l=float(a);r=float(b);
    }
    double envelope=0;
};
Defs spectral(){
    auto voc=def<Vocoder>("channels","Kanavavokooderi","Pääsignaali ohjaa kantoaaltoa. Käytä sivuketjua tai soita sisäistä sahaa MIDI:llä.",
        {pc("src","Kantoaalto","Sivuketju|Saha|Kohina",1,"Ilman sivuketjua käytetään sisäistä lähdettä"),
         pi("bands","Kaistoja",8,24,16,"Suodinpankki"),unit("width","Leveys"),
         pf("a","Aluke",.1f,200,4,"ms","Nousu",10),pf("r","Palautus",1,1000,60,"ms","Lasku",100),
         pf("f","Formantti",-12,12,0,"st","Kaistojen siirto"),unit("s","Sihinä",.3f),unit("noise","Soinniton",.2f),unit("spread","Hajonta")},
        [](Vocoder& x,const float* p,const Ctx& c){
            x.source=int(p[0]);x.carrier.setNoise(x.source==2?1:0);
            x.voc.set(int(p[1]),p[2],p[3],p[4],p[5],p[6],p[7],c.freeze,p[8],1);
        });
    voc.notes=true;voc.freeze=true;
    auto enc=def<Encounter>("meet","Kohtaaminen","Kytke toinen ääni sivuketjuun. Vire asettaa silmukan ja kielten perustaajuuden. Ilman sivuketjua ääni kulkee läpi.",
        {pc("mode","Toiminto","Murina|Puhe|Jää|Väistö|Kielet|Taitto|Kaiku|Murene",0,"Sivuketjun vaikutus"),
         unit("amount","Määrä"),hz("pitch","Vire",220,25,4000),pf("time","Viive",.02f,2,.375f,"s","Kaiun aika",.3f),
         pf("thresh","Kynnys",-80,0,-36,"dB","Sivuketjun avautuminen")},
        [](Encounter& x,const float* p,const Ctx& c){
            constexpr int modes[]={0,1,2,3,5,6,7,8};
            x.fx.set(modes[int(p[0])],p[1]);x.fx.setPitch(p[2]);x.fx.setEcho(c.syncSeconds>0?c.syncSeconds:p[3]);
            x.threshold=std::pow(10.,p[4]/20.);
        });
    enc.timed=true;
    return {voc,makeVokooderi(),enc,makeKuiskaaja(),makeVarjo(),makeElama()};
}
struct Receiver : Rx {
    CarrierEnvelope left,right;
    int tail=0;
    void prepare(double sr){Rx::prepare(sr);left.prepare(sr);right.prepare(sr);tail=0;}
    void reset(){Rx::reset();left.reset();right.reset();tail=0;}
    void process(float& l,float& r,const Transport& t){
        const float dryL=l,dryR=r,gl=left.tick(l),gr=right.tick(r);
        Rx::process(l,r,t);
        // RxSlot crossfades for 30 ms. Follow the input until the old noise
        // source has faded out, but never gate EME's delayed echoes.
        const int type=slot.getType();
        if(type==kfx::rxAgc || type==kfx::rxLink || type==kfx::rxSferics ||
           type==kfx::rxJammer || type==kfx::rxDfs)
            tail=int(std::ceil(.030*fs))+1;
        else if(tail>0) --tail;
        else return;
        l=dryL+gl*(l-dryL);
        r=dryR+gr*(r-dryR);
    }
};
struct Link {
    radio::InterstellarRadio tx[2];
    CarrierEnvelope left,right;
    float error=0;
    void prepare(double rate){for(auto& x:tx)x.prepare(rate);left.prepare(rate);right.prepare(rate);}
    void reset(){for(auto& x:tx)x.reset();left.reset();right.reset();}
    void process(float& l,float& r){
        l=left.tick(l)*tx[0].process(l,1-error,error);
        r=right.tick(r)*tx[1].process(r,1-error,error);
    }
};
struct Tuner {
    kfx::PllTuner pll[2];
    double hz=500,res=.5,mode=.5;
    CarrierEnvelope left,right;
    void prepare(double sr){for(auto& p:pll)p.prepare(sr);left.prepare(sr);right.prepare(sr);}
    void reset(){for(auto& p:pll)p.reset();left.reset();right.reset();}
    void process(float& l,float& r){
        const float gl=left.tick(l),gr=right.tick(r);
        l=float(pll[0].process(l,hz,res,mode));r=float(pll[1].process(r,hz,res,mode));
        if(mode>.5){l*=gl;r*=gr;}
    }
};
Defs radioFX(){
    auto link=def<Link>("tx","Siirtolinja","Kaksi kelloa lähettävät ja purkavat yhden bitin signaalia. Virhe tuo esiin erotuksen.",
        {hz("tx","Lähetin",12000,80,48000),hz("rx","Vastaanotin",11800,80,48000),
         pc("mode","Silmukka","Delta|Adaptiivinen|Suora|Resonoiva",1,"Purkumenetelmä"),unit("step","Askel"),
         unit("tone","Sävy"),unit("noise","Kohina",.01f),bipolar("fb","Palaute"),bipolar("bias","Bias"),
         unit("err","Virhe",0),bipolar("threshold","Virheraja")},
        [](Link& x,const float* p,const Ctx&){
            x.error=p[8];
            for(auto& c:x.tx){c.setCarrierHz(p[0]);c.setDemodHz(p[1]);c.setLoopType(radio::LoopType(int(p[2])));
                c.setStep(p[3]);c.setTone(p[4]);c.setNoise(p[5]);c.setFeedback(p[6]);c.setBias(p[7]);c.setErrorThreshold(p[9]);}
        });
    auto pll=def<Tuner>("tuner","PLL","Vaihelukittu viritin. Lähtö vaihtuu suodatetusta signaalista erotussävelen kautta lukittuun oskillaattoriin.",
        {hz("center","Viritys",700,30,8000),unit("res","Kaappaus"),unit("mode","Lähtö")},
        [](Tuner& x,const float* p,const Ctx&){x.hz=p[0];x.res=p[1];x.mode=p[2];});
    auto rx=def<Receiver>("radio","Vastaanotin","A ja B ohjaavat valittua radiomallia. Esimerkiksi EME käyttää aikaa ja häipymistä, LINK laatua ja katkoksia.",
        {pc("type","Malli","EME|Whistler|SSB|AGC|Link|Sferics|Jammer|DFS",0,"Vastaanottimen efekti"),
         unit("a","A"),unit("b","B"),bipolar("drift","SSB-ryömintä")},
        [](Receiver& x,const float* p,const Ctx&){x.slot.set(1+int(p[0]),1,p[1],p[2]);x.ctx.drift=p[3];});
    return {link,rx,pll,makeModeemi(),makeLogiikka(),makePakkaus(),pedal<kfx::dCrush>()};
}
} // namespace
Product collection(const std::string& target) {
    using namespace kfx;
    if(target=="Vari")return {"Väri",0xffdaa469,false,colour()};
    if(target=="Saro")return {"Särö",0xffe98a4f,false,
        {pedal<dRat>(),pedal<dTs808>(),pedal<dMuff>(),pedal<dDs1>(),pedal<dDistPlus>(),pedal<dFuzzFace>(),
         pedal<dOctavia>(),pedal<dHm2>(),pedal<dKlon>(),pedal<dOverdrive>(),pedal<dFuzz>()}};
    if(target=="Muotoilija")return {"Muotoilija",0xffe5a96e,false,{makeMuotoilija(),pedal<dFold>()}};
    if(target=="Keinu")return {"Keinu",0xff76c5cb,false,modulation()};
    if(target=="Liike")return {"Liike",0xff86d594,false,rhythm()};
    if(target=="Avaruus")return {"Avaruus",0xff83aaff,false,{makeBinauraali(),makeKiertorata()}};
    if(target=="Suodin")return {"Suodin",0xffc19bff,false,filters()};
    if(target=="Tulivuori")return {"Tulivuori",0xfffc8f6e,false,{volcano()}};
    if(target=="Isku")return {"Isku",0xff6ddbb1,false,{makeTrans()}};
    if(target=="Silmukka")return {"Silmukka",0xffd5a467,false,loops()};
    if(target=="Kudos")return {"Kudos",0xffca8ad4,true,spectral()};
    if(target=="Hairio")return {"Häiriö",0xffb7d876,false,radioFX()};
    throw std::invalid_argument(target);
}
}
