// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#include "Caravans.h"
#include "Menu.h"
#include "Pieces.h"
#include "Targets.h"
#include "View.h"
#include "game/Picture.h"

namespace flip {
using game::Window;
namespace vt = game::vt;

// --- On their way ---

// "26 bandits", from the pictures and the numbers under them.
static MenuSection Load(Window row, const std::string& label) {
  MenuSection load{label, {}};
  for (auto w : row.Children()) {
    if (w.Table() == vt::Portrait && !HelpIn(w).empty())
      load.entries.push_back({OneLine(HelpIn(w)), "", game::Snapshot(w.Bounds().Clip(Frame))});
    auto count = OneLine(w.Text());
    if (w.Table() != vt::Text || count.empty() || load.entries.empty()) continue;
    auto& name = load.entries.back().name;
    if (!name.starts_with(count)) name = count+" "+name;
  }
  return load;
}

// Each row says how long it takes, from where to where, and has a picture
// of everyone in it.
static bool FindRows(Window parent, std::vector<std::string>& said, Menu& menu, Window& okay) {
  for (auto w : parent.Children()) {
    if (w.Table() == vt::Scrollbar) return false;
    if (w.HasKey(game::key::Enter)) okay = w;
    else if (w.Table() == vt::Text) said.push_back(OneLine(w.Text()));
    else if (w.Table() != vt::CreatureInfo) {
      if (!FindRows(w, said, menu, okay)) return false;
    }
    else {
      if (menu.title.empty() && !said.empty()) {
        menu.title = said[0];
        said.erase(said.begin());
      }
      std::string label = said.empty() ? "" : said.back()+"  ·";
      for (size_t i = 0; i+1 < said.size(); ++i) label += " "+said[i];
      menu.tabs[0].sections.push_back(Load(w, label));
      said.clear();
    }
  }
  return true;
}

bool ShowCaravans(Window front) {
  if (front.Table() != vt::CaravansComing) return false;
  Menu menu;
  menu.tabs.emplace_back();
  std::vector<std::string> said;
  Window okay;
  if (!FindRows(front, said, menu, okay) || !okay || menu.tabs[0].sections.empty()) return false;

  menu.hints = {{Button::B,"Back"}};
  menu.cancelled = [=] { PressIn(front, okay); };
  menu.over = Gone(front);
  Panels::ShowMenu(std::move(menu));
  return true;
}

// --- Filling one ---

// Whether there is a way to the other town, how long it takes, and what
// the troops cost.
static Window RouteOf(Window caravan) {
  Window route;
  for (auto w : TextsIn(caravan)) {
    auto size = [](Window w) { return w.Bounds().w*w.Bounds().h; };
    if (!route || size(w) > size(route)) route = w;
  }
  return route;
}

void DrawRoute(Window front) {
  if (front.Table() != vt::CaravanTo) return;
  auto route = RouteOf(front);
  auto words = OneLine(route.Text());
  if (words.empty()) return;

  // Over the whole scroll that the words are on.
  constexpr int side = 18, above = 11;
  auto box = route.Bounds();
  auto from = CurrentView().ToScreen({box.x-side,box.y-above});
  auto to = CurrentView().ToScreen({box.Right()+side,box.Bottom()});
  constexpr int margin = 10;
  auto lines = Paint::Wrap(Paint::Type::Read, words, to.x-from.x-2*margin);
  int step = Paint::LineHeight(Paint::Type::Read);
  Rect plate{from.x, from.y, to.x-from.x, int(lines.size())*step+margin};

  static Paint::Canvas canvas;
  static std::string drawn;
  if (drawn != words) canvas.Drop();
  drawn = words;
  canvas.Paint(plate, [&] {
    Paint::Plate({0,0,plate.w,plate.h}, 8, {24,19,14}, Paint::Colors::Muted);
    int y = margin/2;
    for (auto& line : lines) {
      Paint::Text(Paint::Type::Read, {(plate.w-Paint::Width(Paint::Type::Read,line))/2,y}, line);
      y += step;
    }
  });
  canvas.Show();
}
}
