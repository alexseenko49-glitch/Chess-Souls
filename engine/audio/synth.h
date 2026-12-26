#pragma once
#include <string>
#include <vector>
namespace ce {
constexpr int kRate=44100;
struct StereoBuf { std::vector<float> l,r; size_t size() const { return l.size(); } };
const std::vector<std::string>& sfxNames(); const std::vector<std::string>& musicNames();
StereoBuf synthSfx(const std::string& name);
StereoBuf synthMusic(const std::string& name);        // seamless loop
}
