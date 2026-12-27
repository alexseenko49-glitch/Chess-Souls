#pragma once
// Pure simulation of Chess Souls: no GL, no window, no audio. Everything visible/audible is derived from public state and the event queue.
#include "collision.h"
#include <array>
#include <deque>
#include <functional>
#include <map>
#include <set>
#include <memory>
#include <string>
namespace cs {
using models::Piece;
constexpr float DT=1.f/60.f;

constexpr float DAMAGE_TAKEN=0.5f,STAMINA_USE=0.5f,SWORD_POWER=1.5f;   // the pawn's balance knobs
struct Input {                                   // edges are consumed by one fixed step
  float mx=0,my=0;                               // move: right, forward (camera relative)
  float lookX=0,lookY=0;                         // radians this step
  bool sprint=false,block=false,heavyHeld=false;
  bool roll=false,light=false,heavy=false,potion=false,knife=false,interact=false,lock=false,skip=false;
  int switchTarget=0;
  bool up=false,down=false,confirm=false,cancel=false; int choice=-1;   // dialog / shop
};
struct Event { enum Type { Sfx, SfxAt, Voice, StopVoice, Music, Fx, Shake, Toast, Banner, Save } type; std::string id; Vec3 pos; Vec3 dir; float a=1,b=1; };
// Fx ids: dust sparks shards ring glow wind blood(stone chips) impact trail summon heal

enum class Weapon { None, Broken, Stone, Steel };
struct Corpse { std::string boss; Vec3 pos; float dir=0; };          // toppled boss, base centre + fall direction
struct Progress {                                                    // everything that is saved
  std::string level="tower",checkpoint; int weapon=0; bool armor=false;
  int coins=0,potions=0,maxPotions=3,knives=0,sharp=0,vigor=0,trophies=0,deaths=0,kills=0; float playTime=0; long long date=0;
  std::set<std::string> flags; std::vector<Corpse> corpses; std::map<std::string,int> vars;
};
bool saveProgress(const Progress&,const std::string& utf8Path);
bool loadProgress(Progress&,const std::string& utf8Path);
std::string levelTitle(const std::string& id);

enum class PS { Waking, Move, Roll, Attack, Charge, Heavy, Drink, Throw, Stagger, Down, Lifted, Flung, Dead };
struct Player {
  Vec3 pos,prev,vel; float yaw=0,prevYaw=0,hp=100,stamina=100; PS st=PS::Move; float t=0; bool grounded=true;
  float iframes=0,staminaDelay=0,charge=0,flash=0,hpTrail=100,softLand=0,comboWindow=0,hop=0,hopAmp=0,squash=0; int combo=0; bool queued=false,struck=false,blocking=false,hurled=false;
  float liftY=0; Vec3 rollDir; int lock=-1; float hitstop=0;
};
enum class Role { Citizen, Merchant, Guard, Minion, Boss };
enum class Act { Sleep, Wander, Chase, Return, WindUp, Strike, Recover, Intro, Approach, Stomp, TiltSlam, Sweep, Ram, Ricochet, DiagonalWind, SuperAttack, Jump, TripleJump, ExtremeRam, SuperJump, Summon, Whirlwind, Stunned, Dying, Dead };
const char* actName(Act);
struct Actor {
  int id=0; std::string key,name; Role role=Role::Citizen; Piece piece=Piece::Pawn; bool white=false,boss=false; float height=1.6f,radius=0.4f;
  Vec3 pos,prev,vel,home; float yaw=0,prevYaw=0,homeYaw=0,hp=1,maxHp=1,hpTrail=1; Act act=Act::Wander; int phase=0; float t=0,timer=0;
  Vec3 dir,target; int count=0,variant=0; bool struck=false,landed=false,hidden=false,alerted=false,remove=false; std::string weapon; // axe / stone_sword / ""
  float lean=0,roll=0,squash=0,hop=0,hopPhase=0,topple=0,toppleDir=0,flash=0,dissolve=0,swing=-1,damage=0,speed=0,groundY=0; int swingKind=0;
  std::string kind,group; Vec3 tint{1,1,1},glow{}; bool elite=false; float cd=2; int chain=0; float roll2=0;   // story foes
  bool alive() const { return hp>0&&!hidden&&act!=Act::Dying&&act!=Act::Dead; }
};
struct Crate { std::string key; Vec3 pos; float yaw=0; bool broken=false; int group=-1; float t=0; };
struct Pickup { std::string kind; Vec3 pos,vel; int amount=1; float t=0; bool item=false; };   // coin / broken_sword
struct Knife { Vec3 pos,vel; float t=0; bool stuck=false; };
struct Thing { std::string kind,key; Vec3 pos; float yaw=0; int state=0,group=-1; float t=0; };   // chest note page item lever beacon cage cell clockwork
struct Bolt { Vec3 pos,vel; float t=0,damage=10; };
struct Line { const char *who,*text; };
struct Shock { Vec3 pos; float r=0,maxR=10,speed=14,damage=10; bool hit=false; };
struct Crack { Vec3 pos; float radius=3,yaw=0,t=0; };
struct DynState { bool visible=true; float open=0,openTarget=0; int group=-1; Vec3 offset; };  // gates slide down by open*height
struct Dialog { std::string speaker,text; std::vector<std::string> options; int sel=0; float t=0; std::function<void(int)> on; };
struct ShopItem { std::string id,name,desc; int price=0; bool available=true; };
struct Shop { std::string title,owner; std::vector<ShopItem> items; int sel=0; bool shrine=false; };
struct Subtitle { std::string speaker,text; float t=0,len=0; };
struct AbilityStat { int used=0,hit=0,avoided=0; };
struct CamState { Vec3 pos,target,prevPos,prevTarget; float yaw=0,pitch=0.25f,dist=4.6f,fov=radians(60),look=-0.25f,framed=0,orbit=0,side=1,move=0; };

class Game {
public:
  Game();
  // --- lifecycle
  void newGame(); void continueGame(const Progress&); void menuScene();
  bool wantsLevel() const { return needLevel; }                      // set at start and on transitions; the host builds the level (maybe on a thread)
  const std::string& wantedLevel() const { return prog.level; }
  void provideLevel(world::Level&&);
  void update(float dt,const Input& in);                             // one fixed step
  std::vector<Event> drainEvents();
  // --- queries for HUD
  std::string prompt() const; std::string objective() const; std::vector<std::string> questLog() const;
  const Actor* boss() const; Actor* actor(int id); const Actor* actor(int id) const; const Actor* find(const std::string& key) const;
  float maxHp() const { return 100.f+20*prog.trophies+15*prog.vigor-(has("held_self")?20.f:0.f); }
  float weaponDamage() const; const char* weaponModel() const; std::string weaponName() const;
  bool frozen() const { return dialogOpen||shopOpen; }
  bool has(const std::string& f) const { return prog.flags.count(f)>0; }
  bool victory() const { return won; }
  int upgradePrice(const std::string& id) const;
  // --- state
  Progress prog; world::Level level; CollisionWorld world; std::vector<DynState> dyn; unsigned levelSerial=0;
  Player player; std::deque<Actor> actors; std::vector<Crate> crates; std::vector<Pickup> pickups; std::vector<Knife> knives; std::vector<Shock> shocks; std::vector<Crack> cracks;
  CamState cam; Dialog dialog; bool dialogOpen=false; Shop shop; bool shopOpen=false; Subtitle sub;
  float fade=1,fadeTarget=0,time=0,deathT=0,bannerT=0,hurtFx=0; std::string banner; bool dead=false,menuMode=false,cinematic=false,won=false,invertY=false;
  std::vector<Thing> things; std::vector<Bolt> bolts; int eliteId=-1;
  const world::Marker* waypoint() const; int questMark(const Actor&) const; std::string endingTitle() const; std::vector<std::string> epilogue() const; int var(const std::string& k) const { auto i=prog.vars.find(k); return i==prog.vars.end()?0:i->second; }
  int bossId=-1; std::map<std::string,AbilityStat> stats; int damageTaken=0;
  // --- test hooks
  void debugArm(int weapon,int trophies,bool armor); bool debugStartBoss(const std::string& marker); void debugKill(){ die(); } void debugKillBoss(){ if(Actor* a=actor(bossId)){ a->hp=0; kill(*a); } } bool god=false; int forceAbility=-1;
  bool debugForce(Act a,int phase=0);
  int boardMoves(int c,int r) const; static bool boardOpen(int c,int r);
private:
  bool needLevel=false; std::vector<Event> events; unsigned rng=12345; std::string music; bool skipReq=false; float introT=0; int nextId=1; std::string pendingLevel; float transT=-1; Vec3 clampC,clampH; float clampYaw=0; bool clampOn=false;
  float victoryT=-1; std::vector<std::function<void()>> later;
  float rnd(); float rnd(float a,float b){return a+(b-a)*rnd();}
  void emit(Event::Type,const std::string& id=""); void levelMusic(); void die(); void spawnGuard(const world::Marker&);
  void sfx(const std::string&,float v=1,float p=1); void sfxAt(const std::string&,Vec3,float v=1,float p=1,float r=30);
  void fx(const std::string&,Vec3,float amount=1,float size=1,Vec3 dir={0,1,0}); void shake(float,Vec3 at);
  void toast(const std::string&); void showBanner(const std::string&); void say(const std::string& voice); void sayText(const std::string& who,const std::string& text);
  void setMusic(const std::string&); void save(); void flag(const std::string& f,bool doSave=true);
  // level
  void spawnAll(); void spawnPlayer(); void respawn(); int gate(const std::string& id) const; void openGate(const std::string& id,bool open,bool instant=false); void showDyn(const std::string& id,bool on);
  Actor& spawn(const std::string& key,Role,Piece,float height,const world::Marker&);
  void updateFlow(float dt); void updateDyn(float dt); void triggers(); void go(const std::string& lvl,const std::string& at="entry"); std::string pendingAt="entry";
  bool inside(const world::Marker&,Vec3 p,float shrink=0) const;
  // interaction
  struct Target { int kind=0; std::string id; int actor=-1; Vec3 pos; }; Target nearest() const; void interact(); void talk(Actor&);
  void openDialog(const std::string& speaker,const std::string& text,std::vector<std::string> opts,std::function<void(int)> on);
  void openShop(const std::string& owner); void buy(int i); void updateUi(const Input&); void rest(const std::string& id);
  // story (story.cpp, quests.cpp, foes.cpp)
  bool spawnStory(const world::Marker&); void spawnFoe(const world::Marker&,const std::string& type,const std::string& group); Actor& spawnElite(const std::string& key,const world::Marker&); void respawnFoes(); void storyFlow(float dt); void storyArrive(); bool useThing(const Target&); void talkStory(Actor&); void scene(std::vector<Line> l,std::vector<std::string> opts={},std::function<void(int)> on={}); void page(std::shared_ptr<std::vector<Line>> l,size_t i,std::vector<std::string> opts,std::function<void(int)> on);
  void groupCheck(const std::string& group); void eliteDown(Actor&); void travelMenu(); void goalScene(); void clockChoice(); void riddle(int i); void nextWave(); void endings(); void perk(const std::string&); bool npcHere(const std::string&) const; void loot(const std::string& what,Vec3 at); void eliteAct(Actor&,float dt,float dist); int waveNo=-1,talkId=-1; float talkK=0; float waveT=0,actT=0; bool ended=false;
  struct Goal { std::string text,level,marker; }; Goal goal() const; Thing* thing(const std::string& kind,const std::string& key);
  // combat
  void updatePlayer(float dt,const Input&); void playerStrike(float mult,float reach,float arc); void hurtActor(Actor&,float dmg,Vec3 from); void kill(Actor&);
  enum Hurt { Missed, Blocked, Hit }; Hurt hurtPlayer(float dmg,Vec3 from,float knock,bool heavy,const char* ability=nullptr);
  void updateActor(Actor&,float dt); void updateCitizen(Actor&,float dt); void updateGuard(Actor&,float dt); void updateBoss(Actor&,float dt); void updateProjectiles(float dt); void updateCamera(float dt,const Input&);
  void startFight(Actor&,const world::Marker& arena); void bossDefeated(Actor&); void hopMove(Actor&,Vec3 to,float speed,float dt,float turn=5);
  void landShock(Vec3 p,float maxR,float dmg); void dropCoins(Vec3 p,int amount); void pickTarget(int dir);
  float chooseTopple(const Actor&); void beginAct(Actor&,Act); void endAct(Actor&,float recover,Act next=Act::Recover); bool dash(Actor&,float speed,float dt,float dmg,const char* ability,Vec3* n=nullptr); bool slide(Actor&,Vec3 d,Vec3* n=nullptr); void slam(Actor&,float radius,float dmg,const char* ability); void updateMinion(Actor&,float dt); void breakCrate(Crate&); Vec3 aimBounce(const Actor&,Vec3 dir,Vec3 n,float maxTurn); void chooseAct(Actor&); void smallMove(Actor&,Vec3 dir,float speed,float dt); std::vector<Collider> corpseColliders(Vec3 pos,float dir,Piece p,float h) const;
};
struct BossDef { const char *key,*marker,*arena,*name; Piece piece; float height,hp; const char *intro,*death,*gateIn,*gateOut; int coins; float speed,power; };
const std::vector<BossDef>& bossDefs(); const BossDef* bossDef(const std::string& marker);
float lyingAngle(Piece);   // rests on the base rim and the head
const char* voiceText(const std::string& id); const char* voiceSpeaker(const std::string& id);

// --- procedural animation (pose.cpp); alpha = blend between the previous and the current step
Mat4 playerBody(const Game&,float alpha=1); Mat4 playerWeapon(const Game&,float alpha=1);
Mat4 actorBody(const Actor&,float alpha=1); Mat4 actorWeapon(const Actor&,float alpha=1);
}
