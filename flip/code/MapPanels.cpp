// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#include "MapPanels.h"
#include "Input.h"
#include "Menu.h"
#include "Panel.h"
#include "Saves.h"
#include "game/Adventure.h"
#include "game/Kingdom.h"
#include <SDL3/SDL_scancode.h>

namespace flip {
// The game's own shortcuts, so that everything it checks before obeying
// one still counts. The window may have changed since the panel opened.
static void Shortcut(SDL_Scancode key, SDL_Scancode modifier = SDL_SCANCODE_UNKNOWN) {
  Panels::Close();
  if (game::Inspect().screen == game::Screen::Map) Input::Tap(key, modifier);
}

static bool LeftTheMap() { return game::Here().screen != game::Screen::Map; }

// --- Start ---

void ShowSystemMenu() {
  auto name = SaveName();
  Menu menu;
  menu.title = "Game";
  menu.battery = true;
  menu.tabs = {{"",{{"",{{"Save",name}, {"Save as..."}, {"Load"}, {"Options"}, {"New map"}, {"Quit"}}}}}};
  menu.action = [name](Button b, int, int entry) {
    if (b != Button::A) return;
    constexpr auto Alt = SDL_SCANCODE_LALT;
    switch (entry) {
      case 0: Panels::Close(); return SaveAs(name);
      case 1: return Shortcut(SDL_SCANCODE_S, Alt);
      case 2: return Shortcut(SDL_SCANCODE_L, Alt);
      case 3: return Shortcut(SDL_SCANCODE_O, Alt);
      case 4: return Shortcut(SDL_SCANCODE_N, Alt);
      case 5: return Shortcut(SDL_SCANCODE_X, Alt);
    }
  };
  menu.over = LeftTheMap;
  Panels::ShowMenu(std::move(menu));
}

// --- Select ---

static std::string Movement(const game::Army& army) {
  if (army.asleep) return "Asleep";
  if (army.left <= 0 || army.daily <= 0) return "Done for today";
  if (army.left >= army.daily) return "All its movement left";
  return std::to_string(std::max(1, 100*army.left/army.daily))+"% of its movement left";
}

static MenuTab Places(const std::vector<game::Army>& armies, const std::vector<game::Town>& towns,
                      const std::vector<game::Garrison>& stationed) {
  MenuTab tab{"Go to",{{"Armies",{}},{"Towns",{}},{"Stationed troops",{}}}};
  for (auto& army : armies) tab.sections[0].entries.push_back({army.name,Movement(army)});
  for (auto& town : towns) tab.sections[1].entries.push_back({town.name,"Enter"});
  for (auto& post : stationed)
    tab.sections[2].entries.push_back({post.name,post.shelter ? "Leave" : "Open garrison"});
  tab.hints = {{Button::A,"Go"}, {Button::X,"Look inside"}};
  if (!armies.empty()) tab.hints.emplace_back(Button::Y,"Sleep / wake");
  tab.hints.emplace_back(Button::B,"Back");
  std::erase_if(tab.sections, [](auto& section) { return section.entries.empty(); });
  return tab;
}

struct Command { const char* name; const char* note; SDL_Scancode key; };
static std::vector<Command> Commands(bool asleep, bool mission) {
  return {
    {"Quests",mission ? "X: Mission goal" : "",SDL_SCANCODE_Q},
    {"World map","",SDL_SCANCODE_V},
    {"Puzzle map","",SDL_SCANCODE_P},
    {"Dig for the grail","This army, here",SDL_SCANCODE_D},
    asleep ? Command{"Wake up","This army",SDL_SCANCODE_W} : Command{"Sleep","Leave this army out",SDL_SCANCODE_Z},
    {"Surface or underground","",SDL_SCANCODE_U},
    {"Marketplace","",SDL_SCANCODE_M},
    {"Thieves' guild","The other players",SDL_SCANCODE_G},
  };
}

static MenuTab Actions(const std::vector<Command>& commands) {
  MenuTab tab{"Actions",{{"",{}}}};
  for (auto& c : commands) tab.sections[0].entries.push_back({c.name,c.note});
  return tab;
}

static MenuTab Wealth(const game::Resources& owned, const game::Resources& income) {
  MenuTab tab{"Kingdom",{{"",{}}}};
  auto& entries = tab.sections[0].entries;
  for (size_t i = 0; i < owned.size(); ++i) {
    std::string name = game::ResourceNames[i];
    name[0] = char(name[0]-'a'+'A');
    entries.push_back({name+": "+game::Thousands(owned[i]),
                       income[i] ? "+"+game::Thousands(income[i])+" a day" : ""});
  }
  entries.push_back({"All towns, armies and mines","Overview"});
  return tab;
}

static void Build(game::Guest& guest, game::Address focus = 0) {
  auto k = game::CurrentKingdom();
  if (!k || game::Inspect().screen != game::Screen::Map) return;
  auto armies = game::Armies(guest, k);
  auto towns = game::Towns(k);
  auto stationed = game::Garrisons(guest,k);

  bool asleep = false;
  for (auto& army : armies) asleep |= army.selected && army.asleep;
  auto mission = game::Mission(k);
  auto commands = Commands(asleep,!mission.empty());

  Menu menu;
  menu.title = game::Date(k.day);
  menu.title[0] = char(menu.title[0]-'a'+'A');
  menu.battery = true;
  menu.tabs = {Places(armies, towns, stationed), Actions(commands), Wealth(k.owned, game::Income(guest, k))};
  for (size_t i = 0; i < armies.size(); ++i)
    if (focus ? armies[i].id == focus : armies[i].selected) menu.focus = int(i);

  menu.action = [armies,towns,stationed,commands,mission](Button b, int tab, int entry) {
    auto order = [](auto go) {
      Panels::Close();
      game::Order([go](game::Guest& guest) {
        if (auto k = game::CurrentKingdom()) go(guest, k);
      });
    };
    if (entry < 0) return;
    int count = int(armies.size());
    if (tab == 0 && entry < count) {
      auto id = armies[entry].id;
      if (b == Button::Y) return order([id](game::Guest& g, auto& k) {
        if (game::Inspect().screen != game::Screen::Map) return;
        game::ToggleSleep(k,id);
        Build(g,id);
      });
      if (b == Button::A) order([id](game::Guest& g, auto& k) { game::Select(g, k, id); });
      if (b == Button::X) order([id](game::Guest& g, auto& k) { game::Open(g, k, id); });
      return;
    }
    if (tab == 0 && (b == Button::A || b == Button::X)) {
      int index = entry-count-int(towns.size());
      if (index >= 0) return order([post=stationed[index],b](game::Guest& g, auto&) {
        if (b == Button::A) return game::Manage(g,post.id);
        if (auto text = game::InspectGarrison(g,post.id); !text.empty())
          Panels::TextPage(post.name,text);
      });
      auto id = towns[entry-count].id;
      return order([id](game::Guest& g, auto& k) { game::Enter(g, k, id); });
    }
    if (tab == 1 && entry == 0 && b == Button::X && !mission.empty())
      return Panels::TextPage("Mission goal",mission);
    if (b != Button::A) return;
    if (tab == 1) return Shortcut(commands[entry].key);
    Shortcut(SDL_SCANCODE_K);
  };
  menu.over = LeftTheMap;
  Panels::ShowMenu(std::move(menu));
}

void ShowQuickPanels() { game::Order([](game::Guest& g) { Build(g); }); }
}
