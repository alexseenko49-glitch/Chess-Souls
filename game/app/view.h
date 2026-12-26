#pragma once
// Draws a Game through the public Renderer API.
#include "../game.h"
#include "particles.h"
#include <map>
namespace app {
class View {
public:
  explicit View(Renderer& r):R(r){}
  void preload();                                   // piece and item models that every level needs
  void loadLevel(const world::Level&);
  void event(const cs::Event&);
  void update(const cs::Game&,float dt);
  void draw(const cs::Game&,float alpha,float time,float shakeScale,float blur);
  bool project(Vec3 p,float vw,float& x,float& y) const;    // virtual 1080p coordinates of a world point
  Camera cam; ParticleSystem fx;
private:
  Renderer& R; std::map<std::string,ModelHandle> cache; ModelHandle levelModel=-1; std::vector<ModelHandle> dynModels; float trauma=0; Vec3 lastTip,lastMid; bool hasTip=false; std::map<int,Vec3> tips; float w=16,h=9;
  ModelHandle piece(models::Piece,bool white,int detail,bool boss=false); ModelHandle item(const std::string&); ModelHandle prop(const std::string&); ModelHandle custom(const std::string&);
  void trail(Vec3 a,Vec3 b,Vec3& la,Vec3& lb,bool fresh,Vec4 c);
};
}
