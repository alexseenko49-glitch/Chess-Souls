#include "game.h"
#include "nav.h"
namespace cs {
static Vec3 flat(Vec3 v){ return normalize({v.x,0,v.z}); }
static void face(Actor& a,Vec3 d,float rate,float dt){ if(lengthXZ(d)<0.01f) return; float dy=wrapAngle(dirYaw(d)-a.yaw); a.yaw=wrapAngle(a.yaw+clampf(dy,-rate*dt,rate*dt)); }
void Game::smallMove(Actor& a,Vec3 dir,float speed,float dt){
  Vec3 v=dir*speed; v.y=-4; Vec3 extra{}; for(auto& o:actors) if(&o!=&a&&o.alive()){ Vec3 d=a.pos-o.pos; float r=a.radius+o.radius+0.15f,l=lengthXZ(d); if(l<r&&l>0.01f&&std::fabs(d.y)<2) extra+=Vec3{d.x/l,0,d.z/l}*std::min(0.05f,r-l); }
  { Vec3 d=a.pos-player.pos; float r=a.radius+0.45f,l=lengthXZ(d); if(l<r&&l>0.01f&&std::fabs(d.y)<1.5f) extra+=Vec3{d.x/l,0,d.z/l}*std::min(0.04f,r-l); }
  Vec3 old=a.pos; world.move(a.pos,v,extra,dt,a.radius,a.height,true); if(world.ground(a.pos.x,a.pos.z,a.pos.y+0.5f)<old.y-1.2f) a.pos=old;
  if(speed>0.1f){ float o=a.hopPhase; a.hopPhase+=dt*(6+speed); a.hop=std::fabs(std::sin(a.hopPhase))*0.05f*a.height*(speed>2.5f?1.5f:1.f); if((int)(o/PI)!=(int)(a.hopPhase/PI)){ a.squash=-0.06f; float d=length(a.pos-player.pos); if(d<18) sfxAt("step",a.pos,0.22f,rnd(0.75f,0.95f),14); } } else a.hop*=std::exp(-12*dt); }
void Game::hurtActor(Actor& a,float dmg,Vec3 from){
  if(!a.alive()||(a.kind=="shadow"&&a.act==Act::SuperJump)) return; a.hp-=dmg; a.flash=1; Vec3 at=a.pos+flat(from-a.pos)*a.radius*0.8f; at.y=std::max(from.y,a.pos.y)+1.0f; sfxAt("hit_stone",at,1,rnd(0.9f,1.1f)); fx("shards",at,0.8f); fx("sparks",at,0.8f);
  if(a.role==Role::Guard){ a.alerted=true; if(a.act==Act::Sleep||a.act==Act::Return) a.act=Act::Chase; if(!a.elite&&((a.act==Act::WindUp&&dmg>a.maxHp*0.2f)||a.act==Act::Chase||a.act==Act::Approach||(a.act==Act::Sweep&&a.phase==0))){ a.act=Act::Recover; a.t=0.35f; a.swing=-1; } a.pos+=Vec3{}; a.roll=rnd()<0.5f?0.15f:-0.15f; }
  if(a.role==Role::Minion){ a.act=Act::Recover; a.t=0; a.vel=flat(a.pos-from)*7; }
  if(a.hp<=0){ a.hp=0; kill(a); } }
void Game::kill(Actor& a){
  prog.kills++; a.t=0; a.phase=0; a.act=Act::Dying; a.swing=-1;
  if(player.lock==a.id){ player.lock=-1; pickTarget(0); }
  if(a.boss){ if(a.landed==false&&*actName(a.act)) stats[actName(a.act)].avoided++; const BossDef* d=bossDef(a.key); cinematic=false; player.hitstop=0.12f; a.pos.y=std::max(a.pos.y,a.groundY); say(d->death); setMusic(""); for(auto& m:actors) if(m.role==Role::Minion&&m.alive()){ m.hp=0; m.act=Act::Dying; m.t=0; m.toppleDir=rnd(0,6); } shocks.clear(); a.toppleDir=0; if(player.st==PS::Lifted){ player.st=PS::Flung; player.softLand=3; } player.softLand=std::max(player.softLand,5.f); return; }
  if(!a.kind.empty()){ a.toppleDir=dirYaw(a.pos-player.pos); sfxAt("crack",a.pos); fx("shards",a.pos+Vec3{0,a.height*0.6f,0},a.elite?5:2); if(a.elite) eliteDown(a); else { int c=(a.piece==Piece::Rook?22:a.piece==Piece::Knight?16:a.piece==Piece::Bishop?14:9); if(has("perk_queen")) c=c*3/2; dropCoins(a.pos,c); std::string g=a.group; later.push_back([this,g]{ groupCheck(g); }); } return; }
  a.toppleDir=dirYaw(a.pos-player.pos); sfxAt("crack",a.pos); fx("shards",a.pos+Vec3{0,a.height*0.6f,0},2); dropCoins(a.pos,a.role==Role::Minion?3:prog.level=="tower"?30:prog.level=="knight_queen"?25:40); }
void Game::updateActor(Actor& a,float dt){
  a.t+=dt; a.flash=std::max(0.f,a.flash-dt*5); a.squash*=std::exp(-9*dt); if(!a.boss) a.roll*=std::exp(-6*dt); a.hpTrail=std::max(a.hp,a.hpTrail-a.maxHp*0.25f*dt); if(a.hidden||a.remove) return;
  if(a.boss){ updateBoss(a,dt); return; }
  if(a.act==Act::Dying){ a.hop=0; a.topple=std::min(1.62f,1.62f*(a.t*2.2f)*(a.t*2.2f)); if(a.phase==0&&a.topple>=1.6f){ a.phase=1; sfxAt("land",a.pos,0.9f,0.8f); fx("dust",a.pos,1.5f); shake(0.15f,a.pos); } a.dissolve=clampf((a.t-3)/1.5f,0,1); if(a.t>4.5f) a.remove=true; return; }
  switch(a.role){ case Role::Guard: updateGuard(a,dt); break; case Role::Minion: updateMinion(a,dt); break; default: updateCitizen(a,dt); } }
void Game::updateCitizen(Actor& a,float dt){
  if(a.role==Role::Merchant){ if(a.count==-1){ a.vel.y-=22*dt; a.hop+=a.vel.y*dt; if(a.hop<=0){ a.hop=0; a.count=0; a.squash=-0.3f; sfxAt("land",a.pos); fx("dust",a.pos,2); } a.lean=a.hop*0.2f; return; }
    a.hopPhase+=dt; a.lean=0.03f*std::sin(a.hopPhase*1.3f); Vec3 d=player.pos-a.pos; face(a,lengthXZ(d)<9&&std::fabs(d.y)<3?d:yawDir(a.homeYaw),3,dt); return; }
  if(lengthXZ(a.pos-player.pos)>70) return; a.timer-=dt;
  if(a.phase==0){ smallMove(a,{},0,dt); a.lean*=std::exp(-6*dt); if(a.timer<=0){ for(int i=0;i<6;i++){ Vec3 q=a.home+yawDir(rnd(0,6.28f))*rnd(1,7); Vec3 s=a.pos; if(world.walk(s,q.x,q.z,a.radius+0.1f,a.height,0.5f)){ a.target=q; a.phase=1; a.timer=8; break; } } if(a.phase==0) a.timer=1; } }
  else { Vec3 d=a.target-a.pos; if(lengthXZ(d)<0.4f||a.timer<=0){ a.phase=0; a.timer=rnd(1.5f,6); return; } face(a,d,4,dt); smallMove(a,yawDir(a.yaw),1.5f,dt); a.lean=0.06f; } }
void Game::updateGuard(Actor& a,float dt){
  Vec3 d=player.pos-a.pos; float dist=lengthXZ(d)-a.radius-0.42f; bool see=!dead&&std::fabs(d.y)<(a.act==Act::Jump?9.f:4.f)&&lengthXZ(a.home-player.pos)<(a.kind.empty()?30.f:a.group=="wave"||a.group=="shadow"||a.group=="champion"?90.f:26.f); a.cd-=dt;
  if(a.act==Act::Sleep){ a.hopPhase+=dt; a.lean=0.02f*std::sin(a.hopPhase); smallMove(a,{},0,dt); if(see&&lengthXZ(d)<(a.elite?14:11)&&(a.kind.empty()||world.cast(a.pos+Vec3{0,1.2f,0},normalize(Vec3{d.x,0,d.z}),lengthXZ(d),0.1f)>lengthXZ(d)*0.93f)){ if(a.elite){ eliteId=a.id; setMusic("boss"); showBanner(a.name); } a.act=Act::Chase; a.alerted=true; for(auto& o:actors) if(o.role==Role::Guard&&o.act==Act::Sleep&&length(o.pos-a.pos)<9) o.act=Act::Chase; sfxAt("roar_rook",a.pos,0.35f,1.8f); } return; }
  if(!a.kind.empty()&&see){ float od=dist; eliteAct(a,dt,od); if(a.act==Act::Ram||a.act==Act::Jump||a.act==Act::Sweep||a.act==Act::Stomp||a.act==Act::Stunned||a.act==Act::SuperJump||a.act==Act::Approach) return; }
  else if(a.act==Act::Ram||a.act==Act::Jump||a.act==Act::Sweep||a.act==Act::Stomp||a.act==Act::Stunned||a.act==Act::SuperJump||a.act==Act::Approach){ { float gy=world.ground(a.pos.x,a.pos.z,a.pos.y+0.6f); if(gy>a.pos.y-12) a.pos.y=gy; } a.act=Act::Return; a.lean=0; a.hop=0; }
  if(!see&&a.act!=Act::WindUp&&a.act!=Act::Strike) a.act=Act::Return;
  auto busy=[&]{ for(auto& o:actors) if(&o!=&a&&o.role==Role::Guard&&(o.act==Act::WindUp||o.act==Act::Strike)) return true; return false; };
  switch(a.act){
    case Act::Return:{ Vec3 h=a.home-a.pos; if(a.t>20&&dist>12&&!a.kind.empty()) a.pos=a.prev=a.home; if(see){ a.act=Act::Chase; break; } if(lengthXZ(h)<0.6f){ a.act=Act::Sleep; if(a.id==eliteId){ eliteId=-1; levelMusic(); } a.hp=a.hpTrail=a.maxHp; a.yaw=a.homeYaw; break; } face(a,h,5,dt); smallMove(a,yawDir(a.yaw),a.speed,dt); break; }
    case Act::Chase:{ face(a,d,6,dt); if(dist>1.7f) smallMove(a,yawDir(a.yaw),a.speed,dt); else if(!busy()&&a.t>0.3f){ a.act=Act::WindUp; a.t=0; a.swingKind=rnd()<0.5f?0:2; a.struck=false; } else { Vec3 side{d.z,0,-d.x}; smallMove(a,flat(side)*((a.id&1)?1.f:-1.f),1.2f,dt); } a.lean=0.07f; a.swing=-1; break; }
    case Act::WindUp:{ float w=a.swingKind==2?0.8f:0.62f; smallMove(a,{},0,dt); if(a.t<w*0.8f) face(a,d,4,dt); a.lean=-0.25f*clampf(a.t/w,0,1); a.swing=0.35f*clampf(a.t/w,0,1); if(a.t>=w){ a.act=Act::Strike; a.t=0; a.dir=yawDir(a.yaw); sfxAt("swing_heavy",a.pos,0.8f); } break; }
    case Act::Strike:{ smallMove(a,a.dir,dist>0.3f?5.f:0.f,dt); a.lean=0.3f; a.swing=0.35f+0.23f*clampf(a.t/0.2f,0,1); if(!a.struck&&a.t>0.1f&&dist<2.1f+(a.elite&&a.height>2.5f?1.1f:0.f)&&dot(flat(d),a.dir)>(a.swingKind==2?0.75f:0.35f)&&std::fabs(d.y)<2){ a.struck=true; hurtPlayer(a.damage*(a.swingKind==2?1.35f:1.f),a.pos,6,false); }
      if(a.t>0.24f){ a.act=Act::Recover; a.t=0; if(a.swingKind==2){ fx("dust",a.pos+a.dir*1.8f,1); shake(0.1f,a.pos); } } break; }
    default:{ smallMove(a,{},0,dt); a.lean*=std::exp(-5*dt); if(a.swing>=0){ a.swing=0.72f+0.28f*clampf(a.t/0.8f,0,1); if(a.swing>=1) a.swing=-1; } if(a.t>0.95f){ a.act=Act::Chase; a.t=0; } } } }
void Game::updateMinion(Actor& a,float dt){
  Vec3 d=player.pos-a.pos; float dist=lengthXZ(d)-a.radius-0.42f;
  if(clampOn){ a.pos.x=clampf(a.pos.x,clampC.x-clampH.x+0.5f,clampC.x+clampH.x-0.5f); a.pos.z=clampf(a.pos.z,clampC.z-clampH.z+0.5f,clampC.z+clampH.z-0.5f); }
  if(a.act==Act::Chase){ face(a,d,7,dt); if(a.count==1){ a.vel.y-=22*dt; a.pos.y+=a.vel.y*dt; if(a.pos.y<=a.groundY){ a.pos.y=a.groundY; a.count=0; fx("dust",a.pos,1); } return; } smallMove(a,yawDir(a.yaw),dist>1.6f?4.6f:0.f,dt); a.lean=0.12f; if(dist<1.8f&&a.t>0.6f+0.12f*(a.id%5)&&!dead){ a.act=Act::WindUp; a.t=0; } }
  else if(a.act==Act::WindUp){ face(a,d,5,dt); a.lean=-0.35f*clampf(a.t/0.45f,0,1); a.squash=-0.15f; if(a.t>0.45f){ a.act=Act::Strike; a.t=0; a.dir=yawDir(a.yaw); a.struck=false; } }
  else if(a.act==Act::Strike){ smallMove(a,a.dir,9,dt); a.lean=0.6f; a.hop=0.4f*std::sin(clampf(a.t/0.3f,0,1)*PI); if(!a.struck&&dist<0.35f&&std::fabs(d.y)<1.2f){ a.struck=true; hurtPlayer(a.damage,a.pos,4,false,"summon"); } if(a.t>0.3f){ a.act=Act::Recover; a.t=0; a.vel={}; } }
  else { smallMove(a,flat(a.vel),lengthXZ(a.vel),dt); a.vel=a.vel*std::exp(-6*dt); a.lean*=std::exp(-6*dt); if(a.t>0.8f){ a.act=Act::Chase; a.t=0; } } }

std::vector<Collider> Game::corpseColliders(Vec3 pos,float dir,Piece pc,float h) const { // tapered lying body: foot, shaft, crown
  float R=models::pieceRadius(pc)*h; Vec3 d=yawDir(dir); std::vector<Collider> r; struct S{float a,b,w;}; const S s[]={{0,0.22f,1.f},{0.22f,0.68f,0.72f},{0.68f,1.f,0.8f}};
  for(auto& k:s){ Collider c; float w=R*k.w; float a=k.a*h,b=k.b*h; c.half={w,R*0.5f+w*0.5f,(b-a)/2}; c.center=pos+d*(R+(a+b)/2)+Vec3{0,c.half.y,0}; c.yaw=dir; r.push_back(c); } return r; }
float Game::chooseTopple(const Actor& a){
  const BossDef* def=bossDef(a.key); float R=a.radius; struct C{float s,y;}; std::vector<C> cand; Vec3 goal=clampC; for(const char* g:{def->gateIn,def->gateOut}) if(int i=gate(g);i>=0) goal=level.dynamics[i].pos;
  float s=std::sin(clampYaw),k=std::cos(clampYaw); auto local=[&](Vec3 p){ float dx=p.x-clampC.x,dz=p.z-clampC.z; return Vec3{dx*k-dz*s,0,dx*s+dz*k}; };
  { Vec3 l=local(goal); l.x=clampf(l.x,-clampH.x+0.8f,clampH.x-0.8f); l.z=clampf(l.z,-clampH.z+0.8f,clampH.z-0.8f); goal={clampC.x+l.x*k+l.z*s,a.groundY,clampC.z-l.x*s+l.z*k}; }
  for(int i=0;i<24;i++){ float y=i*PI/12; Vec3 d=yawDir(y); Vec3 tip=local(a.pos+d*(R+a.height)); float over=std::max({0.f,std::fabs(tip.x)+R*0.8f-clampH.x,std::fabs(tip.z)+R*0.8f-clampH.z});
    auto seg=[&](Vec3 p){ Vec3 v=p-a.pos; float t=clampf(v.x*d.x+v.z*d.z,0,R+a.height); return lengthXZ(p-(a.pos+d*t)); };
    float sc=-over*4+std::min(seg(player.pos),R+3)*2+std::min(seg(goal),R+6); cand.push_back({sc,y}); }
  std::sort(cand.begin(),cand.end(),[](const C& x,const C& y){return x.s>y.s;});
  Vec3 from=player.pos; from.y=a.groundY;
  for(int i=0;i<8;i++){ CollisionWorld w=world; w.addGroup(corpseColliders({a.pos.x,a.groundY,a.pos.z},cand[i].y,a.piece,a.height)); Vec3 f=from; w.pushOut(f,0.45f,1.6f,StepUp); if(!findPath(w,f,goal,0.5f,1.6f,1.4f,9000,2.f).empty()) return cand[i].y; }
  return cand[0].y; }
}
