#include "../Source/Sadekone/TapMap.h"
#include <cstdio>
int main()
{
    kfx::Sadekone dsp;
    dsp.prepare (48000);
    for (int shape=0; shape<8; ++shape)
    for (int count=1; count<=16; ++count)
    for (int seed : {1, 17, 99})
    for (float rnd : {0.f, .61f, 1.f})
    {
        fxp::TapMap::Values p {};
        p[1]=(float) count; p[2]=(float) shape; p[3]=-.75f; p[4]=1;
        p[9]=3200; p[11]=.8f; p[12]=-5; p[13]=12; p[15]=rnd; p[16]=(float) seed;
        dsp.setPattern (shape); dsp.setTaps (count); dsp.setRandom (rnd, seed);
        dsp.setPitch (-5, 12, .07); dsp.setTime (12);
        float l=0,r=0; dsp.process (l,r);
        fxp::TapMap map (p,12,48000);
        for (int i=0; i<count; ++i)
        {
            auto t=map.taps[(size_t) i];
            if (std::abs (dsp.tapSeconds (i)-t.time)>1e-8 || std::abs (dsp.tapPitch (i)-t.pitch)>1e-8
                || t.level<0 || t.level>1 || std::abs (t.pan)>1 || t.hz<25 || t.hz>21600) return 1;
        }
    }
    std::puts ("1152 tap maps verified");
}
