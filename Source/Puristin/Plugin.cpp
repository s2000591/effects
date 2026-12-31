#include <juce_audio_utils/juce_audio_utils.h>
#include "Engine.h"
#include "../Common/Scope.h"

namespace puristin {
using namespace juce;
using State=AudioProcessorValueTreeState;
const char* ids[]={"amount","punch","link","mix","output","low","body","hit","air"};
const char* captions[]={"Puristus","Napakkuus","Liima","Mix","Ulos","Pohja","Runko","Isku","Ilma"};
const StringArray modes{String::fromUTF8("Pehmeä"),"Napakka","Tehdas","Murska"};
const StringArray circuits{String::fromUTF8("Alkuperäinen"),"Opto","Diodisilta","FET","VCA","Vari-Mu"};
const StringArray traits{"Mallin oma vaste",String::fromUTF8("Hidas, muistaa pitkät iskut"),String::fromUTF8("Napakka ja kyllästyvä"),String::fromUTF8("Nopea, leikkaa iskujen kärkiä"),"Tasainen palautuminen","Puristus kasvaa tason mukana"};
static State::ParameterLayout layout(){
    State::ParameterLayout p;
    p.add(std::make_unique<AudioParameterChoice>(ParameterID{"model",1},"Malli",modes,1));
    p.add(std::make_unique<AudioParameterBool>(ParameterID{"match",1},"Auto Gain",true));
    float defaults[]={40,55,25,100,0,-18,-21,-24,-27};
    for(int i=0;i<9;i++)
        p.add(std::make_unique<AudioParameterFloat>(ParameterID{ids[i],1},captions[i],
            NormalisableRange<float>(i<4?0.f:i==4?-18.f:-54.f,i<4?100.f:i==4?12.f:0.f,.1f),defaults[i]));
    p.add(std::make_unique<AudioParameterChoice>(ParameterID{"circuit",1},"Piiri",circuits,0));
    return p;
}
struct Processor final:AudioProcessor {
    State state{*this,nullptr,"Puristin",layout()};
    std::atomic<float>* raw[9]{};
    std::atomic<float>* model=state.getRawParameterValue("model");
    std::atomic<float>* match=state.getRawParameterValue("match");
    std::atomic<float>* circuit=state.getRawParameterValue("circuit");
    std::atomic<float> comparison[6]{};
    Engine engine;
    scope::History plot;
    std::atomic<int> command{0},progress{-1};
    std::atomic<int> solo{-1};
    std::atomic<float> meters[4]{},comp{0},suggested[8]{},peak{0};
    Processor():AudioProcessor(BusesProperties().withInput("In",AudioChannelSet::stereo(),true)
                                              .withOutput("Out",AudioChannelSet::stereo(),true)){
        for(int i=0;i<9;i++)raw[i]=state.getRawParameterValue(ids[i]);
        for(auto& m:comparison)m.store(0);
        for(auto& m:meters)m.store(0);
    }
    const String getName()const override{return "Puristin";}
    bool isBusesLayoutSupported(const BusesLayout& b)const override{
        auto set=b.getMainOutputChannelSet();
        return set==b.getMainInputChannelSet()&&(set==AudioChannelSet::stereo()||set==AudioChannelSet::mono());
    }
    void prepareToPlay(double rate,int)override{engine.prepare(rate);plot.prepare(rate);progress=-1;command=0;}
    void releaseResources()override{}
    void processBlock(AudioBuffer<float>& buffer,MidiBuffer&)override{
        ScopedNoDenormals guard;
        int action=command.exchange(0);
        if(action==1){engine.start();progress=0;}
        if(action==2){engine.listening=false;progress=-1;}
        Settings s;s.solo=solo.load();s.circuit=int(circuit->load());
        std::array<float,6> high{};
        s.model=int(model->load());s.match=match->load()>.5f;
        s.amount=raw[0]->load()*.01f;s.punch=raw[1]->load()*.01f;
        s.link=raw[2]->load()*.01f;s.mix=raw[3]->load()*.01f;s.output=raw[4]->load();
        for(int i=0;i<4;i++)s.threshold[i]=raw[i+5]->load();
        auto* l=buffer.getWritePointer(0);
        auto* r=buffer.getNumChannels()>1?buffer.getWritePointer(1):l;
        bool measuring=engine.listening;
        float maxLevel=0;
        for(int i=0;i<buffer.getNumSamples();i++){
            float input=std::max(std::abs(l[i]),std::abs(r[i]));
            engine.process(l[i],r[i],s);
            plot.push(input,std::max(std::abs(l[i]),std::abs(r[i])),engine.compare[s.circuit]);
            for(int c=0;c<6;c++)high[c]=std::max(high[c],engine.compare[c]);
            maxLevel=std::max({maxLevel,std::abs(l[i]),std::abs(r[i])});
        }
        peak=std::max(peak.load()*float(std::exp(-buffer.getNumSamples()/getSampleRate()*2)),maxLevel);
        for(int i=0;i<4;i++)meters[i]=engine.reduction[i];
        float decay=float(std::exp(-buffer.getNumSamples()/getSampleRate()*12));
        for(int c=0;c<6;c++)comparison[c]=std::max(comparison[c].load()*decay,high[c]);
        comp=engine.makeup;
        if(measuring){
            if(!engine.listening){
                const auto& v=engine.listener.proposal;
                suggested[0]=float(v.model);suggested[1]=100*v.amount;
                suggested[2]=100*v.punch;suggested[3]=100*v.link;
                for(int i=0;i<4;i++)suggested[4+i]=v.threshold[i];
            }
            progress=engine.listener.count;
        }
    }
    void apply(){
        if(progress.load()!=800)return;
        for(int i=0;i<8;i++){
            auto* p=state.getParameter(i==0?"model":ids[i<=3?i-1:i+1]);
            p->beginChangeGesture();p->setValueNotifyingHost(p->convertTo0to1(suggested[i].load()));p->endChangeGesture();
        }
        progress=-1;
    }
    bool hasEditor()const override{return true;}
    AudioProcessorEditor* createEditor()override;
    bool acceptsMidi()const override{return false;}
    bool producesMidi()const override{return false;}
    double getTailLengthSeconds()const override{return 0;}
    int getNumPrograms()override{return 1;}
    int getCurrentProgram()override{return 0;}
    void setCurrentProgram(int)override{}
    const String getProgramName(int)override{return {};}
    void changeProgramName(int,const String&)override{}
    void getStateInformation(MemoryBlock& dest)override{
        if(auto xml=state.copyState().createXml())copyXmlToBinary(*xml,dest);
    }
    void setStateInformation(const void* data,int n)override{
        if(auto xml=getXmlFromBinary(data,n);xml&&xml->hasTagName("Puristin")){
            state.replaceState(ValueTree::fromXml(*xml));command=2;
        }
    }
};
struct Editor final:AudioProcessorEditor,private Timer {
    Processor& p;
    ComboBox model,circuit;
    scope::Plot scopeView{p.plot};
    std::unique_ptr<State::ComboBoxAttachment> circuitSelector;
    float traces[6][96]{},bands[4][96]{};
    TextButton solos[4];
    ~Editor()override{p.solo=-1;}
    int cursor=0;
    ToggleButton match{"Auto Gain"};
    TextButton toggle{String::fromUTF8("Vertaa piirejä")};
    TextButton learn{"Kuuntele"},apply{String::fromUTF8("Ota käyttöön")};
    Slider knobs[9];
    std::unique_ptr<State::SliderAttachment> sliders[9];
    std::unique_ptr<State::ComboBoxAttachment> selector;
    std::unique_ptr<State::ButtonAttachment> agc;
    Editor(Processor& processor):AudioProcessorEditor(processor),p(processor){
        setSize(650,604);
        for(int i=0;i<4;i++){
            auto& b=solos[i];addAndMakeVisible(b);b.setBounds(24+155*i,111,132,21);
            b.setButtonText(String::fromUTF8("Pidä pohjassa  /  solo"));
            b.onStateChange=[this,i]{
                if(solos[i].isDown())p.solo=i;
                else if(p.solo==i)p.solo=-1;
            };
        }
        addAndMakeVisible(scopeView);scopeView.setBounds(14,425,622,166);
        addAndMakeVisible(toggle);toggle.setBounds(490,387,146,30);
        toggle.onClick=[this]{
            scopeView.setVisible(!scopeView.isVisible());
            toggle.setButtonText(scopeView.isVisible()?String::fromUTF8("Vertaa piirejä"):String::fromUTF8("Näytä signaali"));
            setSize(650,scopeView.isVisible()?604:624);repaint();
        };
        addAndMakeVisible(circuit);circuit.addItemList(circuits,1);circuit.setBounds(14,387,163,30);
        circuitSelector=std::make_unique<State::ComboBoxAttachment>(p.state,"circuit",circuit);
        addAndMakeVisible(model);model.addItemList(modes,1);model.setBounds(235,14,146,32);
        selector=std::make_unique<State::ComboBoxAttachment>(p.state,"model",model);
        addAndMakeVisible(match);match.setBounds(401,14,112,32);
        agc=std::make_unique<State::ButtonAttachment>(p.state,"match",match);
        for(int i=0;i<9;i++){
            auto& k=knobs[i];addAndMakeVisible(k);
            k.setSliderStyle(i<5?Slider::RotaryHorizontalVerticalDrag:Slider::LinearHorizontal);
            k.setColour(Slider::rotarySliderFillColourId,Colour(0xffe6af6b));
            k.setTextBoxStyle(Slider::TextBoxBelow,false,90,21);
            k.setTextValueSuffix(i<4?" %":" dB");
            if(i<5)k.setBounds(14+125*i,209,122,103);
            else k.setBounds(17+155*(i-5),128,147,48);
            sliders[i]=std::make_unique<State::SliderAttachment>(p.state,ids[i],k);
        }
        addAndMakeVisible(learn);addAndMakeVisible(apply);
        learn.setBounds(14,337,106,34);apply.setBounds(501,337,135,34);
        learn.onClick=[this]{p.command=p.progress>=0&&p.progress<800?2:1;};
        apply.onClick=[this]{p.apply();};
        timerCallback();startTimerHz(24);
    }
    void timerCallback()override{
        for(int c=0;c<6;c++)traces[c][cursor]=p.comparison[c].load();
        for(int i=0;i<4;i++)bands[i][cursor]=p.meters[i].load();
        cursor=(cursor+1)%96;
        auto n=p.progress.load();
        learn.setButtonText(n>=0&&n<800?String::fromUTF8("Keskeytä"):"Kuuntele");
        apply.setEnabled(n==800);repaint();
    }
    void paint(Graphics& g)override{
        g.fillAll(Colour(0xff202627));
        g.setColour(Colour(0xffeee6ce));g.setFont(24.f);
        g.drawText("P U R I S T I N",20,10,212,37,Justification::centredLeft);
        g.setFont(15.f);
        g.setColour(p.peak>1.f?Colours::salmon:Colour(0xff93d1ba));
        g.drawText(p.peak>1.f?String("YLI 0 dB"):String(p.comp.load(),1)+" dB",515,12,110,34,Justification::centredRight);
        g.setColour(Colour(0xff121918));g.fillRoundedRectangle(14,59,622,122,6.f);
        for(int i=0;i<4;i++){
            int x=24+155*i;
            float gr=p.meters[i].load();
            g.setColour(Colour(0xffc7dad1));
            g.drawText(String(captions[i+5])+"   "+String(-gr,1)+" dB",x,69,132,22,Justification::centred);
            for(int j=0;j<96;j++){
                float value=bands[i][(cursor+j)%96];
                g.setColour(Colour(value>=0?0xffe6af6b:0xff91d8bf));
                g.fillRect(x+1.37f*j,91.f,1.4f,std::min(17.f,std::abs(value)*1.42f));
            }
        }
        g.setColour(Colour(0xffeee6ce));
        for(int i=0;i<5;i++)g.drawText(captions[i],14+i*125,189,122,22,Justification::centred);
        g.setFont(14.f);
        g.drawText(scopeView.isVisible()?String("Vaimennus = voimakkain kaista"):String("Sama tulo   /   4 s   /   12 dB"),187,386,299,30,Justification::centredLeft);
        if(!scopeView.isVisible())for(int c=0;c<6;c++){
            int y=425+32*c;
            bool active=c==int(p.circuit->load());
            g.setColour(Colour(active?0xff34433f:0xff15201f));g.fillRect(14,y,622,30);
            g.setColour(Colour(active?0xffedb574:0xffb6cebf));
            g.drawText(circuits[c],21,y,103,30,Justification::centredLeft);
            g.drawText(traits[c],126,y,221,30,Justification::centredLeft);
            Path path;
            for(int i=0;i<96;i++){
                float x=350+2.22f*i,h=y+3+std::min(24.f,2*traces[c][(cursor+i)%96]);
                if(i==0)path.startNewSubPath(x,h);else path.lineTo(x,h);
            }
            g.strokePath(path,PathStrokeType(1.6f));
            g.drawText(String(p.comparison[c].load(),1)+" dB",568,y,60,30,Justification::centredRight);
        }
        g.setFont(15.f);g.setColour(Colour(0xffeee6ce));
        int n=p.progress.load();
        String info=String::fromUTF8("Soita rumpulenkkiä ja paina Kuuntele.");
        if(n>=0&&n<800)info="Kuuntelu   "+String(n*.01,1)+String::fromUTF8(" / 8 s    •    tauot ohitetaan");
        if(n==800)info=modes[int(p.suggested[0].load())]+"   /   Puristus "+String(roundToInt(p.suggested[1].load()))+" %   /   Napakkuus "+String(roundToInt(p.suggested[2].load()))+" %";
        g.drawText(info,126,337,369,34,Justification::centred);
    }
};
AudioProcessorEditor* Processor::createEditor(){return new Editor(*this);}
}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new puristin::Processor();}
