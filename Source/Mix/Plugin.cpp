#include "Detail.h"
#include "../Common/Scope.h"
#include "Bus.h"
#if MIX_KIND == 0
#include "Quick.h"
#endif

namespace mixbus {
using namespace juce;
using State=AudioProcessorValueTreeState;
constexpr int kind=MIX_KIND;
struct Def {const char* id;const char* label;float lo,hi,value;const char* unit;};
#if MIX_KIND == 0
constexpr Def defs[]={
    {"threshold","Kynnys",-60,0,-18," dB"},{"ratio","Suhde",1,20,3," : 1"},
    {"attack","Attack",.02f,100,12," ms"},{"release","Release",10,1500,140," ms"},
    {"knee","Pehmennys",0,24,6," dB"},{"hp","Tunnistus HP",0,400,0," Hz"},
    {"mix","Mix",0,100,100," %"},{"output","Ulos",-24,12,0," dB"}};
#elif MIX_KIND == 1
constexpr Def defs[]={{"width","Leveys",0,200,100," %"},{"bass","Mono alle",0,400,0," Hz"},
                      {"mode","Kuuntelu",0,2,0,""},{"output","Ulos",-24,12,0," dB"}};
#else
constexpr Def defs[]={{"input","Sisään",-12,24,0," dB"},{"limit","Katto",-18,0,-1," dB"},
                      {"release","Release",10,800,110," ms"}};
#endif
constexpr int num=int(sizeof(defs)/sizeof(Def));
constexpr Def quick[]={{"amount","Määrä",0,100,40," %"},{"speed","Nopeus",0,100,50," %"},{"character","Luonne",0,100,30," %"}};
static State::ParameterLayout makeParams(){
    State::ParameterLayout p;
    for(auto& d:defs){
        NormalisableRange<float> range(d.lo,d.hi,d.hi==2?1.f:String(d.id)=="attack"?.01f:.1f);
        if(String(d.id)=="attack"||String(d.id)=="release")range.setSkewForCentre(d.value);
        p.add(std::make_unique<AudioParameterFloat>(ParameterID{d.id,1},String::fromUTF8(d.label),range,d.value));
    }
    if(kind!=2)p.add(std::make_unique<AudioParameterBool>(ParameterID{"auto",1},"Auto Gain",kind==0));
    if(kind==0){
        StringArray names;
        for(auto& profile:profiles)names.add(String::fromUTF8(profile.name));
        p.add(std::make_unique<AudioParameterChoice>(ParameterID{"style",1},"Malli",names,0));
    }
    if(kind==0){
        p.add(std::make_unique<AudioParameterBool>(ParameterID{"easy",1},"Pika",false));
        for(auto& d:quick)p.add(std::make_unique<AudioParameterFloat>(ParameterID{d.id,1},String::fromUTF8(d.label),NormalisableRange<float>(0,100,.1f),d.value));
    }
    if(kind==0)p.add(std::make_unique<AudioParameterBool>(ParameterID{"sc",1},"Ulkoinen sivuketju",false));
    if(kind==2)p.add(std::make_unique<AudioParameterChoice>(ParameterID{"peakMode",1},"Mittaus",StringArray{String::fromUTF8("Näytehuippu"),"True peak 4x","True peak 8x"},0));
    return p;
}
struct Processor final:AudioProcessor {
    State state{*this,nullptr,"MixState",makeParams()};
    std::atomic<float>* raw[num]{};
    std::atomic<float>* automatic=nullptr;
    std::atomic<float>* selected=nullptr;
    int style()const{return selected?std::clamp(int(selected->load()),0,int(styleCount)-1):0;}
    void selectStyle(int index){
        if(!selected||index<0||index>=styleCount)return;
        auto& m=profiles[index];
        auto set=[this](const char* id,float x){
            auto* param=state.getParameter(id);
            param->beginChangeGesture();param->setValueNotifyingHost(param->convertTo0to1(x));param->endChangeGesture();
        };
        set("style",float(index));set("ratio",m.ratio);set("attack",m.attack);
        set("release",m.release);set("knee",m.knee);
    }
    Engine engine;
    std::atomic<float>* simple=nullptr;
    std::atomic<float>* params[3]{};
    bool easy()const{return simple&&simple->load()>.5f;}
#if MIX_KIND == 0
    Quick quickMode;
    bool wasQuick=false;
#endif
    scope::History plot;
    kfx::EffectTrace trace;
    std::atomic<float> meter{0},comp{0},peak{-120};
    std::atomic<bool> delta{false};
    std::atomic<float>* option=nullptr;
    Processor():AudioProcessor(BusesProperties().withInput("In",AudioChannelSet::stereo(),true)
#if MIX_KIND == 0
                                              .withInput("Sidechain",AudioChannelSet::stereo(),false)
#endif
                                              .withOutput("Out",AudioChannelSet::stereo(),true)){
        for(int i=0;i<num;i++)raw[i]=state.getRawParameterValue(defs[i].id);
        if(kind==0){
            simple=state.getRawParameterValue("easy");
            for(int i=0;i<3;i++)params[i]=state.getRawParameterValue(quick[i].id);
        }
        if(kind!=1)option=state.getRawParameterValue(kind==0?"sc":"peakMode");
        if(kind==0)selected=state.getRawParameterValue("style");
        if(kind!=2)automatic=state.getRawParameterValue("auto");
    }
    const String getName()const override{return JucePlugin_Name;}
    bool isBusesLayoutSupported(const BusesLayout& b)const override{
        if(kind==0&&(b.inputBuses.size()!=2||(!b.inputBuses[1].isDisabled()&&b.inputBuses[1]!=AudioChannelSet::mono()&&b.inputBuses[1]!=AudioChannelSet::stereo())))return false;
        auto set=b.getMainOutputChannelSet();
        return set==b.getMainInputChannelSet()&&(set==AudioChannelSet::stereo()||(kind!=1&&set==AudioChannelSet::mono()));
    }
    void prepareToPlay(double rate,int)override{
#if MIX_KIND == 0
        quickMode.prepare(rate);
        wasQuick=false;
#endif
        engine.prepare(rate);plot.prepare(rate);
#if MIX_KIND == 2
        dry.assign(engine.delay,{});
#endif
        if(kind==2)setLatencySamples(engine.delay);
    }
#if MIX_KIND == 2
    std::vector<kfx::inspect::Stereo> dry;
#endif
    void releaseResources()override{}
    void processBlock(AudioBuffer<float>& buffer,MidiBuffer&)override{render(buffer,false);}
#if MIX_KIND == 2
    using AudioProcessor::processBlockBypassed;
    void processBlockBypassed(AudioBuffer<float>& buffer,MidiBuffer&)override{render(buffer,true);}
#endif
    void render(AudioBuffer<float>& buffer,bool bypass){
        ScopedNoDenormals guard;
        Values v{};
        for(int i=0;i<num;i++)v[i]=raw[i]->load();
        engine.configure(v,kind,style());
        bool autoGain=automatic&&automatic->load()>.5f,diff=delta.load();
        auto* l=buffer.getWritePointer(0);
        auto* r=getMainBusNumInputChannels()>1?buffer.getWritePointer(1):l;
        if(kind==2)engine.tpMode=(int)option->load();
        int side=kind==0&&option->load()>.5f?getChannelCountOfBus(true,1):0;
        auto* sl=side?buffer.getReadPointer(getMainBusNumInputChannels()):nullptr;
        auto* srgt=side==2?buffer.getReadPointer(getMainBusNumInputChannels()+1):sl;
#if MIX_KIND == 0
        const bool fast=easy();
        if(fast){
            if(!wasQuick)quickMode.prepare(getSampleRate());
            quickMode.configure(params[0]->load()*.01f,params[1]->load()*.01f,
                                params[2]->load()*.01f,v[6]*.01f,amp(v[7]));
        }
        wasQuick=fast;
#endif
        trace.begin(l,r,buffer.getNumSamples(),sl);
        float maximum=0;
        for(int i=0;i<buffer.getNumSamples();i++){
            float a=l[i],b=r[i];
#if MIX_KIND == 2
            // The limiter delay holds post-trim audio. Keep raw input on the same clock.
            const auto delayed=dry[engine.pos];
            dry[engine.pos]={a,b};
#else
            (void)bypass;
#endif
            float input=kind==2?std::max(std::abs(engine.buffer[0][engine.pos]),std::abs(engine.buffer[1][engine.pos])):
                      std::max(std::abs(a),std::abs(b));
#if MIX_KIND == 0
            if(fast){
                quickMode.process(a,b,autoGain,diff,side!=0,side?sl[i]:0.f,side?srgt[i]:0.f);
            }else
#endif
            engine.process(a,b,kind,autoGain,diff,side!=0,side?sl[i]:0.f,side?srgt[i]:0.f);
            float reduction=engine.gr;
#if MIX_KIND == 0
            if(fast)reduction=quickMode.gainReductionDb();
#endif
#if MIX_KIND == 2
            if(bypass){a=delayed.l;b=delayed.r;}
#endif
            l[i]=a;r[i]=b;
            maximum=std::max(maximum,input);
            plot.push(input,std::max(std::abs(a),std::abs(b)),reduction);
        }
        trace.end(l,r);
        meter=kind==1?engine.correlation:engine.gr;comp=engine.makeup;
#if MIX_KIND == 0
        if(fast){meter=quickMode.gainReductionDb();comp=quickMode.correctionDb();}
        if(diff)comp=0;
#elif MIX_KIND == 1
        comp=v[2]==0?engine.stereoMatch.correctionDb():0.f;
#endif
        peak=std::max(db(maximum),peak.load()-float(40*buffer.getNumSamples()/getSampleRate()));
    }
    bool hasEditor()const override{return true;}
    AudioProcessorEditor* createEditor()override;
    bool acceptsMidi()const override{return false;}
    bool producesMidi()const override{return false;}
    double getTailLengthSeconds()const override{return kind==2?.003:0;}
    int getNumPrograms()override{return 1;}
    int getCurrentProgram()override{return 0;}
    void setCurrentProgram(int)override{}
    const String getProgramName(int)override{return {};}
    void changeProgramName(int,const String&)override{}
    void getStateInformation(MemoryBlock& dest)override{
        if(auto xml=state.copyState().createXml())copyXmlToBinary(*xml,dest);
    }
    void setStateInformation(const void* data,int n)override{
        if(auto xml=getXmlFromBinary(data,n);xml&&xml->hasTagName("MixState"))state.replaceState(ValueTree::fromXml(*xml));
    }
};
struct Editor final:AudioProcessorEditor,private Timer {
    Processor& p;
    scope::Plot graph;
    Detail detail;
    ToggleButton autoButton{"Auto Gain"},diff{"Kuuntele erotus"};
    ToggleButton easy{"Pika"};
    std::unique_ptr<State::ButtonAttachment> simple;
    Slider macros[3];
    std::unique_ptr<State::SliderAttachment> macroAtt[3];
    Slider knobs[num];
    std::unique_ptr<State::SliderAttachment> sliders[num];
    std::unique_ptr<State::ButtonAttachment> agc;
    ComboBox styleMenu,peakMenu;
    ToggleButton sc{"Ext SC"};
    std::unique_ptr<State::ButtonAttachment> scAtt;
    std::unique_ptr<State::ComboBoxAttachment> peakAtt;
    int pitch=0;
    Editor(Processor& processor):AudioProcessorEditor(processor),p(processor),graph(processor.plot){
        int extra=kind==0?136:kind==1?168:83;
        setSize(kind==0?836:650,474+extra);
        addAndMakeVisible(detail);detail.setBounds(14,470,getWidth()-28,extra-9);
        p.trace.drain([](auto){});
        p.trace.enabled=true;
        if(kind==0){
            addAndMakeVisible(sc);sc.setBounds(740,425,90,34);
            scAtt=std::make_unique<State::ButtonAttachment>(p.state,"sc",sc);
        }
        if(kind==2){
            peakMenu.addItemList(StringArray{String::fromUTF8("Näytehuippu"),"True peak 4x","True peak 8x"},1);
            addAndMakeVisible(peakMenu);peakMenu.setBounds(14,425,205,34);
            peakAtt=std::make_unique<State::ComboBoxAttachment>(p.state,"peakMode",peakMenu);
        }
        addAndMakeVisible(graph);graph.setBounds(14,59,kind==0?598:622,209);
        if(kind==0){
            addAndMakeVisible(easy);easy.setBounds(14,425,95,34);
            simple=std::make_unique<State::ButtonAttachment>(p.state,"easy",easy);
            for(int i=0;i<3;i++){
                auto& m=macros[i];addAndMakeVisible(m);
                m.setSliderStyle(Slider::RotaryHorizontalVerticalDrag);
                m.setTextBoxStyle(Slider::TextBoxBelow,false,90,21);m.setTextValueSuffix(" %");
                m.setBounds(10+204*i,306,204,106);
                macroAtt[i]=std::make_unique<State::SliderAttachment>(p.state,quick[i].id,m);
            }
            int index=0;
            for(auto& m:profiles)styleMenu.addItem(String::fromUTF8(m.name),++index);
            addAndMakeVisible(styleMenu);styleMenu.setBounds(108,426,178,34);
            styleMenu.setSelectedItemIndex(p.style(),dontSendNotification);
            styleMenu.onChange=[this]{p.selectStyle(styleMenu.getSelectedItemIndex());};
            addAndMakeVisible(autoButton);autoButton.setBounds(399,13,121,32);
            agc=std::make_unique<State::ButtonAttachment>(p.state,"auto",autoButton);
            addAndMakeVisible(diff);diff.setBounds(531,13,164,32);diff.onClick=[this]{p.delta=diff.getToggleState();};
        }
        if(kind==1){
            addAndMakeVisible(autoButton);autoButton.setBounds(14,425,126,34);
            agc=std::make_unique<State::ButtonAttachment>(p.state,"auto",autoButton);
        }
        pitch=(getWidth()-20)/num;
        for(int i=0;i<num;i++){
            auto& k=knobs[i];addAndMakeVisible(k);
            k.setSliderStyle(Slider::RotaryHorizontalVerticalDrag);
            k.setColour(Slider::rotarySliderFillColourId,Colour(0xff7acdc1));
            k.setTextBoxStyle(Slider::TextBoxBelow,false,90,21);k.setTextValueSuffix(defs[i].unit);
            k.setBounds(10+pitch*i,306,pitch,106);
            sliders[i]=std::make_unique<State::SliderAttachment>(p.state,defs[i].id,k);
            if(kind==1&&i==2){
                k.setTextBoxIsEditable(false);
                k.textFromValueFunction=[](double n){return String(n==0?"Stereo":n==1?"Mono":"Sivut");};
                k.updateText();
            }
        }
        timerCallback();startTimerHz(30);
    }
    ~Editor()override{p.trace.enabled=false;p.delta=false;}
    void timerCallback()override{
        if(kind==0&&styleMenu.getSelectedItemIndex()!=p.style()&&!styleMenu.isPopupActive())
            styleMenu.setSelectedItemIndex(p.style(),dontSendNotification);
        if(kind==0){
            for(auto& m:macros)m.setVisible(p.easy());
            for(int i=0;i<6;i++)knobs[i].setVisible(!p.easy());
            styleMenu.setVisible(!p.easy());
        }
        if(kind==1)autoButton.setEnabled(p.raw[2]->load()==0);
        detail.update(p.trace,p.getSampleRate(),p.meter.load());
        graph.threshold=p.easy()?10.f:kind==0?p.raw[0]->load():kind==2?p.raw[1]->load():10.f;repaint();
    }
    void paint(Graphics& g)override{
        g.fillAll(Colour(0xff19242b));g.setColour(Colour(0xffeee6ce));g.setFont(22.f);
        g.drawText(p.getName().toUpperCase(),16,10,190,38,Justification::centredLeft);
        g.setFont(14.f);
        if(kind==0){
            g.drawText("AG "+String(p.comp.load(),1)+" dB",697,12,116,34,Justification::centredRight);
            if(p.easy()){
                g.drawText(String::fromUTF8("Määrä säätää kynnystä ja suhdetta. Luonne siirtää VCA:sta optoon."),115,425,618,36,Justification::centredLeft);
                for(int i=0;i<3;i++)g.drawText(String::fromUTF8(quick[i].label),10+204*i,278,204,24,Justification::centred);
                g.drawText("Vaimennus "+String(p.meter.load(),1)+" dB",184,12,201,34,Justification::centredLeft);
                for(int i=6;i<8;i++)g.drawText(String::fromUTF8(defs[i].label),10+pitch*i,278,pitch,24,Justification::centred);
                g.drawText(String::fromUTF8("VCA   →   Opto"),622,60,200,40,Justification::centred);
                g.setColour(Colour(0xff73e6c6));
                g.fillRect(636,115,int(p.params[2]->load()*1.7f),8);
                return;
            }
            g.drawText(String::fromUTF8(profiles[p.style()].hint),296,425,437,36,Justification::centredLeft);
            g.drawText("Vaimennus "+String(p.meter.load(),1)+" dB",184,12,201,34,Justification::centredLeft);
            g.setColour(Colour(0xff10191e));g.fillRect(622,59,200,209);
            Values v{};for(int i=0;i<num;i++)v[i]=p.raw[i]->load();
            g.setColour(Colour(0xffadbcbc));g.drawText(String::fromUTF8("Tulo → lähtö   /   −60 … 0 dB"),625,60,194,26,Justification::centred);
            g.setColour(Colour(0xff354849));
            for(int i=0;i<=5;i++){g.drawHorizontalLine(250-32*i,642,802);g.drawVerticalLine(642+32*i,90,250);}
            g.drawLine(642,250,802,90);
            g.setColour(Colour(0xffbe87d6));g.drawVerticalLine(int(802+v[0]*160/60),90,250);
            Path path;
            for(int i=0;i<=160;i++){
                float dbIn=(i-160)*.375f,y=250-i+compression(dbIn,v,p.style())/.375f;
                if(i==0)path.startNewSubPath(642,y);else path.lineTo(float(642+i),y);
            }
            g.setColour(Colour(0xff73e6c6));g.strokePath(path,PathStrokeType(2.f));
            float input=std::clamp(p.peak.load(),-60.f,0.f);
            g.setColour(Colour(0xffffac65));g.fillEllipse(798+input/.375f,86-(input-compression(input,v,p.style()))/.375f,8,8);
        }else if(kind==1){
            const String agText=p.raw[2]->load()==0 ? "Korjaus "+String(p.comp.load(),1)+" dB"
                                                    : String("Auto Gain ohitettu kuuntelutilassa");
            g.drawText(agText,155,425,460,34,Justification::centredLeft);
            float corr=p.meter.load();
            g.drawText("Korrelaatio "+String(corr,2),191,11,166,35,Justification::centredLeft);
            g.setColour(Colour(0xff9d5448));g.fillRect(366,23,125,10);
            g.setColour(Colour(0xff468a77));g.fillRect(491,23,125,10);
            g.setColour(Colours::white);g.fillRect(489+int(corr*125),18,4,20);
        }else g.drawText("Ennakko 3 ms    /    Vaimennus "+String(p.meter.load(),1)+" dB",170,11,460,35,Justification::centredRight);
        g.setColour(Colour(0xffc7dad1));
        for(int i=0;i<num;i++)g.drawText(String::fromUTF8(defs[i].label),10+pitch*i,278,pitch,24,Justification::centred);
    }
};
AudioProcessorEditor* Processor::createEditor(){return new Editor(*this);}
}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new mixbus::Processor();}
