#pragma once
#include "../core/math.h"
#include <string>
#include <memory>
namespace ce {
// All SFX and music are synthesised at start-up (engine/audio/synth.cpp); voices are ElevenLabs mp3 in assets/voice/<id>.mp3
// sfx names: swing swing_heavy hit hit_stone block roll step step_stone land jump death crate_break pickup coin drink door gate roar_rook roar_bishop
//            roar_knight roar_queen roar_king ram_charge ram_impact slam crack wind summon ui_hover ui_click knife boss_down checkpoint heal error
// music names: menu ambient_tower city boss boss_final victory   ("" = silence)
class Audio {
public:
  Audio(); ~Audio();
  bool init(const std::string& assetDir,bool nullDevice=false);  // failing to open a device must not be fatal
  void setVolumes(float master,float music,float sfx,float voice);
  void setListener(Vec3 pos,Vec3 forward);
  void sfx(const std::string& name,float vol=1,float pitch=1);
  void sfxAt(const std::string& name,Vec3 pos,float vol=1,float pitch=1,float radius=25);
  void music(const std::string& name);      // crossfades; no-op if already playing
  float voice(const std::string& id);       // stops previous voice, ducks music; returns length seconds (0 if missing)
  void stopVoice();
  void update(float dt);
  void suspend(bool on);                    // app in background (mobile)
private: struct Impl; std::unique_ptr<Impl> d;
};
}
