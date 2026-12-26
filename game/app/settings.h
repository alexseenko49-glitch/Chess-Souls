#pragma once
#include "../../engine/gfx/renderer.h"
#include <filesystem>
#include <string>
namespace app {
struct Settings { float master=0.85f,music=0.7f,sfx=0.9f,voice=1; int resW=1600,resH=900; bool fullscreen=true,vsync=true; int shadow=2; bool ssao=true,bloom=true,volumetric=true; float scale=1,brightness=1,sens=1,shake=1; bool invertY=false,autoScale=true; void mobileDefaults(){ shadow=1; ssao=false; volumetric=false; scale=0.7f; vsync=true; }
  bool load(const std::filesystem::path&); bool save(const std::filesystem::path&) const; ce::GfxSettings gfx() const; };
void initPaths();                                   // makes the executable folder current, so "assets" and "shaders" stay ASCII even in a Cyrillic folder
std::filesystem::path dataDir();                    // next to the exe, or the user folder when that is read-only
std::string utf8(const std::filesystem::path&);
std::string findDir(const char* name,const char* fallback);
}
