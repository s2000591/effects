// Verify the actual Windows VST3 bundles before packaging. Run on the message
// thread, without an audio device. The directory argument is the Mix staging area.
#include <juce_audio_processors/juce_audio_processors.h>
#include <cmath>
#include <iostream>
#include <stdexcept>

namespace {
void require(bool ok, const char* message) {
    if (!ok) throw std::runtime_error(message);
}

void test(juce::VST3PluginFormat& format, const juce::File& dir, const juce::String& name) {
    std::cout << name << std::endl;
    juce::OwnedArray<juce::PluginDescription> types;
    format.findAllTypesForFile(types,dir.getChildFile(name+".vst3").getFullPathName());
    require(types.size()==1,"Expected one plugin in the bundle");
    juce::String message;
    constexpr int frames=256;
    auto plugin=format.createInstanceFromDescription(*types[0],48000,frames,message);
    if (!plugin) throw std::runtime_error(message.toStdString());
    if(name=="Riivinrauta"||name=="Mastermittari"||name=="Peitto"||name=="Vaisto"||name=="Leikkuri"||name=="Vertailu"){
        bool sc=name=="Peitto"||name=="Vaisto"||name=="Vertailu";
        if(sc){
            auto layout=plugin->getBusesLayout();
            require(layout.inputBuses.size()==2,"Sidechain missing");
            layout.inputBuses.set(1,juce::AudioChannelSet::stereo());
            require(plugin->setBusesLayout(layout),"Sidechain rejected");
        }
        plugin->prepareToPlay(48000,frames);
        juce::AudioBuffer<float> data(sc?4:2,frames);
        juce::MidiBuffer notes;
        for(int block=0;block<90;++block){
            data.clear();
            if(sc)data.setSample(2,0,.4f);
            for(int i=0;i<frames;++i)data.setSample(0,i,.125f);
            plugin->processBlock(data,notes);
            for(int i=0;i<frames;++i){
                auto x=data.getSample(0,i);
                require(std::isfinite(x)&&std::abs(data.getSample(1,i))<1e-5f,"Invalid output or crosstalk");
                if(name!="Vaisto"&&name!="Leikkuri")require(std::abs(x-.125f)<1e-5f,"Analyser changed audio");
            }
        }
        juce::MemoryBlock state;
        plugin->getStateInformation(state);
        require(state.getSize()>0,"Missing state");
        plugin->setStateInformation(state.getData(),int(state.getSize()));
        plugin->releaseResources();
        return;
    }
    if(name=="Vaihemittari") {
        auto layout=plugin->getBusesLayout();
        require(layout.inputBuses.size()==2,"Kick sidechain missing");
        layout.inputBuses.set(1,juce::AudioChannelSet::stereo());
        require(plugin->setBusesLayout(layout),"Kick sidechain rejected");
        plugin->prepareToPlay(48000,frames);
        juce::AudioBuffer<float> data(4,frames);
        juce::MidiBuffer notes;
        for(int block=0;block<5;++block){
            data.clear();
            if(!block)data.setSample(0,0,.25f);
            data.setSample(2,0,.4f);
            plugin->processBlock(data,notes);
            for(int i=0;i<frames;++i){
                const float expected=block*frames+i==576?.25f:0.f;
                require(std::abs(data.getSample(0,i)-expected)<1e-5f,"Wrong latency or kick leakage");
            }
        }
        plugin->releaseResources();
        return;
    }
    plugin->prepareToPlay(48000,frames);
    juce::AudioProcessorParameter* match=nullptr;
    for (auto* p:plugin->getParameters()) {
        if (p->getName(128).containsIgnoreCase("Auto Gain")) {
            require(!match,"Duplicate compensation controls");
            match=p;
        }
    }
    require((match!=nullptr)==(name!="Katto"),"Unexpected Auto Gain layout");
    juce::AudioBuffer<float> audio(2,frames);
    juce::MidiBuffer midi;
    auto play=[&](bool bypass){
        for(int block=0;block<40;++block){
            for(int i=0;i<frames;++i) {
                const float v=.23f*float(std::sin(.053*(block*frames+i)));
                audio.setSample(0,i,v);audio.setSample(1,i,-v*.6f);
            }
            if(bypass) plugin->processBlockBypassed(audio,midi);
            else plugin->processBlock(audio,midi);
            for(int ch=0;ch<2;++ch)for(int i=0;i<frames;++i)
                require(std::isfinite(audio.getSample(ch,i)),"Nonfinite output");
        }
    };
    play(false);
    if(match) {
        const float initial=match->getValue();
        const float other=initial>.5f?0.f:1.f;
        match->setValueNotifyingHost(other);
        play(false);
        juce::MemoryBlock state;
        plugin->getStateInformation(state);
        require(state.getSize()>0,"Empty state");
        match->setValueNotifyingHost(initial);
        play(false);
        require(std::abs(match->getValue()-initial)<.01f,"Switch failed");
        plugin->setStateInformation(state.getData(),int(state.getSize()));
        require(std::abs(match->getValue()-other)<.01f,"Auto Gain state did not restore");
    }
    play(true);play(false);
    plugin->releaseResources();
}
}
int main(int argc,char** argv){
    if(argc!=2)return 2;
    juce::ScopedJuceInitialiser_GUI gui;
    juce::VST3PluginFormat vst;
    try {
        juce::File dir(juce::String::fromUTF8(argv[1]));
        if(dir.getChildFile("Riivinrauta.vst3").exists()){
            for(auto name:{"Riivinrauta","Mastermittari","Peitto","Vaisto","Leikkuri","Vertailu"}) test(vst,dir,name);
        }else for(auto name:{"Vaihemittari","Isku","Spektriprassi","Vaakataso","Punnus","Puristin","Katto"})
            test(vst,dir,name);
    } catch (const std::exception& e) {
        std::cerr<<e.what()<<std::endl;
        return 1;
    }
}
