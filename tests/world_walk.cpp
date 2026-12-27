// Flood-fills every level with a player-sized cylinder and checks that all markers are reachable (gates open) and that nobody can fall out.
#include "../world/level.h"
#include <cstdio>
#include <deque>
#include <map>
using namespace world;
static bool ground(const Collider& c,float x,float z,float r,float& top,float& bot){
  float dx=x-c.center.x,dz=z-c.center.z; bot=c.center.y-c.half.y; top=c.center.y+c.half.y;
  if(c.shape==Shape::Cylinder) return dx*dx+dz*dz<(c.half.x+r)*(c.half.x+r);
  float s=std::sin(c.yaw),k=std::cos(c.yaw),lx=dx*k-dz*s,lz=dx*s+dz*k;
  float ex=std::max(0.f,std::fabs(lx)-c.half.x),ez=std::max(0.f,std::fabs(lz)-c.half.z); if(ex*ex+ez*ez>=r*r+1e-6f) return false;
  if(c.shape==Shape::Ramp) top=bot+2*c.half.y*clampf((lz+c.half.z)/(2*c.half.z),0,1);
  return true; }
int main(int argc,char**argv){ int bad=0; const float S=0.5f,R=0.42f;
  for(std::string id:{"tower","bishop_city","knight_queen","king_city","catacombs","forest","mines","clock","colosseum"}){ Level L=build(id); size_t tris=0; for(auto&p:L.geometry.parts) tris+=p.mesh.i.size()/3;
    std::map<std::pair<int,int>,std::vector<const Collider*>> cells; const int C=8;
    for(auto&c:L.colliders){ float e=c.shape==Shape::Cylinder?c.half.x:std::sqrt(c.half.x*c.half.x+c.half.z*c.half.z); for(int i=(int)std::floor((c.center.x-e-1)/C);i<=(int)std::floor((c.center.x+e+1)/C);i++)for(int j=(int)std::floor((c.center.z-e-1)/C);j<=(int)std::floor((c.center.z+e+1)/C);j++) cells[{i,j}].push_back(&c); }
    auto stand=[&](float x,float z,float y,float& ny){ auto it=cells.find({(int)std::floor(x/C),(int)std::floor(z/C)}); ny=-1e9f; if(it==cells.end()) return false; float t,b;
      for(auto*c:it->second) if(ground(*c,x,z,0.05f,t,b)&&t<=y+0.45f) ny=std::max(ny,t);
      if(ny<-1e8f) return false; for(auto*c:it->second) if(ground(*c,x,z,R,t,b)&&t>ny+0.45f&&b<ny+1.6f) return false; return true; };
    const Marker* e=L.find(id=="tower"?"player_start":"entry"); std::map<std::pair<int,int>,float> seen; std::deque<std::pair<int,int>> q; auto key=[&](Vec3 p){return std::make_pair((int)std::lround(p.x/S),(int)std::lround(p.z/S));};
    q.push_back(key(e->pos)); seen[q[0]]=0; int holes=0; Vec3 hole;
    while(!q.empty()){ auto k=q.front(); q.pop_front(); float y=seen[k]; for(auto d:{std::pair{1,0},{-1,0},{0,1},{0,-1}}){ std::pair<int,int> n{k.first+d.first,k.second+d.second}; if(seen.count(n)) continue; float ny; if(stand(n.first*S,n.second*S,y,ny)){ if(ny<y-3){holes++;hole={n.first*S,ny,n.second*S};} seen[n]=ny; q.push_back(n); } else if(ny<-1e8f){ holes++; hole={n.first*S,0,n.second*S}; } } }
    printf("%s: %zu tris, %zu colliders, %zu lights, %zu cells reachable, %d edge holes",id.c_str(),tris,L.colliders.size(),L.lights.size(),seen.size(),holes); if(holes){ printf(" e.g. (%.1f,%.1f)",hole.x,hole.z); bad++; } puts("");
    for(auto&m:L.markers){ auto k=key(m.pos); bool ok=false; for(int i=-3;i<=3;i++)for(int j=-3;j<=3;j++) ok|=seen.count({k.first+i,k.second+j})>0; if(!ok){ printf("  UNREACHABLE %s (%.1f,%.1f)\n",m.id.c_str(),m.pos.x,m.pos.z); bad++; } }
  }
  Level m=build("menu"); size_t t=0; for(auto&p:m.geometry.parts) t+=p.mesh.i.size()/3; printf("menu: %zu tris\n",t); return bad; }
