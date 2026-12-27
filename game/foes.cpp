#include "game.h"
namespace cs {
static Vec3 flat(Vec3 v){ return normalize({v.x,0,v.z}); }
static void face(Actor& a,Vec3 d,float rate,float dt){ if(lengthXZ(d)<0.01f) return; float dy=wrapAngle(dirYaw(d)-a.yaw); a.yaw=wrapAngle(a.yaw+clampf(dy,-rate*dt,rate*dt)); }
struct EliteDef { const char *key,*name; Piece piece; float h,hp,dmg,speed; const char *weapon,*style; int coins; };
static const EliteDef elites[]={
{"gravedigger","Гробовщик, хранитель печати",Piece::Rook,4.2f,2000,34,3.6f,"axe","ram",140},
{"madknight","Бешеный Конь",Piece::Knight,3.5f,2550,34,5.0f,"stone_sword","leap",160},
{"fork","Лесной Слон Вилка",Piece::Bishop,4.0f,3200,30,3.8f,"stone_sword","bolts",180},
{"overseer","Надзиратель Цепь",Piece::Rook,4.8f,6200,46,3.8f,"axe","warden",220},
{"champion","Чемпион Колизея",Piece::Knight,3.8f,5650,46,5.4f,"stone_sword","leap",250},
{"shadow","Твоя Тень",Piece::Pawn,1.6f,5900,44,5.0f,"steel_sword","shadow",300}};
static float tier(const std::string& l){ return l=="tower"?0.6f:l=="catacombs"?1.f:l=="forest"?1.35f:l=="mines"?2.3f:l=="colosseum"?2.5f:l=="clock"?2.9f:1.f; }
void Game::spawnFoe(const world::Marker& m,const std::string& type,const std::string& group){
  Piece p=type=="rook"?Piece::Rook:type=="knight"?Piece::Knight:type=="bishop"?Piece::Bishop:Piece::Pawn; float T=tier(prog.level);
  Actor& a=spawn(m.id,Role::Guard,p,p==Piece::Rook?2.5f:p==Piece::Knight?2.2f:p==Piece::Bishop?2.2f:1.7f,m); a.act=Act::Sleep; a.kind=type; a.group=group; a.weapon=p==Piece::Rook?"axe":p==Piece::Bishop?"":"stone_sword";
  a.name=p==Piece::Rook?"Ладья-палач":p==Piece::Knight?"Конь-разбойник":p==Piece::Bishop?"Слон-чародей":"Пешка-солдат"; a.maxHp=a.hp=a.hpTrail=T*(p==Piece::Rook?260.f:p==Piece::Knight?185.f:p==Piece::Bishop?120.f:125.f);
  a.damage=(p==Piece::Rook?27.f:p==Piece::Knight?22.f:p==Piece::Bishop?17.f:17.f)*(0.75f+0.25f*T); a.speed=p==Piece::Knight?4.4f:p==Piece::Rook?3.0f:3.7f; a.cd=rnd(0.5f,2.5f); }
Actor& Game::spawnElite(const std::string& key,const world::Marker& m){ const EliteDef* d=&elites[0]; for(auto& e:elites) if(key==e.key) d=&e;
  Actor& a=spawn(m.id,Role::Guard,d->piece,d->h,m); a.act=Act::Sleep; a.elite=true; a.kind=d->style; a.group=d->key; a.name=d->name; a.maxHp=a.hp=a.hpTrail=d->hp; a.damage=d->dmg; a.speed=d->speed; a.weapon=d->weapon; a.count=d->coins; a.cd=2.5f;
  if(a.kind=="shadow"){ a.tint={0.5f,0.5f,0.7f}; a.glow={0.02f,0.02f,0.07f}; } return a; }
void Game::respawnFoes(){ for(auto& a:actors) if(!a.kind.empty()&&!a.elite&&a.group!="wave"&&a.role==Role::Guard) a.remove=true; std::vector<world::Marker> ms; for(auto& m:level.markers) if(m.id.rfind("foe_",0)==0) ms.push_back(m); for(auto& m:ms) spawnStory(m); }
void Game::groupCheck(const std::string& g){ if(g.empty()) return; for(auto& a:actors) if(a.group==g&&a.alive()) return;
  if(g=="wave"){ if(waveT<=0) waveT=2.5f; return; } if(g[0]!='G') return; std::string f="clear_"+prog.level+"_"+g; if(has(f)) return; flag(f); if(gate("gate_"+g)>=0){ openGate("gate_"+g,true); toast("Решётка поднялась"); } if(g=="Gcamp") toast("Лагерь зачищен. Клетку можно открыть"); }

// Special moves of story foes. Ordinary walking and swinging stays in updateGuard.
void Game::eliteAct(Actor& a,float dt,float dist){
  Vec3 d=player.pos-a.pos; float t=a.t; bool big=a.height>3; bool angry=a.elite&&a.hp<a.maxHp*0.5f; auto set=[&](Act x){ a.act=x; a.t=0; a.phase=0; a.struck=false; a.swing=-1; };
  auto touch=[&](float r){ return lengthXZ(d)<a.radius+0.42f+r&&std::fabs(d.y)<a.height; };
  auto bolt=[&](float off,float sp){ Vec3 from=a.pos+Vec3{0,std::min(a.height*0.62f,1.9f),0}; Vec3 aim=player.pos+Vec3{0,0.8f,0}-from; float y=dirYaw(aim)+off; Vec3 v=yawDir(y)*sp; v.y=aim.y/std::max(1.f,lengthXZ(aim))*sp; bolts.push_back({from+yawDir(y)*(a.radius+0.3f),v,0,a.damage}); };
  switch(a.act){
    case Act::Chase:
      if(a.kind=="bishop"||a.kind=="bolts"){ if(a.cd<=0&&dist>2.2f&&dist<20){ set(Act::Sweep); return; }
        if(a.kind=="bishop"){ face(a,d,6,dt); if(dist<5) smallMove(a,-flat(d),3.4f,dt); else if(dist>12) smallMove(a,flat(d),a.speed,dt); else smallMove(a,flat(Vec3{d.z,0,-d.x})*((a.id&1)?1.f:-1.f),1.6f,dt); a.t=0; a.act=Act::Approach; return; } if(dist<2.5f&&a.cd<1.2f&&rnd()<dt*1.5f){ set(Act::Jump); return; } }
      else if((a.kind=="knight"||a.kind=="leap")&&a.cd<=0&&dist>3&&dist<13){ set(Act::Jump); a.chain=a.kind=="leap"?(angry?2:1):0; return; }
      else if((a.kind=="ram"||a.kind=="warden")&&a.cd<=0&&dist>2.5f&&dist<18){ set(a.kind=="warden"&&rnd()<0.45f?Act::Stomp:Act::Ram); return; }
      else if((a.kind=="ram"||a.kind=="warden")&&dist<=2.5f&&a.cd<=0){ set(Act::Stomp); return; }
      else if(a.kind=="shadow"){ bool swing=(player.st==PS::Attack||player.st==PS::Heavy)&&!player.struck&&dist<2.6f; if(swing&&a.cd<=0&&rnd()<0.55f){ set(Act::SuperJump); a.dir=flat(Vec3{d.z,0,-d.x})*(rnd()<0.5f?1.f:-1.f)-flat(d)*0.4f; a.cd=1.1f; sfxAt("roll",a.pos); return; } if(dist>4&&dist<12&&a.cd<=-1.5f){ set(Act::Ram); return; } }
      break;
    case Act::Approach: a.act=Act::Chase; a.t=1; eliteAct(a,dt,dist); return;   // one-frame marker: the bishop has already moved
    case Act::Recover: if(a.kind=="shadow"&&t>0.32f&&a.chain<(angry?3:2)&&dist<2.8f){ a.chain++; a.act=Act::WindUp; a.t=0.25f; a.swingKind=a.chain%2; a.struck=false; } else if(a.kind=="shadow"&&t>0.6f){ a.chain=0; } break;
    case Act::Sweep:{ smallMove(a,{},0,dt); face(a,d,7,dt); int n=a.elite?(angry?5:3):1; a.lean=-0.25f*clampf(t/0.7f,0,1); if((int)(time*60)%6==0) fx("glow",a.pos+Vec3{0,a.height+0.2f,0},0.6f,0.5f); if(t>0.75f){ if(a.phase==0||(a.elite&&t>0.75f+0.45f*a.phase&&a.phase<(angry?3:2))){ a.phase++; sfxAt("wind",a.pos,0.6f,1.8f); for(int i=0;i<n;i++) bolt((i-(n-1)*0.5f)*0.24f,a.elite?15.f:12.5f); a.lean=0.2f; } if(t>(a.elite?1.9f:1.1f)){ set(Act::Recover); a.cd=a.elite?rnd(1.6f,3.f):rnd(1.8f,3.4f); } } break; }
    case Act::Jump:{ if(a.phase==0){ face(a,d,7,dt); smallMove(a,{},0,dt); a.squash=-0.28f*clampf(t/0.45f,0,1); if(t>0.5f){ a.phase=1; a.t=0; a.target=a.pos; Vec3 to=player.pos+Vec3{player.vel.x,0,player.vel.z}*0.25f; if(a.kind=="bolts") to=a.pos-flat(d)*8; Vec3 g=to-a.pos; float l=std::min(lengthXZ(g),12.f); Vec3 q=a.pos; world.walk(q,a.pos.x+flat(g).x*l,a.pos.z+flat(g).z*l,a.radius,1.5f,0.8f); a.dir=q; a.squash=0.2f; sfxAt("jump",a.pos,0.7f,1.1f); } }
      else { float air=0.55f,k=clampf(t/air,0,1); a.pos=lerp(a.target,a.dir,k); a.pos.y=lerp(a.target.y,a.dir.y,k)+(a.elite?5.f:3.f)*4*k*(1-k); a.lean=0.4f*(k-0.4f); if(k>=1){ a.pos=a.dir; a.lean=0; a.squash=-0.3f; sfxAt("slam",a.pos,big?0.9f:0.5f,big?1.f:1.4f); fx("dust",a.pos,2); shake(big?0.4f:0.15f,a.pos); if(a.kind!="bolts"){ if(touch(big?1.8f:1.0f)) hurtPlayer(a.damage*1.2f,a.pos,8,big); if(big){ landShock(a.pos,8,a.damage*0.4f); cracks.push_back({a.pos,a.radius*2.2f,rnd(0,6),0}); } } if(a.chain>0&&!dead){ a.chain--; a.phase=0; a.t=0.2f; } else { set(a.elite?Act::Stunned:Act::Recover); a.cd=a.elite?rnd(2.f,4.f):rnd(3.f,5.f); } } } break; }
    case Act::Ram:{ bool sh=a.kind=="shadow"; float w=sh?0.35f:0.85f; if(a.phase==0){ face(a,d,5,dt); smallMove(a,-yawDir(a.yaw),sh?0.f:1.2f,dt); a.lean=-0.3f*clampf(t/w,0,1); if(t>w){ a.phase=1; a.t=0; a.dir=flat(d); a.yaw=dirYaw(a.dir); a.target=a.pos; sfxAt(sh?"swing_heavy":"ram_charge",a.pos,0.8f,1.2f); } }
      else { Vec3 o=a.pos; float sp=sh?15.f:17.f; smallMove(a,a.dir,sp,dt); a.lean=0.3f; if(sh) a.swing=clampf(0.35f+t,0,0.6f); if((int)(time*60)%4==0) fx("dust",a.pos,0.8f); if(!a.struck&&touch(sh?0.9f:0.35f)){ a.struck=true; hurtPlayer(a.damage*(sh?1.f:1.35f),a.pos,sh?6.f:12.f,!sh); } bool wall=lengthXZ(a.pos-o)<sp*dt*0.35f; if(wall||t>(sh?0.45f:0.95f)){ if(wall&&!sh){ sfxAt("ram_impact",a.pos,0.8f); shake(0.4f,a.pos); fx("shards",a.pos+a.dir,2); } set(wall&&!sh?Act::Stunned:Act::Recover); a.cd=rnd(2.f,4.f)*(angry?0.7f:1.f); } } break; }
    case Act::Stomp:{ smallMove(a,{},0,dt); face(a,d,3,dt); if(a.phase==0){ a.hop=1.6f*std::sin(clampf(t/0.6f,0,1)*PI*0.55f); if(t>0.65f){ a.phase=1; a.t=0; } } else { a.hop-=22*dt; if(a.hop<=0){ a.hop=0; a.squash=-0.25f; sfxAt("slam",a.pos,0.9f); shake(0.4f,a.pos); fx("impact",a.pos,1.5f,1.5f); if(touch(1.9f)) hurtPlayer(a.damage,a.pos,9,true); landShock(a.pos,10,a.damage*0.45f); if(angry&&a.kind=="warden") later.push_back([this,p=a.pos]{ landShock(p,6,14); }); set(Act::Recover); a.cd=rnd(2.f,3.6f); } } break; }
    case Act::Stunned: smallMove(a,{},0,dt); a.roll=0.1f*std::sin(t*6); if(t>1.5f){ a.roll=0; set(Act::Recover); a.t=0.6f; } break;
    case Act::SuperJump:{ smallMove(a,flat(a.dir),8.5f,dt); a.roll=0.5f*std::sin(clampf(t/0.42f,0,1)*PI); a.squash=-0.2f; if(t>0.42f){ a.act=Act::Chase; a.t=0.3f; if(dist<2.6f){ a.act=Act::WindUp; a.t=0.2f; a.swingKind=0; a.struck=false; } } break; }
    default: break; } }
}
