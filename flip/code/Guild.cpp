// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#include "Guild.h"
#include "Menu.h"
#include "Panel.h"
#include "Pieces.h"
#include "Targets.h"
#include "game/Picture.h"
#include "game/Screen.h"
#include <map>

namespace flip {
using game::Window;
using game::Address;
namespace vt = game::vt;

struct GuildSpell {
  Address id;
  std::string name;
  int level, cost;
  unsigned school;
};

// The guild's list has the spells of every level, by name.
static std::vector<GuildSpell> SpellsIn(Window guild) {
  constexpr unsigned list = 0x178, end = 0x17C;
  constexpr Address records = 0xAC75D0;
  constexpr unsigned stride = 0x88, level = 0x20, cost = 0x24, school = 0x38, known = 188;
  std::vector<GuildSpell> spells;
  for (auto p = guild.At(list); p < guild.At(end) && spells.size() < known; p += 4) {
    auto id = game::Read(p);
    if (id >= known) return {};
    auto record = records+id*stride;
    spells.push_back({id, game::String(record), game::Read<int>(record+level), game::Read<int>(record+cost),
                      game::Read(record+school)});
  }
  return spells;
}

static std::string Note(const GuildSpell& spell) {
  constexpr const char* schools[]{"Life","Order","Death","Chaos","Nature"};
  std::string points = std::to_string(spell.cost)+(spell.cost == 1 ? " point" : " points");
  return spell.school < std::size(schools) ? std::string(schools[spell.school])+"  ·  "+points : points;
}

// --- Pictures ---

// The game shows two levels at a time, so the pictures of the others are
// only there once it has turned its page. They stay for the next visit.
static std::map<std::string,Paint::Icon> icons;

static void KeepPictures(Window parent) {
  for (auto w : parent.Children()) {
    if (w.Table() != vt::SpellIcon) { KeepPictures(w); continue; }
    auto& icon = icons[HelpIn(w)];
    if (!icon) icon = game::Snapshot(w.Bounds().Clip(Frame));
  }
}

static bool HavePictures(const std::vector<GuildSpell>& spells) {
  for (auto& spell : spells)
    if (!icons.contains(spell.name)) return false;
  return true;
}

// --- The list ---

static struct { int tab = 0, entry = 0; } last; // where the player left off

static void OpenSpell(Window front, Address id) {
  constexpr Address ShowSpell = 0x763BC0; // (sender, id)
  game::Order([=](game::Guest& guest) {
    if (game::Inspect().front == front) guest.Method(front.id, ShowSpell, {0, id});
  });
}

static bool ShowList(Window front, const std::vector<GuildSpell>& spells, Window leave) {
  Menu menu;
  menu.title = "Mage guild";
  std::vector<std::vector<Address>> ids;
  for (int level = 1; level <= 5; ++level) {
    MenuSection section;
    std::vector<Address> here;
    for (auto& spell : spells) {
      if (spell.level != level) continue;
      section.entries.push_back({spell.name, Note(spell), icons[spell.name]});
      here.push_back(spell.id);
    }
    if (here.empty()) continue;
    menu.tabs.push_back({"Level "+std::to_string(level), {section}});
    ids.push_back(here);
  }
  if (menu.tabs.size() == 1) menu.title += ", level "+std::to_string(spells[0].level);
  menu.tab = std::min(last.tab, int(menu.tabs.size())-1);
  menu.focus = last.entry;

  menu.hints = {{Button::A,"Read"}, {Button::B,"Back"}};
  menu.action = [=](Button b, int tab, int entry) {
    if (b != Button::A && b != Button::X) return;
    last = {tab, entry};
    Panels::Close();
    OpenSpell(front, ids[tab][entry]);
  };
  menu.cancelled = [=] { last = {}; PressIn(front, leave); };
  menu.over = Gone(front);
  Panels::ShowMenu(std::move(menu));
  return true;
}

// --- One spell ---

// Not by its button. A click takes a moment, and the window stays open,
// so the same spell would be back over a page without that button.
static void CloseSpell(Window front) {
  constexpr Address ShowSpells = 0x763740; // (sender)
  game::Order([front](game::Guest& guest) {
    if (game::Inspect().front == front) guest.Method(front.id, ShowSpells, {0});
  });
}

// The spell is on the left page, and who knows it on the right one.
static bool ShowSpell(Window front) {
  Card card;
  std::vector<std::string> heroes;
  constexpr int tallest = 30, margin = Frame.w/2;
  for (auto w : TextsIn(front)) {
    auto box = w.Bounds();
    bool heading = box.h < tallest, left = box.x < margin;
    if (heading && left) card.title = OneLine(w.Text());
    else if (heading) continue; // "Hero List"
    else if (!left) heroes.push_back(OneLine(w.Text()));
    else card.text += (card.text.empty() ? "" : "\n\n")+w.Text();
  }
  if (card.title.empty() || card.text.empty()) return false;
  for (auto& hero : heroes) card.text += (&hero == &heroes[0] ? "\n\n" : "\n")+hero;

  card.picture = icons[card.title];
  card.choices = {"Back to the list"};
  Panels::ShowCard(std::move(card), [=](int) { CloseSpell(front); }, Gone(front));
  return true;
}

bool ShowGuild(Window front) {
  if (front.Table() != vt::MageGuild) return false;
  Window leave;
  bool reading = false;
  for (auto w : ButtonsIn(front)) {
    if (w.HasKey(game::key::Escape)) leave = w;
    if (w.HasKey(game::key::Enter)) reading = true; // it goes back to the list
  }
  if (reading) return ShowSpell(front);

  auto spells = SpellsIn(front);
  if (spells.empty() || !leave) return false;
  KeepPictures(front);

  static Window turned; // to its second page, for the pictures there
  bool complete = HavePictures(spells);
  if (complete || turned == front) {
    turned = {};
    return ShowList(front, spells, leave);
  }
  turned = front;
  game::Order([front](game::Guest& guest) {
    constexpr Address NextPage = 0x7639A0;
    if (game::Inspect().front == front) guest.Method(front.id, NextPage);
  });
  return true;
}
}
