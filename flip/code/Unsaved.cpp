// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#include "Unsaved.h"
#include "Card.h"
#include "Saves.h"
#include "game/Combat.h"
#include "game/Kingdom.h"
#include "runtime/runtime.h"
#include <algorithm>
#include <iterator>
#include <utility>

namespace flip::unsaved {
namespace vt = game::vt;
constexpr game::Address MapOfFrame = 0xE4;

// What walking, waking and ending the day change. Anything else a player
// can do goes through a window.
struct Progress {
  int day = -1;
  game::Resources owned{};
  std::vector<std::array<int,3>> armies;
  bool operator==(const Progress&) const = default;
};

static game::Address map;
static Progress kept;
static bool touched, restored;

// A fight has only moved on once somebody has acted.
static game::combat::Moment keptFight;
static bool keepFight; // once it's on the screen and somebody's turn

static Progress Now(game::Guest& g) {
  auto k = game::CurrentKingdom();
  Progress now{k.day,k.owned,{}};
  if (k) for (auto& army : game::Armies(g,k)) now.armies.push_back({int(army.id),army.left,army.asleep});
  return now;
}

static void Remember() {
  game::Order([](game::Guest& g) {
    kept = Now(g);
    keptFight = {};
    keepFight = !restored && game::Here().battle;
    // A game saved or loaded in the middle of a fight changes as it ends.
    touched = std::exchange(restored,false) || game::Here().battle;
  });
}

// The basic dialog only tells about what a walk or a new day did.
static bool Harmless(const game::Scene& scene) {
  constexpr game::Address windows[]{vt::BasicDialog, vt::SaveGame, vt::LoadGame,
                                    vt::Options, vt::NewMap, vt::NewMapOptions, vt::Progress};
  if (scene.OnMap()) return true;
  return std::find(std::begin(windows),std::end(windows),scene.Dialog().Table()) != std::end(windows);
}

void Watch(const game::Scene& scene, bool switched) {
  if (scene.screen == game::Screen::MainMenu) map = 0;
  else if (auto now = scene.adventure.At(MapOfFrame); now && now != map) {
    map = now;
    Remember();
  } else if (switched && !Harmless(scene)) touched = true;
  if (keepFight && game::combat::Current(scene).Ready()) {
    keptFight = game::combat::Now(scene.battle);
    keepFight = false;
  }
}

void Saved() { Remember(); }
void Restored() { restored = true; }

static bool WouldLose(game::Guest& g) {
  auto& scene = game::Here();
  if (scene.battle) return !keptFight || game::combat::Now(scene.battle) != keptFight;
  return touched || Now(g) != kept;
}

// --- Leaving the running game ---

// The game's own commands that drop it without asking.
struct Command {
  const char* title;
  game::Window window; // the map's or the fight's
  game::Address method;
};

static bool agreed;

static void Go(game::Guest& g, Command leave) {
  agreed = true;
  g.Method(leave.window.id,leave.method);
}

static void Ask(Command leave) {
  bool fight{game::Here().battle};
  Card card{leave.title,fight ? "This battle and everything else since your last save will be lost."
                              : "Everything since your last save will be lost."};
  card.choices = {"Save and go on","Go on without saving"};
  auto gone = [=] { return leave.window != (fight ? game::Here().battle : game::Here().adventure); };
  auto answer = [=](int choice) {
    if (choice < 0) return;
    game::Order([=](game::Guest& g) {
      if (gone()) return;
      if (choice || SaveNow(g,SaveName())) Go(g,leave);
    });
  };
  Panels::ShowCard(std::move(card),answer,gone);
}

// True when the command has to wait for an answer.
static bool Hold(const char* title, game::Address window, game::Address method) {
  if (std::exchange(agreed,false)) return false;
  Command leave{title,{window},method};
  game::Order([leave](game::Guest& g) { WouldLose(g) ? Ask(leave) : Go(g,leave); });
  return true;
}
}

// Every way to another game ends in one of these: a shortcut, our menus or
// the game's own. Loading on the map only costs the turn's beginning, which
// has an autosave. Restarting and quitting ask by themselves.
namespace recomp::gen {
void f_004A74B0_lifted(Ctx&);
void f_006320F0_lifted(Ctx&);
void f_006321F0_lifted(Ctx&);

void f_004A74B0(Ctx& c) {
  if (!flip::unsaved::Hold("New map",c.ecx,0x4A74B0)) return f_004A74B0_lifted(c);
  c.esp += 4;
}
// The same two from a fight.
void f_006320F0(Ctx& c) {
  if (!flip::unsaved::Hold("New map",c.ecx,0x6320F0)) return f_006320F0_lifted(c);
  c.esp += 4;
}
void f_006321F0(Ctx& c) {
  if (!flip::unsaved::Hold("Load game",c.ecx,0x6321F0)) return f_006321F0_lifted(c);
  c.esp += 4;
}
}
