// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#include "Pointer.h"
#include "Input.h"
#include "View.h"
#include "game/Screen.h"
#include <SDL3/SDL.h>
#include <cmath>

namespace flip {
using enum Button;

void MouseLayer::Move(int dx, int dy) {
  if (!dx && !dy) return;
  auto aim = Pointer()+Point{dx,dy};
  auto bounds = game::Here().OnMap() ? CurrentView().source : Frame;
  if (game::Here().screen == game::Screen::Battle && CurrentView().step && game::Here().field)
    bounds = game::Here().field.Bounds();
  auto p = bounds.Clamp(aim);
  if (p != Pointer() || !ShowingPointer()) PlacePointer(p);
  if (aim != p) Edge(aim-p);
}

void MouseLayer::Tick(const Pad& pad, float seconds) {
  auto [x,y] = pad.right;
  if (!x && !y) { rx = ry = 0; return; }
  auto speed = pad.Down(R1) ? 105.f : 580.f;
  auto scale = speed * seconds * CurrentView().source.w / Display.w;
  scale *= std::hypot(x,y);
  rx += x*scale;
  ry += y*scale;
  int dx = int(rx), dy = int(ry);
  rx -= dx;
  ry -= dy;
  Move(dx,dy);
}

void MouseLayer::Press(Button b) {
  if (IsDirection(b)) return Repeat(b);
  if (b == L3 || b == R3) return Zoom(b == L3 ? -1 : 1, Pointer());
  if (b == Start) return Input::Tap(SDL_SCANCODE_ESCAPE);
  if (b == R2) return Input::Tap(SDL_SCANCODE_RETURN);
  if (b == L2) return Input::Tap(SDL_SCANCODE_ESCAPE);
  if (b != A && b != B) return;
  // The game retains capture during a drag or a right-button inspection.
  PlacePointer(Pointer());
  (b == B ? right : left) = true;
  Input::Mouse(Pointer(), true, b == B);
}
void MouseLayer::Release(Button b) {
  if (b == A && left) { Input::Mouse(Pointer(), false); left = false; }
  if (b == B && right) { Input::Mouse(Pointer(), false, true); right = false; }
}
void MouseLayer::Repeat(Button b) {
  if (IsDirection(b)) Move((int(b==Right)-int(b==Left))*3, (int(b==Down)-int(b==Up))*3);
}
void MouseLayer::Leave() {
  Release(A);
  Release(B);
  rx = ry = 0;
}
Guide MouseLayer::Help() const {
  return {{{},"Right stick","Move pointer"},{{Up},"","Nudge"},{{A},"","Click","Drag"},
          {{B},"","Right click","Inspect"},{{R1},"","","Fine aim"},
          {{L2},"","Escape"},{{R2},"","Enter"},{{L3,R3},"","Zoom out / in"},
          {{Select},"","","This guide"},{{Start},"","Escape"}};
}

class Fallback final : public MouseLayer {
 public:
  const char* Name() const override { return "fallback"; }
  bool Active() const override { return true; }
};
Layer& FallbackLayer() { static Fallback layer; return layer; }
}
