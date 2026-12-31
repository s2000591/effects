#pragma once
#include "../Common/LambdaAlgo.h"
#include "Resonators.h"
#include "Rakeet.h"
#include "Oudot.h"
namespace fxp {
template<class T> struct Tuned {
    T fx;
    std::array<float,8> v{};
    int note=-1;
    bool configured=false;
    void prepare(double sr){fx.prepare(sr);note=-1;configured=false;}
    void reset(){fx.reset();}
    void noteOn(int n){note=n;if(configured)update();}
    void noteOff(int){}
    void update(){
        const double f=note>=0 && v[1]>.5f ? 440*std::exp2((note-69)/12.) : v[0];
        if constexpr(std::is_same_v<T,kfx::ModalResonator>)
            fx.set(f,v[2],v[3],v[4],v[5],v[6],int(v[7]),1);
        else fx.set(f,v[2],v[3],v[4],v[5],1);
    }
    void process(float& l,float& r){fx.process(l,r);}
};
struct ChordStrings {
    kfx::Sointukielet fx;
    std::array<bool,128> held{};
    void prepare(double sr){held.fill(false);fx.prepare(sr);}
    void reset(){fx.reset();}
    void noteOn(int n){held[n]=true;tune();}
    void noteOff(int n){held[n]=false;tune();}
    void tune(){
        int notes[128],count=0;
        for(int i=0;i<128;i++)if(held[i])notes[count++]=i;
        fx.setSointu(notes,count);
    }
    void process(float& l,float& r){double a=l,b=r;fx.process(a,b);l=float(a);r=float(b);}
};
inline void appendMaterials(std::vector<AlgoDef>& defs){
    using M=Tuned<kfx::ModalResonator>;
    using K=Tuned<kfx::StringResonator>;
    auto hz=pf("hz","Vire",25,4000,220,"Hz","Perustaajuus",220);
    auto follow=pt("follow","MIDI",true,"Viimeinen nuotti");
    auto decay=pf("time","Soimis",.05f,15,2,"s","Soimisaika",1);
    auto damp=pf("damp","Vaimennus",0,1,.4f,"%","Vaimentaa ylätaajuuksia");
    AlgoDef m;m.id="modal";m.name="Moodiresonaattori";m.notes=true;
    m.desc="Materiaali liukuu kielen, puun, kellon ja lasin välillä.";
    m.params={hz,follow,pf("mat","Materiaali",0,3,1,"","Kieli, puu, kello, lasi"),decay,damp,
        pf("bright","Kirkkaus",-1,1,0,"%","Painotus"),pf("stretch","Venytys",-1,1,0,"%","Moodien välit"),
        pi("modes","Moodeja",1,32,20,"Moodien enimmäismäärä")};
    m.make=maker<M>([](M& x,double fs){x.prepare(fs);},[](M& x,const float* p,const Ctx&){std::copy_n(p,8,x.v.begin());x.configured=true;x.update();});
    m.macroB={{"mat",2.5f},{"time",6},{"bright",.5f},{"modes",32}};defs.push_back(m);
    AlgoDef k;k.id="pair";k.name="Kielipari";k.notes=true;k.desc="Kaksi kieltä. Ruoste säröttää takaisinkytkentää.";
    k.params={hz,follow,decay,damp,pf("detune","Ero",0,50,6,"c","Sävelero"),pf("rust","Ruoste",0,1,.1f,"%","Epälineaarisuus")};
    k.make=maker<K>([](K& x,double fs){x.prepare(fs);},[](K& x,const float* p,const Ctx&){std::copy_n(p,6,x.v.begin());x.configured=true;x.update();});
    k.macroB={{"rust",.65f},{"detune",23},{"time",4}};defs.push_back(k);
    AlgoDef s;s.id="strings";s.name="Sointukielet";s.notes=true;s.desc="Neljä sävelparia. Viimeinen MIDI-sointu jää soimaan.";
    s.params={decay,pf("tone","Sävy",0,1,.5f,"%","Kirkkaus"),pf("spread","Hajonta",0,1,.1f,"%","Viritysero"),pf("wobble","Huojunta",0,1,.25f,"%","Huojunta")};
    s.make=maker<ChordStrings>([](auto& x,double fs){x.prepare(fs);},[](auto& x,const float* p,const Ctx&){x.fx.set(p[0],p[1],p[2],p[3]);});
    s.macroB={{"time",7},{"spread",.7f},{"wobble",.68f}};defs.push_back(s);
    AlgoDef d; d.id = "pakkovire"; d.name = "Pakkovire";
        d.desc = "Resonaattoripankki seuraa soitettua melodiaa (MIDI plugin-raidalle): rummut, puhe tai kohina laulavat sävelmän. "
                 "Ilman MIDIä soi drooni.";
        d.notes = true;
        d.params = {
            pf ("q", "Kapeus", 0, 1, 0.6f, "%", "Resonaattorien kapeus: pieni = sävy aavistuksena, iso = laulaa puhtaasti"),
            pi ("harm", "Yläsävelet", 1, 12, 8, "Resonaattoreita per sävel"),
            pf ("bright", "Kirkkaus", -1, 1, 0, "", "Yläsävelten painotus"),
            pf ("glide", "Liuku", 0, 1, 0.05f, "s", "Mono-tilan liuku sävelestä toiseen", 0.15f),
            pf ("rel", "Release", 0.02f, 4, 0.4f, "s", "Kuinka kauan sävel soi päästämisen jälkeen", 0.5f),
            pf ("mix", "Sekoitus", 0, 1, 1, "%", "Resonaattorien osuus"),
            pt ("mono", "Mono", false, "Yksi sävel kerrallaan, legato liukuu"),
            pc ("drone", "Drooni", "Ei|C|C#|D|D#|E|F|F#|G|G#|A|A#|H", 1, "Soi, kun MIDI-säveliä ei pidetä"),
            pi ("oct", "Oktaavi", 1, 6, 2, "Droonin oktaavi"),
        };
        d.make = maker<kfx::Pakkovire> ([] (kfx::Pakkovire& a, double fs) { a.prepare (fs); },
            [] (kfx::Pakkovire& a, const float* p, const Ctx&) {
                a.set (p[0], (int) p[1], p[2], p[3], p[4], p[5], p[6] > 0.5f);
                const int dn = (int) p[7];
                a.setDrone (dn == 0 ? -1 : 12 * ((int) p[8] + 1) + dn - 1); });
        d.macroB={{"q",.85f},{"harm",12},{"bright",.4f}};defs.push_back(d);
}
}
