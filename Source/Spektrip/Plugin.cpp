#include <juce_audio_utils/juce_audio_utils.h>
#include "Spectrum.h"

namespace spectrum {
using namespace juce;
using State=AudioProcessorValueTreeState;
const char* ids[]={"depth","link","res","detail","contrast","mix","out"};
const char* labels[]={"Tasoitus","Naapurit","Resonanssit","Hännät","Liioittelu","Mix","Ulos"};
static State::ParameterLayout parameters(){
    State::ParameterLayout p;
    float defaults[]={42,50,40,12,0,100,0};
    for(int i=0;i<7;i++)
        p.add(std::make_unique<AudioParameterFloat>(ParameterID{ids[i],1},String::fromUTF8(labels[i]),
            NormalisableRange<float>(i==6?-24.f:0.f,i==6?9.f:100.f,.1f),defaults[i]));
    p.add(std::make_unique<AudioParameterBool>(ParameterID{"fine",1},"64 kaistaa",false));
    p.add(std::make_unique<AudioParameterBool>(ParameterID{"auto",1},"Auto Gain",false));
    return p;
}
struct Processor final:AudioProcessor {
    State state{*this,nullptr,"Spektrip",parameters()};
    std::atomic<float>* raw[7]{};
    std::atomic<float>* fine=state.getRawParameterValue("fine");
    std::atomic<float>* automatic=state.getRawParameterValue("auto");
    std::atomic<float> compensation{0};
    Engine engine;
    std::atomic<bool> restart{false},frozen{false};
    std::atomic<int> learned{0};
    std::atomic<float> level[64],gain[64],curve[64],saved[64];
    Processor():AudioProcessor(BusesProperties().withInput("In",AudioChannelSet::stereo(),true)
                                              .withOutput("Out",AudioChannelSet::stereo(),true)){
        for(int i=0;i<7;i++)raw[i]=state.getRawParameterValue(ids[i]);
        for(int i=0;i<64;i++){level[i]=-120;gain[i]=0;curve[i]=saved[i]=-100;}
        setLatencySamples(engine.N);
    }
    const String getName()const override{return String::fromUTF8("Spektriprässi");}
    bool isBusesLayoutSupported(const BusesLayout& b)const override{
        auto set=b.getMainOutputChannelSet();
        return set==b.getMainInputChannelSet()&&(set==AudioChannelSet::stereo()||set==AudioChannelSet::mono());
    }
    void prepareToPlay(double rate,int)override{engine.prepare(rate);learned=0;setLatencySamples(engine.N);}
    void releaseResources()override{}
    void processBlock(AudioBuffer<float>& buffer,MidiBuffer&)override{render(buffer,false);}
    using AudioProcessor::processBlockBypassed;
    void processBlockBypassed(AudioBuffer<float>& buffer,MidiBuffer&)override{render(buffer,true);}
    void render(AudioBuffer<float>& buffer,bool bypass){
        ScopedNoDenormals guard;
        if(restart.exchange(false))engine.resetLearn();
        Params s;
        s.depth=raw[0]->load()*.01f;s.neighbour=raw[1]->load()*.01f;
        s.tame=raw[2]->load()*.01f;s.detail=raw[3]->load()*.01f;
        s.exaggerate=raw[4]->load()*.01f;s.mix=raw[5]->load()*.01f;
        s.output=Decibels::decibelsToGain(raw[6]->load());
        s.match=automatic->load()>.5f;
        s.fine=fine->load()>.5f;s.frozen=frozen.load();
        if(s.frozen)for(int i=0;i<64;i++)s.target[i]=saved[i].load();
        auto* l=buffer.getWritePointer(0);
        auto* r=buffer.getNumChannels()>1?buffer.getWritePointer(1):l;
        for(int i=0;i<buffer.getNumSamples();i++)engine.process(l[i],r[i],s,bypass);
        for(int i=0;i<64;i++){level[i]=engine.level[i];gain[i]=engine.gain[i];curve[i]=engine.reference[i];}
        compensation=engine.compensation.correctionDb();
        learned=int(engine.frames*double(engine.H)*1000/getSampleRate());
    }
    void hold(){
        if(frozen){frozen=false;restart=true;}
        else if(learned>=500){
            for(int i=0;i<64;i++)saved[i]=curve[i].load();
            frozen=true;
        }
        updateHostDisplay(AudioProcessorListener::ChangeDetails().withNonParameterStateChanged(true));
    }
    bool hasEditor()const override{return true;}
    AudioProcessorEditor* createEditor()override;
    bool acceptsMidi()const override{return false;}
    bool producesMidi()const override{return false;}
    double getTailLengthSeconds()const override{return 2.*engine.N/std::max(1.,getSampleRate());}
    int getNumPrograms()override{return 1;}
    int getCurrentProgram()override{return 0;}
    void setCurrentProgram(int)override{}
    const String getProgramName(int)override{return {};}
    void changeProgramName(int,const String&)override{}
    void getStateInformation(MemoryBlock& dest)override{
        if(auto xml=state.copyState().createXml()){
            if(frozen){
                auto* ref=xml->createNewChildElement("Target");
                for(int i=0;i<64;i++)ref->setAttribute("b"+String(i),double(saved[i].load()));
            }
            copyXmlToBinary(*xml,dest);
        }
    }
    void setStateInformation(const void* data,int n)override{
        if(auto xml=getXmlFromBinary(data,n);xml&&xml->hasTagName("Spektrip")){
            frozen=false;
            if(auto* ref=xml->getChildByName("Target")){
                for(int i=0;i<64;i++)saved[i]=float(ref->getDoubleAttribute("b"+String(i),-100));
                xml->removeChildElement(ref,true);frozen=true;
            }
            state.replaceState(ValueTree::fromXml(*xml));restart=true;
        }
    }
};
struct Editor final:AudioProcessorEditor,private Timer {
    Processor& p;
    ToggleButton fine{"64 kaistaa"},match{"Auto Gain"};
    TextButton hold,reset{"Opi alusta"};
    Slider knobs[7];
    std::unique_ptr<State::SliderAttachment> sliders[7];
    std::unique_ptr<State::ButtonAttachment> selector,agc;
    Editor(Processor& processor):AudioProcessorEditor(processor),p(processor){
        setSize(770,470);
        addAndMakeVisible(match);match.setBounds(18,426,123,32);
        match.setTooltip(String::fromUTF8("Sovita käsitelty ääni viivekorjattuun tuloon ennen Mix- ja Ulos-säätöjä"));
        agc=std::make_unique<State::ButtonAttachment>(p.state,"auto",match);
        addAndMakeVisible(fine);fine.setBounds(335,14,115,32);
        selector=std::make_unique<State::ButtonAttachment>(p.state,"fine",fine);
        addAndMakeVisible(hold);hold.setBounds(455,14,166,32);
        addAndMakeVisible(reset);reset.setBounds(630,14,122,32);
        hold.onClick=[this]{p.hold();};
        reset.onClick=[this]{p.learned=0;p.restart=true;};
        for(int i=0;i<7;i++){
            auto& k=knobs[i];addAndMakeVisible(k);
            k.setSliderStyle(Slider::RotaryHorizontalVerticalDrag);
            k.setColour(Slider::rotarySliderFillColourId,Colour(i==4?0xffefac69:0xff7acdc1));
            k.setTextBoxStyle(Slider::TextBoxBelow,false,90,21);k.setTextValueSuffix(i==6?" dB":" %");
            k.setBounds(9+108*i,315,104,101);
            sliders[i]=std::make_unique<State::SliderAttachment>(p.state,ids[i],k);
        }
        timerCallback();startTimerHz(25);
    }
    void timerCallback()override{
        hold.setButtonText(p.frozen?"Vapauta tavoite":String::fromUTF8("Jäädytä tavoite"));
        hold.setEnabled(p.frozen||p.learned>=500);reset.setEnabled(!p.frozen);repaint();
    }
    int hover=-1;
    void mouseMove(const MouseEvent& e)override{
        hover=e.x>=33&&e.x<737&&e.y>=84&&e.y<=274?(e.x-33)/11:-1;
        repaint();
    }
    void mouseExit(const MouseEvent&)override{hover=-1;repaint();}
    void paint(Graphics& g)override{
        g.fillAll(Colour(0xff19242b));g.setColour(Colour(0xffeee6ce));g.setFont(22.f);
        g.drawText(String::fromUTF8("SPEKTRIPRÄSSI"),18,11,214,36,Justification::centredLeft);
        g.setFont(14.f);g.drawText(p.frozen?String("LUKITTU"):String(p.learned.load()*.001,1)+" s",222,11,99,36,Justification::centred);
        g.drawText("Korjaus "+String(p.compensation.load(),1)+" dB",146,426,184,32,Justification::centredLeft);
        g.setColour(Colour(0xff0f191f));g.fillRoundedRectangle(16,60,738,220,6.f);
        g.setColour(Colour(0xffacc1c6));
        g.drawText("TULOTASO     /     keltainen = tavoite suhteessa kokonaisenergiaan",30,63,695,22,Justification::centredLeft);
        g.drawText(String::fromUTF8("KORJAUS    +9 dB   /   −18 dB"),30,177,500,18,Justification::centredLeft);
        float total=0;
        for(int i=0;i<64;i++)total+=std::pow(10.f,p.level[i].load()*.1f)*float(std::max(1.,16*(std::pow(65.,(i+1)/64.)-std::pow(65.,i/64.))));
        float offset=10*std::log10(std::max(1.e-10f,total));
        for(int i=0;i<64;i++){
            int x=33+11*i;
            int h=std::clamp(int(90+p.level[i].load()),0,90);
            g.setColour(Colour(0xff468a91));g.fillRect(x,175-h,10,h);
            g.setColour(Colour(0xffe6bf78));g.fillRect(x,175-std::clamp(int(90+p.curve[i].load()+offset),0,90),10,2);
            int a=int(p.gain[i].load()*2.75f);
            g.setColour(Colour(a>0?0xff96e5c4:0xffee996a));g.fillRect(x,221-std::max(0,a),10,std::abs(a));
        }
        g.setColour(Colour(0xffc7dad1));g.drawHorizontalLine(221,33,737);
        auto frequency=[](int i){return int(std::round(375*std::expm1((i+.5)*std::log1p(22050./375)/64)));};
        g.setFont(12.f);
        for(int i=2;i<64;i+=7)g.drawText(String(frequency(i)),11+11*i,263,55,17,Justification::centred);
        if(hover>=0){
            g.setColour(Colours::white.withAlpha(.17f));g.fillRect(33+11*hover,85,10,177);
            g.setColour(Colour(0xffffcf86));g.setFont(14.f);
            g.drawText(String(frequency(hover))+" Hz     "+String(p.level[hover].load(),1)+" dB      Muutos  "+String(p.gain[hover].load(),1)+" dB",373,176,364,20,Justification::centredRight);
        }
        g.setFont(14.f);
        for(int i=0;i<7;i++)g.drawText(String::fromUTF8(labels[i]),9+108*i,290,104,22,Justification::centred);
    }
};
AudioProcessorEditor* Processor::createEditor(){return new Editor(*this);}
}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new spectrum::Processor();}
