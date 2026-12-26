#include "nav.h"
#include <queue>
namespace cs {
std::vector<Vec3> findPath(const CollisionWorld& w,Vec3 from,Vec3 to,float r,float h,float cell,int maxNodes,float goalDist){
  struct Node{Vec3 p;int parent;float g;bool closed;};
  std::vector<Node> nodes; std::unordered_map<long long,int> idx;
  auto key=[&](Vec3 p){ long long x=(long long)std::lround((p.x-from.x)/cell)+100000,z=(long long)std::lround((p.z-from.z)/cell)+100000,y=(long long)std::floor(p.y/1.6f)+500; return (x<<40)^(z<<16)^y; };
  using Q=std::pair<float,int>; std::priority_queue<Q,std::vector<Q>,std::greater<Q>> open;
  auto est=[&](Vec3 p){return length(to-p);};
  nodes.push_back({from,-1,0,false}); idx[key(from)]=0; open.push({est(from),0});
  while(!open.empty()&&(int)nodes.size()<maxNodes){
    int i=open.top().second; open.pop(); if(nodes[i].closed) continue; nodes[i].closed=true; Vec3 p=nodes[i].p;
    if(lengthXZ(to-p)<goalDist&&std::fabs(to.y-p.y)<2.5f){ std::vector<Vec3> path; for(int k=i;k>=0;k=nodes[k].parent) path.push_back(nodes[k].p);
      std::reverse(path.begin(),path.end()); return path; }
    for(int dx=-1;dx<=1;dx++) for(int dz=-1;dz<=1;dz++){ if(!dx&&!dz) continue; Vec3 q=p;
      if(!w.walk(q,p.x+dx*cell,p.z+dz*cell,r,h)) continue;
      float g=nodes[i].g+cell*(dx&&dz?1.414f:1.f); auto k=key(q); auto it=idx.find(k);
      if(it==idx.end()){ idx[k]=(int)nodes.size(); nodes.push_back({q,i,g,false}); open.push({g+est(q),(int)nodes.size()-1}); }
      else if(!nodes[it->second].closed&&g<nodes[it->second].g){ nodes[it->second]={q,i,g,false}; open.push({g+est(q),it->second}); } } }
  return {}; }
}
