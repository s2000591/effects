#include <juce_audio_utils/juce_audio_utils.h>
#include "Engine.h"
#include "Editor.h"

class Processor final : public juce::AudioProcessor {
    using Layout=juce::AudioProcessorValueTreeState::ParameterLayout;
    static Layout layout() {
        Layout list;
        list.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"p0",1},juce::String::fromUTF8("Mix"),float(0),float(1),float(0.6)));
        list.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"p1",1},juce::String::fromUTF8("Freeze"),false));
        list.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"p2",1},juce::String::fromUTF8("Feedback"),float(0),float(0.92),float(0)));
        list.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"p3",1},juce::String::fromUTF8("MIDI root"),float(0),float(127),float(60)));
        list.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"p4",1},juce::String::fromUTF8("Wear"),float(0),float(1),float(0)));
        list.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"p5",1},juce::String::fromUTF8("Cell rule"),juce::StringArray{"30","90","110","150"},1));
        list.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"p6",1},juce::String::fromUTF8("A / On"),true));
        list.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"p7",1},juce::String::fromUTF8("A / MIDI chord"),false));
        list.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"p8",1},juce::String::fromUTF8("A / Mode"),juce::StringArray{"Cloud","Rhythm","Transient","Cells","Weave"},0));
        list.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"p9",1},juce::String::fromUTF8("A / Lookback s"),float(0),float(30),float(0.3)));
        list.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"p10",1},juce::String::fromUTF8("A / Length ms"),float(8),float(600),float(140)));
        list.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"p11",1},juce::String::fromUTF8("A / Density"),float(1),float(64),float(16)));
        list.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"p12",1},juce::String::fromUTF8("A / Semitones"),float(-24),float(24),float(0)));
        list.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"p13",1},juce::String::fromUTF8("A / Reverse chance"),float(0),float(1),float(0.1)));
        list.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"p14",1},juce::String::fromUTF8("A / Spread"),float(0),float(1),float(0.6)));
        list.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"p15",1},juce::String::fromUTF8("A / Level"),float(0),float(1),float(0.5)));
        list.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"p16",1},juce::String::fromUTF8("B / On"),false));
        list.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"p17",1},juce::String::fromUTF8("B / MIDI chord"),false));
        list.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"p18",1},juce::String::fromUTF8("B / Mode"),juce::StringArray{"Cloud","Rhythm","Transient","Cells","Weave"},1));
        list.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"p19",1},juce::String::fromUTF8("B / Lookback s"),float(0),float(30),float(0.5)));
        list.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"p20",1},juce::String::fromUTF8("B / Length ms"),float(8),float(600),float(75)));
        list.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"p21",1},juce::String::fromUTF8("B / Density"),float(1),float(64),float(16)));
        list.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"p22",1},juce::String::fromUTF8("B / Semitones"),float(-24),float(24),float(0)));
        list.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"p23",1},juce::String::fromUTF8("B / Reverse chance"),float(0),float(1),float(0.1)));
        list.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"p24",1},juce::String::fromUTF8("B / Spread"),float(0),float(1),float(0.6)));
        list.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"p25",1},juce::String::fromUTF8("B / Level"),float(0),float(1),float(0.5)));
        list.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"p26",1},juce::String::fromUTF8("C / On"),false));
        list.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"p27",1},juce::String::fromUTF8("C / MIDI chord"),false));
        list.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"p28",1},juce::String::fromUTF8("C / Mode"),juce::StringArray{"Cloud","Rhythm","Transient","Cells","Weave"},3));
        list.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"p29",1},juce::String::fromUTF8("C / Lookback s"),float(0),float(30),float(1)));
        list.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"p30",1},juce::String::fromUTF8("C / Length ms"),float(8),float(600),float(200)));
        list.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"p31",1},juce::String::fromUTF8("C / Density"),float(1),float(64),float(16)));
        list.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"p32",1},juce::String::fromUTF8("C / Semitones"),float(-24),float(24),float(0)));
        list.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"p33",1},juce::String::fromUTF8("C / Reverse chance"),float(0),float(1),float(0.1)));
        list.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"p34",1},juce::String::fromUTF8("C / Spread"),float(0),float(1),float(0.6)));
        list.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"p35",1},juce::String::fromUTF8("C / Level"),float(0),float(1),float(0.5)));
        list.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"p36",1},juce::String::fromUTF8("D / On"),false));
        list.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"p37",1},juce::String::fromUTF8("D / MIDI chord"),false));
        list.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"p38",1},juce::String::fromUTF8("D / Mode"),juce::StringArray{"Cloud","Rhythm","Transient","Cells","Weave"},4));
        list.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"p39",1},juce::String::fromUTF8("D / Lookback s"),float(0),float(30),float(2)));
        list.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"p40",1},juce::String::fromUTF8("D / Length ms"),float(8),float(600),float(350)));
        list.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"p41",1},juce::String::fromUTF8("D / Density"),float(1),float(64),float(16)));
        list.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"p42",1},juce::String::fromUTF8("D / Semitones"),float(-24),float(24),float(0)));
        list.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"p43",1},juce::String::fromUTF8("D / Reverse chance"),float(0),float(1),float(0.1)));
        list.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"p44",1},juce::String::fromUTF8("D / Spread"),float(0),float(1),float(0.6)));
        list.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"p45",1},juce::String::fromUTF8("D / Level"),float(0),float(1),float(0.5)));
        for(int i=0;i<4;i++)
            list.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{hiu::id(46+i),1},
                juce::String::charToString(juce::juce_wchar('A'+i))+" / Pan",-1.f,1.f,0.f));
        list.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"p50",1},"Rain",0.f,1.f,0.f));
        list.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"p51",1},"Wind",-1.f,1.f,0.f));
        list.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"p52",1},"Dry time",.2f,12.f,3.f));
        const char* names[]={"Temperature","Vapour","Lightning","Gravity"};
        for(int i=0;i<4;i++)
            list.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{hiu::id(53+i),1},
                names[i],i==0?-1.f:0.f,1.f,0.f));
        list.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"p57",1},"Water cycle",false));
        list.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"p58",1},"Collide",false));
        list.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"p59",1},"Bond time",.04f,.6f,.18f));
        list.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"p60",1},"Charge",0.f,1.f,0.f));
        list.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"p61",1},"Magnetic field",-1.f,1.f,0.f));
        list.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"p62",1},"Life",false));
        return list;
    }
    juce::AudioProcessorValueTreeState state{*this,nullptr,"Parameters",layout()};
    std::array<std::atomic<float>*,63> values{};
    hiu::Engine engine;
    hiu::DisplayPort screen;
public:
    Processor(): AudioProcessor(BusesProperties().withInput("In",juce::AudioChannelSet::stereo(),true)
            .withOutput("Out",juce::AudioChannelSet::stereo(),true)) {
        for(int i=0;i<int(values.size());++i) values[i]=state.getRawParameterValue(juce::String("p")+juce::String(i));
    }
    const juce::String getName() const override { return "Hiukkanen"; }
    bool acceptsMidi() const override {return true;}
    bool producesMidi() const override {return false;}
    bool isMidiEffect() const override {return false;}
    double getTailLengthSeconds() const override {return 30.;}
    int getNumPrograms() override {return 1;}
    int getCurrentProgram() override {return 0;}
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override {return "Init";}
    void changeProgramName(int,const juce::String&) override {}
    bool hasEditor() const override {return true;}
    juce::AudioProcessorEditor* createEditor() override {return new hiu::Editor(*this,state,screen);}
    void getStateInformation(juce::MemoryBlock& b) override {
        if(auto xml=state.copyState().createXml()) copyXmlToBinary(*xml,b);
    }
    void setStateInformation(const void* data,int bytes) override {
        if(auto xml=getXmlFromBinary(data,bytes))
            if(xml->hasTagName("Parameters")) state.replaceState(juce::ValueTree::fromXml(*xml));
    }
    bool isBusesLayoutSupported(const BusesLayout& b) const override {
        return b.getMainOutputChannelSet()==juce::AudioChannelSet::stereo() && b.getMainInputChannelSet()==b.getMainOutputChannelSet();
    }
    void prepareToPlay(double sr,int) override {
        engine.prepare(sr);
    }
    void releaseResources() override {}
    void processBlock(juce::AudioBuffer<float>& audio,juce::MidiBuffer& midi) override {
        juce::ScopedNoDenormals noDenormals;
        auto& p=engine.p; int rule;
        for(int i=0;i<4;i++) p.pan[i]=values[46+i]->load();
        p.rain=values[50]->load(); p.wind=values[51]->load(); p.dry=values[52]->load();
        p.temp=values[53]->load();p.vapour=values[54]->load();
        p.bolt=values[55]->load();p.gravity=values[56]->load();p.cycle=values[57]->load()>.5f;
        p.collide=values[58]->load()>.5f;p.bond=values[59]->load();
        p.charge=values[60]->load();p.field=values[61]->load();
        p.life=values[62]->load()>.5f;
        engine.splash(screen.takeDrops());
        p.mix = values[0]->load();
        p.freeze = values[1]->load();
        p.feedback = values[2]->load();
        p.root = values[3]->load();
        p.wear = values[4]->load();
        rule = values[5]->load();
        p.h[0].enabled = values[6]->load();
        p.h[0].midi = values[7]->load();
        p.h[0].mode = values[8]->load();
        p.h[0].age = values[9]->load();
        p.h[0].size = values[10]->load();
        p.h[0].density = values[11]->load();
        p.h[0].tune = values[12]->load();
        p.h[0].reverse = values[13]->load();
        p.h[0].spread = values[14]->load();
        p.h[0].gain = values[15]->load();
        p.h[1].enabled = values[16]->load();
        p.h[1].midi = values[17]->load();
        p.h[1].mode = values[18]->load();
        p.h[1].age = values[19]->load();
        p.h[1].size = values[20]->load();
        p.h[1].density = values[21]->load();
        p.h[1].tune = values[22]->load();
        p.h[1].reverse = values[23]->load();
        p.h[1].spread = values[24]->load();
        p.h[1].gain = values[25]->load();
        p.h[2].enabled = values[26]->load();
        p.h[2].midi = values[27]->load();
        p.h[2].mode = values[28]->load();
        p.h[2].age = values[29]->load();
        p.h[2].size = values[30]->load();
        p.h[2].density = values[31]->load();
        p.h[2].tune = values[32]->load();
        p.h[2].reverse = values[33]->load();
        p.h[2].spread = values[34]->load();
        p.h[2].gain = values[35]->load();
        p.h[3].enabled = values[36]->load();
        p.h[3].midi = values[37]->load();
        p.h[3].mode = values[38]->load();
        p.h[3].age = values[39]->load();
        p.h[3].size = values[40]->load();
        p.h[3].density = values[41]->load();
        p.h[3].tune = values[42]->load();
        p.h[3].reverse = values[43]->load();
        p.h[3].spread = values[44]->load();
        p.h[3].gain = values[45]->load();
        constexpr int rules[]={30,90,110,150};
        p.rule=rules[std::clamp(rule,0,3)];
        if(auto* ph=getPlayHead()) if(auto pos=ph->getPosition())
            if(auto bpm=pos->getBpm()) p.bpm=float(std::clamp(*bpm,10.,600.));
        auto* l=audio.getWritePointer(0);
        auto* r=audio.getWritePointer(1);
        int start=0;
        auto render=[&](int end) {
            for(int j=start;j<end;++j) {
                auto out=engine.tick({l[j],r[j]});
                l[j]=out.l; r[j]=out.r;
            }
            start=end;
        };
        for(auto event:midi) {
            if(event.numBytes>3) continue;
            render(std::clamp(event.samplePosition,start,audio.getNumSamples()));
            auto m=event.getMessage();
            if(m.isNoteOn() || m.isNoteOff()) engine.key(m.getNoteNumber(),m.isNoteOn()?m.getFloatVelocity():0.f);
            if(m.isAllNotesOff() || m.isAllSoundOff()) engine.silence();
        }
        render(audio.getNumSamples());
        screen.publish(engine);
        midi.clear();
    }
};
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new Processor(); }
