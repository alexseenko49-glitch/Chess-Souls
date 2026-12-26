#include "game.h"
namespace cs {
namespace {
float lerpAngle(float a,float b,float t){ return a+wrapAngle(b-a)*t; }
struct WP { float gaz,r,y,az,el,roll; };           // grip azimuth/radius/height, blade azimuth/elevation, roll about the blade
WP mix(WP a,WP b,float t){ return{lerp(a.gaz,b.gaz,t),lerp(a.r,b.r,t),lerp(a.y,b.y,t),lerp(a.az,b.az,t),lerp(a.el,b.el,t),lerp(a.roll,b.roll,t)}; }
Mat4 mat(WP w){ Vec3 g=yawDir(w.gaz)*w.r; return Mat4::translate({g.x,w.y,g.z})*Mat4::rotY(w.az)*Mat4::rotX(PI/2-w.el)*Mat4::rotY(w.roll); }
// kind 0: right-to-left cut, 1: left-to-right, 2: overhead, 3: heavy overhead, 4: thrust
WP swingPose(int kind,float p,WP rest,float s){
  WP a,b; 
  if(kind==0){ a={-1.7f,0.7f*s,0.95f*s,-2.1f,0.35f,0}; b={1.5f,0.7f*s,0.6f*s,1.9f,-0.05f,0}; }
  else if(kind==1){ a={1.6f,0.7f*s,0.8f*s,2.0f,0.1f,0}; b={-1.4f,0.7f*s,0.8f*s,-1.8f,0.15f,0}; }
  else { float k=kind==3?1.25f:1.f; a={-0.25f,0.45f*s,1.35f*s*k,-0.1f,2.35f,PI/2}; b={0,0.85f*s,0.45f*s,0,-0.35f,PI/2}; }
  if(p<0.35f) return mix(rest,a,smooth(p/0.35f)); if(p<0.58f){ float q=(p-0.35f)/0.23f; return mix(a,b,q*q*(3-2*q)); }
  if(p<0.72f) return b; return mix(b,rest,smooth((p-0.72f)/0.28f)); }
}
Mat4 playerBody(const Game& g,float al){ const Player& p=g.player; Vec3 pos=lerp(p.prev,p.pos,al); float yaw=lerpAngle(p.prevYaw,p.yaw,al);
  float fwd=0,side=0,y=0,sq=p.squash; float h=1.6f; float spin=0;
  switch(p.st){
    case PS::Waking:{ float k=smooth((p.t-2.6f)/1.6f); fwd=-(1-k)*PI/2; side=std::sin(p.t*7)*0.05f*k*(1-k)*4; y=(1-k)*0.36f; break; }
    case PS::Roll:{ float k=clampf(p.t/0.58f,0,1); spin=k*2*PI; y=0.12f*std::sin(k*PI); break; }
    case PS::Attack:{ float k=p.t; fwd=(k<0.18f?-0.18f*k/0.18f:0.28f*std::max(0.f,1-(k-0.18f)/0.35f)); side=(p.combo==1?1:-1)*0.12f*std::sin(clampf(k/0.5f,0,1)*PI); break; }
    case PS::Charge: fwd=-0.22f*clampf(p.charge*2,0,1); side=std::sin(p.t*40)*0.012f*p.charge; sq-=0.08f*clampf(p.charge,0,1); break;
    case PS::Heavy: fwd=0.45f*std::sin(clampf(p.t/0.6f,0,1)*PI); break;
    case PS::Drink: fwd=-0.3f*std::sin(clampf(p.t/0.9f,0,1)*PI); break;
    case PS::Throw: fwd=0.3f*std::sin(clampf(p.t/0.4f,0,1)*PI); break;
    case PS::Stagger: fwd=-0.35f*std::sin(clampf(p.t/0.45f,0,1)*PI); break;
    case PS::Down:{ float k=p.grounded?clampf((p.t-0.6f)/0.4f,0,1):0; fwd=-(1-smooth(k))*PI/2*clampf(p.t*5,0,1); y=0.36f*(1-smooth(k)); break; }
    case PS::Lifted: spin=std::sin(p.t*2.2f)*0.5f; side=std::sin(p.t*3.1f)*0.4f; break;
    case PS::Flung: spin=p.t*7; break;
    case PS::Dead:{ float k=clampf(p.t*1.6f,0,1); fwd=k*k*PI/2; y=0.36f*k*k; break; }
    default: { Vec3 v=p.vel; float f=v.x*std::sin(yaw)+v.z*std::cos(yaw),r=v.x*std::cos(yaw)-v.z*std::sin(yaw); fwd=f*0.028f; side=-r*0.03f; } }
  if(p.blocking) fwd-=0.1f;
  y+=std::fabs(std::sin(p.hop))*p.hopAmp;
  Mat4 m=Mat4::translate(pos+Vec3{0,y,0})*Mat4::rotY(yaw);
  if(spin!=0) m=m*Mat4::translate({0,0.62f,0})*Mat4::rotX(spin)*Mat4::translate({0,-0.62f,0});
  return m*Mat4::rotX(fwd)*Mat4::rotZ(side)*Mat4::scale(Vec3{h*(1-sq*0.5f),h*(1+sq),h*(1-sq*0.5f)}); }
Mat4 playerWeapon(const Game& g,float al){ const Player& p=g.player; Vec3 pos=lerp(p.prev,p.pos,al); float yaw=lerpAngle(p.prevYaw,p.yaw,al);
  WP rest{-1.25f,0.68f,0.62f+0.04f*std::sin(g.time*2.1f),-0.35f,1.0f+0.05f*std::sin(g.time*1.7f),0.4f}; WP w=rest; float y=std::fabs(std::sin(p.hop))*p.hopAmp*0.6f;
  if(g.menuMode) w={-1.2f,0.62f,0.55f,-0.5f,0.75f,0.5f};
  if(p.blocking) w={-0.35f,0.72f,0.75f,1.4f,0.35f,PI/2};
  if(p.st==PS::Attack) w=swingPose(p.combo,clampf(p.t/(p.combo==2?0.62f:0.48f),0,1),rest,1);
  else if(p.st==PS::Charge) w=mix(rest,{-0.25f,0.45f,1.6f,-0.1f,2.35f,PI/2},smooth(p.t/0.25f));
  else if(p.st==PS::Heavy) w=swingPose(3,clampf(0.35f+p.t*1.05f,0,1),rest,1);
  else if(p.st==PS::Roll){ w=mix(rest,{-2.6f,0.5f,0.5f,PI,0.1f,0},std::sin(clampf(p.t/0.58f,0,1)*PI)); }
  else if(p.st==PS::Waking) w={-1.4f,0.9f,0.1f,0.4f,0,0};
  else if(p.st==PS::Dead){ float k=clampf(p.t*2,0,1); w=mix(rest,{-1.3f,1.0f,0.08f,0.6f,0,0},k*k); y=0; }
  else if(p.st==PS::Flung||p.st==PS::Lifted) w={-1.25f+std::sin(p.t*3),0.95f,0.8f,p.t*4,0.6f,0};
  return Mat4::translate(pos+Vec3{0,y,0})*Mat4::rotY(yaw)*mat(w); }
Mat4 actorBody(const Actor& a,float al){ Vec3 pos=lerp(a.prev,a.pos,al); float yaw=lerpAngle(a.prevYaw,a.yaw,al); float h=a.height;
  Mat4 m=Mat4::translate(pos+Vec3{0,a.hop,0});
  if(a.topple>0){ Vec3 d=yawDir(a.toppleDir)*a.radius; m=m*Mat4::translate(d)*Mat4::rotY(a.toppleDir)*Mat4::rotX(a.topple)*Mat4::rotY(-a.toppleDir)*Mat4::translate(-d); }
  m=m*Mat4::rotY(yaw);
  if(a.lean!=0){ float s=a.lean>0?1.f:-1.f; float r=a.radius*0.8f*s; m=m*Mat4::translate({0,0,r})*Mat4::rotX(a.lean)*Mat4::translate({0,0,-r}); }
  return m*Mat4::rotZ(a.roll)*Mat4::scale(Vec3{h*(1-a.squash*0.5f),h*(1+a.squash),h*(1-a.squash*0.5f)}); }
Mat4 actorWeapon(const Actor& a,float al){ Vec3 pos=lerp(a.prev,a.pos,al); float yaw=lerpAngle(a.prevYaw,a.yaw,al); float s=a.height/1.6f;
  WP rest{-1.25f,a.radius+0.3f*s,0.55f*s+0.04f*std::sin(a.hopPhase*0.5f+a.id),-0.3f,1.25f,0.3f}; WP w=rest;
  if(a.swing>=0) w=swingPose(a.swingKind,clampf(a.swing,0,1),rest,s);
  if(!a.alive()&&a.role!=Role::Boss) w={-1.3f,1.0f*s,0.08f,0.6f,0,0};
  return Mat4::translate(pos+Vec3{0,a.hop*0.6f,0})*Mat4::rotY(yaw)*mat(w)*Mat4::scale(std::max(1.f,s*0.9f)); }
}
