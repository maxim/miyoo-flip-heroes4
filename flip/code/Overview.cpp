// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#include "Overview.h"
#include "Card.h"
#include "Menu.h"
#include "Panel.h"
#include "Pieces.h"
#include "Stats.h"
#include "Targets.h"
#include "game/Creature.h"
#include "game/Screen.h"

namespace flip {
using game::Address;
using game::Guest;
using game::Window;
namespace vt = game::vt;

// The window has three lists, and shows a few rows of one at a time. All
// the rows are there from the start, hidden.
struct List {
  const char* label;
  unsigned window; // where the overview keeps it
};
constexpr List lists[]{{"Towns",0x1C8}, {"Heroes",0x18C}, {"Armies",0xD4}};
enum { Towns, Heroes, Armies };

struct Row {
  std::string name, note, troops, forHire;
  Address troopsAt = 0; // part of the town or the army
};

// --- What the rows say ---

static std::string Joined(const std::vector<std::string>& names) {
  std::string all;
  for (auto& name : names) all += (all.empty() ? "" : ", ")+name;
  return all;
}

static void ReadTroops(Guest& guest, Window places, Row& row) {
  constexpr unsigned array = 0xD0;
  row.troopsAt = places.At(array);
  std::vector<std::string> names;
  int creatures = 0;
  for (auto place : places.Children(true)) {
    auto stack = game::StackIn(place);
    if (!stack) continue;
    names.push_back(OneLine(game::NameOf(guest, stack)));
    creatures += stack.count;
  }
  row.troops = Joined(names);
  row.note = creatures == 1 ? "1 creature" : game::Thousands(creatures)+" creatures";
}

static Row ReadRow(Guest& guest, Window window) {
  Row row;
  std::string income;
  for (auto w : window.Children(true)) {
    if (w.Table() == vt::Button && row.name.empty()) row.name = HelpIn(w);
    else if (w.Table() == vt::CreatureArray) ReadTroops(guest, w, row);
    else if (w.Table() == vt::ForHire) {
      std::vector<std::string> names;
      for (auto portrait : w.Children(true))
        if (auto name = OneLine(portrait.Help()); !name.empty()) names.push_back(name);
      row.forHire = Joined(names);
    }
    else if (w.Table() == vt::Text && std::atoi(w.Text().c_str()) > 0) income = w.Text();
  }
  if (!income.empty()) row.note = "+"+game::Thousands(std::atoi(income.c_str()))+" gold a day";
  return row;
}

static std::string Level(Window front, int hero) {
  constexpr unsigned heroes = 0x154, level = 0x6A0;
  return "Level "+std::to_string(game::Read<int>(game::Read(front.At(heroes)+4*hero)+level));
}

static std::vector<Row> RowsIn(Guest& guest, Window front, int list) {
  std::vector<Row> rows;
  for (auto w : Window{front.At(lists[list].window)}.Children(true)) {
    if (w.Table() != vt::Window) continue;
    auto row = ReadRow(guest, w);
    if (row.name.empty()) continue;
    if (list == Heroes) row.note = Level(front, int(rows.size()));
    rows.push_back(std::move(row));
  }
  return rows;
}

// --- One of them ---

// What a click on one does: a town opens in its place, and an army is
// selected on the map behind it.
static void Go(Window front, int list, const Row& row, Window okay) {
  constexpr Address OpenTown = 0x75A7C0, SelectArmy = 0x75AAE0; // (button, which)
  constexpr unsigned inTown = 0x54, inArmy = 0x74;
  game::Order([=,at = row.troopsAt](Guest& guest) {
    if (game::Inspect().front != front) return;
    if (list == Towns) guest.Method(front.id, OpenTown, {0, at-inTown});
    else {
      guest.Method(front.id, SelectArmy, {0, at-inArmy});
      okay.Press(guest);
    }
  });
}

static void ShowRow(Window front, int list, const Row& row, Window okay) {
  Card card{row.name};
  if (list == Towns) {
    card.facts = {{"Income", row.note}};
    card.text = row.troops.empty() ? "Nobody guards it." : "Garrison: "+row.troops+".";
    if (!row.forHire.empty()) card.text += "\n\nFor hire: "+row.forHire+".";
  } else {
    card.text = row.troops+".";
  }
  card.choices = {list == Towns ? "Enter the town" : "Go to the army", "Back"};
  Panels::ShowCard(std::move(card), [=](int choice) {
    if (choice == 0) Go(front, list, row, okay);
  }, Gone(front));
}

// The game has the numbers of one hero at a time, on the right.
static void ShowHero(Window front, int index, const std::string& title) {
  game::Order([=](Guest& guest) {
    constexpr Address ShowHeroes = 0x75A400, Pick = 0x75AB10; // (button), (button, hero)
    constexpr Rect numbers{500,36,270,460};
    if (game::Inspect().front != front) return;
    guest.Method(front.id, ShowHeroes, {0});
    guest.Method(front.id, Pick, {0, Address(index)});
    ShowStats(front, title, numbers);
  });
}

// --- All of them ---

bool ShowOverview(Guest& guest, Window front) {
  if (front.Table() != vt::Overview) return false;
  Window okay;
  for (auto w : front.Children())
    if (w.HasKey(game::key::Enter)) okay = w;
  if (!okay) return false;

  Menu menu;
  menu.title = "Kingdom";
  std::vector<std::vector<Row>> rows;
  for (int list : {Towns, Heroes, Armies}) {
    rows.push_back(RowsIn(guest, front, list));
    MenuSection section;
    for (auto& row : rows.back()) section.entries.push_back({row.name, row.note});
    menu.tabs.push_back({lists[list].label, {section}});
  }

  menu.hints = {{Button::A,"Look"}, {Button::B,"Back"}};
  menu.action = [=](Button b, int tab, int entry) {
    if (b != Button::A) return;
    auto& row = rows[tab][entry];
    if (tab == Heroes) ShowHero(front, entry, row.name+", l"+row.note.substr(1));
    else ShowRow(front, tab, row, okay);
  };
  menu.cancelled = [=] { PressIn(front, okay); };
  menu.over = Gone(front);
  Panels::ShowMenu(std::move(menu));
  return true;
}
}
