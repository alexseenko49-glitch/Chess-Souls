// Random input on every level, during every boss, plus collision tunnelling, collider and save robustness checks.
#include "sim_common.h"
#include <fstream>
using namespace sim;
static void fuzz(const char* level,const char* cp,const char* boss,unsigned seed,float secs){
  Host h; h.rng=seed; Progress p; p.level=level; p.checkpoint=cp; p.flags={"woke","intro_said"}; if(boss&&!strcmp(boss,"queen")) p.flags.insert("boss_knight"); h.g.continueGame(p); h.step({}); h.g.debugArm(1+(int)(seed%3),2,seed&1); h.g.prog.knives=50; h.g.god=seed%3!=0; if(boss) h.g.debugStartBoss(boss);
  Vec3 dir{1,0,0}; bool block=false,sprint=true; for(int i=0;i<secs*60&&!h.bad;i++){ Input in; if(i%25==0){ dir=yawDir(h.r()*6.28f); block=h.r()<0.15f; sprint=h.r()<0.6f; } h.steer(in,dir); in.block=block; in.sprint=sprint; in.lookX=(h.r()-0.5f)*0.2f; in.lookY=(h.r()-0.5f)*0.1f; float q=h.r();
    if(q<0.03f) in.roll=true; else if(q<0.06f) in.light=true; else if(q<0.07f) in.heavy=true; else if(q<0.075f) in.knife=true; else if(q<0.08f) in.lock=true; else if(q<0.085f) in.interact=true; else if(q<0.09f) in.potion=true; else if(q<0.095f) in.switchTarget=1; in.heavyHeld=h.r()<0.9f; if(h.r()<0.05f){ in.confirm=h.r()<0.5f; in.cancel=!in.confirm; } h.step(in);
    if(const Actor* b=h.g.boss()){ Vec3 d=h.g.player.pos-b->pos; (void)d; } if(i%600==0) for(auto& a:h.g.actors) if(a.pos.y<-3){ CHECK(false,"%s fell in %s",a.key.c_str(),level); h.bad=true; break; }
    if(boss&&h.g.has(std::string("boss_")+boss)) break; }
  std::printf("fuzz %-13s %-10s seed %u: %s deaths %d hp %.0f\n",level,boss?boss:"-",seed,h.bad?"BAD":"ok",h.respawns,h.g.player.hp); std::fflush(stdout); }
int main(int argc,char** argv){
  int part=argc>1?atoi(argv[1]):-1; auto on=[&](int k){return part<0||part==k;};
  if(on(0)){ // tunnelling: thin wall, all angles, extreme speeds; falling through a thin floor
    CollisionWorld w; Collider f; f.center={0,-0.25f,0}; f.half={60,0.25f,60}; Collider wall; wall.center={0,3,5}; wall.half={60,3,0.05f}; w.build({f,wall});
    for(float sp:{5.f,30.f,120.f,900.f}) for(int k=-6;k<=6;k++){ Vec3 p{0,0,3},v=yawDir(k*0.2f)*sp; for(int i=0;i<20;i++){ p.x=0; v=yawDir(k*0.2f)*sp; w.move(p,v,{},DT,0.42f,1.6f,true); } CHECK(p.z<4.6f,"tunnelled at %.0f m/s: z %.2f",sp,p.z); }
    Vec3 p{0,300,0},v{0,-600,0}; for(int i=0;i<60;i++){ v.y=-600; w.move(p,v,{},DT,0.42f,1.6f,false); } CHECK(std::fabs(p.y)<0.01f,"fell through the floor %.2f",p.y);
    Collider ramp; ramp.shape=Shape::Ramp; ramp.center={0,1,-10}; ramp.half={2,1,3}; w.build({f,ramp}); p={0,0,-15}; bool g=true; float top=0; v={0,-1,5}; for(int i=0;i<200;i++){ v.z=5; v.y-=0.4f; auto r=w.move(p,v,{},DT,0.42f,1.6f,g); g=r.grounded; top=std::max(top,p.y); } CHECK(top>1.7f&&p.y<0.05f&&p.z>-7,"ramp top %.2f end %.2f %.2f",top,p.y,p.z);
    p={0,0,-4}; for(int i=0;i<100;i++){ v={0,-1,-5}; w.move(p,v,{},DT,0.42f,1.6f,true); } CHECK(p.z>-7+0.4f,"walked into the high end of a ramp %.2f",p.z);
    std::ofstream("/tmp/cs_bad.sav")<<"CHESSSOULS 1\nlevel tower\nweapon 99\n"; Progress q; CHECK(!loadProgress(q,"/tmp/cs_bad.sav"),"truncated save accepted"); std::ofstream("/tmp/cs_bad.sav")<<"garbage"; CHECK(!loadProgress(q,"/tmp/cs_bad.sav"),"garbage accepted"); CHECK(!loadProgress(q,"/tmp/none.sav"),"missing accepted"); }
  if(on(1)) for(const char* l:{"tower","bishop_city","knight_queen","king_city"}) for(unsigned s=1;s<=2;s++) fuzz(l,s==1?"shrine_0":"shrine_1",nullptr,s*31+7,90);
  struct B{const char*l,*b;}; const B bs[]={{"tower","rook"},{"bishop_city","bishop"},{"knight_queen","knight"},{"knight_queen","queen"},{"king_city","king"}};
  for(int k=0;k<5;k++) if(on(2+k)) for(unsigned s=1;s<=6;s++) fuzz(bs[k].l,"shrine_0",bs[k].b,s*17+k,90);
  std::printf(failures?"FAILED %d\n":"OK\n",failures); return failures?1:0; }
