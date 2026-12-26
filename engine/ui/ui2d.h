#pragma once
// 2D overlay (HUD, menus). Coordinates are VIRTUAL: height is always 1080, width = 1080*aspect. Origin top-left. Text is UTF-8 (Cyrillic!).
#include "../core/math.h"
#include <string>
#include <memory>
namespace ce {
enum class Align { Left, Center, Right };
enum class Font { Title, Body };           // Title: decorative medieval; Body: readable serif. Both must have full Cyrillic + Latin
class UI2D {
public:
  UI2D(); ~UI2D();
  bool init(const std::string& assetDir,const std::string& shaderDir);   // GL current
  void begin(int fbW,int fbH); void end();
  float width() const;                     // virtual width
  void rect(float x,float y,float w,float h,Vec4 color,float radius=0);
  void gradient(float x,float y,float w,float h,Vec4 top,Vec4 bottom);
  void image(const std::string& name,float x,float y,float w,float h,Vec4 tint={1,1,1,1});  // assets/ui/<name>.png, cached
  void stoneButton(float x,float y,float w,float h,const std::string& label,float hover /*0..1*/,float pressed /*0..1*/,bool enabled=true,float fontSize=44); // carved stone, engraved label
  void stonePanel(float x,float y,float w,float h,float alpha=1);        // big stone slab for menus/dialogs
  void bar(float x,float y,float w,float h,float value,float delayed,Vec4 color,bool ornate=false); // health/stamina bars; 'delayed' = trailing damage 0..1
  void text(Font f,const std::string& s,float x,float y,float size,Vec4 color={1,1,1,1},Align a=Align::Left,bool shadow=true); // y = top of line
  float textWidth(Font f,const std::string& s,float size);
  float textWrapped(Font f,const std::string& s,float x,float y,float w,float size,Vec4 color={1,1,1,1},Align a=Align::Left); // returns height used
  // additions: raised metal/stone lettering for the game title and big banners ("БОСС ПОВЕРЖЕН"); y = top of line. glow 0..1 = ember halo
  void reliefText(Font f,const std::string& s,float x,float y,float size,Vec4 color={0.93f,0.80f,0.55f,1},Align a=Align::Left,float glow=0);
  bool hasImage(const std::string& name);  // true if assets/ui/<name>.png exists (loads it)
private: struct Impl; std::unique_ptr<Impl> d;
};
}
