// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#include "Input.h"
#include "game/Screen.h"
#include <SDL3/SDL.h>
#include <deque>
#include <functional>

namespace flip::Input {
// As in upstream army_tap.cpp, this mouse positions GetCursorPos in client
// pixels, independent of the host's letterbox, output size or zoom.
constexpr SDL_MouseID clientMouse = 0xD51D51;

void Move(Point p) {
  SDL_Event e{};
  e.type = SDL_EVENT_MOUSE_MOTION;
  e.motion.windowID = SDL_GetWindowID(SDL_GetKeyboardFocus());
  e.motion.which = clientMouse;
  e.motion.x = p.x;
  e.motion.y = p.y;
  SDL_PushEvent(&e);
}

static void Button(Point p, bool down, bool right, int clicks) {
  SDL_Event e{};
  e.type = down ? SDL_EVENT_MOUSE_BUTTON_DOWN : SDL_EVENT_MOUSE_BUTTON_UP;
  e.button.windowID = SDL_GetWindowID(SDL_GetKeyboardFocus());
  e.button.which = clientMouse;
  e.button.button = right ? SDL_BUTTON_RIGHT : SDL_BUTTON_LEFT;
  e.button.down = down;
  e.button.clicks = clicks;
  e.button.x = p.x;
  e.button.y = p.y;
  SDL_PushEvent(&e);
}

void Mouse(Point p, bool down, bool right) {
  Move(p);
  Button(p, down, right, 1);
}
void Click(Point p, bool right, bool twice) {
  Move(p);
  for (int i = 1; i <= (twice ? 2 : 1); ++i) {
    Button(p, true, right, i);
    Button(p, false, right, i);
  }
}
void Key(SDL_Scancode key, bool down) {
  SDL_Event e{};
  e.type = down ? SDL_EVENT_KEY_DOWN : SDL_EVENT_KEY_UP;
  e.key.windowID = SDL_GetWindowID(SDL_GetKeyboardFocus());
  e.key.scancode = key;
  e.key.key = SDL_GetKeyFromScancode(key, SDL_KMOD_NONE, false);
  e.key.down = down;
  SDL_PushEvent(&e);
}
// 7D2A20 tests modifier state when the queued message is dispatched,
// not when it was posted. Do not release Alt in the same SDL batch.
static SDL_Scancode held;
static Uint64 releaseAt;
static std::deque<std::function<void()>> steps; // of a drag under way
static Uint64 nextStep;
static game::Window owner; // where it began
static bool grabbed;       // the mouse button is down
static SDL_Scancode withKey;

void Drag(Point from, Point to, SDL_Scancode modifier) {
  if (Dragging()) return;
  owner = game::Here().front;
  grabbed = false;
  withKey = modifier;
  Point near = from+Point{to.x < from.x ? -8 : 8, 0}; // far enough to count as a drag
  if (modifier) steps.push_back([=] { Key(modifier,true); });
  steps.push_back([=] { Move(from); });
  steps.push_back([=] { Button(from,true,false,1); grabbed = true; });
  for (Point p : {near, to, to}) steps.push_back([=] { Move(p); });
  steps.push_back([=] { Button(to,false,false,1); });
  if (modifier) steps.push_back([=] { Key(modifier,false); });
}
bool Dragging() { return !steps.empty(); }

static void Continue() {
  constexpr Uint64 pause = 50;
  if (steps.empty() || SDL_GetTicks() < nextStep) return;
  // Something else opened first, and has other things in that place.
  if (!grabbed && game::Here().front != owner) {
    steps.clear();
    if (withKey) Key(withKey,false);
    return;
  }
  auto step = std::move(steps.front());
  steps.pop_front();
  nextStep = SDL_GetTicks()+pause;
  step();
}

void Update() {
  Continue();
  if (held && SDL_GetTicks() >= releaseAt) {
    Key(held,false);
    held = SDL_SCANCODE_UNKNOWN;
  }
}

void Tap(SDL_Scancode key, SDL_Scancode modifier) {
  if (held && modifier) Key(held,false);
  if (modifier) Key(modifier, true);
  Key(key, true);
  Key(key, false);
  if (modifier) { held = modifier; releaseAt = SDL_GetTicks()+60; }
}
}
