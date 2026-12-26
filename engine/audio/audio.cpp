#include "audio.h"
#include "synth.h"
#define MA_NO_ENCODING
#define MA_NO_FLAC
#define MA_NO_GENERATION
#define MA_NO_RESOURCE_MANAGER
#define MA_NO_NODE_GRAPH
#define MA_NO_ENGINE
#include "../../third_party/miniaudio.h"
#include <atomic>
#include <filesystem>
#include <fstream>
#include <map>
#include <mutex>
#include <thread>
#include <vector>
namespace ce {
using Clip=std::shared_ptr<const StereoBuf>;
struct Audio::Impl {
  struct Play { Clip c; double pos=0; float rate=1,gl=0,gr=0,lp=1,sl=0,sr=0; };
  struct Track { std::string name; Clip c; size_t pos=0; float gain=0,target=0; };
  ma_device dev{}; bool hasDev=false,ready=false; std::mutex m; std::map<std::string,Clip> clips,voices; std::vector<Play> plays; std::vector<Track> tracks; std::string wantMusic; Play speech; bool speaking=false;
  float vMaster=0.8f,vMusic=0.6f,vSfx=0.9f,vVoice=1,duck=1,limiter=1; Vec3 pos,fwd{0,0,1}; std::string dir; std::vector<std::thread> workers; std::atomic<bool> stop{false}; std::map<std::string,double> last; double now=0;
  std::map<std::string,size_t> baked; std::vector<std::string> bakedSfx; std::string loadingTrack;   // assets/baked: pre-rendered clips, music is decoded only while it is needed
  static void callback(ma_device* d,void* out,const void*,ma_uint32 n){ static_cast<Impl*>(d->pUserData)->mix((float*)out,n); }
  void mix(float* out,unsigned n){
    std::fill(out,out+n*2,0.f); std::lock_guard<std::mutex> g(m);
    for(auto& t:tracks){ if(!t.c||t.c->size()==0) continue; size_t N=t.c->size(); for(unsigned i=0;i<n;i++){ t.gain+=(t.target>t.gain?1:-1)*std::min(std::fabs(t.target-t.gain),1.f/(1.8f*kRate)); float v=t.gain*t.gain*(3-2*t.gain)*vMusic*duck; out[i*2]+=t.c->l[t.pos]*v; out[i*2+1]+=t.c->r[t.pos]*v; if(++t.pos>=N) t.pos=0; } }
    tracks.erase(std::remove_if(tracks.begin(),tracks.end(),[](const Track& t){return t.target<=0&&t.gain<=0;}),tracks.end());
    float dt=speaking?0.38f:1.f; for(unsigned i=0;i<n;i++) duck+=(dt-duck)*0.00008f;
    auto run=[&](Play& p,float bus){ const auto& c=*p.c; size_t N=c.size(); for(unsigned i=0;i<n;i++){ size_t k=(size_t)p.pos; if(k+1>=N) return false; float f=(float)(p.pos-k),l=c.l[k]+(c.l[k+1]-c.l[k])*f,r=c.r[k]+(c.r[k+1]-c.r[k])*f; p.sl+=(l-p.sl)*p.lp; p.sr+=(r-p.sr)*p.lp; out[i*2]+=p.sl*p.gl*bus; out[i*2+1]+=p.sr*p.gr*bus; p.pos+=p.rate; } return true; };
    for(size_t i=0;i<plays.size();){ if(!run(plays[i],vSfx)){ plays[i]=std::move(plays.back()); plays.pop_back(); } else i++; }
    if(speaking&&!run(speech,vVoice)) speaking=false;
    for(unsigned i=0;i<n;i++){ float a=out[i*2]*vMaster,b=out[i*2+1]*vMaster,pk=std::max(std::fabs(a),std::fabs(b)),need=pk>0.92f?0.92f/pk:1.f; limiter=need<limiter?need:limiter+(1-limiter)*0.00012f; out[i*2]=a*limiter; out[i*2+1]=b*limiter; } }
  void start(const std::string& n,Vec3 at,bool spatial,float vol,float pitch,float radius){
    std::lock_guard<std::mutex> g(m); auto it=clips.find(n); if(it==clips.end()) return; auto& l=last[n]; if(l>0&&now-l<0.03) return; l=now+1e-6; // collapse same-frame duplicates
    Play p; p.c=it->second; p.rate=clampf(pitch,0.25f,4); p.gl=p.gr=vol;
    if(spatial){ Vec3 d=at-pos; float dist=length(d); if(dist>radius*1.6f) return; float a=1/(1+2.5f*(dist/radius)*(dist/radius)); a*=clampf((radius*1.6f-dist)/(radius*0.4f),0,1); Vec3 r=normalize(cross(fwd,{0,1,0})); float pan=dist>0.5f?dot(d,r)/dist*clampf(dist/4,0,1)*0.75f:0; p.gl=vol*a*std::sqrt((1-pan)); p.gr=vol*a*std::sqrt((1+pan)); p.lp=clampf(1.15f-dist/radius*0.9f,0.18f,1); }
    if(plays.size()>=48){ size_t q=0; for(size_t i=1;i<plays.size();i++) if(plays[i].gl+plays[i].gr<plays[q].gl+plays[q].gr) q=i; if(plays[q].gl+plays[q].gr>p.gl+p.gr) return; plays[q]=std::move(p); } else plays.push_back(std::move(p)); }
  bool readBaked(){ std::ifstream f(dir+"/baked/index.txt"); std::string t,n; size_t len; while(f>>t>>n>>len){ std::string k=t=="m"?"music_"+n:n; baked[k]=len; if(t=="s") bakedSfx.push_back(n); } return !baked.empty(); }
  Clip decodeBaked(const std::string& k){ const size_t SKIP=1105; size_t n=baked[k]; Clip c=decode(k,"/baked/",SKIP+n); if(!c||c->size()<=SKIP) return nullptr; auto b=std::make_shared<StereoBuf>(*c); // mp3 encoder delay
    for(auto* v:{&b->l,&b->r}){ v->erase(v->begin(),v->begin()+SKIP); v->resize(n,0.f); for(float& x:*v) x*=1.25f; } return b; }
  Clip decode(const std::string& id,const char* sub="/voice/",size_t cap=(size_t)kRate*60){
    std::ifstream f(dir+sub+id+".mp3",std::ios::binary); if(!f) return nullptr; std::vector<char> data((std::istreambuf_iterator<char>(f)),{}); if(data.empty()) return nullptr;
    ma_decoder_config cfg=ma_decoder_config_init(ma_format_f32,2,kRate); ma_decoder d; if(ma_decoder_init_memory(data.data(),data.size(),&cfg,&d)!=MA_SUCCESS) return nullptr; auto b=std::make_shared<StereoBuf>(); std::vector<float> tmp(8192*2); for(;;){ ma_uint64 got=0; ma_decoder_read_pcm_frames(&d,tmp.data(),8192,&got); if(!got) break; for(ma_uint64 i=0;i<got;i++){ b->l.push_back(tmp[i*2]); b->r.push_back(tmp[i*2+1]); } if(b->size()>cap) break; } ma_decoder_uninit(&d); return b->size()?b:nullptr; }
  void pump(){ // start the wanted track as soon as it has been synthesised
    if(wantMusic.empty()) return; for(auto& t:tracks) if(t.name==wantMusic&&t.target>0) return; auto it=clips.find(wantMusic); if(it==clips.end()){ if(!baked.empty()&&loadingTrack.empty()&&baked.count("music_"+wantMusic)){ loadingTrack=wantMusic; std::string n=wantMusic; workers.emplace_back([this,n]{ Clip c=decodeBaked("music_"+n); std::lock_guard<std::mutex> g(m); if(c) clips[n]=c; else baked.erase("music_"+n); loadingTrack.clear(); }); } return; }
    if(!baked.empty()) for(auto i=clips.begin();i!=clips.end();){ bool used=!baked.count("music_"+i->first)||i->first==wantMusic; for(auto& t:tracks) used|=t.name==i->first; if(used) ++i; else i=clips.erase(i); }
    for(auto& t:tracks) if(t.name==wantMusic){ t.target=1; return; } Track t; t.name=wantMusic; t.c=it->second; t.target=1; tracks.push_back(t); }
};
Audio::Audio():d(std::make_unique<Impl>()){}
Audio::~Audio(){ d->stop=true; if(d->hasDev) ma_device_uninit(&d->dev); for(auto& t:d->workers) t.join(); }
bool Audio::init(const std::string& assetDir,bool nullDevice){
  d->dir=assetDir; d->ready=true; if(nullDevice) return true;
  Impl* p=d.get(); auto put=[p](const std::string& n,StereoBuf b){ auto c=std::make_shared<StereoBuf>(std::move(b)); std::lock_guard<std::mutex> g(p->m); p->clips[n]=c; };
  if(p->readBaked()) p->workers.emplace_back([p]{ for(auto& n:p->bakedSfx){ if(p->stop) return; Clip c=p->decodeBaked(n); if(c){ std::lock_guard<std::mutex> g(p->m); p->clips[n]=c; } } });
  else {
  p->workers.emplace_back([p,put]{ for(auto& n:sfxNames()){ if(p->stop) return; put(n,synthSfx(n)); } });
  p->workers.emplace_back([p,put]{ for(auto& n:musicNames()){ if(p->stop) return; put(n,synthMusic(n)); } }); }
  p->workers.emplace_back([p]{ std::error_code ec; for(auto& e:std::filesystem::directory_iterator(p->dir+"/voice",ec)){ if(p->stop) return; if(e.path().extension()!=".mp3") continue; std::string id=e.path().stem().string(); if(auto c=p->decode(id)){ std::lock_guard<std::mutex> g(p->m); p->voices[id]=c; } } });
  ma_device_config cfg=ma_device_config_init(ma_device_type_playback); cfg.playback.format=ma_format_f32; cfg.playback.channels=2; cfg.sampleRate=kRate; cfg.dataCallback=Impl::callback; cfg.pUserData=p; cfg.periodSizeInMilliseconds=12;
  if(ma_device_init(nullptr,&cfg,&p->dev)!=MA_SUCCESS) return false; p->hasDev=true; return ma_device_start(&p->dev)==MA_SUCCESS; }
void Audio::setVolumes(float a,float b,float c,float v){ std::lock_guard<std::mutex> g(d->m); d->vMaster=a*a; d->vMusic=b*b; d->vSfx=c*c; d->vVoice=v*v*1.2f; }
void Audio::setListener(Vec3 p,Vec3 f){ std::lock_guard<std::mutex> g(d->m); d->pos=p; d->fwd=normalize(f); }
void Audio::sfx(const std::string& n,float v,float p){ d->start(n,{},false,v,p,1); }
void Audio::sfxAt(const std::string& n,Vec3 at,float v,float p,float r){ d->start(n,at,true,v,p,r); }
void Audio::music(const std::string& n){ std::lock_guard<std::mutex> g(d->m); if(d->wantMusic==n) return; d->wantMusic=n; for(auto& t:d->tracks) t.target=t.name==n?1.f:0.f; d->pump(); }
float Audio::voice(const std::string& id){ Clip c; { std::lock_guard<std::mutex> g(d->m); auto it=d->voices.find(id); if(it!=d->voices.end()) c=it->second; } if(!c){ c=d->decode(id); std::lock_guard<std::mutex> g(d->m); if(c) d->voices[id]=c; }
  std::lock_guard<std::mutex> g(d->m); d->speaking=false; if(!c) return 0; d->speech=Impl::Play{}; d->speech.c=c; d->speech.gl=d->speech.gr=1; d->speaking=d->hasDev; return c->size()/(float)kRate; }
void Audio::stopVoice(){ std::lock_guard<std::mutex> g(d->m); d->speaking=false; }
void Audio::suspend(bool on){ if(!d->hasDev) return; if(on) ma_device_stop(&d->dev); else ma_device_start(&d->dev); }
void Audio::update(float dt){ std::lock_guard<std::mutex> g(d->m); d->now+=dt; d->pump(); }
}
