#pragma once
// What differs between desktop and mobile. Desktop can emulate a phone with --touch (the mouse becomes a finger).
#include <functional>
#include <string>
#include <vector>
namespace app {
struct TouchEvent { enum Type { Down, Move, Up } type; int id; float x,y; };   // 0..1 of the screen
extern bool touchMode;
extern std::string platformData;                  // writable folder of the app, empty on desktop
extern std::function<void(bool)> onActive;        // false: going to background, true: back again
void pushTouch(const TouchEvent&); std::vector<TouchEvent> takeTouches();
std::string touchText(std::string s);             // drops the key names from hints
}
