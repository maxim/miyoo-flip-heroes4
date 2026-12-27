// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#pragma once
#include "game/Screen.h"

namespace flip::game {
struct Tile {
  Point xy{-1,-1};
  int layer = 0;
  bool operator==(const Tile&) const = default;
};

struct Destination {
  Tile tile;
  Address level = 0; // low byte selects e.g. bridge vs ground
  bool operator==(const Destination&) const = default;
};

struct Turn {
  Window frame, map;
  Address world = 0, army = 0, targeter = 0;
  Tile home;
  int day = 0, viewer = -1, player = -1, layer = 0;
  bool ready = false, walking = false;
  bool operator==(const Turn&) const = default;

  bool Contains(Tile) const;
  Point Project(Tile) const;
  Point Origin() const { return MapOrigin(map); }
  Point Screen(Point worldPixel) const;
  int Gold() const;
};

Turn AdventureTurn(const Scene&);
struct Movement { int left = 0, daily = 0; };
struct MovableArmy {
  Address id = 0;
  std::string name;
};
MovableArmy Available(Guest&, const Turn&, int direction);
bool SelectArmy(Guest&, const Turn&, int direction);
bool ReminderEnabled();
bool MovementQuestion(Window);
void EndTurn(Guest&, const Turn&);
std::string Opponent(const Turn&);
Movement Moves(Guest&, Address army);
struct Step { Point pixel; bool today, guarded; };
struct Route {
  std::vector<Step> steps;
  Destination goal;
  Address garrison = 0, subject = 0;
  int cost = 0, days = 0, firstCost = 0;
  bool guarded = false, self = false;
  bool endsMovement = false, intercepted = false;
  Address directTown = 0; // No army: open the town, not a movement order.
  std::string name, kind, action;
  bool Reachable() const { return !steps.empty(); }
};

struct Place {
  Tile tile;
  std::string name;
  int cost;
};
std::vector<Place> Places(Guest&, const Turn&, Tile center, bool labels);
std::string InspectGarrison(Guest&, Address object);
std::string Explain(Guest&, const Turn&, Point pixel, const Route&);
bool SafeStep(const Turn&, Tile, const Route&);
Tile Snap(Guest&, const Turn&, Tile from, Tile straight);
Tile PickTile(Guest&, const Turn&, Point pixel);
Route Preview(Guest&, const Turn&, Point pixel, Movement);
struct SpellAim { std::string spell, target; };
SpellAim SpellAt(Guest&, const Turn&, Point pixel);
std::vector<Place> SpellTargets(Guest&, const Turn&);
void CancelTarget(Guest&, const Turn&);
void Act(Guest&, const Turn&, Point pixel, const Route&);
Destination PendingGoal(const Turn&);
void StopWalk(Guest&, const Turn&);
}
