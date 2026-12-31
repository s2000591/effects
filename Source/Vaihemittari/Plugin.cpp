#include <juce_audio_utils/juce_audio_utils.h>
#include "Display.h"

namespace vaihe {
using namespace juce;
using State=AudioProcessorValueTreeState;
class Processor final:public AudioProcessor {
    static State::ParameterLayout layout(){
        State::ParameterLayout l;
        l.add(std::make_unique<AudioParameterFloat>(ParameterID{"time",1},"Aika (ms)",NormalisableRange<float>(-12,12,.01f),0));
        l.add(std::make_unique<AudioParameterFloat>(ParameterID{"freq",1},"Vaihe (Hz)",NormalisableRange<float>(25,200,1,.6f),60));
        for(auto id:{"invert","rotate","useB"})
            l.add(std::make_unique<AudioParameterBool>(ParameterID{id,1},String(id)=="invert"?"Polariteetti":String(id)=="rotate"?"Vaihekierto":"Kuuntele B",false));
        return l;
    }
    Engine engine;
    bool running=false;
    double bar=0,expected=0,previousLength=0,loopOffset=0;
    int tail=0;
public:
    State state{*this,nullptr,"VaiheState",layout()};
    std::atomic<float>* timeMs=state.getRawParameterValue("time");
    std::atomic<float>* hz=state.getRawParameterValue("freq");
    std::atomic<float>* flip=state.getRawParameterValue("invert");
    std::atomic<float>* rotation=state.getRawParameterValue("rotate");
    std::atomic<float>* useB=state.getRawParameterValue("useB");
    Queue queue;
    std::atomic<bool> difference{false},preview{false},match{true},signal{false},host{false};
    std::atomic<float> tempo{120},analysisRate{2000};
    Processor():AudioProcessor(BusesProperties()
        .withInput("Bass",AudioChannelSet::stereo(),true)
        .withInput("Kick",AudioChannelSet::stereo(),false)
        .withOutput("Out",AudioChannelSet::stereo(),true)){}
    Settings settings()const{
        return {timeMs->load(),hz->load(),flip->load()>.5f,rotation->load()>.5f,useB->load()>.5f};
    }
    bool isBusesLayoutSupported(const BusesLayout& l)const override{
        auto monoStereo=[](auto set){return set==AudioChannelSet::mono()||set==AudioChannelSet::stereo();};
        return l.inputBuses.size()==2 && l.outputBuses.size()==1 && monoStereo(l.getMainInputChannelSet())
            && l.getMainInputChannelSet()==l.getMainOutputChannelSet()
            && (l.inputBuses[1].isDisabled()||monoStereo(l.inputBuses[1]));
    }
    void reset()override{
        engine.reset();queue.restart();bar=expected=previousLength=loopOffset=0;running=false;tail=0;signal=false;
    }
    void prepareToPlay(double rate,int)override{
        engine.prepare(rate); setLatencySamples(engine.latency);
        queue.stride=std::max(1,(int)std::round(rate/2000));
        analysisRate=(float)(rate/queue.stride);reset();
    }
    void processBlock(AudioBuffer<float>& b,MidiBuffer&)override{render(b,false);}
    void processBlockBypassed(AudioBuffer<float>& b,MidiBuffer&)override{render(b,true);}
    void render(AudioBuffer<float>& buffer,bool bypass){
        ScopedNoDenormals denormals;
        auto bass=getBusBuffer(buffer,true,0);
        const int channels=bass.getNumChannels(),side=getChannelCountOfBus(true,1);
        if(!channels)return;
        float* l=bass.getWritePointer(0);
        float* r=channels==2?bass.getWritePointer(1):nullptr;
        const float* kl=side?buffer.getReadPointer(channels):nullptr;
        const float* kr=side==2?buffer.getReadPointer(channels+1):kl;
        bool playing=true,hasClock=false;
        double bpm=120,length=4,ppq=0,barOrigin=0;
        if(auto* ph=getPlayHead())if(auto pos=ph->getPosition()){
            if(auto t=pos->getBpm();t && *t>0 && std::isfinite(*t))bpm=*t;
            if(auto sig=pos->getTimeSignature();sig && sig->numerator>0 && sig->denominator>0)
                length=4.*sig->numerator/sig->denominator;
            if(auto q=pos->getPpqPosition();q && std::isfinite(*q)){
                hasClock=true;ppq=*q;playing=pos->getIsPlaying();
                if(auto start=pos->getPpqPositionOfLastBarStart();start && std::isfinite(*start))
                    barOrigin=*start-length*std::round(*start/length);
            }
        }
        tempo=(float)bpm;host=hasClock;
        const double step=bpm/(60*engine.rate*length);
        if(playing && hasClock){
            const double point=(ppq-barOrigin)/length;
            if(!running || previousLength!=length){
                queue.restart();loopOffset=0;bar=point;
            }else if(std::abs(point-expected)>.01){
                // Keep repeated passes visible rather than painting over the first pass.
                loopOffset=bar-point;
            }
            bar=std::max(bar,point+loopOffset);
            expected=point+step*buffer.getNumSamples();previousLength=length;
        }
        running=playing;
        bool capture=queue.enabled.load() && playing;
        engine.configure(settings(),preview.load() && side!=0,match.load(),difference.load());
        for(int i=0;i<buffer.getNumSamples();++i){
            Pair k=side?Pair{clean(kl[i]),clean(kr[i])}:Pair{};
            if(!r)k.l=k.r=.5f*(k.l+k.r);
            if(std::max(std::abs(k.l),std::abs(k.r))>.0001f)tail=(int)engine.rate;
            else if(tail>0)--tail;
            Frame f=engine.tick({l[i],r?r[i]:l[i]},k,bypass);
            l[i]=f.out.l;if(r)r[i]=f.out.r;
            if(capture)queue.feed(bar-step*engine.latency,f.kick,f.dry);
            if(playing)bar+=step;
        }
        signal=tail>0;
    }
    void releaseResources()override{}
    const String getName()const override{return "Vaihemittari";}
    bool acceptsMidi()const override{return false;}
    bool producesMidi()const override{return false;}
    bool isMidiEffect()const override{return false;}
    double getTailLengthSeconds()const override{return .1;}
    int getNumPrograms()override{return 1;}
    int getCurrentProgram()override{return 0;}
    void setCurrentProgram(int)override{}
    const String getProgramName(int)override{return {};}
    void changeProgramName(int,const String&)override{}
    void getStateInformation(MemoryBlock& b)override{
        if(auto xml=state.copyState().createXml())copyXmlToBinary(*xml,b);
    }
    void setStateInformation(const void* data,int n)override{
        if(auto x=getXmlFromBinary(data,n);x && x->hasTagName("VaiheState"))
            state.replaceState(ValueTree::fromXml(*x));
    }
    bool hasEditor()const override{return true;}
    AudioProcessorEditor* createEditor()override;
};
struct Canvas {
    Graphics& g;
    void box(float x,float y,float w,float h,unsigned c){
        g.setColour(Colour(0xff000000u|c));g.fillRect(x,y,w,h);
    }
    void line(float x,float y,float u,float v,unsigned c,float width){
        g.setColour(Colour(0xff000000u|c));g.drawLine(x,y,u,v,width);
    }
    void text(int x,int y,int w,const std::string& str,unsigned c,int size){
        g.setColour(Colour(0xff000000u|c));g.setFont(FontOptions((float)size,size>=15?Font::bold:Font::plain));
        g.drawFittedText(String::fromUTF8(str.c_str()),x,y-14,w,28,Justification::centredLeft,1);
    }
};
class Editor final:public AudioProcessorEditor,private Timer {
    Processor& p;
    Display view;
    TextButton pause{"Pysäytä"},clear{"Tyhjennä"},apply{"Kokeile B:ssä"},a{"A"},b{"B"},flat{"Nollaa B"};
    ToggleButton diff{"Erotus B − A"};
    ToggleButton inverse{"Käännä polariteetti"},rotate{"Kierto"},sum{"Kuuntele kick + basso"},gain{"Tasaa summan RMS"};
    ComboBox span;
    Slider ms,hz;
    std::unique_ptr<State::SliderAttachment> msAtt,hzAtt;
    std::unique_ptr<State::ButtonAttachment> invAtt,rotAtt;
    int lastN=0;
    Settings last{};
    int previousSpan=0;
    bool refreshData=true;
    void write(const char* id,float value){
        auto* par=p.state.getParameter(id);
        par->beginChangeGesture();par->setValueNotifyingHost(par->convertTo0to1(value));par->endChangeGesture();
    }
    void change(float time,bool invert){
        write("time",time);write("invert",invert?1.f:0.f);write("rotate",0);write("useB",1);update();
    }
    void timerCallback()override{
        Sample v;
        while(p.queue.pop(v)){
            if(!view.paused){
                if(!view.a.samples.empty() && v.bar-view.a.samples.back().bar>.01){
                    view.a.samples.clear();view.selected=-1e30;
                }
                view.a.append(v);refreshData=true;
            }
        }
        update();
    }
    void update(){
        auto cfg=p.settings();
        bool changed=refreshData || previousSpan!=span.getSelectedId() || last.ms!=cfg.ms ||
                     last.hz!=cfg.hz || last.rotate!=cfg.rotate || last.invert!=cfg.invert;
        last=cfg;
        if(changed){
            refreshData=false;
            previousSpan=span.getSelectedId();
            view.a.rate=p.analysisRate.load();
            view.a.analyse(cfg,span.getSelectedId());view.locate();
            if(lastN!=(int)view.a.hits.size() || lastN==0 || ++ticks>=6 || view.paused){
                lastN=(int)view.a.hits.size();ticks=0;
                view.proposal=view.a.suggest();
            }
        }
        apply.setEnabled(view.proposal.count>=3);
        a.setColour(TextButton::buttonColourId,Colour(cfg.useB?0xff293a4f:0xff14766b));
        b.setColour(TextButton::buttonColourId,Colour(cfg.useB?0xff14766b:0xff293a4f));
        view.difference=diff.getToggleState();
        gain.setEnabled(sum.getToggleState() && !view.difference);
        sum.setEnabled(!view.difference);
        a.setEnabled(!view.difference);b.setEnabled(!view.difference);
        repaint();
    }
    int ticks=0;
public:
    explicit Editor(Processor& owner):AudioProcessorEditor(owner),p(owner){
        setSize(1120,788);
        auto add=[this](Component& c,int x,int y,int w,int h){
            addAndMakeVisible(c);c.setBounds(x,y,w,h);
        };
        for(auto n:{2,4,8,16})span.addItem(String(n)+" tahtia",n);
        span.setSelectedId(8,dontSendNotification);
        add(span,713,12,120,32);add(pause,845,12,116,32);add(clear,973,12,130,32);
        pause.onClick=[this]{view.paused=!view.paused;refreshData=true;pause.setButtonText(view.paused?"Jatka":"Pysäytä");};
        clear.onClick=[this]{view.a.samples.clear();refreshData=true;view.selected=-1e30;update();};
        add(apply,738,537,345,34);
        apply.onClick=[this]{change(view.proposal.ms,view.proposal.invert);};
        add(a,32,639,73,36);add(b,112,639,73,36);
        a.onClick=[this]{write("useB",0);update();};
        b.onClick=[this]{write("useB",1);update();};
        add(flat,32,688,153,31);flat.onClick=[this]{change(0,false);};
        auto setup=[&](Slider& control,int x,const char* unit,unsigned col){
            add(control,x,634,270,36);control.setSliderStyle(Slider::LinearHorizontal);
            control.setTextBoxStyle(Slider::TextBoxRight,false,86,26);
            control.setTextValueSuffix(unit);control.setColour(Slider::trackColourId,Colour(col));
            control.setColour(Slider::thumbColourId,Colour(col));
        };
        setup(ms,215," ms",0xffffc16e);setup(hz,514," Hz",0xff82b4ff);
        msAtt=std::make_unique<State::SliderAttachment>(p.state,"time",ms);
        hzAtt=std::make_unique<State::SliderAttachment>(p.state,"freq",hz);
        ms.setDoubleClickReturnValue(true,0);
        ms.onDragStart=[this]{write("useB",1);};
        hz.onDragStart=[this]{write("rotate",1);write("useB",1);};
        add(inverse,216,672,265,28);add(rotate,515,672,200,28);
        invAtt=std::make_unique<State::ButtonAttachment>(p.state,"invert",inverse);
        rotAtt=std::make_unique<State::ButtonAttachment>(p.state,"rotate",rotate);
        inverse.onClick=rotate.onClick=[this]{write("useB",1);};
        add(sum,816,631,270,30);add(gain,816,662,270,30);add(diff,816,693,270,30);
        diff.onClick=[this]{p.difference=diff.getToggleState();update();};
        gain.setToggleState(p.match.load(),dontSendNotification);
        sum.onClick=[this]{p.preview=sum.getToggleState();};
        gain.onClick=[this]{p.match=gain.getToggleState();};
        Sample discard;while(p.queue.pop(discard)){}
        p.queue.enabled=true;update();startTimerHz(12);
    }
    ~Editor()override{stopTimer();p.queue.enabled=false;p.preview=false;p.difference=false;}
    void mouseDown(const MouseEvent& e)override{
        if(e.x>=116&&e.x<=1082&&e.y>=106&&e.y<=332) {
            view.choose(view.a.start+(e.x-116)*view.a.bars/966.);repaint();
        }
    }
    void paint(Graphics& g)override{
        Canvas c{g};
        view.draw(c,p.settings(),p.preview.load(),p.signal.load(),p.tempo.load(),p.host.load());
    }
};
AudioProcessorEditor* Processor::createEditor(){return new Editor(*this);}
}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new vaihe::Processor();}
