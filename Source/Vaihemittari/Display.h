#pragma once
#include "History.h"
#include <cstdio>
#include <string>
namespace vaihe {
inline std::string number(double v,int places=0,bool plus=false){
    char buf[64]; std::snprintf(buf,sizeof buf,plus?"%+.*f":"%.*f",places,v); return buf;
}
constexpr unsigned teal=0x65e3cf,red=0xff786c,blue=0x82b4ff,yellow=0xffc16e,white=0xeef4fa,
                  faint=0x9caec3,panel=0x151f2c,dim=0x253448,dark=0x0b121d;
inline unsigned heat(const Metric& m) {
    if(!m.valid())return 0x1b2838;
    unsigned colour=m.value()<0?red:teal;
    float w=std::sqrt(std::abs(m.value()));
    unsigned result=0;
    for(int i:{0,8,16})result|=(unsigned)((1-w)*((dim>>i)&255)+w*((colour>>i)&255))<<i;
    return result;
}
struct Display {
    Analysis a;
    Suggestion proposal;
    double selected=-1e30;
    int index=-1;
    bool paused=false,difference=false;
    void choose(double bar){
        selected=bar;
        locate();
    }
    void locate(){
        index=(int)a.hits.size()-1;
        if(selected<a.start || selected>a.end || index<0){selected=-1e30;return;}
        double best=1e9;
        for(int i=0;i<(int)a.hits.size();++i){
            auto diff=std::abs(a.samples[a.hits[i].at].bar-selected);
            if(diff<best){best=diff;index=i;}
        }
    }
    template<class Canvas>
    void draw(Canvas& g,Settings s,bool listening,bool connected,double bpm,bool hostClock)const {
        using std::string;
        auto tx=[&](int x,int y,int width,string t,unsigned c=faint,int sz=14){ g.text(x,y,width,t,c,sz); };
        auto rect=[&](float x,float y,float w,float h,unsigned c){g.box(x,y,w,h,c);};
        auto line=[&](float x,float y,float x2,float y2,unsigned c,float w=1){g.line(x,y,x2,y2,c,w);};
        rect(0,0,1120,788,dark);
        for(int j=0;j<7;++j)rect(22+5*j,29-(j%4+1)*3,3,(j%4+1)*6,j<4?teal:blue);
        tx(69,28,235,"VAIHEMITTARI",white,23);
        tx(298,29,176,connected?"KICK   /   SIVUKETJU":"KICK   /   EI SIGNAALIA",connected?teal:yellow,13);
        tx(481,29,202,number(bpm,1)+" BPM  ·  "+(hostClock?"DAW":"VAPAA"),faint,13);
        rect(16,58,1088,306,panel);
        tx(32,81,390,"01   /   YHTEISVAIKUTUS    ·    "+number(a.bars)+" TAHTIA",white,15);
        tx(617,81,145,"Vaimenee",red,13);
        for(int i=-20;i<=20;++i){Metric m{1,1,i*.1};rect(710+(i+20)*4,77,4,8,heat(m));}
        tx(885,81,110,"Vahvistuu",teal,13);
        tx(978,81,115,"Harmaa = ei dataa",faint,12);
        const int x0=116,width=966;
        auto xAt=[&](double bar){return (float)(x0+width*(bar-a.start)/a.bars);};
        for(int i=0;i<a.bars;++i){
            float x=xAt(a.start+i);
            tx((int)x+4,107,58,number(a.start+i+1),faint,13);
        }
        tx(32,107,80,"TAHTI",faint,11);
        tx(32,135,80,"A   Suora",s.useB?faint:white,14);
        tx(32,162,80,"B   Koe",s.useB?white:faint,14);
        tx(32,191,80,"B   /   Hz",blue,12);
        for(int j=0;j<bands;++j)tx(39,214+21*j,68,number(centres[j])+" Hz",faint,13);
        float dx=(float)width/(a.bars*Analysis::cols);
        for(size_t i=0;i<a.cells.size();++i){
            auto& c=a.cells[i];float x=x0+i*dx;
            rect(x,124,dx+.1f,22,heat(c.a));rect(x,151,dx+.1f,22,heat(c.b));
            for(int j=0;j<bands;++j)rect(x,205+j*21,dx+.1f,19,heat(c.band[j]));
        }
        for(int i=0;i<=a.bars;++i){
            float x=xAt(a.start+i);line(x,119,x,331,dark,2);
        }
        int valid=0,positive=0;
        for(int i=0;i<(int)a.hits.size();++i){
            auto& h=a.hits[i];float x=xAt(a.samples[h.at].bar);
            line(x,181,x,197,i==index?white:blue,2);
            if(h.b.valid()){++valid;if(h.b.value()>0)++positive;}
        }
        if(index>=0){
            float x=xAt(a.samples[a.hits[index].at].bar);
            line(x,117,x,333,white,1.4f);
        }
        if(!a.samples.empty()){
            float x=xAt(a.samples.back().bar);
            line(x,106,x,332,yellow,1.5f);
        }
        tx(32,347,615,"Siniset merkit ovat iskuja. Valitse isku napsauttamalla karttaa.",faint,13);
        tx(710,347,375,valid?"B vahvistaa   "+number(positive)+" / "+number(valid)+"   vertailukelpoista iskua":"Odotetaan bassoa ja bassorumpua",valid?teal:yellow,14);
        rect(16,374,694,214,panel);rect(720,374,384,214,panel);
        tx(32,396,270,"02   /   ISKU  "+(index<0?string("—"):number(index+1)+" / "+number(a.hits.size())),white,15);
        tx(307,396,108,"Kick",blue);tx(408,396,95,"Basso B",yellow);tx(528,396,162,"Summa B",teal);
        if(index>=0){
            auto& hit=a.hits[index];
            const int pre=(int)(.02*a.rate),n=(int)(.16*a.rate);
            const int begin=hit.at-pre;
            float peak=.0001f;
            for(int j=std::max(0,begin);j<std::min(a.size(),begin+n);++j)
                peak=std::max({peak,std::abs(a.kick[j]),std::abs(a.test[j]),std::abs(a.kick[j]+a.test[j])});
            for(int i=0;i<8;i++){
                line(42+i*81,417,42+i*81,548,dim);
                tx(42+i*81,566,74,number(20*i-20)+" ms",faint,11);
            }
            line(42,482,690,482,dim);
            for(int layer=0;layer<3;layer++){
                float prev=0;
                for(int i=0;i<n;++i){
                    int j=begin+i;if(j<0||j>=a.size())continue;
                    float v=layer==0?a.kick[j]:layer==1?a.test[j]:a.test[j]+a.kick[j];
                    float y=482-61*v/peak;
                    if(i && j>0)line(42+648.f*(i-1)/n,prev,42+648.f*i/n,y,layer==0?blue:layer==1?yellow:teal,layer==2?2:1.25f);
                    prev=y;
                }
            }
        }else{
            tx(39,467,636,"Aseta mittari bassoraidalle ja ohjaa kick sivuketjuun.",white,17);
            tx(39,497,620,"Käynnistä toisto. Valitse sitten kartalta isku lähikuvaan.",faint,15);
        }
        tx(738,396,350,"03   /   YHTEINEN AJOITUS",white,15);
        auto val=[](Metric v){return v.valid()?number(v.value(),2,true):std::string("—");};
        tx(738,428,340,index<0?"Ei valittua iskua":"Isku     A  "+val(a.hits[index].a)+"      B  "+val(a.hits[index].b),faint,15);
        if(proposal.count>=3){
            tx(738,463,348,number(proposal.ms,2,true)+" ms   /   "+(proposal.invert?"Käännä":"Normaali"),teal,22);
            tx(738,493,348,number(proposal.count)+" iskua    ·    "+number(proposal.base,2,true)+"  →  "+number(proposal.score,2,true),white,14);
            tx(738,516,351,proposal.score<.25?"Heikko yhteys. Kokeile korvalla.":"Vertailu suoraan bassoon, kierto pois.",faint,13);
        }else tx(738,479,354,"Tarvitaan kolme yhteistä iskua.",faint,16);
        rect(16,598,1088,170,panel);
        tx(32,620,170,"KUUNTELU",white,14);
        tx(219,620,240,"BASSO   /   AIKA",yellow,14);
        tx(518,620,240,"VAIHE   /   −90°",blue,14);
        tx(819,620,270,"REITITYS",white,14);
        tx(219,710,253,"−12 ms     Aiemmin     Myöhemmin     +12",faint,12);
        tx(518,710,253,"Kierto riippuu taajuudesta.",faint,13);
        tx(32,746,761,difference?"EROTUS    B − A   /   Vain basson muutos, ilman kickiä ja tasontasausta.":paused?"Kuva pysäytetty. Säädöt kuuluvat edelleen.":"A = alkuperäinen   /   B = kokeilu     ·     Kartta laskee B:n myös menneille iskuille.",faint,14);
        tx(819,746,280,difference?"B − A    /    −6 dB":listening?"Summa −6 dB   ·   Mykistä suora kick":"Vain basso ulos",difference||listening?yellow:teal,14);
    }
};
}
