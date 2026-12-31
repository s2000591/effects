// Exercise the actual editor offscreen, with a deterministic input and no audio device.
#include "../Source/Hiukkanen/Plugin.cpp"
#include <iostream>

static bool save(juce::Component& editor, const juce::String& name) {
    std::cerr<<"Render "<<name<<std::endl;
    auto picture=editor.createComponentSnapshot(editor.getLocalBounds());
    auto file=juce::File::getCurrentWorkingDirectory().getChildFile("Hiukkanen-"+name+".png");
    file.deleteFile();
    juce::FileOutputStream stream(file);
    return stream.openedOk() && juce::PNGImageFormat().writeImageToStream(picture,stream);
}

int main() {
    std::cerr<<"Initialise JUCE"<<std::endl;
    juce::ScopedJuceInitialiser_GUI gui;
    Processor processor;
    processor.setPlayConfigDetails(2,2,48000,800);
    processor.prepareToPlay(48000,800);
    std::cerr<<"Opening editor, parameters: "<<processor.getParameters().size()<<std::endl;
    std::unique_ptr<juce::AudioProcessorEditor> editor(processor.createEditor());
    if(!editor || processor.getParameters().size()!=63) return 1;
    auto& ui=static_cast<hiu::Editor&>(*editor);
    auto* preset=dynamic_cast<juce::ComboBox*>(ui.findChildWithID("factory"));
    auto* view=dynamic_cast<juce::ComboBox*>(ui.findChildWithID("view"));
    if(!preset || !view){std::cerr<<"Missing menu"<<std::endl;return 2;}
    std::cerr<<"Menus OK"<<std::endl;
    juce::AudioBuffer<float> in(2,800);
    juce::MidiBuffer midi;
    bool arcSaved=false;
    for(int tick=0;tick<1860;tick++){
        if(tick==0 || tick==900)
            preset->setSelectedId(tick==0?1:3,juce::sendNotificationSync);
        if(tick==340 || tick==490){
            auto* life=dynamic_cast<juce::TextButton*>(ui.findChildWithID("life"));
            if(!life)return 25;
            life->setToggleState(tick==340,juce::sendNotificationSync);
            view->setSelectedId(tick==340?5:1,juce::sendNotificationSync);
        }
        if(tick==500) view->setSelectedId(3,juce::sendNotificationSync);
        if(tick==550) view->setSelectedId(5,juce::sendNotificationSync);
        if(tick==551){
            auto* collide=dynamic_cast<juce::TextButton*>(ui.findChildWithID("collide"));
            auto* bond=dynamic_cast<juce::Slider*>(ui.findChildWithID("bond"));
            if(!collide || !bond || !collide->isVisible())return 19;
            collide->setToggleState(true,juce::sendNotificationSync);
            bond->setValue(.16,juce::sendNotificationSync);
        }
        if(tick==560){
            for(int j=50;j<=52;j++){
                auto* slider=dynamic_cast<juce::Slider*>(ui.findChildWithID("p"+juce::String(j)));
                if(!slider || !slider->isVisible()) return 15;
                slider->setValue(j==50?.85:j==51?.42:3.,juce::sendNotificationSync);
            }
        }
        auto setWeather=[&](int n,double v){
            auto* s=dynamic_cast<juce::Slider*>(ui.findChildWithID("p"+juce::String(n)));
            if(s) s->setValue(v,juce::sendNotificationSync);
        };
        if(tick==560){setWeather(60,1);setWeather(61,-.58);}
        if(tick==670){setWeather(50,0);setWeather(53,-1);}
        if(tick==755){setWeather(53,1);setWeather(54,1);}
        if(tick==807){setWeather(56,.92);setWeather(55,.7);}
        if(tick==820) view->setSelectedId(2,juce::sendNotificationSync);
        for(int i=0;i<800;i++){
            double t=(tick*800+i)/48000.;
            float v=float((.3+.23*std::sin(t*3))*std::sin(juce::MathConstants<double>::twoPi*220*t+13*std::sin(t*70))
                         +.18*std::sin(t*2764.6));
            in.setSample(0,i,v); in.setSample(1,i,v);
        }
        processor.processBlock(in,midi);
        ui.refreshDisplay();
        if(tick==482){
            if(!ui.born() || !save(ui,"Life"))return 26;
            auto* toggle=dynamic_cast<juce::TextButton*>(ui.findChildWithID("expand"));
            if(!toggle || !toggle->onClick)return 27;
            toggle->onClick();
            if(!save(ui,"Life-Expanded"))return 28;
            toggle->onClick();
        }
        if(tick==499 && !ui.hasGrains()){std::cerr<<"No active grains"<<std::endl;return 3;}
        if(tick==499 && !save(ui,"Cloud")) return 9;
        if(tick==549){
            if(!save(ui,"Orbit")) return 4;
            auto* toggle=dynamic_cast<juce::TextButton*>(ui.findChildWithID("expand"));
            if(!toggle || !toggle->onClick) return 10;
            toggle->onClick();
            if(!save(ui,"Orbit-Expanded")) return 11;
            toggle->onClick();
        }
        if(tick==576 && !save(ui,"Charge"))return 22;
        if(!arcSaved && ui.arcCount()){
            if(!save(ui,"Arc"))return 23;
            arcSaved=true;
        }
        if(tick==559 && !save(ui,"Bounce"))return 20;
        if(tick==640 && !save(ui,"Droplets"))return 21;
        if(tick==669){
            if(view->getText()!="Nebula" || !ui.hasGrains() || !save(ui,"Nebula")) return 12;
            auto* toggle=dynamic_cast<juce::TextButton*>(ui.findChildWithID("expand"));
            if(!toggle || !toggle->onClick) return 13;
            toggle->onClick();
            if(!save(ui,"Nebula-Expanded")) return 14;
            toggle->onClick();
        }
        if(tick==750 && !save(ui,"Frost"))return 16;
        if(tick==803 && !save(ui,"Thaw"))return 17;
        if(tick==811 && !save(ui,"Storm"))return 18;
        if(tick==899 && !save(ui,"Spectrum")) return 5;
    }
    if(!arcSaved)return 24;
    if(!save(ui,"Weave")) return 6;
    ui.setSize(940,680);
    if(!save(ui,"Small")) return 7;
    editor.reset();
    processor.processBlock(in,midi);
    editor.reset(processor.createEditor());
    if(!editor) return 8;
    editor.reset();
    processor.releaseResources();
    std::cout<<"Hiukkanen editor: 63 parameters, five views, resize and reopen OK\n";
}
