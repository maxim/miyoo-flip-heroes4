// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#include "Numbers.h"
#include "Panel.h"
#include "Targets.h"
#include "game/Creature.h"
#include "game/Picture.h"
#include "game/Screen.h"

namespace flip {
using game::Window;
using game::Slider;
namespace key = game::key;
namespace vt = game::vt;

Slider FindSlider(Window front) {
  for (auto w : front.Children())
    if (auto slider = Slider::Of(w)) return slider;
  return {};
}

static Window FindButton(Window front, uint32_t key) {
  for (auto w : front.Children())
    if (w.HasKey(key)) return w;
  return {};
}

static std::string FirstText(Window front) {
  for (auto w : front.Children())
    if (w.Table() == vt::Text) return OneLine(w.Text());
  return {};
}

static Paint::Icon Creature(Window front) {
  for (auto w : front.Children())
    if (w.Table() == vt::CombatModel) return game::Snapshot(w.Bounds().Inset(4).Clip(Frame));
  return {};
}

static void SetSlider(Window front, int value) {
  game::Order([front,value](game::Guest& guest) {
    if (game::Inspect().front == front) FindSlider(front).Set(guest, value);
  });
}

// The slider's new value is ordered first, so it's in place by now.
void PressWithKey(Window front, uint32_t key) {
  game::Order([front,key](game::Guest& guest) {
    if (game::Inspect().front == front) FindButton(front, key).Press(guest);
  });
}

Amount NumberFor(Window front, const Slider& slider) {
  Amount amount;
  amount.title = FirstText(front);
  amount.picture = Creature(front);
  amount.least = slider.least;
  amount.most = slider.most;
  amount.value = slider.value;
  amount.changed = [front](int value) { SetSlider(front, value); };
  amount.over = [front] { return game::Here().front != front; };
  return amount;
}

// These windows also close when it's done.
static Amount Number(Window front, const Slider& slider, uint32_t accept) {
  auto amount = NumberFor(front, slider);
  amount.done = [front,accept](bool taken) { PressWithKey(front, taken ? accept : key::Escape); };
  return amount;
}

static std::string Counted(int n, const char* verb) { return std::to_string(n)+" "+verb; }

static bool ShowSplit(Window front) {
  constexpr unsigned total = 0x114; // of both halves
  auto slider = FindSlider(front);
  if (!slider) return false;

  auto amount = Number(front, slider, key::Enter);
  amount.action = "Split";
  int all = front.At<int>(total);
  amount.describe = [all](int n) {
    return std::vector<std::string>{Counted(n, n == 1 ? "goes" : "go"), Counted(all-n, all-n == 1 ? "stays" : "stay")};
  };
  Panels::ShowAmount(std::move(amount));
  return true;
}

static bool ShowRecruit(Window front) {
  constexpr unsigned price = 0x108; // of one creature
  constexpr uint32_t hire = 'B';
  auto slider = FindSlider(front);
  if (!slider || !FindButton(front, hire)) return false;

  auto amount = Number(front, slider, hire);
  amount.action = "Hire";
  auto cost = front.At<game::Resources>(price);
  amount.describe = [cost](int n) {
    return std::vector<std::string>{game::Written(cost,n), "Each: "+game::Written(cost)};
  };
  // Recruiting everyone is what one nearly always wants.
  amount.value = amount.most;
  SetSlider(front, amount.most);
  Panels::ShowAmount(std::move(amount));
  return true;
}

bool ShowNumber(Window front) {
  switch (front.Table()) {
    case vt::Split: return ShowSplit(front);
    case vt::Recruit: case vt::CreaturePortal: return ShowRecruit(front);
    default: return false;
  }
}
}
