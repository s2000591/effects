// Included inside namespace fxp by FxEditor.cpp. Sadekone only.
namespace
{
const Colour aqua (0xff62ddd3), gold (0xffffbd72), lilac (0xffc19bff), sky (0xff82bfff);
const Colour ink (0xffece6d6);
const Colour muted (0xff9eafbf);
struct RainGroup
{
    const char* title;
    Colour colour;
    Rectangle<int> box;
    std::vector<int> controls; // negative numbers index the output section
};
const RainGroup rainGroups[] {
    { "RYTMI", aqua, {12,268,728,106}, {0,1,2,3,4,15,16} },
    { "TAKAISINKYTKENTÄ", gold, {748,268,320,106}, {5,6,7} },
    { "SUODIN", gold, {12,382,414,106}, {8,9,10,11} },
    { "SÄVELSIIRTO", lilac, {434,382,306,106}, {12,13,14} },
    { "KAMPA", sky, {12,496,1056,106}, {17,18,19,20,21,22,23,24} },
    { "ULOSTULO", aqua, {12,610,728,106}, {-1,-2,-3,-4,-5,-6} }
};
}

void MacroPanel::layoutRain()
{
    title.setBounds (12,4,250,42);
    resetBtn.setBounds (263,11,90,28);
    freezeBtn.setBounds (745,8,105,34);
    syncBtn.setBounds (855,8,110,34);
    divBox.setBounds (968,11,100,28);
    for (Component* c : std::initializer_list<Component*> { &prevBtn,&nextBtn,&algoBox,&gGlobal,&gAlgo,&desc })
        c->setVisible (false);
    if (algoCtrls.size()!=25) return;
    for (const auto& group : rainGroups)
    {
        auto area = group.box.reduced (6,0).withTrimmedTop (21);
        const int n = (int) group.controls.size();
        for (int i=0; i<n; ++i)
        {
            const int id = group.controls[(size_t) i];
            auto& c = *(id<0 ? globals[(size_t) (-1-id)] : algoCtrls[(size_t) id]);
            auto cell = area.withX (area.getX()+area.getWidth()*i/n).withWidth (area.getWidth()/n).reduced (2,1);
            if (c.toggle) c.toggle->setBounds (cell.withSizeKeepingCentre (cell.getWidth(),32));
            else
            {
                c.label.setBounds (cell.removeFromTop (16));
                if (c.combo) c.combo->setBounds (cell.withTrimmedTop (14).withHeight (30));
                if (c.slider)
                {
                    c.slider->setColour (Slider::rotarySliderFillColourId, group.colour);
                    c.slider->setBounds (cell);
                }
            }
        }
    }
    macroKnob->label.setBounds (759,81,105,18);
    macroKnob->slider->setBounds (759,99,105,110);
    macroOnBtn.setBounds (866,81,195,28);
    recallA.setBounds (868,113,91,28); recallB.setBounds (965,113,91,28);
    storeA.setBounds (868,146,91,28); storeB.setBounds (965,146,91,28);
    factoryBtn.setBounds (868,179,188,28);
    refreshRain();
}

void MacroPanel::refreshRain()
{
    if (algoCtrls.size()!=25) return;
    auto read = [this](const char* id){ return proc.apvts.getRawParameterValue (id)->load(); };
    std::array<float,30> next {};
    for (int i=0; i<25; ++i) next[(size_t)i] = proc.effectiveValue (shown,i);
    next[25]=read ("sync"); next[26]=read ("div"); next[27]=proc.displayBpm.load();
    next[28]=(float) proc.getSampleRate(); next[29]=read ("freeze");
    int focus=-1;
    const auto mouse=getMouseXYRelative();
    auto hovered=[mouse](Ctrl& c){
        return c.main()->getBounds().contains (mouse) || c.label.getBounds().contains (mouse)
            || (c.slider && c.slider->isMouseButtonDown());
    };
    for (int i=0;i<25;++i) if (hovered (*algoCtrls[(size_t)i])) focus=i;
    for (int i=0;i<(int)globals.size();++i) if (hovered (*globals[(size_t)i])) focus=25+i;

    const int cursor=Rectangle<int>(12,50,728,210).contains (mouse) ? mouse.x : -1;
    if (next==rainValues && cursor==rainCursor && focus==rainFocus && rainMacro==shownMacroOn && rainMask==shownMask) return;
    rainValues=next; rainCursor=cursor; rainFocus=focus; rainMacro=shownMacroOn; rainMask=shownMask;
    divBox.setEnabled (next[25]>.5f);
    for (size_t i=0;i<25;++i)
    {
        auto& c=*algoCtrls[i];
        const bool locked=rainMacro && i<rainMask.size() && rainMask[i];
        const bool idle=(i==0 && next[25]>.5f) || (i>=9 && i<=11 && !next[8])
            || (i>17 && !next[17]) || (i==18 && next[24]>.5f);
        c.main()->setEnabled (!locked && !idle);
        c.main()->setAlpha (idle ? .39f : 1.f);
        if (i==0)
        {
            c.label.setText (String::fromUTF8 (locked ? "◆ " : "") + (next[25]>.5f ? "Aika / jako" : "Aika"),dontSendNotification);
            c.slider->setVisible (next[25]<=.5f);
        }
        if (c.slider)
        {
            auto& props=c.slider->getProperties();
            if (locked) props.set ("rainPosition", c.slider->valueToProportionOfLength (next[i]));
            else props.remove ("rainPosition");
            if (locked) c.slider->updateText();
        }
        // Never write a morphed choice back into the host attachment.
        if (c.combo || c.toggle) c.main()->setVisible (!locked);
    }
    repaint();
}

void MacroPanel::paintRain (Graphics& g)
{
    if (algoCtrls.size()!=25) return;
    // The tap plot has its own dark background. Controls and cards use the active skin.
    g.fillAll (look.bg);
    const bool light = look.panel.getPerceivedBrightness() > 0.6f;
    const auto headingColour = light ? look.accent : aqua;
    auto card=[&](Rectangle<int> r,Colour col){
        g.setColour (col); g.fillRoundedRectangle (r.toFloat(),8.f);
    };
    auto txt=[&](String s,int x,int y,int w,int h,Colour col,float size=13.f,bool bold=false,int align=Justification::centredLeft){
        g.setColour (col); g.setFont (FontOptions (size,bold ? Font::bold : Font::plain));
        g.drawFittedText (s,x,y,w,h,Justification (align),1);
    };
    const auto& p=rainValues;
    const bool sync=p[25]>.5f;
    const double bpm=p[27]>0 ? p[27] : 120.;
    const double time=sync ? 60./bpm*divisions()[(size_t) jlimit (0,(int)divisions().size()-1,(int)p[26])].second : p[0]*.001;
    TapMap::Values data {};
    std::copy_n (p.begin(),25,data.begin());
    TapMap map (data,time,p[28]>0 ? p[28] : 48000.);
    auto ms=[](double t){ return String (t*1000.,t<.1 ? 1 : 0)+" ms"; };
    auto hz=[](double f){ return f>=1000 ? String (f/1000.,2)+" kHz" : String (f,0)+" Hz"; };
    auto choice=[&](int i){ return algoCtrls[(size_t)i]->combo->getItemText ((int)p[(size_t)i]); };
    for (const auto& group : rainGroups)
    {
        card (group.box,look.panel);
        txt (String::fromUTF8 (group.title),group.box.getX()+12,group.box.getY()+2,198,18,light ? look.accent : group.colour,12,true);
    }
    txt (sync ? String::fromUTF8 ("Jako määrää ajan") : "Vapaa aika",485,9,153,30,look.dim);
    if (sync) txt (String (bpm,1)+" BPM",640,9,102,30,headingColour,14,true);
    card ({12,50,728,210},Colour (0xff0a1119));
    txt ("HANAT   /   "+String (map.count)+"   "+choice(2),25,55,285,22,aqua,14,true);
    txt (ms(map.seconds)+(time>10 ? "  (raja)" : ""),586,55,138,22,ink,14,true,Justification::centredRight);
    txt ("Taso",25,90,66,21,aqua);
    txt ("L / R",25,131,66,21,sky);
    txt (p[8] ? choice(8) : String ("Ohi"),25,170,66,21,p[8] ? gold : muted);
    txt (String::fromUTF8 ("Sävel"),25,210,66,21,lilac);
    const int left=91, span=625;
    for (int i=0;i<=8;++i)
    {
        int x=left+roundToInt (i*span/8.);
        g.setColour (muted.withAlpha (i%2 ? .09f : .19f)); g.drawVerticalLine (x,81,237);
        if (i%2==0) txt (ms(map.seconds*i/8.),x-40,237,80,18,muted,11,false,Justification::centred);
    }
    if (sync)
    {
        auto b=algoCtrls[0]->slider->getBounds();
        txt (ms(map.seconds),b.getX(),b.getY(),b.getWidth(),b.getHeight(),headingColour,14,true,Justification::centred);
    }
    const int highlight = rainFocus==3 ? 0 : rainFocus==4 ? 1 :
        (rainFocus==9 || rainFocus==11) ? 2 : (rainFocus==12 || rainFocus==13) ? 3 : -1;
    if (highlight>=0)
        card ({18,81+highlight*40,712,39},muted.withAlpha(.12f));
    for (int y : {120,141,181,220}) { g.setColour (muted.withAlpha (.20f)); g.drawHorizontalLine (y,left,left+span); }
    int closestTap=-1, distance=10000;
    auto xOf=[&](int i){return left+roundToInt (span*map.taps[(size_t)i].time/map.seconds);};
    for (int i=0;i<map.count;++i)
        if (int d=std::abs (xOf(i)-rainCursor); rainCursor>=0 && d<distance) { closestTap=i; distance=d; }
    float lastX=0,lastY[3]={};
    for (int i=0;i<map.count;++i)
    {
        const auto& t=map.taps[(size_t)i];
        float x=(float)xOf(i), top=120.f-35.f*(float)t.level;
        g.setColour (aqua.withAlpha (.18f)); g.fillRoundedRectangle (x-5,top,10,121-top,3);
        g.setColour (aqua); g.drawLine (x,top,x,120,2); g.fillEllipse (x-3,top-3,6,6);
        float yy[]={141.f+15.f*(float)t.pan,181.f-3.1f*(float)std::log2(t.hz/700.),220.f-15.f*(float)t.pitch/24.f};
        Colour cc[]={sky,gold,lilac};
        for (int lane=0;lane<3;++lane)
        {
            if (lane==1 && !p[8]) continue;
            const float y=yy[lane];
            g.setColour (cc[lane].withAlpha (.58f));
            if (i) g.drawLine (lastX,lastY[lane],x,y,1.4f);
            g.setColour (cc[lane]); g.fillEllipse (x-3,y-3,6,6);
            lastY[lane]=y;
        }
        lastX=x;
        if (i==closestTap) { g.setColour (ink.withAlpha (.75f)); g.drawVerticalLine ((int)x,81,237); }
    }
    txt (closestTap<0 ? String::fromUTF8 ("Osoita hanaa nähdäksesi arvot") : "Hana "+String(closestTap+1)+"   /   "+ms(map.taps[(size_t)closestTap].time),305,55,268,22,muted);
    card ({748,50,320,210},look.panel);
    txt ("A    /    MAKRO    /    B",762,55,280,22,headingColour,13,true);
    txt (rainMacro ? String::fromUTF8 ("◆  Makro ohjaa merkittyjä säätimiä") : String::fromUTF8 ("Säätimet ovat käsiohjauksessa"),762,211,296,20,look.ink);
    txt (rainMacro ? String::fromUTF8 ("Poista makro käytöstä säätääksesi niitä.") : "Tallenna nykyiset asetukset tilaan A tai B.",762,231,296,20,look.dim);
    for (size_t i=0;i<25;++i)
    {
        auto& c=*algoCtrls[i];
        if (!c.main()->isVisible() && (c.combo || c.toggle))
        {
            auto b=c.main()->getBounds();
            txt (c.combo ? choice((int)i) : String::fromUTF8 ("MIDI-sävel  ")+(p[i] ? "On" : "Ei"),b.getX(),b.getY(),b.getWidth(),b.getHeight(),headingColour,14,true,Justification::centred);
        }
    }
    card ({748,382,320,106},look.panel);
    if (closestTap>=0)
    {
        const auto& t=map.taps[(size_t)closestTap];
        txt ("HANA  "+String (closestTap+1)+"    /    "+ms(t.time),762,386,286,23,headingColour,14,true);
        txt ("Taso  "+String(t.level*100,0)+" %      Stereo  "+String(std::abs(t.pan)*100,0)+" % "+(t.pan<0?"L":"R"),762,414,290,24,look.ink);
        txt ((p[8]? hz(t.hz) : String("Suodin ohi"))+String::fromUTF8 ("      Sävel  ")+String(t.pitch,2)+" st",762,442,290,24,look.ink);
    }
    else
    {
        String heading="HANOJEN LUKEMINEN";
        String tip=String::fromUTF8 ("Aika kulkee vasemmalta oikealle. Korkea palkki soi kovempaa. Sinisellä rivillä yläreuna on vasen, alareuna oikea. Osoita säädintä saadaksesi ohjeen.");
        if (rainFocus>=0)
        {
            const auto& s=(rainFocus<25 ? algoCtrls[(size_t)rainFocus] : globals[(size_t)(rainFocus-25)])->spec;
            heading=String::fromUTF8 (s.name.c_str()).toUpperCase();
            tip=String::fromUTF8 (s.tip.c_str());
        }
        txt (heading,762,386,290,21,light ? look.accent : lilac,13,true);
        g.setColour (look.ink); g.setFont (FontOptions (14.f));
        g.drawFittedText (tip,762,410,290,70,Justification::topLeft,4);
    }
    card ({748,610,320,106},look.panel);
    txt ("SIGNAALITIE",762,615,165,20,light ? look.accent : sky,12,true);
    // Relative return gain per pass, before feedback tone and soft clipping.
    if (!p[29])
    {
        float gain=1.f;
        for (int i=0;i<8;++i)
        {
            const float h=jmin (18.f,12.f*gain);
            g.setColour (light ? look.accent : gold);
            g.fillRect (948.f+13.f*i,633.f-h,8.f,h);
            gain*=p[5];
        }
    }
    txt (p[29] ? String::fromUTF8 ("Jäädytys   /   tulo suljettu") :
         (p[17]==2 ? String::fromUTF8 ("Kampa  →  Viive  →  Ulos") : p[17]==1 ? String::fromUTF8 ("Viive + Kampa  →  Ulos") : String::fromUTF8 ("Viive  →  Ulos    /    Kampa ohi")),762,637,292,25,look.ink,16,true);
    txt ("Paluu  "+String(p[5]*100.f,0)+" %    /    "+String(p[7],1)+" st kierroksella",762,668,290,19,light ? look.accent : gold);
    txt (p[5]>1 ? "Yli 100 % kasvattaa toistoja" : "Viimeinen hana palaa alkuun",762,688,290,18,look.dim);
}
