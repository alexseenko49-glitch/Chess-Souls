#pragma once
// Stand-in for glad when the engine is built for OpenGL ES 3.0 (CE_GLES): the same names, minus what ES does not have.
#include <GLES3/gl3.h>
#define GL_FRAMEBUFFER_SRGB 0x8DB9
#define GL_DEPTH_CLAMP 0x864F
#define GL_TEXTURE_CUBE_MAP_SEAMLESS 0x884F
#define GL_FILL 0x1B02
inline bool ceNoEs(GLenum c){ return c==GL_FRAMEBUFFER_SRGB||c==GL_DEPTH_CLAMP||c==GL_TEXTURE_CUBE_MAP_SEAMLESS; }
inline void ceEnable(GLenum c){ if(!ceNoEs(c)) glEnable(c); }
inline void ceDisable(GLenum c){ if(!ceNoEs(c)) glDisable(c); }
inline GLboolean ceIsEnabled(GLenum c){ return ceNoEs(c)?GL_FALSE:glIsEnabled(c); }
#define glEnable ceEnable
#define glDisable ceDisable
#define glIsEnabled ceIsEnabled
inline void glPolygonMode(GLenum,GLenum){}
#define glClearDepth(d) glClearDepthf((GLfloat)(d))
inline void ceMultiDrawElements(GLenum m,const GLsizei* n,GLenum t,const void* const* o,GLsizei c){ for(GLsizei i=0;i<c;i++) glDrawElements(m,n[i],t,o[i]); }
#define glMultiDrawElements ceMultiDrawElements
template<class F> inline int gladLoadGL(F){ return 1; }
