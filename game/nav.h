#pragma once
#include "collision.h"
namespace cs {
// A* over a lazily sampled 2.5D grid. Empty result = unreachable within maxNodes.
std::vector<Vec3> findPath(const CollisionWorld& w,Vec3 from,Vec3 to,float radius,float height,float cell=0.8f,int maxNodes=60000,float goalDist=1.0f);
}
