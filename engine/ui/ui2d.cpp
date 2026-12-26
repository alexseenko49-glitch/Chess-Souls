// Batched 2D overlay: rounded rects, images, text (exact-size bitmaps when small, distance fields when big), carved stone widgets.
#include "ui2d.h"
#include <glad/gl.h>
#include "stb_image.h"
#include "stb_truetype.h"
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iterator>
#include <unordered_map>
#include <vector>
namespace ce {
namespace {
enum Mode { M_RECT=0, M_IMAGE=1, M_GLYPH=2, M_SDF=3, M_SLAB=4, M_ENGRAVED=5, M_RELIEF=6, M_BAR=7 };
struct Vtx { float x,y,u,v,lx,ly; float c[4]; float p0[4]; float p1[4]; float mode; };
constexpr int ATLAS=2048, SDF_PX=96, SDF_PAD=13;
constexpr int SDF_MIN_PX=44;                 // real glyph size (framebuffer pixels) from which the distance field is used
constexpr size_t MAX_VERTS=6*4096;

std::vector<unsigned char> readFile(const std::string& p){
  std::error_code ec; std::filesystem::path fp(p);
  if(!std::filesystem::is_regular_file(fp,ec)) return {};
  std::ifstream f(fp,std::ios::binary); if(!f) return {};
  return std::vector<unsigned char>(std::istreambuf_iterator<char>(f),{});
}
// The renderer may have switched on stb's global vertical flip; detect it with a 1x2 image instead of touching its state.
bool stbFlips(){
  static const unsigned char ppm[]={'P','6',' ','1',' ','2',' ','2','5','5','\n',255,255,255,0,0,0}; int w,h,n;
  unsigned char* p=stbi_load_from_memory(ppm,sizeof ppm,&w,&h,&n,3); bool f=p&&p[0]==0; if(p) stbi_image_free(p); return f;
}
uint32_t nextCp(const std::string& s,size_t& i){
  unsigned char c=(unsigned char)s[i++];
  if(c<0x80) return c;
  int n=c>=0xF0?3:c>=0xE0?2:c>=0xC0?1:0; if(!n) return 0xFFFD;
  uint32_t cp=c&(0x3F>>n);
  while(n--){ if(i>=s.size()||((unsigned char)s[i]&0xC0)!=0x80) return 0xFFFD; cp=(cp<<6)|((unsigned char)s[i++]&0x3F); }
  return cp;
}
GLuint compile(GLenum type,const std::string& src,const char* name){
  GLuint s=glCreateShader(type); const char* p=src.c_str(); glShaderSource(s,1,&p,nullptr); glCompileShader(s);
  GLint ok=0; glGetShaderiv(s,GL_COMPILE_STATUS,&ok);
  if(!ok){ char log[4096]; glGetShaderInfoLog(s,sizeof log,nullptr,log); std::fprintf(stderr,"[ui] %s: %s\n",name,log); glDeleteShader(s); return 0; }
  return s;
}
struct Glyph { float u0=0,v0=0,u1=0,v1=0; float ox=0,oy=0,w=0,h=0; bool empty=true; };   // offsets in raster pixels from the pen/baseline
struct Tex { GLuint id=0; int w=0,h=0; };
struct FontData {
  std::vector<unsigned char> data; stbtt_fontinfo info{}; bool ok=false;
  float em=1;        // font units -> 1.0 of "size"
  float cap=0.7f, base=0.95f;                // cap height and baseline offset, in "size" units
  std::unordered_map<uint32_t,int> gi; std::unordered_map<uint64_t,int> kern;
  int glyph(uint32_t cp){ auto it=gi.find(cp); if(it!=gi.end()) return it->second;
    int g=stbtt_FindGlyphIndex(&info,(int)cp); if(!g&&cp>32) g=stbtt_FindGlyphIndex(&info,'?'); return gi[cp]=g; }
  int kerning(int a,int b){ uint64_t k=((uint64_t)a<<32)|(uint32_t)b; auto it=kern.find(k); if(it!=kern.end()) return it->second;
    return kern[k]=stbtt_GetGlyphKernAdvance(&info,a,b); }
};
}
struct UI2D::Impl {
  std::string dir; GLuint prog=0,vao=0,vbo=0,atlas=0; Tex stoneA,stoneB;
  GLint uScreen=-1,uTime=-1,uScale=-1;
  FontData fonts[2]; std::unordered_map<std::string,Tex> images; std::unordered_map<uint64_t,Glyph> glyphs;
  int penX=1,penY=1,shelf=0;
  std::vector<Vtx> v; GLuint curImage=0; bool active=false;
  int fbW=1920,fbH=1080; float s=1; double time=0;
  std::chrono::steady_clock::time_point t0=std::chrono::steady_clock::now();
  struct { GLboolean depth,cull,blend,scissor,srgb,stencil,depthMask,colorMask[4]; GLint prog,vao,vbo,activeTex,vp[4],sRGBf,dRGBf,sAf,dAf,eqRGB,eqA,unpack,tex[4],samp[4]; } st{};

  // ---- resources
  Tex upload(const unsigned char* px,int w,int h,bool premul,bool repeat){
    Tex t; t.w=w; t.h=h; std::vector<unsigned char> b(px,px+(size_t)w*h*4);
    if(premul) for(size_t i=0;i<b.size();i+=4) for(int k=0;k<3;k++) b[i+k]=(unsigned char)((b[i+k]*b[i+3]+127)/255);
    GLint prev=0,ua=4; glGetIntegerv(GL_TEXTURE_BINDING_2D,&prev); glGetIntegerv(GL_UNPACK_ALIGNMENT,&ua);
    glGenTextures(1,&t.id); glBindTexture(GL_TEXTURE_2D,t.id); glPixelStorei(GL_UNPACK_ALIGNMENT,1);
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,w,h,0,GL_RGBA,GL_UNSIGNED_BYTE,b.data()); glGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR); glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    GLint w_=repeat?GL_REPEAT:GL_CLAMP_TO_EDGE; glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,w_); glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,w_);
    glPixelStorei(GL_UNPACK_ALIGNMENT,ua); glBindTexture(GL_TEXTURE_2D,(GLuint)prev); return t;
  }
  Tex loadPng(const std::string& name,bool premul,bool repeat){
    auto f=readFile(dir+"/ui/"+name+".png"); if(f.empty()) return {};
    int w=0,h=0,n=0;
    unsigned char* px=stbi_load_from_memory(f.data(),(int)f.size(),&w,&h,&n,4); if(!px) return {};
    if(stbFlips()) for(int y=0;y<h/2;y++) std::swap_ranges(px+(size_t)y*w*4,px+(size_t)(y+1)*w*4,px+(size_t)(h-1-y)*w*4);
    Tex t=upload(px,w,h,premul,repeat); stbi_image_free(px); return t;
  }
  Tex& image(const std::string& name){
    auto it=images.find(name); if(it!=images.end()) return it->second;
    Tex t=loadPng(name,true,false); if(!t.id) std::fprintf(stderr,"[ui] missing image %s\n",name.c_str());
    return images[name]=t;
  }
  bool loadFont(FontData& f,const std::string& file,float wantCap,float base){
    f.data=readFile(dir+"/fonts/"+file); if(f.data.empty()){ std::fprintf(stderr,"[ui] missing font %s\n",file.c_str()); return false; }
    if(!stbtt_InitFont(&f.info,f.data.data(),stbtt_GetFontOffsetForIndex(f.data.data(),0))) return false;
    int x0,y0,x1,y1; f.em=stbtt_ScaleForMappingEmToPixels(&f.info,1.f);
    if(stbtt_GetCodepointBox(&f.info,'H',&x0,&y0,&x1,&y1)&&y1>0){ if(wantCap>0) f.em=wantCap/(float)y1; f.cap=y1*f.em; }
    f.base=base; return f.ok=true;
  }
  void clearAtlas(){
    glyphs.clear(); penX=penY=1; shelf=0; std::vector<unsigned char> z((size_t)ATLAS*ATLAS,0); GLint ua; glGetIntegerv(GL_UNPACK_ALIGNMENT,&ua);
    glPixelStorei(GL_UNPACK_ALIGNMENT,1); glActiveTexture(GL_TEXTURE3); glBindTexture(GL_TEXTURE_2D,atlas);
    glTexSubImage2D(GL_TEXTURE_2D,0,0,0,ATLAS,ATLAS,GL_RED,GL_UNSIGNED_BYTE,z.data()); glPixelStorei(GL_UNPACK_ALIGNMENT,ua);
  }
  // px = raster size; sdf glyphs are always rasterised at SDF_PX
  Glyph glyph(int font,int gi,int px,bool sdf){
    if(sdf) px=SDF_PX;
    uint64_t key=((uint64_t)font<<62)|((uint64_t)sdf<<61)|((uint64_t)px<<32)|(uint32_t)gi;
    auto it=glyphs.find(key); if(it!=glyphs.end()) return it->second;
    FontData& f=fonts[font]; float sc=f.em*px; int w=0,h=0,ox=0,oy=0; Glyph g;
    unsigned char* b=sdf?stbtt_GetGlyphSDF(&f.info,sc,gi,SDF_PAD,128,127.f/SDF_PAD,&w,&h,&ox,&oy):stbtt_GetGlyphBitmap(&f.info,sc,sc,gi,&w,&h,&ox,&oy);
    if(b&&w>0&&h>0&&w<ATLAS-2&&h<ATLAS-2){
      if(penX+w+2>ATLAS){ penX=1; penY+=shelf+2; shelf=0; }
      if(penY+h+2>ATLAS){ flush(); clearAtlas(); }
      GLint ua; glGetIntegerv(GL_UNPACK_ALIGNMENT,&ua); glPixelStorei(GL_UNPACK_ALIGNMENT,1); glActiveTexture(GL_TEXTURE3); glBindTexture(GL_TEXTURE_2D,atlas);
      glTexSubImage2D(GL_TEXTURE_2D,0,penX,penY,w,h,GL_RED,GL_UNSIGNED_BYTE,b); glPixelStorei(GL_UNPACK_ALIGNMENT,ua);
      g.empty=false; g.ox=(float)ox; g.oy=(float)oy; g.w=(float)w; g.h=(float)h;
      g.u0=(float)penX/ATLAS; g.v0=(float)penY/ATLAS; g.u1=(float)(penX+w)/ATLAS; g.v1=(float)(penY+h)/ATLAS;
      penX+=w+2; shelf=std::max(shelf,h);
    }
    if(b){ if(sdf) stbtt_FreeSDF(b,nullptr); else stbtt_FreeBitmap(b,nullptr); }
    return glyphs[key]=g;
  }
  // ---- batching
  void flush(){
    if(v.empty()||!prog){ v.clear(); return; }
    glUseProgram(prog); glBindVertexArray(vao); glBindBuffer(GL_ARRAY_BUFFER,vbo);
    glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D,curImage?curImage:stoneA.id);
    glActiveTexture(GL_TEXTURE3); glBindTexture(GL_TEXTURE_2D,atlas);
    glBufferData(GL_ARRAY_BUFFER,(GLsizeiptr)(MAX_VERTS*sizeof(Vtx)),nullptr,GL_STREAM_DRAW);
    glBufferSubData(GL_ARRAY_BUFFER,0,(GLsizeiptr)(v.size()*sizeof(Vtx)),v.data());
    glDrawArrays(GL_TRIANGLES,0,(GLsizei)v.size()); v.clear();
  }
  struct Q { float x,y,w,h; float u0=0,v0=0,u1=1,v1=1; float lx0=0,ly0=0,lx1=0,ly1=0; Vec4 ct{},cb{}; Vec4 p0{},p1{}; };   // framebuffer pixels
  void quad(Mode m,const Q& q){
    if(!active) return;
    if(v.size()+6>MAX_VERTS) flush();
    auto V=[&](int i,int j){ Vtx a; a.x=q.x+q.w*i; a.y=q.y+q.h*j; a.u=i?q.u1:q.u0; a.v=j?q.v1:q.v0; a.lx=i?q.lx1:q.lx0; a.ly=j?q.ly1:q.ly0;
      const Vec4& c=j?q.cb:q.ct; a.c[0]=c.x;a.c[1]=c.y;a.c[2]=c.z;a.c[3]=c.w;
      a.p0[0]=q.p0.x;a.p0[1]=q.p0.y;a.p0[2]=q.p0.z;a.p0[3]=q.p0.w; a.p1[0]=q.p1.x;a.p1[1]=q.p1.y;a.p1[2]=q.p1.z;a.p1[3]=q.p1.w; a.mode=(float)m; return a; };
    Vtx a=V(0,0),b=V(1,0),c=V(1,1),d=V(0,1); v.insert(v.end(),{a,b,c,a,c,d});
  }
  void img(const std::string& n,float x,float y,float w,float h,Vec4 tint,bool flip=false){
    if(!active) return;
    Tex t=image(n); if(!t.id) return; if(curImage!=t.id){ flush(); curImage=t.id; }
    Q q{x*s,y*s,w*s,h*s}; q.ct=q.cb=tint; if(flip) std::swap(q.u0,q.u1); quad(M_IMAGE,q);
  }
  // ---- text layout: calls fn(glyphIndex, penX in virtual pixels), returns the width
  template<class F> float layout(int fi,const std::string& str,float size,F&& fn){
    FontData& f=fonts[fi]; if(!f.ok) return 0;
    float x=0,k=f.em*size; int prev=0;
    for(size_t i=0;i<str.size();){ uint32_t cp=nextCp(str,i); if(cp=='\n'||cp=='\r') continue; int g=f.glyph(cp);
      if(prev) x+=f.kerning(prev,g)*k;
      fn(g,x); int adv=0,lsb=0; stbtt_GetGlyphHMetrics(&f.info,g,&adv,&lsb); x+=adv*k; prev=g; }
    return x;
  }
  float width(int fi,const std::string& s_,float size){ return layout(fi,s_,size,[](int,float){}); }
  static float alignX(float x,float w,Align a){ return a==Align::Center?x-w*0.5f:a==Align::Right?x-w:x; }
  // draws a run with one of the distance field modes. (x,base) = pen start, virtual pixels
  void sdfRun(int fi,const std::string& str,float x,float base,float size,Mode m,Vec4 c,Vec4 p1,float p0w,Vec2 stone={0,0}){
    float k=size*s/SDF_PX, range=SDF_PAD*k, texel=1.f/ATLAS;
    layout(fi,str,size,[&](int g,float pen){ Glyph q=glyph(fi,g,0,true); if(q.empty) return;
      Q r{(x+pen)*s+q.ox*k,base*s+q.oy*k,q.w*k,q.h*k,q.u0,q.v0,q.u1,q.v1}; r.ct=r.cb=c;
      r.lx0=r.x/s+stone.x; r.ly0=r.y/s+stone.y; r.lx1=(r.x+r.w)/s+stone.x; r.ly1=(r.y+r.h)/s+stone.y;
      r.p0={range,texel,texel,p0w}; r.p1=p1; quad(m,r); });
  }
  void bitmapRun(int fi,const std::string& str,float x,float base,float size,Vec4 c){
    int px=std::max(6,(int)std::lround(size*s)); float by=std::round(base*s);
    layout(fi,str,size,[&](int g,float pen){ Glyph q=glyph(fi,g,px,false); if(q.empty) return;
      Q r{std::round((x+pen)*s)+q.ox,by+q.oy,q.w,q.h,q.u0,q.v0,q.u1,q.v1}; r.ct=r.cb=c; quad(M_GLYPH,r); });
  }
  void run(int fi,const std::string& str,float x,float y,float size,Vec4 c,bool shadow){
    if(!active||!fonts[fi].ok||size<=0) return;
    float base=y+fonts[fi].base*size;
    if(size*s>=SDF_MIN_PX){
      if(shadow){ float px=size*s; sdfRun(fi,str,x+size*0.025f,base+size*0.045f,size,M_SDF,{0,0,0,0.78f*c.w},{px*0.030f,0,0,0},px*0.075f); }
      sdfRun(fi,str,x,base,size,M_SDF,c,{0,0,0,0},0.7f);
    } else {
      if(shadow){ float o=std::max(1.f/s,size*0.045f); Vec4 k{0,0,0,0.55f*c.w}; bitmapRun(fi,str,x+o,base+o,size,k); k.w*=0.6f; bitmapRun(fi,str,x,base+o*1.7f,size,k); bitmapRun(fi,str,x-o*0.7f,base,size,k); }
      bitmapRun(fi,str,x,base,size,c);
    }
  }
  void slab(float x,float y,float w,float h,float hover,float pressed,bool enabled,bool panel,float alpha,Vec2 so){
    const float m=panel?46.f:34.f; Q q{(x-m)*s,(y-m)*s,(w+2*m)*s,(h+2*m)*s};
    q.lx0=-w/2-m; q.lx1=w/2+m; q.ly0=-h/2-m; q.ly1=h/2+m; q.ct=q.cb={1,1,1,alpha};
    q.p0={w/2,h/2,hover,panel?1.f:0.f}; q.p1={so.x,so.y,pressed,enabled?1.f:0.f}; quad(M_SLAB,q);
  }
};
UI2D::UI2D():d(new Impl){} 
UI2D::~UI2D()=default;      // GL objects die with the context
bool UI2D::init(const std::string& assetDir,const std::string& shaderDir){
  Impl& I=*d; I.dir=assetDir;
  auto vs=readFile(shaderDir+"/ui.vert"),fs=readFile(shaderDir+"/ui.frag");
  if(vs.empty()||fs.empty()){ std::fprintf(stderr,"[ui] shaders not found in %s\n",shaderDir.c_str()); return false; }
  auto src=[](const auto& f){ std::string t(f.begin(),f.end());
#ifdef CE_GLES
    size_t e=t.find('\n'); t="#version 300 es\nprecision highp float; precision highp int; precision highp sampler2D;"+t.substr(e);   // replaces the desktop #version line
#endif
    return t; };
  GLuint a=compile(GL_VERTEX_SHADER,src(vs),"ui.vert"),b=compile(GL_FRAGMENT_SHADER,src(fs),"ui.frag");
  if(!a||!b) return false;
  I.prog=glCreateProgram(); glAttachShader(I.prog,a); glAttachShader(I.prog,b); glLinkProgram(I.prog); glDeleteShader(a); glDeleteShader(b);
  GLint ok=0; glGetProgramiv(I.prog,GL_LINK_STATUS,&ok);
  if(!ok){ char log[4096]; glGetProgramInfoLog(I.prog,sizeof log,nullptr,log); std::fprintf(stderr,"[ui] link: %s\n",log); glDeleteProgram(I.prog); I.prog=0; return false; }
  GLint pp=0,pv=0,pb=0,pa=0; glGetIntegerv(GL_CURRENT_PROGRAM,&pp); glGetIntegerv(GL_VERTEX_ARRAY_BINDING,&pv); glGetIntegerv(GL_ARRAY_BUFFER_BINDING,&pb); glGetIntegerv(GL_ACTIVE_TEXTURE,&pa);
  glUseProgram(I.prog); auto U=[&](const char* n){ return glGetUniformLocation(I.prog,n); };
  glUniform1i(U("uImage"),0); glUniform1i(U("uStoneA"),1); glUniform1i(U("uStoneB"),2); glUniform1i(U("uFont"),3);
  I.uScreen=U("uScreen"); I.uTime=U("uTime"); I.uScale=U("uScale");
  glGenVertexArrays(1,&I.vao); glGenBuffers(1,&I.vbo); glBindVertexArray(I.vao); glBindBuffer(GL_ARRAY_BUFFER,I.vbo);
  const int cnt[7]={2,2,2,4,4,4,1}; size_t off=0;
  for(int i=0;i<7;i++){ glEnableVertexAttribArray((GLuint)i); glVertexAttribPointer((GLuint)i,cnt[i],GL_FLOAT,GL_FALSE,sizeof(Vtx),(void*)off); off+=sizeof(float)*(size_t)cnt[i]; }
  glActiveTexture(GL_TEXTURE3); GLint pt=0; glGetIntegerv(GL_TEXTURE_BINDING_2D,&pt);
  glGenTextures(1,&I.atlas); glBindTexture(GL_TEXTURE_2D,I.atlas);
  glTexImage2D(GL_TEXTURE_2D,0,GL_R8,ATLAS,ATLAS,0,GL_RED,GL_UNSIGNED_BYTE,nullptr);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR); glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
  I.clearAtlas(); glBindTexture(GL_TEXTURE_2D,(GLuint)pt);
  const unsigned char greyA[4]={128,122,112,115},greyB[4]={128,128,0,128};
  I.stoneA=I.loadPng("stone_a",false,true); if(!I.stoneA.id) I.stoneA=I.upload(greyA,1,1,false,true);
  I.stoneB=I.loadPng("stone_b",false,true); if(!I.stoneB.id) I.stoneB=I.upload(greyB,1,1,false,true);
  glActiveTexture((GLenum)pa); glBindBuffer(GL_ARRAY_BUFFER,(GLuint)pb); glBindVertexArray((GLuint)pv); glUseProgram((GLuint)pp);
  bool t=I.loadFont(I.fonts[0],"RuslanDisplay-Regular.ttf",0.66f,0.86f), y=I.loadFont(I.fonts[1],"PTSerif-Regular.ttf",0,0.96f);
  if(!t&&y) I.loadFont(I.fonts[0],"PTSerif-Regular.ttf",0,0.96f);
  if(!y&&t) I.loadFont(I.fonts[1],"RuslanDisplay-Regular.ttf",0.66f,0.86f);
  return t||y;
}
void UI2D::begin(int w,int h){
  Impl& I=*d; I.fbW=std::max(w,1); I.fbH=std::max(h,1); I.s=I.fbH/1080.f; I.v.clear(); I.curImage=0;
  if(!I.prog) return;
  I.active=true; I.time=std::chrono::duration<double>(std::chrono::steady_clock::now()-I.t0).count();
  auto& S=I.st; S.depth=glIsEnabled(GL_DEPTH_TEST); S.cull=glIsEnabled(GL_CULL_FACE); S.blend=glIsEnabled(GL_BLEND); S.scissor=glIsEnabled(GL_SCISSOR_TEST);
  S.srgb=glIsEnabled(GL_FRAMEBUFFER_SRGB); S.stencil=glIsEnabled(GL_STENCIL_TEST); glGetBooleanv(GL_DEPTH_WRITEMASK,&S.depthMask); glGetBooleanv(GL_COLOR_WRITEMASK,S.colorMask);
  glGetIntegerv(GL_CURRENT_PROGRAM,&S.prog); glGetIntegerv(GL_VERTEX_ARRAY_BINDING,&S.vao); glGetIntegerv(GL_ARRAY_BUFFER_BINDING,&S.vbo); glGetIntegerv(GL_ACTIVE_TEXTURE,&S.activeTex); glGetIntegerv(GL_VIEWPORT,S.vp);
  glGetIntegerv(GL_BLEND_SRC_RGB,&S.sRGBf); glGetIntegerv(GL_BLEND_DST_RGB,&S.dRGBf); glGetIntegerv(GL_BLEND_SRC_ALPHA,&S.sAf); glGetIntegerv(GL_BLEND_DST_ALPHA,&S.dAf);
  glGetIntegerv(GL_BLEND_EQUATION_RGB,&S.eqRGB); glGetIntegerv(GL_BLEND_EQUATION_ALPHA,&S.eqA);
  for(int i=0;i<4;i++){ glActiveTexture(GL_TEXTURE0+(GLenum)i); glGetIntegerv(GL_TEXTURE_BINDING_2D,&S.tex[i]); glGetIntegerv(GL_SAMPLER_BINDING,&S.samp[i]); glBindSampler((GLuint)i,0); }
  glDisable(GL_DEPTH_TEST); glDisable(GL_CULL_FACE); glDisable(GL_SCISSOR_TEST); glDisable(GL_STENCIL_TEST); glDisable(GL_FRAMEBUFFER_SRGB); glDepthMask(GL_FALSE);
  glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE); glEnable(GL_BLEND); glBlendEquation(GL_FUNC_ADD); glBlendFunc(GL_ONE,GL_ONE_MINUS_SRC_ALPHA); glViewport(0,0,I.fbW,I.fbH);
  glUseProgram(I.prog); glUniform2f(I.uScreen,(float)I.fbW,(float)I.fbH); glUniform1f(I.uTime,(float)std::fmod(I.time,3600.0)); glUniform1f(I.uScale,I.s);
  glActiveTexture(GL_TEXTURE1); glBindTexture(GL_TEXTURE_2D,I.stoneA.id); glActiveTexture(GL_TEXTURE2); glBindTexture(GL_TEXTURE_2D,I.stoneB.id);
}
void UI2D::end(){
  Impl& I=*d; if(!I.active) return; I.flush(); I.active=false; auto& S=I.st;
  auto E=[](GLenum c,GLboolean on){ if(on) glEnable(c); else glDisable(c); };
  E(GL_DEPTH_TEST,S.depth); E(GL_CULL_FACE,S.cull); E(GL_BLEND,S.blend); E(GL_SCISSOR_TEST,S.scissor); E(GL_FRAMEBUFFER_SRGB,S.srgb); E(GL_STENCIL_TEST,S.stencil);
  glDepthMask(S.depthMask); glColorMask(S.colorMask[0],S.colorMask[1],S.colorMask[2],S.colorMask[3]);
  glBlendFuncSeparate((GLenum)S.sRGBf,(GLenum)S.dRGBf,(GLenum)S.sAf,(GLenum)S.dAf); glBlendEquationSeparate((GLenum)S.eqRGB,(GLenum)S.eqA);
  for(int i=0;i<4;i++){ glActiveTexture(GL_TEXTURE0+(GLenum)i); glBindTexture(GL_TEXTURE_2D,(GLuint)S.tex[i]); glBindSampler((GLuint)i,(GLuint)S.samp[i]); }
  glActiveTexture((GLenum)S.activeTex); glBindBuffer(GL_ARRAY_BUFFER,(GLuint)S.vbo); glBindVertexArray((GLuint)S.vao); glUseProgram((GLuint)S.prog); glViewport(S.vp[0],S.vp[1],S.vp[2],S.vp[3]);
}
float UI2D::width() const { return 1080.f*(float)d->fbW/(float)d->fbH; }
void UI2D::rect(float x,float y,float w,float h,Vec4 c,float r){
  float s=d->s; Impl::Q q{x*s,y*s,w*s,h*s}; q.lx0=-w/2;q.lx1=w/2;q.ly0=-h/2;q.ly1=h/2; q.ct=q.cb=c; q.p0={w/2,h/2,r,0}; d->quad(M_RECT,q);
}
void UI2D::gradient(float x,float y,float w,float h,Vec4 t,Vec4 b){
  float s=d->s; Impl::Q q{x*s,y*s,w*s,h*s}; q.ct=t; q.cb=b; q.p0={w/2,h/2,0,0}; d->quad(M_RECT,q);
}
void UI2D::image(const std::string& n,float x,float y,float w,float h,Vec4 t){ d->img(n,x,y,w,h,t); }
bool UI2D::hasImage(const std::string& n){ return d->prog&&d->image(n).id!=0; }
void UI2D::stoneButton(float x,float y,float w,float h,const std::string& label,float hover,float pressed,bool enabled,float fs){
  Impl& I=*d; if(!I.active) return; if(!enabled) hover=pressed=0;
  hover=clampf(hover,0,1); pressed=clampf(pressed,0,1); y+=5*pressed-1.5f*hover*(1-pressed);
  uint32_t hs=2166136261u; for(unsigned char c:label) hs=(hs^c)*16777619u;      // every button is cut from another piece of rock
  Vec2 so{(float)(hs%811),(float)(hs/811%797)};
  I.slab(x,y,w,h,hover,pressed,enabled,false,1,so);
  FontData& f=I.fonts[0]; if(!f.ok||label.empty()) return;
  float tw=I.width(0,label,fs),room=w-64; if(tw>room&&room>0){ fs*=room/tw; tw=room; }
  float base=y+h/2+f.cap*fs/2, tx=x+(w-tw)/2, px=fs*I.s;
  // stone coordinates of the letters coincide with those of the slab below
  I.sdfRun(0,label,tx,base,fs,M_ENGRAVED,{1,1,1,1},{hover,pressed,enabled?1.f:0.f,px},SDF_PX/px,{so.x-(x+w/2),so.y-(y+h/2)});
}
void UI2D::stonePanel(float x,float y,float w,float h,float a){
  d->slab(x,y,w,h,0,0,true,true,clampf(a,0,1),{std::fmod(w*1.7f,800.f),std::fmod(h*2.3f,800.f)});
}
void UI2D::bar(float x,float y,float w,float h,float val,float del,Vec4 c,bool ornate){
  Impl& I=*d; val=clampf(val,0,1); del=std::max(val,clampf(del,0,1)); float m=std::max(12.f,h*0.4f+8),s=I.s;
  Impl::Q q{(x-m)*s,(y-m)*s,(w+2*m)*s,(h+2*m)*s}; q.lx0=-w/2-m;q.lx1=w/2+m;q.ly0=-h/2-m;q.ly1=h/2+m; q.ct=q.cb=c;
  q.p0={w/2,h/2,val,del}; q.p1={ornate?1.f:0.f,x,y,0}; I.quad(M_BAR,q);
  if(ornate){ float e=h*2.6f+14; float cy=y+h/2-e/2; Vec4 t{1,1,1,c.w}; I.img("bar_cap",x-e*0.80f,cy,e,e,t); I.img("bar_cap",x+w-e*0.20f,cy,e,e,t,true); }
}
void UI2D::text(Font f,const std::string& s,float x,float y,float size,Vec4 c,Align a,bool shadow){
  int fi=(int)f; if(a!=Align::Left) x=Impl::alignX(x,d->width(fi,s,size),a); d->run(fi,s,x,y,size,c,shadow);
}
float UI2D::textWidth(Font f,const std::string& s,float size){ return d->width((int)f,s,size); }
float UI2D::textWrapped(Font f,const std::string& s,float x,float y,float w,float size,Vec4 c,Align a){
  int fi=(int)f; float lh=size*1.32f,yy=y; std::string line;
  float ax=a==Align::Center?x+w/2:a==Align::Right?x+w:x;
  auto emit=[&]{ if(!line.empty()) text(f,line,ax,yy,size,c,a,true); yy+=lh; line.clear(); };
  size_t i=0;
  while(i<s.size()){
    if(s[i]=='\n'){ emit(); i++; continue; }
    if(s[i]==' '){ i++; continue; }
    size_t j=i; while(j<s.size()&&s[j]!=' '&&s[j]!='\n') j++;
    std::string word=s.substr(i,j-i),t=line.empty()?word:line+" "+word;
    if(!line.empty()&&d->width(fi,t,size)>w){ emit(); line=word; } else line=t;
    i=j;
  }
  if(!line.empty()) emit();
  return yy-y;
}
void UI2D::reliefText(Font f,const std::string& s,float x,float y,float size,Vec4 c,Align a,float glow){
  Impl& I=*d; int fi=(int)f; if(!I.active||!I.fonts[fi].ok||size<=0) return;
  x=Impl::alignX(x,I.width(fi,s,size),a); float px=size*I.s;
  I.sdfRun(fi,s,x,y+I.fonts[fi].base*size,size,M_RELIEF,c,{glow,y+(I.fonts[fi].base-I.fonts[fi].cap)*size,I.fonts[fi].cap*size*1.1f,px},SDF_PX/px);
}
}
