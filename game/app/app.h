#pragma once
#include "../../engine/audio/audio.h"
#include "../../engine/ui/ui2d.h"
#include "settings.h"
#include "view.h"
#include <array>
#include <future>
#include <map>
#include <memory>
struct GLFWwindow;
namespace app {
struct Options { std::string shot,state="",level,marker; int frames=60,w=0,h=0; bool noAudio=false,windowed=false,touch=false; float yaw=1e9f,pitch=1e9f; };
enum class Screen { Main, Saves, Settings, Pause, Play, Inventory, Ending };
struct Pad { float lx=0,ly=0,rx=0,ry=0,lt=0,rt=0; bool b[15]={}; bool on=false; };
struct TouchPad { enum Role { None, Used, Ui, Stick, Look, Attack, Heavy, Roll, Block, Lock, Potion, Knife, Pause, Bag, Count }; struct Finger { int id; Role role; float x0,y0,x,y; }; std::vector<Finger> fingers; bool hit[Count]={},play=false,clearUi=false; float lookX=0,lookY=0,swipe=0,flick=0,promptW=0; };
class App {
public:
  int run(const Options&);
  void key(int k,int action); void mouseButton(int b,int action); void scroll(double y);
private:
  bool initWindow(); void applyVideo(); void loop(); int shot(); void pollInput(float dt); void frame(float dt); void simulate(float dt); void events();
  void loading(); void drawFrame(float alpha); void hud(); void menus(); void screenMain(); void screenSaves(); void screenSettings(); void screenPause(); void screenInventory(); void screenEnding(); void dialogUi(); void shopUi();
  void toMenu(); void startSlot(int i,bool fresh); void saveNow(); std::string slotPath(int i) const; void open(Screen s); bool cursorWanted() const; void debugState();
  // immediate widgets: mouse, keyboard and gamepad drive the same selection
  bool button(float x,float y,float w,float h,const std::string& label,bool enabled=true,float fs=40); void row(float x,float y,float w,const std::string& label,const std::string& value,float frac,bool& dec,bool& inc,float* drag); bool hot(float x,float y,float w,float h,bool& clicked);
  void slider(float x,float& y,float w,const char* label,float& v,float lo,float hi,float step,bool percent=true); void toggle(float x,float& y,float w,const char* label,bool& v); void cycle(float x,float& y,float w,const char* label,int& v,const std::vector<std::string>& names);
  void uiSfx(const char* n,float v=1){ audio.sfx(n,v); }
  void pollTouch(float dt); void applyTouch(); void touchHud(); void autoQuality(float dt); TouchPad touch; float slowT=0,fastT=0;
  Options opt; GLFWwindow* win=nullptr; int fbW=1280,fbH=720,winW=1280,winH=720; ce::Renderer renderer; ce::UI2D ui; ce::Audio audio; std::unique_ptr<View> view; cs::Game game; Settings cfg;
  Screen screen=Screen::Main,settingsBack=Screen::Main; bool quit=false,newGameSlots=false; int slot=0,confirm=-1,confirmKind=0; float time=0,acc=0,alpha=1,menuAnim=0,endT=0;
  std::future<world::Level> building; bool isBuilding=false; float loadT=0;
  struct Slot { bool used=false; cs::Progress p; }; std::array<Slot,3> slots; void readSlots();
  // input
  bool down[400]={},pressed[400]={},mDown[8]={},mPressed[8]={}; double mx=0,my=0,lmx=0,lmy=0,dmx=0,dmy=0; bool mouseMoved=false,firstMouse=true; Pad pad,prevPad; cs::Input in; float scrollY=0,flick=0; bool cursorShown=true,videoDirty=false,lastPadUsed=false;
  int sel=0,count=0,lastSel=-1; bool nUp=false,nDown=false,nLeft=false,nRight=false,nOk=false,nBack=false,mClick=false; float vmx=-1,vmy=-1,dt=0; std::map<int,float> hoverA;
  struct Toast { std::string text; float t=0; }; std::vector<Toast> toasts; float saveIcon=0;
};
void shutdownWindow();                            // after App is destroyed: GL objects need the context
std::string timeText(float s); std::string dateText(long long t);
}
