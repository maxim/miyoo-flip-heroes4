// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#include "BattleMenu.h"
#include "Menu.h"
#include "Panel.h"
#include "Saves.h"
#include "Settings.h"

namespace flip {
using namespace game::combat;
using enum Button;

void BattleSave(Turn turn, const std::string& name) {
  game::Order([turn,name](game::Guest& g) {
    if (turn == Current(game::Inspect())) SaveNow(g,name);
  });
}

void BattleGameMenu(Turn turn) {
  auto name = SaveName();
  Menu menu;
  menu.title = "Game";
  menu.battery = true;
  menu.tabs = {{"",{{"",{{"Continue"}, {"Save",name}, {"Save as..."}, {"Load"},
                          {"Options"}, {"New map"}, {"Quit"}}}}}};
  menu.action = [turn,name](Button b,int,int choice) {
    if (b != A) return;
    Panels::Close();
    if (choice == 0) return;
    if (choice == 1) return BattleSave(turn,name);
    if (choice == 4) return game::combat::Press(turn,Command::Options);
    game::Order([turn,choice](game::Guest& g) {
      if (turn != Current(game::Inspect())) return;
      if (choice == 6) return BattleQuit(g,turn.window,turn.Control(Command::Options));
      // Combat window v12 handles Save, Load and New via the same
      // commands as the buttons in the original options dialog.
      auto command = choice == 2 ? 0x8061u : choice == 3 ? 0x8060u : 0x8081u;
      g.Virtual(turn.window.id,12,{command});
    });
  };
  menu.over = [turn] { return turn != Current(game::Here()); };
  Panels::ShowMenu(std::move(menu));
}

void BattleMenu(Turn turn) {
  static constexpr Command commands[]{Command::Auto, Command::Retreat, Command::Surrender, Command::Options};
  constexpr const char* names[]{"Auto combat","Retreat","Surrender","Options"};
  Menu menu;
  menu.title = "Battle";
  MenuSection actions;
  for (int i=0; i<4; ++i) {
    bool enabled = turn.Control(commands[i]).Enabled();
    actions.entries.push_back({names[i],enabled ? "" : "Unavailable",{},!enabled});
  }
  menu.tabs = {{"",{actions}}};
  menu.footer = "During auto combat, press A or B to take over.";
  menu.action = [turn](Button b,int,int choice) {
    if (b != A) return;
    Panels::Close();
    game::combat::Press(turn,commands[choice]);
  };
  Panels::ShowMenu(std::move(menu));
}

void DrawOrder(Turn turn,const Army& army) {
  using namespace Paint;
  Slab({0,0,616,458});
  bool compact = army.size() > 10;
  Text(Type::Title,{22,14},"Turn order",Colors::Gold);
  if (!compact) {
    Text(Type::Read,{262,16},"Speed",Colors::Muted);
    Text(Type::Read,{361,16},"Health",Colors::Muted);
  }
  Rule({22,409},568);
  Text(Type::Read,{22,417},"By speed · morale and ties can change the order.");
  Rule({22,50},568);
  // The actual comparator also looks at a hidden morale roll. Use
  // only visible speed, completed turns and announced waits.
  std::vector<const Unit*> list;
  for (auto& u : army) if (u.count) list.push_back(&u);
  auto rank = [turn](const Unit* u) {
    if (u->id == turn.actor) return 1000;
    if (u->acted) return -1000;
    return u->waited ? -u->speed : u->speed;
  };
  std::stable_sort(list.begin(),list.end(),[&](auto a,auto b){return rank(a)>rank(b);});
  for (int i=0; i<std::min(20,int(list.size())); ++i) {
    auto u = list[i];
    int x = 22+i/10*290, y = 62+(i%10)*34;
    auto marker = u->id == turn.actor ? "Now" : u->acted ? "Done" : std::to_string(i+1);
    Text(Type::Read,{x,y},marker,Colors::Gold);
    Text(Type::Read,{x+55,y},Fit(Type::Read,std::to_string(u->count)+" "+u->name,176),
         u->enemy ? Color{255,147,114} : Colors::Good);
    Text(Type::Read,{x+240,y},compact && u->waited ? "Wait" : std::to_string(u->speed));
    if (!compact) {
      Text(Type::Read,{361,y},std::to_string(u->hp)+" / "+std::to_string(u->maximum));
      if (u->waited) Text(Type::Read,{512,y},"Wait");
    }
  }
}
}
