#include "app.h"
#include "platform.h"
#include <glad/gl.h>
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#include <chrono>
#include <cstdio>
#include <ctime>
namespace app {
using namespace cs;
std::string timeText(float s){ int m=(int)(s/60); char b[64]; std::snprintf(b,sizeof b,"%d ч %02d мин",m/60,m%60); return b; }
std::string dateText(long long t){ if(!t) return ""; std::time_t tt=(std::time_t)t; std::tm* l=std::localtime(&tt); if(!l) return ""; char b[64]; std::strftime(b,sizeof b,"%d.%m.%Y %H:%M",l); return b; }
static void onKey(GLFWwindow* w,int k,int,int a,int){ static_cast<App*>(glfwGetWindowUserPointer(w))->key(k,a); }
static void onMouse(GLFWwindow* w,int b,int a,int){ static_cast<App*>(glfwGetWindowUserPointer(w))->mouseButton(b,a); }
static void onScroll(GLFWwindow* w,double,double y){ static_cast<App*>(glfwGetWindowUserPointer(w))->scroll(y); }
void App::key(int k,int a){ if(k<0||k>=400) return; if(a==GLFW_PRESS){ pressed[k]=down[k]=true; lastPadUsed=false; } else if(a==GLFW_RELEASE) down[k]=false; else if(k==GLFW_KEY_LEFT||k==GLFW_KEY_RIGHT||k==GLFW_KEY_UP||k==GLFW_KEY_DOWN) pressed[k]=true; }
void App::mouseButton(int b,int a){ if(b<0||b>=7) return; if(touchMode){ if(b==0) mDown[7]=a==GLFW_PRESS; return; } if(a==GLFW_PRESS){ mPressed[b]=mDown[b]=true; lastPadUsed=false; } else mDown[b]=false; }
void App::scroll(double y){ scrollY+=(float)y; }

bool App::initWindow(){
#ifndef __ANDROID__
  glfwSetErrorCallback([](int c,const char* m){ std::fprintf(stderr,"[window] %d %s\n",c,m); });
#endif
  if(!glfwInit()) return false;
#ifdef CE_GLES
  glfwWindowHint(GLFW_CLIENT_API,GLFW_OPENGL_ES_API); glfwWindowHint(GLFW_CONTEXT_CREATION_API,GLFW_EGL_CONTEXT_API); glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,3); glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,0);
#else
  glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,3); glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,3); glfwWindowHint(GLFW_OPENGL_PROFILE,GLFW_OPENGL_CORE_PROFILE); glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT,1);
#endif
  glfwWindowHint(GLFW_AUTO_ICONIFY,0);
  GLFWmonitor* mon=glfwGetPrimaryMonitor(); const GLFWvidmode* vm=mon?glfwGetVideoMode(mon):nullptr; bool shotMode=!opt.shot.empty();
  if(touchMode) cfg.mobileDefaults(); bool had=!shotMode&&cfg.load(dataDir()/"settings.cfg"); if(!had&&vm&&!shotMode){ cfg.resW=vm->width; cfg.resH=vm->height; } if(opt.windowed||shotMode) cfg.fullscreen=false; if(opt.windowed&&!had){ cfg.resW=1280; cfg.resH=720; } if(opt.w){ cfg.resW=opt.w; cfg.resH=opt.h; }
  if(shotMode) glfwWindowHint(GLFW_DECORATED,0);
  win=glfwCreateWindow(cfg.resW,cfg.resH,"Chess Souls",cfg.fullscreen?mon:nullptr,nullptr); if(!win&&cfg.fullscreen){ cfg.fullscreen=false; win=glfwCreateWindow(1280,720,"Chess Souls",nullptr,nullptr); } if(!win) return false;
  glfwSetWindowUserPointer(win,this); glfwSetKeyCallback(win,onKey); glfwSetMouseButtonCallback(win,onMouse); glfwSetScrollCallback(win,onScroll); glfwMakeContextCurrent(win); if(!gladLoadGL(glfwGetProcAddress)) return false; glfwSwapInterval(cfg.vsync&&!shotMode?1:0); glfwGetFramebufferSize(win,&fbW,&fbH); glfwGetWindowSize(win,&winW,&winH); return true; }
void App::applyVideo(){ GLFWmonitor* mon=glfwGetPrimaryMonitor(); if(cfg.fullscreen&&mon) glfwSetWindowMonitor(win,mon,0,0,cfg.resW,cfg.resH,GLFW_DONT_CARE); else { const GLFWvidmode* vm=mon?glfwGetVideoMode(mon):nullptr; int x=60,y=60; if(vm){ x=std::max(0,(vm->width-cfg.resW)/2); y=std::max(30,(vm->height-cfg.resH)/2); } glfwSetWindowMonitor(win,nullptr,x,y,cfg.resW,cfg.resH,0); } glfwSwapInterval(cfg.vsync?1:0); videoDirty=false; }
int App::run(const Options& o){
  opt=o; if(opt.touch) touchMode=true; if(touchMode) world::setLowPoly(true); initPaths(); if(!initWindow()){ std::fprintf(stderr,"cannot create an OpenGL 3.3 window\n"); return 1; }
  std::string assets=findDir("assets","../assets"),shaders=findDir("shaders","../engine/shaders"); if(!ui.init(assets,shaders)) std::fprintf(stderr,"ui init failed\n");
  if(opt.shot.empty()){ glViewport(0,0,fbW,fbH); glClearColor(0.012f,0.012f,0.016f,1); glClear(GL_COLOR_BUFFER_BIT); ui.begin(fbW,fbH); ui.reliefText(Font::Title,"CHESS SOULS",ui.width()/2,470,105,{0.93f,0.80f,0.55f,1},Align::Center); ui.end(); glfwSwapBuffers(win); glfwPollEvents(); }
  if(!renderer.init(assets,shaders,fbW,fbH)){ std::fprintf(stderr,"renderer init failed\n"); return 1; } renderer.setSettings(cfg.gfx());
  audio.init(assets,opt.noAudio||!opt.shot.empty()); audio.setVolumes(cfg.master,cfg.music,cfg.sfx,cfg.voice); view=std::make_unique<View>(renderer); view->preload(); readSlots();
  onActive=[this](bool on){ if(!on){ if(!game.wantsLevel()&&!game.won) saveNow(); cfg.save(dataDir()/"settings.cfg"); if(screen==Screen::Play&&!game.wantsLevel()&&!game.frozen()&&!game.dead&&!game.cinematic&&!game.won) open(Screen::Pause); touch.fingers.clear(); mDown[0]=false; } audio.suspend(!on); };
  int rc=0; if(!opt.shot.empty()) rc=shot(); else { toMenu(); loop(); cfg.save(dataDir()/"settings.cfg"); } onActive=nullptr; if(isBuilding) building.wait(); return rc; }
void shutdownWindow(){ glfwTerminate(); }
void App::loop(){ using C=std::chrono::steady_clock; auto last=C::now(); int n=0; while(!quit){ glfwPollEvents(); if(glfwWindowShouldClose(win)){ if(!game.wantsLevel()&&!game.won) saveNow(); break; } auto now=C::now(); float d=std::chrono::duration<float>(now-last).count(); last=now; autoQuality(d); frame(std::min(d,0.1f)); if(opt.noAudio&&opt.windowed&&opt.frames!=60&&++n>=opt.frames) break; } }

void App::autoQuality(float d){ // mobile: lower the 3D resolution until the game is smooth
  if(!touchMode||!cfg.autoScale||screen!=Screen::Play||game.wantsLevel()||d>0.3f){ slowT=0; return; } slowT=clampf(slowT+(d>1/33.f?d:-2*d),0,3); if(slowT>=2.5f&&cfg.scale>0.46f){ cfg.scale=std::max(0.45f,cfg.scale-0.08f); renderer.setSettings(cfg.gfx()); slowT=0; } }
void App::pollInput(float d){
  glfwGetFramebufferSize(win,&fbW,&fbH); glfwGetWindowSize(win,&winW,&winH); if(fbW<1||fbH<1) fbW=fbH=1; if(renderer.width()!=fbW||renderer.height()!=fbH) renderer.resize(fbW,fbH);
  bool want=cursorWanted(); if(want!=cursorShown){ glfwSetInputMode(win,GLFW_CURSOR,want?GLFW_CURSOR_NORMAL:GLFW_CURSOR_DISABLED); if(!want&&glfwRawMouseMotionSupported()) glfwSetInputMode(win,GLFW_RAW_MOUSE_MOTION,1); cursorShown=want; firstMouse=true; }
  if(touchMode){
#ifndef __ANDROID__
    glfwGetCursorPos(win,&mx,&my); static bool was=false; bool dn=mDown[7]; TouchEvent e{TouchEvent::Move,0,(float)(mx/std::max(1,winW)),(float)(my/std::max(1,winH))}; if(dn!=was) e.type=dn?TouchEvent::Down:TouchEvent::Up; if(dn||was) pushTouch(e); was=dn;
#endif
    pollTouch(d); }
  else {
  glfwGetCursorPos(win,&mx,&my); if(firstMouse){ lmx=mx; lmy=my; firstMouse=false; } dmx=mx-lmx; dmy=my-lmy; lmx=mx; lmy=my; mouseMoved=std::fabs(dmx)+std::fabs(dmy)>0.5; if(mouseMoved) lastPadUsed=false; vmx=(float)(mx/std::max(1,winW)*1080.0*fbW/fbH); vmy=(float)(my/std::max(1,winH)*1080.0); }
  prevPad=pad; pad=Pad{}; GLFWgamepadstate gs; for(int j=0;j<=GLFW_JOYSTICK_LAST;j++) if(glfwJoystickIsGamepad(j)&&glfwGetGamepadState(j,&gs)){ auto dz=[](float v){ float a=std::fabs(v); return a<0.18f?0.f:(v>0?1.f:-1.f)*(a-0.18f)/0.82f; }; pad.on=true; pad.lx=dz(gs.axes[0]); pad.ly=dz(gs.axes[1]); pad.rx=dz(gs.axes[2]); pad.ry=dz(gs.axes[3]); pad.lt=(gs.axes[4]+1)/2; pad.rt=(gs.axes[5]+1)/2; for(int i=0;i<15;i++){ pad.b[i]=gs.buttons[i]; if(pad.b[i]) lastPadUsed=true; } if(std::fabs(pad.lx)+std::fabs(pad.ly)+std::fabs(pad.rx)>0.3f) lastPadUsed=true; break; }
  auto pp=[&](int b){ return pad.b[b]&&!prevPad.b[b]; }; auto k=[&](int c){ return pressed[c]; }; bool su=pad.ly<-0.5f&&prevPad.ly>=-0.5f,sd=pad.ly>0.5f&&prevPad.ly<=0.5f,sl=pad.lx<-0.5f&&prevPad.lx>=-0.5f,sr=pad.lx>0.5f&&prevPad.lx<=0.5f;
  nUp=k(GLFW_KEY_UP)||k(GLFW_KEY_W)||pp(GLFW_GAMEPAD_BUTTON_DPAD_UP)||su; nDown=k(GLFW_KEY_DOWN)||k(GLFW_KEY_S)||pp(GLFW_GAMEPAD_BUTTON_DPAD_DOWN)||sd; nLeft=k(GLFW_KEY_LEFT)||k(GLFW_KEY_A)||pp(GLFW_GAMEPAD_BUTTON_DPAD_LEFT)||sl; nRight=k(GLFW_KEY_RIGHT)||k(GLFW_KEY_D)||pp(GLFW_GAMEPAD_BUTTON_DPAD_RIGHT)||sr; nOk=k(GLFW_KEY_ENTER)||k(GLFW_KEY_KP_ENTER)||k(GLFW_KEY_E)||k(GLFW_KEY_SPACE)||pp(GLFW_GAMEPAD_BUTTON_A); nBack=k(GLFW_KEY_ESCAPE)||pp(GLFW_GAMEPAD_BUTTON_B)||(screen==Screen::Inventory&&k(GLFW_KEY_TAB)); mClick=mPressed[0];
  if(screen==Screen::Play&&!game.wantsLevel()){
    bool fz=game.frozen(); if((k(GLFW_KEY_ESCAPE)&&!fz)||pp(GLFW_GAMEPAD_BUTTON_START)){ open(Screen::Pause); nBack=nOk=mClick=false; } else if((k(GLFW_KEY_TAB)||k(GLFW_KEY_I)||pp(GLFW_GAMEPAD_BUTTON_BACK))&&!fz&&!game.dead){ open(Screen::Inventory); nBack=nOk=mClick=false; }
    float s=cfg.sens*0.0024f,iv=cfg.invertY?-1.f:1.f; auto D=[&](int c){ return down[c]?1.f:0.f; };
    if(fz){ int ch=in.choice; bool u=in.up,dn=in.down,c=in.confirm,x=in.cancel; in=Input{}; in.choice=ch; in.up=u||nUp; in.down=dn||nDown; in.confirm=c||nOk; in.cancel=x||nBack; }
    else { in.up=in.down=in.confirm=in.cancel=false; in.choice=-1; in.mx=D(GLFW_KEY_D)-D(GLFW_KEY_A)+pad.lx; in.my=D(GLFW_KEY_W)-D(GLFW_KEY_S)-pad.ly; in.lookX+=(float)dmx*s+pad.rx*2.9f*d*cfg.sens; in.lookY+=((float)dmy*s+pad.ry*2.1f*d*cfg.sens)*iv; in.sprint=down[GLFW_KEY_LEFT_SHIFT]||pad.b[GLFW_GAMEPAD_BUTTON_LEFT_THUMB]||pad.b[GLFW_GAMEPAD_BUTTON_B]; in.block=down[GLFW_KEY_F]||down[GLFW_KEY_C]||pad.b[GLFW_GAMEPAD_BUTTON_LEFT_BUMPER]; in.heavyHeld=mDown[1]||pad.rt>0.4f;
      in.roll|=k(GLFW_KEY_SPACE)||pp(GLFW_GAMEPAD_BUTTON_A); in.light|=mPressed[0]||pp(GLFW_GAMEPAD_BUTTON_RIGHT_BUMPER); in.heavy|=mPressed[1]||(pad.rt>0.4f&&prevPad.rt<=0.4f); in.potion|=k(GLFW_KEY_R)||pp(GLFW_GAMEPAD_BUTTON_X); in.knife|=k(GLFW_KEY_G)||(pad.lt>0.4f&&prevPad.lt<=0.4f); in.interact|=k(GLFW_KEY_E)||pp(GLFW_GAMEPAD_BUTTON_Y); in.lock|=k(GLFW_KEY_Q)||mPressed[2]||pp(GLFW_GAMEPAD_BUTTON_RIGHT_THUMB); in.skip|=k(GLFW_KEY_ENTER);
      flick=std::max(0.f,flick-d); if(game.player.lock>=0){ if(scrollY!=0) in.switchTarget=scrollY>0?-1:1; else if(std::fabs(pad.rx)>0.7f&&flick<=0){ in.switchTarget=pad.rx>0?1:-1; flick=0.4f; } } if(touchMode) applyTouch(); }
  } else in=Input{};
  std::fill(std::begin(pressed),std::end(pressed),false); std::fill(std::begin(mPressed),std::end(mPressed),false); scrollY=0; }
bool App::cursorWanted() const { return touchMode||screen!=Screen::Play||game.frozen()||game.wantsLevel(); }
void App::open(Screen s){ screen=s; sel=0; lastSel=-1; menuAnim=0; confirm=-1; hoverA.clear(); if(s==Screen::Saves) readSlots(); }
std::string App::slotPath(int i) const { return utf8(dataDir()/"saves"/("slot"+std::to_string(i+1)+".sav")); }
void App::readSlots(){ for(int i=0;i<3;i++){ slots[i]={}; slots[i].used=loadProgress(slots[i].p,slotPath(i)); } }
void App::saveNow(){ if(!opt.shot.empty()||game.menuMode||game.prog.level=="menu") return; Progress p=game.prog; p.date=(long long)std::time(nullptr); if(saveProgress(p,slotPath(slot))) saveIcon=2.2f; else toasts.push_back({"Не удалось записать сохранение",0}); }
void App::toMenu(){ game.menuScene(); open(Screen::Main); toasts.clear(); audio.stopVoice(); }
void App::startSlot(int i,bool fresh){ slot=i; if(fresh) game.newGame(); else game.continueGame(slots[i].p); open(Screen::Play); toasts.clear(); if(fresh) saveNow(); }
void App::loading(){ // the level is built on a worker thread and uploaded here
  if(!isBuilding){ std::string id=game.wantedLevel(); building=std::async(std::launch::async,[id]{ return world::build(id); }); isBuilding=true; loadT=0; return; }
  loadT+=dt; if(building.wait_for(std::chrono::seconds(0))!=std::future_status::ready||loadT<0.4f) return; world::Level l=building.get(); isBuilding=false; if(l.id!=game.wantedLevel()) return;
  view->loadLevel(l); for(auto& p:l.geometry.parts) p.mesh=MeshData{}; for(auto& d:l.dynamics) d.model=ModelData{}; game.provideLevel(std::move(l)); acc=0; firstMouse=true; events(); }
void App::events(){ for(auto& e:game.drainEvents()){ switch(e.type){ case Event::Sfx: audio.sfx(e.id,e.a,e.b); break; case Event::SfxAt: audio.sfxAt(e.id,e.pos,e.a,e.b,e.dir.x); break; case Event::Voice:{ float l=audio.voice(e.id); if(l>0&&game.sub.text==voiceText(e.id)) game.sub.len=l+0.5f; break; } case Event::StopVoice: audio.stopVoice(); break; case Event::Music: audio.music(e.id); break; case Event::Toast: toasts.push_back({touchText(e.id),0}); if(toasts.size()>5) toasts.erase(toasts.begin()); break; case Event::Save: saveNow(); break; default: view->event(e); } } }
void App::simulate(float d){ acc+=d; int n=0; bool f0=game.frozen(); while(acc>=DT&&n++<6){ game.update(DT,in); acc-=DT; in.lookX=in.lookY=0; in.roll=in.light=in.heavy=in.potion=in.knife=in.interact=in.lock=in.skip=in.up=in.down=in.confirm=in.cancel=false; in.switchTarget=0; in.choice=-1; if(game.wantsLevel()||game.frozen()!=f0) break; } if(n>=6) acc=0; alpha=clampf(acc/DT,0,1); events(); }
void App::frame(float d){
  dt=d; time+=d; menuAnim+=d; saveIcon=std::max(0.f,saveIcon-d); for(size_t i=0;i<toasts.size();){ toasts[i].t+=d; if(toasts[i].t>3.6f) toasts.erase(toasts.begin()+i); else i++; }
  pollInput(d); if(game.wantsLevel()) loading(); else if(screen==Screen::Play||screen==Screen::Ending||game.menuMode){ simulate(d); if(!game.wantsLevel()) view->update(game,d); }
  if(game.victory()&&screen==Screen::Play){ open(Screen::Ending); endT=0; }
  if(!game.wantsLevel()&&!game.menuMode) audio.setListener(game.player.pos*0.6f+game.cam.pos*0.4f+Vec3{0,1,0},game.cam.target-game.cam.pos); audio.update(d); drawFrame(alpha); glfwSwapBuffers(win); }
void App::drawFrame(float al){
  bool load=game.wantsLevel(); if(!load){ float blur=screen==Screen::Play||screen==Screen::Main?0.f:screen==Screen::Ending?clampf(endT,0,1)*0.8f:game.menuMode?0.45f:0.85f; view->draw(game,al,time,cfg.shake,blur*(screen==Screen::Ending?1.f:std::min(1.f,menuAnim*5))); }
  glBindFramebuffer(GL_FRAMEBUFFER,0); glViewport(0,0,fbW,fbH); if(load){ glClearColor(0.012f,0.012f,0.016f,1); glClear(GL_COLOR_BUFFER_BIT); }
  ui.begin(fbW,fbH); float W=ui.width();
  if(load){ ui.reliefText(Font::Title,levelTitle(game.wantedLevel()),W/2,455,80,{0.93f,0.80f,0.55f,1},Align::Center); ui.text(Font::Body,"Загрузка"+std::string(1+(int)(time*2.5f)%3,'.'),W/2-60,575,30,{0.6f,0.57f,0.5f,1}); }
  else { if(screen==Screen::Play) hud(); if(game.fade>0&&screen!=Screen::Ending) ui.rect(0,0,W,1080,{0,0,0,game.fade}); if(screen==Screen::Play&&game.player.st==PS::Waking&&game.sub.len>0) ui.textWrapped(Font::Body,game.sub.text,W/2-600,860,1200,36,{0.93f,0.9f,0.82f,1},Align::Center); menus(); }
  ui.end(); }
void App::debugState(){ // --state for screenshots
  auto step=[&](int n,const Input& i=Input{}){ for(int k=0;k<n&&!game.wantsLevel();k++){ game.update(DT,i); events(); view->update(game,DT); } };
  auto load=[&]{ while(game.wantsLevel()){ loading(); if(isBuilding) building.wait(); } }; const std::string& s=opt.state; dt=1; menuAnim=5;
  if(s=="menu"||s=="saves"||s=="settings"||s.empty()){ toMenu(); load(); step(120); if(s=="saves"){ open(Screen::Saves); if(!slots[0].used){ slots[0].used=true; slots[0].p.level="bishop_city"; slots[0].p.playTime=4210; slots[0].p.coins=315; slots[0].p.date=1766700000; } } if(s=="settings") open(Screen::Settings); menuAnim=5; return; }
  if(s=="switch"){ // stress: replace every level by the next one while rendering
    auto show=[&](const char* n){ for(int i=0;i<3;i++){ step(2); drawFrame(1); glfwSwapBuffers(win); } std::printf("shown %s, gl 0x%x\n",n,glGetError()); std::fflush(stdout); }; toMenu(); load(); show("menu");
    for(const char* l:{"tower","bishop_city","knight_queen","king_city","tower"}){ Progress q; q.flags={"woke","intro_said"}; q.level=l; game.continueGame(q); screen=Screen::Play; drawFrame(1); glfwSwapBuffers(win); load(); show(l); } return; }
  Progress p; p.flags={"woke","intro_said"}; p.coins=315; p.potions=3; p.knives=7; p.weapon=1; bool corpse=s.rfind("corpse:",0)==0; std::string bk=s.rfind("boss:",0)==0?s.substr(5):corpse?s.substr(7):""; if(bk=="bishop"||s=="dialog") p.level="bishop_city"; if(bk=="knight"||bk=="queen"||s=="shop") p.level="knight_queen"; if(bk=="king"||s=="victory") p.level="king_city"; if(!opt.level.empty()) p.level=opt.level;
  if(s!="scene") p.flags.insert("scene_"+p.level); p.flags.insert({"met_zeit_king","been_tower","been_bishop_city"}); if(s=="victory") p.flags.insert({"end_draw","held_both","wb_forgiven","letter_done","gambit_free"}),p.vars["freed"]=6,p.vars["pages"]=10; if(p.level=="clock") p.vars["gear"]=3;
  if(p.level!="tower"){ p.weapon=2; p.trophies=1; } if(p.level=="king_city"||p.level=="clock"||p.level=="colosseum"||p.level=="mines"||bk=="queen"){ p.weapon=3; p.armor=true; p.trophies=3; } if(bk=="queen"||s=="shop") p.flags.insert("boss_knight"); if(s=="waking") p=Progress{};
  game.continueGame(p); screen=Screen::Play; load();
  if(!opt.marker.empty()) if(auto* m=game.level.find(opt.marker)){ game.player.pos=game.player.prev=m->pos; game.player.yaw=game.player.prevYaw=game.cam.yaw=m->yaw; }
  auto talkTo=[&](const char* id){ if(auto* m=game.level.find(id)){ game.player.pos=game.player.prev=m->pos+yawDir(m->yaw)*2.2f; game.player.yaw=game.cam.yaw=m->yaw+PI; } step(80); Input i; i.interact=true; step(1,i); };
  if(s=="dialog"){ talkTo("merchant_rook"); step(40); Input i; i.confirm=true; step(1,i); step(150); } else if(s.rfind("talk:",0)==0){ talkTo(s.substr(5).c_str()); step(170); } else if(s=="shop"){ talkTo("merchant_bishop"); step(30); }
  else if(!bk.empty()){ game.god=true; game.debugStartBoss(bk); if(corpse) step(400); if(corpse){ game.debugKillBoss(); step(opt.frames); } else for(int k=0;k<opt.frames;k++){ Input i; if(game.dialogOpen) i.choice=0; if(game.cinematic&&k>100) i.skip=true; step(1,i); } }
  else if(s=="attack"){ step(60); for(int k=0;k<opt.frames;k++){ Input i; i.light=true; i.lock=k==0; step(1,i); } } else if(s=="victory"){ step(60); game.won=true; open(Screen::Ending); endT=8; } else if(s=="dead"){ step(60); game.debugKill(); step(130); }
  else if(s=="pause"){ step(opt.frames); open(Screen::Pause); menuAnim=5; } else if(s=="inventory"){ step(opt.frames); open(Screen::Inventory); menuAnim=5; } else step(opt.frames); }
int App::shot(){ debugState(); if(opt.yaw<1e8f) game.cam.yaw=opt.yaw; if(opt.pitch<1e8f) game.cam.pitch=opt.pitch; if(opt.yaw<1e8f||opt.pitch<1e8f) for(int i=0;i<30;i++) game.update(DT,Input{}); time=opt.frames*DT+3; dt=0.2f; for(int i=0;i<3;i++){ drawFrame(1); glFinish(); } bool ok=renderer.screenshot(opt.shot); std::printf("%s %dx%d draws %d %s\n",ok?"saved":"FAILED",fbW,fbH,renderer.drawCalls(),opt.shot.c_str()); for(GLenum e;(e=glGetError());) std::printf("GL error 0x%x\n",e); return ok?0:1; }
}
