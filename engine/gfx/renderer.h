#pragma once
// Public API of the Chess Engine renderer. Implementation: engine/gfx/*.cpp + engine/shaders/*
#include "../core/mesh.h"
#include <memory>
namespace ce {
using ModelHandle = int;      // GPU model (all parts). -1 = invalid
struct Camera { Vec3 pos; Vec3 target; Vec3 up{0,1,0}; float fovY=radians(60); float znear=0.1f, zfar=1200; };
struct Environment {          // per level look
  Vec3 sunDir{0.4f,0.7f,0.3f};    // direction TOWARDS the sun
  Vec3 sunColor{1.0f,0.85f,0.65f}; float sunIntensity=4.0f;
  Vec3 skyZenith{0.12f,0.2f,0.38f}, skyHorizon{0.75f,0.6f,0.45f}, ground{0.12f,0.1f,0.09f};
  float cloudCover=0.5f; float ambient=1.0f;
  Vec3 fogColor{0.6f,0.55f,0.5f}; float fogDensity=0.004f; float fogHeight=30.f; // exponential height fog
  float exposure=1.0f; bool indoor=false;   // indoor: no sky visible through ambient, much darker ambient
};
struct PointLight { Vec3 pos; Vec3 color{1,0.6f,0.25f}; float intensity=20; float radius=12; bool flicker=true; };
enum class ParticleKind { Smoke, Spark, Dust, Glow, Wind, Shard };   // Spark/Glow additive
struct Particle { Vec3 pos; float size; Vec4 color; float rot; ParticleKind kind; };
struct DrawParams { Vec3 tint{1,1,1}; float uvScale=1; Vec3 emissive{0,0,0}; float flash=0; /*0..1 blend to red-hot hit flash*/ float dissolve=0; bool castShadow=true; };
struct GfxSettings { int shadowQuality=2; /*0..3*/ bool ssao=true, bloom=true, volumetric=true, fxaa=true; float renderScale=1.0f; float brightness=1.0f; int maxLights=24; };
class Renderer {
public:
  Renderer(); ~Renderer();
  bool init(const std::string& assetDir,const std::string& shaderDir,int w,int h);  // GL context (3.3 core, glad loaded) is current
  void resize(int w,int h);
  void setSettings(const GfxSettings&);
  ModelHandle upload(const ModelData&, bool isStatic=false);   // static: may be split in spatial chunks for culling
  void destroy(ModelHandle);
  void begin(const Camera&,const Environment&,float time);
  void draw(ModelHandle,const Mat4& transform,const DrawParams& p={});
  void light(const PointLight&);                               // any number; renderer picks the most relevant
  void particles(const std::vector<Particle>&);
  void end();                                                  // shadows, geometry, SSAO, sky, particles, post -> default framebuffer
  void blurBackground(float amount);                           // set before end(): 0..1 screen blur + darken (pause menus)
  void postHit(float amount);                                  // set before end(): 0..1 red vignette
  bool screenshot(const std::string& png);                     // reads default framebuffer
  int width() const; int height() const; int drawCalls() const;
private: struct Impl; std::unique_ptr<Impl> d;
};
}
