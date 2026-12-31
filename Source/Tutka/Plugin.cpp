#include <juce_audio_utils/juce_audio_utils.h>
#include "Monitor.h"
#include <deque>
#include <mutex>

namespace tutka {
using namespace juce;
using namespace kfx::inspect;
using State=AudioProcessorValueTreeState;
enum Tool { riivi,master,peitto,duck,clip,reference };
constexpr int tool=MIX_KIND;
constexpr bool aux=tool==peitto||tool==duck||tool==reference;
constexpr bool spectral=tool==riivi||tool==peitto;
struct Def {const char* id;const char* label;float lo,hi,init,step,skew;const char* unit;};
#if MIX_KIND==0
constexpr Def defs[]={{"hz","Taajuus",32,20000,3200,1,.26f," Hz"},{"q","Tarkkuus Q",.25f,40,8,.05f,.5f,""},
    {"cut","Leikkaus",0,30,9,.1f,1," dB"},{"length","Silmukka",.10f,6,1.5f,.01f,.55f," s"}};
#elif MIX_KIND==1
constexpr Def defs[]={{"target","Tavoite",-30,-5,-14,.1f,1," LUFS"}};
#elif MIX_KIND==2
constexpr Def defs[]={{"hz","Taajuus",32,20000,200,1,.26f," Hz"},{"q","Tarkkuus Q",.25f,40,2,.05f,.5f,""}};
#elif MIX_KIND==3
constexpr Def defs[]={{"hz","Väistöalue",32,20000,80,1,.26f," Hz"},{"q","Tarkkuus Q",.25f,20,1,.05f,.5f,""},
    {"threshold","Kynnys",-70,0,-28,.1f,1," dB"},{"depth","Enintään",0,30,8,.1f,1," dB"},{"release","Paluu",10,1500,130,1,.4f," ms"}};
#elif MIX_KIND==4
constexpr Def defs[]={{"drive","Sisään",0,30,3,.1f,1," dB"},{"out","Ulos",-30,0,-3,.1f,1," dB"}};
#else
constexpr Def defs[]={{"trim","Referenssi",-18,18,0,.1f,1," dB"}};
#endif
constexpr int num=(int)(sizeof(defs)/sizeof(Def));
static State::ParameterLayout layout(){
    State::ParameterLayout l;
    for(auto d:defs)l.add(std::make_unique<AudioParameterFloat>(ParameterID{d.id,1},String::fromUTF8(d.label),
        NormalisableRange<float>(d.lo,d.hi,d.step,d.skew),d.init));
    if(tool==clip)l.add(std::make_unique<AudioParameterChoice>(ParameterID{"shape",1},"Muoto",StringArray{"Hard","Tanh","Sini",String::fromUTF8("Epäsymmetrinen")},0));
    if(tool==riivi)l.add(std::make_unique<AudioParameterBool>(ParameterID{"apply",1},String::fromUTF8("Leikkaa myös livenä"),false));
    return l;
}
struct Record {
    History main;
    std::unique_ptr<History> side;
    Record(double sr):main(tool==master?10:sr,tool==master?120:tool==riivi?std::min(60.,4000000./sr):tool==peitto?std::min(40.,2000000./sr):2.){
        if(aux||tool==clip)side=std::make_unique<History>(sr,main.capacity/sr+.001);
    }
};
class Processor final:public AudioProcessor {
    static BusesProperties buses(){
        if(aux)return BusesProperties().withInput("Main",AudioChannelSet::stereo(),true)
            .withInput("Sidechain",AudioChannelSet::stereo(),false).withOutput("Output",AudioChannelSet::stereo(),true);
        return BusesProperties().withInput("Main",AudioChannelSet::stereo(),true).withOutput("Output",AudioChannelSet::stereo(),true);
    }
    std::mutex guard;
    std::shared_ptr<Record> rec;
    Isolate filter;
    Duck ducker;
    Clip shaper;
    Match balance;
    Loudness loud;
    TruePeak tp;
    Stereo delayed[32]{};
    int cursor=0;
    float cross=0,localPeak=0,maximum=0,maxSample=0;
public:
    State state{*this,nullptr,"Tutka",layout()};
    std::array<std::atomic<float>*,5> raw{};
    std::atomic<float>* special=nullptr;
    std::atomic<float> barsize{2},meter{-120},shortLU{-120},integrated{-120},peakDB{-120},sampleDB{-120},keyDB{-120};
    std::atomic<bool> hold{false},listen{false},resetMeter{false},match{true};
    std::atomic<int> mode{0};
    std::atomic<int64_t> centre{0};
    Processor():AudioProcessor(buses()){
        for(int i=0;i<num;++i)raw[i]=state.getRawParameterValue(defs[i].id);
        if(tool==clip||tool==riivi)special=state.getRawParameterValue(tool==clip?"shape":"apply");
    }
    std::shared_ptr<Record> recording(){std::lock_guard<std::mutex> l(guard);return rec;}
    const String getName()const override{return JucePlugin_Name;}
    bool isBusesLayoutSupported(const BusesLayout& l)const override{
        auto valid=[](const AudioChannelSet& a){return a==AudioChannelSet::mono()||a==AudioChannelSet::stereo();};
        return l.inputBuses.size()==(aux?2:1)&&l.outputBuses.size()==1&&valid(l.inputBuses[0])
            &&l.inputBuses[0]==l.outputBuses[0]&&(!aux||l.inputBuses[1].isDisabled()||valid(l.inputBuses[1]));
    }
    void stopPreview(){mode=0;listen=false;hold=false;}
    void prepareToPlay(double sr,int)override{
        {std::lock_guard<std::mutex> l(guard);rec=std::make_shared<Record>(sr);}
        filter.prepare(sr);ducker={};balance.prepare(sr);shaper.prepare();
        cursor=0;cross=0;std::fill_n(delayed,32,Stereo{});stopPreview();
        setLatencySamples(tool==clip?32:0);
        resetMeter=true;
    }
    void processBlock(AudioBuffer<float>& b,MidiBuffer&)override{process(b,false);}
    void processBlockBypassed(AudioBuffer<float>& b,MidiBuffer&)override{process(b,true);}
    void process(AudioBuffer<float>& buffer,bool bypass){
        ScopedNoDenormals no;
        const double sr=getSampleRate();
        if(resetMeter.exchange(false)){
            loud.prepare(sr);tp.prepare();localPeak=maximum=maxSample=0;
            if(tool==master){meter=shortLU=integrated=peakDB=sampleDB=-120.f;}
        }
        if(spectral)if(auto* ph=getPlayHead())if(auto pos=ph->getPosition()){
            double beats=4;
            if(auto sig=pos->getTimeSignature();sig&&sig->denominator>0)beats=sig->numerator*4./sig->denominator;
            if(auto bpm=pos->getBpm();bpm&&*bpm>0)barsize=float(60*beats/ *bpm);
        }
        float v[5]{};for(int j=0;j<num;++j)v[j]=raw[j]->load();
        if(spectral)filter.band.set(sr,v[0],v[1]);
        if(tool==duck)ducker.configure(sr,v[0],v[1],v[4]);
        const int mainChannels=getMainBusNumInputChannels(),side=aux?getChannelCountOfBus(true,1):0;
        auto* l=buffer.getWritePointer(0);auto* r=mainChannels==2?buffer.getWritePointer(1):nullptr;
        auto* sl=side?buffer.getReadPointer(mainChannels):nullptr;
        auto* srgt=side==2?buffer.getReadPointer(mainChannels+1):sl;
        auto& m=rec->main;
        int choice=mode.load(),extra=special?(int)special->load():0;
        const bool frozen=spectral&&hold.load(),playing=listen.load()&&!bypass,autoGain=match.load();
        const int64_t selected=centre.load();
        const float amount=amp(-v[2]),drive=(tool==clip||tool==reference)?amp(v[0]):1.f,out=tool==clip?amp(v[1]):1.f,slew=float(1-std::exp(-250/sr));
        float amax=0,kmax=0,gr=0;
        auto safe=[](float x){return std::isfinite(x)?x:0.f;};
        for(int i=0;i<buffer.getNumSamples();++i){
            Stereo x{safe(l[i]),safe(r?r[i]:l[i])},key=side?Stereo{safe(sl[i]),safe(srgt[i])}:Stereo{};
            if(!r)key.l=key.r=(key.l+key.r)*.5f;
            Stereo y=x,dry=x;
            amax=std::max(amax,peak(x));kmax=std::max(kmax,peak(key));
            if(tool==master){
                maxSample=std::max(maxSample,peak(x));
                localPeak=std::max(localPeak,tp.tick(x));maximum=std::max(maximum,localPeak);
                if(loud.tick(x,!r)){
                    m.tick({loud.moment,db(localPeak)},false,false,0,0);
                    localPeak=0;
                }
            }else{
                // Retain the drive and output settings that belonged to each peak.
                const Stereo shown=tool==clip?Stereo{x.l*drive*out,x.r*drive*out}:x;
                Stereo source=m.tick(shown,frozen,playing,selected,tool==peitto?1.5:v[3]);
                if(tool==riivi){
                    y=filter.tick(source,choice==0&&extra&&!playing?2:choice,amount);
                }else if(tool==peitto){
                    Stereo ref=rec->side->tick(key,frozen,playing,selected,1.5);
                    Stereo t=choice==2?ref:choice==3?mix(source,ref,.5f):source;
                    y=filter.tick(t,choice?1:0,1);
                }else if(tool==duck){
                    y=ducker.tick(x,key,v[2],v[3]);gr=std::max(gr,ducker.reduction);
                    rec->side->tick({ducker.env,ducker.reduction},false,false,0,0);
                }else if(tool==clip){
                    dry=delayed[cursor];delayed[cursor]=x;cursor=(cursor+1)%32;
                    y=shaper.tick(x,extra,drive,out);
                    rec->side->tick(y,false,false,0,0);
                }else{
                    float g=(autoGain?balance.tick(x,key):1.f)*drive;
                    Stereo ref{g*key.l,g*key.r};
                    rec->side->tick(ref,false,false,0,0);
                    cross+=slew*((choice&&side?1.f:0.f)-cross);
                    y=mix(x,choice==2?Stereo{.5f*(x.l-ref.l),.5f*(x.r-ref.r)}:ref,cross);
                }
                if(tool==duck||tool==clip){
                    cross+=slew*((choice?1.f:0.f)-cross);
                    y=mix(y,{dry.l-y.l,dry.r-y.r},cross);
                }
            }
            if(bypass)y=dry;
            l[i]=safe(y.l);if(r)r[i]=safe(y.r);
        }
        m.publish();if(rec->side)rec->side->publish();
        if(tool==master){meter=loud.moment;shortLU=loud.shortTerm;integrated=loud.integrated;peakDB=db(maximum);sampleDB=db(maxSample);}
        else{
            meter=tool==duck?gr:tool==reference?db(balance.gain):db(amax);
            keyDB=std::max(db(kmax),keyDB.load()-float(45*buffer.getNumSamples()/sr));
        }
    }
    void releaseResources()override{}
    bool acceptsMidi()const override{return false;}
    bool producesMidi()const override{return false;}
    bool isMidiEffect()const override{return false;}
    int getNumPrograms()override{return 1;}
    int getCurrentProgram()override{return 0;}
    void setCurrentProgram(int)override{}
    const String getProgramName(int)override{return {};}
    void changeProgramName(int,const String&)override{}
    double getTailLengthSeconds()const override{return tool==clip?.003:0.;}
    bool hasEditor()const override{return true;}
    AudioProcessorEditor* createEditor()override;
    void getStateInformation(MemoryBlock& b)override{
        if(auto xml=state.copyState().createXml())copyXmlToBinary(*xml,b);
    }
    void setStateInformation(const void* ptr,int n)override{
        if(auto xml=getXmlFromBinary(ptr,n);xml&&xml->hasTagName("Tutka"))state.replaceState(ValueTree::fromXml(*xml));
    }
};
#include "Editor.inl"
AudioProcessorEditor* Processor::createEditor(){return new Editor(*this);}
}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new tutka::Processor();}
