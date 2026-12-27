// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#include "Pad.h"
#include <SDL3/SDL.h>
#include <cmath>

namespace flip {
const char* Label(Button b) {
  static const char* labels[]{"A","B","X","Y","L1","R1","L2","R2","L3","R3",
                              "Select","Start","Up","Down","Left","Right"};
  return labels[size_t(b)];
}

static SDL_Gamepad* Controller(uint64_t now) {
  static SDL_Gamepad* pad;
  static uint64_t retry;
  if (pad && SDL_GamepadConnected(pad)) return pad;
  if (pad) SDL_CloseGamepad(pad);
  pad = nullptr;
  if (now < retry || !SDL_WasInit(SDL_INIT_VIDEO)) return nullptr;
  retry = now+1000;
  if (!SDL_WasInit(SDL_INIT_GAMEPAD) && !SDL_InitSubSystem(SDL_INIT_GAMEPAD)) return nullptr;
  int n = 0;
  auto ids = SDL_GetGamepads(&n);
  if (n) pad = SDL_OpenGamepad(ids[0]);
  SDL_free(ids);
  return pad;
}

static Stick Position(SDL_Gamepad* pad, SDL_GamepadAxis x, SDL_GamepadAxis y) {
  float a = SDL_GetGamepadAxis(pad, x)/32768.f, b = SDL_GetGamepadAxis(pad, y)/32768.f;
  float length = std::hypot(a,b);
  constexpr float dead = 0.19f;
  if (length <= dead) return {};
  float scale = (std::min(1.f,length)-dead)/(1-dead)/length;
  return {a*scale, b*scale};
}

Pad ReadPad(uint64_t now) {
  Pad state;
  auto pad = Controller(now);
  if (!pad) return state;
  // Some animation loops present several times before polling events.
  SDL_UpdateGamepads();
  // The Flip reports an Xbox GUID, but flip.txt maps by position and
  // labels the Switch-style face. The printed A is east, not south.
  constexpr SDL_GamepadButton mapping[]{
    SDL_GAMEPAD_BUTTON_EAST,SDL_GAMEPAD_BUTTON_SOUTH,SDL_GAMEPAD_BUTTON_NORTH,SDL_GAMEPAD_BUTTON_WEST,
    SDL_GAMEPAD_BUTTON_LEFT_SHOULDER,SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER,
    SDL_GAMEPAD_BUTTON_INVALID,SDL_GAMEPAD_BUTTON_INVALID,
    SDL_GAMEPAD_BUTTON_LEFT_STICK,SDL_GAMEPAD_BUTTON_RIGHT_STICK,
    SDL_GAMEPAD_BUTTON_BACK,SDL_GAMEPAD_BUTTON_START,
    SDL_GAMEPAD_BUTTON_DPAD_UP,SDL_GAMEPAD_BUTTON_DPAD_DOWN,
    SDL_GAMEPAD_BUTTON_DPAD_LEFT,SDL_GAMEPAD_BUTTON_DPAD_RIGHT
  };
  static_assert(std::size(mapping) == ButtonCount);
  for (size_t i = 0; i < ButtonCount; ++i)
    if (mapping[i] != SDL_GAMEPAD_BUTTON_INVALID) state.down[i] = SDL_GetGamepadButton(pad,mapping[i]);
  state.down[size_t(Button::L2)] = SDL_GetGamepadAxis(pad,SDL_GAMEPAD_AXIS_LEFT_TRIGGER) > 16000;
  state.down[size_t(Button::R2)] = SDL_GetGamepadAxis(pad,SDL_GAMEPAD_AXIS_RIGHT_TRIGGER) > 16000;
  state.left = Position(pad,SDL_GAMEPAD_AXIS_LEFTX,SDL_GAMEPAD_AXIS_LEFTY);
  state.right = Position(pad,SDL_GAMEPAD_AXIS_RIGHTX,SDL_GAMEPAD_AXIS_RIGHTY);
  return state;
}
}
