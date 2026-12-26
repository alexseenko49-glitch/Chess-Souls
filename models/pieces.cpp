#include "models.h"
#include "geo.h"
#include <mutex>
#include <map>
#include <tuple>
using namespace geo;
namespace models {
float pieceRadius(Piece p){ switch(p){ case Piece::Pawn: return .27f; case Piece::Rook: return .285f; case Piece::Knight: return .27f; case Piece::Bishop: return .235f; case Piece::Queen: return .215f; default: return .2f; } }
namespace {
struct Lod { int segs; float fillet,tol; int steps; };
Lod lod(int d){ return d>=2?Lod{96,.007f,.00045f,16}:d==1?Lod{40,.006f,.0016f,9}:Lod{18,0,.0055f,6}; }
// Classic weighted Staunton foot: plinth, big torus, fillet, then a concave sweep. Leaves the path at (nr,ny)
void foot(Path& p,float R,float h,float nr,float ny){
  p.m(0,0).l(R*.96f,0).l(R,h*.05f).l(R,h*.24f).l(R*.955f,h*.29f).l(R*.955f,h*.34f)
   .c(R*1.0f,h*.40f,R*.98f,h*.66f,R*.82f,h*.74f).l(R*.80f,h*.80f).l(R*.755f,h*.81f)
   .c(R*.70f,h*1.02f,nr*1.25f,h*1.12f+(ny-h)*.12f,nr,ny); }
float surfLen(const std::vector<Pt>& p){ float s=0; for(size_t i=1;i<p.size();i++) s+=std::hypot(p[i].r-p[i-1].r,p[i].y-p[i-1].y); return s; }
void surfAt(const std::vector<Pt>& p,float s,Pt& o,Pt& n){ for(size_t i=1;i<p.size();i++){ float l=std::hypot(p[i].r-p[i-1].r,p[i].y-p[i-1].y); if(s<=l||i+1==p.size()){ float t=l>0?clampf(s/l,0,1):0; o={lerp(p[i-1].r,p[i].r,t),lerp(p[i-1].y,p[i].y,t)}; n={(p[i].y-p[i-1].y)/l,-(p[i].r-p[i-1].r)/l}; return; } s-=l; } }
// "Kintsugi": old cracks of the boss marble filled with gold
void crack(MeshData& m,const std::vector<Pt>& prof,float th,float y0,float dirT,float len,float w,Rng& r,int depth){
  float s=0,L=surfLen(prof); { Pt q,n; float best=1e9f; for(int i=0;i<200;i++){ surfAt(prof,L*i/199,q,n); float d=std::fabs(q.y-y0); if(d<best&&q.r>.03f&&n.r>.2f){best=d;s=L*i/199;} } }
  int n=std::max(4,(int)(len/.017f)); float ang=dirT; std::vector<Vec3> P,N;
  for(int i=0;i<=n;i++){ Pt q,nn; surfAt(prof,s,q,nn); if(q.r<.02f) break; P.push_back({q.r*std::sin(th),q.y,q.r*std::cos(th)}); N.push_back({nn.r*std::sin(th),nn.y,nn.r*std::cos(th)});
    float st=len/n; float a=ang+r.r(-.95f,.95f); s+=std::sin(a)*st; th+=std::cos(a)*st/std::max(q.r,.03f); if(s<.02f||s>L-.02f) break;
    if(depth<2&&i>1&&r.f()<.16f) crack(m,prof,th,q.y,ang+(r.f()<.5f?-1.f:1.f)*r.r(.7f,1.3f),len*.45f,w*.7f,r,depth+1); }
  int k=(int)P.size(); if(k<3) return; uint32_t b=(uint32_t)m.v.size(); float al=0;
  for(int i=0;i<k;i++){ Vec3 t=normalize(P[std::min(i+1,k-1)]-P[std::max(i-1,0)]),x=normalize(cross(t,N[i])); float e=(float)i/(k-1),ww=w*(1-e*e*.9f)*r.r(.65f,1.35f); if(depth&&i==0) ww=w; if(!depth&&i==0) ww=w*.15f; if(i) al+=length(P[i]-P[i-1]);
    for(int j=-1;j<=1;j++){ Vertex v; v.pos=P[i]+x*(ww*j)+N[i]*(j?-.0012f:.0014f); v.normal=normalize(N[i]+x*(float)(j*.55f)); v.uv={al,ww*j}; m.v.push_back(v); } }
  for(int i=0;i+1<k;i++)for(int j=0;j<2;j++){ uint32_t a=b+i*3+j; Vec3 g=cross(m.v[a+1].pos-m.v[a].pos,m.v[a+4].pos-m.v[a].pos); if(dot(g,m.v[a].normal)>0) m.i.insert(m.i.end(),{a,a+1,a+4,a,a+4,a+3}); else m.i.insert(m.i.end(),{a,a+4,a+1,a,a+3,a+4}); } }
void band(ModelData& md,const char* mat,float r,float y,float t,int segs,float h=0){ // half-round ring lying on the surface
  if(h<=0) h=t; std::vector<Pt> p; int n=segs>60?10:segs>30?6:4; for(int i=0;i<=n;i++){ float a=-PI/2+PI*i/n; p.push_back({r-.003f+t*std::cos(a),y+h*std::sin(a)}); } md.part(mat).append(lathe(p,segs),Mat4{}); }
MeshData chipRim(MeshData m,Rng& r,int count,float R,float h){ // broken flakes on the foot
  for(int i=0;i<count;i++){ float a=r.r(0,2*PI),t=r.r(-.25f,.55f); Vec3 n=normalize(Vec3{std::sin(a),t<0?-.6f:.75f,std::cos(a)}); float top=t<0?0.f:h; float d=n.y*top+std::hypot(n.x,n.z)*R; d-=r.r(.010f,.026f);
    std::vector<Vec3> c; // only allowed to touch the foot: vertices above are kept by testing
    bool bad=false; for(auto&v:m.v) if(dot(n,v.pos)>d&&(v.pos.y>h*1.25f)){bad=true;break;} if(bad) continue; m=clipCapped(m,n,d); }
  return m; }

// ------------------------------------------------------------------------------------------------ knight
float sm(float a,float b,float k){ float h=clampf(.5f+.5f*(b-a)/k,0,1); return lerp(b,a,h)-k*h*(1-h); }
float smax(float a,float b,float k){ return -sm(-a,-b,k); }
float cone(Vec3 p,Vec3 a,Vec3 b,float ra,float rb,float sx){ // round cone, sx widens (>1) or thins the X axis
  p.x/=sx; a.x/=sx; b.x/=sx; Vec3 ba=b-a,pa=p-a; float t=clampf(dot(pa,ba)/dot(ba,ba),0,1); return (length(pa-ba*t)-lerp(ra,rb,t))*std::min(1.f,sx); }
float ell(Vec3 p,Vec3 c,Vec3 r){ Vec3 q=p-c; float k0=length(Vec3{q.x/r.x,q.y/r.y,q.z/r.z}),k1=length(Vec3{q.x/(r.x*r.x),q.y/(r.y*r.y),q.z/(r.z*r.z)}); return k1>1e-6f?k0*(k0-1)/k1:-std::min(r.x,std::min(r.y,r.z)); }
struct Curve { std::vector<Vec2> p; std::vector<float> L; // z,y polyline sampled from Catmull-Rom
  Curve(std::vector<Vec2> c){ int n=(int)c.size(); for(int i=0;i+1<n;i++){ Vec2 a=c[std::max(i-1,0)],b=c[i],d=c[i+1],e=c[std::min(i+2,n-1)]; for(int k=0;k<8;k++){ float t=k/8.f,t2=t*t,t3=t2*t; p.push_back((b*2+(d-a)*t+(a*2-b*5+d*4-e)*t2+(b*3-a-d*3+e)*t3)*.5f); } } p.push_back(c.back());
    L.push_back(0); for(size_t i=1;i<p.size();i++) L.push_back(L.back()+std::hypot(p[i].x-p[i-1].x,p[i].y-p[i-1].y)); }
  // distance, arc length t, signed side (>0 = right of travel)
  void eval(float z,float y,float& d,float& t,float& side) const { d=1e9f; t=0; side=1; for(size_t i=0;i+1<p.size();i++){ Vec2 b=p[i+1]-p[i],a{z-p[i].x,y-p[i].y}; float l2=b.x*b.x+b.y*b.y,h=clampf((a.x*b.x+a.y*b.y)/l2,0,1),dx=a.x-b.x*h,dy=a.y-b.y*h,q=std::sqrt(dx*dx+dy*dy); if(q<d){ d=q; t=lerp(L[i],L[i+1],h); side=(b.x*a.y-b.y*a.x)>0?-1.f:1.f; } } } };
float tri1(float x){ x-=std::floor(x); return x; }
float knightSdf(Vec3 p,bool fine){
  static const Curve crest({{.085f,.955f},{.015f,.958f},{-.06f,.925f},{-.128f,.845f},{-.165f,.735f},{-.180f,.61f},{-.182f,.48f},{-.176f,.35f},{-.160f,.22f}});
  float ax=std::fabs(p.x); Vec3 q{ax,p.y,p.z};
  // body and neck
  float d=cone(p,{0,.19f,-.005f},{0,.36f,-.012f},.176f,.158f,.98f);
  d=sm(d,cone(p,{0,.36f,-.022f},{0,.60f,-.062f},.152f,.118f,.86f),.05f);
  d=sm(d,cone(p,{0,.60f,-.062f},{0,.82f,-.012f},.118f,.098f,.76f),.05f);
  d=sm(d,ell(p,{0,.40f,.062f},{.112f,.155f,.095f}),.06f);                                   // proud chest
  d=sm(d,cone(p,{0,.62f,-.005f},{0,.74f,.035f},.078f,.075f,.74f),.05f);                     // throat
  // head
  float hd=cone(p,{0,.835f,.030f},{0,.695f,.205f},.088f,.052f,.80f);
  hd=sm(hd,cone(p,{0,.880f,.055f},{0,.738f,.232f},.046f,.036f,.88f),.03f);                  // straight nose bridge
  hd=sm(hd,ell(q,{.026f,.770f,.052f},{.052f,.088f,.082f}),.022f);                           // round jaw / cheek plates
  hd=sm(hd,ell(q,{.012f,.696f,.222f},{.046f,.046f,.048f}),.026f);                           // muzzle block
  hd=sm(hd,ell(q,{.036f,.716f,.244f},{.018f,.021f,.022f}),.016f);                           // nostril wings
  hd=sm(hd,cone(q,{.052f,.882f,.062f},{.047f,.836f,.128f},.021f,.012f,1),.022f);            // brow / facial crest (no eye)
  hd=smax(hd,-ell(q,{.093f,.752f,.146f},{.040f,.050f,.075f}),.022f);                        // hollow between cheek and muzzle
  // chiselled lower edge of the jaw
  hd=smax(hd,dot(p-Vec3{0,.640f,.215f},normalize(Vec3{0,-1.f,.12f})),.012f);
  hd=smax(hd,dot(p-Vec3{0,.700f,.272f},normalize(Vec3{0,-.35f,1.f})),.018f);
  d=sm(d,hd,.018f);
  // ears
  { Vec3 a{.040f,.905f,.006f},b{.054f,1.0f,.022f}; float e=cone(q,a,b,.030f,.0045f,.82f); Vec3 c=(a+b)*.5f+Vec3{.010f,-.004f,.026f}; e=smax(e,-cone(q,c-Vec3{.004f,.026f,0},c+Vec3{.002f,.030f,-.002f},.017f,.005f,.8f),.007f); d=sm(d,e,.012f); }
  // mane: scalloped crest plate + locks carved on the neck sides
  float cd,t,side; crest.eval(p.z,p.y,cd,t,side); const float N=13.f; float LT=crest.L.back();
  float inner=side<0?cd:-cd;                            // >0 towards the neck
  float ph=t/LT*N+ (fine?inner*7.f:0); float s=tri1(ph); float scal=(fine?1.f:.7f)*(.020f*std::sin(PI*std::pow(s,.75f))-.004f);
  float along=clampf(std::min(t,LT-t)/.03f,0,1);
  float th=.030f+.004f*std::sin(PI*s); th*=lerp(.55f,1.f,along); th+=clampf(inner,0,.1f)*.22f;
  float outE=-inner-scal*along-.002f, inE=inner-.085f; float plate=smax(smax(outE,inE,.01f),ax-th,.012f);
  d=sm(d,plate,.007f);
  if(fine&&inner>-.03f&&inner<.16f&&hd>.004f){ // flowing locks: reach further down the neck, tapering
    float reach=.135f+.02f*std::sin(ph*2.1f); float m=smooth((reach-inner)/.05f)*smooth((t-.10f)/.05f)*smooth((LT-t)/.05f)*smooth(hd/.03f); float g=s<.5f?s*2:(1-s)*2; float gr=std::pow(1-g,5.f);
    float fs=tri1(ph*3.f+.2f); float g2=std::pow(1-(fs<.5f?fs*2:(1-fs)*2),4.f);
    d+=m*(gr*.0085f+g2*.0022f-.0045f*g); }
  // forelock between the ears
  { float f=cone(p,{0,.965f,.030f},{0,.900f,.098f},.022f,.008f,.85f); if(fine) f+=.0035f*std::pow(std::fabs(std::sin(p.x*110+ (p.y)*20)),6.f); d=sm(d,f,.008f); }
  d=smax(d,.155f-p.y,.004f);
  return d; }

std::vector<Pt> profile(Piece k,int detail,Path& p){ Lod q=lod(detail); p.steps=q.steps; float R=pieceRadius(k);
  switch(k){
  case Piece::Pawn: foot(p,R,.20f,.098f,.50f); p.c(.090f,.545f,.090f,.565f,.104f,.585f).l(.150f,.592f).c(.186f,.600f,.186f,.624f,.150f,.634f).l(.112f,.640f).l(.108f,.652f); { float cy=.815f,r=.185f; p.arc(0,cy,r,-61,90); } break;
  case Piece::Rook: foot(p,R,.22f,.166f,.50f); p.c(.158f,.60f,.156f,.63f,.160f,.652f).l(.186f,.658f).c(.206f,.664f,.206f,.684f,.188f,.692f).l(.180f,.698f).c(.186f,.722f,.206f,.736f,.226f,.744f).l(.226f,.872f).l(.160f,.872f).l(.154f,.836f).q(.08f,.822f,0,.820f); break;
  case Piece::Knight: foot(p,R,.20f,.178f,.172f); p.p.resize(p.p.size()-(size_t)(p.steps*3/2)); p.corner.resize(p.p.size()); p.q(R*.74f,.168f,.196f,.172f).l(.0f,.176f); break;
  case Piece::Bishop: foot(p,R,.17f,.083f,.46f); p.c(.074f,.52f,.074f,.545f,.084f,.560f).l(.126f,.566f).c(.150f,.572f,.150f,.588f,.126f,.594f).l(.098f,.600f).l(.096f,.610f).l(.112f,.614f).c(.124f,.618f,.122f,.630f,.108f,.634f).l(.074f,.640f).c(.078f,.655f,.128f,.690f,.126f,.755f).c(.124f,.830f,.060f,.885f,.030f,.920f).l(.026f,.926f); p.arc(0,.962f,.038f,-46,90); break;
  case Piece::Queen: foot(p,R,.155f,.084f,.50f); p.c(.074f,.57f,.074f,.60f,.082f,.618f).l(.120f,.624f).c(.140f,.630f,.140f,.644f,.120f,.650f).l(.096f,.655f).l(.094f,.664f).l(.108f,.668f).c(.118f,.672f,.117f,.682f,.105f,.686f).l(.076f,.691f).c(.080f,.76f,.104f,.84f,.142f,.905f).l(.124f,.905f).c(.112f,.882f,.108f,.880f,.100f,.880f).c(.090f,.915f,.050f,.930f,.028f,.936f).l(.022f,.940f); p.arc(0,.966f,.034f,-48,90); break;
  case Piece::King: foot(p,R,.145f,.083f,.49f); p.c(.074f,.55f,.074f,.58f,.082f,.598f).l(.118f,.604f).c(.138f,.610f,.138f,.624f,.118f,.630f).l(.096f,.635f).l(.094f,.644f).l(.108f,.648f).c(.118f,.652f,.117f,.662f,.105f,.666f).l(.076f,.671f).c(.078f,.73f,.098f,.80f,.124f,.846f).l(.127f,.856f).l(.118f,.864f).c(.090f,.872f,.040f,.878f,.026f,.892f).l(.024f,.900f).l(0,.902f); break; }
  return p.build(q.fillet,q.tol); }

ModelData build(Piece k,bool white,int detail,bool boss){
  ModelData md; const char* mat=white?"white_marble":"black_marble"; Lod q=lod(detail); Path path; auto prof=profile(k,detail,path); MeshData body; Rng rng(91+(int)k*7); float R=pieceRadius(k);
  if(k==Piece::Bishop){ // body below the head, head cut by a diagonal slot
    std::vector<Pt> lo,hi,fin; for(auto&a:prof) if(a.y<=.641f) lo.push_back(a); else if(a.y<.922f) hi.push_back(a); else fin.push_back(a); lo.push_back({.072f,.6405f}); hi.insert(hi.begin(),lo.back()); fin.insert(fin.begin(),hi.back());
    body=lathe(lo,q.segs); body.append(lathe(fin,q.segs),{}); MeshData head=lathe(hi,q.segs); float th=radians(52); Vec3 L{std::cos(th),std::sin(th),0},N{-std::sin(th),std::cos(th),0},c{.020f,.765f,0}; float w=.0135f,dc=dot(N,c),dl=dot(L,c);
    MeshData o; std::vector<Vec3> cp; auto up=clip(head,-N,-(dc+w),&cp); o.append(up,{}); auto capL=[&](std::vector<Vec3> pts,Vec3 n){ MeshData t; capPoly(t,pts,n); o.append(clip(t,-L,-dl),{}); }; capL(cp,-N); cp.clear(); auto dn=clip(head,N,dc-w,&cp); o.append(dn,{}); capL(cp,N);
    cp.clear(); auto mid=clip(clip(head,N,dc+w),-N,-(dc-w)); mid=clip(mid,L,dl,&cp); std::vector<Vec3> c4; for(float s:{-1.f,1.f}){ float zmax=0; for(auto&v:cp) zmax=std::max(zmax,std::fabs(v.z)); for(float zz:{-1.f,1.f}) c4.push_back(L*dl+N*(dc+s*w)+Vec3{0,0,zz*zmax}); } o.append(mid,{}); capPoly(o,c4,L); body.append(o,{}); }
  else if(k==Piece::Queen){ int seg=detail>=2?144:detail==1?54:27; body=lathe(prof,seg); const int n=9; 
    warp(body,[&](Vec3 p){ float r=std::hypot(p.x,p.z); float t=smooth((p.y-.835f)/.07f)*smooth((r-.094f)/.022f); if(t<=0) return p; float a=std::atan2(p.x,p.z),w=std::fabs(std::sin(a*n*.5f)); float dip=std::pow(1-w,1.1f); float f=.052f*dip*t; float flare=1+.05f*t*(w-.4f); return Vec3{p.x*flare,p.y-f+.006f*t*w,p.z*flare}; }); }
  else body=lathe(prof,q.segs);
  if(k==Piece::Rook){ int n=boss?8:6; float gap=boss?.30f:.34f; float ri=.158f,ro=.2235f,y0=.862f;
    for(int i=0;i<n;i++){ float a=2*PI*(i+.5f)/n,ha=PI/n*(1-gap); float top=1.f; bool broken=boss&&(i==2||i==5); if(broken) top=i==2?.945f:.975f; float hh=(top-y0)/2,rm=(ri+ro)/2; MeshData b=box({ha*rm,hh,(ro-ri)/2},detail?.0065f:0.f); if(detail) b=subdivide(b,detail==2?.03f:.06f); 
      for(auto&v:b.v) v.pos+=Vec3{0,y0+hh,0}; if(broken){ b=clipCapped(b,normalize(Vec3{i==2?.55f:-.3f,1,.3f}),top-.035f); }
      warp(b,[&](Vec3 p){ float an=a+p.x/rm,r=rm+p.z; return Vec3{r*std::sin(an),p.y,r*std::cos(an)}; }); body.append(b,{}); } }
  if(k==Piece::Knight){ float cell=detail>=2?.0088f:detail==1?.0165f:.038f; bool fine=detail>=1; MeshData h=isosurface([&](Vec3 p){return knightSdf(p,fine);},{-.215f,.13f,-.245f},{.215f,1.03f,.32f},cell); body.append(h,{}); }
  if(boss&&detail) body=chipRim(body,rng,9,R,.20f*.24f);
  md.part(mat)=std::move(body);
  if(k==Piece::King){ // cross pattee
    std::vector<Vec2> c; float a=.013f,b=.026f,L=.040f; float qx[8]={a,b,b*.0f+L,L}; (void)qx; Vec2 arm[4]={{a,a},{b*.92f,L},{0,0},{0,0}}; for(int i=0;i<4;i++){ float an=-i*PI/2,cs=std::cos(an),sn=std::sin(an); auto rot=[&](Vec2 v){return Vec2{v.x*cs-v.y*sn,v.x*sn+v.y*cs};}; c.push_back(rot({-arm[0].x,arm[0].y})); c.push_back(rot({-arm[1].x,arm[1].y})); c.push_back(rot({arm[1].x,arm[1].y})); }
    MeshData cr=prism(c,.0135f,detail?.0045f:0.f); md.part("gold").append(cr,T(0,.9600f,0)); Path f; f.steps=6; f.m(.030f,.898f).l(.030f,.904f).c(.026f,.912f,.014f,.914f,.012f,.922f).l(.012f,.935f); md.part("gold").append(lathe(f.build(.002f,detail?.0004f:.002f),std::min(q.segs,40)),{}); }
  if(k==Piece::King||k==Piece::Queen){ float y=k==Piece::King?.617f:.637f; band(md,"gold",.1325f,y,.0065f,q.segs); if(detail) band(md,"gold",R*.955f,k==Piece::King?.0455f:.0486f,.006f,q.segs,.0042f); }
  if(boss){ auto G=[&](float r,float y,float t,float h=0){ band(md,"gold",r,y,t,q.segs,h); };
    switch(k){ case Piece::Rook: G(.226f,.768f,.007f); G(.226f,.852f,.007f); G(.200f,.675f,.008f); G(R*.955f,.0695f,.008f,.006f); if(detail) for(int i=0;i<16;i++){ float a=2*PI*i/16; md.part("gold").append(sphere(.0105f,detail>1?12:6,detail>1?8:4),T(.226f*std::sin(a),.81f,.226f*std::cos(a))); } break;
    case Piece::Bishop: G(.1445f,.580f,.007f); G(R*.955f,.0535f,.007f,.005f); G(.0935f,.6565f,.0055f); md.part("gold").append(sphere(.0395f,q.segs/2,q.segs/4),T(0,.9605f,0)); break;
    case Piece::Knight: G(R*.955f,.063f,.008f,.006f); G(.199f,.1745f,.010f); break;
    case Piece::Queen: { for(int i=0;i<9;i++){ float a=2*PI*(i+.5f)/9; md.part("gold").append(sphere(.0115f,detail>1?18:8,detail>1?10:5),T(.1395f*std::sin(a),.917f,.1395f*std::cos(a))); } md.part("gold").append(sphere(.0352f,q.segs/2,q.segs/4),T(0,.9648f,0)); break; }
    default: { for(int i=0;i<12;i++){ float a=2*PI*(i+.5f)/12; md.part("gold").append(sphere(.0085f,detail>1?16:8,detail>1?10:5),T(.1255f*std::sin(a),.853f,.1255f*std::cos(a))); } G(.0855f,.70f,.005f); break; } }
    if(detail){ MeshData c; std::vector<Pt> cp=prof; if(k==Piece::Knight||k==Piece::Rook){ cp.clear(); for(auto&a:prof){ if(k==Piece::Rook&&a.y>.735f) break; if(k==Piece::Knight&&a.y>.16f) break; cp.push_back(a);} } else if(k==Piece::Bishop){ cp.clear(); for(auto&a:prof) if(a.y<.56f) cp.push_back(a); } else { cp.clear(); for(auto&a:prof) if(a.y<.60f) cp.push_back(a); }
      int n=k==Piece::Knight?5:7; for(int i=0;i<n;i++) crack(c,cp,2*PI*(i+rng.r(-.25f,.25f))/n,rng.r(.06f,k==Piece::Knight?.12f:.40f),rng.r(.9f,2.2f)*(i%3==1?-1.f:1.f),rng.r(.22f,.42f),.0034f,rng,0); if(!c.i.empty()) md.part("gold").append(c,{}); } }
  float a=minY(md),b=maxY(md); for(auto&p:md.parts) for(auto&v:p.mesh.v) v.pos.y=(v.pos.y-a)/(b-a);
  tangents(md); return md; }
}
std::vector<Pt> pawnProfile(int detail){ Path p; auto r=profile(Piece::Pawn,detail,p); float h=r.back().y; for(auto&a:r) a.y/=h; return r; }
ModelData makePiece(Piece p,bool white,int detail,bool boss){ detail=std::clamp(detail,0,2); static std::mutex mx; static std::map<std::tuple<int,bool,int,bool>,ModelData> cache; std::lock_guard<std::mutex> l(mx); auto key=std::make_tuple((int)p,white,detail,boss); auto it=cache.find(key); if(it!=cache.end()) return it->second; return cache[key]=build(p,white,detail,boss); }
}
