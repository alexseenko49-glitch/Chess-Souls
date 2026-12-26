#include "collision.h"
namespace cs {
namespace {
constexpr float Cell=6;
inline void toLocal(const Collider& c,float x,float z,float& lx,float& lz){
  float dx=x-c.center.x,dz=z-c.center.z,s=std::sin(c.yaw),k=std::cos(c.yaw); lx=dx*k-dz*s; lz=dx*s+dz*k; }
inline Vec3 toWorldDir(const Collider& c,float lx,float lz){ float s=std::sin(c.yaw),k=std::cos(c.yaw); return{lx*k+lz*s,0,-lx*s+lz*k}; }
inline float extent(const Collider& c){ return c.shape==Shape::Cylinder?c.half.x:std::sqrt(c.half.x*c.half.x+c.half.z*c.half.z); }
inline float rampTop(const Collider& c,float lz){ float t=clampf((lz+c.half.z)/std::max(0.01f,2*c.half.z),0,1); return c.center.y-c.half.y+t*2*c.half.y; }
bool inside(const Collider& c,Vec3 p,float r){
  if(p.y<c.center.y-c.half.y-r||p.y>c.center.y+c.half.y+r) return false;
  if(c.shape==Shape::Cylinder){ float dx=p.x-c.center.x,dz=p.z-c.center.z,R=c.half.x+r; return dx*dx+dz*dz<R*R; }
  float lx,lz; toLocal(c,p.x,p.z,lx,lz);
  if(std::fabs(lx)>c.half.x+r||std::fabs(lz)>c.half.z+r) return false;
  return c.shape!=Shape::Ramp||p.y<=rampTop(c,lz)+r;
}
// Horizontal penetration of a circle; n points out of the collider.
bool pen(const Collider& c,Vec3 feet,float r,float h,float step,Vec3& n,float& depth){
  float bottom=c.center.y-c.half.y; if(bottom>=feet.y+h) return false;
  if(c.center.y+c.half.y<=feet.y+step) return false;
  if(c.shape==Shape::Cylinder){
    float dx=feet.x-c.center.x,dz=feet.z-c.center.z,R=c.half.x+r,d2=dx*dx+dz*dz; if(d2>=R*R) return false;
    float d=std::sqrt(d2); n=d>1e-4f?Vec3{dx/d,0,dz/d}:Vec3{1,0,0}; depth=R-d; return true; }
  float lx,lz; toLocal(c,feet.x,feet.z,lx,lz);
  float cx=clampf(lx,-c.half.x,c.half.x),cz=clampf(lz,-c.half.z,c.half.z),dx=lx-cx,dz=lz-cz,d2=dx*dx+dz*dz;
  if(d2>=r*r) return false;
  if(c.shape==Shape::Ramp&&rampTop(c,cz)<=feet.y+step) return false;
  if(d2>1e-8f){ float d=std::sqrt(d2); n=toWorldDir(c,dx/d,dz/d); depth=r-d; return true; }
  float px=c.half.x-std::fabs(lx),pz=c.half.z-std::fabs(lz);
  if(px<pz){ n=toWorldDir(c,lx<0?-1.f:1.f,0); depth=px+r; } else { n=toWorldDir(c,0,lz<0?-1.f:1.f); depth=pz+r; }
  return true;
}
}
float CollisionWorld::topAt(const Collider& c,float x,float z){
  if(c.shape!=Shape::Ramp) return c.center.y+c.half.y; float lx,lz; toLocal(c,x,z,lx,lz); return rampTop(c,lz); }
void CollisionWorld::build(const std::vector<Collider>& s){
  st=s; groups.clear(); grid.clear(); stamp.assign(st.size(),0); tick=0;
  for(int i=0;i<(int)st.size();i++){ float e=extent(st[i]); auto c=st[i].center;
    for(int x=(int)std::floor((c.x-e)/Cell);x<=(int)std::floor((c.x+e)/Cell);x++)
      for(int z=(int)std::floor((c.z-e)/Cell);z<=(int)std::floor((c.z+e)/Cell);z++) grid[key(x,z)].push_back(i); } }
int CollisionWorld::addGroup(std::vector<Collider> c,bool on){ groups.push_back({std::move(c),on}); return (int)groups.size()-1; }
void CollisionWorld::setEnabled(int g,bool on){ if(g>=0&&g<(int)groups.size()) groups[g].on=on; }
template<class F> void CollisionWorld::each(float x0,float z0,float x1,float z1,F f) const {
  ++tick;
  for(int x=(int)std::floor(x0/Cell);x<=(int)std::floor(x1/Cell);x++) for(int z=(int)std::floor(z0/Cell);z<=(int)std::floor(z1/Cell);z++){
    auto it=grid.find(key(x,z)); if(it==grid.end()) continue;
    for(int i:it->second) if(stamp[i]!=tick){ stamp[i]=tick; f(st[i]); } }
  for(auto& g:groups) if(g.on) for(auto& c:g.c) f(c);
}
float CollisionWorld::ground(float x,float z,float maxY,float pad) const {
  float best=NoGround;
  each(x-pad,z-pad,x+pad,z+pad,[&](const Collider& c){ if(c.cameraOnly) return;
    if(c.shape==Shape::Cylinder){ float dx=x-c.center.x,dz=z-c.center.z,R=c.half.x+pad; if(dx*dx+dz*dz>R*R) return; }
    else { float lx,lz; toLocal(c,x,z,lx,lz); if(std::fabs(lx)>c.half.x+pad||std::fabs(lz)>c.half.z+pad) return; }
    float t=topAt(c,x,z); if(t<=maxY&&t>best) best=t; });
  return best; }
float CollisionWorld::ceiling(Vec3 p,float r,float h) const {
  float best=1e9f; float rr=r*0.8f;
  each(p.x-r,p.z-r,p.x+r,p.z+r,[&](const Collider& c){ if(c.cameraOnly) return; float b=c.center.y-c.half.y;
    if(b<p.y+h-0.3f||b>=best) return;
    if(c.shape==Shape::Cylinder){ float dx=p.x-c.center.x,dz=p.z-c.center.z,R=c.half.x+rr; if(dx*dx+dz*dz<R*R) best=b; }
    else { float lx,lz; toLocal(c,p.x,p.z,lx,lz); if(std::fabs(lx)<c.half.x+rr&&std::fabs(lz)<c.half.z+rr) best=b; } });
  return best; }
bool CollisionWorld::blocked(Vec3 p,float r,float h,float step) const {
  bool b=false; each(p.x-r,p.z-r,p.x+r,p.z+r,[&](const Collider& c){ Vec3 n;float d; if(!b&&!c.cameraOnly&&pen(c,p,r,h,step,n,d)) b=true; }); return b; }
bool CollisionWorld::pushOut(Vec3& p,float r,float h,float step,Vec3* normal) const {
  bool any=false;
  for(int it=0;it<6;it++){ Vec3 bn; float bd=0;
    each(p.x-r,p.z-r,p.x+r,p.z+r,[&](const Collider& c){ Vec3 n;float d; if(!c.cameraOnly&&pen(c,p,r,h,step,n,d)&&d>bd){bd=d;bn=n;} });
    if(bd<=1e-5f) break; p+=bn*(bd+1e-4f); any=true; if(normal) *normal=bn; }
  return any; }
MoveResult CollisionWorld::move(Vec3& p,Vec3& vel,Vec3 extra,float dt,float r,float h,bool grounded) const {
  MoveResult res; Vec3 d{vel.x*dt+extra.x,0,vel.z*dt+extra.z}; float len=lengthXZ(d);
  int n=std::max(1,(int)std::ceil(len/(r*0.45f))); n=std::min(n,400); Vec3 s=d*(1.f/n);
  float step=grounded?StepUp:0.12f;
  for(int i=0;i<n;i++){
    Vec3 prev=p; p.x+=s.x; p.z+=s.z; Vec3 nn;
    if(pushOut(p,r,h,step,&nn)){ res.wall=true; res.normal=nn;
      if(blocked(p,r*0.98f,h,step)){ p=prev; pushOut(p,r,h,step); }
      float into=dot(vel,nn); if(into<0){ vel.x-=nn.x*into; vel.z-=nn.z*into; } }
    if(grounded){ float g=ground(p.x,p.z,p.y+StepUp); if(g>p.y-0.35f){ if(g>p.y&&ceiling(p,r,h)<g+h-0.05f&&g>p.y+0.05f) p=prev; else p.y=g; } }
  }
  float oldY=p.y;
  if(vel.y>0){ float c=ceiling(p,r,h); p.y+=vel.y*dt; if(p.y+h>c){ p.y=std::max(oldY-0.3f,c-h-0.01f); vel.y=0; res.ceiling=true; } }
  else { float g=ground(p.x,p.z,oldY+(grounded?StepUp:0.12f)); float ny=oldY+vel.y*dt;
    if(ny<=g||(grounded&&g>oldY-0.35f)){ p.y=g; res.landSpeed=-vel.y; vel.y=0; res.grounded=true; } else p.y=ny; }
  return res; }
float CollisionWorld::cast(Vec3 from,Vec3 dir,float maxDist,float radius) const {
  std::vector<std::pair<const Collider*,float>> cand; Vec3 e=from+dir*maxDist;
  each(std::min(from.x,e.x)-radius,std::min(from.z,e.z)-radius,std::max(from.x,e.x)+radius,std::max(from.z,e.z)+radius,
    [&](const Collider& c){ if(!inside(c,from,radius)) cand.push_back({&c,radius}); else if(!inside(c,from,0.02f)) cand.push_back({&c,0.02f}); });
  const float ds=std::max(0.08f,radius*0.6f);
  for(float t=ds;t<maxDist+ds;t+=ds){ float tt=std::min(t,maxDist); Vec3 p=from+dir*tt; for(auto& c:cand) if(inside(*c.first,p,c.second)) return std::max(0.f,tt-ds); }
  return maxDist; }
bool CollisionWorld::walk(Vec3& p,float x,float z,float r,float h,float maxDrop) const {
  Vec3 d{x-p.x,0,z-p.z}; int n=std::max(1,(int)std::ceil(lengthXZ(d)/0.2f)); Vec3 q=p;
  for(int i=1;i<=n;i++){ q.x=p.x+d.x*i/n; q.z=p.z+d.z*i/n; float g=ground(q.x,q.z,q.y+StepUp); if(g<q.y-maxDrop) return false; q.y=g; if(blocked(q,r,h,StepUp)) return false; }
  p=q; return true; }
}
