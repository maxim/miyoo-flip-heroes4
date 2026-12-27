// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#include "Targets.h"
#include "game/Slider.h"
#include <climits>
#include <cstdlib>

namespace flip {
using game::Window;
namespace vt = game::vt;

// The game's windows say what they are by which virtual functions they
// replace.
namespace slot { constexpr unsigned Press = 9, Release = 10, RightRelease = 20; }

static bool Pressable(Window w) { return w.Overrides(slot::Press) || w.Overrides(slot::Release); }

// Dialogs also take presses, to be dragged around by their background.
static bool HoldsTargets(Window w) {
  for (auto child : w.Children())
    if (Pressable(child) || HoldsTargets(child)) return true;
  return false;
}

static bool Classify(Window w, Target::Kind& kind) {
  using enum Target::Kind;
  switch (w.Table()) {
    case vt::DropTarget: case vt::Portrait: case vt::DragArtifact: kind = Slot; return true;
    case vt::Edit: kind = Edit; return true;
    case vt::Scrollbar: kind = Bar; return true;
    case vt::SkillIcon: case vt::SpellIcon: kind = Picture; return true;
  }
  if (w.IsButton()) { kind = Press; return true; }
  if (Pressable(w) && !HoldsTargets(w)) { kind = Press; return true; }
  if (w.Overrides(slot::RightRelease) && !HoldsTargets(w)) { kind = Picture; return true; }
  return false;
}

std::string OneLine(std::string text) {
  std::string line;
  for (char c : text) {
    bool space = c == '\n' || c == ' ' || c == '\t';
    if (!space) line += c;
    else if (!line.empty() && line.back() != ' ') line += ' ';
  }
  while (!line.empty() && line.back() == ' ') line.pop_back();
  return line;
}

// The tooltip may belong to the picture inside, as it does for creatures.
static std::string Inside(Window w, std::string (*read)(Window)) {
  auto text = read(w);
  if (!text.empty()) return text;
  for (auto child : w.Children()) {
    text = Inside(child, read);
    if (!text.empty()) return text;
  }
  return {};
}

std::string HelpIn(Window w) { return OneLine(Inside(w, [](Window x) { return x.Help(); })); }

std::string LongTexts(Window root) {
  constexpr size_t few = 40;
  std::string all;
  for (auto child : root.Children()) {
    auto text = child.Text();
    if (text.size() < few) text.clear();
    for (auto more : {text, LongTexts(child)}) {
      if (more.empty()) continue;
      if (!all.empty()) all += "\n\n";
      all += more;
    }
  }
  return all;
}

bool SameWord(std::string_view a, std::string_view b) {
  return std::equal(a.begin(), a.end(), b.begin(), b.end(),
                    [](char x, char y) { return std::tolower(x) == std::tolower(y); });
}

static bool Overlap(Rect a, Rect b) {
  return a.x < b.Right() && b.x < a.Right() && a.y < b.Bottom() && b.y < a.Bottom();
}

std::string LabelOf(Window root, Rect box) {
  for (auto child : root.Children()) {
    auto r = child.Bounds();
    if (r.w && !Overlap(r, box)) continue;
    auto text = OneLine(child.Text());
    if (!text.empty() && box.Contains(r.Center())) return text;
    text = LabelOf(child, box);
    if (!text.empty()) return text;
  }
  return {};
}

// A price tag, or how many there are.
static bool OnlyNumber(const std::string& text) {
  return text.find_first_not_of("0123456789,") == std::string::npos;
}

std::vector<Window> ButtonsIn(Window parent) {
  std::vector<Window> found;
  for (auto w : parent.Children()) {
    if (w.IsButton()) { found.push_back(w); continue; }
    auto inside = ButtonsIn(w);
    found.insert(found.end(), inside.begin(), inside.end());
  }
  return found;
}

// The buttons beside the armies at a mine have no tooltips.
static std::string GuardButton(Window root, Window w) {
  if (root.Table() != vt::Garrison) return {};
  if (w.Table() == vt::Toggle) return "Split";
  int army = 0; // the lower row; the guard's is above it
  for (auto row : root.Children())
    if (row.Table() == vt::CreatureArray) army = std::max(army, row.Bounds().y);
  return w.Bounds().Center().y < army ? "Take the guard along" : "Leave everyone here";
}

// What's written on it says more than its tooltip: every row of a list
// has the same one.
static std::string NameOf(Window root, Window w, Rect box) {
  // A hero's tooltip goes on about hit points and spell points.
  if (w.Table() == vt::DropTarget) {
    auto text = Inside(w, [](Window x) { return x.Help(); });
    return OneLine(text.substr(0, text.find('\n')));
  }
  // The town's own name is written over one of its buildings.
  if (root.Table() == vt::Town && w.IsButton()) return HelpIn(w);
  auto name = OneLine(Inside(w, [](Window x) { return x.Text(); }));
  if (name.empty()) name = LabelOf(root, box);
  if (name.empty() || OnlyNumber(name)) {
    auto help = HelpIn(w);
    if (!help.empty()) return help;
  }
  if (name.empty() && w.Table() == vt::Toggle) name = LabelOf(root, {box.Right(),box.y,100,box.h});
  if (name.empty()) name = LabelOf(root, {box.x,box.y-26,box.w,24}); // a title above it
  if (name.empty()) name = LabelOf(root, {box.x,box.Bottom(),box.w,30}); // or under it
  if (name.empty() && w.HasKey(game::key::Escape)) return "Close";
  if (name.empty() && w.HasKey(game::key::Enter)) return "OK";
  if (name.empty()) return GuardButton(root, w);
  return name;
}

// The layer draws an 800x600 game on the whole screen. Any other choice
// in the options only breaks that.
static bool Harmful(const std::string& name) {
  return name == "800x600" || name == "1024x768" || name == "1280x1024" || name == "Full Screen";
}

// Buildings aren't rectangles, and something may cover the middle. Try
// the centre first, then points around it.
static bool FindSpot(game::Guest& guest, Window w, Rect box, Point& spot) {
  constexpr int steps = 5;
  constexpr int order[steps]{2,1,3,0,4};
  for (int row : order) {
    for (int column : order) {
      Point p{box.x+(2*column+1)*box.w/(2*steps), box.y+(2*row+1)*box.h/(2*steps)};
      if (!game::Reaches(guest, p, w)) continue;
      spot = p;
      return true;
    }
  }
  return false;
}

static void Search(game::Guest& guest, Window root, Window parent, std::vector<Target>& found) {
  constexpr size_t most = 200; // a runaway tree mustn't stall the game
  for (auto w : parent.Children()) {
    if (found.size() >= most) return;
    if (w.Table() == vt::Scrollbar) {
      auto slider = game::Slider::Of(w);
      if (!slider || slider.vertical) continue; // lists scroll by themselves
    }
    if (w.Table() == vt::ShopButton) continue; // part of the thing it's under
    Target target;
    if (!Classify(w, target.kind)) { Search(guest, root, w, found); continue; }

    target.window = w;
    target.box = w.Bounds().Clip(Frame);
    if (target.box.w < 4 || target.box.h < 4 || !w.Enabled()) continue;
    if (!FindSpot(guest, w, target.box, target.spot)) continue;
    target.name = NameOf(root, w, target.box);
    if (Harmful(target.name)) continue;
    found.push_back(std::move(target));
  }
}

std::vector<Target> FindTargets(game::Guest& guest, Window root) {
  std::vector<Target> found;
  if (root) Search(guest, root, root, found);
  return found;
}

std::vector<Window> FindScrollbars(Window root) {
  std::vector<Window> found;
  for (auto w : root.Children()) {
    auto bar = game::Slider::Of(w);
    if (bar && bar.vertical) found.push_back(w);
    auto inside = FindScrollbars(w);
    found.insert(found.end(), inside.begin(), inside.end());
  }
  return found;
}

// Lower is better. Favours the same row or column even when the sizes
// differ, and never goes sideways to something mostly above or below.
static int Score(Rect from, Rect to, Button direction, bool wrap) {
  bool sideways = direction == Button::Left || direction == Button::Right;
  int sign = direction == Button::Left || direction == Button::Up ? -1 : 1;
  Point delta = to.Center()-from.Center();
  int ahead = sign*(sideways ? delta.x : delta.y);
  int across = std::abs(sideways ? delta.y : delta.x);
  int overlap = sideways ? from.h+to.h : from.w+to.w;
  int gap = std::max(0, across-overlap/2);

  if (wrap ? ahead >= 0 : ahead <= 0) return INT_MAX;
  if (gap && (wrap || across > (sideways ? ahead : 2*ahead))) return INT_MAX;
  return ahead+across+(gap ? 80+gap*3 : 0);
}

int Neighbour(const std::vector<Target>& targets, Rect from, Button direction, bool wrap, Allowed allowed) {
  int best = -1, score = INT_MAX;
  for (int i = 0; i < int(targets.size()); ++i) {
    if (targets[i].box == from || (allowed && !allowed(targets[i]))) continue;
    int rank = Score(from, targets[i].box, direction, wrap);
    if (rank < score) { score = rank; best = i; }
  }
  return best;
}

int Nearest(const std::vector<Target>& targets, Point p, Allowed allowed) {
  int best = -1, score = INT_MAX;
  for (int i = 0; i < int(targets.size()); ++i) {
    if (allowed && !allowed(targets[i])) continue;
    auto box = targets[i].box;
    Point off = box.Clamp(p)-p, middle = box.Center()-p;
    int rank = 100*(std::abs(off.x)+std::abs(off.y))+std::abs(middle.x)+std::abs(middle.y);
    if (rank < score) { score = rank; best = i; }
  }
  return best;
}
}
