struct Editor final:AudioProcessorEditor,Timer{
    Processor& p;
    Analysis data;
    int k,sel=0,mode=0;
    bool light=false,frozen=false;
    Colour ink,sub,paper,panel,accent,amber,blue;
    TextButton theme{"Vaalea"},pause{String::fromUTF8("Pysäytä")},reset{"Nollaa"},listen{"Kaista"},mono{"Mono"},side{"Sivu"};
    Slider sliders[3];
    std::unique_ptr<SliderParameterAttachment> links[3];
    std::unique_ptr<ButtonParameterAttachment> training;
    float trace[2][300]{},high[2]{};
    int cursor=0,ticks=0;
    explicit Editor(Processor& proc):AudioProcessorEditor(proc),p(proc),k(p.kind){
        setSize(900,510);setOpaque(true);
        for(auto* b:{&theme,&pause,&reset,&listen,&mono,&side})addAndMakeVisible(b);
        theme.onClick=[this]{light=!light;for(auto& s:sliders)s.setColour(Slider::textBoxTextColourId,light?Colours::black:Colours::white);theme.setButtonText(light?"Tumma":"Vaalea");repaint();};
        pause.onClick=[this]{frozen=!frozen;pause.setButtonText(frozen?"Jatka":String::fromUTF8("Pysäytä"));};
        reset.onClick=[this]{data=std::move(*std::make_unique<Analysis>());data.trigger=0;frozen=false;pause.setButtonText(String::fromUTF8("Pysäytä"));};
        if(k==Tail)reset.setButtonText("Uusi isku");
        theme.setBounds(786,21,92,30);pause.setBounds(674,21,102,30);reset.setBounds(564,21,100,30);
        listen.setBounds(565,436,98,36);mono.setBounds(671,436,98,36);side.setBounds(777,436,98,36);
        listen.onClick=[this]{select(1);};mono.onClick=[this]{select(2);};side.onClick=[this]{select(3);};
        if(k>Tail){
            reset.setVisible(false);mono.setVisible(false);listen.setButtonText("Erotus");listen.setBounds(761,414,115,34);
            listen.onClick=[this]{p.diff=!p.diff.load();listen.setToggleState(p.diff,dontSendNotification);};
            side.setVisible(k==Clean);
            if(p.learn){
                side.setButtonText("Opeta");side.setBounds(761,456,115,34);side.setClickingTogglesState(true);
                training=std::make_unique<ButtonParameterAttachment>(*p.learn,side);
            }
            for(int i=0;i<3;i++){
                auto& s=sliders[i];addAndMakeVisible(s);s.setBounds(22+i*244,440,231,44);
                s.setSliderStyle(Slider::LinearHorizontal);s.setTextBoxStyle(Slider::TextBoxRight,false,78,26);
                links[i]=std::make_unique<SliderParameterAttachment>(*p.param[i],s);
                s.setNumDecimalPlacesToDisplay(1);
                s.setTextValueSuffix(i!=1?" %":k==Ride||k==Gate?" dB":k==Ess||k==Anchor?" Hz":k==Dry?" ms":" %");
            }
        }
        p.selection=0;p.visible=true;startTimerHz(30);
    }
    ~Editor()override{p.visible=false;p.diff=false;p.monitor=0;}
    void select(int m){
        mode=mode==m?0:m;p.monitor=mode;
        listen.setToggleState(mode==1,dontSendNotification);
        mono.setToggleState(mode==2,dontSendNotification);side.setToggleState(mode==3,dontSendNotification);
    }
    void timerCallback()override{
        data.rate=p.rate.load();
        auto rd=p.fifo.read(p.fifo.getNumReady());
        rd.forEach([&](int i){
            if(frozen)return;
            auto v=p.samples[i];
            if(k<=Tail)data.tick(v.l,v.r,k);
            else{
                high[0]=std::max(high[0],std::abs(v.l));high[1]=std::max(high[1],std::abs(v.r));
                if(++ticks>=data.rate*.015f){
                    ticks=0;
                    for(int c=0;c<2;c++){trace[c][cursor]=high[c];high[c]=0;}
                    cursor=(cursor+1)%300;
                }
            }
        });
        repaint();
    }
    void mouseDown(const MouseEvent& e)override{
        if(e.x<68||e.x>=860||e.y<90||e.y>392||k>Tail)return;
        sel=k==Tail?std::clamp((e.y-110)/88,0,2):(e.x-68)/(k==Bass?22:66);
        p.selection=k==Tail?std::array<int,3>{1,5,8}[sel]:sel;
        repaint();
    }
    String pitch(int i){
        static const char* n[]={"C","C#","D","D#","E","F","F#","G","G#","A","A#","H"};
        return String(n[i%12])+String(1+i/12);
    }
    void paint(Graphics& g)override{
        ink=Colour(light?0xff132841:0xffe6f4ff);sub=Colour(light?0xff436079:0xff9bb4cc);
        paper=Colour(light?0xffedf2f7:0xff101924);panel=Colour(light?0xffffffff:0xff182738);
        accent=Colour(light?0xff00786c:0xff48dec0);amber=Colour(light?0xffad470c:0xffffae63);blue=Colour(light?0xff335ca5:0xff8dafff);
        g.fillAll(paper);
        auto label=[&](String s,int x,int y,int w,int h,Colour c,float size=14,bool middle=false){
            g.setColour(c);g.setFont(FontOptions(size));g.drawFittedText(s,x,y,w,h,middle?Justification::centred:Justification::centredLeft,1);
        };
        label("ATTIC WORKSHOP    /    "+String(k<3?"ANALYYSI":"MIKSAUS")+"    /    "+String(k+1).paddedLeft('0',2),24,10,430,18,accent,13);
        label(p.getName(),22,29,400,40,ink,32);
        label(String::fromUTF8(descriptions[k]),25,68,840,22,sub,16);
        g.setColour(panel);g.fillRoundedRectangle(20,101,860,296,10);
        auto line=[&](int y,String t){g.setColour(sub.withAlpha(.22f));g.drawHorizontalLine(y,68,860);label(t,24,y-10,40,20,sub,12,true);};
        if(k==Bass){
            for(int i=0;i<=5;i++)line(129+i*42,String(-12*i));
            float avg=0;int used=0;
            for(int i=0;i<36;i++)if(data.count[i]){avg+=db(std::sqrt(data.level[i]));used++;}
            avg/=std::max(1,used);
            for(int i=0;i<36;i++){
                int x=68+22*i;float v=db(std::sqrt(data.level[i]));
                if(i==sel){g.setColour(blue.withAlpha(.21f));g.fillRect(x,112,22,274);}
                if(data.count[i]){
                    g.setColour(v>avg+3?amber:accent);int h=jlimit(1,210,int(210+v*3.5f));
                    g.fillRect(x+4,339-h,14,h);
                    g.setColour(ink);g.fillRect(x+3,129+jlimit(0,208,int(-db(data.last[i])*3.5f)),16,2);
                }
                label(pitch(i),x,348+(i%2)*16,22,17,i==data.note?accent:sub,11,true);
            }
            if(used){g.setColour(amber);g.drawHorizontalLine(129+jlimit(0,210,int(-avg*3.5f)),68,860);}
            label(pitch(sel)+"   /   "+String(32.7032*std::exp2(sel/12.),1)+" Hz    "+(data.count[sel]?String(db(std::sqrt(data.level[sel])),1)+" dBFS   /   ero "+String(db(std::sqrt(data.level[sel]))-avg,1)+" dB":"Ei havaintoja"),26,418,530,28,ink,18);
            label(String::fromUTF8("Palkki = RMS huipuista, viiva = keskiarvo. Yläsävel voi hallita."),26,454,530,26,sub);
        }else if(k==Width){
            line(130,"+1");line(207,"0");line(284,String::fromUTF8("−1"));
            label("Sivu",25,306,42,18,sub,12);
            for(int i=0;i<B;i++){
                int x=68+66*i;float v=data.corr[i];
                if(i==sel){g.setColour(blue.withAlpha(.2f));g.fillRect(x,112,66,273);}
                if(data.energy[i]>.0001f){
                    g.setColour(v<0?amber:accent);g.fillRect(x+14,207-std::max(0,int(76*v)),38,std::max(1,int(76*std::abs(v))));
                    g.setColour(blue);g.fillRect(x+7,313,int(52*data.side[i]),7);
                    label(String(int(100*data.side[i]))+"%",x,324,66,20,ink,13,true);
                }
                label(String(int(edge[i])),x,354,66,20,sub,13,true);
            }
            label(String(int(edge[sel]))+String::fromUTF8(" – ")+String(int(edge[sel+1]))+" Hz    /    "+(data.energy[sel]>.0001f?"Korrelaatio "+String(data.corr[sel],2):String("Hiljainen")),26,418,530,28,ink,18);
            label("Oranssi = vastavaihetta. Sininen = sivusignaalin energiaosuus.",26,454,530,26,sub);
        }else if(k==Tail){
            float beat=60.f/std::max(20.f,p.tempo.load());
            for(float t=beat;t<3;t+=beat){g.setColour(sub.withAlpha(.28f));g.drawVerticalLine(68+int(t*264),117,370);}
            for(int j=0;j<3;j++){
                int y=118+j*85;auto c=j==0?amber:j==1?accent:blue;
                line(y+66,"-60");
                Path path;
                for(int i=0;i<data.point&&data.origin[j]>0;i++){
                    float v=jlimit(0.f,60.f,-db(data.tail[j][i]/data.origin[j]));
                    if(i==0)path.startNewSubPath(68,y+v);else path.lineTo(68+i*5.28f,y+v);
                }
                g.setColour(c);g.strokePath(path,PathStrokeType(sel==j?3.f:1.75f));
                g.setColour(panel.withAlpha(.95f));g.fillRoundedRectangle(698,y+35,151,23,4);
                label(String::fromUTF8(j==0?"20–120 Hz":j==1?"120–1000 Hz":"1–20 kHz"),699,y+37,149,20,c,14,true);
            }
            for(int i=0;i<=6;i++)label(String(i*.5,1)+" s",42+i*132,371,50,20,sub,12,true);
            label(String(p.tempo.load(),1)+" BPM    /    isku "+String(beat*1000,0)+" ms",26,418,530,28,ink,18);
            label(String::fromUTF8("Käyrät suhteessa kaistan huippuun. Uusi ääni vaikuttaa tulokseen."),26,454,530,26,sub);
        }else{
            for(int i=0;i<=4;i++)line(139+i*53,String(-15*i));
            for(int c=0;c<2;c++){
                Path path;
                for(int i=0;i<300;i++){
                    float y=139-jlimit(-60.f,0.f,db(trace[c][(cursor+i)%300]))*3.533f;
                    if(!i)path.startNewSubPath(68,y);else path.lineTo(68+2.64f*i,y);
                }
                g.setColour(c?accent:amber);g.strokePath(path,PathStrokeType(2));
            }
            label("Tulo  /  L",68,109,130,22,amber);label(String::fromUTF8("Lähtö  /  L"),200,109,120,22,accent);
            label(String::fromUTF8("−4,5 s"),68,362,100,22,sub);label("Nyt",817,362,48,22,sub);
            for(int i=0;i<3;i++)label(p.param[i]->getName(30),30+244*i,410,222,28,ink,16);
        }
    }
};
