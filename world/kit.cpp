#include "kit.h"
#include <map>
#include <tuple>
#include <unordered_map>
namespace world {
bool lowPoly=false;
void setLowPoly(bool on){ lowPoly=on; }
// Vertex clustering: bevels and trims smaller than a cell collapse, flat faces and hard edges survive (normals are part of the key).
static ModelData simplify(const ModelData& in,float cell){ ModelData out;
  for(auto& p:in.parts){ if(p.material=="fire"){ out.part(p.material)=p.mesh; continue; } MeshData& o=out.part(p.material); std::map<std::tuple<int,int,int,int>,uint32_t> key; std::vector<uint32_t> map(p.mesh.v.size()); auto q=[&](float x){ return (int)std::lround(x/cell); };
    for(size_t i=0;i<p.mesh.v.size();i++){ auto& v=p.mesh.v[i]; int n=(int)std::lround(v.normal.x*1.05f)*49+(int)std::lround(v.normal.y*1.05f)*7+(int)std::lround(v.normal.z*1.05f); auto k=std::make_tuple(q(v.pos.x),q(v.pos.y),q(v.pos.z),n); auto it=key.find(k); if(it==key.end()){ it=key.emplace(k,(uint32_t)o.v.size()).first; o.v.push_back(v); } map[i]=it->second; }
    for(size_t i=0;i+2<p.mesh.i.size();i+=3){ uint32_t a=map[p.mesh.i[i]],b=map[p.mesh.i[i+1]],c=map[p.mesh.i[i+2]]; if(a==b||b==c||a==c) continue; if(length(cross(o.v[b].pos-o.v[a].pos,o.v[c].pos-o.v[a].pos))<cell*cell*0.02f) continue; o.i.insert(o.i.end(),{a,b,c}); } }
  return out; }
static const ModelData& propModel(const std::string& n,float cell){ static thread_local std::map<std::pair<std::string,int>,ModelData> c; auto& m=c[{n,(int)(cell*1000)}]; if(m.parts.empty()) m=cell>0?simplify(models::makeProp(n),cell):models::makeProp(n); return m; }
static void quad(MeshData& m,Vec3 a,Vec3 b,Vec3 c,Vec3 d,Vec3 n,Vec3 u,Vec3 v){
  uint32_t k=(uint32_t)m.v.size(); float w=dot(cross(n,u),v)>=0?1.f:-1.f;
  for(Vec3 p:{a,b,c,d}) m.v.push_back({p,n,{u.x,u.y,u.z,w},{dot(p,u),dot(p,v)}});
  if(dot(cross(b-a,c-a),n)>0) for(uint32_t q:{0u,1u,2u,0u,2u,3u}) m.i.push_back(k+q);
  else for(uint32_t q:{0u,2u,1u,0u,3u,2u}) m.i.push_back(k+q);
}
static Vec3 anyTangent(Vec3 n){ return std::fabs(n.y)>0.9f?Vec3{1,0,0}:normalize(cross(Vec3{0,1,0},n)); }
void addBox(ModelData& md,const std::string& mat,Vec3 c,Vec3 h,float yaw,float bv){
  MeshData& m=md.part(mat); Vec3 X{std::cos(yaw),0,-std::sin(yaw)},Y{0,1,0},Z=yawDir(yaw);
  bv=std::min(bv,0.45f*std::min(h.x,std::min(h.y,h.z)));
  Vec3 ax[3]={X,Y,Z}; float hh[3]={h.x,h.y,h.z};
  for(int a=0;a<3;a++)for(int s=-1;s<=1;s+=2){ int b=(a+1)%3,d=(a+2)%3; Vec3 n=ax[a]*(float)s,o=c+n*hh[a];
    Vec3 e=ax[b]*(hh[b]-bv),f=ax[d]*(hh[d]-bv);
    Vec3 u=(a==1)?X:normalize(cross(Y,n)),v=(a==1)?Z:Y;
    quad(m,o-e-f,o+e-f,o+e+f,o-e+f,n,u,v); }
  if(bv>0){
    for(int a=0;a<3;a++)for(int s=-1;s<=1;s+=2)for(int t=-1;t<=1;t+=2){ int b=(a+1)%3,d=(a+2)%3; // edge along axis a
      Vec3 nb=ax[b]*(float)s,nd=ax[d]*(float)t,e=ax[a]*(hh[a]-bv),n=normalize(nb+nd);
      Vec3 p=c+nb*hh[b]+nd*(hh[d]-bv),q=c+nb*(hh[b]-bv)+nd*hh[d]; quad(m,p-e,p+e,q+e,q-e,n,ax[a],normalize(cross(n,ax[a]))); }
    for(int i=0;i<8;i++){ float sx=i&1?1.f:-1.f,sy=i&2?1.f:-1.f,sz=i&4?1.f:-1.f; Vec3 n=normalize(X*sx+Y*sy+Z*sz),t=anyTangent(n);
      Vec3 a=c+X*(sx*h.x)+Y*(sy*(h.y-bv))+Z*(sz*(h.z-bv)),b=c+X*(sx*(h.x-bv))+Y*(sy*h.y)+Z*(sz*(h.z-bv)),d=c+X*(sx*(h.x-bv))+Y*(sy*(h.y-bv))+Z*(sz*h.z);
      uint32_t k=(uint32_t)m.v.size(); if(dot(cross(b-a,d-a),n)<0) std::swap(b,d);
      Vec3 v=cross(n,t); for(Vec3 p:{a,b,d}) m.v.push_back({p,n,{t.x,t.y,t.z,1},{dot(p,t),dot(p,v)}}); m.i.insert(m.i.end(),{k,k+1,k+2}); }
  }
}
void Kit::blocker(Vec3 c,Vec3 h,float yaw){ L.colliders.push_back({Shape::Box,c,h,yaw,false}); }
void Kit::box(const std::string& mat,Vec3 c,Vec3 h,float yaw,bool solid,float bv){ addBox(L.geometry,mat,c,h,yaw,bv); if(solid) blocker(c,h,yaw); }

static void lathe(MeshData& m,Vec3 base,const std::vector<Vec2>& prof,int seg,float arc0=0,float arc1=2*PI){
  float len=0;
  for(size_t k=0;k+1<prof.size();k++){ Vec2 p=prof[k],q=prof[k+1]; float dx=q.x-p.x,dy=q.y-p.y,l=std::sqrt(dx*dx+dy*dy); if(l<1e-5f) continue;
    float R=std::max(p.x,q.x),nr=dy/l,ny=-dx/l; uint32_t s=(uint32_t)m.v.size();
    for(int i=0;i<=seg;i++){ float a=arc0+(arc1-arc0)*i/seg; Vec3 d{std::sin(a),0,std::cos(a)},n=normalize(d*nr+Vec3{0,ny,0}),t{std::cos(a),0,-std::sin(a)};
      m.v.push_back({base+d*p.x+Vec3{0,p.y,0},n,{t.x,t.y,t.z,1},{a*R,len}});
      m.v.push_back({base+d*q.x+Vec3{0,q.y,0},n,{t.x,t.y,t.z,1},{a*R,len+l}}); }
    for(int i=0;i<seg;i++){ uint32_t a=s+i*2; m.i.insert(m.i.end(),{a,a+2,a+3,a,a+3,a+1}); }
    len+=l; }
}
static void disc(MeshData& m,Vec3 c,float r,int seg){ uint32_t s=(uint32_t)m.v.size(); m.v.push_back({c,{0,1,0},{1,0,0,-1},{c.x,c.z}});
  for(int i=0;i<=seg;i++){ float a=2*PI*i/seg; Vec3 p=c+yawDir(a)*r; m.v.push_back({p,{0,1,0},{1,0,0,-1},{p.x,p.z}}); }
  for(int i=0;i<seg;i++) m.i.insert(m.i.end(),{s,s+1+i,s+2+i}); }
void Kit::cylinder(const std::string& mat,Vec3 b,float r0,float r1,float h,int seg,bool solid,bool cap){
  MeshData& m=L.geometry.part(mat); lathe(m,b,{{r0,0},{r1,h}},seg); if(cap) disc(m,b+Vec3{0,h,0},r1,seg);
  if(solid) L.colliders.push_back({Shape::Cylinder,b+Vec3{0,h/2,0},{std::max(r0,r1),h/2,std::max(r0,r1)},0,false}); }
void Kit::cone(const std::string& mat,Vec3 b,float r,float h,int seg){ lathe(L.geometry.part(mat),b,{{r*0.9f,0},{r,0},{0.02f,h}},seg); }

void Kit::wall(const std::string& mat,Vec3 a,Vec3 b,float h,float th,std::vector<Opening> op){
  Vec3 d=b-a; d.y=0; float len=length(d); d=d/len; float yaw=std::atan2(-d.z,d.x); Vec3 N=yawDir(yaw);
  std::sort(op.begin(),op.end(),[](auto&p,auto&q){return p.at<q.at;});
  auto seg=[&](float s,float e,float y0,float y1){ if(e-s<0.01f||y1-y0<0.01f) return; box(mat,a+d*((s+e)/2)+Vec3{0,(y0+y1)/2,0},{(e-s)/2,(y1-y0)/2,th/2},yaw); };
  float cur=0;
  for(auto&o:op){ float s=o.at-o.w/2,e=o.at+o.w/2; seg(cur,s,0,h); seg(s,e,o.h,h); cur=e;
    Vec3 mid=a+d*o.at;
    for(int k=-1;k<=1;k+=2){ // stone trim around the opening
      for(int f=-1;f<=1;f+=2) box(mat+"",mid+d*(k*(o.w/2+0.3f))+N*(f*(th/2+0.1f))+Vec3{0,o.h/2,0},{0.35f,o.h/2,0.16f},yaw,false,0.05f); }
    for(int f=-1;f<=1;f+=2) box(mat,mid+N*(f*(th/2+0.13f))+Vec3{0,o.h+0.3f,0},{o.w/2+0.8f,0.35f,0.2f},yaw,false,0.06f);
    if(o.arch){ MeshData& m=L.geometry.part(mat); const int n=14; float r=o.w/2,rise=std::min(r,o.h*0.4f);
      for(int i=0;i<n;i++){ float t0=PI*i/n,t1=PI*(i+1)/n,x0=-std::cos(t0)*r,x1=-std::cos(t1)*r,y0=o.h-rise+std::sin(t0)*rise,y1=o.h-rise+std::sin(t1)*rise;
        for(int f=-1;f<=1;f+=2){ Vec3 n2=N*(float)f,w=n2*(th/2-0.02f); quad(m,mid+d*x0+w+Vec3{0,y0,0},mid+d*x1+w+Vec3{0,y1,0},mid+d*x1+w+Vec3{0,o.h,0},mid+d*x0+w+Vec3{0,o.h,0},n2,normalize(cross(Vec3{0,1,0},n2)),{0,1,0}); }
        Vec3 p0=mid+d*x0+Vec3{0,y0,0},p1=mid+d*x1+Vec3{0,y1,0},w=N*(th/2-0.02f),tn=normalize(p1-p0),nn=normalize(cross(tn,N)); if(nn.y>0) nn=-nn;
        quad(m,p0-w,p1-w,p1+w,p0+w,nn,N,tn); } } }
  seg(cur,len,0,h);
}
void Kit::battlements(const std::string& mat,Vec3 a,Vec3 b,float th){
  Vec3 d=b-a; float len=length(d); d=d/len; float yaw=std::atan2(-d.z,d.x); int n=std::max(1,(int)(len/2.4f)); float st=len/n;
  box(mat,(a+b)*0.5f+Vec3{0,0.25f,0},{len/2,0.25f,th/2+0.25f},yaw,false,0.05f);
  for(int i=0;i<n;i++) box(mat,a+d*((i+0.5f)*st)+Vec3{0,1.15f,0},{st*0.29f,0.7f,th/2+0.1f},yaw,false,0.08f);
}
void Kit::ringWall(const std::string& mat,Vec3 c,float ri,float th,std::function<float(float)> hf,float gap,float gapH,int seg){
  MeshData& m=L.geometry.part(mat); float ro=ri+th;
  auto piece=[&](float a0,float a1,float y0,float h0,float h1){ Vec3 d0=yawDir(a0),d1=yawDir(a1); float am=(a0+a1)/2; Vec3 t{std::cos(am),0,-std::sin(am)}; Vec3 up{0,1,0};
    auto P=[&](Vec3 d,float r,float y){return c+d*r+Vec3{0,y,0};};
    for(int f=0;f<2;f++){ float r=f?ro:ri,s=f?1.f:-1.f; uint32_t k=(uint32_t)m.v.size(); Vec3 q[4]={P(d0,r,y0),P(d1,r,y0),P(d1,r,h1),P(d0,r,h0)}; float A[4]={a0,a1,a1,a0};
      for(int i=0;i<4;i++){ Vec3 n=yawDir(A[i])*s; Vec3 tt=Vec3{std::cos(A[i]),0,-std::sin(A[i])}*s; m.v.push_back({q[i],n,{tt.x,tt.y,tt.z,1},{s*A[i]*r,q[i].y}}); }
      if(f) m.i.insert(m.i.end(),{k,k+1,k+2,k,k+2,k+3}); else m.i.insert(m.i.end(),{k,k+2,k+1,k,k+3,k+2}); }
    Vec3 tn=normalize(P(d1,ri,h1)-P(d0,ri,h0)); Vec3 rn=yawDir(am),n=normalize(cross(rn,tn)); if(n.y<0)n=-n;
    quad(m,P(d0,ri,h0),P(d0,ro,h0),P(d1,ro,h1),P(d1,ri,h1),n,rn,tn);
    if(y0>0) quad(m,P(d0,ri,y0),P(d0,ro,y0),P(d1,ro,y0),P(d1,ri,y0),-up,rn,t);
    quad(m,P(d0,ri,y0),P(d0,ro,y0),P(d0,ro,h0),P(d0,ri,h0),-t,rn,up); quad(m,P(d1,ri,y0),P(d1,ro,y0),P(d1,ro,h1),P(d1,ri,h1),t,rn,up);
    float hm=(h0+h1)/2,w=(ri+th/2)*std::sin((a1-a0)/2)+0.12f; blocker(c+yawDir(am)*(ri+th/2)+Vec3{0,(y0+hm)/2,0},{w,(hm-y0)/2,th/2},am); };
  float a0=gap,span=2*PI-2*gap;
  for(int i=0;i<seg;i++){ float p=a0+span*i/seg,q=a0+span*(i+1)/seg; piece(p,q,0,hf(p),hf(q)); }
  piece(-gap,0,gapH,hf(-gap),hf(0)); piece(0,gap,gapH,hf(0),hf(gap));
}
void Kit::stairs(ModelData& out,std::vector<Collider>& col,const std::string& mat,Vec3 b,float yaw,float w,float rise,float run){
  int n=std::max(2,(int)(rise/0.25f)); Vec3 f=yawDir(yaw); float sh=rise/n,sr=run/n;
  for(int i=0;i<n;i++){ float top=sh*(i+1); addBox(out,mat,b+f*(sr*(i+0.5f))+Vec3{0,top/2,0},{w/2,top/2,sr/2},yaw,0.03f); }
  col.push_back({Shape::Ramp,b+f*(run/2)+Vec3{0,rise/2,0},{w/2,rise/2,run/2},yaw,false});
}
void Kit::archRib(const std::string& mat,Vec3 c,float yaw,float span,float rise,float dep,float th){
  MeshData& m=L.geometry.part(mat); Vec3 X{std::cos(yaw),0,-std::sin(yaw)},Z=yawDir(yaw); const int n=20;
  auto P=[&](float t,float e,float z){ return c+X*(-std::cos(t)*(span/2+e))+Vec3{0,std::sin(t)*(rise+e),0}+Z*z; };
  for(int i=0;i<n;i++){ float t0=PI*i/n,t1=PI*(i+1)/n; float h=dep/2;
    Vec3 tn=normalize(P(t1,0,0)-P(t0,0,0)),nn=normalize(cross(Z,tn)); if(nn.y<0) nn=-nn; if(std::fabs(nn.y)<1e-3f) nn=normalize(P(t0,1,0)-P(t0,0,0));
    quad(m,P(t0,0,-h),P(t1,0,-h),P(t1,0,h),P(t0,0,h),-nn,Z,tn); quad(m,P(t0,th,-h),P(t1,th,-h),P(t1,th,h),P(t0,th,h),nn,Z,tn);
    for(int f=-1;f<=1;f+=2) quad(m,P(t0,0,h*f),P(t1,0,h*f),P(t1,th,h*f),P(t0,th,h*f),Z*(float)f,tn,nn); }
}
void Kit::bridge(const std::string& mat,float x,float z0,float z1,float w,float y,float depth){
  float len=z1-z0,mid=(z0+z1)/2; box("floor_tiles",{x,y-0.2f,mid},{w/2,0.2f,len/2}); box(mat,{x,y-1.1f,mid},{w/2+0.3f,0.7f,len/2});
  for(int s=-1;s<=1;s+=2){ float px=x+s*(w/2+0.05f); box(mat,{px,y+0.45f,mid},{0.3f,0.45f,len/2},0,true,0.04f); box(mat,{px,y+0.97f,mid},{0.4f,0.09f,len/2},0,false,0.05f);
    blocker({px,y+2,mid},{0.3f,2,len/2});            // nobody may be knocked over the parapet
    int n=(int)(len/8); for(int i=0;i<=n;i++) box(mat,{px,y+0.75f,z0+len*i/n},{0.48f,0.85f,0.48f},0,false,0.08f); }
  int n=std::max(1,(int)std::round(len/16)); float st=len/n;
  for(int i=0;i<=n;i++) box(mat,{x,y-1.8f-depth/2,z0+st*i},{w/2+0.6f,depth/2,1.6f},0,false,0.1f);
  for(int i=0;i<n;i++) for(int s=-1;s<=1;s+=2) archRib(mat,{x+s*(w/2-0.4f),y-1.8f-6.2f,z0+st*(i+0.5f)},PI/2,st-3.2f,5.f,1.0f,1.2f);
}
void Kit::terrain(const std::string& mat,float x0,float z0,float x1,float z1,int n,std::function<float(float,float)> h){
  MeshData& m=L.geometry.part(mat); uint32_t s=(uint32_t)m.v.size(); float dx=(x1-x0)/n,dz=(z1-z0)/n;
  for(int j=0;j<=n;j++)for(int i=0;i<=n;i++){ float x=x0+dx*i,z=z0+dz*j,e=std::min(dx,dz)*0.7f; Vec3 nn=normalize({h(x-e,z)-h(x+e,z),2*e,h(x,z-e)-h(x,z+e)}); Vec3 t=normalize(Vec3{1,0,0}-nn*nn.x);
    m.v.push_back({{x,h(x,z),z},nn,{t.x,t.y,t.z,-1},{x,z}}); }
  for(int j=0;j<n;j++)for(int i=0;i<n;i++){ uint32_t a=s+j*(n+1)+i,b=a+1,c=a+n+1,d=c+1; m.i.insert(m.i.end(),{a,c,b,b,c,d}); }
}
void Kit::prop(const std::string& name,Vec3 p,float yaw,float sc,bool solid){
  float cell=0; if(lowPoly){ Vec3 e=models::propHalfExtents(name); cell=std::max({e.x,e.y,e.z})>2.5f?0.13f:name=="window_arch"?0.12f:0.06f; if(L.id=="menu") cell=std::max({e.x,e.y,e.z})>2.5f||name=="tree"?0.5f:0.02f; }
  L.geometry.append(propModel(name,cell),Mat4::translate(p)*Mat4::rotY(yaw)*Mat4::scale(sc));
  Vec3 h=models::propHalfExtents(name)*sc; if(solid&&h.x>0) blocker(p+Vec3{0,h.y,0},h,yaw);
}
void Kit::torch(Vec3 p,float yaw,float pw){ prop("torch",p,yaw,1,false); PointLight l; l.pos=p+yawDir(yaw)*0.7f+Vec3{0,0.8f,0}; l.intensity=22*pw; l.radius=14*std::sqrt(pw); L.lights.push_back(l); }
void Kit::brazier(Vec3 p,float pw){ prop("brazier",p); PointLight l; l.pos=p+Vec3{0,1.9f,0}; l.intensity=32*pw; l.radius=17*std::sqrt(pw); L.lights.push_back(l); }
void Kit::roundTower(const std::string& mat,Vec3 b,float r,float h,bool roof,bool solid){
  cylinder(mat,b,r*1.08f,r,h,28,solid); cylinder(mat,b+Vec3{0,h-1.6f,0},r,r+0.7f,1.0f,28,false,false); cylinder(mat,b+Vec3{0,h-0.6f,0},r+0.7f,r+0.7f,1.2f,28,false);
  if(roof) cone("roof_tiles",b+Vec3{0,h+0.6f,0},r+1.3f,r*2.3f,28);
  else { int n=std::max(6,(int)(r*2.4f)); for(int i=0;i<n;i++){ float a=2*PI*i/n; box(mat,b+yawDir(a)*(r+0.4f)+Vec3{0,h+1.3f,0},{r*0.28f*PI*0.6f/1.2f,0.75f,0.32f},a,false,0.06f); } }
  for(int i=0;i<4;i++){ float a=i*PI/2+0.4f,y=h*(0.35f+0.13f*i); if(y<h-3) box("window_glow",b+yawDir(a)*(r*1.03f)+Vec3{0,y,0},{0.22f,0.9f,0.12f},a,false); }
}
void Kit::gate(const std::string& id,const std::string& pr,Vec3 p,float yaw){ Dynamic d; d.id=id; d.model=models::makeProp(pr); d.pos=p; d.yaw=yaw; d.colliders.push_back({Shape::Box,p+Vec3{0,4.5f,0},{3.1f,4.5f,0.5f},yaw,false}); L.dynamics.push_back(std::move(d)); }

static float hash2(int x,int y){ uint32_t h=(uint32_t)x*374761393u+(uint32_t)y*668265263u; h=(h^(h>>13))*1274126177u; return ((h^(h>>16))&0xffffff)/16777215.f; }
float noise2(float x,float y){ float fx=std::floor(x),fy=std::floor(y); int ix=(int)fx,iy=(int)fy; float u=smooth(x-fx),v=smooth(y-fy);
  return lerp(lerp(hash2(ix,iy),hash2(ix+1,iy),u),lerp(hash2(ix,iy+1),hash2(ix+1,iy+1),u),v); }
float fbm(float x,float y,int o){ float s=0,a=0.5f; for(int i=0;i<o;i++){ s+=a*noise2(x,y); x=x*2.03f+17.1f; y=y*2.03f+9.7f; a*=0.5f; } return s; }
}
