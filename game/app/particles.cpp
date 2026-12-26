#include "particles.h"
namespace app {
using K=ParticleKind;
void ParticleSystem::add(Vec3 p,Vec3 v,float life,float s0,float s1,Vec4 c,K k,float g,float d){ if(ps.size()>=cap) return; ps.push_back({p,v,life,0,s0,s1,r(0,6.28f),r(-2,2),g,d,c,k}); }
void ParticleSystem::fx(const std::string& id,Vec3 p,Vec3 dir,float a,float s){
  auto n=[&](float k){ return std::max(1,(int)(k*a)); };
  if(id=="dust") for(int i=0;i<n(5);i++) add(p+Vec3{r(-.4f,.4f)*s,r(0,.3f)*s,r(-.4f,.4f)*s},Vec3{r(-1,1),r(.2f,1),r(-1,1)}*(0.8f*s)+dir*(dir.y<0.9f?2.f:0.2f),r(.7f,1.5f),.25f*s,.9f*s,{.55f,.5f,.44f,.28f},K::Dust,-0.1f,1.5f);
  else if(id=="sparks") for(int i=0;i<n(12);i++) add(p,ball()*r(2,7)+Vec3{0,2,0},r(.2f,.5f),.05f,.01f,{1,.75f,.35f,1},K::Spark,12,1);
  else if(id=="shards"||id=="blood"){ for(int i=0;i<n(9);i++) add(p,(ball()+dir*0.7f)*r(2,6)*std::sqrt(s),r(.6f,1.3f),r(.05f,.14f)*s,.03f*s,id=="blood"?Vec4{.9f,.88f,.82f,1}:Vec4{.16f,.15f,.17f,1},K::Shard,14,.4f); for(int i=0;i<n(3);i++) add(p,ball()*1.2f,r(.4f,.9f),.2f*s,.7f*s,{.5f,.47f,.43f,.25f},K::Dust,0,2); }
  else if(id=="impact"){ for(int i=0;i<n(16);i++){ float y=r(0,6.28f); Vec3 d{std::cos(y),0,std::sin(y)}; add(p+d*(0.5f*s)+Vec3{0,.3f,0},d*r(3,10)+Vec3{0,r(.5f,3),0},r(.9f,2.2f),.5f*s,1.6f*s,{.52f,.47f,.41f,.34f},K::Smoke,-0.2f,2.2f); } for(int i=0;i<n(14);i++) add(p+Vec3{0,.4f,0},(ball()+Vec3{0,1,0})*r(4,11),r(.8f,1.8f),r(.1f,.3f),.05f,{.2f,.19f,.2f,1},K::Shard,16,.2f); }
  else if(id=="ring"){ for(int i=0;i<44;i++){ float y=i*6.283f/44; Vec3 d{std::cos(y),0,std::sin(y)}; add(p+d+Vec3{0,.3f,0},d*15+Vec3{0,.4f,0},a/15,.8f,2.f,{.6f,.54f,.46f,.4f},K::Dust,0,.05f); } }
  else if(id=="wind") for(int i=0;i<n(9);i++){ float y=r(0,6.28f),q=r(.4f,1)*s; Vec3 d{std::cos(y),0,std::sin(y)}; add(p+d*q+Vec3{0,r(-1.5f,2.5f),0},Vec3{-d.z,0,d.x}*(5*q)+Vec3{0,r(2,6),0},r(.4f,.9f),.25f,.8f,{.75f,.85f,1,.3f},K::Wind,0,.4f); }
  else if(id=="glow"||id=="heal"||id=="summon"){ Vec4 c=id=="heal"?Vec4{1,.8f,.4f,.8f}:id=="summon"?Vec4{.6f,.2f,1,.8f}:Vec4{.45f,.7f,1,.8f}; for(int i=0;i<n(14);i++){ float y=r(0,6.28f); Vec3 d{std::cos(y),0,std::sin(y)}; add(p+d*r(.2f,.8f)*s+Vec3{0,r(-.8f,.3f),0},Vec3{-d.z*.6f,r(.6f,1.8f),d.x*.6f},r(.7f,1.6f),.10f,.02f,c,K::Glow,-0.4f,.6f); } }
}
void ParticleSystem::update(float dt){ for(size_t i=0;i<ps.size();){ auto& p=ps[i]; p.t+=dt; if(p.t>=p.life){ p=ps.back(); ps.pop_back(); continue; } p.vel.y-=p.grav*dt; p.vel=p.vel*std::exp(-p.drag*dt); p.pos+=p.vel*dt; p.rot+=p.vr*dt; i++; } }
void ParticleSystem::emit(Renderer& R){ for(auto& p:ps){ float k=p.t/p.life; Vec4 c=p.c; c.w*=std::min(1.f,k*8)*(1-k)*(p.kind==K::Shard?1.f/std::max(.05f,1-k):1.f); if(p.kind==K::Shard) c.w=std::min(1.f,(1-k)*5); frame.push_back({p.pos,lerp(p.s0,p.s1,std::sqrt(k)),c,p.rot,p.kind}); } R.particles(frame); frame.clear(); }
}
