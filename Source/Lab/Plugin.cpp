#include <juce_audio_utils/juce_audio_utils.h>
#include "Analysis.h"
namespace lab {
using namespace juce;
constexpr const char* names[]={"Paino","Leveys","Häntä","Portti","Silottaja","Sihti","Ojentaja","Erottelija","Ankkuri","Kuivain","Puhdistaja"};
constexpr const char* descriptions[]={
 "Basson voimakkain sävel   /   C1 – H3","Korrelaatio ja sivusignaalin osuus","Vaimeneminen iskun jälkeen",
 "Kohinaportti  /  5 dB hystereesi, 40 ms pito","Paikallisten spektrihuippujen vaimennus",
 "S-äänet ja terävät ylätaajuudet","Hidas tasontasaus  /  enintään +9,5 dB",
 "Jatkuva ääni vasemmalla, alukkeet oikealla","Basson toinen harmoninen","Vaimenevien taajuuksien lyhennys",
 "Opeta pelkällä pohjakohinalla, vapauta ennen musiikkia"};
struct Editor;
struct Processor final:AudioProcessor{
    static BusesProperties buses(int k){
        auto io=BusesProperties().withInput("In",AudioChannelSet::stereo(),true).withOutput("Out",AudioChannelSet::stereo(),true);
        if(k==Gate)io=io.withInput("Key",AudioChannelSet::stereo(),false);
        return io;
    }
    const int kind;
    Engine engine;
    std::array<AudioParameterFloat*,3> param{};
    AudioParameterBool* learn=nullptr;
    std::atomic<int> monitor{0},selection{0};
    std::atomic<bool> diff{false},visible{false};
    std::atomic<float> tempo{120},rate{48000};
    struct Pair{float l,r;};
    AbstractFifo fifo{65536};
    std::vector<Pair> samples=std::vector<Pair>(65536);

    std::atomic<int> profileState{0};
    std::array<std::atomic<float>,N/2+1> saved{};
    explicit Processor(int k):AudioProcessor(buses(k)),kind(k){
        for(auto& f:saved)f.store(0);
        if(k<=Tail)return;
        const char* labels[]={k==Split?"Alukkeet":"Määrä",k==Gate?"Kynnys":k==Ride?"Tavoite":k==Anchor||k==Ess?"Taajuus":k==Dry?"Muisti":"Herkkyys","Mix"};
        for(int i=0;i<3;i++){
            float lo=0,hi=100,v=i==2?100.f:i==0?(k==Gate||k==Split?100.f:65.f):50.f;
            if(i==1){
                if(k==Gate||k==Ride){lo=-65;hi=-10;v=k==Gate?-40:-23;}
                if(k==Ess){lo=3000;hi=10000;v=6000;}
                if(k==Anchor){lo=45;hi=180;v=100;}
                if(k==Dry){lo=40;hi=540;v=220;}
            }
            addParameter(param[i]=new AudioParameterFloat(ParameterID{"lab"+String(i),1},String::fromUTF8(labels[i]),lo,hi,v));
        }
        if(k==Clean)addParameter(learn=new AudioParameterBool(ParameterID{"learn",1},"Opeta",false));
    }
    const String getName()const override{return String::fromUTF8(names[kind]);}
    bool acceptsMidi()const override{return false;}
    bool producesMidi()const override{return false;}
    bool isMidiEffect()const override{return false;}
    double getTailLengthSeconds()const override{return .15;}
    int getNumPrograms()override{return 1;}
    int getCurrentProgram()override{return 0;}
    void setCurrentProgram(int)override{}
    const String getProgramName(int)override{return {};}
    void changeProgramName(int,const String&)override{}
    bool hasEditor()const override{return true;}
    AudioProcessorEditor* createEditor()override;
    bool isBusesLayoutSupported(const BusesLayout& x)const override{
        int ch=x.getMainInputChannelSet().size();
        return ch>=1&&ch<=2&&x.getMainOutputChannelSet()==x.getMainInputChannelSet()&&(kind!=Gate||x.getChannelSet(true,1).size()<=2);
    }
    void prepareToPlay(double sr,int)override{rate=float(sr);engine.reset(float(sr));setLatencySamples(Engine::spectral(kind)?N:0);}
    void releaseResources()override{}
    void getStateInformation(MemoryBlock& data)override{
        MemoryOutputStream out(data,false);out.writeInt(17000+kind);
        if(kind>Tail)for(auto p:param)out.writeFloat(p->convertTo0to1(p->get()));
        if(learn)for(auto& x:saved)out.writeFloat(x.load());
    }
    void setStateInformation(const void* bytes,int n)override{
        if(!bytes||n!=4+(kind>Tail?12:0)+(learn?4*int(saved.size()):0))return;
        MemoryInputStream in(bytes,size_t(n),false);if(in.readInt()!=17000+kind)return;
        if(kind>Tail)for(auto p:param){float x=in.readFloat();if(x>=0&&x<=1)p->setValueNotifyingHost(x);}
        if(learn){
            for(auto& f:saved){float x=in.readFloat();f=(x>=0&&x<1.e8f)?x:0;}
            profileState=1;
        }
    }
    void processBlock(AudioBuffer<float>& audio,MidiBuffer&)override{
        ScopedNoDenormals no;
        if(auto* ph=getPlayHead())if(auto pos=ph->getPosition())if(auto bpm=pos->getBpm())if(*bpm>0)tempo=float(*bpm);
        auto bus=getBusBuffer(audio,true,0);
        bool stereo=bus.getNumChannels()==2;
        bool key=kind==Gate&&getChannelCountOfBus(true,1)>0;
        int sel=selection.load();
        float f=kind==Bass?32.7032f*std::exp2(sel/12.f):std::sqrt(edge[sel]*edge[sel+1]);
        float ratio=kind==Bass?1.18f:edge[sel+1]/f;
        if(kind==Tail){
            int lo=sel<3?0:sel<7?3:7,hi=lo==0?3:lo==3?7:12;
            f=std::sqrt(edge[lo]*edge[hi]);ratio=edge[hi]/f;
        }
        if(learn&&profileState.exchange(0))for(size_t i=0;i<saved.size();i++)engine.st.noise[i]=saved[i].load();
        bool learning=learn&&learn->get();
        float a=1,b=.5f,mix=1;
        if(kind>Tail){a=param[0]->convertTo0to1(param[0]->get());b=param[1]->convertTo0to1(param[1]->get());mix=param[2]->convertTo0to1(param[2]->get());}
        for(int base=0;base<audio.getNumSamples();base+=512){
            int n=std::min(512,audio.getNumSamples()-base);
            float temp[512],side[512],dry[512];
            auto* l=bus.getWritePointer(0,base);
            auto* r=stereo?bus.getWritePointer(1,base):temp;
            if(!stereo)std::copy_n(l,n,temp);
            if(key){
                auto sc=getBusBuffer(audio,true,1);
                for(int j=0;j<n;j++)side[j]=std::max(std::abs(sc.getSample(0,j+base)),std::abs(sc.getSample(sc.getNumChannels()-1,j+base)));
            }
            bool capture=visible.load()&&fifo.getFreeSpace()>=n;
            if(capture&&kind<=Tail)push(l,r,n);
            if(capture&&kind>Tail)std::copy_n(l,n,dry);
            engine.run(kind,l,r,key?side:nullptr,n,a,b,mix,diff,learning,monitor,f,ratio);
            if(capture&&kind>Tail)push(dry,l,n);
        }
        if(learning)for(size_t i=0;i<saved.size();i++)saved[i]=engine.st.noise[i];
    }
    void push(const float* l,const float* r,int n){
        int i=0;auto w=fifo.write(n);w.forEach([&](int j){samples[j]={l[i],r[i]};i++;});
    }
};
#include "Editor.h"
AudioProcessorEditor* Processor::createEditor(){return new Editor(*this);}
}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new lab::Processor(MIX_KIND);}
