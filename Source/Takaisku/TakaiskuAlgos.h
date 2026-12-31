#pragma once
#include "../Common/AlgoCore.h"
#include "Takaisku.h"
#include "Materials.h"

namespace fxp {
class Resonant final : public Algo {
    kfx::Takaisku engine;
    kfx::Takaisku::Params p;
    bool follow=false;
    int last=-1;
    double manual=220;
    void tune() {
        p.hz=follow && last>=0 ? 440.*std::exp2((last-69)/12.) : manual;
        engine.set(p);
    }
public:
    explicit Resonant(int b){p.body=b;}
    void prepare(double fs) override {last=-1;engine.prepare(fs);}
    void reset() override {engine.reset();}
    void noteOn(int n) override {last=n;if(follow)tune();}
    void apply(const float* v,const Ctx& c) override {
        manual=v[0]; follow=v[1]>.5f; p.feed=v[2]; p.dark=v[3]; p.orbit=v[4];
        p.colour=int(v[5]); p.position=int(v[6]); p.drive=v[7]; p.shape=v[8];
        if(p.body!=0)p.material=v[9];
        if(p.body==2||p.body==3)p.speed=c.syncSeconds>0?1./c.syncSeconds:v[10];
        p.freeze=c.freeze; tune();
    }
    void process(float& l,float& r) override {
        double a=l,b=r;engine.process(a,b);l=float(a);r=float(b);
    }
};
inline std::vector<AlgoDef> takaiskuAlgos(){
    std::vector<AlgoDef> defs;
    const char* ids[]={"kieli","lasi","solut","kilpailu","hengitys"};
    const char* names[]={"Kieli","Lasi","Solukko","Elinkaari","Hengitys"};
    const char* desc[]={
        "Viritetty kieli. Kokeile lyhyttä iskua ja sitten negatiivista palautetta.",
        "Dispersion kasvaessa kielen yläsävelet taipuvat lasimaisiksi.",
        "Soluautomaatti avaa 16 resonanssia. Luonne vaihtaa myös solusääntöä.",
        "Pitkään soivat taajuudet väsyvät ja antavat muille tilaa.",
        "Kaksi limittäistä raetta seuraa voimakkainta neljästä taajuuskaistasta."};
    for(int i=0;i<5;++i){
        AlgoDef d;d.id=ids[i];d.name=names[i];d.desc=desc[i];d.freeze=true;d.notes=true;
        d.timed=i==2||i==3;
        d.params={
            pf("hz","Vire",20,4000,220,"Hz","Perustaajuus ilman MIDI-ohjausta",220),
            pt("follow","MIDI",true,"Viimeisin MIDI-nuotti virittää silmukan myös nuotin loputtua"),
            pf("feed","Palaute",-.999f,.999f,.91f,"%","Negatiivinen palaute vaihtaa resonanssien paikkaa"),
            pf("dark","Vaimennus",0,1,.25f,"%","Silmukan ylätaajuuksien vaimennus"),
            pf("orbit","Kierto",-1,1,0,"%","Kanavien välinen kierto. Keskellä tarkin vire."),
            pc("colour","Muunnos","Puhdas|Putki|Valokaari|Aaltojakso|Kuvavirhe|Rengas|Vaihelukko",i==2?2:i==3?1:0,"Kuvavirhe käyttää 64 näytteen lohkoja. Vaihelukon korjaus on rajattu."),
            pc("route","Sijainti","Ennen|Silmukassa|Jälkeen",i==2?0:1,"Muunnoksen paikka suhteessa resonaattoriin"),
            pf("drive","Muunnos %",0,1,.18f,"%","Muunnoksen osuus. Puhdas ohittaa käsittelyn."),
            pf("shape","Luonne",0,1,.4f,"%","Muunnoksen sävy ja Solukon sääntö")};
        if(i)d.params.push_back(pf("body",i==4?"Raekoko":"Materiaali",0,1,.4f,"%","Resonaattorin rakenne tai rakeiden pituus"));
        if(d.timed)d.params.push_back(pf("speed","Nopeus",.1f,40,4,"Hz","Solujen tai väsymisen nopeus. Tahdistus seuraa jakoa.",4));
        d.make=[i]{return std::make_unique<Resonant>(i);};
        d.macroB={{"feed",.97f},{"dark",.13f},{"orbit",.35f},{"drive",.48f},{"colour",float(i+1)},{"shape",.74f}};
        if(i)d.macroB.emplace_back("body",.86f);
        defs.push_back(std::move(d));
    }
    appendMaterials(defs);
    return defs;
}
}
