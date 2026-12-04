// Sadekoneen makrodemo (kehitysapu, ei JUCEa): g++ -std=c++17 -O2 -I. -Ilib/kirjasto/include tools/MacroDemo.cpp -o macro_demo
// Kirjoittaa sk05_sadekone_makro.wav nykyiseen hakemistoon
#include "Source/Common/FxEngine.h"
#include "Source/Sadekone/SadekoneAlgos.h"
#include <cstdio>
#include <random>
using namespace fxp;
int main(){const double fs=48000;auto defs=sadekoneAlgos();const auto& d=defs[0];auto A=macroSnapshot(d,false),B=macroSnapshot(d,true);
FxEngine e;e.init(defs);Globals g;g.mix=0.55f;g.sync=true;g.div=13;e.setGlobals(g);e.prepare(fs);
const double secs=24;const int n=(int)(secs*fs),blk=256;std::vector<float> L(n),R(n);
const int notes[8]={69,72,76,74,72,79,76,81};
for(int i=0;i<n;++i){double t=i/fs;if(t>21)continue;int k=(int)(t/0.25);double tt=t-k*0.25;double f=440*std::pow(2.0,(notes[k%8]-69-(k/16%2?5:0))/12.0);
double v=std::sin(2*M_PI*f*tt)*std::exp(-tt/0.08)*std::min(1.0,tt/0.002);if(k%4==3)v*=0.0;L[i]=R[i]=(float)(0.3*v);}
for(int i=0;i<n;i+=blk){double t=i/fs;double m=t<16?t/16:std::max(0.0,1-(t-16)/4.0);auto& v=e.values(0);for(size_t k=0;k<v.size();++k)v[k]=A[k]!=B[k]?morphValue(d.params[k],A[k],B[k],(float)m):d.params[k].def;
e.process(&L[i],&R[i],std::min(blk,n-i),120);}
float pk=0;for(int i=0;i<n;++i)pk=std::max(pk,std::max(std::abs(L[i]),std::abs(R[i])));float nm=0.8f/pk;
FILE*f=fopen("sk05_sadekone_makro.wav","wb");auto w32=[&](uint32_t x){fwrite(&x,4,1,f);};auto w16=[&](uint16_t x){fwrite(&x,2,1,f);};
fwrite("RIFF",1,4,f);w32(36+n*4);fwrite("WAVEfmt ",1,8,f);w32(16);w16(1);w16(2);w32(48000);w32(192000);w16(4);w16(16);fwrite("data",1,4,f);w32(n*4);
for(int i=0;i<n;++i)for(float s:{L[i],R[i]})w16((uint16_t)(int16_t)std::lround(std::clamp(s*nm,-1.f,1.f)*32767));fclose(f);printf("peak %f\n",pk);}
