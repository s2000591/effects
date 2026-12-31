#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <array>
#include <atomic>
namespace scope {
using namespace juce;
// 10 ms peak envelopes packed into single atomic slots. No editor callbacks on the audio thread.
struct History {
    static constexpr unsigned size=512;
    std::array<std::atomic<unsigned>,size> ring{};
    std::atomic<unsigned> head{0};
    float in=0,out=0,gr=0;
    int tick=0,period=480;
    History(){for(auto& x:ring)x.store(0);}
    void prepare(double rate){period=std::max(1,int(rate*.01+.5));tick=0;in=out=gr=0;}
    void push(float a,float b,float reduction){
        in=std::max(in,a);out=std::max(out,b);gr=std::max(gr,reduction);
        if(++tick<period)return;
        auto level=[](float x){return unsigned(std::clamp(600.f+200*std::log10(std::max(1.e-6f,x)),0.f,720.f));};
        auto n=head.load(std::memory_order_relaxed);
        ring[n%size].store(level(in)|(level(out)<<10)|(unsigned(std::clamp(gr*10,0.f,999.f))<<20));
        head.store(n+1);tick=0;in=out=gr=0;
    }
};
struct Plot:Component,private Timer {
    History& source;
    TextButton pause{String::fromUTF8("Pysäytä")},zoom{"1 s"};
    std::array<unsigned,400> data{};
    int mouse=-1;
    float threshold=10;
    explicit Plot(History& h):source(h){
        for(auto* b:{&pause,&zoom}){addAndMakeVisible(b);b->setClickingTogglesState(true);}
        pause.onClick=[this]{pause.setButtonText(pause.getToggleState()?"Jatka":String::fromUTF8("Pysäytä"));};
        zoom.onClick=[this]{zoom.setButtonText(zoom.getToggleState()?"4 s":"1 s");};
        startTimerHz(30);
    }
    void resized()override{pause.setBounds(getWidth()-131,3,78,24);zoom.setBounds(getWidth()-49,3,45,24);}
    void timerCallback()override{
        if(!pause.getToggleState()){
            unsigned n=source.head.load();
            for(unsigned i=0;i<400;i++)data[i]=source.ring[(n-400+i)%History::size].load();
        }
        repaint();
    }
    void mouseMove(const MouseEvent& e)override{mouse=e.x;}
    void mouseExit(const MouseEvent&)override{mouse=-1;}
    void paint(Graphics& g)override{
        g.fillAll(Colour(0xff10191e));g.setFont(13.f);
        int start=zoom.getToggleState()?300:0;
        float w=float(getWidth()-52),h=float(getHeight()-56);
        auto y=[&](float db){return 31.f+h*std::clamp(-db/60.f,0.f,1.f);};
        auto x=[&](int i){return 43+w*(i-start)/(399-start);};
        auto value=[&](int i,int which){return float((data[i]>>(which*10))&1023)*.1f-(which==2?0.f:60.f);};
        for(int v:{0,-12,-24,-36,-48,-60}){
            g.setColour(Colour(0xff304047));g.drawHorizontalLine(int(y(float(v))),43,w+43);
            g.setColour(Colour(0xffadbcbc));g.drawText(String(v),0,int(y(float(v)))-7,36,14,Justification::centredRight);
        }
        if(threshold<=0){g.setColour(Colour(0xffbe87d6));g.drawHorizontalLine(int(y(threshold)),43,w+43);}
        int index=mouse<43?399:std::clamp(start+int((mouse-43)*(399-start)/w),start,399);
        if(mouse>=43){g.setColour(Colours::white.withAlpha(.5f));g.drawVerticalLine(int(x(index)),31,31+h);}
        for(int c=0;c<3;c++){
            Path path;
            for(int i=start;i<400;i++){
                float yy=y(c==2?-value(i,c):value(i,c));
                if(i==start)path.startNewSubPath(x(i),yy);else path.lineTo(x(i),yy);
            }
            g.setColour(Colour(c==0?0xff99acce:c==1?0xff73e6c6:0xffffac65));
            g.strokePath(path,PathStrokeType(c==0?2.4f:1.55f));
            String name=c==0?"Tulo ":c==1?"Ulos ":"Vaimennus ";
            g.drawText(name+String(value(index,c),1)+" dB",10+c*130,2,130,25,Justification::centredLeft);
        }
        g.setColour(Colour(0xffadbcbc));
        g.drawText(String((399-index)*.01,2)+" s sitten     /     huiput 10 ms     /     "+String((400-start)/100)+" s",43,getHeight()-23,getWidth()-50,22,Justification::centredLeft);
    }
};
}
