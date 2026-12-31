#pragma once
#include "ui/EffectView.h"
#include <future>
#include "Resonators.h"
#include "Modulators.h"
namespace fxp {
struct Inspector final : kfx::EffectView, private juce::Timer {
    FxProcessor& proc;
    juce::ComboBox* page;
    int index=-1, grab=-1;
    S name;
    std::string id;
    std::vector<float> v,live,previous;
    std::vector<juce::RangedAudioParameter*> params, touched;
    bool alternate=false;
    std::array<float,360> filterCurve{};
    std::array<float,12> harmonics{};
    using Bank=kfx::Tulivuori;
    Bank bank;
    using Line=std::array<float,360>;
    std::array<Line,8> lines{};
    std::array<std::vector<P>,4> trails;
    juce::TextButton mode,copy,flip,blend,dice;
    explicit Inspector(FxProcessor& p,juce::ComboBox* combo=nullptr)
      :EffectView(C(p.getInfo().accent)),proc(p),page(combo),name(p.getInfo().name){
        for(auto* b:{&mode,&copy,&flip,&blend,&dice})addChildComponent(b);
        mode.onClick=[this]{alternate=!alternate;for(auto& path:trails)path.clear();buttons();repaint();};
        copy.onClick=[this]{action(0);};flip.onClick=[this]{action(1);};
        blend.onClick=[this]{action(2);};dice.onClick=[this]{action(3);};
        live.reserve(110);
    }
    ~Inspector()override{
        stopTimer();finish();proc.trace.enabled=false;
#ifndef STUDIO_VIEW
        if(cancel)cancel->store(true);
#endif
    }
    bool orbit()const{return id=="kiertorata";}
    bool space()const{return orbit()||id=="binauraali";}
    bool volcano()const{return id=="volcano";}
    bool pattern()const{return id=="gate"||id=="pattern";}
    int displayHeight() const {
        int result = 134;
        for (const auto& d : proc.getInfo().defs) {
            if (d.id == "volcano" || d.id == "kiertorata" || d.id == "binauraali") return 228;
            if (d.id != "gate" && d.id != "pattern") result = 168;
        }
        return result;
    }
    void select(int a){
        finish(); index=a;
#ifndef STUDIO_VIEW
        if(cancel)cancel->store(true);
        pending=-1;ready=false;
#endif
        const auto& d=proc.getInfo().defs[a];id=d.id;
        params.clear();previous.clear();live.clear();v.clear();alternate=false;
        for(auto& par:d.params)params.push_back(proc.apvts.getParameter(algoParamId(d,par)));
        for(auto& path:trails)path.clear();
        samples={};peaks={};peak={};partial=0;
        buttons();proc.trace.enabled=true;startTimerHz(24);timerCallback();
    }
    void buttons(){
        bool shape=id=="muotoilija";
        mode.setVisible(shape||name=="Isku"||name==S::fromUTF8("Särö")||space());
        mode.setButtonText(shape?(alternate?"B":"A"):space()?(alternate?"3D":"2D"):(alternate?"1x":"4x"));
        mode.setBounds(12,5,50,24);
        int x=12;
        for(auto* b:{&copy,&flip,&blend,&dice}){
            b->setVisible(volcano());b->setBounds(x,5,81,24);x+=84;
        }
        copy.setButtonText(v.empty()||v[0]<5?"Omaksi":"Kopioi >");
        flip.setButtonText("Peilaa");blend.setButtonText(S::fromUTF8("Väliin"));dice.setButtonText("Arvo");
    }
    int selected()const{return page?std::clamp(page->getSelectedId()-1,0,7):0;}
    void put(int i,float value){
#ifdef STUDIO_VIEW
        if(touched.empty())proc.history.beginNewTransaction();
#endif
        auto* p=params.at(i);
        if(std::find(touched.begin(),touched.end(),p)==touched.end()){
            p->beginChangeGesture();touched.push_back(p);
        }
        p->setValueNotifyingHost(p->convertTo0to1(value));
    }
    void finish(){for(auto* p:touched)p->endChangeGesture();touched.clear();grab=-1;}
    void action(int op){
        int n=bank.numStates(),s=selected();
        if(v[0]<5){
            put(9,float(n));
            for(int i=0;i<n;++i)for(int j=0;j<3;++j){
                auto t=bank.state(i);int k=10+i*12+j*4;
                put(k,float(t.hz[j]));put(k+1,float(t.res[j]));put(k+2,float(t.mode[j]));put(k+3,float(t.gain[j]));
            }
            put(0,5);
        }else if(op==1){
            for(int i=0;i<n;++i)for(int j=0;j<12;++j)put(10+i*12+j,v[10+(n-i-1)*12+j]);
        }else if(s<n){
            for(int j=0;j<12;++j){
                int k=10+s*12+j;
                if(op==0)put(10+((s+1)%n)*12+j,v[k]);
                if(op==2&&s>0&&s<n-1)put(k,j%4==0?std::sqrt(v[k-12]*v[k+12]):.5f*(v[k-12]+v[k+12]));
                if(op==3&&j%4<2)put(k,params[k]->convertFrom0to1(juce::Random::getSystemRandom().nextFloat()));
            }
        }
        finish();timerCallback();
    }
    void response(){
        if(v[0]<5)bank.loadBank(int(v[0]));
        else{
            bank.setStates(int(v[9]));
            for(int i=0;i<8;i++){
                Bank::Tila t;
                for(int j=0;j<3;++j){
                    auto* p=v.data()+10+i*12+j*4;
                    t.hz[j]=p[0];t.res[j]=p[1];t.mode[j]=p[2];t.gain[j]=p[3];
                }
                bank.setState(i,t);
            }
        }
        int n=bank.numStates();buttons();
        copy.setEnabled(v[0]<5||selected()<n);
        flip.setEnabled(v[0]>=5);blend.setEnabled(v[0]>=5&&selected()>0&&selected()<n-1);
        dice.setEnabled(v[0]>=5&&selected()<n);
        auto model=bank;model.prepare(rate);model.setRouting(int(v[4]));model.setDrive(v[5]);
        model.setSpread(v[6]);model.setTranspose(v[7]);model.setMix(1);
        for(int i=0;i<n;++i){
            model.setMacro(double(i)/(n-1));model.reset();
            std::array<std::complex<float>,N> b;
            for(int j=0;j<N;++j){float l=j?0:.1f,r=l;model.process(l,r);b[j]=l;}
            fft.run(b.data(),false);
            for(int j=0;j<360;++j){
                float bin=std::min(float(N/2-1),hz(j/359.f)*N/rate);
                auto k=int(bin);float mix=bin-k;
                lines[i][j]=(db(10*((1-mix)*std::abs(b[k])+mix*std::abs(b[k+1])))+48)/72;
            }
        }
    }
#ifndef STUDIO_VIEW
    using Echo=std::array<Line,5>;
    Echo echo{};
    std::shared_ptr<std::atomic<bool>> cancel;
    std::future<Echo> job;
    std::vector<float> requested;
    int pending=-1;
    bool ready=false;
    void updateEcho(){
        if(job.valid()){
            if(job.wait_for(std::chrono::milliseconds(0))!=std::future_status::ready)return;
            echo=job.get();ready=pending==index;
        }
        Ctx ctx;ctx.bpm=std::round(proc.displayBpm.load()*10)/10;
        auto raw=[this](const char* key){return proc.apvts.getRawParameterValue(key)->load();};
        if(raw("sync")>.5f)ctx.syncSeconds=60/ctx.bpm*divisions()[int(raw("div"))].second;
        auto key=v;key.insert(key.end(),{float(ctx.bpm),float(ctx.syncSeconds),rate});
        if(pending==index&&key==requested)return;
        ready=false;requested=key;pending=index;
        cancel=std::make_shared<std::atomic<bool>>(false);
        job=std::async(std::launch::async,[stop=cancel,make=proc.getInfo().defs[index].make,p=v,sr=rate,ctx]{
            Echo result{};auto fx=make();fx->prepare(sr);fx->reset();fx->apply(p.data(),ctx);
            float lo=0,mid=0,lpf=1-std::exp(-1256.f/sr),hpf=1-std::exp(-18850.f/sr);
            int length=int(4*sr);
            for(int i=0;i<length;++i){
                if((i&255)==0&&stop->load(std::memory_order_relaxed))break;
                float l=i?0:.5f,r=l;fx->process(l,r);
                if(!std::isfinite(l)||!std::isfinite(r))break;
                float x=.5f*(l+r);lo+=lpf*(x-lo);mid+=hpf*(x-mid);
                int k=int(360.0*i/length),j=0;
                for(float s:{l,r,lo,mid-lo,x-mid}){
                    auto& a=result[j++][k];a=std::max(a,std::abs(s));
                }
            }
            return result;
        });
    }
#endif
#ifdef STUDIO_VIEW
    // Isolated input probes. Their samples never enter the host or the live processor.
    void probe(){
        auto model=proc.getInfo().defs[index].make();
        model->prepare(rate);model->reset();model->apply(v.data(),Ctx{});
        constexpr int bin=37;
        std::array<std::complex<float>,N> b;
        bool filter=id=="filter";
        for(int i=filter?0:-N;i<N;++i){
            float l=filter?(i==0?.02f:0.f):.5f*std::sin(6.283185307f*bin*i/N),r=l;
            model->process(l,r);
            if(i>=0)b[i]=l;
        }
        fft.run(b.data(),false);
        if(filter){
            for(int i=0;i<360;++i){
                float p=hz(i/359.f)*N/rate;
                if(p>=N/2){filterCurve[i]=0;continue;}
                int k=int(p);
                float y=std::abs(b[k])*(1-(p-k))+std::abs(b[k+1])*(p-k);
                filterCurve[i]=(db(y/.02f)+72)/96;
            }
        }else for(int i=0;i<12;++i)
            harmonics[i]=unit((db(std::abs(b[bin*(i+1)])*2/N)+96)/96);
    }
#endif
    void radio(G& g){
        panel(g,"VIRITYS",S::fromUTF8("Vedä vastaanotinta    /    Vaihto + vedä lähetintä"));
        R eye=box.removeFromLeft(155);auto p=eye.getCentre();
        float delta=v[1]-v[0],opening=unit(std::abs(delta)/std::max(v[0]*.1f,1.f));
        g.setColour(C(0xff102822));g.fillEllipse(p.x-49,p.y-49,98,98);
        juce::Path fan;
        fan.addPieSegment(p.x-45,p.y-45,90,90,.01f+opening*2.7f,6.27f-opening*2.7f,.28f);
        g.setGradientFill(juce::ColourGradient(C(0xff13523d),p.x,p.y,C(0xff83ffd0),p.x+46,p.y,true));
        g.fillPath(fan);
        auto x=[&](float f){return box.getX()+box.getWidth()*std::log(f/80)/std::log(600.f);};
        for(int i=1;i<60;++i){
            float xx=box.getX()+i*box.getWidth()/60;
            g.setColour(grey);g.drawLine(xx,box.getCentreY()-4,xx,box.getCentreY()+(i%5?2:10));
        }
        for(int i=0;i<2;++i){
            C c=i?aqua:gold;
            float y=i?box.getCentreY()+23:box.getY();
            label(g,(i?S("RX   "):S("TX   "))+S(juce::roundToInt(v[i]))+" Hz",box.getX(),y,c);
            g.setColour(c);g.drawLine(x(v[i]),box.getCentreY(),x(v[i]),y+10,1.8f);
            dot(g,{x(v[i]),y+10},c);
        }
        label(g,"RX - TX    "+S(juce::roundToInt(delta))+" Hz",box.getRight()-187,box.getBottom()+1,white,190);
    }
    void timerCallback()override{
        read(proc.trace,proc.getSampleRate());
        v.resize(params.size());
        for(int i=0;i<int(v.size());++i){
#ifdef STUDIO_VIEW
            v[i]=params[i]->convertFrom0to1(params[i]->getValue());
#else
            v[i]=proc.effectiveValue(index,i);
#endif
        }
#ifdef STUDIO_VIEW
        if((space()||volcano()||pattern()||id=="hajoava"||id=="muotoilija")&&proc.currentAlgo()==index)proc.algoVisual(live);
        if(id=="filter"||id=="studio"||id=="air"){
            auto key=v;key.push_back(rate);
            if(previous!=key){probe();previous=key;}
        }
        if(volcano()){
            auto key=v;key[1]=0;key.push_back(rate);
            if(key!=previous){response();previous=key;}
        }
#else
        if(name=="Viive"||name=="Kaiku"){
            try{updateEcho();}
            catch(const std::exception&){ready=false;pending=-1;stopTimer();}
        }
#endif
        repaint();
    }
    void planet(G& g){
        panel(g,orbit()?"            KIERTORATA":"            BINAURAALI",
            orbit()?S::fromUTF8("Vedä   /   säde ja radan soikeus"):S::fromUTF8("Vedä   /   suunta ja etäisyys      Vaihto + vedä   /   korkeus"));
        P centre=box.getCentre();float pi=3.14159265f;
        int n=orbit()?int(v[0]):1;
        float limit=orbit()?v[2]*(1+v[3]):20;
        auto project=[&](float x,float y,float z){
            float w=alternate?85.f:195.f,h=alternate?80.f:57.f;
            return centre+P(x*w/limit,-(h*y+(alternate?0:52)*z)/limit);
        };
        for(int i=1;i<=4;i++){
            g.setColour(grey.withAlpha(.17f));auto s=project(limit*i/4,limit*i/4,0)-centre;
            g.drawEllipse(centre.x-s.x,centre.y+s.y,2*s.x,-2*s.y,1);
        }
        dot(g,centre,white,5);
        label(g,"L",centre.x-221,centre.y-10,grey);label(g,"R",centre.x+215,centre.y-10,grey);
        label(g,"ETU",centre.x-12,29,grey,45,11);
        label(g,orbit()?"KIERROSAIKA":"SUUNTA",30,61,grey);
        label(g,orbit()?S(v[1],2)+" s":S(juce::roundToInt(v[0]))+S::fromUTF8("°"),30,90,white,170,24);
        label(g,orbit()?"Kallistus  "+S(juce::roundToInt(v[4]))+S::fromUTF8("°"):"Korkeus  "+S(juce::roundToInt(v[1]))+S::fromUTF8("°"),30,125,accent);
        label(g,orbit()?"Doppler  "+S(v[5],2)+"x":S::fromUTF8("Etäisyys  ")+S(v[2],1)+" m",30,149,grey);
        for(int i=0;i<n;++i){
            C c=std::array<C,4>{aqua,gold,accent,C(0xffeb93d3)}[i];
            float x,y,z;
            if(orbit()){
                float theta=2*pi*v[6]*i/n,a=v[4]*pi/180;
                juce::Path path;
                for(int j=0;j<=160;++j){
                    float t=2*pi*j/160,u=v[2]*(std::cos(t)-v[3]),w=v[2]*std::sqrt(1-v[3]*v[3])*std::sin(t);
                    float b=u*std::sin(theta)+w*std::cos(theta);
                    P pt=project(u*std::cos(theta)-w*std::sin(theta),b*std::cos(a),b*std::sin(a));
                    if(j)path.lineTo(pt);else path.startNewSubPath(pt);
                }
                g.setColour(c.withAlpha(.46f));g.strokePath(path,juce::PathStrokeType(1.35f));
                if(live.size()!=12)continue;
                x=live[3*i];y=live[3*i+1];z=live[3*i+2];
            }else{
                auto& p=live.size()==3&&live[2]>0?live:v;
                float az=p[0]*pi/180,el=p[1]*pi/180;
                x=p[2]*std::sin(az);y=p[2]*std::cos(az);z=p[2]*std::sin(el);
                g.setColour(c.withAlpha(.5f));g.drawLine({centre,project(x,y,z)},1.4f);
            }
            auto point=project(x,y,z);
            auto& tail=trails[i];
            if(tail.empty()||tail.back()!=point)tail.push_back(point);
            if(tail.size()>45)tail.erase(tail.begin());
            for(int j=1;j<int(tail.size());++j){
                g.setColour(c.withAlpha(.8f*j/tail.size()));g.drawLine({tail[j-1],tail[j]},2.5f);
            }
            float d=std::sqrt(x*x+y*y+(orbit()?z*z:0));
            dot(g,point,c,8-4*unit(d/limit));
            dot(g,{747.f,68.f+32*i},c,3);
            label(g,S(i+1)+"       "+S(d,2)+" m",764,58+32*i,c);
        }
    }
    void mountain(G& g){
        int n=bank.numStates();float m=v[1]*(n-1);if(v[2]>.5f)m=std::round(m);
        if(live.size()==1)m=live[0]*(n-1);
        panel(g,"",v[0]<5?"Tehdaspankki    /    Omaksi kopioi kaikki tilat omaan pankkiin":S::fromUTF8("Vedä pisteitä   /   taajuus ja resonanssi     •     Vedä alareunasta   /   morfaus"));
        box=box.withTrimmedLeft(33).withTrimmedBottom(16);scale(g);
        for(int i=n-1;i>=0;--i){
            float h=(box.getHeight()-60)/(n-1);
            R r=box.withHeight(60).translated(0,h*(n-1-i));
            C c=accent.interpolatedWith(aqua,float(i)/(n-1));
            float weight=unit(1-std::abs(i-m));
            label(g,S(i+1),17,r.getCentreY()-9,weight>0?white:c,24);
            curve(g,r,c.withAlpha(.38f+.62f*weight),360,[&](int j){return lines[i][j];},1.2f+1.6f*weight);
        }
        if(v[0]>=5&&selected()<n)for(int j=0;j<3;++j){
            int k=10+12*selected()+4*j;
            dot(g,{box.getX()+norm(v[k])*box.getWidth(),box.getBottom()-v[k+1]*box.getHeight()},white,4);
        }
        g.setColour(grey);g.drawLine(box.getX(),getHeight()-9,box.getRight(),getHeight()-9);
        dot(g,{box.getX()+m/(n-1)*box.getWidth(),float(getHeight()-9)},gold,4);
    }
    void paint(G& g)override{
        if(index<0)return;
        if(id=="tx")return radio(g);
        if(space())return planet(g);
        if(volcano())return mountain(g);
        if(pattern()){
            bool gate=id=="gate";int n=int(v[gate?2:1]);
            panel(g,gate&&v[0]<11?"PORTTIKUVIO":"OMA KUVIO",gate?"Maalaa askeleet   /   aktivoi Oma-kuvion":S::fromUTF8("Piirrä tasot   /   aktivoi Askeleet-tilan"));
            for(int i=0;i<n;i++){
                float level=gate&&v[0]<11?float((kfx::Trancegate::patternMask(int(v[0]))>>i)&1):v[(gate?9:12)+i],w=box.getWidth()/n,x=box.getX()+i*w;
                g.setColour(white.withAlpha(i%4?.04f:.11f));g.fillRect(x,box.getY(),w-3,box.getHeight());
                bool active=live.size()==1&&int(live[0])==i;
                if(active){g.setColour(gold);g.fillRect(x,box.getY()-4,w-3,3.f);}
                g.setColour(active?gold:accent);g.fillRect(x,box.getBottom()-level*box.getHeight(),w-3,level*box.getHeight());
                label(g,S(i+1),x+3,box.getBottom()+2,grey,24,12);
            }
            return;
        }
        if(id=="muotoilija"){
            panel(g,S::fromUTF8("            SIIRTOKÄYRÄ"),S::fromUTF8("Vedä pisteistä   /   valitse A tai B vasemmalta     •     valkoinen = soiva käyrä"));
            for(int i=0;i<2;++i){
                C c=i?aqua:gold;
                curve(g,box,c.withAlpha(.6f),9,[&](int j){return .5f+.5f*v[6+i*9+j];});
                if(i==int(alternate))for(int j=0;j<9;++j)
                    dot(g,{box.getX()+box.getWidth()*j/8,box.getCentreY()-.5f*box.getHeight()*v[6+9*i+j]},c);
            }
            if(live.size()==101)curve(g,box,white,101,[&](int j){return .5f+.5f*live[j];},2);
            return;
        }
#ifndef STUDIO_VIEW
        if(name=="Viive"||name=="Kaiku"){
            bool delay=name=="Viive";
            panel(g,S::fromUTF8("MÄRKÄ IMPULSSIVASTE   /   4 s"),!isTimerRunning()?"Laskenta ei onnistunut":!ready?S::fromUTF8("Lasketaan…"):delay?S::fromUTF8("Vasen ylhäällä   /   oikea alhaalla     •     ennen miksausta"):S::fromUTF8("Alle 200 Hz   /   200 Hz – 3 kHz   /   yli 3 kHz      •     ennen miksausta"));
            if(ready)for(int j=delay?0:2;j<(delay?2:5);++j){
                C c=j==0||j==2?gold:j==3?aqua:accent;
                if(delay)for(int i=0;i<360;++i){
                    float x=box.getX()+i*box.getWidth()/360;
                    g.setColour(c);g.drawLine(x,box.getCentreY(),x,box.getCentreY()+(j?1:-1)*.5f*box.getHeight()*unit((db(echo[j][i])+90)/90),2);
                }else curve(g,box,c,360,[&](int i){return (db(echo[j][i])+90)/90;});
            }
            for(int i=0;i<=8;++i)label(g,S(.5*i,1)+" s",box.getX()+i*box.getWidth()/8-13,box.getBottom()+2,grey,36,12);
            return;
        }
#endif
        if(name=="Keinu"){
            panel(g,S::fromUTF8("L / R   •   20 ms"),S::fromUTF8("Vasen ja oikea kanava  /  viimeiset 20 ms     •     stereokuva"));
            stereo(g,box.removeFromRight(165));
            int n=std::clamp(int(rate*.02f),2,N);
            for(int k=0;k<2;k++)curve(g,box,k?gold:aqua,n,[&](int i){
                auto sample=samples[(pos+N-n+i)%N];return .5f+.5f*(k?sample.right:sample.left);
            });
            return;
        }
        if(name=="Isku"||name=="Silmukka"||name==S::fromUTF8("Häiriö")){
            bool side=name=="Silmukka";
            panel(g,alternate?"            HUIPUT   /   1 s":"            HUIPUT   /   4 s",S::fromUTF8("Tulo  ·  harmaa      Lähtö  ·  väri       /       −60 … +6 dB"));
            if(id=="hajoava"){
                R r=box.removeFromRight(220);auto p=r.getCentre().translated(-42,0);
                g.setColour(grey);g.drawEllipse(p.x-42,p.y-42,84,84,2);
                if(live.size()==3){
                    C c=live[0]==1?gold:aqua;
                    dot(g,p.getPointOnCircumference(42,live[1]*6.283185f),c);
                    label(g,live[0]==0?"VALMIS":live[0]==1?"TALLENNUS":"TOISTO",p.x+57,p.y-21,c,90,13);
                    label(g,"Kierros  "+S(int(live[2])+1),p.x+57,p.y+2,grey,95,13);
                }
            }else if(side)stereo(g,box.removeFromRight(160));
            history(g,0,grey,alternate?200:800);history(g,1,accent,alternate?200:800);
            for(int i=0;i<5;++i)label(g,S((4-i)*(alternate?-.25:-1.),2)+" s",box.getX()+i*(box.getWidth()-28)/4,box.getBottom()+2,grey,52,12);
            return;
        }
        bool drive=name==S::fromUTF8("Särö")||name==S::fromUTF8("Väri");
        panel(g,(id=="studio"||id=="air")?S::fromUTF8("YLÄSÄVELET   /   SPEKTRI"):drive?"            AALTO   /   SPEKTRI":"SPEKTRI   /   Hz",name=="Kudos"?S::fromUTF8("Harmaa  ·  tulo      Kulta  ·  sivuketju L      Väri  ·  lähtö"):S::fromUTF8("Harmaa  ·  tulo      Väri  ·  lähtö     /     mono     −90 … +6 dB"));
        if(id=="studio"||id=="air"){
            R probeBox=box.removeFromLeft(285).withTrimmedRight(20);
            for(int i=0;i<12;++i){
                float x=probeBox.getX()+i*21.f,h=harmonics[i]*(probeBox.getHeight()-24);
                g.setColour(i%2?aqua:gold);g.fillRect(x,probeBox.getBottom()-h,15.f,h);
                label(g,S(i+1),x,box.getBottom()+1,grey,21,11);
            }
            label(g,"Testisini  "+S(juce::roundToInt(rate*37/N))+" Hz   /   -6 dBFS",probeBox.getX(),box.getY(),white,240,13);
        }else if(drive){
            R wave=box.removeFromLeft(285).withTrimmedRight(20);
            int n=alternate?256:1024;
            for(int i=0;i<2;++i)curve(g,wave,i?accent:grey,n,[&](int j){
                auto s=samples[(pos+N-n+j)%N];return .5f+.5f*(i?.5f*(s.left+s.right):s.in);
            });
        }
        scale(g);spectrum(g,0,grey);spectrum(g,1,accent);
        if(name=="Kudos")spectrum(g,2,gold);
        if(id=="filter"){
            curve(g,box,gold,360,[&](int i){return filterCurve[i];});
            label(g,"Impulssi  -72 ... +24 dB",box.getX()+8,box.getY(),gold,175,12);
        }
        if(name=="Takaisku"&&index<5){
            bool modal=index==2||index==3;
            for(int i=0;i<16;++i){
                float f=v[0]*(i+1)*(modal?std::sqrt(1.f+v[9]*.002f*i*i):1.f);
                if(f>=std::min(20000.f,.46f*rate))break;
                float x=box.getX()+norm(f)*box.getWidth();
                g.setColour(gold.withAlpha(i?.38f:.92f));g.drawLine(x,box.getY(),x,box.getBottom(),i?1.f:2.f);
            }
            label(g,(modal?"Moodit":S::fromUTF8("Osasävelet"))+S("   /   ")+S(juce::roundToInt(v[0]))+S::fromUTF8(" Hz   /   ilman MIDIä"),box.getX()+8,box.getY(),gold,254,12);
        }
        if(name==S::fromUTF8("Särö")){
            float cx=box.getX()+norm(v[2])*box.getWidth();
            dot(g,{cx,box.getBottom()-v[3]*box.getHeight()},gold);
            label(g,"Fokus   /   "+S(juce::roundToInt(v[2]))+" Hz",box.getX()+10,box.getY(),gold,174,12);
        }
        if(id=="filter"||id=="wah")dot(g,{box.getX()+norm(v[id=="filter"?1:2])*box.getWidth(),box.getBottom()-box.getHeight()*v[id=="filter"?2:7]},white);
    }
    void mouseDown(const juce::MouseEvent& e)override{finish();mouseDrag(e);}
    void mouseUp(const juce::MouseEvent&)override{finish();}
    void mouseDrag(const juce::MouseEvent& e)override{
        if(box.isEmpty())return;
        if(grab<0&&e.position.y<box.getY()-5)return;
        float x=unit((e.position.x-box.getX())/box.getWidth()),y=unit((box.getBottom()-e.position.y)/box.getHeight());
        if(id=="tx")put(e.mods.isShiftDown()?0:1,80*std::pow(600.f,x));
        if(name==S::fromUTF8("Särö")&&e.position.x>=box.getX()){put(2,hz(x));put(3,y);}
        if(id=="filter"||id=="wah"){put(id=="filter"?1:2,hz(x));put(id=="filter"?2:7,y);}
        if(pattern()){
            bool gate=id=="gate";int n=int(v[gate?2:1]),k=(gate?9:12)+std::min(n-1,int(n*x));
            if(grab<0){
                if(gate&&v[0]<11){
                    int mask=kfx::Trancegate::patternMask(int(v[0]));
                    for(int i=0;i<16;++i)put(9+i,float((mask>>i)&1));
                    grab=(mask>>(k-9))&1?0:1;
                }else grab=v[k]>.5f?0:1;
                put(0,gate?11:0);
            }
            put(k,gate?float(grab):y);
        }
        if(id=="muotoilija"){
            if(grab<0)grab=6+9*int(alternate)+int(std::round(x*8));
            put(grab,2*y-1);
        }
        if(orbit()){put(2,1+x*49);put(3,y*.95f);}
        if(id=="binauraali"){
            float dx=(e.position.x-box.getCentreX())/(alternate?85.f:195.f),dy=(box.getCentreY()-e.position.y)/(alternate?80.f:57.f);
            if(e.mods.isShiftDown())put(1,y*130-40);
            else{put(0,std::atan2(dx,dy)*57.29578f);put(2,20*std::hypot(dx,dy));}
        }
        if(volcano()){
            if(grab<0){
                grab=1;
                if(v[0]>=5&&selected()<bank.numStates()&&e.y<box.getBottom()+4){
                    float best=1.e6f;
                    for(int i=0;i<3;i++){
                        int k=10+12*selected()+i*4;
                        float dist=std::hypot((norm(v[k])-x)*box.getWidth(),(v[k+1]-y)*box.getHeight());
                        if(dist<best){best=dist;grab=k;}
                    }
                }
            }
            if(grab==1)put(1,x);else{put(grab,hz(x));put(grab+1,y);}
        }
    }
};
}
