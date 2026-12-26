// Chess Engine renderer: deferred HDR PBR pipeline on OpenGL 3.3 core.
// shadow cascades -> g-buffer -> SSAO -> lighting + sky -> SSR -> fog + sun shafts -> particles -> bloom -> tonemap -> FXAA
#include "renderer.h"
#include "gl_util.h"
#include "stb_image.h"
#include "stb_image_write.h"
#include <cstring>
#include <cstdio>
#include <cstddef>
#include <fstream>
#include <sstream>
#include <future>
#include <map>
namespace ce {
using namespace gl;
namespace {
struct Aabb { Vec3 lo{1e9f,1e9f,1e9f},hi{-1e9f,-1e9f,-1e9f};
  void add(Vec3 p){ lo={std::min(lo.x,p.x),std::min(lo.y,p.y),std::min(lo.z,p.z)}; hi={std::max(hi.x,p.x),std::max(hi.y,p.y),std::max(hi.z,p.z)}; } };
Aabb transformed(const Aabb& b,const Mat4& m){ Vec3 c=(b.lo+b.hi)*.5f,e=(b.hi-b.lo)*.5f; c=mulPoint(m,c); Vec3 h;
  h.x=std::fabs(m.m[0])*e.x+std::fabs(m.m[4])*e.y+std::fabs(m.m[8])*e.z; h.y=std::fabs(m.m[1])*e.x+std::fabs(m.m[5])*e.y+std::fabs(m.m[9])*e.z; h.z=std::fabs(m.m[2])*e.x+std::fabs(m.m[6])*e.y+std::fabs(m.m[10])*e.z; return {c-h,c+h}; }
struct Frustum { Vec4 p[6]; int n=6;
  explicit Frustum(const Mat4& m,bool noNear=false){ auto row=[&](int r){return Vec4{m.m[r],m.m[4+r],m.m[8+r],m.m[12+r]};}; Vec4 w=row(3); int k=0;
    for(int a=0;a<3;a++){ Vec4 r=row(a); if(!(noNear&&a==2)) p[k++]={w.x+r.x,w.y+r.y,w.z+r.z,w.w+r.w}; p[k++]={w.x-r.x,w.y-r.y,w.z-r.z,w.w-r.w}; } n=k; }
  bool hit(const Aabb& b) const { for(int i=0;i<n;i++){ const Vec4& q=p[i]; if(q.x*(q.x>0?b.hi.x:b.lo.x)+q.y*(q.y>0?b.hi.y:b.lo.y)+q.z*(q.z>0?b.hi.z:b.lo.z)+q.w<0) return false; } return true; } };
struct Material { std::string name; GLuint tex[3]={0,0,0}; float mpt=2,nstr=1; Vec3 emi,tint{1,1,1}; int kind=0; bool tri=false,twoSided=false; };
struct Chunk { Aabb box; GLsizei count; size_t offset; };
struct Part { GLuint vao=0,vbo=0,ibo=0; int mat=0; Aabb box; std::vector<Chunk> chunks; };
struct Model { std::vector<Part> parts; Aabb box; bool alive=false,stat=false; };
struct Item { ModelHandle h; Mat4 m; DrawParams p; Aabb box; };
struct Fallback { const char* n; Vec3 c; float rough,metal; };
const Fallback FB[]={{"white_marble",{.86f,.84f,.80f},.16f,0},{"black_marble",{.035f,.035f,.04f},.13f,0},{"castle_stone",{.46f,.43f,.38f},.86f,0},{"castle_stone_dark",{.24f,.25f,.21f},.9f,0},{"cobblestone",{.33f,.31f,.29f},.8f,0},
  {"floor_tiles",{.42f,.38f,.33f},.7f,0},{"chess_floor",{.45f,.44f,.42f},.18f,0},{"wood",{.28f,.18f,.10f},.72f,0},{"planks",{.36f,.24f,.14f},.75f,0},{"roof_tiles",{.42f,.17f,.11f},.8f,0},{"plaster",{.72f,.66f,.55f},.92f,0},
  {"iron",{.24f,.23f,.23f},.5f,1},{"steel",{.68f,.68f,.70f},.24f,1},{"gold",{1.f,.74f,.32f},.24f,1},{"stone_rough",{.40f,.38f,.35f},.9f,0},{"grass",{.18f,.27f,.08f},.95f,0},{"dirt",{.27f,.20f,.13f},.95f,0},{"cloth_red",{.45f,.04f,.03f},.88f,0},
  {"cloth_blue",{.05f,.10f,.32f},.88f,0},{"cloth_black",{.04f,.04f,.045f},.9f,0},{"cloth_white",{.76f,.72f,.64f},.9f,0},{"bark",{.20f,.14f,.09f},.95f,0},{"leaves",{.16f,.24f,.06f},.8f,0},{"hay",{.62f,.47f,.18f},.95f,0},
  {"fire",{1.f,.55f,.18f},1,0},{"window_glow",{1.f,.62f,.28f},.5f,0},{"rune_glow",{.45f,.62f,1.f},.5f,0},{"water",{.03f,.07f,.08f},.06f,0}};
// column-major bases: direction = face * (u,v,1)
const float CUBE_FACE[6][9]={{0,0,-1,0,-1,0,1,0,0},{0,0,1,0,-1,0,-1,0,0},{1,0,0,0,0,1,0,1,0},{1,0,0,0,0,-1,0,-1,0},{1,0,0,0,-1,0,0,0,1},{-1,0,0,0,-1,0,0,0,-1}};
#ifdef CE_GLES
const float NEARPAD=170;   // no depth clamp on ES: keep far casters inside the volume
#else
const float NEARPAD=60;
#endif
const int CUBE=128,CUBE_MIPS=6,MAXL=24,BLOOM=6;
bool same(const Environment& a,const Environment& b){ auto d=[](Vec3 x,Vec3 y){return length(x-y);};
  return d(a.sunDir,b.sunDir)<.004f&&d(a.sunColor,b.sunColor)<.01f&&std::fabs(a.sunIntensity-b.sunIntensity)<.04f&&d(a.skyZenith,b.skyZenith)<.006f&&d(a.skyHorizon,b.skyHorizon)<.006f&&d(a.ground,b.ground)<.006f&&d(a.fogColor,b.fogColor)<.008f&&std::fabs(a.cloudCover-b.cloudCover)<.01f&&a.indoor==b.indoor; }
}
struct Renderer::Impl {
  std::string assets,shaders; int W=1,H=1,rw=1,rh=1,hw=1,hh=1,halfMips=1; GfxSettings set; Camera cam; Environment env; float time=0,blur=0,hit=0; int draws=0,lastDraws=0;
  std::vector<Model> models; std::vector<Item> items; std::vector<PointLight> lights; std::vector<Particle> parts;
  std::vector<Material> mats; std::map<std::string,int> matId; std::map<std::string,std::array<float,5>> matCfg;
  Prog pGeom,pShadow,pCubeSky,pCubeFilter,pSsao,pBlur,pLight,pSsr,pSsrApply,pVol,pFog,pPart,pDown,pUp,pFinal,pFxaa,pFire;
  GLuint vaoEmpty=0,vaoPart=0,vboPart=0,noise=0,white=0,skyCube=0,specCube=0,irrCube=0,fboCube=0; bool cubeValid=false; Environment cubeEnv;
  GLuint shadowTex=0,shadowFbo[3]={0,0,0}; int shadowRes=0; Mat4 svp[3]; float split[3]={0,0,0},stexel[3]={0,0,0};
  GLuint tAlb=0,tNor=0,tOrm=0,tEmi=0,tDepth=0,fG=0,tHdr=0,fHdr=0,tAo[2]={0,0},fAo[2]={0,0},tVol[2]={0,0},fVol[2]={0,0},tHalf=0,fHalf=0,tSsr[2]={0,0},fSsr[2]={0,0},fFwd=0,tLdr=0,fLdr=0,tBl[BLOOM]={},fBl[BLOOM]={}; int bw[BLOOM]={},bh[BLOOM]={};
  bool ok=false;

  std::string readFile(const std::string& p){ std::ifstream f(p,std::ios::binary); if(!f){ std::fprintf(stderr,"[gfx] missing %s\n",p.c_str()); return {}; } std::stringstream s; s<<f.rdbuf(); return s.str(); }
  bool load(Prog& p,const char* vs,const char* fs,std::vector<const char*> inc={}){ std::string h=std::string(GLSL_HEAD)+readFile(shaders+"/common.glsl")+"\n",v=h; for(auto i:inc) h+=readFile(shaders+"/"+i)+"\n"; return p.build(fs,v+readFile(shaders+"/"+vs),h+readFile(shaders+"/"+fs)); }
  bool init(){
    { std::ifstream f(assets+"/textures/materials.txt"); std::string l; while(std::getline(f,l)){ if(l.empty()||l[0]=='#') continue; std::istringstream s(l); std::string n; std::array<float,5> a{2,1,0,0,0}; if(s>>n){ for(auto&x:a) if(!(s>>x)) break; if(a[0]<=0) a[0]=2; matCfg[n]=a; } } }
    bool r=load(pGeom,"geom.vert","geom.frag",{"noise.glsl"}); r&=load(pShadow,"shadow.vert","shadow.frag",{"noise.glsl"}); r&=load(pCubeSky,"fs.vert","cube_sky.frag",{"noise.glsl","sky.glsl"}); r&=load(pCubeFilter,"fs.vert","cube_filter.frag");
    r&=load(pSsao,"fs.vert","ssao.frag"); r&=load(pBlur,"fs.vert","blur_ao.frag"); r&=load(pLight,"fs.vert","light.frag",{"noise.glsl","sky.glsl","shadowlib.glsl"}); r&=load(pSsr,"fs.vert","ssr.frag"); r&=load(pSsrApply,"fs.vert","ssr_apply.frag");
    r&=load(pVol,"fs.vert","volum.frag",{"noise.glsl","shadowlib.glsl"}); r&=load(pFog,"fs.vert","fog.frag",{"noise.glsl","sky.glsl"}); r&=load(pPart,"particle.vert","particle.frag",{"noise.glsl"}); r&=load(pDown,"fs.vert","down.frag"); r&=load(pUp,"fs.vert","up.frag"); r&=load(pFinal,"fs.vert","final.frag"); r&=load(pFxaa,"fs.vert","fxaa.frag"); r&=load(pFire,"fire.vert","fire.frag",{"noise.glsl"}); if(!r) return false;
    glGenVertexArrays(1,&vaoEmpty); glGenVertexArrays(1,&vaoPart); glGenBuffers(1,&vboPart); glBindVertexArray(vaoPart); glBindBuffer(GL_ARRAY_BUFFER,vboPart); int off[3]={0,16,32},cnt[3]={4,4,2};
    for(int i=0;i<3;i++){ glEnableVertexAttribArray(i); glVertexAttribPointer(i,cnt[i],GL_FLOAT,GL_FALSE,40,(void*)(size_t)off[i]); glVertexAttribDivisor(i,1); } glBindVertexArray(0);
    { std::vector<unsigned char> n(256*256*4); uint32_t s=0x9E3779B9u; for(int i=0;i<256*256;i++){ s^=s<<13; s^=s>>17; s^=s<<5; n[i*4]=(s>>8)&255; n[i*4+2]=(s>>16)&255; n[i*4+3]=255; } for(int y=0;y<256;y++)for(int x=0;x<256;x++) n[(y*256+x)*4+1]=n[(((y-17)&255)*256+((x-37)&255))*4];
      glGenTextures(1,&noise); glBindTexture(GL_TEXTURE_2D,noise); glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,256,256,0,GL_RGBA,GL_UNSIGNED_BYTE,n.data()); texParam(GL_TEXTURE_2D,GL_LINEAR,GL_LINEAR,GL_REPEAT); unsigned char w[4]={255,255,255,255}; glGenTextures(1,&white); glBindTexture(GL_TEXTURE_2D,white); glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,1,1,0,GL_RGBA,GL_UNSIGNED_BYTE,w); texParam(GL_TEXTURE_2D,GL_NEAREST,GL_NEAREST,GL_REPEAT); }
    auto cube=[&](GLuint& t,int s,int mips){ glGenTextures(1,&t); glBindTexture(GL_TEXTURE_CUBE_MAP,t); for(int m=0;m<mips;m++)for(int f=0;f<6;f++) glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X+f,m,GL_RGBA16F,std::max(1,s>>m),std::max(1,s>>m),0,GL_RGBA,GL_HALF_FLOAT,nullptr);
      texParam(GL_TEXTURE_CUBE_MAP,mips>1?GL_LINEAR_MIPMAP_LINEAR:GL_LINEAR,GL_LINEAR,GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_CUBE_MAP,GL_TEXTURE_WRAP_R,GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_CUBE_MAP,GL_TEXTURE_MAX_LEVEL,mips-1); };
    cube(skyCube,CUBE,8); cube(specCube,CUBE,CUBE_MIPS); cube(irrCube,16,1); glGenFramebuffers(1,&fboCube);
    ok=true; targets(); return true; }

  // ---------------------------------------------------------------- targets
  void tex(GLuint& t,GLenum ifmt,int w,int h,GLenum fmt,GLenum type,GLint filt,int mips=1){ if(t) glDeleteTextures(1,&t); glGenTextures(1,&t); glBindTexture(GL_TEXTURE_2D,t); for(int m=0;m<mips;m++) glTexImage2D(GL_TEXTURE_2D,m,ifmt,std::max(1,w>>m),std::max(1,h>>m),0,fmt,type,nullptr); texParam(GL_TEXTURE_2D,mips>1?GL_LINEAR_MIPMAP_LINEAR:filt,filt,GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAX_LEVEL,mips-1); }
  void fbo(GLuint& f,std::vector<GLuint> c,GLuint depth=0){ if(!f) glGenFramebuffers(1,&f); glBindFramebuffer(GL_FRAMEBUFFER,f); GLenum b[4]; int n=0; for(auto t:c){ glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0+n,GL_TEXTURE_2D,t,0); b[n]=GL_COLOR_ATTACHMENT0+n; n++; }
    if(depth) glFramebufferTexture2D(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_TEXTURE_2D,depth,0); glDrawBuffers(n,b); GLenum s=glCheckFramebufferStatus(GL_FRAMEBUFFER); if(s!=GL_FRAMEBUFFER_COMPLETE) std::fprintf(stderr,"[gfx] incomplete framebuffer 0x%x\n",s); }
  void targets(){ if(!ok) return; float s=clampf(set.renderScale,.25f,2.f); rw=std::max(8,(int)std::lround(W*s)); rh=std::max(8,(int)std::lround(H*s)); hw=std::max(1,rw/2); hh=std::max(1,rh/2);
    tex(tAlb,GL_RGBA8,rw,rh,GL_RGBA,GL_UNSIGNED_BYTE,GL_NEAREST); tex(tNor,GL_RGBA16F,rw,rh,GL_RGBA,GL_HALF_FLOAT,GL_NEAREST); tex(tOrm,GL_RGBA8,rw,rh,GL_RGBA,GL_UNSIGNED_BYTE,GL_NEAREST); tex(tEmi,GL_RGBA16F,rw,rh,GL_RGBA,GL_HALF_FLOAT,GL_NEAREST); tex(tDepth,GL_DEPTH_COMPONENT24,rw,rh,GL_DEPTH_COMPONENT,GL_UNSIGNED_INT,GL_NEAREST); fbo(fG,{tAlb,tNor,tOrm,tEmi},tDepth);
    tex(tHdr,GL_RGBA16F,rw,rh,GL_RGBA,GL_HALF_FLOAT,GL_LINEAR); fbo(fHdr,{tHdr}); for(int i=0;i<2;i++){ tex(tAo[i],GL_RGBA8,hw,hh,GL_RGBA,GL_UNSIGNED_BYTE,GL_LINEAR); fbo(fAo[i],{tAo[i]}); tex(tVol[i],GL_RGBA16F,hw,hh,GL_RGBA,GL_HALF_FLOAT,GL_LINEAR); fbo(fVol[i],{tVol[i]}); }
    halfMips=1; while(halfMips<6&&(std::min(hw,hh)>>halfMips)>4) halfMips++; tex(tHalf,GL_RGBA16F,hw,hh,GL_RGBA,GL_HALF_FLOAT,GL_LINEAR,halfMips); fbo(fHalf,{tHalf}); for(int i=0;i<2;i++){ tex(tSsr[i],GL_RGBA16F,hw,hh,GL_RGBA,GL_HALF_FLOAT,GL_LINEAR); fbo(fSsr[i],{tSsr[i]}); } fbo(fFwd,{tHdr},tDepth);
    int w=rw,h=rh; for(int i=0;i<BLOOM;i++){ w=std::max(1,w/2); h=std::max(1,h/2); bw[i]=w; bh[i]=h; tex(tBl[i],GL_RGBA16F,w,h,GL_RGBA,GL_HALF_FLOAT,GL_LINEAR); fbo(fBl[i],{tBl[i]}); }
    tex(tLdr,GL_RGBA8,rw,rh,GL_RGBA,GL_UNSIGNED_BYTE,GL_LINEAR); fbo(fLdr,{tLdr}); glBindFramebuffer(GL_FRAMEBUFFER,0); glBindTexture(GL_TEXTURE_2D,0); }
  void shadowTargets(){ static const int R[4]={64,1024,2048,3072}; int r=R[std::clamp(set.shadowQuality,0,3)]; if(r==shadowRes) return; shadowRes=r; if(shadowTex) glDeleteTextures(1,&shadowTex); glGenTextures(1,&shadowTex); glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D_ARRAY,shadowTex);
    glTexImage3D(GL_TEXTURE_2D_ARRAY,0,GL_DEPTH_COMPONENT24,r,r,3,0,GL_DEPTH_COMPONENT,GL_UNSIGNED_INT,nullptr); texParam(GL_TEXTURE_2D_ARRAY,GL_LINEAR,GL_LINEAR,GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MAX_LEVEL,0); glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_COMPARE_MODE,GL_COMPARE_REF_TO_TEXTURE); glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_COMPARE_FUNC,GL_LEQUAL);
    for(int i=0;i<3;i++){ if(!shadowFbo[i]) glGenFramebuffers(1,&shadowFbo[i]); glBindFramebuffer(GL_FRAMEBUFFER,shadowFbo[i]); glFramebufferTextureLayer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,shadowTex,0,i); GLenum none=GL_NONE; glDrawBuffers(1,&none); glReadBuffer(GL_NONE); glDepthMask(GL_TRUE); glClear(GL_DEPTH_BUFFER_BIT); } glBindFramebuffer(GL_FRAMEBUFFER,0); }

  // ---------------------------------------------------------------- materials
  int material(const std::string& n){ auto it=matId.find(n); if(it!=matId.end()) return it->second; Material m; m.name=n; auto c=matCfg.find(n);
    if(c!=matCfg.end()){ m.mpt=c->second[0]; m.nstr=c->second[1]; m.emi={c->second[2],c->second[3],c->second[4]}; } else if(n=="fire") m.emi={6,6,6}; else if(n=="window_glow") m.emi={3.5f,3.5f,3.5f}; else if(n=="rune_glow") m.emi={5,5,5};
    if(n=="wood") m.tint={.60f,.62f,.66f}; // the raw albedo is too orange for weathered oak
    auto has=[&](const char* s){return n.find(s)!=std::string::npos;};
    if(has("_marble")){ m.kind=1; m.tri=true; } else if(has("cloth")||n=="leaves"||n=="hay"){ m.kind=2; m.twoSided=true; } else if(n=="water") m.kind=3; else if(n=="fire"){ m.kind=4; m.twoSided=true; } else if(has("_glow")) m.kind=5; else if(n=="stone_rough"){ m.kind=6; m.tri=true; } else if(n=="iron"||n=="steel"||n=="gold") m.kind=7; else if(n=="chess_floor") m.kind=1;
    struct Img { unsigned char* d=nullptr; int w=0,h=0; }; const char* suf[3]={"_albedo.jpg","_normal.png","_orm.jpg"}; std::future<Img> fu[3];
    for(int i=0;i<3;i++){ std::string p=assets+"/textures/"+n+suf[i]; fu[i]=std::async(std::launch::async,[p]{ Img g; int c; stbi_set_flip_vertically_on_load_thread(1); if(FILE* f=std::fopen(p.c_str(),"rb")){ g.d=stbi_load_from_file(f,&g.w,&g.h,&c,4); std::fclose(f); } return g; }); }
    Fallback fb{"",{.5f,.48f,.45f},.8f,0}; for(auto&f:FB) if(n==f.n) fb=f; auto s=[](float v){ return (unsigned char)(255*std::pow(clampf(v,0,1),1/2.2f)+.5f); };
    unsigned char def[3][4]={{s(fb.c.x),s(fb.c.y),s(fb.c.z),255},{128,128,255,255},{255,(unsigned char)(fb.rough*255),(unsigned char)(fb.metal*255),255}};
    static float aniso=-1; if(aniso<0){ aniso=1; GLint ne=0; glGetIntegerv(GL_NUM_EXTENSIONS,&ne); for(GLint i=0;i<ne;i++){ const char* e=(const char*)glGetStringi(GL_EXTENSIONS,i); if(e&&std::strstr(e,"texture_filter_anisotropic")){ glGetFloatv(0x84FF,&aniso); break; } } }
    glActiveTexture(GL_TEXTURE0); for(int i=0;i<3;i++){ Img g=fu[i].get(); glGenTextures(1,&m.tex[i]); glBindTexture(GL_TEXTURE_2D,m.tex[i]); glPixelStorei(GL_UNPACK_ALIGNMENT,4); glTexImage2D(GL_TEXTURE_2D,0,i==0?GL_SRGB8_ALPHA8:GL_RGBA8,g.d?g.w:1,g.d?g.h:1,0,GL_RGBA,GL_UNSIGNED_BYTE,g.d?g.d:def[i]); glGenerateMipmap(GL_TEXTURE_2D); texParam(GL_TEXTURE_2D,GL_LINEAR_MIPMAP_LINEAR,GL_LINEAR,GL_REPEAT); if(aniso>1) glTexParameterf(GL_TEXTURE_2D,0x84FE,std::min(aniso,8.f)); if(g.d) stbi_image_free(g.d); }
    glBindTexture(GL_TEXTURE_2D,0); int id=(int)mats.size(); mats.push_back(m); matId[n]=id; return id; }

  // ---------------------------------------------------------------- models
  ModelHandle upload(const ModelData& md,bool st){ Model M; M.alive=true; M.stat=st;
    for(auto&p:md.parts){ if(p.mesh.i.empty()) continue; Part q; q.mat=material(p.material); const auto& v=p.mesh.v; std::vector<uint32_t> ix; const std::vector<uint32_t>* src=&p.mesh.i;
      if(st){ const float C=20; std::map<std::pair<int,int>,std::vector<uint32_t>> cell; for(size_t t=0;t+2<p.mesh.i.size();t+=3){ Vec3 c=(v[p.mesh.i[t]].pos+v[p.mesh.i[t+1]].pos+v[p.mesh.i[t+2]].pos)*(1/3.f); auto& L=cell[{(int)std::floor(c.x/C),(int)std::floor(c.z/C)}]; L.insert(L.end(),{p.mesh.i[t],p.mesh.i[t+1],p.mesh.i[t+2]}); }
        for(auto&[k,L]:cell){ Chunk c; c.count=(GLsizei)L.size(); c.offset=ix.size()*4; for(auto i:L) c.box.add(v[i].pos); ix.insert(ix.end(),L.begin(),L.end()); q.chunks.push_back(c); } src=&ix; }
      else { Chunk c; c.count=(GLsizei)p.mesh.i.size(); c.offset=0; for(auto&x:v) c.box.add(x.pos); q.chunks.push_back(c); }
      for(auto&c:q.chunks){ q.box.add(c.box.lo); q.box.add(c.box.hi); } M.box.add(q.box.lo); M.box.add(q.box.hi);
      glGenVertexArrays(1,&q.vao); glGenBuffers(1,&q.vbo); glGenBuffers(1,&q.ibo); glBindVertexArray(q.vao); glBindBuffer(GL_ARRAY_BUFFER,q.vbo); glBufferData(GL_ARRAY_BUFFER,v.size()*sizeof(Vertex),v.data(),GL_STATIC_DRAW); glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,q.ibo); glBufferData(GL_ELEMENT_ARRAY_BUFFER,src->size()*4,src->data(),GL_STATIC_DRAW);
      const int n[4]={3,3,4,2}; const size_t o[4]={offsetof(Vertex,pos),offsetof(Vertex,normal),offsetof(Vertex,tangent),offsetof(Vertex,uv)}; for(int i=0;i<4;i++){ glEnableVertexAttribArray(i); glVertexAttribPointer(i,n[i],GL_FLOAT,GL_FALSE,sizeof(Vertex),(void*)o[i]); } glBindVertexArray(0); glBindBuffer(GL_ARRAY_BUFFER,0); M.parts.push_back(std::move(q)); }
    for(size_t i=0;i<models.size();i++) if(!models[i].alive){ models[i]=std::move(M); return (int)i; } models.push_back(std::move(M)); return (int)models.size()-1; }
  void destroy(ModelHandle h){ if(h<0||h>=(int)models.size()||!models[h].alive) return; for(auto&p:models[h].parts){ glDeleteVertexArrays(1,&p.vao); glDeleteBuffers(1,&p.vbo); glDeleteBuffers(1,&p.ibo); } models[h]=Model{}; }
  std::vector<GLsizei> mc; std::vector<const void*> mo;
  void drawPart(const Part& p,const Frustum& f,const Mat4& m){ mc.clear(); mo.clear(); size_t end=(size_t)-1;
    for(auto&c:p.chunks){ if(p.chunks.size()>1&&!f.hit(transformed(c.box,m))) continue; if(end==c.offset) mc.back()+=c.count; else { mc.push_back(c.count); mo.push_back((const void*)c.offset); } end=c.offset+(size_t)c.count*4; }
    if(mc.empty()) return; glBindVertexArray(p.vao); if(mc.size()==1) glDrawElements(GL_TRIANGLES,mc[0],GL_UNSIGNED_INT,mo[0]); else glMultiDrawElements(GL_TRIANGLES,mc.data(),GL_UNSIGNED_INT,mo.data(),(GLsizei)mc.size()); draws++; }

  // ---------------------------------------------------------------- passes
  void fs(){ glBindVertexArray(vaoEmpty); glDrawArrays(GL_TRIANGLES,0,3); }
  void target(GLuint f,int w,int h){ glBindFramebuffer(GL_FRAMEBUFFER,f); glViewport(0,0,w,h); }
  void envUniforms(Prog& p){ p.v3("uSunDir",normalize(env.sunDir)); p.v3("uSunCol",env.sunColor*(env.sunIntensity*.42f)); p.v3("uZenith",env.skyZenith); p.v3("uHorizon",env.skyHorizon); p.v3("uGround",env.ground); p.v3("uFogCol",env.fogColor); p.f("uCloud",env.cloudCover); p.i("uIndoor",env.indoor); p.tex("uNoise",GL_TEXTURE_2D,noise); p.f("uTime",time); }
  void cubemaps(){ if(cubeValid&&same(cubeEnv,env)) return; cubeValid=true; cubeEnv=env; glDisable(GL_DEPTH_TEST); glDisable(GL_BLEND); glDisable(GL_CULL_FACE); glBindFramebuffer(GL_FRAMEBUFFER,fboCube); GLenum b=GL_COLOR_ATTACHMENT0; glDrawBuffers(1,&b);
    auto face=[&](GLuint t,int f,int m,int s){ glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_CUBE_MAP_POSITIVE_X+f,t,m); glViewport(0,0,s,s); };
    pCubeSky.use(); envUniforms(pCubeSky); for(int f=0;f<6;f++){ face(skyCube,f,0,CUBE); pCubeSky.m3("uFace",CUBE_FACE[f]); fs(); } glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_CUBE_MAP,skyCube); glGenerateMipmap(GL_TEXTURE_CUBE_MAP);
    pCubeFilter.use(); pCubeFilter.tex("uSrc",GL_TEXTURE_CUBE_MAP,skyCube); pCubeFilter.i("uIrr",0); for(int m=0;m<CUBE_MIPS;m++) for(int f=0;f<6;f++){ face(specCube,f,m,CUBE>>m); pCubeFilter.f("uRough",m/(float)(CUBE_MIPS-1)); pCubeFilter.m3("uFace",CUBE_FACE[f]); fs(); }
    pCubeFilter.i("uIrr",1); for(int f=0;f<6;f++){ face(irrCube,f,0,16); pCubeFilter.m3("uFace",CUBE_FACE[f]); fs(); } }
  void shadows(const Mat4& V){ if(set.shadowQuality<=0) return; static const float S[4][3]={{8,30,110},{10,36,130},{12,48,200},{14,60,260}}; const float* sp=S[std::clamp(set.shadowQuality,0,3)];
    Vec3 L=normalize(env.sunDir); Mat4 iv=inverse(V); float ty=std::tan(cam.fovY/2),tx=ty*W/(float)H,n=cam.znear,k=tx*tx+ty*ty; Mat4 lv=Mat4::lookAt(L,{0,0,0},std::fabs(L.y)>.98f?Vec3{0,0,1}:Vec3{0,1,0});
    glDisable(GL_BLEND); glEnable(GL_DEPTH_TEST); glDepthFunc(GL_LEQUAL); glDepthMask(GL_TRUE); glEnable(GL_DEPTH_CLAMP); glEnable(GL_POLYGON_OFFSET_FILL); glPolygonOffset(1.6f,2.5f); pShadow.use(); pShadow.f("uTime",time); pShadow.tex("uNoise",GL_TEXTURE_2D,noise); glViewport(0,0,shadowRes,shadowRes);
    for(int c=0;c<3;c++){ // bounding sphere of the slice, snapped to texels: no shimmering
      float f=sp[c]; split[c]=f; float cz=std::min(f,.5f*(n+f)*(1+k)); float R=std::max(std::sqrt((f-cz)*(f-cz)+f*f*k),std::sqrt((n-cz)*(n-cz)+n*n*k)); R=std::ceil(R*8)/8; float texel=2*R/shadowRes; stexel[c]=texel;
      Vec3 lc=mulPoint(lv,mulPoint(iv,{0,0,-cz})); lc.x=std::floor(lc.x/texel)*texel; lc.y=std::floor(lc.y/texel)*texel; svp[c]=Mat4::ortho(lc.x-R,lc.x+R,lc.y-R,lc.y+R,-lc.z-R-NEARPAD,-lc.z+R+20)*lv; n=f*.85f;
      glBindFramebuffer(GL_FRAMEBUFFER,shadowFbo[c]); glClear(GL_DEPTH_BUFFER_BIT); pShadow.m4("uVP",svp[c]); Frustum fr(svp[c],true);
      for(auto&it:items){ if(!it.p.castShadow||it.p.dissolve>=1||!fr.hit(it.box)||length(it.box.hi-it.box.lo)<texel*3) continue; pShadow.m4("uM",it.m); pShadow.f("uDissolve",it.p.dissolve);
        for(auto&p:models[it.h].parts){ const Material& mt=mats[p.mat]; if(mt.kind==4||mt.kind==3) continue; if(mt.twoSided) glDisable(GL_CULL_FACE); else { glEnable(GL_CULL_FACE); glCullFace(GL_BACK); } drawPart(p,fr,it.m); } } }
    glDisable(GL_POLYGON_OFFSET_FILL); glDisable(GL_DEPTH_CLAMP); }
  void shadowUniforms(Prog& p){ p.tex("uShadow",GL_TEXTURE_2D_ARRAY,shadowTex); p.m4v("uSVP",svp,3); p.v4("uSplit",split[0],split[1],split[2],0); p.v3("uSTexel",{stexel[0],stexel[1],stexel[2]}); p.i("uShadowQ",set.shadowQuality); }
  void gbuffer(const Mat4& VP){ target(fG,rw,rh); glEnable(GL_DEPTH_TEST); glDepthFunc(GL_LEQUAL); glDepthMask(GL_TRUE); glDisable(GL_BLEND); glClearColor(0,0,0,0); glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT); Frustum fr(VP); struct D{ const Item* it; const Part* p; float z; }; std::vector<D> ds;
    for(auto&it:items){ if(it.p.dissolve>=1||!fr.hit(it.box)) continue; for(auto&p:models[it.h].parts){ Aabb b=transformed(p.box,it.m); if(mats[p.mat].kind!=4&&fr.hit(b)) ds.push_back({&it,&p,length((b.lo+b.hi)*.5f-cam.pos)}); } }
    std::sort(ds.begin(),ds.end(),[](const D&a,const D&b){ return a.p->mat!=b.p->mat?a.p->mat<b.p->mat:a.z<b.z; }); pGeom.use(); pGeom.m4("uVP",VP); pGeom.v3("uCam",cam.pos); pGeom.f("uTime",time); pGeom.tex("uNoise",GL_TEXTURE_2D,noise); int cur=-1; const Item* ci=nullptr;
    for(auto&d:ds){ const Material& m=mats[d.p->mat];
      if(d.p->mat!=cur){ cur=d.p->mat; pGeom.tex("uAlb",GL_TEXTURE_2D,m.tex[0]); pGeom.tex("uNrm",GL_TEXTURE_2D,m.tex[1]); pGeom.tex("uOrm",GL_TEXTURE_2D,m.tex[2]); pGeom.f("uNStr",m.nstr); pGeom.v3("uMatEmi",m.emi); pGeom.i("uTri",m.tri); if(m.twoSided) glDisable(GL_CULL_FACE); else { glEnable(GL_CULL_FACE); glCullFace(GL_BACK); } }
      if(d.it!=ci){ ci=d.it; pGeom.m4("uM",ci->m); Mat4 iv=inverse(ci->m); float n[9]={iv.m[0],iv.m[4],iv.m[8],iv.m[1],iv.m[5],iv.m[9],iv.m[2],iv.m[6],iv.m[10]}; pGeom.m3("uN",n); pGeom.v3("uEmi",ci->p.emissive); pGeom.f("uFlash",clampf(ci->p.flash,0,1)); pGeom.f("uDissolve",clampf(ci->p.dissolve,0,1)); }
      pGeom.i("uKind",m.kind==1&&!models[ci->h].stat?9:m.kind); pGeom.f("uUV",ci->p.uvScale/m.mpt); pGeom.v3("uTint",ci->p.tint*m.tint); drawPart(*d.p,fr,ci->m); }
    glDisable(GL_CULL_FACE); glDisable(GL_DEPTH_TEST); glDepthMask(GL_FALSE); }
  void firePass(const Mat4& VP){ // flames: camera-facing cards, premultiplied blending, depth tested but not written
    Frustum fr(VP); bool on=false; for(auto&it:items){ if(it.p.dissolve>=1||!fr.hit(it.box)) continue; for(auto&p:models[it.h].parts){ const Material& m=mats[p.mat]; if(m.kind!=4) continue;
      if(!on){ on=true; target(fFwd,rw,rh); glEnable(GL_DEPTH_TEST); glDepthFunc(GL_LEQUAL); glDepthMask(GL_FALSE); glDisable(GL_CULL_FACE); glEnable(GL_BLEND); glBlendFunc(GL_ONE,GL_ONE_MINUS_SRC_ALPHA); pFire.use(); pFire.m4("uVP",VP); pFire.v3("uCam",cam.pos); pFire.f("uTime",time); pFire.tex("uNoise",GL_TEXTURE_2D,noise); }
      pFire.tex("uAlb",GL_TEXTURE_2D,m.tex[0]); pFire.v3("uMatEmi",m.emi); pFire.v3("uTint",it.p.tint); pFire.f("uDissolve",clampf(it.p.dissolve,0,1)); pFire.m4("uM",it.m); drawPart(p,fr,it.m); } }
    glDisable(GL_DEPTH_TEST); }
  std::vector<PointLight> pickLights(const Frustum& fr){ struct S{ float s; PointLight l; }; std::vector<S> v;
    for(auto&l:lights){ Vec3 r{l.radius,l.radius,l.radius}; Aabb b{l.pos-r,l.pos+r}; if(l.intensity<=0||!fr.hit(b)) continue; float d=std::max(0.f,length(l.pos-cam.pos)-l.radius*.5f); v.push_back({l.intensity*(l.color.x+l.color.y+l.color.z)*l.radius/(4+d*d),l}); }
    std::sort(v.begin(),v.end(),[](const S&a,const S&b){return a.s>b.s;}); std::vector<PointLight> o; size_t cap=(size_t)std::clamp(set.maxLights,1,MAXL); float cut=v.size()>cap?v[cap].s:0;
    for(size_t i=0;i<v.size()&&i<cap;i++){ PointLight l=v[i].l; if(cut>0) l.intensity*=smooth((v[i].s/cut-1)/.35f); // fades out before it is dropped, so no popping
      if(l.flicker){ float p=std::fmod(std::fabs(l.pos.x*12.7f+l.pos.z*7.3f+l.pos.y*3.1f),100.f); l.intensity*=.88f+.07f*std::sin(time*7.3f+p)+.05f*std::sin(time*12.9f+p*2.3f)+.05f*std::sin(time*3.1f+p*1.7f); l.pos+=Vec3{std::sin(time*8.1f+p),std::sin(time*9.7f+p),std::cos(time*6.9f+p)}*.025f; } o.push_back(l); } return o; }
  void blurPass(GLuint src,GLuint dst,int r){ target(dst,hw,hh); Prog& p=pBlur; p.use(); p.tex("uSrc",GL_TEXTURE_2D,src); p.tex("uDepth",GL_TEXTURE_2D,tDepth); p.v2("uPx",1.f/hw,1.f/hh); p.f("uNear",cam.znear); p.f("uFar",cam.zfar); p.i("uRad",r); fs(); }
  void down(GLuint src,int w,int h,bool first){ pDown.use(); pDown.tex("uSrc",GL_TEXTURE_2D,src); pDown.v2("uPx",1.f/w,1.f/h); pDown.i("uFirst",first); fs(); }
  void gbufTex(Prog& p){ p.tex("uAlb",GL_TEXTURE_2D,tAlb); p.tex("uNor",GL_TEXTURE_2D,tNor); p.tex("uOrm",GL_TEXTURE_2D,tOrm); p.tex("uDepth",GL_TEXTURE_2D,tDepth); }
  void frame(){
    Mat4 V=Mat4::lookAt(cam.pos,cam.target,cam.up),P=Mat4::perspective(cam.fovY,(float)W/H,cam.znear,cam.zfar),VP=P*V,IP=inverse(P),IVP=inverse(V)*IP; Vec3 fwd=normalize(cam.target-cam.pos),right{V.m[0],V.m[4],V.m[8]},up{V.m[1],V.m[5],V.m[9]}; float v3[9]={V.m[0],V.m[1],V.m[2],V.m[4],V.m[5],V.m[6],V.m[8],V.m[9],V.m[10]}; Vec3 sunL=env.sunColor*env.sunIntensity;
    glDisable(GL_SCISSOR_TEST); glDisable(GL_STENCIL_TEST); glDisable(GL_FRAMEBUFFER_SRGB); glColorMask(1,1,1,1); glEnable(GL_TEXTURE_CUBE_MAP_SEAMLESS); glPolygonMode(GL_FRONT_AND_BACK,GL_FILL); glFrontFace(GL_CCW); glClearDepth(1); glBlendEquation(GL_FUNC_ADD); for(int i=0;i<16;i++) glBindSampler(i,0);
    for(auto&it:items) it.box=transformed(models[it.h].box,it.m);
    cubemaps(); shadowTargets(); shadows(V); gbuffer(VP);
    if(set.ssao){ target(fAo[0],hw,hh); pSsao.use(); pSsao.tex("uDepth",GL_TEXTURE_2D,tDepth); pSsao.tex("uNor",GL_TEXTURE_2D,tNor); pSsao.m4("uIP",IP); pSsao.m4("uP",P); pSsao.m3("uV",v3); fs(); blurPass(tAo[0],fAo[1],2); }
    GLuint ao=set.ssao?tAo[1]:white;
    { target(fHdr,rw,rh); Prog& p=pLight; p.use(); envUniforms(p); shadowUniforms(p); gbufTex(p); p.tex("uEmi",GL_TEXTURE_2D,tEmi); p.tex("uAO",GL_TEXTURE_2D,ao); p.tex("uSpec",GL_TEXTURE_CUBE_MAP,specCube); p.tex("uIrr",GL_TEXTURE_CUBE_MAP,irrCube); p.m4("uIVP",IVP); p.v3("uCam",cam.pos); p.v3("uFwd",fwd); p.f("uAmb",env.ambient); p.v3("uSunL",sunL); p.v3("uRight",right);
      auto L=pickLights(Frustum(VP)); p.i("uNL",(int)L.size()); float a[MAXL*4],b[MAXL*3]; for(size_t i=0;i<L.size();i++){ a[i*4]=L[i].pos.x; a[i*4+1]=L[i].pos.y; a[i*4+2]=L[i].pos.z; a[i*4+3]=L[i].radius; b[i*3]=L[i].color.x*L[i].intensity; b[i*3+1]=L[i].color.y*L[i].intensity; b[i*3+2]=L[i].color.z*L[i].intensity; }
      if(!L.empty()){ glUniform4fv(p.loc("uLP"),(GLsizei)L.size(),a); glUniform3fv(p.loc("uLC"),(GLsizei)L.size(),b); } fs(); }
    if(set.shadowQuality>=2){ // screen space reflections for polished surfaces
      target(fHalf,hw,hh); down(tHdr,rw,rh,false); glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D,tHalf); glGenerateMipmap(GL_TEXTURE_2D);
      target(fSsr[0],hw,hh); pSsr.use(); gbufTex(pSsr); pSsr.tex("uHDR",GL_TEXTURE_2D,tHalf); pSsr.m4("uIP",IP); pSsr.m4("uP",P); pSsr.m3("uV",v3); fs(); blurPass(tSsr[0],fSsr[1],1);
      target(fHdr,rw,rh); glEnable(GL_BLEND); glBlendFunc(GL_ONE,GL_ONE); Prog& p=pSsrApply; p.use(); gbufTex(p); p.tex("uSSR",GL_TEXTURE_2D,tSsr[1]); p.tex("uAO",GL_TEXTURE_2D,ao); p.tex("uSpec",GL_TEXTURE_CUBE_MAP,specCube); p.m4("uIVP",IVP); p.v3("uCam",cam.pos); p.f("uAmb",env.ambient); fs(); glDisable(GL_BLEND); }
    bool vol=set.volumetric&&set.shadowQuality>0&&env.sunIntensity>.01f;
    if(vol){ target(fVol[0],hw,hh); Prog& p=pVol; p.use(); shadowUniforms(p); p.tex("uNoise",GL_TEXTURE_2D,noise); p.f("uTime",time); p.tex("uDepth",GL_TEXTURE_2D,tDepth); p.m4("uIVP",IVP); p.v3("uCam",cam.pos); p.v3("uFwd",fwd); p.v3("uSunDir",normalize(env.sunDir)); p.v3("uSunL",sunL); p.f("uFogD",std::max(env.fogDensity,.0015f)*(env.indoor?2.5f:1.f)); p.f("uFogH",std::max(env.fogHeight,1.f)); fs(); blurPass(tVol[0],fVol[1],3); }
    { target(fHdr,rw,rh); glEnable(GL_BLEND); glBlendFunc(GL_ONE,GL_SRC_ALPHA); Prog& p=pFog; p.use(); envUniforms(p); p.tex("uDepth",GL_TEXTURE_2D,tDepth); p.tex("uVol",GL_TEXTURE_2D,vol?tVol[1]:white); p.f("uVolOn",vol); p.m4("uIVP",IVP); p.v3("uCam",cam.pos); p.f("uFogD",env.fogDensity); p.f("uFogH",std::max(env.fogHeight,1.f)); p.v3("uSunL",sunL); fs(); }
    firePass(VP);
    if(!parts.empty()){ target(fHdr,rw,rh); glEnable(GL_BLEND); std::vector<std::pair<float,int>> o(parts.size()); for(size_t i=0;i<parts.size();i++) o[i]={-dot(parts[i].pos-cam.pos,fwd),(int)i}; std::sort(o.begin(),o.end()); std::vector<float> b; b.reserve(parts.size()*10);
      for(auto&k:o){ if(k.first>-cam.znear) continue; const Particle& q=parts[k.second]; b.insert(b.end(),{q.pos.x,q.pos.y,q.pos.z,q.size,q.color.x,q.color.y,q.color.z,q.color.w,q.rot,(float)(int)q.kind}); }
      if(!b.empty()){ glBlendFunc(GL_ONE,GL_ONE_MINUS_SRC_ALPHA); Prog& p=pPart; p.use(); p.m4("uVP",VP); p.v3("uRight",right); p.v3("uUp",up); p.v3("uCam",cam.pos); p.v3("uFwd",fwd); p.tex("uDepth",GL_TEXTURE_2D,tDepth); p.tex("uNoise",GL_TEXTURE_2D,noise); p.f("uTime",time); p.v2("uRes",(float)rw,(float)rh); p.f("uNear",cam.znear); p.f("uFar",cam.zfar);
        p.v3("uAmbC",(env.skyZenith+env.skyHorizon)*(.5f*env.ambient*(env.indoor?.3f:1.f))); p.v3("uSunL",sunL*(env.indoor?.3f:1.f)); glBindVertexArray(vaoPart); glBindBuffer(GL_ARRAY_BUFFER,vboPart); glBufferData(GL_ARRAY_BUFFER,b.size()*4,b.data(),GL_STREAM_DRAW); glDrawArraysInstanced(GL_TRIANGLE_STRIP,0,4,(GLsizei)(b.size()/10)); draws++; } }
    glDisable(GL_BLEND); bool bl=set.bloom||blur>0;
    if(bl){ for(int i=0;i<BLOOM;i++){ target(fBl[i],bw[i],bh[i]); down(i?tBl[i-1]:tHdr,i?bw[i-1]:rw,i?bh[i-1]:rh,i==0); } glEnable(GL_BLEND); glBlendFunc(GL_ONE_MINUS_SRC_ALPHA,GL_SRC_ALPHA); pUp.use();
      for(int i=BLOOM-2;i>=0;i--){ target(fBl[i],bw[i],bh[i]); pUp.tex("uSrc",GL_TEXTURE_2D,tBl[i+1]); pUp.v2("uPx",1.f/bw[i+1],1.f/bh[i+1]); pUp.f("uMix",blur>0?lerp(.42f,i==0?.05f:i==1?.35f:.80f,clampf(blur*2,0,1)):.42f); fs(); } glDisable(GL_BLEND); }
    { target(fLdr,rw,rh); Prog& p=pFinal; p.use(); p.tex("uHDR",GL_TEXTURE_2D,tHdr); p.tex("uBloom",GL_TEXTURE_2D,bl?tBl[0]:white); p.f("uExp",env.exposure*set.brightness); p.f("uBloomK",set.bloom?.075f:0.f); p.f("uBlur",clampf(blur,0,1)); p.f("uHit",clampf(hit,0,1)); fs(); }
    { target(0,W,H); Prog& p=pFxaa; p.use(); p.tex("uSrc",GL_TEXTURE_2D,tLdr); p.v2("uPx",1.f/rw,1.f/rh); p.i("uOn",set.fxaa); p.f("uTime",time); fs(); }
    // leave a neutral state for the UI pass and whoever draws next
    for(int i=0;i<16;i++){ glActiveTexture(GL_TEXTURE0+i); glBindTexture(GL_TEXTURE_2D,0); glBindTexture(GL_TEXTURE_CUBE_MAP,0); glBindTexture(GL_TEXTURE_2D_ARRAY,0); } glActiveTexture(GL_TEXTURE0); glBindVertexArray(0); glBindBuffer(GL_ARRAY_BUFFER,0); glUseProgram(0); glDepthMask(GL_TRUE); glDisable(GL_DEPTH_TEST); glDisable(GL_CULL_FACE); glDisable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA); }
  void shutdown(){ if(!ok) return; for(size_t i=0;i<models.size();i++) destroy((int)i); for(auto&m:mats) glDeleteTextures(3,m.tex); GLuint t[]={tAlb,tNor,tOrm,tEmi,tDepth,tHdr,tAo[0],tAo[1],tVol[0],tVol[1],tHalf,tSsr[0],tSsr[1],tLdr,noise,white,skyCube,specCube,irrCube,shadowTex}; glDeleteTextures(20,t); glDeleteTextures(BLOOM,tBl);
    GLuint f[]={fG,fHdr,fAo[0],fAo[1],fVol[0],fVol[1],fHalf,fSsr[0],fSsr[1],fFwd,fLdr,fboCube,shadowFbo[0],shadowFbo[1],shadowFbo[2]}; glDeleteFramebuffers(15,f); glDeleteFramebuffers(BLOOM,fBl); glDeleteVertexArrays(1,&vaoEmpty); glDeleteVertexArrays(1,&vaoPart); glDeleteBuffers(1,&vboPart);
    for(Prog* p:{&pGeom,&pShadow,&pCubeSky,&pCubeFilter,&pSsao,&pBlur,&pLight,&pSsr,&pSsrApply,&pVol,&pFog,&pPart,&pDown,&pUp,&pFinal,&pFxaa,&pFire}) p->free(); ok=false; }
};
Renderer::Renderer():d(std::make_unique<Impl>()){} Renderer::~Renderer(){ d->shutdown(); }
bool Renderer::init(const std::string& a,const std::string& s,int w,int h){ d->assets=a; d->shaders=s; d->W=std::max(1,w); d->H=std::max(1,h); return d->init(); }
void Renderer::resize(int w,int h){ if(w<1||h<1||(w==d->W&&h==d->H)) return; d->W=w; d->H=h; d->targets(); }
void Renderer::setSettings(const GfxSettings& s){ bool re=std::fabs(s.renderScale-d->set.renderScale)>1e-3f; d->set=s; if(re) d->targets(); }
ModelHandle Renderer::upload(const ModelData& m,bool st){ return d->ok?d->upload(m,st):-1; }
void Renderer::destroy(ModelHandle h){ d->destroy(h); }
void Renderer::begin(const Camera& c,const Environment& e,float t){ d->cam=c; d->env=e; d->time=std::fmod(t,3600.f); d->items.clear(); d->lights.clear(); d->parts.clear(); d->draws=0; }
void Renderer::draw(ModelHandle h,const Mat4& m,const DrawParams& p){ if(h<0||h>=(int)d->models.size()||!d->models[h].alive||d->models[h].parts.empty()) return; d->items.push_back({h,m,p,{}}); }
void Renderer::light(const PointLight& l){ d->lights.push_back(l); }
void Renderer::particles(const std::vector<Particle>& p){ d->parts.insert(d->parts.end(),p.begin(),p.end()); }
void Renderer::end(){ if(d->ok) d->frame(); d->blur=0; d->hit=0; d->lastDraws=d->draws; }
void Renderer::blurBackground(float a){ d->blur=a; } void Renderer::postHit(float a){ d->hit=a; }
bool Renderer::screenshot(const std::string& f){ size_t n=(size_t)d->W*d->H; std::vector<unsigned char> px(n*4); glBindFramebuffer(GL_READ_FRAMEBUFFER,0); glPixelStorei(GL_PACK_ALIGNMENT,4); glReadPixels(0,0,d->W,d->H,GL_RGBA,GL_UNSIGNED_BYTE,px.data()); for(size_t i=0;i<n;i++) for(int k=0;k<3;k++) px[i*3+k]=px[i*4+k]; px.resize(n*3);
  std::vector<unsigned char> fl(px.size()); size_t r=(size_t)d->W*3; for(int y=0;y<d->H;y++) std::memcpy(&fl[y*r],&px[(d->H-1-y)*r],r); return stbi_write_png(f.c_str(),d->W,d->H,3,fl.data(),(int)r)!=0; }
int Renderer::width() const { return d->W; } int Renderer::height() const { return d->H; } int Renderer::drawCalls() const { return d->lastDraws; }
}
