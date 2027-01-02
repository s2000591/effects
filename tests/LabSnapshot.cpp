#define MIX_KIND 0
#include "../Source/Lab/Plugin.cpp"
#include <iostream>
int main(){
 juce::ScopedJuceInitialiser_GUI gui;
 for(int hz:{44100,48000,96000}){
    for(int k=0;k<11;k++){
        auto p=std::make_unique<lab::Processor>(k);
        p->prepareToPlay(hz,513);
        juce::AudioBuffer<float> audio(2,513);
        juce::MidiBuffer midi;
        if(k>2)p->param[0]->setValueNotifyingHost(0);
        juce::MemoryBlock state;p->getStateInformation(state);
        if(k>2)p->param[0]->setValueNotifyingHost(1);
        p->setStateInformation(state.getData(),int(state.getSize()));
        if(k>2&&p->param[0]->get()!=0)return 5;
        int impulse=0;
        for(int block=0;block<10;block++){
            audio.clear();
            if(!block)audio.setSample(0,123,.5f);
            p->processBlock(audio,midi);
            for(int j=0;j<513;j++){
                float value=audio.getSample(0,j);
                if(!std::isfinite(value))return 6;
                if(std::abs(value)>.001f){
                    if(block*513+j!=123+p->getLatencySamples())return 7;
                    impulse++;
                }
            }
        }
        if(k!=lab::Split&&impulse!=1)return 8;
    }
 }
 auto a=std::make_unique<lab::Analysis>();
 for(int j=0;j<48000;j++){
    float s=.3f*std::sin(6.2831853f*110*j/48000);
    a->tick(s,s,lab::Bass);
 }
 if(a->note!=21)return 9;
 for(int j=0;j<48000;j++){
    float s=.3f*std::sin(6.2831853f*440*j/48000);
    a->tick(s,-s,lab::Width);
 }
 if(a->corr[5]>-.99f||a->side[5]<.99f)return 10;
 for(int k=0;k<11;k++){
 auto p=std::make_unique<lab::Processor>(k);p->prepareToPlay(48000,512);
 std::unique_ptr<lab::Editor> ed(new lab::Editor(*p));ed->sel=k==0?18:1;
 juce::MidiBuffer midi;juce::AudioBuffer<float> b(2,512);
 for(int j=0;j<440;j++){
 for(int i=0;i<512;i++){
 double t=(j*512+i)/48000.,x=k==1?0:fmod(t,2.4),f=32.7032*exp2((int(t*4)+7)/12.);
 float a=k==0?(int(t*4)==11?.76:.22)*sin(t*f*6.2831853):.62*sin(t*410)*exp(-x*2)+.32*sin(t*2700)*exp(-x*4)+.43*sin(t*17000)*exp(-x*7);
 b.setSample(0,i,a);b.setSample(1,i,k==1?a-.72*sin(t*2700)*exp(-x*4):a);
 }
 p->processBlock(b,midi);if(!std::isfinite(b.getMagnitude(0,512)))return 2;
 if(j%3==0)ed->timerCallback();
 }
 for(int light:{0,1}){if(light)ed->theme.onClick();
 auto img=ed->createComponentSnapshot(ed->getLocalBounds());
 juce::File f=juce::File::getCurrentWorkingDirectory().getChildFile("Lab-"+juce::String(k)+"-"+juce::String(light)+".png");f.deleteFile();juce::FileOutputStream stream(f);juce::PNGImageFormat().writeImageToStream(img,stream);}
 }
}
