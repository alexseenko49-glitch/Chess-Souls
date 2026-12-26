#include "models.h"
#include "geo.h"
#include <mutex>
#include <map>
using namespace geo;
namespace models {
std::vector<Pt> pawnProfile(int detail);   // pieces.cpp
namespace {
struct Sec { float y,w,t; };            // half width (edge), half thickness
// Blade with a flat fuller between two ground bevels. Edge ring: (-w,0) (-fw,t) (fw,t) (w,0) (fw,-t) (-fw,-t)
MeshData blade(const std::vector<Sec>& s,float flat,float groove=0){ MeshData m; auto ring=[&](const Sec& q){ float f=q.w*flat; return std::vector<Vec3>{{-q.w,q.y,0},{-f,q.y,q.t},{0,q.y,q.t*(1-groove)},{f,q.y,q.t},{q.w,q.y,0},{f,q.y,-q.t},{0,q.y,-q.t*(1-groove)},{-f,q.y,-q.t}}; };
  for(size_t i=0;i+1<s.size();i++){ auto a=ring(s[i]),b=ring(s[i+1]); for(int k=0;k<8;k++){ int j=(k+1)%8; Vec3 q[4]={a[k],a[j],b[j],b[k]}; Vec3 n=cross(q[2]-q[0],q[3]-q[1]); Vec3 mid=(q[0]+q[1]+q[2]+q[3])*.25f; mid.y=0; if(length(n)<1e-10f) continue; n=normalize(n); if(dot(n,mid)<0) n=-n; Vertex v[4]; for(int c=0;c<4;c++){ v[c].pos=q[c]; v[c].normal=n; v[c].uv={q[c].x,q[c].y}; } quad(m,v[0],v[1],v[2],v[3]); } }
  auto cap=[&](const Sec& q,float ny){ auto r=ring(q); if(q.w<1e-3f) return; capPoly(m,r,{0,ny,0}); }; cap(s.front(),-1); cap(s.back(),1); return m; }
void roughen(MeshData& m,float amp,float freq,float edge=.03f){ m=subdivide(m,edge); for(auto&v:m.v){ Vec3 p=v.pos; float n=fbm3(p*freq,3)-.5f; v.pos+=Vec3{noise3(p*freq*1.3f+Vec3{9,2,4})-.5f,(noise3(p*freq+Vec3{1,7,2})-.5f)*.5f,noise3(p*freq*1.7f)-.5f}*amp+normalize(Vec3{p.x,0,p.z})*(n*amp); } smoothNormals(m,32); }
void grip(ModelData& md,float y0,float y1,float r,const char* mat){ std::vector<Pt> p; int n=11; p.push_back({0,y0}); for(int i=0;i<n;i++){ float a=(float)i/n,b=(i+.85f)/n; float w=r*(1+.12f*std::sin(PI*(a+.5f/n))); p.push_back({w*.93f,lerp(y0,y1,a)}); p.push_back({w*1.05f,lerp(y0,y1,(a+b)/2)}); p.push_back({w*.93f,lerp(y0,y1,b)}); } p.push_back({0,y1}); MeshData m=lathe(p,14); for(auto&v:m.v){ v.pos.z*=.8f; } md.part(mat).append(m,{}); }
void sword(ModelData& md,const char* bl,const char* fit,const char* grp,float len,float w,bool fancy){
  B b(md); grip(md,-.10f,.115f,.0165f,grp);
  md.part(bl).append(blade({{.13f,w*.92f,.0075f},{.17f,w,.0075f},{len*.62f,w*.86f,.0065f},{len*.88f,w*.66f,.005f},{len*.96f,w*.36f,.0035f},{len,.0005f,.0005f}},.42f,.45f),{});
  // guard: curved bar with flared ends
  std::vector<Vec3> g; std::vector<float> gr; for(int i=0;i<=12;i++){ float t=i/6.f-1; g.push_back({t*w*3.3f,.128f+.018f*t*t,0}); gr.push_back(.0095f+.006f*std::pow(std::fabs(t),4.f)); } md.part(fit).append(tube(g,gr,10),{});
  b.box(fit,{0,.128f,0},{w*.75f,.017f,.0165f},.005f);
  Path p; p.steps=5; p.m(0,-.158f).c(.02f,-.158f,.030f,-.145f,.030f,-.130f).c(.030f,-.115f,.018f,-.110f,.0165f,-.100f).l(0,-.098f); md.part(fit).append(lathe(p.build(.002f,.0004f),20),{});
  if(fancy){ md.part("gold").append(torus(.0165f,.0045f,18,6),T(0,-.098f,0)); md.part("gold").append(torus(.0175f,.0045f,18,6),T(0,.108f,0)); for(float x:{-1.f,1.f}) md.part("gold").append(sphere(.017f,14,8),T(x*w*3.35f,.147f,0)); md.part("gold").append(cylinder(.014f,.010f,.006f,18,.002f),T(0,.128f,.016f)*Mat4::rotX(PI/2)); md.part("gold").append(cylinder(.014f,.010f,.006f,18,.002f),T(0,.128f,-.016f)*Mat4::rotX(-PI/2)); } }
ModelData item(const std::string& n){ ModelData md; B b(md);
  if(n=="broken_sword"){
    MeshData bl=blade({{.12f,.052f,.017f},{.18f,.058f,.017f},{.80f,.050f,.015f},{.95f,.048f,.014f}},.45f,.3f);
    MeshData L=clipCapped(bl,{1,0,0},.004f),R=clipCapped(bl,{-1,0,0},-.004f); L=clipCapped(L,normalize(Vec3{-.75f,1,.15f}),.655f); R=clipCapped(R,normalize(Vec3{.95f,1,-.2f}),.470f); L.append(R,{});
    roughen(L,.0085f,24,.032f); md.part("stone_rough").append(L,{});
    MeshData g=box({.135f,.024f,.027f},.008f); g=clipCapped(g,normalize(Vec3{1,.55f,.2f}),.112f); roughen(g,.008f,22,.035f); md.part("stone_rough").append(g,T(0,.112f,0)); MeshData h=cylinder(.021f,.019f,.215f,12,.004f); roughen(h,.005f,30,.035f); md.part("stone_rough").append(h,T(0,-.115f,0)); MeshData pm=rock({.038f,.036f,.034f},5,7,7,.12f); md.part("stone_rough").append(pm,T(0,-.135f,0));
    for(int i=0;i<4;i++) md.part("cloth_black").append(torus(.0215f,.0062f,14,6),T(0,-.07f+i*.033f,0)*Mat4::rotZ(.18f)); }
  else if(n=="stone_sword"){ MeshData bl=blade({{.12f,.055f,.018f},{.18f,.060f,.018f},{.85f,.052f,.015f},{1.02f,.036f,.011f},{1.10f,.002f,.002f}},.45f,.3f); roughen(bl,.006f,22,.045f); md.part("stone_rough").append(bl,{}); MeshData g=box({.15f,.025f,.029f},.008f); roughen(g,.006f,22,.04f); md.part("stone_rough").append(g,T(0,.112f,0)); grip(md,-.11f,.09f,.021f,"cloth_black"); md.part("stone_rough").append(rock({.040f,.038f,.036f},5,7,7,.1f),T(0,-.135f,0)); }
  else if(n=="steel_sword") sword(md,"steel","steel","cloth_blue",1.12f,.040f,true);
  else if(n=="knife"){ grip(md,-.055f,.062f,.0125f,"wood"); b.box("iron",{0,.068f,0},{.026f,.006f,.012f},.003f); MeshData m=prism({{-.013f,.07f},{.017f,.07f},{.0185f,.12f},{.017f,.20f},{.010f,.255f},{-.004f,.295f},{-.013f,.26f}},.0032f,.0028f); md.part("steel").append(m,{}); md.part("iron").append(sphere(.014f,12,8),T(0,-.06f,0)); }
  else if(n=="axe"){ // grip in the lower third of the haft, blade towards +X, flat side +Z
    std::vector<Vec3> p; std::vector<float> r; for(int i=0;i<=12;i++){ float t=i/12.f; p.push_back({.018f*std::sin(t*PI*1.3f),-.42f+1.42f*t,0}); r.push_back(.021f+.005f*std::pow(std::fabs(t*2-1),3.f)); } md.part("wood").append(tube(p,r,12,true,.8f),{});
    auto head=[&](float s){ std::vector<Vec2> q; q.push_back({.018f,.70f}); q.push_back({.018f,.88f}); for(int i=1;i<5;i++){ float t=i/5.f; q.push_back({.018f+.22f*t,.88f+.155f*t*t}); } int N=12; for(int i=0;i<=N;i++){ float a=radians(lerp(38,-46,(float)i/N)); q.push_back({.060f+.255f*std::cos(a),.80f+.255f*std::sin(a)*1.02f}); } for(int i=4;i>0;i--){ float t=i/5.f; q.push_back({.018f+.21f*t,.70f-.10f*t*t*1.0f}); } MeshData m=prism(q,.019f,.004f); m=subdivide(m,.09f); warp(m,[&](Vec3 v){ float t=clampf((v.x-.03f)/.285f,0,1); v.z*=lerp(1.f,.13f,smooth(t)*.6f+t*.4f); v.x*=s; return v; }); if(s<0) for(size_t i=0;i<m.i.size();i+=3) std::swap(m.i[i+1],m.i[i+2]); return m; };
    MeshData h=head(1); smoothNormals(h,28); md.part("steel").append(h,{}); b.box("iron",{0,.79f,0},{.036f,.105f,.033f},.008f); 
    std::vector<Vec3> sp; std::vector<float> sr; for(int i=0;i<=6;i++){ float t=i/6.f; sp.push_back({-.03f-.17f*t,.80f-.045f*t*t,0}); sr.push_back(lerp(.030f,.002f,t)); } md.part("iron").append(tube(sp,sr,6),{});
    md.part("steel").append(blade({{.99f,.018f,.016f},{1.04f,.024f,.016f},{1.18f,.0008f,.0008f}},.2f),{}); b.box("iron",{0,.985f,0},{.026f,.022f,.024f},.006f); for(float y:{-.40f,.62f,.93f}) md.part("iron").append(torus(.0235f,.006f,16,6),T(y<0?-.0f:.01f,y,0));
    for(int i=0;i<7;i++) md.part("cloth_black").append(torus(.0225f,.0065f,14,6),T(.004f+.0022f*i,-.16f+i*.034f,0)*Mat4::rotZ(.15f)); }
  else if(n=="shield"){ std::vector<Vec2> q; for(int i=0;i<=10;i++){ float t=i/10.f; q.push_back({.30f*std::cos(t*PI/2)*(1-.0f)+.0f,-.10f-.40f*std::sin(t*PI/2)}); } for(int i=9;i>=0;i--) q.push_back({-q[i].x,q[i].y}); q.push_back({-.30f,.32f}); q.push_back({-.15f,.355f}); q.push_back({0,.38f}); q.push_back({.15f,.355f}); q.push_back({.30f,.32f});
    auto bend=[](Vec3 v){ return Vec3{v.x,v.y,v.z-v.x*v.x*.75f-v.y*v.y*.12f}; }; auto put=[&](const char* mt,std::vector<Vec2> pl,float hd,float bv,float z,float e){ MeshData m=subdivide(prism(pl,hd,bv),e); for(auto&v:m.v) v.pos.z+=z; warp(m,bend); md.part(mt).append(m,{}); };
    put("wood",q,.012f,.003f,0,.09f); auto sc=[&](float s){ auto r=q; for(auto&v:r) v=v*s; return r; }; std::vector<Vec2> a=sc(1.03f),c=sc(.90f); int N=(int)q.size(); for(int i=0;i<N;i++){ int j=(i+1)%N; put("steel",{a[i],a[j],c[j],c[i]},.017f,.004f,0,.12f); } put("cloth_blue",sc(.895f),.003f,.001f,.013f,.09f);
    put("steel",{{-.022f,-.44f},{.022f,-.44f},{.022f,.34f},{-.022f,.34f}},.006f,.003f,.017f,.09f); put("steel",{{-.27f,.03f},{.27f,.03f},{.27f,.074f},{-.27f,.074f}},.006f,.003f,.017f,.07f); md.part("gold").append(sphere(.062f,24,14),T(0,.052f,.006f)); for(float x:{-.24f,.24f}) for(float y:{.26f,-.08f}) md.part("gold").append(sphere(.013f,10,6),T(x,y,.018f-x*x*.75f)); b.beam("cloth_black",{-.09f,.05f,-.05f},{.09f,.05f,-.05f},.03f,.02f,.006f); }
  else if(n=="armor_pawn"){ auto pr=pawnProfile(2); auto shell=[&](float y0,float y1,float o,float lip){ std::vector<Pt> s; for(size_t i=1;i+1<pr.size();i++) if(pr[i].y>=y0&&pr[i].y<=y1&&pr[i].r>.05f){ float dr=pr[i+1].r-pr[i-1].r,dy=pr[i+1].y-pr[i-1].y,l=std::hypot(dr,dy); s.push_back({pr[i].r+o*dy/l,pr[i].y-o*dr/l}); } std::vector<Pt> r; r.push_back({s[0].r-o*.8f,s[0].y-.002f}); r.push_back({s[0].r+lip,s[0].y-.003f}); r.push_back({s[0].r+lip,s[0].y+.008f}); r.insert(r.end(),s.begin(),s.end()); r.push_back({s.back().r+lip,s.back().y+.002f}); r.push_back({s.back().r+lip,s.back().y+.010f}); r.push_back({s.back().r-o*.8f,s.back().y+.010f}); return r; };
    // cuirass with vertical ridge, faulds, gorget, dome helm with crest
    MeshData c=lathe(shell(.30f,.555f,.017f,.005f),72); warp(c,[](Vec3 p){ float a=std::atan2(p.x,p.z); float k=1+.045f*std::exp(-a*a*18)+.012f*std::cos(a*8); return Vec3{p.x*k,p.y,p.z*k}; }); md.part("steel").append(c,{});
    for(int k=0;k<3;k++){ float y=.305f-k*.045f; auto rad=[&](float yy){ float best=0; for(size_t i=1;i<pr.size();i++) if((pr[i-1].y-yy)*(pr[i].y-yy)<=0&&pr[i].y<.5f&&pr[i].y>.05f) best=std::max(best,pr[i].r); return best; }; std::vector<Pt> s; float o=.016f+.004f*k; float r1=rad(y-.052f)+o+.010f,r0=rad(y)+o; s={{r1-.007f,y-.050f},{r1+.002f,y-.054f},{r1+.003f,y-.047f},{lerp(r1,r0,.5f)+.004f,y-.02f},{r0+.002f,y+.008f},{r0-.012f,y+.010f}}; MeshData f=lathe(s,72); warp(f,[&](Vec3 p){ float a=std::atan2(p.x,p.z); float d=.010f*std::fabs(std::sin(a*6+k*PI/2)); return Vec3{p.x,p.y+d*clampf((y-p.y)/.05f,0,1),p.z}; }); md.part("steel").append(f,{});
      for(int i=0;i<12;i++){ float a=2*PI*(i+.5f*(k&1)+.5f)/12; md.part("gold").append(sphere(.0062f,8,5),T(std::sin(a)*(r1-.001f),y-.032f,std::cos(a)*(r1-.001f))); } }
    { Path p; p.steps=8; p.m(.108f,.575f).l(.168f,.578f).c(.206f,.590f,.206f,.632f,.170f,.648f).l(.130f,.664f).l(.126f,.660f); md.part("steel").append(lathe(p.build(.003f,.0005f),72),{}); md.part("gold").append(torus(.1975f,.0055f,72,8),T(0,.612f,0)); }
    { float cy=.815f,r=.197f; Path p; p.steps=14; p.m(r*.965f,cy-.012f).l(r*1.13f,cy-.024f).l(r*1.14f,cy-.014f).l(r*1.02f,cy+.012f); p.arc(0,cy,r*1.01f,6,90); MeshData h=lathe(p.build(.003f,.0005f),72); md.part("steel").append(h,{}); md.part("gold").append(torus(r*1.015f,.006f,72,8),T(0,cy+.018f,0));
      std::vector<Vec2> q; for(int i=0;i<=16;i++){ float a=radians(lerp(18,162,i/16.f)); q.push_back({std::cos(a)*(r+.036f+.012f*std::sin(a)),std::sin(a)*(r+.036f+.012f*std::sin(a))}); } for(int i=16;i>=0;i--){ float a=radians(lerp(18,162,i/16.f)); q.push_back({std::cos(a)*r*.99f,std::sin(a)*r*.99f}); } md.part("gold").append(prism(q,.0075f,.003f),T(0,cy,0)*Mat4::rotY(PI/2)); } }
  else b.box("stone_rough",{0,.25f,0},{.25f,.25f,.25f},.02f);
  tangents(md); return md; }
}
ModelData makeItem(const std::string& n){ static std::mutex mx; static std::map<std::string,ModelData> cache; std::lock_guard<std::mutex> l(mx); auto it=cache.find(n); if(it!=cache.end()) return it->second; return cache[n]=item(n); }
}
