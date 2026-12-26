#pragma once
#include "../world/level.h"
#include <vector>
#include <unordered_map>
namespace cs {
using namespace ce;
using world::Collider; using world::Shape;
constexpr float NoGround=-1e9f;
struct MoveResult { bool grounded=false, wall=false, ceiling=false; Vec3 normal; float landSpeed=0; };
// Vertical cylinders against Box / Cylinder / Ramp colliders. Static colliders live in a grid, groups (gates, corpses, crates) can be toggled.
class CollisionWorld {
public:
  void build(const std::vector<Collider>& statics);
  int addGroup(std::vector<Collider> c,bool enabled=true);
  void setEnabled(int g,bool on);
  bool enabled(int g) const { return g>=0&&g<(int)groups.size()&&groups[g].on; }
  float ground(float x,float z,float maxY,float pad=0.22f) const;              // highest walkable top <= maxY
  float ceiling(Vec3 feet,float r,float h) const;                              // lowest bottom above the head
  bool blocked(Vec3 feet,float r,float h,float step) const;
  bool pushOut(Vec3& feet,float r,float h,float step,Vec3* normal=nullptr) const;
  MoveResult move(Vec3& feet,Vec3& vel,Vec3 extra,float dt,float r,float h,bool grounded) const; // extra = displacement without inertia
  float cast(Vec3 from,Vec3 dir,float maxDist,float radius) const;             // free distance for the camera / projectiles
  bool walk(Vec3& feet,float x,float z,float r,float h,float maxDrop=0.6f) const; // straight walkability probe
  static float topAt(const Collider& c,float x,float z);
private:
  struct Group { std::vector<Collider> c; bool on; };
  std::vector<Collider> st; std::vector<Group> groups;
  std::unordered_map<long long,std::vector<int>> grid;
  static long long key(int x,int z){return ((long long)x<<32)^(unsigned)z;}
  template<class F> void each(float x0,float z0,float x1,float z1,F f) const;
  mutable std::vector<int> stamp; mutable int tick=0;
};
constexpr float StepUp=0.45f;
}
