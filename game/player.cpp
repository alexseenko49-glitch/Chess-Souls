#include "game.h"
namespace cs {
constexpr float PR=0.42f,PH=1.6f,Grav=24;
static Vec3 flat(Vec3 v){ return normalize({v.x,0,v.z}); }
void Game::pickTarget(int dir){
  int best=-1; float bs=1e9f; Vec3 f=yawDir(cam.yaw); const Actor* cur=actor(player.lock); float curA=cur?wrapAngle(dirYaw(cur->pos-player.pos)-cam.yaw):0;
  for(auto& a:actors){ if(!a.alive()||a.role==Role::Citizen||a.role==Role::Merchant||a.act==Act::Intro) continue; float d=lengthXZ(a.pos-player.pos); if(d>(a.boss?90.f:26.f)) continue; if(!a.boss&&std::fabs(a.pos.y-player.pos.y)>5) continue; if(!a.boss&&world.cast(player.pos+Vec3{0,1.3f,0},flat(a.pos-player.pos),d,0.08f)<d*0.92f-0.6f) continue; float ang=wrapAngle(dirYaw(a.pos-player.pos)-cam.yaw); float s;
    if(dir==0){ s=d+std::fabs(ang)*8+(a.boss?-4.f:0.f)+(a.act==Act::Sleep||a.act==Act::Return?22.f:0.f); if(!a.boss&&dot(flat(a.pos-player.pos),f)<-0.2f&&d>5) continue; }
    else { if(a.id==player.lock) continue; float da=wrapAngle(ang-curA)*(dir>0?-1:1); if(da<=0) continue; s=da; }
    if(s<bs){ bs=s; best=a.id; } }
  if(best>=0) player.lock=best; else if(dir==0) player.lock=-1; }
void Game::playerStrike(float mult,float reach,float arc){
  Vec3 f=yawDir(player.yaw); bool any=false;
  for(auto& a:actors){ if(!a.alive()||a.act==Act::Intro||a.role==Role::Citizen||a.role==Role::Merchant) continue; Vec3 d=a.pos-player.pos; float by=a.pos.y+a.hop-player.pos.y; if(by>2.2f||by<-a.height) continue;
    float dist=lengthXZ(d)-a.radius; if(dist>reach) continue; if(dist>0.3f&&dot(flat(d),f)<arc) continue; hurtActor(a,weaponDamage()*mult*rnd(0.95f,1.05f),player.pos); any=true; }
  for(auto& c:crates) if(!c.broken){ Vec3 d=c.pos-player.pos; if(lengthXZ(d)<reach+0.6f&&dot(flat(d),f)>0.1f){ breakCrate(c); any=true; } }
  if(any) player.hitstop=0.045f; else if(world.cast(player.pos+Vec3{0,0.8f,0},f,reach*0.7f,0.05f)<reach*0.69f){ sfxAt("block",player.pos+f*reach*0.7f,0.4f,1.2f); fx("sparks",player.pos+f*reach*0.7f+Vec3{0,0.8f,0},0.6f); } }
void Game::breakCrate(Crate& c){ c.broken=true; c.t=0; world.setEnabled(c.group,false); sfxAt("crate_break",c.pos); fx("shards",c.pos+Vec3{0,0.5f,0},1.2f); fx("dust",c.pos,1); int n=std::atoi(c.key.c_str()+6);
  if(n==0) dropCoins(c.pos,15); else if(n==1) dropCoins(c.pos,20); else if(n==2){ prog.potions=std::min(prog.potions+1,prog.maxPotions); toast("Найдено зелье. Клавиша R"); sfx("pickup"); dropCoins(c.pos,10); } else if(n==3) dropCoins(c.pos,25); else if(n==4) toast("Ящик пуст"); else { prog.knives+=3; toast("Найдены метательные ножи: 3. Клавиша G"); sfx("pickup"); }
  prog.flags.insert("open_"+prog.level+"_"+c.key); }
void Game::dropCoins(Vec3 p,int amount){ int n=std::clamp(amount/5,1,24); for(int i=0;i<n;i++){ Pickup c; c.kind="coin"; c.pos=p+Vec3{0,0.8f,0}; float a=rnd(0,6.28f); c.vel=yawDir(a)*rnd(1,3.5f)+Vec3{0,rnd(4,7),0}; c.amount=amount/n+(i<amount%n?1:0); pickups.push_back(c); } }
Game::Hurt Game::hurtPlayer(float dmg,Vec3 from,float knock,bool heavy,const char* ab){
  Player& p=player; if(dead||victoryT>=0||p.iframes>0||transT>=0) return Missed; Vec3 d=flat(p.pos-from); if(lengthXZ(d)<0.1f) d=-yawDir(p.yaw);
  if(prog.armor) dmg*=0.65f; Hurt r=Hit;
  if(p.blocking&&dot(yawDir(p.yaw),d)<0.2f){ r=Blocked; p.stamina-=dmg*(heavy?1.0f:0.7f)*STAMINA_USE; p.staminaDelay=0.8f; dmg*=has("perk_rook")?(heavy?0.25f:0.05f):heavy?0.55f:0.2f; sfxAt("block",p.pos); fx("sparks",p.pos+Vec3{0,1,0}-d*0.5f,1.5f); if(p.stamina<=0){ p.stamina=0; p.st=PS::Stagger; p.t=0; } p.vel=d*knock*0.4f; }
  else { sfxAt(heavy?"hit_stone":"hit",p.pos); fx("blood",p.pos+Vec3{0,0.9f,0},heavy?2.f:1.f); }
  if(ab){ stats[ab].hit++; for(auto& a:actors) if(a.id==bossId) a.landed=true; }
  float loss=dmg*DAMAGE_TAKEN; damageTaken+=(int)std::ceil(loss); if(!god) p.hp-=loss; p.flash=1; hurtFx=std::min(1.f,hurtFx+0.35f+dmg*0.01f);
  { emit(Event::Shake); events.back().a=clampf(dmg*0.012f,0.1f,0.8f); }
  if(p.hp<=0){ p.vel=d*knock*0.6f; die(); return r; }
  if(r==Hit){ p.t=0; p.charge=0; p.queued=false; if(heavy){ p.st=PS::Down; p.vel=d*knock+Vec3{0,5.5f,0}; p.grounded=false; p.iframes=1.5f; } else { p.st=PS::Stagger; p.vel=d*knock; p.iframes=0.55f; } }
  return r; }

void Game::updatePlayer(float dt,const Input& in){
  Player& p=player; p.t+=dt; p.iframes=std::max(0.f,p.iframes-dt); p.flash=std::max(0.f,p.flash-dt*4); p.softLand=std::max(0.f,p.softLand-dt); p.comboWindow=std::max(0.f,p.comboWindow-dt);
  p.hpTrail=std::max(p.hp,p.hpTrail-dt*(p.hpTrail-p.hp>0?35.f:0)); p.squash*=std::exp(-10*dt); p.blocking=false;
  if(cinematic&&(in.skip||in.interact||in.roll)) skipReq=true;
  bool ctl=!cinematic&&!dead&&transT<0&&victoryT<0;
  if(Actor* l=actor(p.lock); p.lock>=0&&(!l||!l->alive()||lengthXZ(l->pos-p.pos)>(l->boss?95.f:32.f))){ p.lock=-1; if(bossId>=0) if(auto* b=actor(bossId);b&&b->alive()) p.lock=bossId; }
  if(ctl&&in.lock){ if(p.lock>=0) p.lock=-1; else { pickTarget(0); if(p.lock<0) cam.yaw=p.yaw; } } if(ctl&&in.switchTarget&&p.lock>=0) pickTarget(in.switchTarget);
  Vec3 cf=yawDir(cam.move),cr{-std::cos(cam.move),0,std::sin(cam.move)}; Vec3 want=cr*in.mx+cf*in.my; float wl=lengthXZ(want); if(wl>1) want=want/wl; wl=std::min(wl,1.f); if(!ctl){ want={}; wl=0; }
  const Actor* tgt=actor(p.lock); Vec3 toT=tgt?flat(tgt->pos-p.pos):Vec3{};
  auto turn=[&](Vec3 d,float rate){ if(lengthXZ(d)>0.01f){ float dy=wrapAngle(dirYaw(d)-p.yaw); p.yaw=wrapAngle(p.yaw+clampf(dy,-rate*dt,rate*dt)); } };
  bool useStam=false; Vec3 hv{p.vel.x,0,p.vel.z}; float accel=14;
  auto spend=[&](float s){ if(s==20&&has("perk_knight")) s=10; p.stamina-=s*STAMINA_USE; p.staminaDelay=0.55f; };
  auto startAttack=[&](int c){ p.st=PS::Attack; p.t=0; p.combo=prog.weapon==0?2:c; p.struck=false; p.queued=false; spend(c==2?17.f:13.f); if(tgt) p.yaw=dirYaw(toT); else if(wl>0.2f) p.yaw=dirYaw(want); };
  auto startRoll=[&]{ p.st=PS::Roll; p.t=0; p.rollDir=wl>0.2f?flat(want):yawDir(p.yaw); p.yaw=dirYaw(p.rollDir); p.iframes=std::max(p.iframes,0.42f); spend(20); sfxAt("roll",p.pos); fx("dust",p.pos,0.6f); };
  Vec3 target{}; float g=Grav;
  switch(p.st){
    case PS::Waking: if(p.t>4.4f||(p.t>1.5f&&(in.skip||in.roll||in.light))){ p.st=PS::Move; flag("woke"); } break;
    case PS::Move:{
      bool sprint=in.sprint&&wl>0.5f&&p.stamina>0&&ctl; p.blocking=ctl&&in.block&&!sprint&&prog.weapon>0&&p.stamina>0;
      float sp=sprint?7.4f:p.blocking?2.4f:4.6f; target=want*sp; if(sprint){ p.stamina-=11*STAMINA_USE*dt; useStam=true; if(p.stamina<=0) p.staminaDelay=1; }
      if(tgt&&!sprint) turn(toT,12); else if(wl>0.1f) turn(want,11);
      if(!ctl||!p.grounded) break;
      if(in.roll&&p.stamina>4) startRoll(); else if(in.light&&p.stamina>4) startAttack(p.comboWindow>0?(p.combo+1)%3:0);
      else if(in.heavy&&p.stamina>8&&prog.weapon>0){ p.st=PS::Charge; p.t=0; p.charge=0; }
      else if(in.potion){ if(prog.potions>0&&p.hp<maxHp()){ prog.potions--; p.st=PS::Drink; p.t=0; p.struck=false; sfx("drink"); } else sfx("error",0.6f); }
      else if(in.knife){ if(prog.knives>0){ prog.knives--; p.st=PS::Throw; p.t=0; p.struck=false; if(tgt) p.yaw=dirYaw(toT); } else sfx("error",0.6f); }
      else if(in.interact) interact();
      break; }
    case PS::Roll:{ float k=p.t/0.58f; float sp=k<0.75f?9.6f:4.5f; hv=target=p.rollDir*sp; accel=60; if(in.light) p.queued=true; if(p.t>=0.58f){ p.st=PS::Move; if(p.queued&&p.stamina>4) startAttack(0); } break; }
    case PS::Attack:{ float dur=p.combo==2?0.62f:0.48f; if(p.t<dur*0.5f){ float ap=2.4f; if(tgt&&lengthXZ(tgt->pos-p.pos)-tgt->radius<0.7f) ap=0; target=yawDir(p.yaw)*ap; if(tgt) turn(toT,8); }
      if(!p.struck&&p.t>dur*0.42f){ p.struck=true; sfxAt("swing",p.pos,0.8f,prog.weapon==0?0.8f:rnd(0.95f,1.08f)); playerStrike(p.combo==2?1.35f:p.combo==1?1.05f:1.f,prog.weapon==0?1.3f:prog.weapon==1?1.8f:prog.weapon==2?2.1f:2.3f,p.combo==2?0.5f:0.15f); }
      if(p.t>0.12f&&in.light) p.queued=true; if(p.t>dur*0.6f&&in.roll&&p.stamina>4){ startRoll(); break; }
      if(p.t>dur*0.82f&&p.queued&&p.stamina>4){ startAttack((p.combo+1)%3); break; } if(p.t>dur){ p.st=PS::Move; p.comboWindow=0.35f; } break; }
    case PS::Charge:{ p.charge=std::min(1.f,p.t/0.9f); target=want*1.2f; if(tgt) turn(toT,8); else turn(want,5); if(in.roll&&p.stamina>4){ startRoll(); break; }
      if((!in.heavyHeld&&p.t>0.22f)||p.t>1.5f){ p.st=PS::Heavy; p.t=0; p.struck=false; spend(24+8*p.charge); sfxAt("swing_heavy",p.pos); } break; }
    case PS::Heavy: if(p.t<0.2f) target=yawDir(p.yaw)*4; if(!p.struck&&p.t>0.17f){ p.struck=true; playerStrike(1.6f+1.2f*p.charge,2.4f,0.35f); fx("dust",p.pos+yawDir(p.yaw)*1.5f,1); { emit(Event::Shake); events.back().a=0.1f+0.12f*p.charge; } } if(p.t>0.62f){ p.st=PS::Move; p.charge=0; } break;
    case PS::Drink: target=want*1.6f; if(!p.struck&&p.t>0.45f){ p.struck=true; p.hp=std::min(maxHp(),p.hp+(has("perk_bishop")?85:55)); sfx("heal"); fx("heal",p.pos+Vec3{0,0.8f,0},1); } if(p.t>0.85f) p.st=PS::Move; break;
    case PS::Throw: if(!p.struck&&p.t>0.16f){ p.struck=true; Knife k; k.pos=p.pos+Vec3{0,1.05f,0}+yawDir(p.yaw)*0.6f; Vec3 d=yawDir(p.yaw); if(tgt){ Vec3 aim=tgt->pos+Vec3{0,tgt->hop+std::min(tgt->height*0.5f,4.f),0}; d=normalize(aim-k.pos); } k.vel=d*30; knives.push_back(k); sfxAt("knife",p.pos); } if(p.t>0.4f) p.st=PS::Move; break;
    case PS::Stagger: accel=5; if(p.t>0.45f) p.st=PS::Move; break;
    case PS::Down: accel=p.grounded?6.f:0.5f; if(!p.grounded) p.t=std::min(p.t,0.5f); if(p.t>1.0f){ p.st=PS::Move; p.iframes=std::max(p.iframes,0.5f); } break;
    case PS::Lifted:{ g=0; float ty=p.liftY+std::sin(p.t*2.5f)*0.3f; p.vel.y=clampf((ty-p.pos.y)*5,-6,16); target=want*2.2f; accel=3; if(in.roll&&p.t>0.12f){ p.st=PS::Flung; p.t=0; p.vel.y=-20; p.softLand=2; p.iframes=std::max(p.iframes,0.35f); sfxAt("roll",p.pos); } else if(p.t>4){ p.st=PS::Flung; p.t=0; p.softLand=2; } p.grounded=false; break; }
    case PS::Flung: target=want*5; accel=2.5f; if(in.roll) p.softLand=std::max(p.softLand,0.55f); break;
    case PS::Dead: accel=4; break; }
  if(p.st!=PS::Roll){ float k=1-std::exp(-accel*dt); hv=hv+(target-hv)*k; }
  p.vel.x=hv.x; p.vel.z=hv.z; if(p.st!=PS::Lifted) p.vel.y=std::max(p.vel.y-g*dt,-45.f);
  if(!useStam){ p.staminaDelay-=dt; if(p.staminaDelay<=0) p.stamina+=(p.blocking?14.f:36.f)*dt; } p.stamina=clampf(p.stamina,0,100);
  Vec3 extra{};
  for(auto& a:actors){ if(a.hidden||a.act==Act::Dead||a.act==Act::Dying||a.remove) continue; float ay=a.pos.y+a.hop; if(ay>p.pos.y+PH||ay+a.height<p.pos.y) continue; if(a.boss&&(a.phase==1&&(a.act==Act::Ram||a.act==Act::Ricochet||a.act==Act::ExtremeRam||a.act==Act::SuperAttack))) continue;
    Vec3 d=p.pos-a.pos; float r=a.radius*(a.boss?0.95f:0.9f)+PR,l=lengthXZ(d); if(l<r){ Vec3 n=l>0.01f?Vec3{d.x/l,0,d.z/l}:yawDir(p.yaw+PI); extra+=n*std::min(r-l,a.boss?0.35f:0.08f); } }
  bool wasG=p.grounded; if(p.vel.y>0.01f) p.grounded=false; MoveResult mr=world.move(p.pos,p.vel,extra,dt,PR,PH,p.grounded); p.grounded=mr.grounded;
  if(clampOn){ float dx=p.pos.x-clampC.x,dz=p.pos.z-clampC.z,s=std::sin(clampYaw),k=std::cos(clampYaw),lx=clampf(dx*k-dz*s,-clampH.x+PR,clampH.x-PR),lz=clampf(dx*s+dz*k,-clampH.z+PR,clampH.z-PR); p.pos.x=clampC.x+lx*k+lz*s; p.pos.z=clampC.z-lx*s+lz*k; }
  if(mr.grounded&&!wasG){ float v=mr.landSpeed; if(v>5){ sfxAt("land",p.pos,clampf(v/14,0.3f,1)); fx("dust",p.pos,clampf(v/12,0.4f,2)); p.squash=-clampf(v*0.02f,0.05f,0.35f); }
    if(p.st==PS::Flung){ bool soft=p.softLand>0; p.st=soft||!p.hurled?PS::Move:PS::Down; p.t=0.5f; if(p.hurled){ p.hurled=false; float s=p.iframes; p.iframes=0; float dmg=(soft?8.f:46.f)*DAMAGE_TAKEN; if(soft) toast("Падение смягчено"); if(!god) p.hp-=dmg*(prog.armor?0.65f:1); damageTaken+=(int)dmg; hurtFx=soft?0.2f:0.8f; sfxAt(soft?"roll":"hit_stone",p.pos); p.iframes=std::max(s,0.8f); if(p.hp<=0){ die(); } else if(soft){ p.st=PS::Roll; p.t=0.15f; p.rollDir=lengthXZ(hv)>0.5f?flat(hv):yawDir(p.yaw); } } } }
  float sp=lengthXZ(p.vel); bool walk=p.grounded&&p.st==PS::Move&&sp>0.6f; if(walk){ float o=p.hop; p.hop+=dt*(5.5f+sp*0.75f); p.hopAmp=lerp(p.hopAmp,sp>5.5f?0.2f:0.12f,0.2f); if((int)(o/PI)!=(int)(p.hop/PI)){ sfxAt("step",p.pos,sp>5.5f?0.55f:0.35f,rnd(0.9f,1.1f)); p.squash=-0.07f; if(sp>5.5f) fx("dust",p.pos,0.25f); } } else p.hopAmp=lerp(p.hopAmp,0,0.2f); }

void Game::updateProjectiles(float dt){
  for(size_t i=0;i<knives.size();){ auto& k=knives[i]; k.t+=dt; bool rm=k.t>4; if(!k.stuck){ k.vel.y-=5*dt; Vec3 np=k.pos+k.vel*dt; bool hit=false;
      for(auto& a:actors) if(a.alive()&&a.act!=Act::Intro&&a.role!=Role::Citizen&&a.role!=Role::Merchant){ float y=np.y-a.pos.y-a.hop; if(y>-0.2f&&y<a.height&&lengthXZ(np-a.pos)<a.radius*0.75f+0.25f){ hurtActor(a,18+weaponDamage()*0.55f/(prog.weapon>0?SWORD_POWER:1.f),k.pos); hit=true; break; } }
      if(hit){ rm=true; } else { float l=length(k.vel)*dt; if(world.cast(k.pos,normalize(k.vel),l,0.06f)<l*0.95f){ k.stuck=true; k.t=1; sfxAt("block",k.pos,0.4f,1.6f); fx("sparks",k.pos,0.5f); } else k.pos=np; } }
    if(rm) knives.erase(knives.begin()+i); else i++; }
  for(size_t i=0;i<bolts.size();){ auto& b=bolts[i]; b.t+=dt; float l=length(b.vel)*dt; bool rm=b.t>4; Vec3 c=player.pos+Vec3{0,0.85f,0}-b.pos; if(std::fabs(c.y)<1.0f&&lengthXZ(c)<0.62f&&player.iframes<=0&&!dead){ hurtPlayer(b.damage,b.pos-b.vel*0.1f,4,false); rm=true; } else if(world.cast(b.pos,normalize(b.vel),l,0.08f)<l*0.95f) rm=true; if(rm){ fx("sparks",b.pos,0.8f); sfxAt("hit",b.pos,0.35f,1.5f); bolts.erase(bolts.begin()+i); } else { b.pos+=b.vel*dt; i++; } }
  for(size_t i=0;i<pickups.size();){ auto& c=pickups[i]; c.t+=dt; bool rm=false; if(!c.item){ Vec3 d=player.pos+Vec3{0,0.7f,0}-c.pos; float l=length(d);
      if(c.t>0.7f&&l<5&&!dead){ c.pos+=d*(std::min(1.f,dt*(4+10*(1-l/5)))); if(l<0.7f){ prog.coins+=c.amount; sfx("coin",0.5f,rnd(0.95f,1.1f)); rm=true; } }
      else { c.vel.y-=16*dt; c.pos+=c.vel*dt; float g=world.ground(c.pos.x,c.pos.z,c.pos.y+1.0f,0.05f); if(c.pos.y<g+0.12f&&g>NoGround){ c.pos.y=g+0.12f; c.vel=c.vel*0.4f; c.vel.y=std::fabs(c.vel.y)>1?std::fabs(c.vel.y):0; } if(c.t>14){ prog.coins+=c.amount; rm=true; } } }
    if(rm) pickups.erase(pickups.begin()+i); else i++; }
  for(size_t i=0;i<shocks.size();){ auto& s=shocks[i]; float o=s.r; s.r+=s.speed*dt; float d=lengthXZ(player.pos-s.pos); if(!s.hit&&d>=o-0.3f&&d<=s.r+0.5f&&player.pos.y-s.pos.y<0.7f&&player.grounded){ s.hit=true; if(s.damage>0) hurtPlayer(s.damage,s.pos,5,false); } if(s.r>s.maxR) shocks.erase(shocks.begin()+i); else i++; }
  for(auto& c:cracks) c.t+=dt; if(cracks.size()>24) cracks.erase(cracks.begin()); }

void Game::updateCamera(float dt,const Input& in){
  auto& c=cam; const Actor* t=actor(player.lock); const Actor* b=actor(bossId); if(cinematic&&b) t=b; bool big=t&&t->boss;
  Vec3 pivot=player.pos+Vec3{0,1.45f,0}; float dist=4.8f,fov=radians(60),shoulder=0; auto ease=[&](float r){ return 1-std::exp(-r*dt); };
  if(player.st==PS::Waking){ float k=smooth((player.t-2.f)/2.2f); pivot.y=player.pos.y+lerp(0.7f,1.45f,k); dist=lerp(3.0f,4.8f,k); }
  float pinned=0;
  if(t){ Vec3 d=t->pos-player.pos; float l=std::max(0.5f,lengthXZ(d)),want=dirYaw(d),k=clampf((l-6)/22,0,1);
    if(big){ dist=lerp(14.f,9.f,k); shoulder=lerp(2.0f,0.8f,k); Vec3 back=-yawDir(want),r{-std::cos(want),0,std::sin(want)}; float room=world.cast(pivot,back,6,0.5f); pinned=smooth((5.5f-room)/4); // no room behind: swing around to the side
      if(c.orbit<0.05f){ float a=world.cast(pivot,r,9,0.5f),b2=world.cast(pivot,-r,9,0.5f); if(std::fabs(a-b2)>1) c.side=a>b2?1.f:-1.f; } else if(world.cast(pivot,r*c.side,3,0.5f)<2.5f&&world.cast(pivot,-r*c.side,6,0.5f)>5) c.side=-c.side; }
    c.orbit+=(pinned-c.orbit)*ease(3); want+=c.side*c.orbit*1.3f; dist=lerp(dist,7.5f,c.orbit); shoulder*=1-c.orbit;
    c.yaw=wrapAngle(c.yaw+wrapAngle(want-c.yaw)*ease(l<t->radius+1.5f&&!big?3.f:6.f)); c.pitch+=((big?0.12f:0.3f)-c.pitch)*ease(5); }
  else { c.orbit=0; c.yaw=wrapAngle(c.yaw-in.lookX); c.pitch=clampf(c.pitch+in.lookY,-0.5f,1.25f); }
  if(player.st==PS::Lifted||player.st==PS::Flung) dist+=3;
  Vec3 dir{std::sin(c.yaw)*std::cos(c.pitch),-std::sin(c.pitch),std::cos(c.yaw)*std::cos(c.pitch)},right{-std::cos(c.yaw),0,std::sin(c.yaw)}; const float R=big?0.5f:0.3f;
  Vec3 piv=pivot; if(shoulder>0) piv=pivot+right*world.cast(pivot,right,shoulder,R);
  float freeD=world.cast(piv,-dir,dist,R); if(freeD<c.dist) c.dist=std::max(0.6f,freeD); else c.dist+=(freeD-c.dist)*ease(5);
  Vec3 np=piv-dir*c.dist; float look=-c.pitch,view=c.yaw;
  if(big&&clampOn){ float dx=np.x-clampC.x,dz=np.z-clampC.z,s=std::sin(clampYaw),k=std::cos(clampYaw),mx=clampH.x-1.1f,mz=clampH.z-1.1f,lx=clampf(dx*k-dz*s,-mx,mx),lz=clampf(dx*s+dz*k,-mz,mz); np.x=clampC.x+lx*k+lz*s; np.z=clampC.z-lx*s+lz*k; }
  if(big){ // back against a wall: climb it instead of staring at the pawn's head; then frame the feet and the crown together
    float lift=2.6f*clampf(1-lengthXZ(np-piv)/6,0,1); np.y+=world.cast(np,{0,1,0},lift,0.3f); float yp=dirYaw(player.pos-np),yb=dirYaw(t->pos-np); view=c.yaw+wrapAngle(yp+wrapAngle(yb-yp)*0.5f-c.yaw)*c.orbit; auto ang=[&](Vec3 p){ Vec3 d=p-np; return std::atan2(d.y,std::max(0.8f,lengthXZ(d))); };
    float dn=ang(player.pos),up=ang(t->pos+Vec3{0,t->hop+t->height*(t->topple>0.3f?0.5f:0.97f),0}); if(up<dn){ float s=up; up=dn; dn=s; } dn=std::max(dn,-1.1f); fov=clampf(up-dn+radians(22),radians(60),radians(84)); look=up-dn+radians(20)<fov+0.05f?(up+dn)*0.5f-radians(5):dn+fov*0.5f-radians(12); }
  c.fov+=(fov-c.fov)*ease(5); c.look=big||c.framed>0?lerp(c.look,look,ease(9)):look; c.framed=big?0.6f:std::max(0.f,c.framed-dt);
  c.move=wrapAngle(view); c.pos=np; c.target=np+Vec3{std::sin(view)*std::cos(c.look),std::sin(c.look),std::cos(view)*std::cos(c.look)}*10.f;
  const Actor* who=actor(talkId); bool talk=(dialogOpen||shopOpen)&&who&&length(who->pos-player.pos)<5; talkK=clampf(talkK+(talk?dt:-dt)*2.5f,0,1); if(!talk&&talkK<=0) talkId=-1;
  if(talkK>0&&who){ // conversation: over the shoulder from the side, both figures above the dialogue panel
    Vec3 d=flat(who->pos-player.pos),r{-d.z,0,d.x}; Vec3 base=player.pos+Vec3{0,1.5f,0}; auto shot=[&](float s){ Vec3 o=normalize(r*(s*2.3f)-d*1.7f+Vec3{0,0.35f,0}); return base+o*std::max(0.8f,world.cast(base,o,3.0f,0.3f)); }; Vec3 a=shot(1),b2=shot(-1); Vec3 q=length(a-base)>=length(b2-base)-0.2f?a:b2; Vec3 at=(player.pos*0.4f+who->pos*0.6f)+Vec3{0,0.25f,0}; float k=smooth(talkK); c.pos=lerp(c.pos,q,k); c.target=lerp(c.target,c.pos+normalize(at-q)*10.f,k); } }
}
