#pragma once
#include "math.h"
#include <vector>
#include <string>
#include <cstdint>
namespace ce {
struct Vertex { Vec3 pos; Vec3 normal; Vec4 tangent; Vec2 uv; };   // tangent.w = bitangent sign. uv is in METRES of surface.
struct MeshData { std::vector<Vertex> v; std::vector<uint32_t> i;   // CCW front faces
  void append(const MeshData& o,const Mat4& t){ uint32_t b=(uint32_t)v.size(); v.reserve(v.size()+o.v.size());
    Mat4 inv=inverse(t);
    for(auto q:o.v){ Vec3 n=q.normal; q.pos=mulPoint(t,q.pos);
      q.normal=normalize({inv.m[0]*n.x+inv.m[1]*n.y+inv.m[2]*n.z,inv.m[4]*n.x+inv.m[5]*n.y+inv.m[6]*n.z,inv.m[8]*n.x+inv.m[9]*n.y+inv.m[10]*n.z});
      Vec3 tg=normalize(mulDir(t,{q.tangent.x,q.tangent.y,q.tangent.z})); q.tangent={tg.x,tg.y,tg.z,q.tangent.w}; v.push_back(q);}
    for(auto k:o.i) i.push_back(b+k); } };
// A model = several meshes each with a material name (see docs/CONTRACT.md for the list of materials).
struct ModelPart { std::string material; MeshData mesh; };
struct ModelData { std::vector<ModelPart> parts;
  MeshData& part(const std::string& mat){ for(auto&p:parts) if(p.material==mat) return p.mesh; parts.push_back({mat,{}}); return parts.back().mesh; }
  void append(const ModelData& o,const Mat4& t){ for(auto&p:o.parts) part(p.material).append(p.mesh,t); } };
}
