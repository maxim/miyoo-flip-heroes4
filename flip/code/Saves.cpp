// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#include "Saves.h"
#include "Input.h"
#include "Menu.h"
#include "Panel.h"
#include "Targets.h"
#include "game/Kingdom.h"
#include "game/Slider.h"
#include "runtime/runtime.h"
#include <SDL3/SDL.h>
#include <ctime>
#include <utility>
#include <sys/stat.h>

namespace flip {
using game::Window;
namespace vt = game::vt;

// --- Files ---

static std::string PathOf(const std::string& name) {
  return recomp::DataDir()+"/install/games/"+name+".h4s";
}

static bool Exists(const std::string& name) {
  struct stat info;
  return stat(PathOf(name).c_str(), &info) == 0;
}

static std::string TimeOf(const std::string& name) {
  struct stat info;
  if (stat(PathOf(name).c_str(), &info)) return {};
  auto now = std::time(nullptr);
  tm today = *std::localtime(&now), then = *std::localtime(&info.st_mtime);
  bool sameDay = today.tm_year == then.tm_year && today.tm_yday == then.tm_yday;

  char text[32];
  std::strftime(text, sizeof text, sameDay ? "Today %H:%M" : "%b %e, %H:%M", &then);
  return text;
}

// The game refuses names with any of <>*?.:|/"'\ in them, and towns have a few:
// "Durn's Rest" becomes "Durns Rest".
static std::string Writable(std::string name) {
  constexpr game::Address refused = 0xAB9C70;
  auto never = game::String(refused);
  std::erase_if(name, [&](char c) { return never.find(c) != never.npos; });
  return name;
}

std::string SaveName() {
  auto k = game::CurrentKingdom();
  auto towns = game::Towns(k);
  // A campaign often starts with only a hero.
  auto where = towns.empty() ? game::FirstHero(k) : towns[0].name;
  auto name = Writable((where.empty() ? "Game" : where)+", "+game::Date(k.day));
  if (!Exists(name)) return name;
  for (int i = 2;; ++i) {
    auto next = name+" ("+std::to_string(i)+")";
    if (!Exists(next)) return next;
  }
}

// --- Working the game's window ---

// Tries again on every pass until the game has caught up, and gives up
// quietly if the window goes away or never does.
static uint64_t busyUntil;

using Step = std::function<bool(game::Guest&)>;
static void Try(Window front, std::vector<Step> steps, uint64_t deadline) {
  busyUntil = deadline;
  game::Order([=](game::Guest& guest) {
    if (game::Inspect().front != front || SDL_GetTicks() > deadline) return;
    auto left = steps;
    if (left.front()(guest)) left.erase(left.begin());
    if (!left.empty()) Try(front, left, deadline);
  });
}

static void Do(Window front, std::vector<Step> steps) {
  constexpr uint64_t patience = 2000;
  Try(front, std::move(steps), SDL_GetTicks()+patience);
}

static Window Find(Window parent, const std::function<bool(Window)>& fits) {
  for (auto w : parent.Children()) {
    if (fits(w)) return w;
    if (auto inside = Find(w, fits)) return inside;
  }
  return {};
}

static Step PressButton(Window front, const char* label) {
  return [=](game::Guest& guest) {
    return Find(front, [=](Window w) { return w.IsButton() && LabelOf(w, w.Bounds()) == label; }).Press(guest);
  };
}

static void Save(Window front, const std::string& name) {
  auto type = [=](game::Guest& guest) {
    auto field = Find(front, [](Window w) { return w.Table() == vt::Edit; });
    if (!field) return false;
    field.Type(guest, name);
    return true;
  };
  Do(front, {type, PressButton(front, "Save")});
}

struct SavedGame { std::string name; int index; };

static std::string RecordName(Window front, int index) {
  constexpr unsigned size = 0xCC;
  auto first = front.At(0x100), end = front.At(0x104);
  if (!first || end <= first || unsigned(index) >= (end-first)/size) return {};
  auto record = first+size*index;
  if (game::Read<uint8_t>(record)) return {}; // directory
  return game::String(record+4);
}

// 6B0CA0: a second vector holds the visible buttons. The scrollbar
// clamps near the end, so use the actual offset, not the one requested.
static Window Row(Window front, int index) {
  auto first = front.At(0xF0), end = front.At(0xF4);
  auto slot = unsigned(index)-front.At(0x124);
  if (!first || end <= first || slot >= (end-first)/0x14) return {};
  return {game::Read(first+slot*0x14)};
}

static void Load(Window front, SavedGame file) {
  auto scroll = [=](game::Guest& guest) {
    for (auto bar : FindScrollbars(front)) game::Slider::Of(bar).Set(guest, file.index);
    return true;
  };
  auto pick = [=](game::Guest& guest) {
    return Row(front, file.index).Press(guest);
  };
  auto load = [=](game::Guest& guest) {
    // A label can collapse spaces. Check the same record 6BFDA0 will use.
    return front.At<int>(0x120) == file.index && RecordName(front, file.index) == file.name &&
           PressButton(front, "Load")(guest);
  };
  Do(front, {scroll, pick, load});
}

// --- Panels ---

static std::string wanted; // the name SaveAs is waiting to fill in

bool QuickSaveRequested() { return !wanted.empty(); }

void NameNextSave(const std::string& name) {
  busyUntil = 0; // a new picker, not the last one's retry timer
  wanted = name;
}

void SaveAs(const std::string& name) {
  NameNextSave(name);
  Input::Tap(SDL_SCANCODE_S, SDL_SCANCODE_LALT);
}

bool SaveNow(game::Guest& guest, const std::string& name) {
  constexpr game::Address SaveMap = 0x4B4AB0, SaveFight = 0x632400; // what the shortcuts call
  auto& scene = game::Here();
  NameNextSave(name);
  bool saved = (scene.battle ? guest.Method(scene.battle.id, SaveFight)
                             : guest.Method(scene.adventure.id, SaveMap)) & 255;
  wanted.clear();
  busyUntil = 0; // the picker is gone, and the next window may be another
  return saved;
}

static std::vector<SavedGame> Rows(Window front) {
  std::vector<SavedGame> rows;
  auto first = front.At(0x100), end = front.At(0x104);
  if (!first || end <= first) return {};
  for (unsigned i = 0; i < (end-first)/0xCC; ++i) {
    auto name = RecordName(front,i);
    if (!name.empty() && Exists(name)) rows.push_back({name,int(i)});
  }
  return rows;
}

static Menu List(Window front, const std::vector<SavedGame>& rows) {
  Menu menu;
  menu.tabs = {{"",{{"",{}}}}};
  for (auto& row : rows) menu.tabs[0].sections[0].entries.push_back({row.name,TimeOf(row.name)});
  menu.cancelled = [front] { Do(front, {PressButton(front, "Cancel")}); };
  menu.over = [front] { return game::Here().front != front; };
  return menu;
}

static bool ShowLoad(Window front) {
  auto rows = Rows(front);
  auto menu = List(front, rows);
  menu.title = "Load game";
  menu.empty = "No saved games yet";
  menu.hints = {{Button::A,"Load"}, {Button::B,"Back"}};
  menu.action = [=](Button b, int, int entry) {
    if (b != Button::A) return;
    Panels::Close();
    Load(front, rows[entry]);
  };
  Panels::ShowMenu(std::move(menu));
  return true;
}

static bool ShowSave(Window front) {
  if (!wanted.empty()) {
    Save(front, std::exchange(wanted, {}));
    return true;
  }
  auto rows = Rows(front);
  auto fresh = SaveName();
  auto menu = List(front, rows);
  menu.title = "Save game";
  auto& entries = menu.tabs[0].sections[0].entries;
  entries.insert(entries.begin(), {fresh,"New"});
  menu.hints = {{Button::A,"Save"}, {Button::Y,"Change the name"}, {Button::B,"Back"}};
  menu.action = [=](Button b, int, int entry) {
    auto name = entry ? rows[entry-1].name : fresh;
    if (b == Button::A) {
      Panels::Close();
      Save(front, name);
    } else if (b == Button::Y) {
      Panels::Keyboard(name, [front](std::string text) {
        text = Writable(text);
        if (text.empty()) return;
        Panels::Close();
        Save(front, text);
      });
    }
  };
  Panels::ShowMenu(std::move(menu));
  return true;
}

bool ShowSaves(Window front) {
  bool save = front.Table() == vt::SaveGame, load = front.Table() == vt::LoadGame;
  if (!save && !load) return false;
  if (SDL_GetTicks() < busyUntil) return true;
  return save ? ShowSave(front) : ShowLoad(front);
}
}
