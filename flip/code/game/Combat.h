// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#pragma once
#include "game/Screen.h"

namespace flip::game::combat {
enum class Command : unsigned {
  Auto=0x100, Cancel=0x114, Book=0x118, Defend=0x148,
  Options=0x160, Retreat=0x17C, Surrender=0x190, Wait=0x198
};

enum class Stage { Normal, MoveWho, Destination, Protector, Client, Offering, Revive, Push };

struct Turn {
  Window window, field;
  Address board = 0, actor = 0, aim = 0;
  int phase = 0;
  bool automatic = false, waited = false;
  unsigned round = 0;
  Stage stage = Stage::Normal;
  Address source = 0;
  bool remains = false;
  bool Ready() const { return actor && phase == 2 && !automatic; }
  bool operator==(const Turn&) const = default;
  Window Control(Command c) const { return {window.At(unsigned(c))}; }
};
Turn Current(const Scene&);

// Tells two moments of the same fight apart, also with a window over it.
struct Moment {
  Address actor = 0;
  unsigned round = 0;
  bool waited = false; // who waits comes back in the same round
  explicit operator bool() const { return actor; }
  bool operator==(const Moment&) const = default;
};
Moment Now(Window battle); // empty when nobody can act yet
void Press(Turn,Command);

enum class Eligibility { Unknown, Good, Bad };
struct Unit {
  Address id;
  Point feet, pick;
  std::string name;
  int count, hp, maximum, size;
  unsigned owner;
  bool enemy;
  int speed;
  bool acted, waited;
  bool fallenHero;
  Eligibility eligibility = Eligibility::Unknown;
};
using Army = std::vector<Unit>;
extern unsigned hiddenFlags;
std::string StackName(Address);
Army Creatures(Guest&, Turn);
void ReadStats(Guest&,Army&);
const Unit* Find(const Army&, Address);

enum class Action { None, Move, Approach, Attack, Shoot, Area, Cast };
struct Preview {
  Action action = Action::None;
  Address target = 0;
  Point at, stand, cell;
  int mode = 0, turns = 0, direction = -1;
  int low = -1, high = -1, minKills = 0, maxKills = 0;
  std::string text;
  bool canReply = false, areaSpell = false;
  int remembered = -1;
  std::vector<Address> area;
  bool Attack() const { return action == Action::Attack || action == Action::Shoot; }
  bool operator==(const Preview&) const = default;
};
Preview Hover(Guest&, Turn, Point);
// L2 stores only recipes for hovers, never native action pointers.
struct Choice { int mode; Point at; };
using Choices = std::vector<Choice>;
void PreferAttack(Guest&,Turn);
Preview Cycle(Guest&,Turn,const Unit&,const Preview&,Choices&);
void Explain(Turn, Preview);
bool Confirm(Guest&, Turn, const Preview&);
}
