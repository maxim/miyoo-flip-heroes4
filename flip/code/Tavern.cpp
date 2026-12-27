// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#include "Tavern.h"
#include "Panel.h"
#include "Pieces.h"
#include "Targets.h"
#include "game/Kingdom.h"
#include "game/Picture.h"
#include "game/Slider.h"
#include <SDL3/SDL_timer.h>
#include <cstdlib>

namespace flip {
using namespace Paint;
using enum Button;
using game::Window;
namespace vt = game::vt;

// Whoever the game's window shows now.
struct Candidate {
  std::string name, trade, price, story, skills;
  bool woman = false, free = false; // free to be hired
  int face = 0, faces = 1;
  bool operator==(const Candidate&) const = default;
};

struct TavernParts {
  struct Class { std::string name; Window button; };
  std::vector<Class> classes;
  std::vector<Window> genders; // man, woman
  Window name, hire, leave, faces;
};

static TavernParts FindParts(Window front) {
  constexpr uint32_t buy = 'B';
  TavernParts parts;
  for (auto w : front.Children()) {
    if (w.Table() == vt::Edit) parts.name = w;
    else if (w.Table() == vt::Scrollbar) parts.faces = w;
    else if (w.Table() == vt::Toggle) parts.genders.push_back(w);
    else if (w.HasKey(buy)) parts.hire = w;
    else if (w.HasKey(game::key::Escape)) parts.leave = w;
    else if (w.IsButton() && !w.Help().empty()) parts.classes.push_back({OneLine(w.Help()),w});
  }
  return parts;
}

static Candidate ReadCandidate(Window front, const TavernParts& parts) {
  Candidate who;
  auto name = parts.name.Bounds();
  for (auto w : front.Children()) {
    if (w.Table() == vt::SkillIcon) who.skills += (who.skills.empty() ? "" : ", ")+HelpIn(w);
    if (w.Table() != vt::Text) continue;
    auto text = OneLine(w.Text());
    auto box = w.Bounds();
    bool underName = box.y > name.y && box.y < name.Bottom()+12 && box.x < name.Right() && box.Right() > name.x;
    if (underName) who.trade = text; // "Sorcerer Chaos"
    else if (box.y > name.Bottom() && box.w < 100) who.price = text;
    else if (text.size() > who.story.size()) who.story = text;
  }
  who.name = parts.name.Text();
  who.woman = parts.genders.size() == 2 && parts.genders[1].Down();
  who.free = parts.hire.Enabled();
  auto faces = game::Slider::Of(parts.faces);
  who.face = faces.value-faces.least;
  who.faces = faces.most-faces.least+1;
  return who;
}

class Tavern final : public Panel {
 public:
  explicit Tavern(Window window) : front(window), parts(FindParts(window)), who(ReadCandidate(window, parts)) {
    for (auto& [name,button] : parts.classes) icons.push_back(game::Snapshot(button.Bounds().Clip(Frame)));
    focus = std::max(Shown(), 0);
    portrait = game::Snapshot(face);
    owned = game::CurrentKingdom().owned[0];
    Compose();
  }

  bool Over() const override { return game::Here().front != front; }

  void Press(Button b) override {
    switch (b) {
      case Up: case Down: return Choose(b == Up ? -1 : 1);
      case Left: case Right: return Turn(b == Left ? -1 : 1);
      case L1: case R1: return Page(b == L1 ? -1 : 1);
      case X: return PressIn(front, Other());
      case Y: return Rename();
      case A: if (Settled() && who.free) PressIn(front, parts.hire); return;
      case B: case Start: return PressIn(front, parts.leave);
      default: return;
    }
  }

  // The game shows a hero only once a class is clicked, so that waits
  // until the highlight stops. Then its picture needs a moment to paint.
  void Tick(const Pad&, float) override {
    constexpr uint64_t rest = 150, paint = 80;
    auto now = SDL_GetTicks();
    if (clickAt && now >= clickAt) {
      clickAt = 0;
      PressIn(front, parts.classes[focus].button);
    }
    if (now >= lookAt) {
      lookAt = now+rest;
      auto next = ReadCandidate(front, parts);
      if (next != who) {
        who = std::move(next);
        paintedAt = now+paint;
        Compose();
      }
    }
    if (paintedAt && now >= paintedAt) {
      paintedAt = 0;
      portrait = game::Snapshot(face);
      canvas.Drop();
    }
  }

  void Draw() override {
    DimScreen();
    canvas.Paint({12,8,width,height}, [this] { DrawTavern(); });
    canvas.Show();
  }

  Guide Help() const override {
    Guide guide{{{Up},"","Another class"}, {{Left,Right},"","Another face"}, {{X},"","Man or woman"},
                {{Y},"","Change the name"}};
    if (Long()) guide.push_back({{L1,R1},"","Page the story"});
    guide.push_back({{A},"","Hire"});
    guide.push_back({{B},"","Back"});
    return guide;
  }

 private:
  static constexpr int width = 616, height = 464, top = 54, side = 24;
  static constexpr int right = 236, room = width-side-right, pitch = 26;
  static constexpr Rect face{592,97,82,82}; // in the game's window

  // --- What it shows ---

  // The class the game's window is on. "Sorcerer Chaos" starts with it.
  int Shown() const {
    for (size_t i = 0; i < parts.classes.size(); ++i)
      if (who.trade.starts_with(parts.classes[i].name)) return int(i);
    return -1;
  }
  // "Sorcerer · Chaos"
  std::string Trade() const {
    if (Shown() < 0) return who.trade;
    auto& name = parts.classes[Shown()].name;
    return name+"  ·  "+OneLine(who.trade.substr(name.size()));
  }
  bool Settled() const { return !clickAt && Shown() == focus; }

  void Compose() {
    lines = Wrap(Type::Read, who.skills, room);
    if (!lines.empty()) lines.emplace_back();
    skillLines = lines.size();
    for (auto& line : Wrap(Type::Read, who.story, room)) lines.push_back(line);
    first = 0;
    canvas.Drop();
  }

  int PerPage() const { return (height-46-(top+118))/pitch; }
  bool Long() const { return int(lines.size()) > PerPage(); }

  // --- Buttons ---

  void Choose(int direction) {
    constexpr uint64_t rest = 150;
    int n = int(parts.classes.size());
    if (!n) return;
    focus = (focus+n+direction)%n;
    clickAt = SDL_GetTicks()+rest;
    canvas.Drop();
  }

  void Turn(int direction) {
    if (who.faces < 2) return;
    int next = (who.face+direction+who.faces)%who.faces;
    game::Order([front = front,bar = parts.faces,next](game::Guest& guest) {
      auto slider = game::Slider::Of(bar);
      if (game::Inspect().front == front) slider.Set(guest, slider.least+next);
    });
  }

  void Page(int direction) {
    first = std::clamp(first+direction*(PerPage()-1), 0, std::max(0,int(lines.size())-PerPage()));
    canvas.Drop();
  }

  Window Other() const { return parts.genders.size() == 2 ? parts.genders[who.woman ? 0 : 1] : Window{}; }

  void Rename() {
    constexpr size_t longest = 24;
    Panels::Keyboard(who.name, [front = front,field = parts.name](std::string text) {
      game::Order([=](game::Guest& guest) {
        if (game::Inspect().front == front && !text.empty()) field.Type(guest, text);
      });
    }, longest);
  }

  // --- Drawing ---

  void DrawTavern() {
    Slab({0,0,width,height});
    Text(Type::Title, {side,14}, "Tavern", Colors::Gold);
    auto purse = "You have "+game::Thousands(owned)+" gold";
    Text(Type::Label, {width-side-Width(Type::Label,purse),18}, purse, Colors::Muted);
    Rule({side,46}, width-2*side);

    DrawClasses();
    DrawHero();

    HintsList hints;
    if (who.free) hints.emplace_back(A, "Hire");
    if (who.faces > 1) hints.emplace_back(Left, "Face");
    hints.emplace_back(X, who.woman ? "Man" : "Woman");
    hints.emplace_back(Y, "Name");
    if (Long()) hints.emplace_back(R1, "More");
    hints.emplace_back(B, "Back");
    Hints({side,height-38}, hints, width-side);
  }

  void DrawClasses() {
    int n = int(parts.classes.size()), space = height-46-top;
    int row = std::min(40, space/std::max(n,1));
    for (int i = 0; i < n; ++i) {
      Rect r{side,top+i*row,right-side-18,row-2};
      bool on = i == focus;
      if (on) Plate(r, 6, Colors::Gold);
      Picture({r.x+5,r.y+2,r.h-4,r.h-4}, icons[i]);
      Text(Type::Read, {r.x+r.h+8,r.Center().y-13}, Fit(Type::Read,parts.classes[i].name,r.w-r.h-12),
           on ? Colors::Ink : Colors::Text);
    }
  }

  void DrawHero() {
    constexpr int size = 100, beside = right+size+16;
    Picture({right,top+4,size,size}, portrait);
    int space = width-side-beside;
    Text(Type::Title, {beside,top+6}, Fit(Type::Title,who.name,space), Colors::Gold);
    Text(Type::Read, {beside,top+38}, Fit(Type::Read,Trade(),space));
    Text(Type::Read, {beside,top+68}, game::Thousands(std::atoi(who.price.c_str()))+" gold", who.free ? Colors::Text : Colors::Poor);

    int y = top+118;
    for (int i = 0; i < PerPage() && first+i < int(lines.size()); ++i) {
      bool skill = first+i < int(skillLines);
      Text(Type::Read, {right,y+i*pitch}, lines[first+i], skill ? Colors::Gold : Colors::Text);
    }
    Scroll({width-20,y,5,PerPage()*pitch}, first, PerPage(), int(lines.size()));
  }

  Window front;
  TavernParts parts;
  Candidate who;
  std::vector<Icon> icons;
  Icon portrait;
  std::vector<std::string> lines; // the skills, then the story
  size_t skillLines = 0;
  Canvas canvas;
  int focus = 0, first = 0, owned = 0;
  uint64_t clickAt = 0, lookAt = 0, paintedAt = 0;
};

bool ShowTavern(Window front) {
  if (front.Table() != vt::Tavern) return false;
  auto parts = FindParts(front);
  if (parts.classes.empty() || !parts.name || !parts.hire || !parts.leave) return false;
  Panels::Show(std::make_unique<Tavern>(front));
  return true;
}
}
