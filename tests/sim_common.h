#pragma once
// Headless harness: builds the real levels, steps the simulation, and a bot that plays roughly like a decent human.
#include "../game/game.h"
#include "../game/nav.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
namespace sim {
using namespace cs;
inline int failures=0;
#define CHECK(c,...) do{ if(!(c)){ ++sim::failures; std::printf("FAIL %s:%d %s: ",__FILE__,__LINE__,#c); std::printf(__VA_ARGS__); std::printf("\n"); std::fflush(stdout);} }while(0)
struct Host {
  Game g; unsigned rng=1; float skill=0.8f; bool lastSaveSet=false; Progress lastSave; std::map<std::string,int> voices; long steps=0; bool verbose=false; int respawns=0; bool wasDead=false;
  float r(){ rng=rng*1664525u+1013904223u; return ((rng>>8)&0xffff)/65536.f; }
  void step(const Input& in){
    if(g.wantsLevel()){ auto l=world::build(g.wantedLevel()); for(auto& p:l.geometry.parts) p.mesh={}; g.provideLevel(std::move(l)); }
    g.update(DT,in); steps++; for(auto& e:g.drainEvents()){ if(e.type==Event::Voice) voices[e.id]++; if(e.type==Event::Save){ lastSave=g.prog; lastSaveSet=true; } if(verbose&&(e.type==Event::Toast||e.type==Event::Banner)) std::printf("  [%.0fs] %s\n",g.prog.playTime,e.id.c_str()); }
    if(g.dead&&!wasDead) respawns++; wasDead=g.dead; invariants(); }
  static bool ok(Vec3 v){ return std::isfinite(v.x)&&std::isfinite(v.y)&&std::isfinite(v.z)&&length(v)<5000; }
  bool bad=false;
  void invariants(){ if(bad) return; auto& p=g.player; bool fine=ok(p.pos)&&ok(p.vel)&&std::isfinite(p.hp)&&std::isfinite(p.stamina)&&ok(g.cam.pos)&&ok(g.cam.target)&&std::isfinite(g.cam.fov); for(auto& a:g.actors) fine=fine&&ok(a.pos)&&std::isfinite(a.hp)&&std::isfinite(a.lean)&&std::isfinite(a.squash);
    if(!fine){ bad=true; CHECK(false,"NaN / runaway state at step %ld boss %s",steps,g.boss()?actName(g.boss()->act):"-"); return; }
    if(p.pos.y<-3){ bad=true; CHECK(false,"player fell through the world at %.1f %.1f %.1f in %s",p.pos.x,p.pos.y,p.pos.z,g.prog.level.c_str()); return; }
    if(const Actor* b=g.boss()) if(b->act!=Act::Intro){ const BossDef* d=bossDef(b->key); auto* m=g.level.find(d->arena); if(std::fabs(p.pos.x-m->pos.x)>m->half.x+0.1f||std::fabs(p.pos.z-m->pos.z)>m->half.z+0.1f||std::fabs(b->pos.x-m->pos.x)>m->half.x||std::fabs(b->pos.z-m->pos.z)>m->half.z){ bad=true; CHECK(false,"left the arena %s",d->arena); } } }
  void idle(float s){ for(int i=0;i<s/DT;i++) step({}); }
  // camera-relative stick for a world direction
  void steer(Input& in,Vec3 d){ d.y=0; d=normalize(d); Vec3 f=yawDir(g.cam.move),rr{-std::cos(g.cam.move),0,std::sin(g.cam.move)}; in.mx=dot(d,rr); in.my=dot(d,f); }
  std::vector<Vec3> path; size_t pi=0; std::string why;
  bool walkTo(Vec3 to,float r=1.2f,float maxT=120,bool sprint=true){
    float t=0; int tries=0; std::string lv=g.prog.level; Vec3 last=g.player.pos; float stuck=0; path.clear(); pi=0; unsigned serial=g.levelSerial;
    while(t<maxT){ if(g.levelSerial!=serial||g.wantsLevel()) return true; Vec3 p=g.player.pos; if(lengthXZ(to-p)<r&&std::fabs(to.y-p.y)<3) return true; if(g.dead||g.bossId>=0){ why="busy"; return false; }
      if(path.empty()||pi>=path.size()){ if(++tries>12){ why="tries"; return false; } { g.world.pushOut(p,0.52f,1.6f,StepUp); } path=findPath(g.world,p,to,0.5f,1.6f,0.7f,90000,std::max(0.7f,r*0.8f)); pi=1; if(path.empty()){ idle(0.5f); t+=0.5f; continue; } }
      while(pi+1<path.size()&&lengthXZ(path[pi]-p)<0.5f) pi++;
      Input in; steer(in,path[pi]-p); in.sprint=sprint&&g.player.stamina>25; if(pi+1>=path.size()&&lengthXZ(path[pi]-p)<0.35f){ path.clear(); } if(g.frozen()) in.cancel=in.confirm=true; step(in); t+=DT; stuck+=DT; if(stuck>1.5f){ if(lengthXZ(p-last)<0.6f){ if(tries>8) std::printf("   stuck %.2f %.2f %.2f st %d vel %.2f %.2f lock %d stick %.2f %.2f next %.1f %.1f n %d\n",p.x,p.y,p.z,(int)g.player.st,g.player.vel.x,g.player.vel.z,g.player.lock,in.mx,in.my,pi<path.size()?path[pi].x:0,pi<path.size()?path[pi].z:0,(int)path.size()); path.clear(); } last=p; stuck=0; } }
    why="timeout"; return false; }
  template<class F> bool walkToSafe(Vec3 to,float r,float maxT,F stop){ // like walkTo, in slices, giving up as soon as 'stop' says so
    float t=0; unsigned serial=g.levelSerial; Vec3 last=g.player.pos; float stuck=0; path.clear(); for(;t<maxT*20;){ Vec3 p=g.player.pos; if(g.levelSerial!=serial||g.wantsLevel()) return true; if(lengthXZ(to-p)<r&&std::fabs(to.y-p.y)<2) return true; if(g.dead||g.bossId>=0||g.cinematic||stop()) return false;
      if(path.empty()||pi>=path.size()){ g.world.pushOut(p,0.52f,1.6f,StepUp); path=findPath(g.world,p,to,0.5f,1.6f,0.7f,90000,std::max(0.6f,r*0.8f)); pi=1; if(path.empty()){ idle(0.4f); return false; } } while(pi+1<path.size()&&lengthXZ(path[pi]-p)<0.5f) pi++;
      Input in; steer(in,path[pi]-p); in.sprint=g.player.stamina>25; if(pi+1>=path.size()&&lengthXZ(path[pi]-p)<0.35f) path.clear(); step(in); t+=DT; stuck+=DT; if(stuck>1.5f){ if(lengthXZ(p-last)<0.5f) return false; last=p; stuck=0; } } return false; }
  bool walkToMarker(const char* id,float r=1.2f){ auto* m=g.level.find(id); if(!m) return false; return walkTo(m->pos,r); }
  bool useInteract(){ for(int i=0;i<40;i++){ Input in; in.interact=(i%6==0); step(in); if(g.frozen()) return true; } return false; }
  void face(Vec3 p){ for(int i=0;i<12;i++){ Input in; steer(in,p-g.player.pos); in.mx*=0.3f; in.my*=0.3f; step(in); } }
  void choose(int c){ idle(0.5f); Input in; in.choice=c; step(in); idle(0.1f); }
  // --- combat
  int threatKey=0; bool threatDodge=false; float cool=0; float lag=0;
  bool decide(int key){ if(key!=threatKey){ threatKey=key; threatDodge=r()<skill; } return threatDodge; }
  Input fight(const Actor& a){ Input in; auto& p=g.player; Vec3 d=a.pos-p.pos; float gap=lengthXZ(d)-a.radius-0.42f; Vec3 nd=normalize({d.x,0,d.z}),side{nd.z,0,-nd.x}; bool roll=false; Vec3 want{}; cool-=DT;
    if(p.lock!=a.id&&(p.lock<0||(!a.boss&&steps%30==0))) in.lock=true; int key=(int)a.act*1000+a.phase*100+a.count*10+(int)g.stats[actName(a.act)].used*100000;
    bool dashing=(a.phase==1&&(a.act==Act::Ram||a.act==Act::Ricochet||a.act==Act::ExtremeRam||a.act==Act::SuperAttack))||(a.act==Act::TripleJump&&a.phase==3)||(a.act==Act::SuperJump&&a.phase==5);
    bool danger=false; bool safe=a.act==Act::Approach||a.act==Act::Recover||a.act==Act::Stunned||(a.act==Act::TiltSlam&&a.phase==2)||a.role!=Role::Boss;
    if(a.boss){ Vec3 u=a.dir;
      if(dashing){ danger=true; Vec3 rel=p.pos-a.pos; float along=dot(rel,u),off=rel.x*u.z-rel.z*u.x; float sp=a.act==Act::SuperAttack?std::max(20.f,a.speed):36; if(along>-1&&std::fabs(off)<a.radius+1.0f){ want=Vec3{u.z,0,-u.x}*(off>=0?1.f:-1.f); if(along-a.radius<sp*0.2f) roll=decide(key); } }
      else switch(a.act){ case Act::Stomp: if(a.phase>=1&&gap<3.8f){ want=-nd; roll=a.t>0.36f&&decide(key); danger=true; } break;
        case Act::TiltSlam: if(a.phase<=1&&gap<12){ want=side; danger=true; roll=a.phase==1&&decide(key); } break;
        case Act::Sweep: if(gap<5){ want=-nd; danger=true; roll=a.phase==1&&a.t<0.2f&&decide(key); } break;
        case Act::Jump: case Act::TripleJump: danger=true; if(a.phase==1){ float air=a.act==Act::Jump?0.78f:0.62f; want=side; roll=a.t>air-0.2f&&decide(key); } else if(a.phase==0) want=side; break;
        case Act::SuperJump: danger=true; want=side; if(a.phase==3&&a.t>0.03f) roll=decide(key); break;
        case Act::DiagonalWind: if(p.st==PS::Lifted&&p.t>0.7f) roll=decide(key); danger=p.st==PS::Lifted; if(a.phase==3){ want=-nd; } break;
        case Act::Whirlwind: if(p.st==PS::Lifted&&p.t>0.6f&&skill<1.5f) roll=decide(key); if(a.phase==2&&gap<4&&a.vel.y<-10) roll=decide(key+7); danger=true; break; default: break; } }
    else if(a.act==Act::WindUp&&a.t>0.42f&&gap<2.5f){ roll=decide(key+(int)(g.time/2)*7); want=side; danger=true; }
    if(p.st==PS::Flung&&p.pos.y<4.5f&&p.vel.y<0){ if(decide(777+g.stats["whirlwind"].used)) in.roll=true; }
    for(auto& s:g.shocks) if(!s.hit&&lengthXZ(p.pos-s.pos)-s.r>0&&lengthXZ(p.pos-s.pos)-s.r<2.2f&&lengthXZ(p.pos-s.pos)<s.maxR&&p.iframes<=0&&r()<0.25f*skill){ roll=true; if(lengthXZ(want)<0.1f) want=side; }
    if(roll&&p.iframes<=0.05f&&cool<=0){ in.roll=true; if(lengthXZ(want)<0.1f) want=side; steer(in,want); cool=0.25f; return in; }
    if(p.hp<g.maxHp()*0.45f&&g.prog.potions>0&&!danger){ in.potion=true; if(gap<8) steer(in,-nd); return in; }
    if(danger){ if(lengthXZ(want)>0.1f) steer(in,want); return in; }
    if(safe&&a.pos.y-p.pos.y<1.5f){ if(gap>1.1f){ steer(in,nd); in.sprint=gap>5&&p.stamina>30; } else if(p.stamina>28||(p.st==PS::Attack&&p.stamina>14)){ if(a.act==Act::Stunned&&p.st!=PS::Attack&&a.timer-a.t>1.2f&&r()<0.5f){ in.heavy=true; in.heavyHeld=true; } else if(steps%7==0) in.light=true; in.heavyHeld=p.st==PS::Charge&&p.t<0.85f; } }
    else if(gap<4) steer(in,-nd);
    return in; }
  // fights whatever is hostile; returns true when none is left (boss: until it is dead)
  bool fightActor(int id,float maxT){ float t=0; while(t<maxT){ const Actor* a=g.actor(id); if(!a||!a->alive()) return true; if(g.dead) return false; const Actor* tgt=a;
      if(a->boss) for(auto& m:g.actors) if(m.role==Role::Minion&&m.alive()&&lengthXZ(m.pos-g.player.pos)<5) tgt=&m;
      Input in; if(g.dialogOpen){ in.confirm=true; } else if(g.cinematic){ in.skip=true; } else { const Actor* use=tgt; if(a->boss&&a->act!=Act::Approach&&a->act!=Act::Recover&&a->act!=Act::Stunned) use=a; in=fight(*use); if(use!=a&&g.player.lock!=use->id){ in.lock=false; if(steps%20==0) in.switchTarget=1; } }
      step(in); t+=DT; } return false; }
};
}
