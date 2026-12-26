// Every boss alone: abilities trigger, can hit, can be dodged; balance timing over several seeds.
#include "sim_common.h"
using namespace sim;
struct Setup{ const char* boss; const char* level; int weapon,trophies; bool armor; int sharp; std::vector<Act> acts; float minT,maxT; };
int main(int argc,char** argv){
  const std::vector<Setup> S={{"rook","tower",1,0,false,0,{Act::Ram,Act::Ricochet},50,150},{"bishop","bishop_city",2,1,false,1,{Act::DiagonalWind,Act::SuperAttack},90,260},
    {"knight","knight_queen",2,2,false,3,{Act::Jump,Act::TripleJump},90,270},{"queen","knight_queen",3,3,true,3,{Act::ExtremeRam,Act::SuperJump},110,330},{"king","king_city",3,4,true,4,{Act::Summon,Act::Whirlwind},140,400}};
  const char* only=argc>1?argv[1]:nullptr; int seeds=argc>2?atoi(argv[2]):4;
  for(auto& s:S){ if(only&&strcmp(only,"all")&&strcmp(only,s.boss)) continue;
    auto start=[&](Host& h){ Progress p; p.level=s.level; p.checkpoint="shrine_0"; p.flags={"woke","intro_said"}; if(!strcmp(s.boss,"queen")){ p.flags.insert("boss_knight"); } h.g.continueGame(p); h.step({}); h.g.prog.maxPotions=3+s.trophies; h.g.debugArm(s.weapon,s.trophies,s.armor); h.g.prog.sharp=s.sharp; CHECK(h.g.debugStartBoss(s.boss),"no boss %s",s.boss); };
    // 1. forced abilities against a passive and against a dodging player
    for(Act a:s.acts) for(int dodge=0;dodge<2;dodge++){ Host h; h.skill=dodge?1.f:0.f; start(h); h.g.god=true; h.g.debugForce(a); h.g.forceAbility=(int)a; h.g.prog.potions=0;
      for(int i=0;i<60*50&&h.g.boss();i++){ Input in; if(dodge&&h.g.boss()->alive()){ in=h.fight(*h.g.boss()); in.light=in.heavy=in.heavyHeld=false; } h.step(in); if(Actor* b=h.g.actor(h.g.bossId)) b->hp=b->maxHp; }
      auto st=h.g.stats[actName(a)]; std::printf("%-7s %-14s %-7s used %2d hit %2d avoided %2d\n",s.boss,actName(a),dodge?"dodge":"passive",st.used,st.hit,st.avoided); CHECK(st.used>=2,"%s never used",actName(a)); if(!dodge) CHECK(st.hit>0,"%s never hits",actName(a)); else CHECK(st.avoided>0,"%s cannot be dodged",actName(a)); }
    // 2. full fights
    float sum=0; int wins=0; for(int k=0;k<seeds;k++){ Host h; h.rng=100+k*977; h.skill=0.82f; start(h); h.idle(0.1f*k); int id=h.g.bossId; float t0=h.g.prog.playTime; bool w=h.fightActor(id,700); float t=h.g.prog.playTime-t0; std::string ab; for(auto& x:h.g.stats) if(!x.first.empty()) ab+=x.first+":"+std::to_string(x.second.used)+"/"+std::to_string(x.second.hit)+" ";
      std::printf("%-7s seed %d %s %.0fs hp %.0f taken %d potions %d bossHp %.0f | %s\n",s.boss,k,w?"WIN ":"loss",t,h.g.player.hp,h.g.damageTaken,h.g.prog.potions,h.g.boss()?h.g.boss()->hp:0,ab.c_str());
      if(w){ wins++; sum+=t; h.idle(5); CHECK(h.g.has(std::string("boss_")+s.boss),"no defeat flag"); CHECK(h.g.bossId<0,"boss still set");
        const Actor* c=nullptr; for(auto& a:h.g.actors) if(a.boss&&a.act==Act::Dead) c=&a; CHECK(c,"no corpse");
        if(c){ Vec3 dir=yawDir(c->toppleDir); const Corpse& cp=h.g.prog.corpses.front(); (void)cp; int in=0; float R=c->radius; // push against the body from all around
          for(int q=0;q<16;q++){ Vec3 mid=c->pos+dir*(R+c->height*(0.1f+0.8f*(q%8)/7.f)),out{dir.z,0,-dir.x}; Vec3 p=mid+out*((q<8?1.f:-1.f)*(R+2.5f)); p.y=c->groundY; if(h.g.world.blocked(p,0.42f,1.6f,StepUp)) continue; h.g.player.pos=p; h.g.player.vel={}; for(int i=0;i<100;i++){ Input x; h.steer(x,mid-h.g.player.pos); x.sprint=true; if(i==40) x.roll=true; h.step(x); } Vec3 v=h.g.player.pos-c->pos; float al=dot(v,dir),of=std::fabs(v.x*dir.z-v.z*dir.x); if(al>R&&al<R+c->height&&of<R*0.7f) in++; }
          CHECK(in==0,"walked into the corpse %d times",in); } } }
    std::printf("%-7s wins %d/%d avg %.0fs\n",s.boss,wins,seeds,wins?sum/wins:0); if(wins) CHECK(sum/wins>=s.minT&&sum/wins<=s.maxT,"%s balance %.0fs",s.boss,sum/wins); CHECK(wins>0,"%s never beaten",s.boss); }
  std::printf(failures?"FAILED %d\n":"OK\n",failures); return failures?1:0; }
