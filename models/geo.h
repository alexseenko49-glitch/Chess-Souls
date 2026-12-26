#pragma once
// Internal procedural geometry toolkit used by models/*.cpp (safe to use from world/*.cpp as well).
#include "../engine/core/mesh.h"
#include <functional>
namespace geo {
using namespace ce;
struct Rng { uint32_t s; explicit Rng(uint32_t seed=1):s(seed*2654435761u+12345u){}
  uint32_t u(){ s^=s<<13; s^=s>>17; s^=s<<5; return s; }
  float f(){ return (u()&0xffffff)/16777216.f; }
  float r(float a,float b){ return a+(b-a)*f(); } };
float noise3(Vec3 p);                       // value noise 0..1
float fbm3(Vec3 p,int oct=4);
Vec3 v3(const Vec4& t);
void tri(MeshData& m,const Vertex& a,const Vertex& b,const Vertex& c);       // auto-oriented by the vertex normals
void quad(MeshData& m,const Vertex& a,const Vertex& b,const Vertex& c,const Vertex& d);
void flatQuad(MeshData& m,Vec3 a,Vec3 b,Vec3 c,Vec3 d);                      // CCW, metre uv
struct LightBoxes { LightBoxes(); ~LightBoxes(); };                            // while alive: thin boxes unbevelled, others only bevelled along their long edges
MeshData box(Vec3 half,float bevel,bool grain=false,Vec2 uvOff={});         // centred. grain: u runs along the longest axis
// ---- profiles and lathe
struct Pt { float r,y; };
struct Path { std::vector<Pt> p; std::vector<bool> corner; int steps=14;
  Path& m(float r,float y); Path& l(float r,float y);
  Path& q(float cr,float cy,float r,float y);                                // quadratic
  Path& c(float ar,float ay,float br,float by,float r,float y);              // cubic
  Path& arc(float cr,float cy,float rad,float a0,float a1);                  // degrees, 0=+r, 90=+y. Connects with a line
  Path& scale(float sr,float sy=1);
  std::vector<Pt> build(float fillet,float tol) const; };                     // rounded corners, simplified
MeshData lathe(const std::vector<Pt>& prof,int segs,bool closed=false,float a0=0,float a1=2*PI);  // outline drawn bottom->top has outward normals
MeshData tube(const std::vector<Vec3>& path,const std::vector<float>& rad,int segs,bool caps=true,float flatten=1);
MeshData prism(std::vector<Vec2> poly,float halfDepth,float bevel);          // CCW polygon in XY extruded along Z, bevelled rim
MeshData sphere(float r,int segs=24,int rings=14);
MeshData cylinder(float r0,float r1,float h,int segs,float bevel=0);         // y 0..h
MeshData torus(float R,float r,int segs,int sides);
MeshData rock(Vec3 half,uint32_t seed,int res,int facets,float rough);       // chiselled boulder, centred
void warp(MeshData& m,const std::function<Vec3(Vec3)>& f);                   // moves vertices, normals follow the Jacobian
MeshData subdivide(const MeshData& m,float maxEdge);
MeshData clip(const MeshData& m,Vec3 n,float d,std::vector<Vec3>* cap=nullptr); // keeps dot(n,p)<=d, returns cut outline points
void capPoly(MeshData& m,std::vector<Vec3> pts,Vec3 n);                      // convex polygon
MeshData clipCapped(const MeshData& m,Vec3 n,float d);
MeshData isosurface(const std::function<float(Vec3)>& sdf,Vec3 lo,Vec3 hi,float cell);
void smoothNormals(MeshData& m,float angleDeg);                              // rebuild normals with crease angle
void tangents(MeshData& m); void tangents(ModelData& m);
float minY(const ModelData&); float maxY(const ModelData&); int triangles(const ModelData&);
// ---- convenience wrapper: draws into a model, wood-like materials get grain-aligned uvs
struct B { ModelData& md; explicit B(ModelData& m):md(m){}
  void add(const char* mat,const MeshData& m,const Mat4& t={}){ md.part(mat).append(m,t); }
  void box(const char* mat,Vec3 c,Vec3 half,float bevel=0.01f,const Mat4& r={});   // rotation r about c
  void beam(const char* mat,Vec3 a,Vec3 b,float w,float d,float bevel=0.01f,float roll=0); };
inline Mat4 T(float x,float y,float z){ return Mat4::translate({x,y,z}); }
}
