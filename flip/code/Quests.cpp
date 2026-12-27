// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#include "Quests.h"
#include "MapTurn.h"
#include "Menu.h"
#include "Panel.h"
#include "Pieces.h"
#include "Targets.h"
#include "game/Screen.h"

namespace flip {
using game::Window;
namespace vt = game::vt;

// The log shows three at a time, but has the text of each.
struct Quest { std::string text; game::Tile place; };

static std::vector<Quest> QuestsIn(Window log) {
  constexpr unsigned first = 0xDC, end = 0xE0, each = 0x14, most = 200;
  std::vector<Quest> quests;
  for (auto at = log.At(first); at < log.At(end) && quests.size() < most; at += each)
    quests.push_back({game::Characters(game::Read(at)), game::Read<game::Tile>(at+4)});
  return quests;
}

static void ShowQuest(Window log, const Quest& quest, Window okay) {
  Card card{"Quest", quest.text};
  card.choices = {"Show on the map", "Back"};
  Panels::ShowCard(std::move(card), [=](int choice) {
    if (choice != 0) return;
    AimAt(quest.place);
    PressIn(log, okay);
  }, Gone(log));
}

bool ShowQuests(Window front) {
  if (front.Table() != vt::QuestLog) return false;
  Window okay;
  for (auto w : front.Children())
    if (w.HasKey(game::key::Enter)) okay = w;
  if (!okay) return false;

  auto quests = QuestsIn(front);
  MenuSection section;
  for (auto& quest : quests) section.entries.push_back({OneLine(quest.text)});

  Menu menu;
  menu.title = "Quests";
  menu.empty = "Nobody has given you a quest yet.";
  menu.tabs = {{"",{section}}};
  menu.hints = {{Button::A,"Read"}, {Button::B,"Back"}};
  menu.action = [=](Button b, int, int entry) {
    if (b == Button::A && entry >= 0) ShowQuest(front, quests[entry], okay);
  };
  menu.cancelled = [=] { PressIn(front, okay); };
  menu.over = Gone(front);
  Panels::ShowMenu(std::move(menu));
  return true;
}
}
