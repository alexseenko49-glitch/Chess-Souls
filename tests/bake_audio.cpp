// Renders every synthesised clip to WAV for the mobile build: bake_audio <outDir>  (tools/android/build_apk.sh turns them into mp3)
#include "../engine/audio/synth.h"
#include <cstdio>
#include <cstdint>
#include <cmath>
#include <future>
using namespace ce;
static size_t save(const std::string& p,const StereoBuf& b){ FILE* f=std::fopen(p.c_str(),"wb"); if(!f) return 0; uint32_t n=(uint32_t)b.size()*4; auto w=[&](auto v){ std::fwrite(&v,sizeof v,1,f); };
  std::fwrite("RIFF",4,1,f); w(uint32_t(36+n)); std::fwrite("WAVEfmt ",8,1,f); w(uint32_t(16)); w(uint16_t(1)); w(uint16_t(2)); w(uint32_t(kRate)); w(uint32_t(kRate*4)); w(uint16_t(4)); w(uint16_t(16)); std::fwrite("data",4,1,f); w(n);
  std::vector<int16_t> d(b.size()*2); for(size_t i=0;i<b.size();i++){ d[i*2]=(int16_t)std::lround(std::fmin(1,std::fmax(-1,b.l[i]*0.8f))*32767); d[i*2+1]=(int16_t)std::lround(std::fmin(1,std::fmax(-1,b.r[i]*0.8f))*32767); } std::fwrite(d.data(),2,d.size(),f); std::fclose(f); return b.size(); }
int main(int c,char** v){ std::string out=c>1?v[1]:"."; std::vector<std::future<std::string>> j;
  for(auto& n:sfxNames()) j.push_back(std::async(std::launch::async,[n,out]{ return "s "+n+" "+std::to_string(save(out+"/"+n+".wav",synthSfx(n))); }));
  for(auto& n:musicNames()) j.push_back(std::async(std::launch::async,[n,out]{ return "m "+n+" "+std::to_string(save(out+"/music_"+n+".wav",synthMusic(n))); }));
  FILE* f=std::fopen((out+"/index.txt").c_str(),"w"); for(auto& x:j) std::fprintf(f,"%s\n",x.get().c_str()); std::fclose(f); return 0; }
