// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#pragma once
#include "game/Creature.h"
#include "game/Screen.h"

namespace flip::game {
// Whoever's turn it is: what they own, and where. Everything here is on
// the game's own side panels and overview, too.
struct Kingdom {
  Window frame;
  Address world = 0, player = 0;
  int day = -1; // from zero
  bool ours = false; // a person plays it, and it's their turn
  Resources owned{};

  explicit operator bool() const { return player && ours; }
};
Kingdom CurrentKingdom();
Address Player(Address world, unsigned index); // in turn order
std::vector<Address> ArmiesOf(Address player); // not those inside buildings
std::string Date(int day); // "week 2 day 3", with the month after the first
std::string Mission(const Kingdom&);
Resources Income(Guest&, const Kingdom&); // each day

struct Army {
  Address id = 0;
  std::string name;
  int left = 0, daily = 0; // movement
  bool asleep = false, selected = false;
};
bool DeadHero(Address stack);
std::string ArmyName(Guest&, Address army);
std::vector<Army> Armies(Guest&, const Kingdom&);
std::string FirstHero(const Kingdom&); // the first there is in any army
void ToggleSleep(const Kingdom&, Address army);
void Select(Guest&, const Kingdom&, Address army);
void Open(Guest&, const Kingdom&, Address army);

struct Garrison {
  Address id;
  std::string name;
  bool shelter;
};
std::vector<Garrison> Garrisons(Guest&, const Kingdom&);
bool Sanctuary(Address object);
bool HoldsArmy(Guest&, Address object);
void Manage(Guest&, Address object);

struct Town {
  Address id = 0;
  std::string name;
};
std::vector<Town> Towns(const Kingdom&);
bool OwnsTown(const Kingdom&, Address town);
void Enter(Guest&, const Kingdom&, Address town);
// From the window of one town to the next in the kingdom, around the end.
void NextTown(Guest&, Window town, int direction);
}
