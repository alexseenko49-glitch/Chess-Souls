#pragma once
#include "../../engine/gfx/renderer.h"
#include <string>
namespace app {
using namespace ce;
struct ParticleSystem {
  struct P { Vec3 pos,vel; float life,t,s0,s1,rot,vr,grav,drag; Vec4 c; ParticleKind kind; };
  std::vector<P> ps; std::vector<Particle> frame; unsigned rng=77; size_t cap=1600;
  float r(){ rng^=rng<<13; rng^=rng>>17; rng^=rng<<5; return (rng&0xffffff)/16777216.f; } float r(float a,float b){ return a+(b-a)*r(); }
  Vec3 ball(){ return normalize(Vec3{r(-1,1),r(-1,1),r(-1,1)}); }
  void add(Vec3 p,Vec3 v,float life,float s0,float s1,Vec4 c,ParticleKind k,float grav=0,float drag=1);
  void fx(const std::string& id,Vec3 p,Vec3 dir,float amount,float size);
  void update(float dt); void emit(Renderer&);
  void instant(Vec3 p,float size,Vec4 c,ParticleKind k){ frame.push_back({p,size,c,r(0,6.28f),k}); }
};
}
