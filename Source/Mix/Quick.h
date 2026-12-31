#pragma once
#include "Dynamics.h"
#include "../Common/AutoGain.h"

namespace mixbus {
class Quick {
    kfx::Kompressori compressor;
    mixdsp::AutoGain compensation;
    float blend=1, level=1;
public:
    void prepare(double rate) {
        compressor.prepare(rate);
        compressor.setMakeup(false);  // use the measured correction only
        compensation.prepare(rate);
    }
    void configure(float amount, float speed, float character, float mix, float gain) {
        compressor.set(amount,speed,character,1);
        blend=mix;
        level=gain;
    }
    void process(float& l,float& r,bool enabled,bool difference,bool external=false,float sl=0,float srgt=0) {
        const float dl=l,dr=r;
        if(external)compressor.processSc(l,r,sl,srgt);else compressor.process(l,r);
        const float factor=compensation.process(dl,dr,l,r,enabled);
        if(difference) {
            l=dl-l; r=dr-r;
        } else {
            l=(dl+blend*(l*factor-dl))*level;
            r=(dr+blend*(r*factor-dr))*level;
        }
    }
    float gainReductionDb() const {return float(compressor.gainReductionDb());}
    float correctionDb() const {return compensation.correctionDb();}
};
}
