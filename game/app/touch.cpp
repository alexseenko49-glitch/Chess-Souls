#include "app.h"
#include "platform.h"
#include <cmath>
#include <utility>
namespace app {
using namespace cs;
bool touchMode=false; std::string platformData; std::function<void(bool)> onActive;
static std::vector<TouchEvent> queue;
void pushTouch(const TouchEvent& e){ queue.push_back(e); }
std::vector<TouchEvent> takeTouches(){ return std::exchange(queue,{}); }
std::string touchText(std::string s){ if(!touchMode) return s; static const char* r[][2]={{"Пробел","Перекат"},{". Клавиша R",""},{". Клавиша G",""},{"Клавиша R. ",""},{"Клавиша G. ",""},{"Бросок клавишей G. ",""}}; for(auto& p:r) for(size_t i;(i=s.find(p[0]))!=std::string::npos;) s.replace(i,std::string(p[0]).size(),p[1]); return s; }
namespace {
constexpr float STICK=125; const Vec4 Ivory{0.93f,0.89f,0.80f,0.95f},Gold{0.95f,0.78f,0.42f,1};
struct Btn { TouchPad::Role role; float right,y,r; const char* image; const char* label; };   // 'right' = distance of the centre from the right edge
const Btn BTN[]={{TouchPad::Attack,215,845,112,"",""},{TouchPad::Heavy,440,935,78,"","Тяжёлый"},{TouchPad::Roll,250,610,84,"","Перекат"},{TouchPad::Block,440,745,78,"","Блок"},{TouchPad::Lock,90,665,62,"","Цель"},{TouchPad::Potion,90,505,62,"potion",""},{TouchPad::Knife,250,440,58,"knife",""},{TouchPad::Pause,82,88,50,"",""},{TouchPad::Bag,202,88,50,"",""}};
}
void App::pollTouch(float d){
  auto& T=touch; float W=1080.f*fbW/std::max(1,fbH); bool play=screen==Screen::Play&&!game.wantsLevel()&&!game.frozen(); mouseMoved=false; T.lookX=T.lookY=0;
  if(T.clearUi){ vmx=vmy=-1; T.clearUi=false; } if(play!=T.play){ T.fingers.clear(); T.play=play; mDown[0]=false; }
  if(!play) T.promptW=0; T.flick=std::max(0.f,T.flick-d);
  for(auto& e:takeTouches()){ float x=e.x*W,y=e.y*1080; lastPadUsed=false;
    if(e.type==TouchEvent::Down){ TouchPad::Finger f{e.id,TouchPad::Ui,x,y,x,y};
      if(!play){ mDown[0]=mPressed[0]=true; vmx=x; vmy=y; mouseMoved=true; }
      else { f.role=TouchPad::None; if(game.cinematic){ if(x>W-460&&y>880){ in.skip=true; f.role=TouchPad::Used; } }
        else { for(auto& b:BTN) if(std::hypot(x-(W-b.right),y-b.y)<=b.r*1.15f){ f.role=b.role; T.hit[b.role]=true; }
          if(f.role==TouchPad::None&&T.promptW>0&&std::fabs(x-W/2)<T.promptW/2+40&&y>770&&y<895){ in.interact=true; f.role=TouchPad::Used; } }
        if(f.role==TouchPad::None){ bool stick=x<W*0.42f; for(auto& g:T.fingers) if(g.role==TouchPad::Stick) stick=false; f.role=stick?TouchPad::Stick:TouchPad::Look; } }
      T.fingers.push_back(f); }
    else for(size_t i=0;i<T.fingers.size();i++){ auto& f=T.fingers[i]; if(f.id!=e.id) continue; if(f.role==TouchPad::Look){ T.lookX+=x-f.x; T.lookY+=y-f.y; T.swipe+=x-f.x; } if(f.role==TouchPad::Ui){ vmx=x; vmy=y; mouseMoved=true; } f.x=x; f.y=y;
      if(e.type==TouchEvent::Up){ if(f.role==TouchPad::Ui){ mDown[0]=false; T.clearUi=true; } if(f.role==TouchPad::Look) T.swipe=0; T.fingers.erase(T.fingers.begin()+i); } break; } } }
void App::applyTouch(){ // after keyboard and gamepad filled 'in' for free movement
  auto& T=touch; auto held=[&](TouchPad::Role r){ for(auto& f:T.fingers) if(f.role==r) return true; return false; }; auto hit=[&](TouchPad::Role r){ return std::exchange(T.hit[r],false); };
  for(auto& f:T.fingers) if(f.role==TouchPad::Stick){ float dx=(f.x-f.x0)/STICK,dy=(f.y-f.y0)/STICK,l=std::hypot(dx,dy); if(l>0.14f){ float k=std::min(1.f,l)/l; in.mx+=dx*k; in.my-=dy*k; if(l>1.35f) in.sprint=true; } if(l>1.9f){ f.x0=f.x-dx/l*1.9f*STICK; f.y0=f.y-dy/l*1.9f*STICK; } }
  float s=0.0042f*cfg.sens; in.lookX+=T.lookX*s; in.lookY+=T.lookY*s*0.8f*(cfg.invertY?-1.f:1.f);
  if(game.player.lock>=0&&std::fabs(T.swipe)>180&&T.flick<=0){ in.switchTarget=T.swipe>0?1:-1; T.flick=0.5f; T.swipe=0; }
  in.light|=hit(TouchPad::Attack); in.heavy|=hit(TouchPad::Heavy); in.heavyHeld|=held(TouchPad::Heavy); in.roll|=hit(TouchPad::Roll); in.block|=held(TouchPad::Block); in.lock|=hit(TouchPad::Lock); in.potion|=hit(TouchPad::Potion); in.knife|=hit(TouchPad::Knife);
  if(hit(TouchPad::Pause)) open(Screen::Pause); else if(hit(TouchPad::Bag)&&!game.dead) open(Screen::Inventory); }
void App::touchHud(){
  float W=ui.width(); auto& g=game.prog; auto disc=[&](float x,float y,float r,Vec4 c){ ui.rect(x-r,y-r,2*r,2*r,c,r); }; auto held=[&](TouchPad::Role r){ for(auto& f:touch.fingers) if(f.role==r) return true; return false; };
  bool stick=false; for(auto& f:touch.fingers) if(f.role==TouchPad::Stick){ stick=true; float dx=f.x-f.x0,dy=f.y-f.y0,l=std::hypot(dx,dy),k=l>STICK?STICK/l:1; bool run=l>STICK*1.35f; disc(f.x0,f.y0,STICK+6,run?Vec4{0.95f,0.72f,0.35f,0.30f}:Vec4{0.9f,0.85f,0.75f,0.20f}); disc(f.x0,f.y0,STICK,{0.03f,0.03f,0.04f,0.38f}); disc(f.x0+dx*k,f.y0+dy*k,54,{0.88f,0.82f,0.70f,0.62f}); }
  if(!stick){ disc(270,810,STICK+4,{0.9f,0.85f,0.75f,0.10f}); disc(270,810,STICK,{0.03f,0.03f,0.04f,0.22f}); disc(270,810,50,{0.88f,0.82f,0.70f,0.26f}); }
  for(auto& b:BTN){ float x=W-b.right; bool h=held(b.role),on=b.role==TouchPad::Lock?game.player.lock>=0:h; disc(x,b.y,b.r+4,on?Vec4{0.95f,0.70f,0.32f,0.75f}:Vec4{0.85f,0.78f,0.65f,0.34f}); disc(x,b.y,b.r,h?Vec4{0.24f,0.17f,0.09f,0.72f}:Vec4{0.05f,0.05f,0.06f,0.52f});
    if(b.role==TouchPad::Attack){ const char* im=g.weapon==3?"sword_steel":g.weapon==2?"sword_stone":"sword_broken"; ui.image(im,x-66,b.y-66,132,132,{1,1,1,g.weapon>0?1.f:0.35f}); }
    else if(b.role==TouchPad::Pause){ for(int s=-1;s<=1;s+=2) ui.rect(x+s*11-6,b.y-19,12,38,Ivory,3); }
    else if(b.role==TouchPad::Bag) ui.image("quest",x-29,b.y-29,58,58);
    else if(*b.image){ int n=b.role==TouchPad::Potion?g.potions:g.knives; ui.image(b.image,x-38,b.y-40,76,76,{1,1,1,n>0?1.f:0.3f}); ui.text(Font::Body,std::to_string(n),x+44,b.y+14,34,n>0?Ivory:Vec4{0.7f,0.5f,0.45f,1},Align::Center); }
    else ui.text(Font::Body,b.label,x,b.y-17,b.r>70?30.f:27.f,on?Gold:Ivory,Align::Center); } }
}
