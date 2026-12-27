// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#include "Mission.h"
#include "Panel.h"
#include "Pieces.h"
#include "Targets.h"
#include "game/Screen.h"
#include <SDL3/SDL_timer.h>

namespace flip {
using namespace Paint;
using enum Button;
using game::Window;
namespace vt = game::vt;

struct MissionParts {
  std::string title, story;
  std::vector<std::string> pages; // the text on each tab, the goals first
  Window begin, leave, easier, harder, guards; // whether monsters may move
};

// The texts behind the other tabs are there too, but hidden.
static void FindPages(Window parent, Rect page, std::vector<std::string>& pages) {
  for (auto w : parent.Children(true)) {
    if (w.Table() != vt::Text) FindPages(w, page, pages);
    else if (w.Bounds() == page) pages.push_back(w.Text());
  }
}

// The window opens on the tab with the goals.
static Rect GoalsIn(Window front) {
  Rect goals;
  for (auto w : TextsIn(front))
    if (w.Bounds().h > goals.h) goals = w.Bounds();
  return goals;
}

static MissionParts FindParts(Window front) {
  MissionParts parts;
  for (auto w : front.Children()) {
    auto box = w.Bounds();
    if (w.Table() == vt::ScrollingText) parts.story = w.Text();
    else if (w.Table() == vt::Text && parts.title.empty()) parts.title = OneLine(w.Text());
    else if (w.HasKey(game::key::Enter)) parts.begin = w;
    else if (w.HasKey(game::key::Escape)) parts.leave = w;
    else if (w.Table() == vt::Toggle && box.h > box.w) parts.guards = w; // a picture and its name
    else if (w.IsButton() && box.w < box.h) (parts.easier ? parts.harder : parts.easier) = w;
  }
  if (parts.harder && parts.harder.Bounds().x < parts.easier.Bounds().x) std::swap(parts.easier, parts.harder);

  auto goals = GoalsIn(front);
  for (auto w : TextsIn(front))
    if (w.Bounds() == goals) parts.pages.push_back(w.Text());
  std::vector<std::string> pages;
  FindPages(front, goals, pages);
  for (auto& page : pages)
    if (!parts.pages.empty() && page != parts.pages[0]) parts.pages.push_back(page);
  return parts;
}

class Mission final : public Panel {
 public:
  Mission(Window window, MissionParts found) : front(window), parts(std::move(found)) {
    Look();
    // Winning and losing are the first two lines.
    auto& all = parts.pages[0];
    auto end = all.find('\n', std::min(all.find('\n'),all.size()-1)+1);
    goals = Wrap(Type::Read, Tidy(all.substr(0,end)), Sheet.w-2*side);
  }

  bool Over() const override { return game::Here().front != front; }

  void Press(Button b) override {
    switch (b) {
      case Left: return Change(parts.easier);
      case Right: return Change(parts.harder);
      case Y: return Change(parts.guards);
      case X: return Read();
      case A: return PressIn(front, parts.begin);
      case B: return PressIn(front, parts.leave);
      default: return;
    }
  }

  void Tick(const Pad&, float) override {
    constexpr uint64_t rest = 100;
    auto now = SDL_GetTicks();
    if (now < lookAt) return;
    lookAt = now+rest;
    Look();
  }

  void Draw() override {
    canvas.Paint(Sheet, [this] { DrawSheet(); });
    canvas.Show();
  }

  Guide Help() const override {
    Guide guide;
    if (parts.easier) guide.push_back({{Left,Right},"","Easier or harder"});
    if (parts.guards) guide.push_back({{Y},"","Whether monsters may move"});
    guide.push_back({{X},"","Mission goal and story"});
    guide.push_back({{A},"","Begin"});
    guide.push_back({{B},"","Back"});
    return guide;
  }

 private:
  static constexpr Rect Sheet{0,300,640,180}; // just under the picture
  static constexpr int side = 20, pitch = 25, most = 4;

  static std::string Tidy(std::string text) {
    for (size_t at; (at = text.find("  ")) != text.npos;) text.erase(at,1);
    return text;
  }

  // The words under a picture.
  std::string Under(int middle) const {
    std::string words;
    int top = Frame.h;
    for (auto w : TextsIn(front)) {
      auto box = w.Bounds();
      constexpr int pictures = 440;
      if (box.y < pictures || box.y > top || middle < box.x || middle > box.Right()) continue;
      top = box.y;
      words = OneLine(w.Text());
    }
    return words;
  }

  void Look() {
    auto center = [](Window w) { return w.Bounds().Center().x; };
    auto next = parts.easier && parts.harder ? Under((center(parts.easier)+center(parts.harder))/2) : "";
    auto theirs = parts.guards ? Under(center(parts.guards)) : "";
    if (next == difficulty && theirs == monsters) return;
    difficulty = std::move(next);
    monsters = std::move(theirs);
    canvas.Drop();
  }

  void Change(Window button) {
    if (button && button.Enabled()) PressIn(front, button);
  }

  void Read() {
    std::string text;
    for (auto& page : parts.pages) text += Tidy(page)+"\n\n";
    // The scroll starts with empty lines, to roll in from below.
    auto start = std::min(parts.story.find_first_not_of(" \n"), parts.story.size());
    Panels::TextPage(parts.title, text+parts.story.substr(start));
  }

  void DrawSheet() {
    Slab({0,0,Sheet.w,Sheet.h});
    int x = side;
    if (!difficulty.empty()) {
      x += Key({x,11}, Left)+6;
      x += Text(Type::Read, {x,9}, difficulty, Colors::Gold)+6;
      x += Key({x,11}, Right);
    }
    int width = Width(Type::Read,monsters);
    if (!monsters.empty()) Text(Type::Read, {Sheet.w-side-width,9}, monsters, Colors::Gold);

    for (int i = 0; i < most && i < int(goals.size()); ++i) {
      bool cut = i == most-1 && int(goals.size()) > most;
      Text(Type::Read, {side,38+i*pitch}, Fit(Type::Read, goals[i]+(cut ? " ..." : ""), Sheet.w-2*side));
    }

    HintsList hints{{A,"Begin"}, {X,"Mission goal"}};
    if (parts.guards) hints.emplace_back(Y, "Guards");
    hints.emplace_back(B, "Back");
    Hints({side,Sheet.h-33}, hints, Sheet.w-side);
  }

  Window front;
  MissionParts parts;
  std::string difficulty, monsters;
  std::vector<std::string> goals;
  Canvas canvas;
  uint64_t lookAt = 0;
};

bool ShowMission(Window front) {
  if (front.Table() != vt::Campaign && front.Table() != vt::Scenario) return false;
  auto parts = FindParts(front);
  if (!parts.begin || !parts.leave || parts.pages.empty()) return false;
  Panels::Show(std::make_unique<Mission>(front, std::move(parts)));
  return true;
}
}
