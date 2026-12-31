template<class Label,class Level>
void drawMonitor(Graphics& g,Label text,Level level){
    auto sign=[&](float v){return (v>.049f?String("+"):String())+level(v);};
    auto frame=[&](float x,float y,float w,float h){
        g.setColour(Colour(0xff0c1726));g.fillRoundedRectangle(x,y,w,h,7.f);
        g.setColour(muted.withAlpha(.12f));
        for(int i=1;i<8;i++)g.drawVerticalLine(int(x+w*i/8),y,y+h);
        for(int i=1;i<4;i++)g.drawHorizontalLine(int(y+h*i/4),x,x+w);
    };
    auto trace=[&](float left,float right,auto value,Colour col,float thickness){
        Path path;
        for(int i=0;i<Monitor::bins;i++){
            const float x=left+(right-left)*i/(Monitor::bins-1),y=value(view.trend[i]);
            if(!i)path.startNewSubPath(x,y);else path.lineTo(x,y);
        }
        g.setColour(col);g.strokePath(path,PathStrokeType(thickness,PathStrokeType::curved));
    };
    auto times=[&](float left,float width,int y){
        for(int i=0;i<=4;++i)text(int(left+i*width/4)-12,y,62,String(-2.+i*.5,1)+" s",muted,13);
    };
    if(tool==clip){
        auto [first,n]=view.zoom(rec?rec->main.sr:48000,length.getSelectedId());
        float afterPeak=0;
        for(int i=first;i<first+n;++i)afterPeak=std::max(afterPeak,std::abs(view.wave[i].r));
        text(36,89,260,"HUIPPU   /   "+String(view.right?"R":"L"),ink,17);
        text(308,89,210,"Ennen   "+sign(db(view.input))+" dBFS",warm,16);
        text(529,89,210,String::fromUTF8("Jälkeen   ")+level(db(afterPeak))+" dBFS",aqua,16);
        text(773,89,180,"Asetus   "+level(db(rail))+" dBFS",muted,15);
        frame(40,113,920,276);
        if(!view.wave.empty()&&rec){
            float scale=125/std::max({.001f,view.input,afterPeak,rail});
            float h=rail*scale;
            g.setColour(warm.withAlpha(.075f));
            g.fillRect(40.f,113.f,920.f,138-h);g.fillRect(40.f,251+h,920.f,138-h);
            g.setColour(muted.withAlpha(.65f));g.drawHorizontalLine(251,40,960);
            for(float y:{251-h,251+h})for(int x=40;x<956;x+=10)g.drawHorizontalLine(int(y),float(x),float(x+6));
            Path before,after;
            for(int i=0;i<n;++i){
                auto v=view.wave[first+i];
                float x=40+920.f*i/(n-1),y=251-v.l*scale,z=251-v.r*scale;
                if(!i){before.startNewSubPath(x,y);after.startNewSubPath(x,z);}
                else{before.lineTo(x,y);after.lineTo(x,z);}
                if(std::abs(v.l)>rail){
                    g.setColour(warm.withAlpha(.24f));
                    g.drawVerticalLine((int)x,std::min(y,z),std::max(y,z));
                }
            }
            g.setColour(warm);g.strokePath(before,PathStrokeType(1.45f));
            g.setColour(aqua);g.strokePath(after,PathStrokeType(1.9f));
            for(int i=0;i<=4;i++)text(36+225*i,407,62,String(length.getSelectedId()*i*.25,2)+" ms",muted,13);
        }
        text(40,445,900,String::fromUTF8("Suurin huippu 350 ms ajalta    /    Sama lähtötaso molemmille käyrille    /    Viive korjattu 32 näytteellä"),muted,15);
        return;
    }
    if(tool==duck){
        const auto band=passband(rec?rec->main.sr:48000,p.raw[0]->load(),p.raw[1]->load());
        const float threshold=p.raw[2]->load(),depth=p.raw[3]->load();
        text(38,90,310,"OHJAUSKAISTA    "+String(roundToInt(band.centre))+" Hz",ink,17);
        text(353,90,270,"Kynnys    "+level(threshold)+" dBFS",warm,15);
        text(702,90,245,String::fromUTF8("VÄISTÖ NYT"),muted,15);
        frame(72,113,590,135);frame(72,290,590,110);
        auto envY=[](float v){return 113.f+std::clamp(-v/80,0.f,1.f)*135;};
        auto grY=[&](float v){return 290.f+std::clamp(v/std::max({6.f,depth,view.maxGr}),0.f,1.f)*110;};
        for(int d:{0,-40,-80})text(32,int(envY(float(d))),38,String(d),muted,12);
        g.setColour(warm.withAlpha(.6f));
        for(int x=72;x<660;x+=10)g.drawHorizontalLine(int(envY(threshold)),float(x),float(x+5));
        trace(72,662,[&](Stereo s){return envY(s.l);},warm,1.8f);
        text(72,269,270,"KAISTAN VAIMENNUS",aqua,15);
        text(431,269,230,"Suurin   "+level(view.maxGr)+" dB",muted,14);
        for(int i=0;i<Monitor::bins;++i){
            g.setColour(aqua.withAlpha(.19f));g.fillRect(72.f+i*590/Monitor::bins,290.f,1.5f,grY(view.trend[i].r)-290);
        }
        trace(72,662,[&](Stereo s){return grY(s.r);},aqua,2.f);
        text(32,292,40,"0",muted,13);
        text(28,396,44,level(std::max({6.f,depth,view.maxGr})),muted,12);
        times(72,590,419);
        float reduction=std::max(0.f,p.meter.load());
        text(701,128,250,level(reduction)+" dB",aqua,26);
        text(703,164,260,String::fromUTF8("Enintään   ")+level(depth)+" dB",ink,15);
        frame(700,207,250,132);
        Path path;
        for(int i=0;i<=250;++i){
            double f=freqFor((rows-1)*i/250.);
            double sr=rec?rec->main.sr:48000;
            if(f>=sr*.5)break;
            double r=std::tan(kfx::rv::kPi*f/sr)/std::tan(kfx::rv::kPi*band.centre/sr);
            double distance=(r-1/r)*p.raw[1]->load();
            double a=amp(-reduction);
            float y=214.f-float(10*std::log10((distance*distance+a*a)/(distance*distance+1)))*114/std::max(6.f,depth);
            if(!i)path.startNewSubPath(700.f,y);else path.lineTo(700.f+i,std::min(y,338.f));
        }
        g.setColour(aqua);g.strokePath(path,PathStrokeType(2.f));
        text(700,356,80,"32 Hz",muted,12);text(903,356,75,"20 kHz",muted,12);
        text(701,394,260,String(roundToInt(band.low))+String::fromUTF8(" – ")+String(roundToInt(band.high))+" Hz",ink,18);
        text(701,422,260,"Paluu    "+String(roundToInt(p.raw[4]->load()))+" ms",muted,14);
        return;
    }
    text(38,91,210,"A    OMA",aqua,16);
    text(316,91,210,"B    REFERENSSI",warm,16);
    text(636,91,310,String::fromUTF8("TASOERO    A − B"),muted,16);
    text(37,130,263,level(view.a)+" dBFS",aqua,24);
    text(315,130,260,level(view.b)+" dBFS",warm,24);
    text(636,130,306,view.a<-100||view.b<-100?String::fromUTF8("—"):sign(view.a-view.b)+" dB",ink,24);
    frame(72,160,870,108);
    auto rmsY=[](float v){return 160.f+std::clamp(-v/60,0.f,1.f)*108;};
    for(int v:{0,-30,-60})text(30,int(rmsY(float(v))),40,String(v),muted,12);
    trace(72,942,[&](Stereo s){return rmsY(s.r);},warm,2.f);
    trace(72,942,[&](Stereo s){return rmsY(s.l);},aqua,1.5f);
    times(72,870,282);
    text(34,318,220,String::fromUTF8("SPEKTRI    A − B"),ink,16);
    text(270,318,260,String::fromUTF8("A voimakkaampi ↑"),aqua,15);
    text(551,318,266,String::fromUTF8("B voimakkaampi ↓"),warm,15);
    frame(72,338,870,78);
    for(int j=0;j<rows;++j){
        float a=primary.level[j],b=secondary.level[j];
        if(std::max(a,b)<-80)continue;
        float delta=std::clamp(a-b,-12.f,12.f);
        g.setColour(delta>0?aqua:warm);
        g.fillRect(72.f+870.f*j/rows,377.f-std::max(0.f,delta)*3,5.6f,std::abs(delta)*3);
    }
    text(26,345,42,"+12",muted,12);text(26,408,42,"-12",muted,12);
    for(int f:{40,100,250,500,1000,2000,4000,8000,16000})text(58+int(rowFor(f)*870/rows),435,65,String(f),muted,13);
    text(510,510,460,String::fromUTF8("RMS 400 ms    /    B mitataan tasonsovituksen jälkeen"),ink,15);
    text(510,544,460,"RMS-korjaus    "+sign(p.match.load()?p.meter.load():0.f)+" dB",muted,15);
}
