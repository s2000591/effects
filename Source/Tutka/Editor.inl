class Editor final:public AudioProcessorEditor,private Timer {
    Processor& p;
    std::shared_ptr<Record> rec;
    Spectrum fft;
    std::deque<Column> columns;
    Column primary,secondary;
    Monitor view;
    bool paused=false;
    float rail=1;
    int64_t last=0,start=0,end=0,origin=0;
    struct PointOfInterest {int64_t sample=0;float hz=0,score=0;};
    std::array<PointOfInterest,3> best{};
    Slider knobs[num];
    std::unique_ptr<State::SliderAttachment> sliders[num];
    TextButton freeze{String::fromUTF8("Mikä sattui?")},loop{"Silmukka"},pick[3],audition[5],clear{"Nollaa mittaus"};
    ComboBox length,shape;
    ToggleButton commit{String::fromUTF8("Leikkaa livenä")},match{"Tasaa RMS"};
    std::unique_ptr<State::ButtonAttachment> att;
    std::unique_ptr<State::ComboBoxAttachment> shapeAtt;
    int choices=0;
    const Colour ink{0xffeef3fa},muted{0xffa3b6cd},aqua{0xff66e5cd},warm{0xffffb16e},panel{0xff172332};
    Rectangle<int> area{80,104,880,288};
    Image map{Image::RGB,440,rows,true};
    void button(TextButton& b,bool on){
        b.setColour(TextButton::buttonColourId,on?Colour(0xff126457):Colour(0xff283a50));
    }
    void select(int64_t at,float hz){
        p.centre=at;p.hold=true;
        auto* param=p.state.getParameter("hz");
        param->beginChangeGesture();
        param->setValueNotifyingHost(param->convertTo0to1(hz));param->endChangeGesture();
        repaint();
    }
    void buildMap(){
        if(columns.empty())return;
        const double seconds=std::min(rec->main.capacity/rec->main.sr,(double)p.barsize.load()*length.getSelectedId());
        end=last;start=end-(int64_t)(seconds*rec->main.sr);
        best={};
        Image::BitmapData pixels(map,Image::BitmapData::writeOnly);
        size_t first=0;
        for(int x=0;x<440;++x){
            int64_t t=start+x*(end-start)/440,t2=start+(x+1)*(end-start)/440;
            while(first<columns.size()&&columns[first].centre<t)++first;
            size_t stop=first;
            while(stop<columns.size()&&columns[stop].centre<t2)++stop;
            for(int j=0;j<rows;++j){
                float intensity=0,score=0;int64_t at=0;float hz=0;
                for(size_t k=first;k<stop;++k){
                    auto& c=columns[k];
                    intensity=std::max(intensity,(c.level[j]+90)/76.f);
                    // Distinguish equally prominent peaks by their actual strength.
                    const float rank=c.score[j]+(c.score[j]>0?.01f*std::clamp(c.level[j]+90,0.f,90.f):0.f);
                    if(rank>score){score=rank;at=c.centre;hz=c.freq[j];}
                }
                if(first==stop&&first>0&&t>=columns.front().centre){
                    auto& c=columns[first-1];intensity=(c.level[j]+90)/76.f;score=c.score[j];
                }
                if(hz>0 && score>4){
                    int slot=2;
                    for(int i=0;i<3;i++)if(best[i].hz>0&&std::abs(std::log2(hz/best[i].hz))<.2f){slot=i;break;}
                    if(score>best[slot].score){
                        best[slot]={at,hz,score};
                        std::sort(best.begin(),best.end(),[](auto u,auto v){return u.score>v.score;});
                    }
                }
                Colour c=Colour(0xff0a1221).interpolatedWith(Colour(0xff207588),std::clamp(intensity,0.f,1.f));
                c=c.interpolatedWith(Colour(0xffff8c59),std::clamp(score/32,0.f,1.f));
                pixels.setPixelColour(x,rows-1-j,c);
            }
        }
        for(int i=0;i<3;++i){
            pick[i].setEnabled(best[i].hz>0);
            pick[i].setButtonText(best[i].hz>0?String(roundToInt(best[i].hz))+" Hz   /   "+String((end-best[i].sample)/rec->main.sr,2)+" s sitten":String(String::fromUTF8("—")));
        }
    }
    void timerCallback()override{
        auto current=p.recording();
        if(current!=rec){
            rec=current;last=origin=0;columns.clear();best={};primary={};secondary={};
            view={};paused=false;
            if(tool==clip){button(freeze,false);freeze.setButtonText(String::fromUTF8("Pysäytä kuva"));}
            if(rec&&(spectral||tool==reference))fft.prepare(rec->main.sr);
        }
        if(!rec)return;
        auto& m=rec->main;
        int64_t n=m.written.load();
        if(rec->side)n=std::min(n,rec->side->written.load());
        if(spectral){
            bool changed=false;
            const int hop=fft.n/4;
            if(last==0||n-last>m.capacity-fft.n)last=std::max<int64_t>(0,n-m.capacity+fft.n)-hop;
            for(int i=0;i<16;++i){
                auto next=std::max<int64_t>(fft.n,last+hop);
                if(next>n)break;
                auto c=fft.analyse(m,next);
                if(tool==peitto){
                    auto side=fft.analyse(*rec->side,next);
                    for(int j=0;j<rows;++j){
                        c.score[j]=36*overlap(c.level[j],side.level[j]);
                        c.level[j]=std::max(c.level[j],side.level[j]);
                    }
                }
                columns.push_back(c);last=next;changed=true;
                while(!columns.empty()&&columns.front().centre<n-m.capacity)columns.pop_front();
            }
            if(changed)buildMap();
            bool frozen=p.hold.load();
            freeze.setButtonText(frozen?"Jatka":tool==riivi?String::fromUTF8("Mikä sattui?"):String::fromUTF8("Pysäytä"));
            button(freeze,frozen);button(loop,p.listen.load());loop.setEnabled(frozen);
        }else if(tool==master)last=n;
        else if(!paused&&n!=last){
            if(tool==clip){
                rail=amp(p.raw[1]->load());
                view.capture(m,*rec->side,n);
            }else{
                view.update(m,*rec->side,n,tool==duck);
                if(tool==reference&&n>=fft.n){
                    primary=fft.analyse(m,n);secondary=fft.analyse(*rec->side,n);
                }
            }
            last=n;
        }
        for(int i=0;i<choices;++i)button(audition[i],p.mode==i);
        repaint();
    }
public:
    explicit Editor(Processor& processor):AudioProcessorEditor(processor),p(processor){
        setSize(1000,620);
        auto add=[this](Component& c,int x,int y,int w,int h){addAndMakeVisible(c);c.setBounds(x,y,w,h);};
        if(spectral){
            for(int j:{2,4,8,16})length.addItem(String(j)+" tahtia",j);
            length.setSelectedId(8,dontSendNotification);
            length.onChange=[this]{buildMap();repaint();};
            add(length,580,15,120,31);add(freeze,709,15,146,31);add(loop,864,15,118,31);
            freeze.onClick=[this]{
                if(p.hold.load()){p.listen=false;p.hold=false;}
                else if(best[0].hz>0)select(best[0].sample,best[0].hz);
                else {p.centre=last;p.hold=true;}
            };
            loop.onClick=[this]{p.listen=!p.listen.load();};
            for(int i=0;i<3;++i){
                add(pick[i],29+235*i,431,226,32);pick[i].setEnabled(false);
                pick[i].onClick=[this,i]{select(best[i].sample,best[i].hz);};
            }
            if(tool==riivi){
                add(commit,760,431,210,32);
                att=std::make_unique<State::ButtonAttachment>(p.state,"apply",commit);
            }
        }
        if(tool==master){
            add(clear,792,15,190,32);
            clear.onClick=[this]{origin=last;p.resetMeter=true;};
        }
        if(tool==clip){
            add(freeze,446,15,170,32);
            freeze.setButtonText(String::fromUTF8("Pysäytä kuva"));
            freeze.onClick=[this]{
                paused=!paused;button(freeze,paused);
                freeze.setButtonText(paused?"Jatka":String::fromUTF8("Pysäytä kuva"));
            };
            for(int ms:{5,10,25,50,100})length.addItem(String(ms)+" ms",ms);
            length.setSelectedId(25,dontSendNotification);
            add(length,628,15,120,32);
            shape.addItemList(StringArray{"Hard","Tanh","Sini",String::fromUTF8("Epäsymmetrinen")},1);
            add(shape,761,15,219,32);
            shapeAtt=std::make_unique<State::ComboBoxAttachment>(p.state,"shape",shape);
        }
        if(tool==reference){
            add(match,765,15,208,32);match.setToggleState(p.match.load(),dontSendNotification);
            match.onClick=[this]{p.match=match.getToggleState();};
        }
        StringArray labels;
        if(tool==riivi)labels=StringArray{"Live / alkup.","Eristetty","Vaimennettu","Erotus","Korosta +4 dB"};
        if(tool==peitto)labels=StringArray{String::fromUTF8("Alkuperäinen"),String::fromUTF8("Pääkaista"),"Sivukaista","Molemmat"};
        if(tool==duck||tool==clip)labels=StringArray{String::fromUTF8("Käsitelty"),"Erotus"};
        if(tool==reference)labels=StringArray{"A   Oma","B   Referenssi","Erotus"};
        choices=labels.size();
        for(int i=0;i<choices;++i){
            int w=std::min(216,944/choices);
            add(audition[i],28+w*i,563,w-7,35);audition[i].setButtonText(labels[i]);
            audition[i].onClick=[this,i]{p.mode=i;};
        }
        for(int i=0;i<num;++i){
            int w=std::min(450,944/num);
            auto& k=knobs[i];add(k,26+i*w,501,w-6,40);
            k.setSliderStyle(Slider::LinearHorizontal);k.setTextBoxStyle(Slider::TextBoxRight,false,79,24);
            k.setTextValueSuffix(defs[i].unit);k.setColour(Slider::trackColourId,aqua);
            sliders[i]=std::make_unique<State::SliderAttachment>(p.state,defs[i].id,k);
        }
        timerCallback();startTimerHz(15);
    }
    ~Editor()override{stopTimer();p.stopPreview();}
    void mouseDown(const MouseEvent& e)override{
        if(!spectral||!area.contains(e.getPosition())||columns.empty())return;
        auto t=start+(end-start)*(e.x-area.getX())/area.getWidth();
        if(t<columns.front().centre-fft.n/2)return;
        auto it=std::lower_bound(columns.begin(),columns.end(),t,[](const Column& c,int64_t v){return c.centre<v;});
        if(it==columns.end())--it;
        double row=(area.getBottom()-e.y)*double(rows-1)/area.getHeight();
        float exact=it->freq[(int)std::round(row)];
        select(it->centre,exact>0?exact:(float)freqFor(row));
    }
    #include "Views.inl"
    void paint(Graphics& g)override{
        g.fillAll(Colour(0xff0c1421));
        auto text=[&](int x,int y,int w,String s,Colour c,float sz=14){
            g.setColour(c);g.setFont(FontOptions(sz,sz>=16?Font::bold:Font::plain));
            g.drawFittedText(s,x,y-14,w,28,Justification::centredLeft,1);
        };
        auto level=[](float v){return v<-100?String(String::fromUTF8("—")):String(v,1);};
        text(24,30,270,tool==duck?String::fromUTF8("VÄISTÖ"):p.getName().toUpperCase(),aqua,23);
        if(aux)text(280,31,280,p.keyDB.load()<-80?String("Sivuketju hiljainen"):String("Sivuketju   ")+level(p.keyDB)+" dBFS",warm);
        g.setColour(panel);g.fillRoundedRectangle(16.f,62.f,968.f,408.f,10.f);
        if(spectral){
            text(32,82,420,tool==riivi?"RESONANSSIT     /     Valitse aika ja taajuus":String::fromUTF8("PEITTO     /     Oranssi näyttää yhteisen energian"),ink,16);
            text(680,82,290,p.hold.load()?String::fromUTF8("PYSÄYTETTY"):"HISTORIA   /   "+String(rec?(end-start)/rec->main.sr:0.,1)+" s",aqua);
            if(!columns.empty()){
                g.setImageResamplingQuality(Graphics::lowResamplingQuality);
                g.drawImage(map,area.toFloat());
                for(int i=0;i<=8;++i){
                    int x=80+i*110;
                    g.setColour(muted.withAlpha(.25f));g.drawVerticalLine(x,104,392);
                    text(x-12,407,74,String((start-end)*(8-i)/(8*rec->main.sr),1)+" s",muted,12);
                }
                auto yFor=[](double hz){return 392.f-288.f*(float)rowFor(hz)/(rows-1);};
                for(int f:{50,100,250,500,1000,2000,4000,8000,16000}){
                    int y=(int)yFor(f);
                    text(26,y,52,String(f),muted,12);
                    g.setColour(muted.withAlpha(.18f));g.drawHorizontalLine(y,80,960);
                }
                auto band=passband(rec->main.sr,p.raw[0]->load(),p.raw[1]->load());
                float top=std::clamp(yFor(band.high),104.f,392.f);
                float bottom=std::clamp(yFor(band.low),104.f,392.f);
                g.setColour(aqua.withAlpha(.22f));g.fillRect(80.f,top,880.f,bottom-top);
                g.setColour(aqua.withAlpha(.7f));
                for(float y:{top,bottom})for(float x=80;x<960;x+=9)g.drawHorizontalLine((int)y,x,x+5);
                g.setColour(aqua);g.drawHorizontalLine((int)yFor(band.centre),80,960);
                text(466,82,205,String(roundToInt(band.low))+String::fromUTF8(" – ")+String(roundToInt(band.high))+" Hz",aqua,16);
                auto xFor=[&](int64_t t){return 80.f+880.f*(t-start)/(end-start);};
                if(p.hold&&end>start){
                    float x=std::clamp(xFor(p.centre.load()),80.f,960.f);
                    const auto duration=tool==riivi?p.raw[3]->load():1.5f;
                    float width=std::min(880.f,float(880*duration*rec->main.sr/(end-start)));
                    float left=std::clamp(x-width*.5f,80.f,960.f-width);
                    g.setColour(ink.withAlpha(.08f));g.fillRect(left,104.f,width,288.f);
                    g.setColour(ink);g.drawVerticalLine((int)x,104,392);
                }
                for(auto& q:best)if(q.hz>0){
                    g.setColour(warm);g.drawEllipse(xFor(q.sample)-7,yFor(q.hz)-7,14,14,1.8f);
                }
            }else text(110,220,780,String::fromUTF8("Käynnistä toisto. Valitse sitten kartalta tutkittava kohta."),muted,19);
        }else if(tool==master){
            const char* names[]={"LUFS   /   I","LUFS   /   S","LUFS   /   M","TRUE PEAK","NÄYTEHUIPPU"};
            float vals[]={p.integrated,p.shortLU,p.meter,p.peakDB,p.sampleDB};
            for(int j=0;j<5;++j){
                text(36+188*j,94,175,String::fromUTF8(names[j]),muted);
                text(36+188*j,135,174,level(vals[j]),j==3&&vals[j]>0?warm:ink,30);
            }
            auto y=[](float v){return 185.f+std::clamp(-v,0.f,60.f)*4;};
            for(int i=0;i<=60;i+=12){
                text(27,(int)y(-i),52,String(-i),muted,12);
                g.setColour(muted.withAlpha(.22f));g.drawHorizontalLine((int)y(-i),80,960);
            }
            g.setColour(ink);g.drawHorizontalLine((int)y(p.raw[0]->load()),80,960);
            if(rec)for(int64_t i=std::max(origin,last-1200)+1;i<last;++i){
                float x=960-(last-i)*880.f/1200;
                auto a=rec->main.at(i-1),b=rec->main.at(i);
                g.setColour(aqua);g.drawLine(x-.74f,y(a.l),x,y(b.l),1.6f);
                g.setColour(warm);g.drawLine(x-.74f,y(a.r),x,y(b.r),1.4f);
            }
            text(35,449,920,String::fromUTF8("120 s      /      Turkoosi   hetkellinen LUFS      ·      Oranssi   dBTP      ·      Valkoinen   tavoite"),muted);
        }else{
            drawMonitor(g,text,level);
        }
        for(int i=0;i<num;++i)text(34+i*std::min(450,944/num),490,174,String::fromUTF8(defs[i].label),muted);
    }
};
