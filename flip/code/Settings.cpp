// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#include "Settings.h"
#include "Menu.h"
#include "Panel.h"
#include "Targets.h"
#include "game/Screen.h"
#include "game/Slider.h"
#include <algorithm>
#include <tuple>

namespace flip {
using game::Window;
namespace vt = game::vt;

static bool IsSlider(const Target& t) { return t.kind == Target::Kind::Bar; }
static bool IsSetting(const Target& t) { return IsSlider(t) || t.window.Table() == vt::Toggle; }

// Above a slider are its name and its value, like "4" or "Off".
static std::string Answer(const Target& setting) {
  if (!IsSlider(setting)) return setting.window.Down() ? "on" : "off";
  constexpr int high = 28;
  Rect above{setting.box.x, setting.box.y-high, setting.box.w, high};
  for (auto w : setting.window.Parent().Children())
    if (w.Table() == vt::Text && above.Contains(w.Bounds().Center()) && w.Text() != setting.name) return w.Text();
  return {};
}

static void Step(Window front, const Target& setting, int direction) {
  game::Order([=](game::Guest& guest) {
    if (game::Inspect().front != front) return;
    if (!IsSlider(setting)) { setting.window.Press(guest); return; }
    auto slider = game::Slider::Of(setting.window);
    // Volumes go to a hundred, and the rest to six or so.
    constexpr int steps = 10;
    int step = std::max(1, (slider.most-slider.least)/steps);
    slider.Set(guest, std::clamp(slider.value+direction*step, slider.least, slider.most));
  });
}

static Window WithKey(const std::vector<Target>& targets, uint32_t key) {
  for (auto& t : targets)
    if (t.window.HasKey(key)) return t.window;
  return {};
}

// Combat's keyboard Quit only asks yes/no. Use the options button's
// dialog instead: it offers Save and Quit as well.
static bool quitting;
void BattleQuit(game::Guest& guest, Window battle, Window options) {
  quitting = true;
  guest.Method(battle.id,0x632BC0,{options.id});
  quitting = false;
}

static void NameSwitches(std::vector<Target>& settings) {
  // The three number switches have captions to the right but no help.
  for (auto& t : settings) {
    if (t.window.Table() != vt::Toggle || !t.name.empty()) continue;
    for (auto w : t.window.Parent().Children()) {
      auto p = w.Bounds().Center();
      if (w.Table() == vt::Text && p.x >= t.box.Right() && p.y >= t.box.y && p.y < t.box.Bottom())
        t.name = w.Text();
    }
  }
}

bool ShowSettings(game::Guest& guest, Window front) {
  bool combat = front.Table() == vt::CombatOptions;
  if (!combat && front.Table() != vt::Options) return false;
  auto settings = FindTargets(guest, front);
  auto okay = WithKey(settings, game::key::Enter);
  if (combat && quitting) {
    quitting = false;
    for (auto& t : settings) {
      if (t.name != "Quit Game") continue;
      guest.Method(front.id,0x6A9160,{t.window.id});
      // Cancel goes back to the fight, not to a stray Options list.
      if (game::Inspect().front == front) okay.Press(guest);
      return true;
    }
  }
  if (combat) NameSwitches(settings);
  std::erase_if(settings, [](auto& t) { return !IsSetting(t); });
  if (settings.empty() || !okay) return false;
  // On the left are the speeds, which matter most.
  std::stable_sort(settings.begin(), settings.end(), [](auto& a, auto& b) {
    return std::tuple(!IsSlider(a),a.box.x > 400,a.box.y) < std::tuple(!IsSlider(b),b.box.x > 400,b.box.y);
  });

  Menu menu;
  menu.title = "Options";
  menu.tabs = {{"",{{"",{}}}}};
  for (auto& setting : settings) menu.tabs[0].sections[0].entries.push_back({setting.name, Answer(setting)});
  menu.hints = {{Button::Left,"Change"}, {Button::B,"Done"}};
  menu.change = [=](int entry, int direction) {
    Step(front, settings[entry], direction);
    return Answer(settings[entry]);
  };
  // The game does it a moment later.
  menu.refresh = [=](Menu& menu) {
    auto& entry = menu.tabs[0].sections[0].entries[menu.focus];
    auto now = Answer(settings[menu.focus]);
    if (entry.note == now) return false;
    entry.note = now;
    return true;
  };
  auto done = [=] {
    game::Order([=](game::Guest& guest) { if (game::Inspect().front == front) okay.Press(guest); });
  };
  menu.action = [done](Button b, int, int) {
    if (b != Button::Start) return;
    Panels::Close();
    done();
  };
  menu.cancelled = done;
  menu.over = [front] { return game::Here().front != front; };
  Panels::ShowMenu(std::move(menu));
  return true;
}
}
