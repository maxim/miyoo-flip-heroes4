// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#include "Market.h"
#include "Card.h"
#include "Menu.h"
#include "Numbers.h"
#include "Panel.h"
#include "Targets.h"
#include "game/Creature.h"
#include "game/Picture.h"
#include "game/Screen.h"
#include <SDL3/SDL_timer.h>
#include <cstdio>

namespace flip {
using game::Window;

// The questions already answered. The game's window remembers them too,
// but only as a yellow frame.
static struct { Window market; std::string sell, get; uint64_t asked = 0; } deal;

struct Good { Window button; std::string name, label; };

// What one owns is on the left, with the amounts underneath. What one can
// get is on the right, with the prices.
static std::vector<Good> Goods(Window front, bool own) {
  std::vector<Good> found;
  std::function<void(Window)> search = [&](Window parent) {
    for (auto w : parent.Children()) {
      auto name = w.IsButton() ? HelpIn(w) : "";
      name = name.substr(0, name.find(' ')); // "Ore available for trade"
      auto box = w.Bounds();
      bool resource = false;
      for (auto known : game::ResourceNames) resource |= SameWord(name, known);
      if (!w.IsButton()) search(w);
      else if (resource && (box.x < Frame.w/2) == own)
        found.push_back({w, name, LabelOf(front, {box.x-10,box.Bottom()-4,box.w+20,26})});
    }
  };
  search(front);
  return found;
}

static void Press(Window front, Window button) {
  game::Order([front,button](game::Guest& guest) {
    if (game::Inspect().front == front) button.Press(guest);
  });
}

static void Leave(Window front) {
  for (auto w : front.Children())
    if (w.HasKey(game::key::Enter)) Press(front, w);
}

// "41" gold for one wood, or "1 / 3": one ore for three wood.
struct Rate {
  int get = 0, give = 1;
  static Rate Of(const std::string& label) {
    Rate rate;
    if (std::sscanf(label.c_str(), "%d / %d", &rate.get, &rate.give) < 1) return {};
    return rate;
  }
};

static int Digits(const std::string& label) { // "12,616"
  int n = 0;
  for (char c : label) if (c >= '0' && c <= '9') n = 10*n+c-'0';
  return n;
}

static std::string Lower(std::string s) {
  for (char& c : s) if (c >= 'A' && c <= 'Z') c += 'a'-'A';
  return s;
}

static Menu List(Window front, const std::vector<Good>& goods, std::string title) {
  Menu menu;
  menu.title = std::move(title);
  menu.tabs = {{"",{{"",{}}}}};
  menu.over = [front] { return game::Here().front != front; };
  for (auto& good : goods)
    menu.tabs[0].sections[0].entries.push_back({good.name,"",game::Snapshot(good.button.Bounds().Clip(Frame))});
  return menu;
}

static bool AskWhatToSell(Window front) {
  auto goods = Goods(front, true);
  if (goods.empty()) return false;
  auto menu = List(front, goods, "Sell what?");
  auto& entries = menu.tabs[0].sections[0].entries;
  for (size_t i = 0; i < goods.size(); ++i) {
    entries[i].note = "You have "+goods[i].label;
    entries[i].dim = goods[i].label == "0";
  }
  menu.action = [=](Button b, int, int entry) {
    if (b != Button::A) return;
    Panels::Close();
    deal.sell = goods[entry].name;
    Press(front, goods[entry].button);
  };
  menu.cancelled = [front] { Leave(front); };
  Panels::ShowMenu(std::move(menu));
  return true;
}

static bool AskWhatFor(Window front) {
  auto goods = Goods(front, false);
  std::erase_if(goods, [](auto& good) { return good.name == deal.sell; });
  if (goods.empty() || goods[0].label.empty()) return false; // prices come a moment later

  auto sold = Lower(deal.sell);
  auto menu = List(front, goods, "Sell "+sold+" for what?");
  auto& entries = menu.tabs[0].sections[0].entries;
  for (size_t i = 0; i < goods.size(); ++i) {
    auto rate = Rate::Of(goods[i].label);
    entries[i].note = game::Thousands(rate.get)+" for "+game::Thousands(rate.give)+" "+sold;
    entries[i].dim = !rate.get;
  }
  menu.action = [=](Button b, int, int entry) {
    if (b != Button::A) return;
    Panels::Close();
    deal.get = goods[entry].name;
    Press(front, goods[entry].button);
  };
  menu.cancelled = [] { deal.sell.clear(); };
  Panels::ShowMenu(std::move(menu));
  return true;
}

static bool AskHowMuch(Window front) {
  constexpr uint32_t buy = 'B';
  auto goods = Goods(front, false);
  auto good = std::find_if(goods.begin(), goods.end(), [](auto& g) { return g.name == deal.get; });
  auto slider = FindSlider(front);
  auto rate = good == goods.end() ? Rate{} : Rate::Of(good->label);
  if (!rate.get) return false;

  auto sold = Lower(deal.sell), got = Lower(deal.get);
  int owned = 0;
  for (auto& mine : Goods(front, true))
    if (mine.name == deal.sell) owned = Digits(mine.label);
  if (!slider && owned >= rate.give) return false; // it's a moment behind
  if (!slider) {
    Card card;
    card.text = "You need "+std::to_string(rate.give)+" "+sold+" to get "+std::to_string(rate.get)+" "+got+".";
    deal.get.clear();
    Panels::ShowCard(std::move(card), nullptr);
    return true;
  }

  auto amount = NumberFor(front, slider);
  amount.title = deal.sell+" for "+got;
  amount.picture = game::Snapshot(good->button.Bounds().Clip(Frame));
  amount.action = "Trade";
  amount.describe = [=](int n) {
    return std::vector<std::string>{"Sell "+game::Thousands(n*rate.give)+" "+sold, "Get "+game::Thousands(n*rate.get)+" "+got};
  };
  amount.done = [front](bool taken) {
    if (taken) PressWithKey(front, buy);
    if (taken) deal.sell.clear();
    deal.get.clear();
  };
  Panels::ShowAmount(std::move(amount));
  return true;
}

bool ShowMarket(Window front) {
  if (front.Table() != game::vt::Marketplace) return false;
  if (deal.market != front) deal = {front,{},{},SDL_GetTicks()};
  bool asked = deal.sell.empty() ? AskWhatToSell(front) : deal.get.empty() ? AskWhatFor(front) : AskHowMuch(front);

  // The window takes a moment to show what was picked. If it never does,
  // it's better to have the game's own window than nothing at all.
  constexpr uint64_t patience = 1000;
  auto now = SDL_GetTicks();
  if (asked) deal.asked = now;
  return now < deal.asked+patience;
}
}
