#pragma once
#include <glad/gl.h>
#include "../core/math.h"
#include <string>
#include <array>
#include <cstdio>
#include <vector>
#include <unordered_map>
namespace ce::gl {
#ifdef CE_GLES
inline const char* GLSL_HEAD="#version 300 es\nprecision highp float; precision highp int; precision highp sampler2D; precision highp samplerCube; precision highp sampler2DArrayShadow;\n";
#else
inline const char* GLSL_HEAD="#version 330 core\n";
#endif
inline void texParam(GLenum t,GLint mn,GLint mg,GLint wrap){ glTexParameteri(t,GL_TEXTURE_MIN_FILTER,mn); glTexParameteri(t,GL_TEXTURE_MAG_FILTER,mg); glTexParameteri(t,GL_TEXTURE_WRAP_S,wrap); glTexParameteri(t,GL_TEXTURE_WRAP_T,wrap); }
// Linked program with cached uniform locations. Every sampler name gets its own fixed texture unit.
struct Prog { GLuint id=0; std::unordered_map<std::string,GLint> locs; std::unordered_map<std::string,int> units;
  static GLuint compile(GLenum t,const char* n,const std::string& s){ GLuint h=glCreateShader(t); const char* c=s.c_str(); glShaderSource(h,1,&c,nullptr); glCompileShader(h); GLint ok=0; glGetShaderiv(h,GL_COMPILE_STATUS,&ok); if(!ok){ char b[4096]; glGetShaderInfoLog(h,sizeof b,nullptr,b); std::fprintf(stderr,"[gfx] %s (%s):\n%s\n",n,t==GL_VERTEX_SHADER?"vertex":"fragment",b); } return h; }
  bool build(const char* n,const std::string& vs,const std::string& fs){ GLuint a=compile(GL_VERTEX_SHADER,n,vs),b=compile(GL_FRAGMENT_SHADER,n,fs); id=glCreateProgram(); glAttachShader(id,a); glAttachShader(id,b); glLinkProgram(id); glDeleteShader(a); glDeleteShader(b); GLint ok=0; glGetProgramiv(id,GL_LINK_STATUS,&ok); if(!ok){ char l[4096]; glGetProgramInfoLog(id,sizeof l,nullptr,l); std::fprintf(stderr,"[gfx] link %s:\n%s\n",n,l); return false; }
    GLint cnt=0; glGetProgramiv(id,GL_ACTIVE_UNIFORMS,&cnt); glUseProgram(id); int u=0; for(GLint i=0;i<cnt;i++){ char nm[128]; GLint sz; GLenum ty; glGetActiveUniform(id,i,sizeof nm,nullptr,&sz,&ty,nm); std::string s=nm; if(auto p=s.find('[');p!=std::string::npos) s=s.substr(0,p); GLint l=glGetUniformLocation(id,s.c_str()); locs[s]=l; if(ty==GL_SAMPLER_2D||ty==GL_SAMPLER_CUBE||ty==GL_SAMPLER_2D_ARRAY||ty==GL_SAMPLER_2D_ARRAY_SHADOW){ units[s]=u; glUniform1i(l,u++); } } glUseProgram(0); return true; }
  void use(){ glUseProgram(id); } void free(){ if(id) glDeleteProgram(id); id=0; }
  GLint loc(const char* n) const { auto i=locs.find(n); return i==locs.end()?-1:i->second; }
  void i(const char* n,int v){ glUniform1i(loc(n),v); } void f(const char* n,float v){ glUniform1f(loc(n),v); } void v2(const char* n,float a,float b){ glUniform2f(loc(n),a,b); } void v3(const char* n,Vec3 v){ glUniform3f(loc(n),v.x,v.y,v.z); } void v4(const char* n,float a,float b,float c,float d){ glUniform4f(loc(n),a,b,c,d); }
  void m4(const char* n,const Mat4& m){ glUniformMatrix4fv(loc(n),1,GL_FALSE,m.m); } void m4v(const char* n,const Mat4* m,int c){ glUniformMatrix4fv(loc(n),c,GL_FALSE,m[0].m); } void m3(const char* n,const float* m){ glUniformMatrix3fv(loc(n),1,GL_FALSE,m); }
  void tex(const char* n,GLenum t,GLuint x){ auto i=units.find(n); if(i==units.end()) return; glActiveTexture(GL_TEXTURE0+i->second); glBindTexture(t,x); } };
}
