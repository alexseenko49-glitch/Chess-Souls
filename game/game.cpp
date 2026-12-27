#include "game.h"
#include "nav.h"
namespace cs {
static bool starts(const std::string& s,const char* p){ return s.rfind(p,0)==0; }
Game::Game(){}
float Game::rnd(){ rng^=rng<<13; rng^=rng>>17; rng^=rng<<5; return (rng&0xffffff)/16777216.f; }
void Game::sfx(const std::string& n,float v,float p){ Event e{Event::Sfx,n,{},{}}; e.a=v; e.b=p; events.push_back(e); }
void Game::sfxAt(const std::string& n,Vec3 at,float v,float p,float r){ Event e{Event::SfxAt,n,at,{r,0,0}}; e.a=v; e.b=p; events.push_back(e); }
void Game::fx(const std::string& n,Vec3 at,float amount,float size,Vec3 dir){ Event e{Event::Fx,n,at,dir}; e.a=amount; e.b=size; events.push_back(e); }
void Game::shake(float a,Vec3 at){ float d=length(at-player.pos); emit(Event::Shake); events.back().pos=at; events.back().a=a*clampf(1.2f-d/60.f,0.1f,1); }
void Game::emit(Event::Type t,const std::string& id){ events.push_back({t,id,{},{}}); }
void Game::toast(const std::string& s){ emit(Event::Toast,s); }
void Game::showBanner(const std::string& s){ banner=s; bannerT=4; emit(Event::Banner,s); }
void Game::sayText(const std::string& who,const std::string& text){ size_t n=0; for(unsigned char c:text) if((c&0xC0)!=0x80) n++; sub={who,text,0,1.6f+n*0.065f}; }
void Game::say(const std::string& v){ emit(Event::Voice,v); sayText(voiceSpeaker(v),voiceText(v)); }
void Game::setMusic(const std::string& m){ if(m!=music){ music=m; emit(Event::Music,m); } }
void Game::levelMusic(){ const std::string& l=prog.level; setMusic(l=="bishop_city"||l=="king_city"||l=="colosseum"?"city":l=="forest"?"forest":l=="catacombs"||l=="mines"?"deep":"ambient_tower"); }
void Game::save(){ if(!menuMode) emit(Event::Save); }
void Game::flag(const std::string& f,bool s){ if(prog.flags.insert(f).second&&s) save(); }
std::vector<Event> Game::drainEvents(){ auto e=std::move(events); events.clear(); return e; }

void Game::newGame(){ ended=false; prog=Progress{}; menuMode=false; won=false; victoryT=-1; transT=-1; needLevel=true; fade=1; fadeTarget=1; music="?"; sub=Subtitle{}; bannerT=0; dialogOpen=shopOpen=dead=false; }
void Game::continueGame(const Progress& p){ newGame(); prog=p; bool story=false; for(auto& f:prog.flags) story|=starts(f,"been_"); if(story||prog.level=="menu") return;
  // a save from before the story campaign: count the places already passed as visited
  auto F=[&](std::initializer_list<const char*> l){ for(auto f:l) prog.flags.insert(f); }; if(has("boss_rook")) F({"met_zeit"}); if(has("boss_rook")&&prog.level!="tower") F({"been_tower","been_bishop_city"}); if(has("boss_bishop")) F({"met_zeit_city","cata_known","seal"}); if(prog.level=="knight_queen"||prog.level=="king_city") F({"been_forest","been_knight_queen","met_zeit_forest"}); if(prog.level=="king_city") F({"been_mines","been_king_city","met_zeit_mines","wb_talk1"}); }
void Game::menuScene(){ newGame(); menuMode=true; prog.level="menu"; prog.weapon=2; }
void Game::provideLevel(world::Level&& l){
  level=std::move(l); needLevel=false; levelSerial++; world.build(level.colliders); fade=1; fadeTarget=0;
  dyn.assign(level.dynamics.size(),{});
  if(menuMode){ actors.clear(); crates.clear(); pickups.clear(); knives.clear(); shocks.clear(); cracks.clear(); bossId=-1; dead=false; player=Player{};
    if(auto* m=level.find("menu_pawn")){ player.pos=player.prev=m->pos; player.yaw=player.prevYaw=m->yaw; } setMusic("menu"); return; }
  spawnAll(); spawnPlayer(); showBanner(levelTitle(prog.level)); levelMusic(); storyArrive(); }
int Game::gate(const std::string& id) const { for(size_t i=0;i<level.dynamics.size();i++) if(level.dynamics[i].id==id) return (int)i; return -1; }
void Game::openGate(const std::string& id,bool open,bool instant){ int i=gate(id); if(i<0) return; auto& d=dyn[i]; float t=open?1.f:0.f; if(d.openTarget!=t&&!instant) sfxAt("gate",level.dynamics[i].pos,1,1,60);
  d.openTarget=t; if(instant) d.open=t; d.visible=!(instant&&open); world.setEnabled(d.group,!open); }
void Game::showDyn(const std::string& id,bool on){ int i=gate(id); if(i<0) return; dyn[i].visible=on; world.setEnabled(dyn[i].group,on); }
void Game::updateDyn(float dt){ for(size_t i=0;i<dyn.size();i++){ auto& d=dyn[i]; if(d.open==d.openTarget) continue;
  d.open=d.openTarget>d.open?std::min(d.openTarget,d.open+dt*0.4f):std::max(d.openTarget,d.open-dt*1.6f);
  if(d.open>=1) d.visible=false; if((int)(time*60)%8==0) fx("dust",level.dynamics[i].pos,0.3f,1.5f); } }
bool Game::inside(const world::Marker& m,Vec3 p,float shrink) const {
  float dx=p.x-m.pos.x,dz=p.z-m.pos.z,s=std::sin(m.yaw),k=std::cos(m.yaw),lx=dx*k-dz*s,lz=dx*s+dz*k;
  return std::fabs(lx)<m.half.x-std::min(shrink,m.half.x*0.3f)&&std::fabs(lz)<m.half.z-std::min(shrink,m.half.z*0.3f)&&std::fabs(p.y+0.8f-m.pos.y)<m.half.y+1.5f; }

Actor& Game::spawn(const std::string& key,Role role,Piece p,float h,const world::Marker& m){
  actors.emplace_back(); Actor& a=actors.back(); a.id=nextId++; a.key=key; a.role=role; a.piece=p; a.height=h; a.radius=std::max(0.3f,models::pieceRadius(p)*h);
  a.pos=m.pos; if(role!=Role::Boss){ float g=world.ground(m.pos.x,m.pos.z,m.pos.y+0.6f); if(g>m.pos.y-3) a.pos.y=g; }
  a.prev=a.home=a.pos; a.groundY=a.pos.y; a.yaw=a.prevYaw=a.homeYaw=m.yaw; a.hopPhase=rnd(0,6); a.timer=rnd(0,4); return a; }
void Game::spawnGuard(const world::Marker& m){
  const std::string& lv=prog.level; int n=std::atoi(m.id.c_str()+6); Piece p=Piece::Rook; if(lv=="knight_queen"&&n%2==0) p=Piece::Pawn; if(lv=="king_city"&&n>=2) p=Piece::Knight;
  Actor& a=spawn(m.id,Role::Guard,p,p==Piece::Rook?2.4f:p==Piece::Knight?2.2f:1.7f,m); a.act=Act::Sleep; a.weapon=p==Piece::Rook?"axe":"stone_sword";
  a.name=p==Piece::Rook?"Ладья-страж":p==Piece::Knight?"Конь-страж":"Пешка-страж"; bool t=lv=="tower",q=lv=="knight_queen";
  a.hp=(t?130.f:q?230.f:380.f)*(p==Piece::Pawn?0.7f:1); a.maxHp=a.hpTrail=a.hp; a.damage=t?18.f:q?26.f:34.f; a.speed=p==Piece::Knight?4.2f:p==Piece::Pawn?3.6f:3.0f; }
void Game::spawnAll(){
  actors.clear(); crates.clear(); pickups.clear(); knives.clear(); shocks.clear(); cracks.clear(); later.clear(); things.clear(); bolts.clear(); eliteId=-1; waveNo=-1; bossId=-1; clampOn=dialogOpen=shopOpen=cinematic=false;
  world.build(level.colliders); for(size_t i=0;i<dyn.size();i++){ dyn[i]={}; dyn[i].group=world.addGroup(level.dynamics[i].colliders,true); }
  const std::string lv=prog.level;
  for(auto& m:level.markers){ auto& id=m.id;
    if(spawnStory(m)) continue;
    if(starts(id,"crate_")){ Crate c; c.key=id; c.pos=m.pos; c.yaw=m.yaw; c.broken=has("open_"+lv+"_"+id); Vec3 h=models::propHalfExtents("crate"); if(h.x<=0) h={0.5f,0.5f,0.5f};
      Collider k; k.center=m.pos+Vec3{0,h.y,0}; k.half=h; k.yaw=m.yaw; c.group=world.addGroup({k},!c.broken); c.t=10; crates.push_back(c); }
    else if(starts(id,"shrine_")){ Collider k; k.shape=Shape::Cylinder; k.half={0.55f,1.2f,0.55f}; k.center=m.pos+Vec3{0,1.2f,0}; world.addGroup({k}); }
    else if(id=="broken_sword"){ if(prog.weapon==0){ Pickup p; p.kind=id; p.pos=m.pos; p.item=true; pickups.push_back(p); } }
    else if(starts(id,"npc_")){ Piece p=starts(id,"npc_pawn")?Piece::Pawn:starts(id,"npc_knight")?Piece::Knight:Piece::Bishop; Actor& a=spawn(id,Role::Citizen,p,p==Piece::Pawn?rnd(1.45f,1.7f):rnd(1.75f,2.1f),m); a.name="Житель"; }
    else if(id=="merchant_rook"){ if(!has("rook_gone")&&!has("boss_bishop")) spawn(id,Role::Merchant,Piece::Rook,2.0f,m).name="Ладья-торговка"; }
    else if(id=="rook_drop"){ if(has("boss_bishop")){ world::Marker q=m; for(auto& c:prog.corpses) if(c.boss=="merchant_rook"){ q.pos=c.pos; q.yaw=c.dir; } spawn("merchant_rook",Role::Merchant,Piece::Rook,2.0f,q).name="Ладья-торговка"; } }
    else if(id=="merchant_bishop"){ Actor& a=spawn(id,Role::Merchant,Piece::Bishop,2.1f,m); a.white=true; a.name="Белый Слон"; }
    else if(id=="merchant_pawn") spawn(id,Role::Merchant,Piece::Pawn,1.7f,m).name="Пешка-лавочница";
    else if(starts(id,"guard_")){ if(!has("guards_"+lv)) spawnGuard(m); }
    else if(auto* b=bossDef(id); b&&id==b->marker&&!has(std::string("boss_")+b->key)){ Actor& a=spawn(id,Role::Boss,b->piece,b->height,m); a.boss=true; a.name=b->name; a.hp=a.maxHp=a.hpTrail=b->hp; a.act=Act::Sleep; a.speed=b->speed;
      a.hidden=b->piece==Piece::Rook||b->piece==Piece::Bishop||b->piece==Piece::Knight; } }
  for(auto& b:bossDefs()) if(level.find(b.marker)){ openGate(b.gateIn,b.piece!=Piece::Bishop||has("seal")||has("boss_bishop"),true); if(*b.gateOut&&has(std::string("boss_")+b.key)) openGate(b.gateOut,true,true); }
  showDyn("stairs_intact",!has("boss_rook")); showDyn("stairs_rubble",has("boss_rook"));
  if(has("guards_"+lv)&&(lv!="king_city"||has("clock_on")||has("boss_king"))) openGate("castle_gate",true,true);
  for(auto& c:prog.corpses) if(auto* d=bossDef(c.boss)) if(auto* m=level.find(d->marker)){ Actor& a=spawn(d->marker,Role::Boss,d->piece,d->height,*m); a.boss=true; a.name=d->name; a.hp=0; a.act=Act::Dead; a.pos=a.prev=c.pos; a.toppleDir=c.dir; a.topple=lyingAngle(a.piece); world.addGroup(corpseColliders(c.pos,c.dir,d->piece,d->height)); }
  if(has("board_done")) openGate("gate_board",true,true); if(has("queens_done")) openGate("gate_queens",true,true); if(has("beacons_done")) openGate("gate_beacons",true,true); if(lv=="catacombs"&&has("clear_catacombs_Gbones")) openGate("gate_Gbones",true,true);
  if(lv=="mines"){ auto o=[&](const char* l){ return has(std::string("lever_")+l)?1:0; }; int A=o("A"),B=o("B"),C=o("C"),D=o("D"),s[4]={A^D,A^B,B^C^D,C}; for(int i=0;i<4;i++) if(s[i]||has("levers_done")) openGate("lg_"+std::to_string(i+1),true,true); }
  if(lv=="colosseum") openGate("gate_ring",true,true); if(lv!="forest") prog.vars.erase("beacons"); else if(!has("beacons_done")) prog.vars["beacons"]=0;
  player.lock=-1; }
void Game::spawnPlayer(){
  const std::string& cp=prog.checkpoint; const world::Marker* m=cp.empty()?nullptr:level.find(cp); bool shrine=m&&starts(cp,"shrine"); world::Marker none;
  if(!m) m=level.find("entry"); if(!m) m=level.find("player_start"); if(!m) m=&none;
  player=Player{}; Vec3 p=m->pos; float yaw=m->yaw;
  if(shrine) for(int i=0;i<16;i++){ float a=m->yaw+(i%2?1:-1)*((i+1)/2)*PI/8; Vec3 q=m->pos+yawDir(a)*1.9f; q.y=world.ground(q.x,q.z,m->pos.y+0.8f); if(q.y>m->pos.y-0.8f&&!world.blocked(q,0.45f,1.6f,StepUp)){ p=q; yaw=a; break; } }
  float g=world.ground(p.x,p.z,p.y+0.8f); if(g>p.y-4) p.y=g; world.pushOut(p,0.42f,1.6f,StepUp);
  player.pos=player.prev=p; player.yaw=player.prevYaw=yaw; player.hp=player.hpTrail=maxHp(); cam.yaw=yaw; cam.pitch=0.25f; dead=false; deathT=0;
  if(prog.level=="tower"&&!has("woke")) player.st=PS::Waking;
  Input idle; for(int i=0;i<60;i++) updateCamera(DT,idle); cam.prevPos=cam.pos; cam.prevTarget=cam.target; }
void Game::respawn(){ spawnAll(); prog.potions=std::max(prog.potions,prog.maxPotions); spawnPlayer(); fade=1; fadeTarget=0; levelMusic(); }
void Game::go(const std::string& l,const std::string& at){ if(transT>=0) return; pendingLevel=l; pendingAt=at; transT=0; fadeTarget=1; }

void Game::update(float dt,const Input& raw){
  if(needLevel) return; time+=dt; player.prev=player.pos; player.prevYaw=player.yaw; cam.prevPos=cam.pos; cam.prevTarget=cam.target;
  for(auto& a:actors){ a.prev=a.pos; a.prevYaw=a.yaw; }
  float fs=dt*(fadeTarget>fade?1.4f:0.8f); fade=fade<fadeTarget?std::min(fadeTarget,fade+fs):std::max(fadeTarget,fade-fs);
  if(menuMode) return;
  if(transT>=0&&fade>=1){ prog.level=pendingLevel; prog.checkpoint=pendingAt; transT=-1; needLevel=true; save(); return; }
  if(!won) prog.playTime+=dt;
  if(bannerT>0) bannerT-=dt; hurtFx=std::max(0.f,hurtFx-dt*1.5f); if(sub.len>0){ sub.t+=dt; if(sub.t>sub.len) sub=Subtitle{}; }
  Input in=raw; if(dialogOpen||shopOpen){ updateUi(in); in=Input{}; }
  if(transT>=0||won) in=Input{};
  if(player.hitstop>0){ player.hitstop-=dt; updateCamera(dt,in); return; }
  updatePlayer(dt,in);
  for(size_t i=0;i<actors.size();i++) updateActor(actors[i],dt);
  updateProjectiles(dt); updateDyn(dt); updateFlow(dt); updateCamera(dt,in);
  auto l=std::move(later); later.clear(); for(auto& f:l) f();
  for(size_t i=0;i<actors.size();) if(actors[i].remove) actors.erase(actors.begin()+i); else i++; }

void Game::triggers(){
  if(dead||transT>=0) return; Vec3 p=player.pos;
  for(auto& m:level.markers){ auto& id=m.id;
    if(starts(id,"shrine_")){ if(lengthXZ(m.pos-p)<4&&std::fabs(m.pos.y-p.y)<2&&bossId<0){ std::string f="shrine_"+prog.level+"_"+id; if(!has(f)){ prog.checkpoint=id; flag(f); sfxAt("checkpoint",m.pos); fx("glow",m.pos+Vec3{0,1,0},2,1); toast("Святилище часов найдено"); } } continue; }
    if(m.half.x<=0) continue;
    if(starts(id,"arena_")){ for(auto& b:bossDefs()) if(id==b.arena&&bossId<0&&!has(std::string("boss_")+b.key)&&inside(m,p,3)) for(auto& a:actors) if(a.key==b.marker&&a.act==Act::Sleep){ startFight(a,m); break; } }
    else if(!inside(m,p)) continue;
    else if(id=="tower_exit"){ if(!has("seen_exit")){ flag("seen_exit"); if(!has("guards_tower")) say("narrator_guards"); showBanner("Мост к замку"); } }
    else if(id=="bishko_door"){ if(!has("seen_bishko")){ flag("seen_bishko"); showBanner("Башня Bishko"); if(!has("seal")) toast("Дверь держит печать. Спроси Мудреца на площади"); } }
    else if(id=="exit_bishop_city"){ if(has("boss_rook")) go("bishop_city"); }
    else if(id=="exit_knight_queen"){ if(has("boss_bishop")) go("forest"); }
    else if(id=="exit_tower"){ if(has("elite_fork")) go("knight_queen"); }
    else if(id=="exit_king"){ if(has("elite_overseer")) go("king_city"); }
    else if(id=="exit_king_city"){ if(has("boss_queen")) go("mines"); } } }
void Game::updateFlow(float dt){
  triggers(); storyFlow(dt);
  if(player.st==PS::Waking&&player.t>1.0f&&!has("intro_said")){ prog.flags.insert("intro_said"); say("narrator_intro"); }
  if(prog.level!="knight_queen"&&level.find("guard_0")&&!has("guards_"+prog.level)){ bool any=false; for(auto& a:actors) if(a.role==Role::Guard&&a.alive()&&starts(a.key,"guard_")) any=true; if(!any){ flag("guards_"+prog.level); if(prog.level=="king_city"&&!has("clock_on")) toast("Врата заперты: часы столицы стоят"); else { openGate("castle_gate",true); toast("Врата замка открыты"); } } }
  // the merchant rook gets kidnapped once the player walks away with the quest
  if(has("quest_yes")&&!has("rook_gone")) for(auto& a:actors) if(a.key=="merchant_rook"&&length(a.pos-player.pos)>22){ a.remove=true; flag("rook_gone"); }
  for(auto& c:crates) c.t+=dt;
  if(victoryT>=0&&!won){ victoryT+=dt; if(victoryT>4&&!ended){ ended=true; endings(); } if(ended&&!dialogOpen&&!fadeTarget&&(has("end_crown")||has("end_clock")||has("end_draw"))){ won=true; flag("victory"); setMusic("victory"); say("narrator_victory"); save(); } }
  if(player.pos.y<level.killY&&!dead) die();
  if(dead){ deathT+=dt; if(deathT>3.4f) fadeTarget=1; if(deathT>4.2f&&fade>=1) respawn(); } }
void Game::die(){ if(dead||victoryT>=0) return; player.hp=0; player.st=PS::Dead; player.t=0; dead=true; deathT=0; prog.deaths++; dialogOpen=shopOpen=false; sfx("death"); say("narrator_death"); setMusic(""); save(); }

Game::Target Game::nearest() const {
  Target best; if(dead||frozen()||bossId>=0||victoryT>=0||player.st==PS::Waking) return best; float bd=2.4f; Vec3 f=yawDir(player.yaw);
  auto tryT=[&](int kind,const std::string& id,int actor,Vec3 p,float r){ Vec3 d=p-player.pos; if(std::fabs(d.y)>1.8f) return; float dist=lengthXZ(d)-r; if(dist<bd&&(dist<(kind==3?1.2f:0.9f)||dot(normalize({d.x,0,d.z}),f)>-0.3f)){ bd=dist; best={kind,id,actor,p}; } };
  for(auto& p:pickups) if(p.item) tryT(1,p.kind,-1,p.pos,0.4f);
  for(auto& t:things){ if(t.state>0&&t.kind!="lever"&&t.kind!="cell"&&t.kind!="note"&&t.kind!="beacon"&&t.kind!="queen") continue; if(t.kind=="queen"){ if(!has("queens_done")&&lengthXZ(t.pos-player.pos)<1.15f&&std::fabs(t.pos.y-player.pos.y)<1.5f) return {5,"queen_"+t.key,-1,t.pos}; continue; } if(t.kind=="cell"){ if(!has("board_done")&&lengthXZ(t.pos-player.pos)<1.35f){ int c=t.key[0]-'0',r=t.key[2]-'0'; if(boardOpen(c,r)&&boardMoves(c,r)==1) return {5,"cell_"+t.key,-1,t.pos}; } continue; } if(t.kind=="beacon"&&(t.state||has("gate_beacons"))) continue; tryT(5,t.kind+"_"+t.key,-1,t.pos,t.kind=="cage"?1.35f:t.kind=="clockwork"?1.2f:0.45f); }
  for(auto& m:level.markers) if(starts(m.id,"goto_")) tryT(6,m.id,-1,m.pos,0.6f);
  for(auto& m:level.markers) if(starts(m.id,"shrine_")) tryT(2,m.id,-1,m.pos,0.3f);
  for(auto& a:actors) if(a.alive()&&(a.role==Role::Merchant||a.role==Role::Citizen)){ if(a.key=="merchant_rook"&&has("quest_no")) continue; tryT(3,a.key,a.id,a.pos,a.radius-(a.role==Role::Citizen?1.1f:0.f)); }
  for(auto& c:crates) if(!c.broken) tryT(4,c.key,-1,c.pos,0.5f);
  return best; }
std::string Game::prompt() const { switch(nearest().kind){ case 1:return "Поднять каменный меч"; case 2:return "Отдохнуть у святилища"; case 3:return "Поговорить"; case 4:return "Обыскать ящик"; case 5:{ std::string k=nearest().id; auto is=[&](const char* p){ return starts(k,p); }; if(is("chest_")) return "Открыть сундук"; if(is("note_")) return "Прочитать"; if(is("page_")) return "Взять страницу"; if(is("item_ore")) return "Взять руду"; if(is("item_gear")) return "Взять шестерню"; if(is("item_book")) return "Взять книгу"; if(is("lever_")) return "Дёрнуть рычаг"; if(is("beacon_")) return "Зажечь огонь"; if(is("cage_")) return "Открыть клетку"; if(is("cell_")) return "Сделать ход конём"; if(is("queen_")) return "Поставить или убрать ферзя"; if(is("clockwork")) return "Осмотреть механизм"; return "Осмотреть"; }
  case 6:{ std::string k=nearest().id; if(starts(k,"goto_catacombs")) return "Спуститься в старый колодец"; if(starts(k,"goto_colosseum")) return "Войти в Колизей"; if(starts(k,"goto_clock")) return "Войти в Часовую башню"; return "Выйти в город"; } default:return ""; } }
void Game::interact(){
  Target t=nearest(); if(!t.kind) return;
  if(t.kind==1){ for(size_t i=0;i<pickups.size();i++) if(pickups[i].kind==t.id){ pickups.erase(pickups.begin()+i); break; } prog.weapon=std::max(prog.weapon,1); sfx("pickup"); fx("glow",t.pos,2,1); say("narrator_sword"); showBanner("Сломанный каменный меч"); flag("sword"); }
  else if(t.kind==2){ rest(t.id); openShop("shrine"); }
  else if(t.kind==3){ if(Actor* a=actor(t.actor)) talk(*a); }
  else if(t.kind>=5) useThing(t);
  else for(auto& c:crates) if(c.key==t.id&&!c.broken){ player.yaw=dirYaw(c.pos-player.pos); player.st=PS::Attack; player.t=0; player.combo=1; player.struck=false; break; } }
static const char* barks[]={"Белая пешка? Здесь? Сделай вид, что я тебя не видел.","Говорят, Король не спит уже сотню ходов.","На башне Bishko по ночам воет ветер. Диагональный.","Ходи только вперёд, пешка. Назад нам нельзя.","Ладьи у ворот замка пали... Это ты сделала?","Цены на рынке растут. Скоро и клетку не снимешь.","Конь прыгает так, что трещит камень. Держись подальше.","Ферзь ходит куда хочет. Перекат спасёт, блок нет.","Если тебя подняло вихрем, жми перекат. Мой брат не нажал.","Кто дойдёт до последней горизонтали, тот станет кем угодно.","Часы в святилищах помнят каждый твой ход.","Я простой житель. Я никого не бил. Честно."};
void Game::talk(Actor& a){
  talkId=a.id; a.yaw=dirYaw(player.pos-a.pos); player.yaw=dirYaw(a.pos-player.pos); auto voice=[&](const char* v){ emit(Event::Voice,v); };
  if(starts(a.key,"who_")){ talkStory(a); return; }
  if(a.role==Role::Citizen){ sayText("Житель",barks[(a.id*7+a.count++*5)%12]); a.timer=3; a.phase=0; return; }
  if(a.key=="merchant_bishop"&&!has("wb_talk1")){ prog.flags.insert("met_wbishop"); emit(Event::Voice,"merchant_bishop_hello"); scene({{"Белый Слон",voiceText("merchant_bishop_hello")},{"Белая пешка","Ты белый. Как я. Почему ты торгуешь здесь, на чёрном мосту?"},{"Белый Слон","Потому что мне разрешили. Когда-нибудь я расскажу, чего это стоило. Не сегодня. Сегодня тебе нужен хороший меч, а не старая история."},{"Белая пешка","В лесу я читала письмо с подписью «Ф.»."},{"Белый Слон","...Значит, оно не сгорело. Меня зовут Фианкетто. Это я унёс тебя в башню. Дойди до столицы, и я скажу остальное. Если захочешь слушать."}},{"Покажи товар"},[this](int){ flag("wb_talk1"); openShop("merchant_bishop"); }); return; }
  if(a.key=="merchant_bishop"){ openShop(a.key); if(!has("met_wbishop")){ say("merchant_bishop_hello"); flag("met_wbishop",false); } return; }
  if(a.key=="merchant_pawn"){ openShop(a.key); sayText(a.name,"Зелья, ножи. Королю не говори."); return; }
  if(a.key!="merchant_rook"||has("quest_no")) return;
  if(has("boss_bishop")&&has("quest_yes")&&!has("quest_paid")){ voice("merchant_rook_thanks"); openDialog(a.name,voiceText("merchant_rook_thanks"),{"Уговор есть уговор."},[this](int){ prog.coins+=450; prog.flags.insert("quest_paid"); sfx("coin"); toast("+450 ChessCoin"); save(); }); return; }
  if(has("quest_yes")||has("boss_bishop")){ openShop("merchant_rook"); return; }
  auto offer=[this]{ emit(Event::Voice,"merchant_rook_offer"); flag("quest_offered",false);
    openDialog("Ладья-торговка",voiceText("merchant_rook_offer"),{"По рукам.","Нет, это не мой ход.","Сначала покажи ножи."},[this](int c){
      if(c==0){ flag("quest_yes"); prog.flags.insert("met_zeit_city"); say("merchant_rook_yes"); showBanner("Новое задание: Устранить слона на башне Bishko"); }
      else if(c==1){ flag("quest_no"); say("merchant_rook_no"); }
      else openShop("merchant_rook"); }); };
  if(!has("quest_offered")){ voice("merchant_rook_hello"); openDialog(a.name,voiceText("merchant_rook_hello"),{"Что у тебя за дело?"},[offer](int){ offer(); }); }
  else offer(); }
void Game::openDialog(const std::string& who,const std::string& text,std::vector<std::string> o,std::function<void(int)> on){ dialog={who,text,std::move(o),0,0,std::move(on)}; dialogOpen=true; sub=Subtitle{}; }
int Game::upgradePrice(const std::string& id) const { static const int s[]={60,100,150,210,280},v[]={80,140,200}; if(id=="sharp") return prog.sharp<5?s[prog.sharp]:0; if(id=="vigor") return prog.vigor<3?v[prog.vigor]:0; return 0; }
void Game::openShop(const std::string& owner){
  Shop s; s.owner=owner; s.sel=shopOpen?shop.sel:0; auto add=[&](const char* id,const char* n,const std::string& d,int p,bool av){ s.items.push_back({id,n,d,p,av}); };
  auto knifeI=[&]{ add("knives","Метательные ножи, 5 шт.","Бросок клавишей G. Сейчас: "+std::to_string(prog.knives),40,prog.knives<95); };
  auto potI=[&]{ add("potion","Зелье восстановления","Возвращает 55 здоровья. Сейчас: "+std::to_string(prog.potions)+" из "+std::to_string(prog.maxPotions),25,prog.potions<prog.maxPotions); };
  auto flask=[&]{ add("flask","Дополнительный флакон","Позволяет носить на одно зелье больше",90,!has("flask_"+owner)); };
  if(owner=="merchant_rook"){ s.title="Ножи Ладьи"; knifeI(); }
  else if(owner=="merchant_bishop"){ s.title="Лавка Белого Слона"; add("armor","Пешечный доспех","Снижает получаемый урон на 35%",250,!prog.armor); add("steel","Стальной меч","Базовый урон "+std::to_string((int)std::lround(75*SWORD_POWER))+" вместо "+std::to_string((int)std::lround((prog.weapon<=1?25:34)*SWORD_POWER)),300,prog.weapon<3); potI(); flask(); knifeI(); }
  else if(owner=="merchant_pawn"){ s.title="Лавка Пешки"; potI(); flask(); knifeI(); }
  else { s.shrine=true; s.title="Святилище часов"; if(prog.weapon>0) add("sharp","Заточить меч","Урон +8%. Ступень "+std::to_string(prog.sharp)+" из 5",upgradePrice("sharp"),prog.sharp<5); add("vigor","Закалить камень","Здоровье +15. Ступень "+std::to_string(prog.vigor)+" из 3",upgradePrice("vigor"),prog.vigor<3); int been=0; for(auto& f:prog.flags) if(starts(f,"been_")) been++; add("travel","Путь часов","Перенестись к святилищу в другом месте",0,been>1); }
  shop=s; shopOpen=true; }
void Game::rest(const std::string& id){ player.hp=player.hpTrail=maxHp(); player.stamina=100; prog.potions=std::max(prog.potions,prog.maxPotions); prog.checkpoint=id;
  if(auto* m=level.find(id)){ sfxAt("checkpoint",m->pos); fx("heal",m->pos+Vec3{0,1,0},2,1); }
  later.push_back([this]{ respawnFoes(); });
  if(prog.level=="knight_queen") later.push_back([this]{ for(auto& a:actors) if(a.role==Role::Guard) a.remove=true; for(auto& m:level.markers) if(starts(m.id,"guard_")) spawnGuard(m); });
  save(); toast("Здоровье и зелья восстановлены. Игра сохранена"); }
void Game::buy(int i){
  if(i<0||i>=(int)shop.items.size()) return; ShopItem it=shop.items[i]; if(!it.available||prog.coins<it.price){ sfx("error"); if(it.available) toast("Не хватает ChessCoin"); return; }
  if(it.id=="travel"){ shopOpen=false; travelMenu(); return; }
  prog.coins-=it.price;
  if(it.id=="knives") prog.knives+=5; else if(it.id=="potion") prog.potions++; else if(it.id=="flask"){ prog.maxPotions++; prog.potions++; prog.flags.insert("flask_"+shop.owner); }
  else if(it.id=="armor") prog.armor=true; else if(it.id=="steel"){ prog.weapon=3; showBanner("Стальной меч"); } else if(it.id=="sharp") prog.sharp++; else if(it.id=="vigor"){ prog.vigor++; player.hp=player.hpTrail=maxHp(); }
  sfx("coin"); save(); openShop(shop.owner); }
void Game::updateUi(const Input& in){
  if(shopOpen){ int n=(int)shop.items.size(); if(in.up) shop.sel=(shop.sel+n)%(n+1); if(in.down) shop.sel=(shop.sel+1)%(n+1); if(in.up||in.down) sfx("ui_hover",0.5f);
    int act=in.choice>=0?in.choice:(in.confirm?shop.sel:-1); if(in.cancel) act=n; if(act>=0&&act<=n) shop.sel=act;
    if(act==n){ shopOpen=false; sfx("ui_click"); if(shop.owner=="merchant_bishop"&&!has("bye_wbishop")){ prog.flags.insert("bye_wbishop"); say("merchant_bye"); } } else if(act>=0) buy(act); return; }
  dialog.t+=DT; int n=(int)dialog.options.size(); if(n>1&&(in.up||in.down)){ dialog.sel=(dialog.sel+(in.down?1:n-1))%n; sfx("ui_hover",0.5f); }
  int act=in.choice>=0&&in.choice<n?in.choice:((in.confirm&&dialog.t>0.35f)?dialog.sel:-1);
  if(act>=0){ dialogOpen=false; sfx("ui_click"); emit(Event::StopVoice); auto f=std::move(dialog.on); if(f) f(act); } }

const Actor* Game::boss() const { return actor(bossId); }
Actor* Game::actor(int id){ if(id>=0) for(auto& a:actors) if(a.id==id) return &a; return nullptr; }
const Actor* Game::actor(int id) const { return const_cast<Game*>(this)->actor(id); }
const Actor* Game::find(const std::string& k) const { for(auto& a:actors) if(a.key==k&&!a.remove) return &a; return nullptr; }
float Game::weaponDamage() const { static const float w[]={7,25,34,75}; return w[prog.weapon]*(prog.weapon>0?SWORD_POWER:1.f)*(1+0.08f*prog.sharp)*(1+0.06f*prog.trophies); }
const char* Game::weaponModel() const { static const char* m[]={"","broken_sword","stone_sword","steel_sword"}; return m[prog.weapon]; }
std::string Game::weaponName() const { static const char* m[]={"Без оружия","Сломанный каменный меч","Каменный меч","Стальной меч"}; return m[prog.weapon]; }
void Game::debugArm(int w,int tr,bool ar){ prog.weapon=w; prog.trophies=tr; prog.armor=ar; player.hp=player.hpTrail=maxHp(); prog.potions=prog.maxPotions; prog.flags.insert("woke"); player.st=PS::Move; }
bool Game::debugStartBoss(const std::string& mk){ auto* b=bossDef(mk); auto* m=b?level.find(b->arena):nullptr; if(!m) return false;
  for(auto& a:actors) if(a.key==b->marker&&a.act==Act::Sleep){ prog.flags.insert(std::string("intro_")+b->key); if(!inside(*m,player.pos,3)){ player.pos=player.prev=m->pos+Vec3{0,0,-m->half.z*0.5f}; player.yaw=0; } startFight(a,*m); return true; } return false; }
}
