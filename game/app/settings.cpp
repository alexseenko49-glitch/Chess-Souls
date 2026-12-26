#include "settings.h"
#include "platform.h"
#include <cstdlib>
#include <fstream>
#include <sstream>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#else
#include <unistd.h>
#endif
namespace fs=std::filesystem;
namespace app {
static fs::path base,data;
template<class F> static void fields(F f,Settings& s){ f("master",s.master); f("music",s.music); f("sfx",s.sfx); f("voice",s.voice); f("resW",s.resW); f("resH",s.resH); f("fullscreen",s.fullscreen); f("vsync",s.vsync); f("shadow",s.shadow); f("ssao",s.ssao); f("bloom",s.bloom); f("volumetric",s.volumetric); f("scale",s.scale); f("brightness",s.brightness); f("sens",s.sens); f("shake",s.shake); f("invertY",s.invertY); f("autoScale",s.autoScale); }
bool Settings::load(const fs::path& p){ std::ifstream f(p); if(!f) return false; std::string line; while(std::getline(f,line)){ std::istringstream is(line); std::string k; is>>k; fields([&](const char* n,auto& v){ if(k==n){ auto t=v; if(is>>t) v=t; } },*this); }
  auto c=[](float& v,float a,float b){ if(!(v>=a)) v=a; if(v>b) v=b; }; c(master,0,1); c(music,0,1); c(sfx,0,1); c(voice,0,1); c(scale,touchMode?0.35f:0.5f,1.5f); c(brightness,0.6f,1.6f); c(sens,0.2f,3); c(shake,0,1.5f); shadow=std::clamp(shadow,0,3); resW=std::clamp(resW,640,7680); resH=std::clamp(resH,360,4320); return true; }
bool Settings::save(const fs::path& p) const { std::ofstream f(p); if(!f) return false; fields([&](const char* n,auto& v){ f<<n<<" "<<v<<"\n"; },const_cast<Settings&>(*this)); return (bool)f; }
ce::GfxSettings Settings::gfx() const { ce::GfxSettings g; g.shadowQuality=shadow; g.ssao=ssao; g.bloom=bloom; g.volumetric=volumetric; g.renderScale=scale; g.brightness=brightness; if(touchMode) g.maxLights=shadow>=2?16:10; return g; }
std::string utf8(const fs::path& p){ auto u=p.u8string(); return std::string(u.begin(),u.end()); }
void initPaths(){
  if(!platformData.empty()){ base=platformData; std::error_code e; fs::current_path(base,e); return; }
#ifdef _WIN32
  wchar_t b[32768]; DWORD n=GetModuleFileNameW(nullptr,b,32768); base=n?fs::path(std::wstring(b,n)).parent_path():fs::current_path();
#else
  std::error_code e; base=fs::read_symlink("/proc/self/exe",e).parent_path(); if(e) base=fs::current_path();
#endif
  std::error_code ec; fs::current_path(base,ec); }
fs::path dataDir(){ if(!data.empty()) return data; std::error_code ec; fs::path p=base/"saves"; fs::create_directories(p,ec); { std::ofstream t(p/".write"); if(t){ t.close(); fs::remove(p/".write",ec); return data=base; } }
#ifdef _WIN32
  const wchar_t* a=_wgetenv(L"APPDATA"); p=a?fs::path(a)/"ChessSouls":fs::temp_directory_path()/"ChessSouls";
#else
  const char* h=std::getenv("HOME"); p=h?fs::path(h)/".local/share/ChessSouls":fs::temp_directory_path()/"ChessSouls";
#endif
  fs::create_directories(p/"saves",ec); return data=p; }
std::string findDir(const char* n,const char* fb){ std::error_code ec; if(fs::is_directory(n,ec)) return n; if(fs::is_directory(fb,ec)) return fb; return n; }
}
