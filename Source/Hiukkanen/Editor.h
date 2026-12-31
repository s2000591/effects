#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_dsp/juce_dsp.h>
#include "Engine.h"

namespace hiu {
using namespace juce;
using Tree = AudioProcessorValueTreeState;
inline Colour ink(unsigned rgb) { return Colour(0xff000000u|rgb); }
inline Colour tint(int i) {
    constexpr unsigned swatches[]={0x70e2cc,0xf5af69,0x88acff,0xe29deb};
    return ink(swatches[i]);
}
inline String id(int n) { return "p"+String(n); }

struct Skin : LookAndFeel_V4 {
    Skin(){
        setColour(TextButton::buttonColourId,ink(0x243137));
        setColour(TextButton::buttonOnColourId,ink(0x285b56));
        setColour(TextButton::textColourOffId,ink(0xd0dadd));
        setColour(TextButton::textColourOnId,ink(0xe0fff8));
        setColour(ComboBox::backgroundColourId,ink(0x1b262d));
        setColour(ComboBox::outlineColourId,ink(0x3c5057));
        setColour(PopupMenu::backgroundColourId,ink(0x1b262d));
        setColour(Slider::textBoxOutlineColourId,Colours::transparentBlack);
    }
    void drawRotarySlider(Graphics& g,int x,int y,int w,int h,float pos,
                          float start,float end,Slider& slider) override {
        const float cx=x+w*.5f,cy=y+h*.5f,r=.5f*std::min(w,h)-3;
        const float a=start+pos*(end-start);
        auto accent=slider.findColour(Slider::rotarySliderFillColourId);
        auto arc=[&](float stop,Colour colour) {
            Path path;
            path.addCentredArc(cx,cy,r,r,0,start,stop,true);
            g.setColour(colour);
            g.strokePath(path,PathStrokeType(2.5f,PathStrokeType::curved,PathStrokeType::rounded));
        };
        arc(end,ink(0x39464d)); arc(a,accent);
        float b=r-4;
        g.setColour(ink(0x080e11)); g.fillEllipse(cx-b,cy-b+2,2*b,2*b);
        g.setGradientFill(ColourGradient(ink(0x536069),cx-b,cy-b,ink(0x1b2329),cx+b,cy+b,false));
        g.fillEllipse(cx-b,cy-b,2*b,2*b);
        g.setColour(ink(0xf1ffff));
        g.drawLine(cx+std::sin(a)*b*.48f,cy-std::cos(a)*b*.48f,
                   cx+std::sin(a)*(b-2),cy-std::cos(a)*(b-2),2);
    }
};

class Editor final : public AudioProcessorEditor, private Timer {
    Tree& tree;
    DisplayPort& port;
    Display frame;
    Skin skin;
    int selected=0, drag=-1;
    bool focus=false;
    Rectangle<int> buffer,field;
    std::array<TextButton,4> tabs;
    TextButton freeze{"FREEZE"}, expand{"Expand"};
    ComboBox view,fps,rule,patch;
    struct Channel {
        TextButton power{"On"},midi{"MIDI chord"};
        ComboBox mode;
        std::array<Slider,7> knobs;
    };
    std::array<Channel,4> channels;
    std::array<Slider,4> common;
    std::array<Slider,11> weather;
    TextButton life{"LIFE"};
    TextButton collide{"COLLIDE"};
    Slider bond,charge,magnet;
    TextButton cycle{"CYCLE  16 s"};
    struct Pick {Point<float> pt; int head;};
    std::array<Pick,256> picks{};
    int pickCount=0;
    float zoom=1,tilt=0,origin=0;
    bool turning=false;
    Rectangle<int> skyArea() const { return field.reduced(17,27).withTrimmedBottom(58); }
    void weatherLayout(){
        bool visible=view.getSelectedId()==5;
        int cell=(field.getWidth()-24)/4;
        charge.setVisible(visible);magnet.setVisible(visible);
        int half=(field.getWidth()-424)/2;
        charge.setBounds(field.getX()+365,field.getBottom()-84,half-65,23);
        magnet.setBounds(field.getX()+365+half,field.getBottom()-84,half-65,23);
        collide.setVisible(visible);bond.setVisible(visible);
        collide.setBounds(field.getX()+10,field.getBottom()-84,88,23);
        bond.setBounds(field.getX()+155,field.getBottom()-84,142,23);
        cycle.setVisible(visible);
        cycle.setBounds(field.getRight()-118,field.getBottom()-84,108,23);
        for(int i=0;i<11;++i){
            weather[i].setVisible(visible && (i>=4 || i==selected));
            weather[i].setBounds(field.getX()+65+(std::max(0,i-3)%4)*cell,field.getBottom()-(i<7?59:31),cell-55,26);
        }
    }
    std::vector<std::unique_ptr<Tree::SliderAttachment>> sliders;
    std::vector<std::unique_ptr<Tree::ButtonAttachment>> buttons;
    std::vector<std::unique_ptr<Tree::ComboBoxAttachment>> menus;
    dsp::FFT fft{11};
    dsp::WindowingFunction<float> window{2048,dsp::WindowingFunction<float>::hann};
    std::array<float,4096> bins{};
    Image waterfall{Image::RGB,640,192,true};
    int column=0;
    float value(int n) const { return tree.getRawParameterValue(id(n))->load(); }
    int base() const { return 6+selected*10; }
    void action(int n,float v) {
        auto* p=tree.getParameter(id(n));
        p->beginChangeGesture();
        p->setValueNotifyingHost(p->convertTo0to1(v));
        p->endChangeGesture();
    }
    void button(TextButton& b,int n) {
        addAndMakeVisible(b); b.setClickingTogglesState(true);
        buttons.push_back(std::make_unique<Tree::ButtonAttachment>(tree,id(n),b));
    }
    void menu(ComboBox& b,int n) {
        addAndMakeVisible(b);
        b.addItemList(tree.getParameter(id(n))->getAllValueStrings(),1);
        menus.push_back(std::make_unique<Tree::ComboBoxAttachment>(tree,id(n),b));
    }
    void knob(Slider& s,int n,Colour colour,const String& unit) {
        addAndMakeVisible(s);
        s.setName(tree.getParameter(id(n))->getName(64));
        s.setSliderStyle(Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle(Slider::TextBoxBelow,false,78,19);
        s.setColour(Slider::rotarySliderFillColourId,colour);
        s.setColour(Slider::textBoxTextColourId,colour);
        sliders.push_back(std::make_unique<Tree::SliderAttachment>(tree,id(n),s));
        s.setNumDecimalPlacesToDisplay(2);
        s.setTextValueSuffix(unit);
    }
    void sync() {
        for(auto* s:{&bond,&charge,&magnet})s->setEnabled(value(58)>.5f);
        for(int i=0;i<4;i++){
            int n=6+i*10;
            tabs[i].setButtonText(String::charToString(juce_wchar('A'+i))+"    "+
                tree.getParameter(id(n+2))->getCurrentValueAsText()+
                (value(n)>.5f?"    "+String(value(n+6),1)+" st":"    OFF"));
            tabs[i].setColour(TextButton::buttonColourId,i==selected?tint(i).darker(.8f):ink(0x1d282e));
            tabs[i].setColour(TextButton::textColourOffId,i==selected?Colours::white:tint(i));
        }
    }
    void choose(int i) {
        selected=i;
        for(int j=0;j<4;j++){
            auto& c=channels[j];
            bool show=j==i&&!focus;
            c.power.setVisible(show); c.midi.setVisible(show); c.mode.setVisible(show);
            for(auto& k:c.knobs) k.setVisible(show);
            tabs[j].setVisible(!focus);
        }
        for(auto& k:common) k.setVisible(!focus);
        rule.setVisible(!focus);
        sync(); resized(); repaint();
    }
    void factory(int index) {
        if(index<0) return;
        // age, length, density, tuning, reverse probability, spread, gain
        static constexpr float bank[][4][7]={
          {{2.5f,340,50,0,.1f,.75f,.40f},{7,260,32,12,.24f,.85f,.28f},
           {14,480,22,-12,.3f,.55f,.26f},{20,190,20,7,.6f,.9f,.2f}},
          {{.8f,590,34,0,.06f,.4f,.35f},{1,540,24,7,.3f,.65f,.26f},
           {1.5f,490,24,12,.45f,.95f,.2f},{2,520,19,-12,.28f,.58f,.24f}},
          {{3,270,54,0,.1f,.86f,.45f},{6,250,40,7,.15f,.6f,.4f},
           {10,230,30,-5,.5f,.75f,.36f},{14,310,48,12,.66f,1,.3f}},
          {{1,93,64,-12,0,.6f,.5f},{.4f,130,44,0,.2f,.85f,.5f},
           {2,211,52,5,.5f,.4f,.45f},{3,80,40,19,.9f,1,.4f}}
        };
        constexpr int modes[][4]={{0,0,0,4},{0,0,0,0},{4,3,4,4},{1,2,1,3}};
        if(index==4) {
            for(int j=0;j<63;j++){
                auto* p=tree.getParameter(id(j));
                action(j,p->convertFrom0to1(p->getDefaultValue()));
            }
        } else {
            for(int i=0;i<4;i++){
                int n=6+10*i;
                action(n,i<3||index!=0); action(n+1,0); action(n+2,float(modes[index][i]));
                for(int j=0;j<7;j++) action(n+3+j,bank[index][i][j]);
            }
            action(0,.65f); action(2,.18f); action(4,index==2?.15f:0.f); action(5,1);
        }
        view.setSelectedId(index==2?4:1,dontSendNotification);
        patch.setSelectedId(0,dontSendNotification);
        choose(0);
    }
    std::array<float,8> bands{};
    float rotation=0.f;
    Image mist;
    void analyse() {
        bins.fill(0);
        std::copy(frame.output.begin(),frame.output.end(),bins.begin());
        window.multiplyWithWindowingTable(bins.data(),2048);
        fft.performFrequencyOnlyForwardTransform(bins.data(),true);
    }
    void spectrum() {
        for(int y=0;y<192;y++){
            float freq=40.f*std::pow(500.f,float(191-y)/191);
            int k=int(std::round(freq*2048/frame.sampleRate));
            float a=k<=1024?std::clamp(1.f+Decibels::gainToDecibels(bins[std::max(1,k)]/1024.f,-90.f)/90.f,0.f,1.f):0.f;
            waterfall.setPixelAt(column,y,ink(0x081117).interpolatedWith(ink(0x309b9b),std::min(1.f,a*1.6f))
                                  .interpolatedWith(ink(0xffcf82),std::max(0.f,a*2.5f-1.5f)));
        }
        column=(column+1)%640;
    }
    void timerCallback() override {
        if(isShowing()) refreshDisplay();
    }
public:
    unsigned born() const { return frame.births; }
    unsigned arcCount() const { return frame.discharges; }
    bool hasGrains() const { return frame.count>0; }
    void refreshDisplay() {
        if(port.poll(frame)){
            const int v=view.getSelectedId();
            if(v==2 || v==5) analyse();
            if(v==2) spectrum();
            if(v==5){
                float dt=1.f/float(15<<std::clamp(fps.getSelectedId()-1,0,2));
                if(!turning) rotation=std::fmod(rotation+.18f*dt,MathConstants<float>::twoPi);
                std::array<float,8> power{};
                for(int k=1;k<=1024;++k){
                    float hz=k*frame.sampleRate/2048.f;
                    int j=std::clamp(int(std::log2(std::max(1.f,hz/60.f))),0,7);
                    power[j]+=bins[k]*bins[k];
                }
                for(int j=0;j<8;++j){
                    float level=std::clamp(1.f+Decibels::gainToDecibels(std::sqrt(power[j])/1024.f,-66.f)/66.f,0.f,1.f);
                    bands[j]+=(level-bands[j])*(1.f-std::exp(-dt*(level>bands[j]?16.f:4.f)));
                }
            }
        }
        sync(); repaint();
    }
private:
    static void label(Graphics& g,String text,Rectangle<int> r,Colour c,int alignment=Justification::centred,float size=12.f) {
        g.setColour(c); g.setFont(size);
        g.drawText(text,r,alignment,true);
    }
    void nebula(Graphics& g,Rectangle<int> area){
        Graphics::ScopedSaveState guard(g);
        g.reduceClipRegion(area);
        const int w=std::min(1240,area.getWidth()), h=std::min(740,area.getHeight());
        if(w<2 || h<2) return;
        g.setColour(ink(0x050913));g.fillRect(area);
        pickCount=0;
        if(!frame.count){
            label(g,"Waiting for grains",area,ink(0x9eb7c9),Justification::centred,15);
            return;
        }
        // Each live grain has one core. Dust is a deterministic visual trace,
        // never fed back to the processor. Cap its total cost at high densities.
        struct Core {float x,y,z,light; int head,kind,bond;float hit;int sign,slot,peer,generation,role,follow;float hunt;};
        std::array<Core,256> cores{};
        int count=0;
        if(mist.getWidth()!=w || mist.getHeight()!=h)
            mist=Image(Image::RGB,w,h,true,SoftwareImageType());
        mist.clear(mist.getBounds(),ink(0x050913));
        const int samples=std::clamp(32000/frame.count,120,1050);
        const float turn=MathConstants<float>::twoPi;
        float ca=std::cos(rotation),sa=std::sin(rotation);
        float ct=std::cos(tilt),st=std::sin(tilt);
        {
            Image::BitmapData map(mist,Image::BitmapData::readWrite);
            for(int i=0;i<frame.count;++i){
                const auto& d=frame.dots[i];
                float amp=std::min(1.f,1.9f*std::sqrt(std::max(0.f,d.level)));
                if(amp<.015f)continue;
                auto colour=tint(d.head);
                float pitch=std::clamp(std::log2(std::abs(d.speed)),-2.f,2.f);
                float sign=d.speed<0?-1.f:1.f;
                // Seed only from properties that stay fixed for a grain's life.
                uint32_t seed=uint32_t((d.speed>0?1.f:2.f)*100003.f+d.duration*821.f)+7919u*(d.head+1);
                auto noise=[&](){seed=1664525u*seed+1013904223u;return float(seed>>8)/16777216.f-.5f;};
                for(int k=0;k<=samples;k++){
                    int band=k%8;
                    float t=k?std::min(d.progress,(noise()+.5f)*(.18f+.65f*d.duration)):0.f;
                    float age=d.progress-t;
                    float phase=turn*(age*.8f*sign+.235f*d.head)+.7f*d.pan;
                    float spread=k?(.023f+.15f*t+.065f*bands[band]):0.f;
                    float radius=.17f+.47f*age+.16f*bands[1]+.06f*pitch;
                    float x=radius*std::cos(phase)+spread*(noise()+noise());
                    float z=radius*std::sin(phase)+spread*(noise()+noise());
                    float y=.17f*pitch+.16f*std::sin(phase*2+rotation)+.19f*d.pan
                            +spread*(noise()+noise())+(k?(band-3.5f)*.052f*bands[band]:0.f);
                    float z1=sa*x+ca*z;
                    y+=.22f*frame.moisture[d.head];
                    float depth=st*y+ct*z1;
                    y=ct*y-st*z1;
                    float scale=1.f/(1.f-.26f*depth);
                    float u=(ca*x-sa*z)*scale;
                    float px=.5f+zoom*(.38f*u+.12f*d.pan+.15f*frame.offset[d.head]);
                    float py=.5f+zoom*.44f*(y-.36f*depth+.18f*u)*scale;
                    float ice=std::min(1.f,1.55f*frame.ice[d.head]);
                    if(!d.kind && ice>0){
                        // Anchor each frozen strand in the same crystal lattice.
                        float az=turn*(.25f*d.head+.09f);
                        float q=d.pan*3.141593f;
                        float ax=.5f+zoom*(.23f*std::cos(az)+.085f*std::sin(q)+.06f*spread*noise());
                        float ay=.5f+zoom*(.18f*std::sin(az)+.13f*std::cos(3*q)+.15f*spread*noise());
                        px+=ice*(ax-px);py+=ice*(ay-py);
                    }
                    if(d.kind==1) py-=age*.46f;
                    if(d.kind>=2) px+=d.pan*age*.25f;
                    if(!d.kind && frame.contact>.001f){
                        float contact=frame.contact*(1-ice);
                        float xc=.5f+zoom*(.39f*d.x+.07f*frame.offset[d.head]+spread*noise()*.3f*(k>0));
                        float yc=.5f+zoom*(.44f*d.y+.15f*spread*noise()*(k>0));
                        px+=contact*(xc-px);py+=contact*(yc-py);
                    }
                    if(frame.gravity>0){
                        float pull=frame.gravity*age, angle=pull*4.5f;
                        float ux=px-.5f,uy=py-.5f;
                        px=.5f+(1-.94f*pull)*(ux*std::cos(angle)-uy*std::sin(angle));
                        py=.5f+(1-.94f*pull)*(uy*std::cos(angle)+ux*std::sin(angle));
                    }
                    if(!k){
                        cores[count++]={px,py,depth,amp,d.head,d.kind,d.bond,d.hit,d.sign,d.slot,d.peer,d.generation,d.role,d.follow,d.hunt};
                        continue;
                    }
                    int ix=int(px*w),iy=int(py*h);
                    if(ix<0||ix>=w||iy<0||iy>=h) continue;
                    float intensity=amp*(.035f+.32f*bands[band])*scale*(1.f-.9f*t);
                    auto* pixel=reinterpret_cast<PixelRGB*>(map.getPixelPointer(ix,iy));
                    auto add=[&](int a,int b){return uint8_t(std::min(255,a+int(b*intensity)));};
                    pixel->setARGB(255,add(pixel->getRed(),colour.getRed()),
                                        add(pixel->getGreen(),colour.getGreen()),
                                        add(pixel->getBlue(),colour.getBlue()));
                }
            }
        }
        g.drawImage(mist,area.toFloat());
        std::sort(cores.begin(),cores.begin()+count,[](const Core& a,const Core& b){return a.z<b.z;});
        std::array<int,256> visible{};
        for(int j=0;j<count;j++) if(cores[j].sign || cores[j].role)visible[cores[j].slot]=j+1;
        auto at=[&](const Core& c){return Point<float>(area.getX()+area.getWidth()*c.x,area.getY()+area.getHeight()*c.y);};
        for(int j=0;j<count;j++){
            const auto& c=cores[j];
            if(c.follow>=0 && visible[c.follow]){
                auto p=at(c),q=at(cores[visible[c.follow]-1]);
                g.setColour(ink(c.role==2?0xff7357:0x9fe5ec).withAlpha(c.role==2?.82f:.23f));
                g.drawLine(p.x,p.y,q.x,q.y,c.role==2?1.6f:1.f);
            }
            if(c.peer<0 || !visible[c.peer] || c.bond>=0)continue;
            const auto& a=cores[visible[c.peer]-1];
            if(a.bond>=0)continue;
            auto p=at(c),q=at(a);
            bool attract=c.sign!=a.sign;
            g.setColour(ink(attract?0x60ffe5:0xff9f58).withAlpha(.68f*std::min(c.light,a.light)));
            g.drawLine(p.x,p.y,q.x,q.y,1.35f);
            float len=p.getDistanceFrom(q);
            if(len<25)continue;
            auto v=(q-p)/len;
            for(float dir:{-1.f,1.f}){
                auto tip=(p+q)*.5f+v*(dir*(attract?2.f:8.f));
                auto tail=tip+v*(dir*(attract?5.f:-5.f));
                for(float h:{-3.f,3.f})g.drawLine(tip.x,tip.y,tail.x-h*v.y,tail.y+h*v.x,1.25f);
            }
        }
        Point<float> centres[4]{};
        std::array<Point<float>,128> beads{};
        std::array<int,128> masses{};
        for(int i=0;i<count;++i){
            auto c=cores[i];
            if(c.bond<0)continue;
            beads[c.bond]+=Point<float>(area.getX()+area.getWidth()*c.x,area.getY()+area.getHeight()*c.y);
            ++masses[c.bond];
        }
        for(int j=0;j<128;j++) if(masses[j]>1){
            auto p=beads[j]/float(masses[j]);
            float r=10.f*std::sqrt(float(masses[j]))*std::sqrt(zoom);
            ColourGradient glass(ink(0xa6f6ff).withAlpha(.46f),p.x-r*.4f,p.y-r*.45f,
                                 ink(0x2357ab).withAlpha(.18f),p.x+r,p.y+r,true);
            g.setGradientFill(glass);g.fillEllipse(p.x-r,p.y-r,2*r,2*r);
            g.setColour(ink(0x8cddff).withAlpha(.83f));g.drawEllipse(p.x-r,p.y-r,2*r,2*r,1.3f);
            g.setColour(ink(0xf6ffff));g.fillEllipse(p.x-.54f*r,p.y-.72f*r,r*.37f,r*.2f);
        }
        float weights[4]{};
        for(int i=0;i<count;++i){
            auto c=cores[i];
            float x=area.getX()+area.getWidth()*c.x,y=area.getY()+area.getHeight()*c.y;
            float size=(1.f+.49f*c.z)*(.8f+.38f*c.light);
            float r=3.1f*size, halo=r*17;
            picks[pickCount++]={{x,y},c.head};
            centres[c.head]+=Point<float>(x,y)*c.light;
            weights[c.head]+=c.light;
            auto col=tint(c.head).interpolatedWith(ink(0x5bcfff),.45f*frame.moisture[c.head]);
            if(c.role==2)col=ink(0xff714b);
            if(c.generation)col=ink(0xc9ff76);
            if(c.kind)col=ink(c.kind==1?0xadffed:0xffe6a3);
            ColourGradient glow(col.withAlpha(.86f*c.light),x,y,col.withAlpha(0.f),x+halo,y,true);
            glow.addColour(.12,col.withAlpha(.39f*c.light));
            glow.addColour(.38,col.withAlpha(.115f*c.light));
            g.setGradientFill(glow);g.fillEllipse(x-halo,y-halo,2*halo,2*halo);
            g.setColour(col.interpolatedWith(Colours::white,.68f).withAlpha(c.light));
            g.fillEllipse(x-r,y-r,2*r,2*r);
            if(c.role==2){
                float a=9.f+7*c.hunt;
                Path hunter;
                hunter.addTriangle(x,y-a,x+.91f*a,y+.68f*a,x-.91f*a,y+.68f*a);
                g.setColour(ink(0xff8563).withAlpha(.45f+.55f*c.light));
                g.strokePath(hunter,PathStrokeType(1.7f));
            }else if(c.generation){
                g.setColour(ink(0xcfff82).withAlpha(.55f+.45f*c.light));
                float a=5+c.generation*2.f;
                g.drawEllipse(x-a,y-a,2*a,2*a,1.4f);
            }
            if(c.sign && c.light>.25f && c.bond<0){
                float sx=x+7,sy=y-8;
                g.setColour(ink(0x05121e).withAlpha(.88f));
                g.fillEllipse(sx-5,sy-5,10,10);
                g.setColour(ink(c.sign>0?0xffbd83:0x9feaff));
                g.drawLine(sx-3,sy,sx+3,sy,1.4f);
                if(c.sign>0)g.drawLine(sx,sy-3,sx,sy+3,1.4f);
            }
            if(c.hit>.02f && c.bond<0){
                float pulse=5+(1-c.hit)*18;
                g.setColour(ink(0xffcb76).withAlpha(c.hit*.82f));
                g.drawEllipse(x-pulse,y-pulse,pulse*2,pulse*2,1.3f);
            }
            if(c.kind==1){
                g.setGradientFill(ColourGradient(col.withAlpha(c.light),x,y,col.withAlpha(0.f),x,y+32,false));
                g.drawLine(x,y,x-5,y+32,2.f);
            }
            if(!c.kind && frame.ice[c.head]>.02f){
                g.setColour(ink(0xc0f4ff).withAlpha(c.light*std::min(1.f,frame.ice[c.head]*1.7f)));
                for(int j=0;j<6;++j){
                    float a=turn*j/6,dx=std::cos(a),dy=std::sin(a);
                    g.drawLine(x,y,x+12*dx,y+12*dy,1.2f);
                    for(int sign:{-1,1})
                        g.drawLine(x+6*dx,y+6*dy,x+9*dx+sign*3*dy,y+9*dy-sign*3*dx,1.f);
                }
            }
            if(frame.moisture[c.head]>.02f){
                g.setColour(ink(0x95eaff).withAlpha(.8f*frame.moisture[c.head]*c.light));
                g.drawEllipse(x-r-3,y-r-3,2*r+6,2*r+6,1.f);
            }
        }
        if(frame.gravity>.01f){
            float x=area.getCentreX(),y=area.getCentreY(),r=frame.gravity*std::min(48.f,h*.22f);
            g.setColour(ink(0xf0b073).withAlpha(frame.gravity*.76f));
            for(int j=0;j<5;j++)g.drawEllipse(x-r*(1.2f+j*.14f),y-r*.37f,r*(2.4f+j*.28f),r*.74f,1.f);
            g.setColour(ink(0x03020b));g.fillEllipse(x-r,y-r,2*r,2*r);
            g.setColour(ink(0xffdf98));g.drawEllipse(x-r,y-r,2*r,2*r,1.5f);
        }
        for(int j=0;j<4;j++) if(frame.flash[j]>0 && weights[j]>0){
            auto p=centres[j]/weights[j];
            Path bolt;
            bolt.startNewSubPath(p.x-55,area.getY());
            for(int k=1;k<=12;k++){
                float t=k/12.f;
                bolt.lineTo(p.x-55*(1-t)+(k==12?0.f:14.f*std::sin(23.f*k+j)),
                    area.getY()+t*(p.y-area.getY()));
            }
            g.setColour(ink(0x949fff).withAlpha(frame.flash[j]*.32f));
            g.strokePath(bolt,PathStrokeType(7.f));
            g.setColour(ink(0xf4eeff).withAlpha(frame.flash[j]));
            g.strokePath(bolt,PathStrokeType(1.7f));
        }
        if(frame.arc.light>0){
            auto& arc=frame.arc;
            auto point=[&](float x,float y){return Point<float>(area.getCentreX()+zoom*.39f*x*area.getWidth(),
                                                 area.getCentreY()+zoom*.44f*y*area.getHeight());};
            auto p=point(arc.x,arc.y),q=point(arc.u,arc.v);
            Path spark;spark.startNewSubPath(p);
            for(int j=1;j<10;j++)spark.lineTo(p+(q-p)*(j*.1f)+Point<float>(4*std::sin(5.f*j),9*std::cos(2.f*j)));
            spark.lineTo(q);
            g.setColour(ink(0x829aff).withAlpha(.4f*arc.light));g.strokePath(spark,PathStrokeType(6.f));
            g.setColour(Colours::white.withAlpha(arc.light));g.strokePath(spark,PathStrokeType(1.7f));
        }
        for(const auto& drop:frame.drops){
            if(drop.time<0 || weights[drop.head]<=0) continue;
            auto p=centres[drop.head]/weights[drop.head];
            float x=p.x+drop.side*22,y=p.y;
            if(drop.time<.36f){
                float t=drop.time/.36f;
                float yy=area.getY()+(y-area.getY())*t*t;
                float xx=x-55*value(51)*(1-t);
                g.setGradientFill(ColourGradient(ink(0xc3f7ff),xx,yy,ink(0x58abff).withAlpha(0.f),xx-8*value(51),yy-44,true));
                g.drawLine(xx,yy,xx-8*value(51),yy-44,2);
                g.fillEllipse(xx-2.4f,yy-3.5f,4.8f,7);
            }else{
                float t=(drop.time-.36f)/.62f,r=6+100*t;
                g.setColour(ink(0x93e2ff).withAlpha(.8f*(1-t)));
                g.drawEllipse(x-r,y-.34f*r,2*r,.68f*r,1.5f);
                for(int j=0;j<12;++j){
                    float a=turn*j/12.f;
                    g.fillEllipse(x+r*std::cos(a),y+.34f*r*std::sin(a)-130*t*(1-t),2.6f,2.6f);
                }
            }
        }
    }
    void waveform(Graphics& g) {
        int x=buffer.getX(), y=buffer.getY(), w=buffer.getWidth();
        g.setColour(ink(0x10232a));
        auto filled=buffer.withLeft(x+w-int(std::min(1.f,frame.seconds/30)*w));
        g.fillRect(filled);
        for(int j=0;j<1200;j++){
            float a=std::min(1.f,std::sqrt(frame.peaks[j]))*32;
            g.setColour(ink(0x537989)); g.drawVerticalLine(x+j*w/1200,y+43-a,y+43+a);
        }
        for(int i=0;i<=6;i++){
            int px=x+w*i/6;
            g.setColour(ink(0x324149));g.drawVerticalLine(px,float(y),float(y+76));
            label(g,i==6?"NOW":String(5*i-30)+" s",{std::clamp(px-20,x,x+w-40),y+75,40,16},ink(0x98aeb7));
        }
        for(int i=0;i<frame.count;i++){
            auto& d=frame.dots[i];
            g.setColour(tint(d.head).withAlpha(.62f));
            g.fillRect(x+int(w*(1-d.age/30)),y+69,2,5);
        }
        for(int j=1;j<=4;j++){
            int i=(selected+j)%4, n=6+i*10;
            int px=x+int(w*(1-value(n+3)/30));
            auto colour=tint(i).withAlpha(value(n)>.5f||selected==i?1.f:.42f);
            g.setColour(colour); g.fillRect(px,y,i==selected?2:1,72);
            Rectangle<int> box(std::clamp(px-9,x,x+w-18),y+i*17,18,16);
            g.fillRoundedRectangle(box.toFloat(),3);
            label(g,String::charToString(juce_wchar('A'+i)),box,ink(0x0b1417));
        }
    }
    void drawField(Graphics& g) {
        Graphics::ScopedSaveState save(g);
        g.reduceClipRegion(field);
        auto bounds=field.reduced(42,27);
        int x=bounds.getX(), y=bounds.getY(), w=bounds.getWidth(), h=bounds.getHeight();
        int cx=bounds.getCentreX(),cy=bounds.getCentreY();
        auto muted=ink(0x91aab3);
        int mode=view.getSelectedId();
        if(mode==5){
            nebula(g,skyArea());
            const char* names[]={"PAN","RAIN","WIND","DRY","TEMP","VAPOUR","BOLT","GRAVITY"};
            int cell=(field.getWidth()-24)/4;
            for(int j=0;j<8;j++) label(g,j?String(names[j]):String::charToString(juce_wchar('A'+selected))+" PAN",
                {field.getX()+7+(j%4)*cell,field.getBottom()-(j<4?59:31),58,26},j?muted:tint(selected));
            label(g,"BOND",{field.getX()+99,field.getBottom()-85,56,24},ink(0xa5dfff));
            int half=(field.getWidth()-424)/2;
            label(g,"CHARGE",{field.getX()+300,field.getBottom()-85,65,24},ink(0xffc28a));
            label(g,"FIELD",{field.getX()+300+half,field.getBottom()-85,65,24},ink(0x9feaff));
            auto info=value(58)>.5f?String(frame.clusters)+" DROPS   /   "+String(int(frame.impacts))+
                " CONTACTS   /   "+String(int(frame.splits))+" SPLITS":String("Drag to turn or pan    /    Wheel to zoom    /    Right-click to rain");
            int fx=field.getX()+25,fy=field.getY()+31;
            if(value(58)>.5f && (value(60)>0 || value(61)!=0)){
                label(g,"CHARGE  "+String(int(100*frame.potential))+"%    /    "+String(int(frame.discharges))+" ARCS",
                      {fx,fy,188,16},ink(0xbde3ff),Justification::centredLeft);
                g.setColour(ink(0x273945));g.fillRect(fx,fy+19,158,3);
                g.setColour(ink(0xbbafff));g.fillRect(fx,fy+19,int(158*frame.potential),3);
                label(g,"ATTRACT",{fx,fy+25,68,16},ink(0x60ffe5),Justification::centredLeft);
                label(g,"REPEL",{fx+82,fy+25,64,16},ink(0xff9f58),Justification::centredLeft);
            }
            if(value(62)>.5f){
                info=String(frame.hunters)+" HUNTERS    /    "+String(frame.young)+" YOUNG    /    "+String(int(frame.catches))+" CAUGHT";
                label(g,"HUNTERS",{field.getRight()-195,fy+17,80,16},ink(0xff8563));
                label(g,"YOUNG",{field.getRight()-115,fy+17,80,16},ink(0xcfff82));
            }
            label(g,info,{field.getRight()-363,fy,338,16},muted,Justification::centredRight);
            label(g,"WATER "+String(int(100*frame.moisture[selected]))+"%    ICE "+String(int(100*frame.ice[selected]))+
                  "%    TEMP "+String(frame.heat,2)+"    ZOOM "+String(zoom,1)+"x",
                  {field.getCentreX()-181,field.getY()+3,362,20},ink(0x90dfff));
            return;
        }
        if(mode==2) {
            int split=w*(640-column)/640;
            g.drawImage(waterfall,x,y,split,h,column,0,640-column,192);
            if(column) g.drawImage(waterfall,x+split,y,w-split,h,0,0,column,192);
            for(int j=0;j<4;j++) {
                int f=40*int(std::pow(8,j));
                label(g,String(f),{x-41,y+h-j*h/3-8,40,16},muted);
            }
            label(g,"OUTPUT   /   MONO SUM     |     2048 FFT     |     NEWEST AT RIGHT",
                  field.withTop(bounds.getBottom()),muted);
            return;
        }
        if(mode==4) {
            int m=int(value(base()+2));
            if(m<Cells) {
                label(g,"Select Cells or Weave on this head to follow the pattern",bounds,muted,Justification::centred,16);
                return;
            }
            auto n=frame.steps[selected];
            for(int row=0;row<16;row++) for(int col=0;col<32;col++){
                bool lit=frame.fabric[selected][row]&(1u<<col);
                Rectangle<int> thread(x+w*col/32,y+h*row/16,w*(col+1)/32-w*col/32,h*(row+1)/16-h*row/16);
                g.setColour(lit?tint(selected).interpolatedWith(ink(0xffcb89),.24f*(row%3)):ink(0x192a34));
                g.fillRoundedRectangle(thread.reduced(1).toFloat(),2);
                if(row==15&&n&&col==int((n-1)%32)){
                    g.setColour(Colours::white); g.drawRect(thread,2);
                }
            }
            label(g,"32 STEPS    /    LAST 16 ROWS    |    AFTER WEAR",field.withTop(bounds.getBottom()),muted);
            return;
        }
        bool orbit=mode==3;
        // Project concentric rings with a slight perspective tilt. The stereo
        // offset stays fixed along each grain's arc, including reverse playback.
        auto project=[=](int head,float phase,float pan){
            float r=.31f+.185f*head;
            float depth=-std::cos(phase)*r;
            float scale=1.f/(1.f-.19f*depth);
            float u=std::sin(phase)*r*scale;
            return Point<float>(cx+.52f*w*u,cy+h*(.456f*depth*scale-.065f+.095f*u+.048f*pan));
        };
        if(orbit) {
            ColourGradient sky(ink(0x15313e),float(cx),float(cy),ink(0x060b12),cx+w*.52f,float(cy),true);
            sky.addColour(.52,ink(0x0b1925));
            g.setGradientFill(sky);
            g.fillRoundedRectangle(bounds.expanded(18,0).toFloat(),5.f);
            for(int j=0;j<4;j++){
                auto col=tint(j);
                Path ring;
                for(int k=0;k<=128;k++){
                    auto p=project(j,MathConstants<float>::twoPi*k/128.f,0.f);
                    if(k==0) ring.startNewSubPath(p); else ring.lineTo(p);
                    if(k%4==0){
                        g.setColour(col.withAlpha(.42f));
                        g.fillEllipse(p.x-1,p.y-1,2,2);
                    }
                }
                g.setColour(col.withAlpha(.22f));
                g.strokePath(ring,PathStrokeType(1.f));
                auto p=project(j,MathConstants<float>::halfPi,0.f);
                label(g,String::charToString("ABCD"[j]),{int(p.x)+4,int(p.y)-24,18,16},col);
            }
        } else {
            for(int j=-2;j<=2;j++){
                int py=cy-j*h/4;
                g.setColour(ink(j?0x223139:0x42545b));g.fillRect(x,py,w,1);
                label(g,String(j*12),{x-38,py-8,34,16},muted);
            }
            for(int j=0;j<=8;j++){
                g.setColour(ink(j==4?0x42545b:0x1c2b31));
                g.fillRect(x+w*j/8,y,1,h);
            }
        }
        label(g,orbit?"RADIUS = HEAD     /     ANGLE = GRAIN AGE     /     DIRECTION = PLAYBACK":
              "L                                      STEREO   /   PITCH (st)                                      R",
              field.withTop(bounds.getBottom()),muted);
        std::array<int,256> order{};
        std::array<float,256> depth{};
        const float turn=MathConstants<float>::twoPi;
        for(int i=0;i<frame.count;++i){
            order[i]=i;
            if(orbit) depth[i]=-std::cos(turn*frame.dots[i].progress)*(.31f+.185f*frame.dots[i].head);
        }
        if(orbit) std::sort(order.begin(),order.begin()+frame.count,
                           [&](int a,int b){return depth[a]<depth[b];});
        Graphics::ScopedSaveState clip(g);
        g.reduceClipRegion(bounds.expanded(20,3));
        for(int n=0;n<frame.count;++n) {
            const int i=order[n];
            const auto& d=frame.dots[i];
            float glow=std::min(1.f,1.8f*std::sqrt(std::clamp(d.level,0.f,1.f)));
            if(glow<.015f) continue;
            float dir=d.speed>0?1.f:-1.f;
            float angle=dir*turn*d.progress;
            float pitch=std::clamp(12.f*std::log2(std::abs(d.speed)),-24.f,24.f);
            auto at=[&](float t){
                if(orbit) return project(d.head,angle-dir*t*std::min(turn*d.progress,.32f+1.6f*d.duration),d.pan);
                return Point<float>(cx+d.pan*w*.5f-dir*t*(12+135*d.duration),cy-pitch*h/48.f);
            };
            auto p=at(0.f), end=at(1.f);
            float size=1.f+.42f*depth[i];
            float light=glow*(.82f+.18f*depth[i]);
            auto col=tint(d.head);
            Path trail;
            trail.startNewSubPath(p);
            int steps=orbit?12:1;
            for(int k=1;k<=steps;k++) trail.lineTo(at(float(k)/steps));
            if(p.getDistanceFrom(end)>1.f){
                for(int layer=1;layer>=0;--layer){
                    g.setGradientFill(ColourGradient(col.withAlpha(light*(layer?.16f:.96f)),p.x,p.y,
                                                      col.withAlpha(0.f),end.x,end.y,false));
                    g.strokePath(trail,PathStrokeType(size*(layer?6.f:1.55f)));
                }
            }
            float r=size*(2.2f+glow*2.f), halo=r*5.5f;
            ColourGradient bloom(col.withAlpha(.82f*light),p.x,p.y,col.withAlpha(0.f),p.x+halo,p.y,true);
            bloom.addColour(.22,col.withAlpha(.34f*light));
            bloom.addColour(.56,col.withAlpha(.09f*light));
            g.setGradientFill(bloom);
            g.fillEllipse(p.x-halo,p.y-halo,2*halo,2*halo);
            g.setColour(col.interpolatedWith(Colours::white,.34f).withAlpha(light));
            g.fillEllipse(p.x-r,p.y-r,2*r,2*r);
            g.setColour(Colours::white.withAlpha(glow));
            g.fillEllipse(p.x-r*.52f,p.y-r*.52f,r*1.04f,r*1.04f);
        }
        if(!frame.count)
            label(g,frame.seconds<.01f?"Feed audio into the buffer before freezing":
                  value(base()+1)>.5f?"MIDI chord enabled  /  Hold a note":"Waiting for grains",
                  bounds,muted,Justification::centred,15);
    }
public:
    Editor(AudioProcessor& processor,Tree& v,DisplayPort& source)
        :AudioProcessorEditor(processor),tree(v),port(source) {
        setLookAndFeel(&skin);
        view.setComponentID("view"); patch.setComponentID("factory");
        addAndMakeVisible(view); view.addItemList({"Cloud","Spectrum","Orbit","Weave","Nebula"},1);
        view.setSelectedId(1,dontSendNotification);
        for(int i=0;i<2;++i){
            auto& s=i?magnet:charge;
            addAndMakeVisible(s);s.setComponentID(id(60+i));
            s.setSliderStyle(Slider::LinearHorizontal);
            s.setTextBoxStyle(Slider::TextBoxRight,false,51,20);
            s.setColour(Slider::trackColourId,ink(i?0x9feaff:0xffc28a));
            sliders.push_back(std::make_unique<Tree::SliderAttachment>(tree,id(60+i),s));
            s.setNumDecimalPlacesToDisplay(2);s.setDoubleClickReturnValue(true,0.);
        }
        button(life,62);life.setComponentID("life");
        life.onClick=[this]{if(life.getToggleState())view.setSelectedId(5,sendNotificationSync);};
        button(collide,58);collide.setComponentID("collide");
        addAndMakeVisible(bond);bond.setComponentID("bond");
        bond.setSliderStyle(Slider::LinearHorizontal);
        bond.setTextBoxStyle(Slider::TextBoxRight,false,60,20);
        bond.setColour(Slider::trackColourId,ink(0x7ad8ec));
        sliders.push_back(std::make_unique<Tree::SliderAttachment>(tree,id(59),bond));
        bond.setNumDecimalPlacesToDisplay(2);bond.setTextValueSuffix(" s");
        bond.setDoubleClickReturnValue(true,.18);
        button(cycle,57);cycle.setComponentID("cycle");
        for(int j=0;j<11;j++){
            auto& s=weather[j];
            addAndMakeVisible(s);
            s.setComponentID(id(46+j));
            s.setSliderStyle(Slider::LinearHorizontal);
            s.setTextBoxStyle(Slider::TextBoxRight,false,56,20);
            s.setColour(Slider::trackColourId,j<4?tint(j):ink(0x55badf));
            sliders.push_back(std::make_unique<Tree::SliderAttachment>(tree,id(46+j),s));
            s.setNumDecimalPlacesToDisplay(2);
            if(j==6) s.setTextValueSuffix(" s");
            s.setDoubleClickReturnValue(true,j==6?3.:0.);
        }
        view.onChange=[this]{weatherLayout();repaint();};
        addAndMakeVisible(fps); fps.addItemList({"15 fps","30 fps","60 fps"},1);
        fps.setSelectedId(2,dontSendNotification);
        fps.onChange=[this]{startTimerHz(15<<(fps.getSelectedId()-1));};
        addAndMakeVisible(expand); expand.setComponentID("expand");
        expand.onClick=[this]{focus=!focus;expand.setButtonText(focus?"Controls":"Expand");choose(selected);};
        addAndMakeVisible(patch);
        patch.setTextWhenNothingSelected("Load preset...");
        patch.addItemList({String::fromUTF8("Avaruuspöly"),String::fromUTF8("Jäätynyt kuoro"),"Persialainen matto","Konehuone","Init"},1);
        patch.onChange=[this]{factory(patch.getSelectedItemIndex());};
        button(freeze,1); menu(rule,5);
        int ids[]={0,2,3,4};
        for(int i=0;i<4;i++){
            knob(common[i],ids[i],ink(0xc5d7da),"");
            auto& c=channels[i]; int n=6+i*10;
            addAndMakeVisible(tabs[i]);
            tabs[i].onClick=[this,i]{choose(i);};
            button(c.power,n);button(c.midi,n+1);menu(c.mode,n+2);
            const char* units[]={" s"," ms",""," st","","",""};
            for(int j=0;j<7;j++) knob(c.knobs[j],n+3+j,tint(i),units[j]);
        }
        setResizable(true,true); setResizeLimits(940,680,2000,1500);
        setSize(1060,740);choose(0);port.poll(frame);startTimerHz(30);
    }
    ~Editor() override { stopTimer(); endDrag(); setLookAndFeel(nullptr); }
    void resized() override {
        int w=getWidth(),h=getHeight();
        life.setBounds(179,14,74,30);
        patch.setBounds(w-672,14,174,30);freeze.setBounds(w-486,14,104,30);
        view.setBounds(w-362,14,132,30);fps.setBounds(w-220,14,90,30);expand.setBounds(w-118,14,100,30);
        buffer={18,65,w-36,92};
        int top=h-258;
        field={18,166,w-36,(focus?h-18:top-10)-166};
        weatherLayout();
        if(focus)return;
        int cell=(w-36)/4;
        for(int i=0;i<4;i++){
            tabs[i].setBounds(18+i*cell,top,cell-5,34);
            auto& c=channels[i];
            c.power.setBounds(18,top+45,60,28);
            c.midi.setBounds(86,top+45,116,28);
            c.mode.setBounds(210,top+45,126,28);
            int k=(w-42)/11;
            for(int j=0;j<7;j++) c.knobs[j].setBounds(18+j*k,top+110,k,109);
            common[i].setBounds(24+(i+7)*k,top+110,k,109);
        }
        rule.setBounds(w-125,top+45,105,28);
    }
    void paint(Graphics& g) override {
        int w=getWidth(),h=getHeight();
        auto soft=ink(0x9eb1b9);
        g.fillAll(ink(0x141c21));
        label(g,"H I U K K A N E N",{18,10,212,29},ink(0xf1f6f7),Justification::centredLeft,21);
        label(g,"GRANULAR   /   04",{20,37,190,17},soft,Justification::centredLeft,10);
        for(auto r:{buffer,field}){
            g.setColour(ink(0x080f14));g.fillRoundedRectangle(r.toFloat(),5);
        }
        waveform(g);
        label(g,(value(1)>.5f?"FROZEN    ":"BUFFER    ")+String(frame.seconds,1)+" / 30 s",
              {32,field.getY()+3,240,20},tint(0),Justification::centredLeft);
        label(g,String(frame.count)+ " / 256 GRAINS     |     "+String(frame.bpm,1)+" BPM",
              {w-286,field.getY()+3,250,20},soft,Justification::centredRight);
        drawField(g);
        if(focus)return;
        int top=h-258,k=(w-42)/11;
        label(g,"CELL RULE",{w-222,top+45,90,28},soft);
        label(g,"HEAD "+String::charToString(juce_wchar('A'+selected))+"    /    "+
              String(value(base()+3),2)+" seconds back",{350,top+45,290,28},tint(selected),Justification::centredLeft);
        const char* names[]={"LOOKBACK","LENGTH","DENSITY","PITCH","REVERSE","SPREAD","LEVEL","MIX","FEEDBACK","MIDI ROOT","WEAR"};
        for(int j=0;j<11;j++) label(g,names[j],{18+j*k+(j>=7?6:0),top+89,k,21},j<7?tint(selected):soft);
        g.setColour(ink(0x35444b)); g.fillRect(20+7*k,top+86,1,135);
        int m=int(value(base()+2));
        String help=m==Cloud?String(value(base()+5),1)+" grains/s":
                    m==Attack?String("Trigger: input transients"):
                    String(std::max(1,int(std::round(value(base()+5)/4))))+" steps/beat";
        label(g,help+"     |     Drag in the buffer to move the selected head",
              {18,h-29,w-36,20},soft,Justification::centredLeft);
    }
    void mouseDown(const MouseEvent& e) override {
        if(view.getSelectedId()==5 && skyArea().contains(e.getPosition())){
            int hit=-1;
            float best=18;
            for(int i=0;i<pickCount;i++){
                float dist=picks[i].pt.getDistanceFrom(e.position);
                if(dist<best){best=dist;hit=picks[i].head;}
            }
            if(hit>=0) choose(hit);
            if(e.mods.isPopupMenu()){port.splash(selected);return;}
            if(hit<0){initialYaw=rotation;initialTilt=tilt;turning=true;return;}
            drag=46+hit;
            origin=value(drag);
            tree.getParameter(id(drag))->beginChangeGesture();
            return;
        }
        if(!buffer.contains(e.getPosition()))return;
        for(int i=0;i<4;i++){
            float x=buffer.getRight()-buffer.getWidth()*value(9+i*10)/30;
            if(std::abs(x-e.x)<10 && (e.y-buffer.getY())/17==i){choose(i);break;}
        }
        drag=base()+3;
        tree.getParameter(id(drag))->beginChangeGesture();
        mouseDrag(e);
    }
    void mouseDrag(const MouseEvent& e) override {
        if(turning){
            rotation=initialYaw+.009f*e.getDistanceFromDragStartX();
            tilt=std::clamp(initialTilt+.009f*e.getDistanceFromDragStartY(),-1.5f,1.5f);
            repaint();return;
        }
        if(drag<0)return;
        if(drag>=46){
            float pan=origin+3.f*e.getDistanceFromDragStartX()/field.getWidth();
            tree.getParameter(id(drag))->setValueNotifyingHost(std::clamp(.5f+.5f*pan,0.f,1.f));
            return;
        }
        tree.getParameter(id(drag))->setValueNotifyingHost(
            std::clamp(float(buffer.getRight()-e.x)/buffer.getWidth(),0.f,1.f));
    }
    float initialYaw=0,initialTilt=0;
    void mouseWheelMove(const MouseEvent& e,const MouseWheelDetails& wheel) override {
        if(view.getSelectedId()!=5 || !skyArea().contains(e.getPosition())) return;
        zoom=std::clamp(zoom*std::exp(wheel.deltaY),.5f,3.f);
        repaint();
    }
    void mouseDoubleClick(const MouseEvent& e) override {
        if(view.getSelectedId()==5 && skyArea().contains(e.getPosition())){
            zoom=1;tilt=rotation=0;repaint();
        }
    }
    void endDrag(){
        turning=false;
        if(drag>=0) tree.getParameter(id(drag))->endChangeGesture();
        drag=-1;
    }
    void mouseUp(const MouseEvent&) override {endDrag();}
};
}
