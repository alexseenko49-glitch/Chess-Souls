#include "geo.h"
#include <map>
#include <unordered_map>
#include <cstring>
#include <tuple>
namespace geo {
static float h3(int x,int y,int z){ uint32_t h=(uint32_t)x*374761393u+(uint32_t)y*668265263u+(uint32_t)z*2147483647u; h=(h^(h>>13))*1274126177u; h^=h>>16; return (h&0xffffff)/16777216.f; }
float noise3(Vec3 p){ int x=(int)std::floor(p.x),y=(int)std::floor(p.y),z=(int)std::floor(p.z); float fx=smooth(p.x-x),fy=smooth(p.y-y),fz=smooth(p.z-z);
  auto L=[&](int dz){ return lerp(lerp(h3(x,y,z+dz),h3(x+1,y,z+dz),fx),lerp(h3(x,y+1,z+dz),h3(x+1,y+1,z+dz),fx),fy); };
  return lerp(L(0),L(1),fz); }
float fbm3(Vec3 p,int o){ float s=0,a=.5f,t=0; for(int i=0;i<o;i++){ s+=a*noise3(p); t+=a; a*=.5f; p=p*2.03f+Vec3{17.1f,3.7f,9.2f}; } return s/t; }
Vec3 v3(const Vec4& t){ return {t.x,t.y,t.z}; }
void tri(MeshData& m,const Vertex& a,const Vertex& b,const Vertex& c){
  Vec3 g=cross(b.pos-a.pos,c.pos-a.pos); if(length(g)<1e-12f) return;
  uint32_t k=(uint32_t)m.v.size(); m.v.push_back(a); m.v.push_back(b); m.v.push_back(c);
  if(dot(g,a.normal+b.normal+c.normal)>=0) m.i.insert(m.i.end(),{k,k+1,k+2}); else m.i.insert(m.i.end(),{k,k+2,k+1}); }
void quad(MeshData& m,const Vertex& a,const Vertex& b,const Vertex& c,const Vertex& d){
  Vec3 g=cross(c.pos-a.pos,d.pos-b.pos); uint32_t k=(uint32_t)m.v.size(); for(auto*p:{&a,&b,&c,&d}) m.v.push_back(*p);
  if(dot(g,a.normal+b.normal+c.normal+d.normal)>=0) m.i.insert(m.i.end(),{k,k+1,k+2,k,k+2,k+3}); else m.i.insert(m.i.end(),{k,k+2,k+1,k,k+3,k+2}); }
void flatQuad(MeshData& m,Vec3 a,Vec3 b,Vec3 c,Vec3 d){ Vec3 n=normalize(cross(b-a,d-a)),u=normalize(b-a),v=cross(n,u);
  auto V=[&](Vec3 p){ return Vertex{p,n,{u.x,u.y,u.z,1},{dot(p-a,u),dot(p-a,v)}}; }; quad(m,V(a),V(b),V(c),V(d)); }

static thread_local int gLight=0; LightBoxes::LightBoxes(){ gLight++; } LightBoxes::~LightBoxes(){ gLight--; }
MeshData box(Vec3 h,float b,bool grain,Vec2 off){ if(gLight&&std::min(h.x,std::min(h.y,h.z))<.026f) b=0;
  MeshData m; float H[3]={h.x,h.y,h.z}; b=std::min(b,std::min(h.x,std::min(h.y,h.z))*.95f); int lg=0; if(H[1]>H[lg])lg=1; if(H[2]>H[lg])lg=2;
  auto uv=[&](float* p,int ax,int s)->Vec2{ float u,v;
    if(grain){ int a=(ax+1)%3,c=(ax+2)%3; if(c==lg) std::swap(a,c); if(ax==lg){ u=p[a]*.35f; v=p[c]; } else { u=p[a]; v=p[c]; } if(ax!=lg) v+=ax*.37f; std::swap(u,v); }
    else if(ax==0){ u=-s*p[2]; v=p[1]; } else if(ax==2){ u=s*p[0]; v=p[1]; } else { u=p[0]; v=-s*p[2]; }
    return {u+off.x,v+off.y}; };
  auto V=[&](float* p,int ax,int s,int uax,int us){ Vertex q; q.pos={p[0],p[1],p[2]}; float n[3]={0,0,0}; n[ax]=(float)s; q.normal={n[0],n[1],n[2]}; q.uv=uv(p,uax,us); return q; };
  if(gLight&&b>1e-6f){ int a=lg,p=(a+1)%3,q=(a+2)%3; for(int s=-1;s<=1;s+=2){ float P[3]; Vertex c[8]; int k=0; P[a]=s*H[a]; const float cx[8]={1,1,0,0,-1,-1,0,0},cy[8]={0,0,1,1,0,0,-1,-1}; for(int i=0;i<8;i++){ static const float sp[8]={0,0,1,-1,0,0,-1,1},sq[8]={-1,1,0,0,1,-1,0,0}; P[p]=cx[i]!=0?cx[i]*H[p]:sp[i]*(H[p]-b); P[q]=cy[i]!=0?cy[i]*H[q]:sq[i]*(H[q]-b); c[k++]=V(P,a,s,a,s); } uint32_t o=(uint32_t)m.v.size(); for(auto&v:c) m.v.push_back(v); for(uint32_t i=1;i+1<8;i++){ if(s>0) m.i.insert(m.i.end(),{o,o+i,o+i+1}); else m.i.insert(m.i.end(),{o,o+i+1,o+i}); } }
    for(int e=0;e<2;e++) for(int s=-1;s<=1;s+=2){ int x=e?q:p,y=e?p:q; Vertex c[4]; int k=0; for(auto [sa,sy]:{std::pair{-1,-1},{1,-1},{1,1},{-1,1}}){ float P[3]; P[x]=s*H[x]; P[a]=sa*H[a]; P[y]=sy*(H[y]-b); c[k++]=V(P,x,s,x,s); } quad(m,c[0],c[1],c[2],c[3]); }
    for(int s1=-1;s1<=1;s1+=2)for(int s2=-1;s2<=1;s2+=2){ float A[3],B[3],C[3],D[3]; A[a]=-H[a];A[p]=s1*H[p];A[q]=s2*(H[q]-b); std::memcpy(B,A,sizeof A);B[a]=H[a]; D[a]=A[a];D[p]=s1*(H[p]-b);D[q]=s2*H[q]; std::memcpy(C,D,sizeof D);C[a]=H[a]; quad(m,V(A,p,s1,p,s1),V(B,p,s1,p,s1),V(C,q,s2,p,s1),V(D,q,s2,p,s1)); }
    return m; }
  for(int a=0;a<3;a++) for(int s=-1;s<=1;s+=2){ int p=(a+1)%3,q=(a+2)%3; Vertex c[4]; int k=0;
    for(auto [su,sv]:{std::pair{-1,-1},{1,-1},{1,1},{-1,1}}){ float P[3]; P[a]=s*H[a]; P[p]=su*(H[p]-b); P[q]=sv*(H[q]-b); c[k++]=V(P,a,s,a,s); }
    quad(m,c[0],c[1],c[2],c[3]); }
  if(b>1e-6f){
    for(int a=0;a<3;a++) for(int s1=-1;s1<=1;s1+=2) for(int s2=-1;s2<=1;s2+=2){ int p=(a+1)%3,q=(a+2)%3; float A[3],B[3],C[3],D[3];
      A[a]=-(H[a]-b);A[p]=s1*H[p];A[q]=s2*(H[q]-b); std::memcpy(B,A,sizeof A);B[a]=H[a]-b; D[a]=A[a];D[p]=s1*(H[p]-b);D[q]=s2*H[q]; std::memcpy(C,D,sizeof D);C[a]=H[a]-b;
      quad(m,V(A,p,s1,p,s1),V(B,p,s1,p,s1),V(C,q,s2,p,s1),V(D,q,s2,p,s1)); }
    for(int x=-1;x<=1;x+=2)for(int y=-1;y<=1;y+=2)for(int z=-1;z<=1;z+=2){ float A[3]={x*H[0],y*(H[1]-b),z*(H[2]-b)},B[3]={x*(H[0]-b),y*H[1],z*(H[2]-b)},C[3]={x*(H[0]-b),y*(H[1]-b),z*H[2]};
      tri(m,V(A,0,x,0,x),V(B,1,y,0,x),V(C,2,z,0,x)); } }
  return m; }

// ------------------------------------------------------------------ paths
Path& Path::m(float r,float y){ p.push_back({r,y}); corner.push_back(true); return *this; }
Path& Path::l(float r,float y){ return m(r,y); }
Path& Path::q(float cr,float cy,float r,float y){ Pt a=p.back(); for(int i=1;i<=steps;i++){ float t=(float)i/steps,u=1-t; p.push_back({u*u*a.r+2*u*t*cr+t*t*r,u*u*a.y+2*u*t*cy+t*t*y}); corner.push_back(i==steps); } return *this; }
Path& Path::c(float ar,float ay,float br,float by,float r,float y){ Pt a=p.back(); for(int i=1;i<=steps*3/2;i++){ float t=(float)i/(steps*3/2),u=1-t;
  p.push_back({u*u*u*a.r+3*u*u*t*ar+3*u*t*t*br+t*t*t*r,u*u*u*a.y+3*u*u*t*ay+3*u*t*t*by+t*t*t*y}); corner.push_back(i==steps*3/2); } return *this; }
Path& Path::arc(float cr,float cy,float rad,float a0,float a1){ int n=std::max(3,(int)(std::fabs(a1-a0)/180*steps*2)); for(int i=0;i<=n;i++){ float a=radians(lerp(a0,a1,(float)i/n)); Pt q{cr+rad*std::cos(a),cy+rad*std::sin(a)};
  if(i==0&&!p.empty()&&std::hypot(q.r-p.back().r,q.y-p.back().y)<1e-5f) continue; p.push_back({std::max(0.f,q.r),q.y}); corner.push_back(i==0||i==n); } return *this; }
Path& Path::scale(float a,float b){ for(auto&q:p){q.r*=a;q.y*=b;} return *this; }
std::vector<Pt> Path::build(float fil,float tol) const {
  std::vector<Pt> o; int n=(int)p.size();
  for(int i=0;i<n;i++){ if(i==0||i==n-1||!corner[i]||fil<=0){ o.push_back(p[i]); continue; }
    Pt a=p[i-1],b=p[i],c=p[i+1]; float la=std::hypot(a.r-b.r,a.y-b.y),lc=std::hypot(c.r-b.r,c.y-b.y); if(la<1e-6f||lc<1e-6f) continue;
    float cs=((b.r-a.r)*(c.r-b.r)+(b.y-a.y)*(c.y-b.y))/(la*lc); if(cs>.94f){ o.push_back(b); continue; }
    float da=std::min(fil,la*.45f),dc=std::min(fil,lc*.45f); Pt s{b.r+(a.r-b.r)*da/la,b.y+(a.y-b.y)*da/la},e{b.r+(c.r-b.r)*dc/lc,b.y+(c.y-b.y)*dc/lc};
    for(int k=0;k<=4;k++){ float t=k/4.f,u=1-t; o.push_back({u*u*s.r+2*u*t*b.r+t*t*e.r,u*u*s.y+2*u*t*b.y+t*t*e.y}); } }
  // Douglas-Peucker
  if(tol>0&&o.size()>3){ std::vector<char> keep(o.size(),0); keep[0]=keep.back()=1;
    std::function<void(int,int)> dp=[&](int a,int b){ if(b-a<2) return; float dx=o[b].r-o[a].r,dy=o[b].y-o[a].y,L=std::hypot(dx,dy),best=-1; int bi=a;
      for(int i=a+1;i<b;i++){ float d=L>1e-6f?std::fabs((o[i].r-o[a].r)*dy-(o[i].y-o[a].y)*dx)/L:std::hypot(o[i].r-o[a].r,o[i].y-o[a].y); if(d>best){best=d;bi=i;} }
      if(best>tol){ keep[bi]=1; dp(a,bi); dp(bi,b); } }; dp(0,(int)o.size()-1);
    std::vector<Pt> k; for(size_t i=0;i<o.size();i++) if(keep[i]) k.push_back(o[i]); o=k; }
  return o; }

MeshData lathe(const std::vector<Pt>& in,int segs,bool closed,float a0,float a1){
  std::vector<Pt> p; for(auto&q:in) if(p.empty()||std::hypot(q.r-p.back().r,q.y-p.back().y)>1e-6f) p.push_back(q);
  int n=(int)p.size(); if(closed&&std::hypot(p[0].r-p[n-1].r,p[0].y-p[n-1].y)<1e-6f){ p.pop_back(); n--; }
  MeshData m; if(n<2) return m; int ne=closed?n:n-1; std::vector<Pt> en(ne); std::vector<float> el(ne),arc(ne+1,0.f); float rm=0,wl=0;
  for(int e=0;e<ne;e++){ Pt a=p[e],b=p[(e+1)%n]; float dr=b.r-a.r,dy=b.y-a.y,l=std::hypot(dr,dy); el[e]=l; en[e]={dy/l,-dr/l}; arc[e+1]=arc[e]+l; rm+=l*(a.r+b.r)*.5f; wl+=l; }
  float R=std::max(rm/wl*1.15f,1e-3f);
  auto nrm=[&](int e,int end)->Pt{ int o=end?e+1:e-1; if(closed) o=(o+ne)%ne; if(o<0||o>=ne) return en[e]; float d=en[e].r*en[o].r+en[e].y*en[o].y; if(d<.72f) return en[e];
    float we=el[e],wo=el[o]; Pt s{en[e].r*we+en[o].r*wo,en[e].y*we+en[o].y*wo}; float l=std::hypot(s.r,s.y); return {s.r/l,s.y/l}; };
  for(int e=0;e<ne;e++){ Pt A=p[e],Bp=p[(e+1)%n],na=nrm(e,0),nb=nrm(e,1); if(A.r<1e-5f)na={0,na.y<0?-1.f:1.f}; if(Bp.r<1e-5f)nb={0,nb.y<0?-1.f:1.f};
    uint32_t base=(uint32_t)m.v.size();
    for(int j=0;j<=segs;j++){ float a=a0+(a1-a0)*j/segs,s=std::sin(a),c=std::cos(a); if(j==segs&&a1-a0>6.28f){s=std::sin(a0);c=std::cos(a0);}
      for(int k=0;k<2;k++){ Pt q=k?Bp:A,nn=k?nb:na; Vertex v; v.pos={q.r*s,q.y,q.r*c}; v.normal={nn.r*s,nn.y,nn.r*c}; v.uv={(a-a0)*R,arc[e+k]}; v.tangent={c,0,-s,1}; m.v.push_back(v); } }
    for(int j=0;j<segs;j++){ uint32_t a=base+j*2,b=a+2; if(A.r>1e-5f) m.i.insert(m.i.end(),{a,b,b+1}); if(Bp.r>1e-5f){ if(A.r>1e-5f) m.i.insert(m.i.end(),{a,b+1,a+1}); else m.i.insert(m.i.end(),{a,b+1,a+1}); } } }
  return m; }

MeshData tube(const std::vector<Vec3>& P,const std::vector<float>& R,int segs,bool caps,float fl){
  MeshData m; int n=(int)P.size(); if(n<2) return m; Vec3 t0=normalize(P[1]-P[0]); Vec3 u=std::fabs(t0.y)<.9f?normalize(cross(Vec3{0,1,0},t0)):normalize(cross(Vec3{0,0,1},t0)); float len=0; float Rm=0; for(float r:R)Rm+=r; Rm/=R.size();
  for(int i=0;i<n;i++){ Vec3 t=normalize(P[std::min(i+1,n-1)]-P[std::max(i-1,0)]); u=normalize(u-t*dot(u,t)); Vec3 w=cross(t,u); if(i) len+=length(P[i]-P[i-1]); float r=R[std::min(i,(int)R.size()-1)];
    float dr=(R[std::min(i+1,(int)R.size()-1)]-R[std::min(std::max(i-1,0),(int)R.size()-1)])/std::max(1e-5f,length(P[std::min(i+1,n-1)]-P[std::max(i-1,0)]));
    for(int j=0;j<=segs;j++){ float a=2*PI*j/segs,c=std::cos(a),s=std::sin(a); Vertex v; v.pos=P[i]+(u*c+w*(s*fl))*r; v.normal=normalize(u*(c*fl)+w*s-t*dr); v.uv={a*Rm,len}; m.v.push_back(v); } }
  int k=segs+1; for(int i=0;i+1<n;i++)for(int j=0;j<segs;j++){ uint32_t a=i*k+j,b=a+k; m.i.insert(m.i.end(),{a,a+1,b+1,a,b+1,b}); }
  if(caps) for(int e=0;e<2;e++){ int i=e?n-1:0; Vec3 nn=normalize(e?P[n-1]-P[n-2]:P[0]-P[1]); uint32_t c0=(uint32_t)m.v.size(); Vertex c; c.pos=P[i]; c.normal=nn; c.uv={0,0}; m.v.push_back(c);
    for(int j=0;j<=segs;j++){ Vertex v=m.v[i*k+j]; Vec3 d=v.pos-P[i]; v.normal=nn; float a=2*PI*j/segs; v.uv={length(d)*std::cos(a),length(d)*std::sin(a)}; m.v.push_back(v); }
    for(int j=0;j<segs;j++){ if(e) m.i.insert(m.i.end(),{c0,c0+1+j,c0+2+j}); else m.i.insert(m.i.end(),{c0,c0+2+j,c0+1+j}); } }
  return m; }

static float cr2(Vec2 a,Vec2 b){return a.x*b.y-a.y*b.x;}
static std::vector<int> earclip(const std::vector<Vec2>& p){ std::vector<int> id,o; for(int i=0;i<(int)p.size();i++) id.push_back(i); int guard=0;
  while(id.size()>3&&guard++<10000){ bool ok=false; int n=(int)id.size();
    for(int i=0;i<n;i++){ int a=id[(i+n-1)%n],b=id[i],c=id[(i+1)%n]; if(cr2(p[b]-p[a],p[c]-p[b])<=1e-12f) continue; bool in=false;
      for(int k:id) if(k!=a&&k!=b&&k!=c&&cr2(p[b]-p[a],p[k]-p[a])>=-1e-12f&&cr2(p[c]-p[b],p[k]-p[b])>=-1e-12f&&cr2(p[a]-p[c],p[k]-p[c])>=-1e-12f){in=true;break;}
      if(in) continue; o.insert(o.end(),{a,b,c}); id.erase(id.begin()+i); ok=true; break; }
    if(!ok){ id.erase(id.begin()); } }
  if(id.size()==3) o.insert(o.end(),{id[0],id[1],id[2]}); return o; }
MeshData prism(std::vector<Vec2> p,float hd,float bv){
  MeshData m; int n=(int)p.size(); float ar=0; for(int i=0;i<n;i++) ar+=cr2(p[i],p[(i+1)%n]); if(ar<0) std::reverse(p.begin(),p.end());
  std::vector<Vec2> in(n),en(n); for(int i=0;i<n;i++){ Vec2 d=p[(i+1)%n]-p[i]; float l=std::hypot(d.x,d.y); en[i]={d.y/l,-d.x/l}; }
  for(int i=0;i<n;i++){ Vec2 a=en[(i+n-1)%n],b=en[i]; float k=1+a.x*b.x+a.y*b.y; Vec2 off=(a+b)*(1/std::max(k,.25f)); in[i]=p[i]-off*bv; }
  auto V=[&](Vec2 q,float z,Vec3 nn,Vec2 uv){ Vertex v; v.pos={q.x,q.y,z}; v.normal=nn; v.uv=uv; return v; };
  auto ears=earclip(in); for(int s=-1;s<=1;s+=2) for(size_t k=0;k<ears.size();k+=3){ Vertex t[3]; for(int j=0;j<3;j++){ Vec2 q=in[ears[k+j]]; t[j]=V(q,s*hd,{0,0,(float)s},{s*q.x,q.y}); } tri(m,t[0],t[1],t[2]); }
  float al=0; std::vector<char> hard(n); for(int i=0;i<n;i++){ Vec2 a=en[(i+n-1)%n],b=en[i]; hard[i]=(a.x*b.x+a.y*b.y)<.8f; }
  auto vn=[&](int i,int e){ if(hard[i]) return Vec3{en[e].x,en[e].y,0}; Vec2 a=en[(i+n-1)%n]+en[i]; return normalize(Vec3{a.x,a.y,0}); };
  for(int i=0;i<n;i++){ int j=(i+1)%n; Vec2 d=p[j]-p[i]; float l=std::hypot(d.x,d.y); Vec3 na=vn(i,i),nb=vn(j,i); float z=hd-bv;
    quad(m,V(p[i],z,na,{z,al}),V(p[i],-z,na,{-z,al}),V(p[j],-z,nb,{-z,al+l}),V(p[j],z,nb,{z,al+l}));
    if(bv>0) for(int s=-1;s<=1;s+=2){ Vec3 f{0,0,(float)s}; quad(m,V(p[i],s*z,na,{s*p[i].x,p[i].y}),V(p[j],s*z,nb,{s*p[j].x,p[j].y}),V(in[j],s*hd,f,{s*in[j].x,in[j].y}),V(in[i],s*hd,f,{s*in[i].x,in[i].y})); }
    al+=l; }
  return m; }
MeshData sphere(float r,int segs,int rings){ std::vector<Pt> p; for(int i=0;i<=rings;i++){ float a=PI*i/rings-PI/2; p.push_back({i==0||i==rings?0:r*std::cos(a),r*std::sin(a)}); } return lathe(p,segs); }
MeshData cylinder(float r0,float r1,float h,int segs,float b){ Path p; p.m(0,0).l(r0,0).l(r1,h).l(0,h); return lathe(p.build(b,b*.05f),segs); }
MeshData torus(float R,float r,int segs,int sides){ std::vector<Pt> p; for(int i=0;i<sides;i++){ float a=2*PI*i/sides; p.push_back({R+r*std::cos(a),r*std::sin(a)}); } return lathe(p,segs,true); }

static MeshData cubeSphere(int res,const std::function<Vec3(Vec3)>& f){ MeshData m;
  for(int a=0;a<3;a++)for(int s=-1;s<=1;s+=2){ uint32_t b=(uint32_t)m.v.size();
    for(int j=0;j<=res;j++)for(int i=0;i<=res;i++){ float u=std::tan((2.f*i/res-1)*PI/4),v=std::tan((2.f*j/res-1)*PI/4); float p[3]; p[a]=(float)s; p[(a+1)%3]=u*s; p[(a+2)%3]=v; Vec3 d=normalize({p[0],p[1],p[2]});
      Vertex q; q.pos=f(d); q.normal=d; float P[3]={q.pos.x,q.pos.y,q.pos.z}; q.uv=a==1?Vec2{P[0],P[2]}:a==0?Vec2{P[2]*-s,P[1]}:Vec2{P[0]*s,P[1]}; m.v.push_back(q); }
    for(int j=0;j<res;j++)for(int i=0;i<res;i++){ uint32_t k=b+j*(res+1)+i; m.i.insert(m.i.end(),{k,k+1,k+res+2,k,k+res+2,k+res+1}); } }
  return m; }
MeshData rock(Vec3 h,uint32_t seed,int res,int facets,float rough){ Rng r(seed); std::vector<Vec4> pl; for(int i=0;i<facets;i++){ float z=r.r(-1,1),a=r.r(0,2*PI),s=std::sqrt(1-z*z); pl.push_back({s*std::cos(a),z,s*std::sin(a),r.r(.62f,.95f)}); }
  Vec3 o{r.r(0,50),r.r(0,50),r.r(0,50)};
  auto f=[&](Vec3 d){ float R=1.02f; for(auto&p:pl){ float k=p.x*d.x+p.y*d.y+p.z*d.z; if(k>.05f){ float q=p.w/k; float e=clampf(.5f+.5f*(R-q)/.045f,0,1); R=lerp(R,q,e)-.045f*e*(1-e); } }
    R*=1+rough*(fbm3(d*3.f+o,3)-.5f)+rough*.35f*(noise3(d*13.f+o)-.5f); return Vec3{d.x*R*h.x,d.y*R*h.y,d.z*R*h.z}; };
  MeshData m=cubeSphere(res,f);
  for(auto&v:m.v){ Vec3 d=v.normal,u=normalize(std::fabs(d.y)<.9f?cross({0,1,0},d):cross({1,0,0},d)),w=cross(d,u); float e=.6f/res; v.normal=normalize(cross(f(normalize(d+u*e))-f(normalize(d-u*e)),f(normalize(d+w*e))-f(normalize(d-w*e)))); }
  return m; }

void warp(MeshData& m,const std::function<Vec3(Vec3)>& f){ const float e=5e-4f;
  for(auto&v:m.v){ Vec3 n=v.normal,u=normalize(std::fabs(n.y)<.9f?cross({0,1,0},n):cross({1,0,0},n)),w=cross(n,u),p=v.pos;
    Vec3 du=f(p+u*e)-f(p-u*e),dw=f(p+w*e)-f(p-w*e); Vec3 c=cross(du,dw); v.pos=f(p); if(length(c)>1e-12f) v.normal=normalize(c); } }
MeshData subdivide(const MeshData& in,float L){ MeshData m=in; for(int it=0;it<8;it++){ MeshData o; o.v=m.v; bool any=false; std::unordered_map<uint64_t,uint32_t> mid;
    auto len=[&](uint32_t a,uint32_t b){return length(m.v[a].pos-m.v[b].pos);};
    auto M=[&](uint32_t a,uint32_t b){ uint64_t k=((uint64_t)std::min(a,b)<<32)|std::max(a,b); auto f=mid.find(k); if(f!=mid.end()) return f->second; Vertex q=m.v[a],r=m.v[b]; q.pos=(q.pos+r.pos)*.5f; q.normal=normalize(q.normal+r.normal); q.uv=(q.uv+r.uv)*.5f; uint32_t id=(uint32_t)o.v.size(); o.v.push_back(q); mid[k]=id; return id; };
    for(size_t t=0;t<m.i.size();t+=3){ uint32_t a=m.i[t],b=m.i[t+1],c=m.i[t+2]; bool x=len(a,b)>L,y=len(b,c)>L,z=len(c,a)>L; if(!x&&!y&&!z){ o.i.insert(o.i.end(),{a,b,c}); continue; } any=true;
      uint32_t p=x?M(a,b):0,q=y?M(b,c):0,r=z?M(c,a):0;
      if(x&&y&&z) o.i.insert(o.i.end(),{a,p,r,p,b,q,r,q,c,p,q,r}); else if(x&&y) o.i.insert(o.i.end(),{p,b,q,a,p,q,a,q,c}); else if(y&&z) o.i.insert(o.i.end(),{q,c,r,b,q,r,b,r,a}); else if(z&&x) o.i.insert(o.i.end(),{r,a,p,c,r,p,c,p,b});
      else if(x) o.i.insert(o.i.end(),{a,p,c,p,b,c}); else if(y) o.i.insert(o.i.end(),{b,q,a,q,c,a}); else o.i.insert(o.i.end(),{c,r,b,r,a,b}); }
    m=std::move(o); if(!any) break; } return m; }

MeshData clip(const MeshData& in,Vec3 n,float d,std::vector<Vec3>* cap){ MeshData o; std::vector<int> mp(in.v.size(),-1);
  auto keep=[&](uint32_t k){ if(mp[k]<0){ mp[k]=(int)o.v.size(); o.v.push_back(in.v[k]); } return (uint32_t)mp[k]; };
  for(size_t t=0;t<in.i.size();t+=3){ uint32_t id[3]={in.i[t],in.i[t+1],in.i[t+2]}; float s[3]; int c=0; for(int k=0;k<3;k++){ s[k]=dot(n,in.v[id[k]].pos)-d; c+=s[k]<=0; } if(!c) continue;
    if(c==3){ for(int k=0;k<3;k++) o.i.push_back(keep(id[k])); continue; }
    uint32_t poly[4]; int pn=0; for(int k=0;k<3;k++){ int j=(k+1)%3; if(s[k]<=0) poly[pn++]=keep(id[k]);
      if((s[k]<=0)!=(s[j]<=0)){ float t=s[k]/(s[k]-s[j]); Vertex a=in.v[id[k]],b=in.v[id[j]],q=a; q.pos=lerp(a.pos,b.pos,t); q.normal=normalize(lerp(a.normal,b.normal,t)); q.uv=a.uv+(b.uv-a.uv)*t; poly[pn++]=(uint32_t)o.v.size(); o.v.push_back(q); if(cap) cap->push_back(q.pos); } }
    for(int k=2;k<pn;k++) o.i.insert(o.i.end(),{poly[0],poly[k-1],poly[k]}); }
  return o; }
void capPoly(MeshData& m,std::vector<Vec3> p,Vec3 n){ if(p.size()<3) return; Vec3 c{}; for(auto&q:p) c+=q; c=c/(float)p.size(); Vec3 u=normalize(std::fabs(n.y)<.9f?cross({0,1,0},n):cross({1,0,0},n)),w=cross(n,u);
  std::sort(p.begin(),p.end(),[&](Vec3 a,Vec3 b){ return std::atan2(dot(a-c,w),dot(a-c,u))<std::atan2(dot(b-c,w),dot(b-c,u)); });
  auto V=[&](Vec3 q){ Vertex v; v.pos=q; v.normal=n; v.uv={dot(q,u),dot(q,w)}; return v; };
  uint32_t b=(uint32_t)m.v.size(); m.v.push_back(V(c)); for(auto&q:p) m.v.push_back(V(q)); uint32_t k=(uint32_t)p.size(); for(uint32_t i=0;i<k;i++){ uint32_t x=b+1+i,y=b+1+(i+1)%k; if(length(cross(m.v[x].pos-c,m.v[y].pos-c))>1e-12f) m.i.insert(m.i.end(),{b,x,y}); } }
MeshData clipCapped(const MeshData& in,Vec3 n,float d){ std::vector<Vec3> c; auto m=clip(in,n,d,&c); capPoly(m,c,n); return m; }

// ------------------------------------------------------------------ naive surface nets + projection onto the surface
MeshData isosurface(const std::function<float(Vec3)>& f,Vec3 lo,Vec3 hi,float h){ int nx=(int)std::ceil((hi.x-lo.x)/h)+1,ny=(int)std::ceil((hi.y-lo.y)/h)+1,nz=(int)std::ceil((hi.z-lo.z)/h)+1;
  std::vector<float> g((size_t)nx*ny*nz); auto I=[&](int x,int y,int z){return ((size_t)z*ny+y)*nx+x;}; auto P=[&](int x,int y,int z){return Vec3{lo.x+x*h,lo.y+y*h,lo.z+z*h};};
  const int S=4; // coarse skip: distance bound lets us fill far blocks cheaply
  for(int z=0;z<nz;z+=S)for(int y=0;y<ny;y+=S)for(int x=0;x<nx;x+=S){ float c=f(P(x,y,z)+Vec3{1,1,1}*(h*(S-1)*.5f)); bool far=std::fabs(c)>h*S*1.8f;
    for(int k=z;k<std::min(z+S,nz);k++)for(int j=y;j<std::min(y+S,ny);j++)for(int i=x;i<std::min(x+S,nx);i++) g[I(i,j,k)]=far?c:f(P(i,j,k)); }
  MeshData m; std::vector<int> id(g.size(),-1);
  auto grad=[&](Vec3 p,float e){ return Vec3{f({p.x+e,p.y,p.z})-f({p.x-e,p.y,p.z}),f({p.x,p.y+e,p.z})-f({p.x,p.y-e,p.z}),f({p.x,p.y,p.z+e})-f({p.x,p.y,p.z-e})}*(.5f/e); };
  for(int z=0;z+1<nz;z++)for(int y=0;y+1<ny;y++)for(int x=0;x+1<nx;x++){ float c[8]; int in=0; for(int k=0;k<8;k++){ c[k]=g[I(x+(k&1),y+((k>>1)&1),z+(k>>2))]; in+=c[k]<0; } if(!in||in==8) continue; Vec3 s{}; int n=0;
    for(int a=0;a<8;a++)for(int b:{1,2,4}) if(!(a&b)){ int e=a|b; if((c[a]<0)!=(c[e]<0)){ float t=c[a]/(c[a]-c[e]); Vec3 pa{(float)(a&1),(float)((a>>1)&1),(float)(a>>2)},pb{(float)(e&1),(float)((e>>1)&1),(float)(e>>2)}; s+=lerp(pa,pb,t); n++; } }
    Vertex v; v.pos=P(x,y,z)+s*(h/n); Vec3 c0=v.pos; for(int it=0;it<3;it++){ Vec3 q=grad(v.pos,h*.2f); float l=dot(q,q); if(l>1e-6f) v.pos-=q*(f(v.pos)/l); } if(length(v.pos-c0)>h*.9f) v.pos=c0;
    v.normal=normalize(grad(v.pos,h*.35f)); v.uv={std::atan2(v.pos.x,v.pos.z)*.2f,v.pos.y}; id[I(x,y,z)]=(int)m.v.size(); m.v.push_back(v); }
  auto Q=[&](int a,int b,int c,int d,bool flip){ if(a<0||b<0||c<0||d<0) return; uint32_t A=a,B=b,C=c,D=d; if(flip) std::swap(B,D);
    if(length(m.v[A].pos-m.v[C].pos)<=length(m.v[B].pos-m.v[D].pos)) m.i.insert(m.i.end(),{A,B,C,A,C,D}); else m.i.insert(m.i.end(),{A,B,D,B,C,D}); };
  for(int z=1;z+1<nz;z++)for(int y=1;y+1<ny;y++)for(int x=1;x+1<nx;x++){ bool s=g[I(x,y,z)]<0;
    if(s!=(g[I(x+1,y,z)]<0)) Q(id[I(x,y-1,z-1)],id[I(x,y,z-1)],id[I(x,y,z)],id[I(x,y-1,z)],!s);
    if(s!=(g[I(x,y+1,z)]<0)) Q(id[I(x-1,y,z-1)],id[I(x-1,y,z)],id[I(x,y,z)],id[I(x,y,z-1)],!s);
    if(s!=(g[I(x,y,z+1)]<0)) Q(id[I(x-1,y-1,z)],id[I(x,y-1,z)],id[I(x,y,z)],id[I(x-1,y,z)],!s); }
  return m; }

void smoothNormals(MeshData& m,float ang){ float cs=std::cos(radians(ang)); struct K{ int x,y,z; bool operator<(const K&o)const{return std::tie(x,y,z)<std::tie(o.x,o.y,o.z);} }; std::map<K,std::vector<int>> at; size_t nt=m.i.size()/3; std::vector<Vec3> fn(nt); MeshData o;
  auto key=[](Vec3 p){ return K{(int)std::lround(p.x*20000),(int)std::lround(p.y*20000),(int)std::lround(p.z*20000)}; };
  for(size_t t=0;t<nt;t++){ Vec3 a=m.v[m.i[t*3]].pos,b=m.v[m.i[t*3+1]].pos,c=m.v[m.i[t*3+2]].pos; fn[t]=cross(b-a,c-a); for(int k=0;k<3;k++) at[key(m.v[m.i[t*3+k]].pos)].push_back((int)t); }
  for(size_t t=0;t<nt;t++){ Vec3 n0=normalize(fn[t]); for(int k=0;k<3;k++){ Vertex v=m.v[m.i[t*3+k]]; Vec3 s{}; for(int q:at[key(v.pos)]) if(dot(normalize(fn[q]),n0)>=cs) s+=fn[q]; v.normal=normalize(s); o.i.push_back((uint32_t)o.v.size()); o.v.push_back(v); } }
  m=std::move(o); }
void tangents(MeshData& m){ std::vector<Vec3> T(m.v.size()),Bt(m.v.size()); for(size_t t=0;t+2<m.i.size();t+=3){ auto&a=m.v[m.i[t]];auto&b=m.v[m.i[t+1]];auto&c=m.v[m.i[t+2]]; Vec3 e1=b.pos-a.pos,e2=c.pos-a.pos; Vec2 d1=b.uv-a.uv,d2=c.uv-a.uv; float det=d1.x*d2.y-d2.x*d1.y; if(std::fabs(det)<1e-14f) continue; float r=(det>0?1.f:-1.f); Vec3 t1=(e1*d2.y-e2*d1.y)*r,b1=(e2*d1.x-e1*d2.x)*r; for(int k=0;k<3;k++){ T[m.i[t+k]]+=t1; Bt[m.i[t+k]]+=b1; } }
  for(size_t i=0;i<m.v.size();i++){ Vec3 n=m.v[i].normal; if(length(n)<.5f) n=m.v[i].normal={0,1,0}; Vec3 t=T[i]-n*dot(n,T[i]); if(length(t)<1e-12f) t=std::fabs(n.y)<.9f?cross({0,1,0},n):cross({1,0,0},n); t=normalize(t); m.v[i].tangent={t.x,t.y,t.z,dot(cross(n,t),Bt[i])<0?-1.f:1.f}; } }
void tangents(ModelData& m){ for(auto&p:m.parts) tangents(p.mesh); }
float minY(const ModelData& m){ float r=1e9f; for(auto&p:m.parts)for(auto&v:p.mesh.v) r=std::min(r,v.pos.y); return r; }
float maxY(const ModelData& m){ float r=-1e9f; for(auto&p:m.parts)for(auto&v:p.mesh.v) r=std::max(r,v.pos.y); return r; }
int triangles(const ModelData& m){ size_t n=0; for(auto&p:m.parts) n+=p.mesh.i.size()/3; return (int)n; }
void B::box(const char* mat,Vec3 c,Vec3 h,float bv,const Mat4& r){ std::string s=mat; bool g=s=="wood"||s=="planks"||s=="bark"; Vec2 off{}; if(g){ off={noise3(c*7.3f)*3.f,noise3(c*5.1f+Vec3{3,3,3})*3.f}; } md.part(mat).append(geo::box(h,bv,g,off),Mat4::translate(c)*r); }
void B::beam(const char* mat,Vec3 a,Vec3 b,float w,float d,float bv,float roll){ Vec3 y=normalize(b-a),x=std::fabs(y.y)>.99f?Vec3{1,0,0}:normalize(cross(y,{0,0,1})); if(length(x)<.5f) x=normalize(cross(y,{0,1,0})); Vec3 z=cross(x,y); x=cross(y,z);
  if(roll!=0){ Vec3 nx=x*std::cos(roll)+z*std::sin(roll); x=nx; z=cross(x,y); } Mat4 t; t.m[0]=x.x;t.m[1]=x.y;t.m[2]=x.z;t.m[4]=y.x;t.m[5]=y.y;t.m[6]=y.z;t.m[8]=z.x;t.m[9]=z.y;t.m[10]=z.z; box(mat,(a+b)*.5f,{w*.5f,length(b-a)*.5f,d*.5f},bv,t); }
}
