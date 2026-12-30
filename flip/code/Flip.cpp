// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#include "Layer.h"
#include "Pace.h"
#include "Pad.h"
#include "Panel.h"
#include "Hud.h"
#include "Input.h"
#include "Power.h"
#include "Unsaved.h"
#include "View.h"
#include "game/Screen.h"
#include "runtime/hle/present.h"
#include "runtime/hle/user32_window.h"
#include <SDL3/SDL.h>
#include <exception>

namespace flip {
static Pad pad;
static std::array<Held,ButtonCount> held;
static Layer* current;
static Panel* panel;
static game::Scene scene;
static bool changed, failed;

const game::Scene& game::Here() { return scene; }
const Pad& Buttons() { return pad; }
void Consume(Button b) { held[size_t(b)].Cancel(); }
void Changed() { changed = true; }
Layer& ActiveLayer() { return current ? *current : FallbackLayer(); }

static Layer& First() {
  if (!failed) {
    for (auto layer : {&PanelLayer(), &SpellLayer(), &ResultLayer(), &WindowLayer(), &BattleLayer(), &MapLayer()})
      if (layer->Active()) return *layer;
  }
  return FallbackLayer();
}

static void Switch(bool newScreen = false) {
  auto next = &First();
  if (!newScreen && current == next && panel == Panels::Top()) return;
  if (current) current->Leave();
  current = next;
  panel = Panels::Top();
  for (auto& button : held) button.Cancel();
  Panels::HideGuide();
  Hud::Strip("");
  Changed();
}

void LayerFailed(const char* reason) {
  SDL_Log("Flip: layer failed: %s",reason);
  failed = true;

  // Let go of a held mouse button, unless letting go is what failed.
  try {
    if (current) current->Leave();
  } catch (const std::exception&) {}

  current = nullptr;
  Switch();
}

static void Dispatch(Button b, Action action) {
  if (action == Action::None) return;
  if (Panels::Guiding()) {
    if (b != Button::Select) Consume(b);
    else if (action == Action::Release) Panels::HideGuide();
    return;
  }
  switch (action) {
    case Action::Press: current->Press(b); break;
    case Action::Tap: current->Tap(b); break;
    case Action::Hold:
      if (b == Button::Select) {
        auto guide = current->Help();
        if (!guide.empty()) {
          // Finish capture before hiding the pointer. Releasing a drag
          // behind the guide must never leave the mouse button stuck.
          current->Cover();
          for (size_t i = 0; i < held.size(); ++i)
            if (Button(i) != b) held[i].Cancel();
          Panels::ShowGuide(std::move(guide));
        }
      } else current->Hold(b);
      break;
    case Action::Repeat: current->Repeat(b); break;
    case Action::Release: current->Release(b); break;
    case Action::None: break;
  }
  Switch();
}

static void Tick(uint64_t now, float seconds) {
  Input::Update();
  auto next = game::Inspect();
  bool switched = next != scene;
  scene = next;
  if (switched) failed = false;
  unsaved::Watch(scene,switched);
  pace::Watch(bool(scene.battle));
  PollPower(now);
  if (!failed) Panels::Update();
  Switch(switched);
  pad = ReadPad(now);
  // Assign a simultaneous Select press before dispatching a chord. Its
  // handler can then consume Select without a later tap or guide.
  auto select = size_t(Button::Select);
  Dispatch(Button::Select, held[select].Update(pad.down[select],now));
  for (size_t i = 0; i < held.size(); ++i)
    if (i != select) Dispatch(Button(i), held[i].Update(pad.down[i],now));
  if (!Panels::Guiding()) current->Tick(pad, seconds);
  Switch(); // Tick can also open or close a panel
  Hud::Update(now);
}

void Pump(recomp::Ctx&) {
  static uint64_t last;
  static bool running;
  auto now = SDL_GetTicks();
  if (running || now-last < 8 || !recomp::OnMainThread()) return;
  float seconds = std::min<uint64_t>(now-last,50)/1000.f;
  last = now;
  running = true;
  try {
    Tick(now,seconds);
  } catch (const std::exception& e) {
    LayerFailed(e.what());
  }
  running = false;
  if (changed) {
    changed = false;
    recomp::hle::PresentAgain();
  }
}

void BeforePresent(recomp::Ctx& c) {
  if (!recomp::OnMainThread()) return;
  Pump(c); // animations and enemy turns that present between input loops
  game::Layout(c);
}
}
