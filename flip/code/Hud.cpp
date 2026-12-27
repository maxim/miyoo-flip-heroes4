// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#include "Hud.h"
#include "Battery.h"
#include "Paint.h"
#include "Panel.h"
#include "View.h"
#include "game/Screen.h"
#include <SDL3/SDL.h>

namespace flip::Hud {
using namespace Paint;
static Canvas strip, toast, battery;
static std::string action, message;
static bool showKey, raised;
static uint64_t until;

void Strip(const std::string& s, bool actionable) {
  if (s.empty()) raised = false;
  if (action == s && actionable == showKey) return;
  action = s;
  showKey = actionable;
  strip.Drop();
}
const std::string& Strip() { return action; }
void RaiseStrip(bool above) { raised = above; }
bool StripOnTop() {
  return raised || (ShowingPointer() && CurrentView().ToScreen(Pointer()).y >= 424);
}
void Toast(std::string text,int milliseconds) {
  message = std::move(text);
  until = SDL_GetTicks()+milliseconds;
  toast.Drop();
}

void Update(uint64_t now) {
  if (UpdateCharge(now)) {
    battery.Drop();
    if (Panels::Top()) Panels::Top()->Redraw();
  }
  if (!message.empty() && now >= until) { message.clear(); Changed(); }
}

void Draw() {
  if (!action.empty() && !Panels::Top()) {
    // The view stops at the bottom of a battlefield. Move out of the way
    // of what the pointer is on down there.
    int y = StripOnTop() ? 8 : 436;
    strip.Paint({8,y,624,36},[] {
      auto text = Fit(Type::Read,action,572);
      int left = showKey ? 40 : 14;
      Plate({0,0,Width(Type::Read,text)+left+12,36},16,Colors::Shade);
      if (showKey) Key({6,6},Button::A);
      Text(Type::Read,{left,5},text);
    });
    strip.Show();
  }
  if (!message.empty()) {
    // Below the line at the top, which the map and battles use.
    toast.Paint({8,52,624,36},[] {
      auto text = Fit(Type::Read,message,508);
      Plate({0,0,Width(Type::Read,text)+24,36},12,Colors::Shade);
      Text(Type::Read,{12,5},text);
    });
    toast.Show();
  }
  if (Charge().Low() && !Panels::Top() && !Panels::Guiding()) {
    battery.Paint({538,8,94,30},[] {
      Plate({0,0,94,30},8,{123,32,22});
      Text(Type::Label,{9,4},"BAT "+std::to_string(Charge().percent)+"%");
    });
    battery.Show();
  }
}
}
