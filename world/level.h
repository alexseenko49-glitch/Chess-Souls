#pragma once
// CPU-only level description. Built in world/*.cpp, consumed by game (collision, spawns, triggers) and uploaded to the renderer.
#include "../models/models.h"
#include "../engine/gfx/renderer.h"
#include <string>
#include <vector>
namespace world {
using namespace ce;
enum class Shape { Box, Cylinder, Ramp };
// Box: yaw-rotated box. Cylinder: vertical, radius=half.x, half height=half.y. Ramp: like Box but its top goes from bottom (local -Z) to top (local +Z).
struct Collider { Shape shape=Shape::Box; Vec3 center; Vec3 half; float yaw=0; bool cameraOnly=false; };
struct Marker { std::string id; Vec3 pos; float yaw=0; Vec3 half; };   // spawns, triggers (half!=0), interactables
struct Dynamic { std::string id; ModelData model; Vec3 pos; float yaw=0; std::vector<Collider> colliders; /*world space*/ }; // gates, rubble: game may hide/show/animate
struct Level { std::string id, title; ModelData geometry; std::vector<Collider> colliders; std::vector<Marker> markers; std::vector<Dynamic> dynamics;
  std::vector<PointLight> lights; Environment env; float killY=-30;
  const Marker* find(const std::string& id) const { for(auto&m:markers) if(m.id==id) return &m; return nullptr; } };
// ids: "menu" "tower" "bishop_city" "knight_queen" "king_city"
Level build(const std::string& id);
void setLowPoly(bool on);   // call before build: simplified props for mobile GPUs
}
