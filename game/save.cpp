#include "game.h"
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>
namespace fs=std::filesystem;
namespace cs {
static fs::path u8p(const std::string& s){ return fs::path(std::u8string(s.begin(),s.end())); }
bool saveProgress(const Progress& p,const std::string& file){
  fs::path path=u8p(file),tmp=u8p(file+".tmp"); std::error_code ec; fs::create_directories(path.parent_path(),ec);
  { std::ofstream f(tmp,std::ios::binary); if(!f) return false;
    f<<"CHESSSOULS 1\nlevel "<<p.level<<"\ncheckpoint "<<(p.checkpoint.empty()?"-":p.checkpoint)<<"\nweapon "<<p.weapon<<"\narmor "<<(int)p.armor<<"\ncoins "<<p.coins<<"\npotions "<<p.potions
     <<"\nmaxPotions "<<p.maxPotions<<"\nknives "<<p.knives<<"\nsharp "<<p.sharp<<"\nvigor "<<p.vigor<<"\ntrophies "<<p.trophies<<"\ndeaths "<<p.deaths<<"\nkills "<<p.kills<<"\nplayTime "<<p.playTime<<"\ndate "<<p.date<<"\n";
    for(auto& s:p.flags) f<<"flag "<<s<<"\n";
    for(auto& c:p.corpses) f<<"corpse "<<c.boss<<" "<<c.pos.x<<" "<<c.pos.y<<" "<<c.pos.z<<" "<<c.dir<<"\n";
    for(auto& [n,v]:p.vars) f<<"var "<<n<<" "<<v<<"\n";
    f<<"end\n"; if(!f.flush()) return false; }
  fs::rename(tmp,path,ec); if(ec){ fs::remove(path,ec); fs::rename(tmp,path,ec); } return !ec; }
bool loadProgress(Progress& out,const std::string& file){
  std::ifstream f(u8p(file),std::ios::binary); if(!f) return false; std::string line,k; int ver=0; f>>k>>ver; if(k!="CHESSSOULS"||ver!=1) return false; std::getline(f,line);
  Progress p; bool end=false;
  while(std::getline(f,line)){ std::istringstream s(line); s>>k; if(k=="end"){end=true;break;}
    if(k=="level") s>>p.level; else if(k=="checkpoint"){ s>>p.checkpoint; if(p.checkpoint=="-") p.checkpoint.clear(); }
    else if(k=="weapon") s>>p.weapon; else if(k=="armor") s>>p.armor; else if(k=="coins") s>>p.coins; else if(k=="potions") s>>p.potions; else if(k=="maxPotions") s>>p.maxPotions;
    else if(k=="knives") s>>p.knives; else if(k=="sharp") s>>p.sharp; else if(k=="vigor") s>>p.vigor; else if(k=="trophies") s>>p.trophies; else if(k=="deaths") s>>p.deaths; else if(k=="kills") s>>p.kills;
    else if(k=="playTime") s>>p.playTime; else if(k=="date") s>>p.date; else if(k=="flag"){ std::string x; s>>x; p.flags.insert(x); }
    else if(k=="var"){ std::string x; int v=0; s>>x>>v; if(s) p.vars[x]=v; }
    else if(k=="corpse"){ Corpse c; s>>c.boss>>c.pos.x>>c.pos.y>>c.pos.z>>c.dir; if(s) p.corpses.push_back(c); } }
  p.weapon=std::clamp(p.weapon,0,3); p.sharp=std::clamp(p.sharp,0,5); p.vigor=std::clamp(p.vigor,0,3); p.trophies=std::clamp(p.trophies,0,5); p.maxPotions=std::clamp(p.maxPotions,1,16);
  p.potions=std::clamp(p.potions,0,p.maxPotions); p.knives=std::clamp(p.knives,0,99); p.coins=std::max(0,p.coins);
  bool known=false; for(const char* l:{"tower","bishop_city","knight_queen","king_city","catacombs","forest","mines","clock","colosseum"}) known|=p.level==l;
  if(!end||!known) return false; out=std::move(p); return true; }
}
