// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#include "TownPanels.h"
#include "Menu.h"
#include "Panel.h"
#include "Stats.h"
#include "Targets.h"
#include "game/Kingdom.h"
#include "game/Picture.h"
#include "game/Screen.h"
#include "game/Town.h"
#include <algorithm>
#include <utility>

namespace flip {
using game::Window;
namespace vt = game::vt;
namespace key = game::key;

static void Press(Window front, Window button) {
  game::Order([front,button](game::Guest& guest) {
    if (game::Inspect().front == front) button.Press(guest);
  });
}

static Window Named(Window front, const char* help) {
  for (auto w : front.Children())
    if (w.IsButton() && OneLine(w.Help()) == help) return w;
  return {};
}

static Window WithKey(Window front, uint32_t key) {
  for (auto w : front.Children())
    if (w.HasKey(key)) return w;
  return {};
}

// --- Everything the town can recruit ---

// The panel closes while the game asks how many, and then opens again,
// where the player left off.
static int lastRecruit = 0;

struct Recruits {
  Window button;
  int kind;
  std::string name; // "26 bandits"
};

static std::vector<Recruits> FindRecruits(Window castle) {
  constexpr unsigned buttons = 0xD4, count = 0x348, kinds = 0x108, each = 0x5C;
  constexpr int most = 6;
  std::vector<Recruits> found;
  int n = std::min(castle.At<int>(count), most);
  for (int i = 0; i < n; ++i) {
    Window button{castle.At(buttons+4*i)};
    // Under the picture: "26 bandits", and then "Growth: 26".
    auto box = button.Bounds();
    auto name = LabelOf(castle, {box.x-6,box.Bottom(),box.w+12,30});
    found.push_back({button, castle.At<int>(kinds+each*i), name});
  }
  return found;
}

// The window has a cell for each kind, with the picture in its corner.
static Rect CellOf(Window button) {
  constexpr int margin = 10, size = 262;
  auto picture = button.Bounds();
  return {picture.x-margin, picture.y-margin, size, size};
}

static bool ShowCastle(Window front) {
  auto recruits = FindRecruits(front);
  Menu menu;
  menu.title = "Recruit";
  menu.tabs = {{"",{{"",{}}}}};
  for (auto& [button,kind,name] : recruits) {
    if (name.empty()) return false;
    auto picture = button.Bounds().Inset(4).Clip(Frame);
    menu.tabs[0].sections[0].entries.push_back(
        {name, game::Written(game::Price(kind))+" each", game::Snapshot(picture), name.starts_with("0 ")});
  }
  if (recruits.empty()) return false;
  menu.footer = "You have "+game::Written(game::CurrentKingdom().owned);
  menu.focus = std::min(std::exchange(lastRecruit, 0), int(recruits.size())-1);

  auto all = Named(front, "Buy All");
  auto done = WithKey(front, key::Enter);
  menu.hints = {{Button::A,"Recruit"}, {Button::Y,"Everyone"}, {Button::X,"Explain"}, {Button::B,"Done"}};
  menu.action = [=](Button b, int, int entry) {
    if (b == Button::Start) { Panels::Close(); return Press(front, done); }
    if (b == Button::Y && all) return Press(front, all);
    if (b == Button::X) return ShowStats(front, recruits[entry].name, CellOf(recruits[entry].button));
    if (b != Button::A) return;
    lastRecruit = entry;
    Press(front, recruits[entry].button);
  };
  menu.cancelled = [=] { Press(front, done); };
  menu.over = [front] { return game::Here().front != front; };
  Panels::ShowMenu(std::move(menu));
  return true;
}

// --- Everything the town can build ---

// By what the game says about it, with what can be built now on top. The
// game only shows that by the colour of a bar.
static int Rank(const std::string& state) {
  if (state == "Able to be Built") return 0;
  return state == "Built to Final Stage" ? 2 : 1;
}

struct Site {
  Window button;
  std::string name, state;
};

static std::vector<Site> FindSites(Window front) {
  std::vector<Site> sites;
  for (auto button : ButtonsIn(front)) {
    auto name = LabelOf(button, button.Bounds());
    if (!name.empty()) sites.push_back({button, name, OneLine(button.Help())});
  }
  std::stable_sort(sites.begin(), sites.end(), [](auto& a, auto& b) {
    return std::pair(Rank(a.state),a.state) < std::pair(Rank(b.state),b.state);
  });
  return sites;
}

// The list closes while the game shows one building, and then opens
// again on that one. Once it's built, or in another town, it opens on
// the first that can be.
static struct { game::Address town = 0; Site site; } looked;

static game::Address TownOf(Window list) { return list.At(0xCC); }

static int FirstSite(Window front, const std::vector<Site>& sites) {
  auto last = std::exchange(looked, {});
  for (size_t i = 0; i < sites.size() && last.town == TownOf(front); ++i)
    if (sites[i].name == last.site.name && sites[i].state == last.site.state) return int(i);
  return 0;
}

// What it's for, and what it still takes.
static std::string About(const Site& site, const game::Building& building, const game::Resources& owned) {
  auto about = OneLine(building.about);
  auto lacking = game::Lacking(building.price, owned);
  if (site.state != "Can't Build Now" || lacking == game::Resources{}) return about;
  return "Missing "+game::Written(lacking)+". "+about;
}

static bool ShowBuildings(Window front) {
  auto sites = FindSites(front);
  auto exit = WithKey(front.Children().empty() ? front : front.Children()[0], key::Enter);
  if (sites.empty() || !exit) return false;

  Menu menu;
  menu.title = game::BuiltToday(front) ? "Build: done here for today" : "Build";
  menu.tabs = {{""}};
  auto& sections = menu.tabs[0].sections;
  auto owned = game::CurrentKingdom().owned;
  for (auto& site : sites) {
    if (sections.empty() || sections.back().label != site.state) sections.push_back({site.state});
    auto building = game::BuildingOn(front, site.button);
    bool built = Rank(site.state) == 2;
    auto middle = site.button.Bounds().Center();
    Rect picture{middle.x-31,middle.y-45,62,62};
    sections.back().entries.push_back(
        {site.name, built ? "" : game::Written(building.price), game::Snapshot(picture.Clip(Frame)), false, About(site, building, owned)});
  }
  menu.footer = "You have "+game::Written(owned);
  menu.focus = FirstSite(front, sites);
  menu.hints = {{Button::A,"Look closer"}, {Button::B,"Back"}};
  menu.action = [=](Button b, int, int entry) {
    if (b == Button::Start) { Panels::Close(); return Press(front, exit); }
    if (b != Button::A && b != Button::X) return;
    looked = {TownOf(front), sites[entry]};
    Press(front, sites[entry].button);
  };
  menu.cancelled = [=] { Press(front, exit); };
  menu.over = [front] { return game::Here().front != front; };
  Panels::ShowMenu(std::move(menu));
  return true;
}

bool ShowTownPanel(Window front) {
  switch (front.Table()) {
    case vt::Castle: return ShowCastle(front);
    case vt::Build: return ShowBuildings(front);
    default: return false;
  }
}
}
