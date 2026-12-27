// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#include "game/Kingdom.h"
#include "game/Adventure.h"
#include "runtime/runtime.h"

namespace flip::game {
constexpr Address ArmyTable = 0x97AC4C, TownTable = 0x995F4C;
constexpr Address ClearString = 0x401CE0;

Address Player(Address world, unsigned index) {
  constexpr unsigned players = 6;
  auto entry = index < players ? Read(Read(world+0x640)+4*index) : 0;
  return entry ? entry-4 : 0;
}

Kingdom CurrentKingdom() {
  Kingdom k;
  k.frame = Here().adventure;
  auto map = k.frame.At(0xE4);
  if (!map) return k;

  k.world = map-8;
  k.day = Read<int>(k.world+0xEC);
  k.player = Player(k.world,Read(k.world+0xE4));
  if (!k.player) return k;

  k.owned = Read<Resources>(k.player+0xC8);
  k.ours = !Read<uint8_t>(k.player+0x88);
  return k;
}

std::string Date(int day) {
  auto text = "week "+std::to_string(1+day/7%4)+" day "+std::to_string(1+day%7);
  return day < 28 ? text : "month "+std::to_string(1+day/28)+" "+text;
}

std::string Mission(const Kingdom& k) {
  // Scenario Information indexes the two arrays by player colour, not
  // turn order (818002, 8181D2).
  auto colour = Read(k.player+0x84);
  if (colour >= 6) return {};
  auto win = String(k.world+0xA94+16*colour);
  auto lose = String(k.world+0x27C+16*colour);
  if (!win.empty()) win = "Victory: "+win;
  if (!lose.empty()) win += (win.empty() ? "Defeat: " : "\n\nDefeat: ")+lose;
  return win;
}

Resources Income(Guest& guest, const Kingdom& k) {
  constexpr Address DailyIncome = 0x7E10F0; // (int out[7], day)
  auto out = guest.Temp(Resources{});
  guest.Method(k.player, DailyIncome, {out, Address(k.day)});
  return Read<Resources>(out);
}

// The game's own list of pointers: begin at +10, end at +14.
static std::vector<Address> Entries(Address list) {
  constexpr unsigned most = 256;
  Address first = Read(list+0x10), end = Read(list+0x14);
  std::vector<Address> found;
  if (!first || end < first) return found;
  for (auto p = first; p < end && found.size() < most; p += 4)
    if (auto entry = Read(p)) found.push_back(entry);
  return found;
}

std::vector<Address> ArmiesOf(Address player) {
  std::vector<Address> armies;
  for (auto entry : Entries(Read(player+0x68)))
    if (Read(entry-12) == ArmyTable) armies.push_back(entry-12);
  return armies;
}

static std::string NameOf(Guest& guest, Address object) {
  auto out = guest.Temp(std::array<Address,4>{});
  guest.Virtual(object, 2, {out});
  auto name = String(out);
  guest.Method(out, ClearString, {1});
  return name;
}

bool DeadHero(Address stack) {
  // t_hero v44 (731910). A fallen hero still has a level and a portrait.
  return Read(stack+8) == 0x989298 && Read<uint8_t>(stack+0x61C);
}

std::string ArmyName(Guest& g, Address army) {
  auto name = NameOf(g,army+12);
  for (int i = 0; i < 7; ++i) {
    auto stack = Read(army+0x84+4*i);
    if (stack && DeadHero(stack)) name = String(stack+0x6A8)+" (dead)   ·   "+name;
  }
  return name;
}

std::vector<Army> Armies(Guest& guest, const Kingdom& k) {
  constexpr Address Selected = 0x4B5E90;
  auto selected = guest.Method(k.frame.id, Selected);

  std::vector<Army> armies;
  for (auto id : ArmiesOf(k.player)) {
    Army army{id};
    army.name = ArmyName(guest,army.id);
    army.asleep = Read<uint8_t>(army.id+0x13C);
    army.selected = army.id == selected;

    auto moves = Moves(guest, army.id);
    army.left = moves.left;
    army.daily = moves.daily;
    armies.push_back(std::move(army));
  }
  return armies;
}

std::string FirstHero(const Kingdom& k) {
  constexpr Address Hero = 0x989298;            // at a stack's +8
  constexpr unsigned stacks = 0x84, name = 0x6A8; // in an army, and in a hero
  constexpr int places = 7;
  for (auto army : ArmiesOf(k.player))
    for (int i = 0; i < places; ++i)
      if (auto stack = Read(army+stacks+4*i); Read(stack+8) == Hero) return String(stack+name);
  return {};
}

bool Sanctuary(Address object) {
  return Read(object) == 0x990860 || Read(object) == 0x990AD0; // land and sea
}

bool HoldsArmy(Guest& g, Address object) {
  if (!Sanctuary(object) && Read(object) != 0x98CCEC && Read(object) != 0x974D34) return false;
  // The owner test from both native double-click handlers (80B890,
  // 79D780). Don't inspect another player's troops, even out of sight.
  auto owner = object+0x40+Read(Read(object+0x40)+8);
  if (g.Virtual(owner,9) != Read(Read(object+0x24)+0x278)) return false;
  return !(g.Method(object+0x54,0x63FCB0) & 255);
}

std::vector<Garrison> Garrisons(Guest& g, const Kingdom& k) {
  // Stationed troops aren't in the player's mobile army list.
  std::vector<Garrison> found;
  auto end = Read(k.world+0x600);
  for (auto p = Read(k.world+0x5FC); p && p < end; p += 12) {
    auto object = Read(p);
    if (object && HoldsArmy(g,object))
      found.push_back({object,NameOf(g,object),Sanctuary(object)});
  }
  return found;
}

void Manage(Guest& g, Address object) {
  if (HoldsArmy(g,object)) g.Virtual(object,20,{0,Here().adventure.id});
}

std::vector<Town> Towns(const Kingdom& k) {
  std::vector<Town> towns;
  for (auto entry : Entries(Read(k.player+0x2BC)))
    if (Read(entry) == TownTable) towns.push_back({entry,String(entry+0xD4)});
  return towns;
}

// Armies come and go, so a panel's choice is checked against the list
// once more.
static bool Has(const Kingdom& k, unsigned list, Address entry) {
  for (auto other : Entries(Read(k.player+list)))
    if (other == entry) return true;
  return false;
}

void ToggleSleep(const Kingdom& k, Address army) {
  // W/Z (4BF1C0, 4BF267) set just this flag and display a message.
  // Apply it to the requested army without changing the selection.
  if (Has(k,0x68,army+12) && Read(army) == ArmyTable)
    recomp::Wr8(army+0x13C,!Read<uint8_t>(army+0x13C));
}

void Select(Guest& guest, const Kingdom& k, Address army) {
  if (Has(k, 0x68, army+12)) guest.Method(k.frame.id, 0x4B5EB0, {army});
}

void Open(Guest& guest, const Kingdom& k, Address army) {
  if (Has(k, 0x68, army+12)) guest.Method(k.frame.id, 0x4B6340, {army});
}

bool OwnsTown(const Kingdom& k, Address town) {
  return k && town && Has(k, 0x2BC, town);
}

void Enter(Guest& guest, const Kingdom& k, Address town) {
  if (!OwnsTown(k,town)) return;
  auto army = guest.Method(k.frame.id,0x4B5E90);
  guest.Method(k.frame.id,0x4B6790,{town,0});

  // Paging between towns can replace army selection with a town.
  // The window is modal: the army might no longer exist on return.
  auto scene = Inspect();
  if (!army || scene.screen != Screen::Map || scene.adventure != k.frame) return;
  auto now = CurrentKingdom();
  if (now && now.world == k.world && now.player == k.player &&
      guest.Method(k.frame.id,0x4B5E90) != army) Select(guest,now,army);
}

// What a click in the town window's own list of towns does: it moves the
// mark in the list and shows the town. The list's keys, Page Up and Page
// Down, only move the mark.
void NextTown(Guest& guest, Window window, int direction) {
  constexpr unsigned town = 0x6D0, list = 0x6D4;
  constexpr Address Mark = 0x8A4A30, Show = 0x8B6B80;
  auto k = CurrentKingdom();
  if (!k) return;

  auto towns = Towns(k);
  int count = int(towns.size());
  for (int i = 0; i < count; ++i)
    if (towns[i].id == window.At(town) && count > 1) {
      auto next = towns[(i+count+direction)%count].id;
      guest.Method(window.At(list), Mark, {next});
      guest.Method(window.id, Show, {next});
      return;
    }
}
}
