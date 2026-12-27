// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#pragma once
#include "Flip.h"
#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace flip {
enum class Button : uint8_t {
  A,B,X,Y,L1,R1,L2,R2,L3,R3,Select,Start,Up,Down,Left,Right,Count
};
inline constexpr size_t ButtonCount = size_t(Button::Count);
inline bool IsDirection(Button b) { return b >= Button::Up && b <= Button::Right; }
const char* Label(Button);

struct Stick {
  float x = 0, y = 0;
  bool Centered() const { return x == 0 && y == 0; }
};
struct Pad {
  std::array<bool, ButtonCount> down{};
  Stick left, right;
  bool Down(Button b) const { return down[size_t(b)]; }
};
const Pad& Buttons();
// Suppress a modifier's tap/hold/repeat after handling a chord.
void Consume(Button modifier);

struct GuideLine {
  std::vector<Button> buttons;
  std::string key, tap, hold;
};
using Guide = std::vector<GuideLine>;

class Layer {
 public:
  virtual ~Layer() = default;
  virtual const char* Name() const = 0;
  virtual bool Active() const = 0;
  virtual void Press(Button) {}
  virtual void Tap(Button) {}
  virtual void Hold(Button) {}
  virtual void Release(Button) {}
  virtual void Repeat(Button) {}
  virtual void Tick(const Pad&, float seconds) {}
  virtual void Draw() {}
  virtual void Leave() {}
  virtual void Cover() { Leave(); } // the guide goes over it for a while
  virtual Guide Help() const { return {}; }
  virtual std::string Inspect() const { return {}; }
};
Layer& PanelLayer();
Layer& SpellLayer();
Layer& ResultLayer();
Layer& WindowLayer();
Layer& BattleLayer();
Layer& MapLayer();
Layer& FallbackLayer();
Layer& ActiveLayer();
}
