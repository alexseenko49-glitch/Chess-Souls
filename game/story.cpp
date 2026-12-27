// Story machinery: named characters, things to touch, goals and the flow of the adventure. Texts of dialogues live in quests.cpp.
#include "game.h"
#include "nav.h"
#include <memory>
namespace cs {
static bool st(const std::string& s,const char* p){ return s.rfind(p,0)==0; }
static std::vector<std::string> split(const std::string& s){ std::vector<std::string> r; std::string c; for(char x:s) if(x=='_'){ r.push_back(c); c.clear(); } else c+=x; r.push_back(c); return r; }
struct Npc { const char *key,*name; Piece piece; bool white; float h; Vec3 tint,glow; };
static const Npc npcs[]={
{"zeitnot","Цейтнот",Piece::Pawn,false,1.35f,{5.5f,3.0f,1.4f},{}},{"asya","Ася",Piece::Pawn,false,1.45f,{6.0f,2.2f,2.4f},{}},{"sage","Мудрец Эндшпиль",Piece::Bishop,false,2.0f,{2.0f,3.0f,5.5f},{}},
{"smith","Кузнец Тура",Piece::Rook,false,2.1f,{5.0f,2.4f,1.0f},{}},{"hunter","Охотник Шах",Piece::Knight,false,2.1f,{2.0f,4.2f,1.6f},{}},{"shade","Тень Белой Королевы",Piece::Queen,true,2.4f,{0.5f,0.75f,1.15f},{0.05f,0.12f,0.24f}},
{"gambit","Гамбит",Piece::Knight,true,2.2f,{1,1,1},{}},{"temp","Темп",Piece::Pawn,false,1.6f,{4.5f,2.6f,2.0f},{}},{"tura","Ладья-торговка",Piece::Rook,false,2.0f,{1,1,1},{}},{"archivist","Архивариус",Piece::Bishop,false,2.2f,{4.4f,3.6f,1.5f},{}},
{"general","Генерал Вилка",Piece::Knight,false,2.4f,{4.6f,1.3f,1.2f},{}},{"baker","Пекарь Отложка",Piece::Pawn,false,1.7f,{5.0f,4.2f,3.0f},{}},{"whitebishop","Белый Слон",Piece::Bishop,true,2.1f,{1,1,1},{}},{"herald","Распорядитель",Piece::Bishop,false,2.2f,{5.0f,3.6f,0.9f},{}}};
bool Game::npcHere(const std::string& k) const { const std::string& l=prog.level;
  if(k=="zeitnot"){ if(has("zeit_dead")) return false; if(l=="clock") return has("met_zeit_king"); return true; }
  if(k=="gambit") return has("gambit_free"); if(k=="tura") return has("boss_bishop"); if(k=="whitebishop") return has("clock_on")&&!has("wb_gone"); return true; }

bool Game::spawnStory(const world::Marker& m){
  auto t=split(m.id); const std::string& k=t[0]; const std::string rest=m.id.substr(k.size()+(t.size()>1?1:0));
  auto add=[&](int state,Vec3 half){ Thing g; g.kind=k; g.key=rest; g.pos=m.pos; g.yaw=m.yaw; g.state=state; if(half.x>0){ Collider c; c.center=m.pos+Vec3{0,half.y,0}; c.half=half; c.yaw=m.yaw; g.group=world.addGroup({c}); } things.push_back(g); };
  std::string f="got_"+prog.level+"_"+m.id;
  if(k=="foe"){ if(t[2][0]=='G'&&has("clear_"+prog.level+"_"+t[2])) return true; spawnFoe(m,t[1],t[2]); return true; }
  if(k=="elite"){ if(t[1]=="shadow") return true; if(!has("elite_"+t[1])) spawnElite(t[1],m); else openGate("gate_"+t[1],true,true); return true; }
  if(k=="who"){ if(!npcHere(t[1])) return true; for(auto& n:npcs) if(t[1]==n.key){ Actor& a=spawn(m.id,Role::Merchant,n.piece,n.h,m); a.white=n.white; a.name=n.name; a.tint=n.tint; a.glow=n.glow; } return true; }
  if(k=="chest"){ add(has(f),{0.55f,0.4f,0.4f}); return true; }
  if(k=="note"){ add(has("read_"+t[1]),{0.4f,0.6f,0.35f}); return true; }
  if(k=="page"||k=="item"){ if(!has(f)) add(0,{}); return true; }
  if(k=="lever"){ add(has("lever_"+rest),{0.3f,0.6f,0.3f}); return true; }
  if(k=="beacon"){ add(has("beacons_done"),{0.5f,0.6f,0.5f}); return true; }
  if(k=="cage"){ if(rest=="gambit"?!has("gambit_free"):!has("cage_"+rest)) add(0,{1.1f,1.2f,1.1f}); return true; }
  if(k=="cell"){ add(0,{}); return true; }
  if(k=="queen"){ static const char* sol[4]={"1_0","3_1","0_2","2_3"}; bool q=false; if(has("queens_done")) for(auto s:sol) q|=rest==s; add(q,{}); return true; }
  if(k=="clockwork"){ add(has("clock_on"),{1.6f,1.6f,0.5f}); return true; }
  if(k=="from"||k=="wave") return true;
  return false; }
Thing* Game::thing(const std::string& k,const std::string& key){ for(auto& t:things) if(t.kind==k&&t.key==key) return &t; return nullptr; }

// --- the knight's board: 5x5, pits are closed cells
static const char* board[5]={"..#..","#...#","..#..","#...#","..#.."};    // [row][col]
bool Game::boardOpen(int c,int r){ return c>=0&&r>=0&&c<5&&r<5&&board[r][c]=='.'; }
int Game::boardMoves(int c,int r) const { int p=var("board"); int x=p%5,y=p/5; int dx=std::abs(c-x),dy=std::abs(r-y); return dx*dy==2?1:0; }

void Game::loot(const std::string& what,Vec3 at){ auto num=[&](size_t n){ return std::atoi(what.c_str()+n); }; sfx("pickup"); fx("glow",at+Vec3{0,0.8f,0},2,1);
  if(st(what,"coins")){ int c=num(5); dropCoins(at,c); toast("Сундук: "+std::to_string(c)+" ChessCoin"); }
  else if(st(what,"knives")){ prog.knives=std::min(99,prog.knives+num(6)); toast("Сундук: метательные ножи, "+std::to_string(num(6))+" шт."); }
  else if(what=="potion"){ if(prog.potions<prog.maxPotions){ prog.potions=std::min(prog.maxPotions,prog.potions+2); toast("Сундук: зелья"); } else { dropCoins(at,40); toast("Сундук: зелий и так полно, зато есть монеты"); } }
  else if(what=="flask"){ prog.maxPotions++; prog.potions++; toast("Сундук: дополнительный флакон для зелий"); }
  else if(st(what,"perk")) perk("perk_"+what.substr(4)); }
void Game::perk(const std::string& p){ if(has(p)){ prog.coins+=150; toast("+150 ChessCoin"); return; } prog.flags.insert(p); const char* n=p=="perk_knight"?"Талисман Коня: перекат тратит вдвое меньше сил":p=="perk_rook"?"Талисман Ладьи: блок держит почти любой удар":p=="perk_bishop"?"Талисман Слона: зелья лечат намного сильнее":"Талисман Ферзя: враги роняют больше монет"; showBanner(std::string(n).substr(0,std::string(n).find(':'))); toast(n); sfx("checkpoint"); save(); }

const char* noteTitle(const std::string&); const char* noteText(const std::string&); const char* pageText(int);
bool Game::useThing(const Target& t){
  const std::string& id=t.id; auto fw=[&](const std::string& s){ prog.flags.insert(s); }; std::string got="got_"+prog.level+"_"+id; player.yaw=dirYaw(t.pos-player.pos);
  if(t.kind==6){ sfx("door"); if(st(id,"goto_bishop_city")) go("bishop_city","from_catacombs"); else if(id=="goto_catacombs"){ if(!has("cata_known")){ sayText("","Колодец завален досками. Внизу темно и тихо."); return true; } go("catacombs"); }
    else if(id=="goto_king_city") go("king_city",prog.level=="clock"?"from_clock":"from_colosseum"); else if(id=="goto_colosseum") go("colosseum"); else if(id=="goto_clock"){ if(!has("votes_done")) sayText("","Дверь Часовой башни заперта. На ней три замка: Конь, Слон и Пешка."); else go("clock"); } return true; }
  auto us=id.find('_'); std::string k=id.substr(0,us),key=us==std::string::npos?"":id.substr(us+1); Thing* g=thing(k,key); if(!g) return false;
  if(k=="chest"){ g->state=1; fw(got); loot(key.substr(0,key.find('_')),g->pos+yawDir(g->yaw)*0.8f); save(); }
  else if(k=="note"){ g->state=1; fw("read_"+key); sfx("ui_click"); scene({{noteTitle(key),noteText(key)}},{"Закрыть"}); }
  else if(k=="page"){ g->state=1; fw(got); prog.vars["pages"]++; sfx("pickup"); fx("glow",g->pos+Vec3{0,1,0},2); int n=std::atoi(key.c_str()); static std::string txt; txt=pageText(n); scene({{"Страница великой партии",txt.c_str()}},{"Сохранить страницу ("+std::to_string(var("pages"))+" из 10)"},[this](int){ save(); }); }
  else if(k=="item"){ g->state=1; fw(got); sfx("pickup"); fx("glow",g->pos+Vec3{0,1,0},2); std::string what=key.substr(0,key.find('_')); int n=++prog.vars[what]; toast(what=="ore"?"Лунная руда: "+std::to_string(n)+" из 3":what=="gear"?"Шестерня часов: "+std::to_string(n)+" из 3":"Запретная книга: "+std::to_string(n)+" из 3"); save(); }
  else if(k=="lever"&&has("levers_done")){ toast("Решётки уже подняты"); }
  else if(k=="lever"){ g->state^=1; if(g->state) fw("lever_"+key); else prog.flags.erase("lever_"+key); g->t=0; sfxAt("gate",g->pos,0.6f,1.6f); auto on=[&](const char* l){ return has(std::string("lever_")+l)?1:0; }; int A=on("A"),B=on("B"),C=on("C"),D=on("D"); int s[4]={A^D,A^B,B^C^D,C}; for(int i=0;i<4;i++) openGate("lg_"+std::to_string(i+1),s[i]); int n=0; for(int x:s) n+=x; if(n==4&&!has("levers_done")){ fw("levers_done"); toast("Все четыре решётки подняты"); } else toast("Поднято решёток: "+std::to_string(n)+" из 4"); save(); }
  else if(k=="beacon"){ static const char* order[4]={"pawn","knight","bishop","rook"}; int n=var("beacons"); g->state=1; sfxAt("summon",g->pos,0.6f,1.5f); fx("sparks",g->pos+Vec3{0,1.2f,0},2); if(key==order[n]){ prog.vars["beacons"]=++n; if(n==4){ fw("beacons_done"); fw("gate_beacons"); openGate("gate_beacons",true); showBanner("Путь через лес открыт"); save(); } else toast("Огонь горит ровно: "+std::to_string(n)+" из 4"); }
    else { prog.vars["beacons"]=0; toast("Ветер задул огни. Порядок неверный"); for(auto& x:things) if(x.kind=="beacon") x.state=0; Vec3 c=player.pos; later.push_back([this,c]{ for(int i=0;i<2;i++){ world::Marker m; m.id="foe_pawn_amb_"+std::to_string(i); Vec3 q=c; float a=player.yaw+PI+(i?0.6f:-0.6f); world.walk(q,c.x+std::sin(a)*6,c.z+std::cos(a)*6,0.6f,1.6f); m.pos=q; m.yaw=a+PI; spawnFoe(m,"pawn","amb"); actors.back().act=Act::Chase; fx("summon",q,2); } }); } }
  else if(k=="cage"){ if(key=="gambit"){ if(!has("clear_forest_Gcamp")){ sayText("Гамбит","Сначала разберись с разбойниками! Они за спиной!"); return true; } g->state=1; world.setEnabled(g->group,false); fw("gambit_free"); sfxAt("gate",g->pos); prog.vars["zeal"]++; world::Marker m; m.id="who_gambit"; m.pos=g->pos; m.yaw=g->yaw; later.push_back([this,m]{ spawnStory(m); for(auto& a:actors) if(a.key=="who_gambit"){ talkStory(a); break; } }); }
    else { for(auto& a:actors) if(a.alive()&&!a.kind.empty()&&length(a.pos-g->pos)<16&&a.act!=Act::Sleep){ toast("Рядом враги"); return true; } g->state=1; world.setEnabled(g->group,false); fw("cage_"+key); int n=++prog.vars["freed"]; sfxAt("gate",g->pos); static const char* th[]={"Свет... Я и забыла, какой он.","Беги, белая! Нет, это мы бежим. Спасибо!","Сто ходов я тесал камень для чужой короны.","Скажи пекарю: Отложка больше не один!","Мы ещё сыграем. За себя.","Ты правда пришла из старой башни? Значит, сказки не врут."}; sayText("Пленник",th[(n-1)%6]); toast("Освобождено пленников: "+std::to_string(n)+" из 6"); save(); } }
  else if(k=="cell"){ int c=key[0]-'0',r=key[2]-'0'; prog.vars["board"]=r*5+c; sfx("ui_click"); fx("glow",g->pos,1.5f); int n=++prog.vars["board_n"]; if(c==4&&r==4){ fw("board_done"); openGate("gate_board",true); showBanner("Ход принят"); toast("Решётка в северном зале поднялась"); if(n<=4){ prog.coins+=60; toast("Кратчайший путь! +60 ChessCoin"); } save(); } }
  else if(k=="queen"){ g->state^=1; g->t=0; sfxAt("step_stone",g->pos,0.8f,g->state?1.2f:0.8f); fx("dust",g->pos,0.6f); std::vector<std::pair<int,int>> q; for(auto& x:things) if(x.kind=="queen"&&x.state) q.push_back({x.key[0]-'0',x.key[2]-'0'}); int bad=0; for(size_t i=0;i<q.size();i++) for(size_t j=i+1;j<q.size();j++){ int dx=std::abs(q[i].first-q[j].first),dy=std::abs(q[i].second-q[j].second); if(!dx||!dy||dx==dy) bad++; }
    if(q.size()==4&&!bad){ fw("queens_done"); openGate("gate_queens",true); showBanner("Четыре ферзя, ни одной войны"); prog.coins+=120; toast("+120 ChessCoin. Проход наверх открыт"); save(); } else if(bad) toast("Ферзи бьют друг друга: "+std::to_string(bad)); else toast("Ферзей на доске: "+std::to_string(q.size())+" из 4"); }
  else if(k=="clockwork"){ if(has("clock_on")) return true; int n=var("gear"); if(n<3){ sayText("","Механизм замер. Не хватает шестерён: "+std::to_string(3-n)+"."); return true; } if(!has("elite_shadow")){ if(!has("shadow_called")){ fw("shadow_called"); } scene({{"","Ты вставляешь шестерни. Стрелки вздрагивают, и твоя тень на камне вдруг поднимается сама."},{"Тень","Я каждая клетка, на которую ты побоялась ступить. Ты хочешь идти дальше? Тогда пройди через меня."}},{"Обнажить меч"},[this](int){ later.push_back([this]{ if(auto* m=level.find("elite_shadow")){ for(auto& a:actors) if(a.group=="shadow") return; world::Marker q=*m; Actor& a=spawnElite("shadow",q); a.act=Act::Chase; a.home=a.pos; eliteId=a.id; setMusic("boss_final"); fx("summon",a.pos,4,2); showBanner(a.name); } }); }); return true; }
    clockChoice(); }
  return true; }

void Game::eliteDown(Actor& a){ std::string k=a.group; eliteId=-1; flag("elite_"+k); prog.trophies=std::min(5,prog.trophies); int c=a.count; dropCoins(a.pos,c); levelMusic(); showBanner(a.name.substr(0,a.name.find(','))+(a.piece==Piece::Rook&&k!="overseer"?" повержен":k=="shadow"?" повержена":" повержен")); player.hp=std::min(maxHp(),player.hp+maxHp()*0.5f); openGate("gate_"+k,true);
  if(k=="gravedigger"){ prog.flags.insert("seal"); toast("Получена печать башни Bishko"); sayText("Гробовщик","Я хоронил фигуры сто лет... Хоронить себя не обучен."); }
  if(k=="madknight") toast("Охотник Шах заплатит за эту весть"); if(k=="fork") sayText("Лесной Слон","Развилка... А ты пошла прямо. Так тоже можно?");
  if(k=="overseer"){ sayText("Надзиратель","Без цепи... они же разбегутся..."); } if(k=="champion"){ prog.flags.insert("vote_knights"); } if(k=="shadow"){ sayText("Тень","Наконец-то... ты смотришь вперёд."); if(prog.sharp<5){ prog.sharp++; toast("Тень вошла в клинок: урон +8%"); } }
  save(); }

void Game::storyArrive(){ const std::string& l=prog.level; prog.flags.insert("been_"+l); bool cp=prog.checkpoint.rfind("shrine",0)==0; if(!cp) goalScene(); }

void Game::travelMenu(){ static const char* L[]={"tower","bishop_city","catacombs","forest","knight_queen","mines","king_city","clock","colosseum"}; std::vector<std::string> o,ids; for(auto l:L) if(prog.level!=l&&has(std::string("been_")+l)){ o.push_back(levelTitle(l)); ids.push_back(l); } o.push_back("Остаться"); openDialog("Путь часов","Стрелки святилища помнят все клетки, где ты была. Куда перенестись?",o,[this,ids](int c){ if(c<(int)ids.size()) go(ids[c],"shrine_0"); }); }

void Game::page(std::shared_ptr<std::vector<Line>> l,size_t i,std::vector<std::string> o,std::function<void(int)> on){ auto& x=(*l)[i]; bool last=i+1>=l->size(); openDialog(x.who,x.text,last?(o.empty()?std::vector<std::string>{"Дальше"}:o):std::vector<std::string>{"Дальше"},last?on:[this,l,i,o,on](int){ page(l,i+1,o,on); }); }
void Game::scene(std::vector<Line> l,std::vector<std::string> o,std::function<void(int)> on){ if(l.empty()) return; page(std::make_shared<std::vector<Line>>(std::move(l)),0,std::move(o),on?on:[](int){}); }

// --- colosseum: five waves, then the champion
void Game::nextWave(){ static const std::vector<std::vector<const char*>> W={{"pawn","pawn","pawn","pawn"},{"pawn","pawn","pawn","bishop","bishop"},{"knight","knight","knight","bishop"},{"rook","rook","bishop","bishop"},{"knight","pawn","rook","bishop","pawn","knight"}};
  waveNo++; waveT=0; if(waveNo>=(int)W.size()){ if(auto* m=level.find("wave_0")){ world::Marker q=*m; Actor& a=spawnElite("champion",q); a.act=Act::Chase; eliteId=a.id; setMusic("boss"); showBanner(a.name); sfxAt("roar_knight",a.pos); } return; }
  showBanner("Волна "+std::to_string(waveNo+1)+" из 5"); setMusic("boss"); int i=0; for(auto t:W[waveNo]){ if(auto* m=level.find("wave_"+std::to_string((i*3+waveNo)%8))){ world::Marker q=*m; q.id="wave"; spawnFoe(q,t,"wave"); Actor& a=actors.back(); a.kind=t; a.act=Act::Chase; a.home={0,0,0}; a.alerted=true; fx("summon",a.pos,2); } i++; } }

void Game::storyFlow(float dt){
  if(dead) return; for(auto& t:things) t.t+=dt;
  if(waveT>0){ waveT-=dt; if(waveT<=0){ player.hp=std::min(maxHp(),player.hp+maxHp()*0.35f); nextWave(); } }
  if(prog.level=="colosseum"&&waveNo>=0&&!has("elite_champion")) { int i=gate("gate_ring"); if(i>=0&&dyn[i].openTarget>0) openGate("gate_ring",false); } else if(prog.level=="colosseum"){ int i=gate("gate_ring"); if(i>=0&&dyn[i].openTarget<1) openGate("gate_ring",true); }
  if(prog.level=="king_city"&&has("clock_on")&&has("guards_king_city")){ int i=gate("castle_gate"); if(i>=0&&dyn[i].openTarget<1&&!has("boss_king")) openGate("castle_gate",true); }
  if(!has("votes_done")&&has("vote_knights")&&has("vote_bishops")&&has("vote_pawns")){ flag("votes_done"); showBanner("Три замка сняты"); toast("Часовая башня открыта"); }
  if(prog.level=="mines"){ static int tick=0; if(++tick%30==0&&!has("levers_set")){ prog.flags.insert("levers_set"); } }
  if(actT<1.2f){ actT+=dt; } }

// --- goals: the first unfinished step of the main story
Game::Goal Game::goal() const { auto H=[&](const char* f){ return has(f); }; auto inL=[&](const char* l){ return prog.level==l; };
  if(!H("boss_rook")){ if(prog.weapon==0) return {"Обыщи ящики и найди оружие","tower","broken_sword"}; if(!H("seen_exit")) return {"Выберись из заброшенной башни","tower","tower_exit"}; if(!H("guards_tower")) return {H("met_zeit")?"Уничтожь двух чёрных ладей у ворот замка":"Перейди мост к замку","tower",H("met_zeit")?"guard_0":"who_zeitnot"}; return {"Уничтожь Чёрную Ладью в замке","tower","arena_rook"}; }
  if(!H("been_bishop_city")) return {"Пройди через ворота в Bishop City","tower","exit_bishop_city"};
  if(!H("boss_bishop")){ if(!H("met_zeit_city")) return {"Поговори с Цейтнотом у ворот","bishop_city","who_zeitnot"}; if(!H("quest_yes")&&!H("quest_no")) return {"Найди на рынке ладью с ножами","bishop_city","merchant_rook"}; if(!H("cata_known")) return {"Узнай у Мудреца, как войти в башню Bishko","bishop_city","who_sage"};
    if(!H("seal")){ if(!inL("catacombs")) return {"Спустись в катакомбы через старый колодец","bishop_city","goto_catacombs"}; if(!H("met_shade")) return {"Найди голос в западном склепе","catacombs","who_shade"}; if(!H("board_done")) return {"Пройди доску коня в восточном зале","catacombs","note_board"}; if(!H("clear_catacombs_Gbones")) return {"Очисти Костницу","catacombs","shrine_1"}; return {"Забери печать у Гробовщика","catacombs","elite_gravedigger"}; }
    if(inL("catacombs")) return {"Вернись в Bishop City","catacombs","goto_bishop_city_2"}; return {"Поднимись в башню Bishko и устрани слона","bishop_city","arena_bishop"}; }
  if(!H("been_forest")) return {H("quest_yes")&&!H("quest_paid")?"Поговори со спасённой ладьёй, затем иди к лесным воротам":"Выйди через ворота в Лес Вилок","bishop_city",H("quest_yes")&&!H("quest_paid")?"rook_drop":"exit_knight_queen"};
  if(!H("been_knight_queen")){ if(!H("met_zeit_forest")) return {"Поговори с Цейтнотом на опушке","forest","who_zeitnot"}; if(!H("beacons_done")) return {"Зажги четыре огня в верном порядке","forest","note_beacons"}; if(!H("elite_fork")) return {"Прогони Лесного Слона","forest","elite_fork"}; return {"Дойди до Башни Коня","forest","exit_tower"}; }
  if(!H("boss_knight")) return {"Одолей Чёрного Коня","knight_queen","arena_knight"}; if(!H("wb_talk1")) return {"Поговори с Белым Слоном на мосту","knight_queen","merchant_bishop"}; if(!H("boss_queen")) return {"Одолей Чёрного Ферзя","knight_queen","arena_queen"};
  if(!H("been_mines")) return {"Спустись по мосту к Каменоломням","knight_queen","exit_king_city"};
  if(!H("been_king_city")){ if(!H("met_zeit_mines")) return {"Поговори с Цейтнотом у входа","mines","who_zeitnot"}; if(!H("levers_done")) return {"Подними четыре решётки рычагами","mines","note_levers"}; if(!H("elite_overseer")) return {"Разбей Надзирателя","mines","elite_overseer"}; return {"Выйди к столице","mines","exit_king"}; }
  if(!H("boss_king")){ if(!H("met_council")) return {"Найди Подполье: Ладья-торговка ждёт на рынке","king_city","who_tura"}; 
    if(!H("votes_done")){ if(!H("vote_pawns")) return {"Заручись голосом пешек: поговори с Пекарем","king_city","who_baker"}; if(!H("vote_bishops")) return {var("book")<3?"Собери 3 запретные книги для Архивариуса":"Отнеси книги Архивариусу","king_city",var("book")<3?"item_book":"who_archivist"}; if(inL("colosseum")) return {"Победи в Колизее","colosseum","who_herald"}; return {H("general_ask")?"Победи в Колизее ради голоса коней":"Поговори с Генералом Вилкой",H("general_ask")?"king_city":"king_city",H("general_ask")?"goto_colosseum":"who_general"}; }
    if(!H("clock_on")){ if(!inL("clock")) return {"Запусти часы столицы в Часовой башне","king_city","goto_clock"}; if(var("gear")>=2&&!H("queens_done")) return {"Расставь четырёх ферзей, чтобы открыть проход наверх","clock","note_queens"}; if(var("gear")<3) return {"Найди шестерни: "+std::to_string(var("gear"))+" из 3","clock","item_gear"}; return {H("elite_shadow")?"Запусти часы":"Поднимись к механизму на крыше","clock","clockwork"}; }
    if(inL("clock")) return {"Вернись в столицу","clock","goto_king_city"}; if(!H("wb_talk2")) return {"Белый Слон ждёт у замка","king_city","who_whitebishop"}; if(!H("guards_king_city")) return {"Уничтожь стражу у замка Короля","king_city","guard_0"}; return {"Закончи партию. Чёрный Король ждёт","king_city","arena_king"}; }
  return {"Партия окончена","",""}; }
std::string Game::objective() const { Goal g=goal(); if(g.level.empty()||g.level==prog.level) return g.text; return g.text+" ("+levelTitle(g.level)+")"; }
const world::Marker* Game::waypoint() const { Goal g=goal(); std::string m=g.marker; if(g.level!=prog.level){ // the door that leads there
    const std::string& l=prog.level; m=l=="tower"?"exit_bishop_city":l=="bishop_city"?(has("boss_bishop")?"exit_knight_queen":"goto_catacombs"):l=="forest"?"exit_tower":l=="knight_queen"?"exit_king_city":l=="mines"?"exit_king":l=="catacombs"?"goto_bishop_city":(l=="clock"||l=="colosseum")?"goto_king_city":"goto_clock"; if(g.level.empty()) return nullptr; }
  if(m=="item_book"||m=="item_gear"){ const world::Marker* best=nullptr; float bd=1e9f; for(auto& t:things) if(t.kind=="item"&&t.state==0) if(auto* q=level.find("item_"+t.key)){ float d=length(q->pos-player.pos); if(m=="item_gear") return q; if(d<bd){ bd=d; best=q; } } return best; }
  if(m=="guard_0") for(auto& a:actors) if(a.role==Role::Guard&&a.kind.empty()&&a.alive()) return level.find(a.key); return level.find(m); }
}
