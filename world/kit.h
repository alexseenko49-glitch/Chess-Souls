#pragma once
// Construction kit: every call adds visual geometry (metre UVs) and, unless told otherwise, matching colliders.
#include "level.h"
#include <functional>
namespace world {
struct Opening { float at, w, h; bool arch=true; };   // 'at' = distance of opening centre from wall start
struct Kit {
  Level& L; uint32_t seed=1;
  explicit Kit(Level& l):L(l){}
  float rnd(){ seed=seed*1664525u+1013904223u; return ((seed>>8)&0xffff)/65535.f; }
  float rnd(float a,float b){ return a+(b-a)*rnd(); }
  void box(const std::string& mat,Vec3 c,Vec3 half,float yaw=0,bool solid=true,float bevel=0);
  void blocker(Vec3 c,Vec3 half,float yaw=0);
  void cylinder(const std::string& mat,Vec3 base,float r0,float r1,float h,int seg=24,bool solid=true,bool cap=true);
  void cone(const std::string& mat,Vec3 base,float r,float h,int seg=24);
  void wall(const std::string& mat,Vec3 a,Vec3 b,float h,float thick,std::vector<Opening> open={});   // a.y = base
  void battlements(const std::string& mat,Vec3 a,Vec3 b,float thick);
  void ringWall(const std::string& mat,Vec3 c,float rInner,float thick,std::function<float(float)> height,float gapHalfAngle,float gapH,int seg=32); // gap at +Z
  void stairs(ModelData& out,std::vector<Collider>& col,const std::string& mat,Vec3 bottom,float yaw,float width,float rise,float run);
  void archRib(const std::string& mat,Vec3 c,float yaw,float span,float rise,float depth,float thick);  // half-ellipse arch, springing at c.y
  void bridge(const std::string& mat,float x,float z0,float z1,float width,float y,float depth);        // along Z with parapets and arches
  void terrain(const std::string& mat,float x0,float z0,float x1,float z1,int n,std::function<float(float,float)> h);
  void prop(const std::string& name,Vec3 p,float yaw=0,float scale=1,bool solid=true);
  void torch(Vec3 p,float yaw,float power=1);         // p on the wall surface, yaw = wall normal
  void brazier(Vec3 p,float power=1);
  void roundTower(const std::string& mat,Vec3 base,float r,float h,bool roof=true,bool solid=true);
  void marker(const std::string& id,Vec3 p,float yaw=0,Vec3 half={0,0,0}){ L.markers.push_back({id,p,yaw,half}); }
  void gate(const std::string& id,const std::string& prop,Vec3 p,float yaw);
};
extern bool lowPoly;                       // mobile: distant detail of props is collapsed
void addBox(ModelData& m,const std::string& mat,Vec3 c,Vec3 half,float yaw=0,float bevel=0);
float noise2(float x,float y); float fbm(float x,float y,int oct=5);
}
