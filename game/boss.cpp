#include "game.h"
namespace cs {
static Vec3 flat(Vec3 v){ return normalize({v.x,0,v.z}); }
static void face(Actor& a,Vec3 d,float rate,float dt){ if(lengthXZ(d)<0.01f) return; float dy=wrapAngle(dirYaw(d)-a.yaw); a.yaw=wrapAngle(a.yaw+clampf(dy,-rate*dt,rate*dt)); }
static const char* roar(Piece p){ switch(p){ case Piece::Bishop:return "roar_bishop"; case Piece::Knight:return "roar_knight"; case Piece::Queen:return "roar_queen"; case Piece::King:return "roar_king"; default:return "roar_rook"; } }
static float power(const Actor& a){ auto* d=bossDef(a.key); return d?d->power:1; }
static bool special(Act a){ return a==Act::Ram||a==Act::Ricochet||a==Act::DiagonalWind||a==Act::SuperAttack||a==Act::Jump||a==Act::TripleJump||a==Act::ExtremeRam||a==Act::SuperJump||a==Act::Summon||a==Act::Whirlwind; }

bool Game::slide(Actor& a,Vec3 d,Vec3* n){   // moves inside the arena; true when a wall or pillar stopped it
  bool hit=false; float l=lengthXZ(d); int k=std::max(1,(int)std::ceil(l/0.6f)); d=d*(1.f/k); float s=std::sin(clampYaw),c=std::cos(clampYaw);
  for(int i=0;i<k&&!hit;i++){ a.pos.x+=d.x; a.pos.z+=d.z;
    float dx=a.pos.x-clampC.x,dz=a.pos.z-clampC.z,lx=dx*c-dz*s,lz=dx*s+dz*c,mx=clampH.x-a.radius,mz=clampH.z-a.radius; Vec3 nl{};
    if(lx>mx){lx=mx;nl.x=-1;} else if(lx<-mx){lx=-mx;nl.x=1;} if(lz>mz){lz=mz;nl.z=-1;} else if(lz<-mz){lz=-mz;nl.z=1;}
    if(nl.x!=0||nl.z!=0){ hit=true; a.pos.x=clampC.x+lx*c+lz*s; a.pos.z=clampC.z-lx*s+lz*c; nl=normalize(nl); if(n) *n={nl.x*c+nl.z*s,0,-nl.x*s+nl.z*c}; }
    Vec3 q=a.pos,w; q.y=a.groundY; if(world.pushOut(q,a.radius*0.85f,5,2.2f,&w)){ a.pos.x=q.x; a.pos.z=q.z; if(dot(w,d)<0){ hit=true; if(n) *n=w; } } }
  return hit; }
bool Game::dash(Actor& a,float speed,float dt,float dmg,const char* ab,Vec3* n){
  Vec3 p0=a.pos; Vec3 nn; bool hit=slide(a,a.dir*(speed*dt),&nn); if(n) *n=nn; Vec3 v=a.pos-p0; float l2=dot(v,v); Vec3 w=player.pos-p0; float t=l2>1e-6f?clampf((w.x*v.x+w.z*v.z)/l2,0,1):0; Vec3 cp=p0+v*t; float y=a.pos.y+a.hop;
  if(!a.struck&&lengthXZ(player.pos-cp)<a.radius+0.42f&&player.pos.y+1.6f>y&&player.pos.y<y+a.height){ if(player.iframes>0) { /* rolled through */ } else { a.struck=true; Vec3 side=flat(player.pos-cp); if(lengthXZ(side)<0.1f) side=Vec3{a.dir.z,0,-a.dir.x}; hurtPlayer(dmg*power(a),player.pos-flat(a.dir*0.8f+side*0.7f),17,true,ab); } }
  if((int)(time*60)%3==0) fx("dust",a.pos-a.dir*a.radius,1.4f,2); return hit; }
void Game::landShock(Vec3 p,float maxR,float dmg){ shocks.push_back({p,1,maxR,15,dmg,false}); fx("ring",p,maxR,1.5f); }
void Game::slam(Actor& a,float radius,float dmg,const char* ab){
  sfxAt("slam",a.pos,1,1,70); shake(0.6f,a.pos); fx("impact",a.pos,2,a.radius); Vec3 d=player.pos-a.pos; if(lengthXZ(d)<radius+0.3f&&player.pos.y-a.groundY<2.5f) hurtPlayer(dmg*power(a),a.pos,13,true,ab); }
Vec3 Game::aimBounce(const Actor& a,Vec3 dir,Vec3 n,float maxTurn){
  float into=dot(dir,n); Vec3 r=flat(dir-n*(2*std::min(into,0.f))); float cur=dirYaw(r),want=dirYaw(player.pos-a.pos); float ny=dirYaw(n); float y=cur+clampf(wrapAngle(want-cur),-maxTurn,maxTurn); y=ny+clampf(wrapAngle(y-ny),-1.25f,1.25f); return yawDir(y); }

void Game::startFight(Actor& a,const world::Marker& m){
  auto* d=bossDef(a.key); bossId=a.id; clampC=m.pos; clampH=m.half; clampYaw=m.yaw; clampOn=true; openGate(d->gateIn,false); a.hidden=false; a.act=Act::Intro; a.t=0; a.phase=0; a.count=0; a.groundY=a.home.y; cinematic=true; skipReq=false; player.lock=a.id;
  std::string f=std::string("intro_")+d->key; a.variant=has(f)?1:0; flag(f,false); if(d->piece==Piece::Rook||d->piece==Piece::Bishop||d->piece==Piece::Knight) a.pos.y=a.groundY+42; a.prev=a.pos; setMusic(""); player.vel.x=player.vel.z=0; }
void Game::beginAct(Actor& a,Act x){
  a.act=x; a.phase=0; a.t=0; a.struck=a.landed=false; a.count=0; const char* n=actName(x); if(*n) stats[n].used++; if(special(x)){ sfxAt(roar(a.piece),a.pos,0.9f,rnd(0.95f,1.05f),90); a.variant=(int)x; } }
void Game::endAct(Actor& a,float rec,Act next){ const char* n=actName(a.act); if(*n&&!a.landed) stats[n].avoided++; a.act=next; a.phase=0; a.t=0; a.timer=rec; a.pos.y=a.groundY; a.struck=true; a.hop=0; }
bool Game::debugForce(Act x,int){ Actor* a=actor(bossId); if(!a||!a->alive()) return false; if(a->act==Act::Intro){ cinematic=false; dialogOpen=false; setMusic("boss"); } a->pos.y=a->groundY; a->lean=a->roll=a->hop=0; beginAct(*a,x); return true; }
void Game::chooseAct(Actor& a){
  if(forceAbility>=0){ beginAct(a,(Act)forceAbility); return; }
  static const std::map<Piece,std::vector<Act>> sp={{Piece::Rook,{Act::Ram,Act::Ricochet}},{Piece::Bishop,{Act::DiagonalWind,Act::SuperAttack}},{Piece::Knight,{Act::Jump,Act::TripleJump}},{Piece::Queen,{Act::ExtremeRam,Act::SuperJump}},{Piece::King,{Act::Summon,Act::Whirlwind}}};
  float gap=lengthXZ(player.pos-a.pos)-a.radius; bool rage=a.hp<a.maxHp*0.5f; auto& s=sp.at(a.piece);
  // a.damage counts basic attacks since the last special one
  bool wantSpecial=a.damage>=(rage?1.f:2.f)+(a.piece==Piece::King?1.f:0.f)||gap>9||rnd()<0.25f;
  if(!wantSpecial&&gap<6.5f){ a.damage+=1; static const std::map<Piece,std::array<Act,2>> bs={{Piece::Rook,{Act::Stomp,Act::TiltSlam}},{Piece::Bishop,{Act::TiltSlam,Act::Stomp}},{Piece::Knight,{Act::Stomp,Act::TiltSlam}},{Piece::Queen,{Act::Sweep,Act::TiltSlam}},{Piece::King,{Act::TiltSlam,Act::Sweep}}}; beginAct(a,bs.at(a.piece)[rnd()<0.5f?0:1]); return; }
  a.damage=0; Act last=(Act)a.variant; Act pick=s[0]; if(last==s[0]) pick=s[1]; else if(last!=s[1]) pick=s[rnd()<0.5f?0:1]; 
  if(pick==Act::Summon){ int n=0; for(auto& m:actors) if(m.role==Role::Minion&&m.alive()) n++; if(n>0) pick=Act::Whirlwind; }
  beginAct(a,pick); }

void Game::updateBoss(Actor& a,float dt){
  if(a.act==Act::Dead||a.act==Act::Sleep){ if(a.act==Act::Sleep){ a.hopPhase+=dt; a.lean=0.012f*std::sin(a.hopPhase*0.8f); } return; }
  bool rage=a.hp<a.maxHp*0.5f; float T=rage?0.78f:1.f; Vec3 d=player.pos-a.pos; float dist=lengthXZ(d),gap=dist-a.radius; const char* ab=actName(a.act); float t=a.t;
  auto next=[&](int ph){ a.phase=ph; a.t=0; }; auto ease=[&](float& v,float to,float r){ v+=(to-v)*(1-std::exp(-r*dt)); };
  auto windup=[&](float len,float lean,float track){ ease(a.lean,lean,5); a.roll=std::sin(time*55)*0.012f*clampf(t/len,0,1); if(t<len*0.8f) face(a,d,track,dt); if((int)(time*60)%10==0) fx("dust",a.pos,0.6f,2); return t>=len; };
  auto leap=[&](Vec3 from,Vec3 to,float k,float apex){ a.pos.x=lerp(from.x,to.x,k); a.pos.z=lerp(from.z,to.z,k); a.pos.y=a.groundY+apex*4*k*(1-k); };
  auto crack=[&](float r){ cracks.push_back({{a.pos.x,a.groundY,a.pos.z},r,rnd(0,6.28f),0}); sfxAt("crack",a.pos,1,1,70); };
  auto wallHit=[&](Vec3 n){ sfxAt("ram_impact",a.pos,1,rnd(0.92f,1.05f),90); shake(0.7f,a.pos); Vec3 at=a.pos-n*a.radius+Vec3{0,3,0}; fx("shards",at,3,2,n); fx("dust",at,3,2,n); };
  auto fightOn=[&]{ a.act=Act::Approach; a.t=0; a.phase=0; a.timer=0.8f; cinematic=false; setMusic(a.piece==Piece::King?"boss_final":"boss"); };
  switch(a.act){
    case Act::Intro:{ bool falls=a.piece==Piece::Rook||a.piece==Piece::Bishop||a.piece==Piece::Knight; const BossDef* def=bossDef(a.key); face(a,d,3,dt);
      if(a.phase==0){ if(falls){ if(t>0.5f){ a.vel.y-=60*dt; a.pos.y+=a.vel.y*dt; if(a.pos.y<=a.groundY){ a.pos.y=a.groundY; a.vel={}; a.squash=-0.35f; slam(a,0,0,nullptr); crack(a.radius*2.2f); landShock(a.pos,16,0); next(1); } } }
        else { a.hop=std::fabs(std::sin(t*5))*0.8f; if(t>0.62f){ a.hop=0; slam(a,0,0,nullptr); next(1); } } }
      else if(a.phase==1){ if(t>0.7f){ sfxAt(roar(a.piece),a.pos,1,1,120); if(a.variant==1){ next(3); a.timer=0.5f; }
          else if(a.piece==Piece::Bishop){ const char* v=has("quest_yes")?"bishop_boss_intro":"bishop_boss_intro_alt"; emit(Event::Voice,v); cinematic=true; next(2); openDialog("Чёрный Слон",voiceText(v),{"Да пошёл ты!","И что?"},[this](int c){ sayText("Чёрный Слон",c==0?"Дерзкая пешка... Диагональ рассудит!":"А то, что партия окончена!"); if(Actor* b=actor(bossId)){ b->phase=3; b->t=0; b->timer=0.9f; } }); }
          else { say(def->intro); next(3); a.timer=std::min(6.f,sub.len); } } }
      else if(a.phase==3){ a.hop=std::fabs(std::sin(t*4))*0.15f; if(t>a.timer||(skipReq&&t>0.2f)){ if(skipReq&&t<a.timer-0.5f) emit(Event::StopVoice); fightOn(); } }
      break; }
    case Act::Approach:{ ease(a.lean,0.05f,4); ease(a.roll,0,6); if(dead){ hopMove(a,a.home,a.speed*0.5f,dt); break; } if(gap>2.0f) hopMove(a,player.pos,a.speed*(rage?1.25f:1.f)*(gap>14?1.5f:1.f),dt); else { face(a,d,2.5f,dt); a.hop*=0.85f; if(gap<-0.5f) slide(a,flat(-d)*(3*dt)); }
      if(t>a.timer&&(gap<6.5f||t>a.timer+1.4f)) chooseAct(a); break; }
    case Act::Recover: ease(a.lean,0,3.5f); ease(a.roll,0,8); if(t>a.timer*T){ a.act=Act::Approach; a.t=0; a.timer=rnd(0.35f,0.9f)*T; } break;
    case Act::Stunned: a.roll=0.09f*std::sin(t*5)*clampf(a.timer-t,0,1); a.lean=0.06f*std::cos(t*5); if((int)(time*60)%20==0) fx("glow",a.pos+Vec3{0,a.height*0.9f,0},0.6f); if(t>a.timer){ a.act=Act::Approach; a.t=0; a.timer=0.5f; } break;
    case Act::Stomp: if(a.phase==0){ if(windup(0.35f*T,0,2)) next(1); } else if(a.phase==1){ float k=t/(0.55f*T); a.hop=3.2f*std::sin(clampf(k,0,1)*PI*0.55f); slide(a,flat(d)*(gap>0.5f?4*dt:0)); if(k>=1) next(2); } else { a.hop-=34*dt; if(a.hop<=0){ a.hop=0; a.squash=-0.2f; slam(a,a.radius+3.0f,25,ab); landShock(a.pos,a.radius+7,8*power(a)); endAct(a,1.0f); } } break;
    case Act::TiltSlam: if(a.phase==0){ if(windup(0.95f*T,-0.32f,1.8f)){ next(1); a.dir=yawDir(a.yaw); sfxAt("swing_heavy",a.pos,1,0.5f,50); } } else if(a.phase==1){ a.lean=-0.32f+(1.35f+0.32f)*smooth(t/0.22f); if(t>=0.22f){ sfxAt("slam",a.pos+a.dir*a.height*0.5f,1,0.9f,70); shake(0.6f,a.pos); fx("impact",a.pos+a.dir*a.height*0.55f,2,2.5f); float f=dot(d,a.dir),s=std::fabs(d.x*a.dir.z-d.z*a.dir.x); if(f>0&&f<a.radius+a.height*0.85f&&s<a.radius*0.8f+0.6f&&player.pos.y-a.groundY<3) hurtPlayer(32*power(a),a.pos,12,true,ab); next(2); } } else { if(t>0.7f){ a.lean=1.35f*(1-smooth((t-0.7f)/0.7f)); if(t>1.4f) endAct(a,0.4f); } } break;
    case Act::Sweep: if(a.phase==0){ if(windup(0.7f*T,-0.15f,2)) { next(1); a.struck=false; sfxAt("swing_heavy",a.pos,1,0.55f,60); } } else if(a.phase==1){ float k=t/0.7f; a.yaw=wrapAngle(a.yaw+4*PI*dt/0.7f); a.lean=0.42f*std::sin(clampf(k,0,1)*PI); if((int)(time*60)%3==0) fx("wind",a.pos+Vec3{0,2,0},1,a.radius+2); if(!a.struck&&gap<4.2f&&player.pos.y-a.groundY<3&&player.iframes<=0){ a.struck=true; hurtPlayer(27*power(a),a.pos,14,true,ab); } if(k>=1) endAct(a,1.0f); } break;
    case Act::Ram: // TARAN; also the finisher of other abilities (a.count = 1 short wind-up)
      if(a.phase==0){ if(t<dt*1.5f) sfxAt("ram_charge",a.pos,1,1,90); slide(a,-yawDir(a.yaw)*(1.6f*dt)); if(windup((a.count?0.55f:1.0f)*T,-0.3f,3.2f)){ a.dir=flat(d); a.yaw=dirYaw(a.dir); a.timer=dist+15; a.struck=false; next(1); } }
      else { ease(a.lean,0.3f,12); Vec3 n; float sp=(rage?37.f:32.f); a.timer-=sp*dt; if(dash(a,sp,dt,43,ab,&n)){ wallHit(n); a.lean=-0.2f; endAct(a,2.2f,Act::Stunned); } else if(a.timer<=0) endAct(a,1.4f); } break;
    case Act::Ricochet: case Act::ExtremeRam:{ bool q=a.act==Act::ExtremeRam; float sp=q?46.f:36.f; int N=q?(rage?6:4):(rage?5:4);
      if(a.phase==0){ if(t<dt*1.5f) sfxAt("ram_charge",a.pos,1,q?0.8f:1.2f,90);
        if(q){ slide(a,-yawDir(a.yaw)*(5.5f*dt)); if(windup(1.25f*T,-0.38f,3)){ a.dir=flat(d); a.yaw=dirYaw(a.dir); a.struck=false; next(1); } }
        else { if(t<dt*1.5f){ float best=1e9f; float s=std::sin(clampYaw),c=std::cos(clampYaw),dx=a.pos.x-clampC.x,dz=a.pos.z-clampC.z,lx=dx*c-dz*s,lz=dx*s+dz*c; const Vec3 w[4]={{1,0,0},{-1,0,0},{0,0,1},{0,0,-1}}; float r[4]={clampH.x-lx,clampH.x+lx,clampH.z-lz,clampH.z+lz}; for(int i=0;i<4;i++){ Vec3 u=w[i]; Vec3 wd{u.x*c+u.z*s,0,-u.x*s+u.z*c}; float sc=r[i]+6*dot(wd,flat(d)); if(r[i]>a.radius+3&&sc<best){ best=sc; a.dir=wd; } } a.dir=yawDir(dirYaw(a.dir)+rnd(0.35f,0.75f)*(rnd()<0.5f?-1:1)); }
          face(a,a.dir,5,dt); a.lean+=(-0.28f-a.lean)*5*dt; a.roll=std::sin(time*55)*0.012f; if(t>0.85f*T){ a.struck=false; next(1); } } }
      else { ease(a.lean,0.3f,12); a.yaw=dirYaw(a.dir); Vec3 n; if(dash(a,sp*(rage?1.1f:1),dt,q?46.f:34.f,ab,&n)){ wallHit(n); if(++a.count>N){ endAct(a,q?2.6f:4.0f,Act::Stunned); break; } a.dir=aimBounce(a,a.dir,n,0.75f); a.struck=false; } else if(t>9){ endAct(a,2,Act::Stunned); } }
      break; }
    case Act::SuperAttack: if(a.phase==0){ if(t<dt*1.5f) sfxAt("ram_charge",a.pos,1,0.7f,90); slide(a,-yawDir(a.yaw)*(4.2f*dt)); a.hop=std::fabs(std::sin(t*7))*0.25f; if(windup(1.7f*T,-0.42f,3)){ a.dir=flat(d); a.speed=6; a.struck=false; a.hop=0; next(1); } }
      else { a.speed=std::min(46.f,a.speed+75*dt); if(t<0.45f){ float y=dirYaw(a.dir),w=wrapAngle(dirYaw(d)-y); a.dir=yawDir(y+clampf(w,-0.6f*dt,0.6f*dt)); } a.yaw=dirYaw(a.dir); ease(a.lean,0.4f,10); Vec3 n; float v=a.speed; if(dash(a,v,dt,46,ab,&n)){ wallHit(n); a.speed=bossDef(a.key)->speed; endAct(a,2.4f,Act::Stunned); } } break;
    case Act::DiagonalWind:
      if(a.phase==0){ a.roll=0.16f*std::sin(t*9); face(a,d,3,dt); if((int)(time*60)%6==0) fx("wind",player.pos,1,2); if(t<dt*1.5f) sfxAt("wind",player.pos,1,1,60); if(t>0.85f*T){ next(1); if(!dead){ player.st=PS::Lifted; player.t=0; player.liftY=a.groundY+9; player.iframes=0; player.vel.y=8; } a.target=a.pos; } }
      else if(a.phase==1){ a.roll*=0.9f; float k=smooth(t/(1.2f*T)); a.pos.y=a.groundY+5.2f*k; face(a,d,4,dt); a.lean=-0.35f*k; if((int)(time*60)%5==0) fx("wind",player.pos,1,2); if(t>1.45f*T){ a.dir=flat(d); a.yaw=dirYaw(a.dir); a.timer=dist+14; a.struck=false; sfxAt("ram_charge",a.pos,1,1.3f,90); next(2); } }
      else if(a.phase==2){ ease(a.lean,0.6f,12); a.timer-=40*dt; Vec3 n; bool w=dash(a,40,dt,44,ab,&n); if(w) wallHit(n); if(w||a.timer<=0){ if(player.st==PS::Lifted){ player.st=PS::Flung; player.t=0; player.softLand=2; } a.vel.y=0; next(3); } }
      else { a.vel.y-=45*dt; a.pos.y+=a.vel.y*dt; ease(a.lean,0,6); if(a.pos.y<=a.groundY){ a.pos.y=a.groundY; a.vel={}; a.squash=-0.2f; bool l=a.landed; slam(a,a.radius+1.2f,18,nullptr); a.landed=l; endAct(a,1.7f); } } break;
    case Act::Jump: case Act::TripleJump:{ bool tr=a.act==Act::TripleJump; float cr=(tr?(a.count?0.32f:0.6f):0.75f)*T,air=tr?0.62f:0.78f;
      if(a.phase==0){ face(a,d,5,dt); a.squash=-0.3f*clampf(t/cr,0,1); if(t>=cr){ a.target=a.pos; Vec3 to=player.pos+Vec3{player.vel.x,0,player.vel.z}*0.3f; Actor probe=a; probe.pos=a.pos; Vec3 dd=to-a.pos; dd.y=0; slide(probe,dd); a.dir={probe.pos.x,a.groundY,probe.pos.z}; a.squash=0.25f; sfxAt("jump",a.pos,1,0.7f,60); fx("dust",a.pos,2,2); next(1); } }
      else if(a.phase==1){ float k=clampf(t/air,0,1); leap(a.target,a.dir,k,tr?9.f:15.f); a.lean=0.35f*(k-0.5f)*2; if(k>=1){ a.pos.y=a.groundY; a.lean=0; a.squash=-0.35f; crack(a.radius*(tr?1.9f:2.6f)); slam(a,a.radius+1.9f,tr?25.f:42.f,ab); landShock(a.pos,tr?9.f:15.f,(tr?5.f:9.f)*power(a)); if(tr&&++a.count<3) next(0); else if(tr){ next(2); sfxAt("ram_charge",a.pos,1,1.1f,90); } else endAct(a,2.1f); } }
      else if(a.phase==2){ slide(a,-yawDir(a.yaw)*(3*dt)); if(windup(0.7f*T,-0.3f,4)){ a.dir=flat(d); a.yaw=dirYaw(a.dir); a.timer=dist+16; a.struck=false; next(3); } }
      else { ease(a.lean,0.35f,12); Vec3 n; a.timer-=39*dt; if(dash(a,39,dt,42,ab,&n)){ wallHit(n); endAct(a,3.0f,Act::Stunned); } else if(a.timer<=0) endAct(a,2.4f); } break; }
    case Act::SuperJump:
      if(a.phase==0){ a.squash=-0.35f*clampf(t/(0.65f*T),0,1); face(a,d,4,dt); if(t>0.65f*T){ sfxAt("jump",a.pos,1,0.55f,80); fx("dust",a.pos,3,2); a.vel.y=95; next(1); } }
      else if(a.phase==1){ a.pos.y+=a.vel.y*dt; a.target=player.pos; if(t>0.55f) next(2); }
      else if(a.phase==2){ Vec3 to=player.pos; if(t<0.75f*T){ a.target.x+=(to.x-a.target.x)*9*dt; a.target.z+=(to.z-a.target.z)*9*dt; } a.target.y=a.groundY; if(t>1.05f*T){ Actor probe=a; probe.pos={clampC.x,a.groundY,clampC.z}; Vec3 dd=a.target-probe.pos; dd.y=0; slide(probe,dd); a.pos={probe.pos.x,a.groundY+48,probe.pos.z}; a.prev=a.pos; next(3); } }
      else if(a.phase==3){ a.pos.y-=150*dt; if(a.pos.y<=a.groundY){ a.pos.y=a.groundY; a.squash=-0.4f; crack(a.radius*2.6f); slam(a,a.radius+2.0f,50,ab); landShock(a.pos,14,14*power(a)); if(a.landed||dead) endAct(a,1.8f); else { next(4); sfxAt("ram_charge",a.pos,1,1,90); } } }
      else if(a.phase==4){ if(windup(0.6f*T,-0.32f,6)){ a.dir=flat(d); a.yaw=dirYaw(a.dir); a.timer=dist+16; a.struck=false; next(5); } }
      else { ease(a.lean,0.35f,12); Vec3 n; a.timer-=42*dt; if(dash(a,42,dt,42,ab,&n)){ wallHit(n); endAct(a,2.4f,Act::Stunned); } else if(a.timer<=0) endAct(a,1.7f); } break;
    case Act::Summon: if(a.phase==0){ if(t<dt*1.5f) say("king_summon"); a.hop=1.2f*smooth(t/1.0f); a.roll=0.05f*std::sin(t*12); if(t>1.3f*T){ a.hop=0; slam(a,a.radius+2,16,ab); sfxAt("summon",a.pos,1,1,90);
          for(int i=0;i<5;i++){ float y=a.yaw+(i-2)*0.62f; world::Marker m; m.pos=a.pos+yawDir(y)*(a.radius+3.2f); m.pos.y=a.groundY; float s=std::sin(clampYaw),c=std::cos(clampYaw),dx=m.pos.x-clampC.x,dz=m.pos.z-clampC.z,lx=clampf(dx*c-dz*s,-clampH.x+1,clampH.x-1),lz=clampf(dx*s+dz*c,-clampH.z+1,clampH.z-1); m.pos.x=clampC.x+lx*c+lz*s; m.pos.z=clampC.z-lx*s+lz*c; m.yaw=y;
            Vec3 at=m.pos; later.push_back([this,m,at]{ Actor& p=spawn("minion",Role::Minion,Piece::Pawn,1.15f,m); p.name="Пешка Короля"; p.hp=p.maxHp=p.hpTrail=100; p.damage=12; p.act=Act::Chase; p.groundY=at.y; p.pos.y=at.y+0.1f; p.vel.y=8; p.count=1; fx("summon",at,2); }); } endAct(a,1.2f); } } break;
    case Act::Whirlwind:
      if(a.phase==0){ face(a,d,3,dt); a.yaw=wrapAngle(a.yaw+t*8*dt); if(t<dt*1.5f) sfxAt("wind",player.pos,1,0.8f,70); if((int)(time*60)%4==0) fx("wind",player.pos,1.5f,2.5f); if(t>1.0f*T){ next(1); if(!dead){ player.st=PS::Lifted; player.t=0; player.liftY=a.groundY+7; player.vel.y=8; player.iframes=0; } } }
      else if(a.phase==1){ if((int)(time*60)%4==0) fx("wind",player.pos,1.5f,2.5f); if(dist>1) slide(a,flat(d)*std::min(dist,17*dt)); a.hop=std::fabs(std::sin(t*9))*0.3f; a.yaw=wrapAngle(a.yaw+7*dt); if(t>1.3f*T){ a.hop=0; a.squash=0.2f; sfxAt("jump",a.pos,1,0.6f,80); a.vel.y=24; next(2); a.struck=false; } }
      else { a.vel.y-=34*dt; a.pos.y+=a.vel.y*dt; a.yaw=wrapAngle(a.yaw+9*dt); slide(a,flat(d)*std::min(dist,6*dt));
        if(!a.struck&&player.st==PS::Lifted&&a.vel.y>0&&t>0.12f&&dist<a.radius+2.5f){ a.struck=true; float dm=18*power(a)*DAMAGE_TAKEN; if(prog.armor) dm*=0.65f; if(!god) player.hp-=dm; damageTaken+=(int)dm; stats[ab].hit++; a.landed=true; hurtFx=0.7f; player.flash=1; player.st=PS::Flung; player.t=0; player.softLand=0; player.hurled=true; player.vel={rnd(-3,3),37,rnd(-3,3)}; sfxAt("ram_impact",player.pos); shake(0.8f,player.pos); fx("impact",player.pos,2,2); if(player.hp<=0) die(); else toast("Пробел перед землёй смягчит падение"); }
        if(a.pos.y<=a.groundY){ a.pos.y=a.groundY; a.vel={}; a.squash=-0.3f; crack(a.radius*2); bool l=a.landed; if(player.st==PS::Lifted){ player.st=PS::Flung; player.softLand=2; } slam(a,a.radius+2,26,l?nullptr:ab); a.landed=l||a.landed; landShock(a.pos,12,12); endAct(a,2.0f); } } break;
    case Act::Dying:{ a.hop=0; if(a.phase==0){ if(a.pos.y>a.groundY){ a.vel.y-=40*dt; a.pos.y=std::max(a.groundY,a.pos.y+a.vel.y*dt); } a.lean*=0.94f; a.roll=0.05f*std::sin(t*22)*clampf(1.3f-t,0,1); if((int)(time*60)%8==0) fx("shards",a.pos+Vec3{rnd(-2,2),rnd(2,a.height),rnd(-2,2)},1); if(t>1.3f&&a.pos.y<=a.groundY){ a.lean=a.roll=0; a.toppleDir=chooseTopple(a); sfxAt("crack",a.pos,1,0.6f,90); next(1); } }
      else { float k=t/1.5f; a.topple=lyingAngle(a.piece)*std::min(1.f,k*k*k); if(k>=1){ a.act=Act::Dead; a.t=0; bossDefeated(a); } } break; }
    default: break; }
 }
void Game::hopMove(Actor& a,Vec3 to,float speed,float dt,float turn){
  Vec3 d=to-a.pos; if(lengthXZ(d)<0.5f){ a.hop*=0.9f; return; } face(a,d,turn*0.5f,dt); float o=a.hopPhase; a.hopPhase+=dt*5.2f; a.hop=std::fabs(std::sin(a.hopPhase))*0.55f; float push=0.35f+0.95f*std::fabs(std::sin(a.hopPhase)); slide(a,yawDir(a.yaw)*(speed*push*dt));
  if((int)(o/PI)!=(int)(a.hopPhase/PI)){ sfxAt("step_stone",a.pos,0.9f,rnd(0.8f,0.95f),60); shake(0.12f,a.pos); fx("dust",a.pos,1,2); a.squash=-0.05f; } }
void Game::bossDefeated(Actor& a){
  auto* def=bossDef(a.key); Vec3 dir=yawDir(a.toppleDir),mid=a.pos+dir*(a.radius+a.height*0.5f); sfxAt("boss_down",mid,1,1,150); shake(1.3f,mid); for(int i=0;i<5;i++) fx("impact",a.pos+dir*(a.radius+a.height*i/4.f),2,2.5f);
  auto cols=corpseColliders(a.pos,a.toppleDir,a.piece,a.height); world.addGroup(cols); world.pushOut(player.pos,0.45f,1.6f,StepUp); prog.corpses.push_back({def->key,a.pos,a.toppleDir});
  prog.flags.insert(std::string("boss_")+def->key); bossId=-1; clampOn=false; prog.trophies=std::min(5,prog.trophies+1); prog.coins+=def->coins; player.hp=player.hpTrail=maxHp(); sfx("coin"); toast("+"+std::to_string(def->coins)+" ChessCoin");
  std::string n=def->name; size_t c=n.find(','); showBanner((c==std::string::npos?n:n.substr(0,c))+(a.piece==Piece::Rook?" повержена":" повержен"));
  prog.maxPotions++; prog.potions=prog.maxPotions; toast("Сила фигуры: урон +6%, здоровье +20, зелий больше на одно"); openGate(def->gateIn,true); if(*def->gateOut) openGate(def->gateOut,true);
  if(a.piece==Piece::Rook){ showDyn("stairs_intact",false); showDyn("stairs_rubble",true); if(int i=gate("stairs_rubble");i>=0) for(int k=0;k<4;k++) fx("impact",level.dynamics[i].pos+Vec3{rnd(-5,5),1,rnd(-4,4)},3,3); if(prog.weapon==1){ prog.weapon=2; toast("Осколок ладьи восстановил каменный меч"); } }
  if(a.piece==Piece::Bishop&&prog.sharp<5){ prog.sharp++; toast("Осколок слона заточил меч: урон +8%"); }
  if(a.piece==Piece::Bishop){ // the kidnapped rook falls out of the bishop
    Vec3 side{dir.z,0,-dir.x}; Vec3 best=a.pos; float bs=1e9f; for(int s=-1;s<=1;s+=2) for(int i=0;i<6;i++){ Vec3 q=a.pos+dir*(a.radius+a.height*(0.2f+0.15f*i))+side*(s*(a.radius+1.6f)); q.y=a.groundY; if(world.blocked(q,0.8f,2,StepUp)||std::fabs(q.x-clampC.x)>clampH.x-1.5f||std::fabs(q.z-clampC.z)>clampH.z-1.5f) continue; float l=lengthXZ(q-player.pos); if(l>2&&l<bs){ bs=l; best=q; } }
    prog.corpses.push_back({"merchant_rook",best,dirYaw(player.pos-best)}); prog.flags.insert("rook_gone"); world::Marker m; m.pos=best; m.yaw=dirYaw(player.pos-best); later.push_back([this,m]{ Actor& r=spawn("merchant_rook",Role::Merchant,Piece::Rook,2.0f,m); r.name="Ладья-торговка"; r.pos=r.prev=r.home=m.pos; r.hop=7; r.count=-1; }); if(!has("quest_yes")) sayText("Ладья-торговка","Свободна... Но уговора у нас не было, белая."); }
  if(a.piece==Piece::King){ victoryT=0; } else levelMusic();
  save(); }
}
