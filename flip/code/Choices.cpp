// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#include "Choices.h"
#include "Card.h"
#include "Input.h"
#include "Menu.h"
#include "Panel.h"
#include "Pieces.h"
#include "Targets.h"
#include "game/Kingdom.h"
#include "game/Picture.h"
#include "game/Screen.h"
#include "runtime/runtime.h"
#include <SDL3/SDL_timer.h>
#include <algorithm>
#include <memory>
#include <utility>

namespace flip {
using game::Window;
namespace vt = game::vt;

struct Offer {
  std::vector<Window> pictures;
  std::vector<std::string> texts; // from the top down, as the game made them
  Window okay;
  explicit operator bool() const { return okay && !pictures.empty(); }
};

static void Read(Window parent, Offer& offer) {
  for (auto w : parent.Children()) {
    if (w.Table() == vt::Toggle) offer.pictures.push_back(w);
    else if (w.HasKey(game::key::Enter)) offer.okay = w;
    else if (w.Table() == vt::Text) offer.texts.push_back(OneLine(w.Text()));
    else Read(w, offer);
  }
}

static void Take(Window front, Window picture, Window okay) {
  game::Order([=](game::Guest& guest) {
    if (game::Inspect().front == front && picture.Press(guest)) okay.Press(guest);
  });
}

// --- A treasure chest ---

static bool ShowChest(Window front) {
  Offer offer;
  Read(front, offer);
  auto pictures = offer.pictures;
  if (!offer || offer.texts.size() != 2+pictures.size()) return false;

  // The title, the story, and then what each picture means.
  Card card{offer.texts[0], offer.texts[1]};
  for (size_t i = 0; i < pictures.size(); ++i) {
    card.pictures.push_back({game::Snapshot(pictures[i].Bounds().Clip(Frame)), offer.texts[2+i]});
    card.choices.push_back(OneLine(pictures[i].Help()));
    if (pictures[i].Down()) card.focus = int(i);
  }
  card.cancel = false;
  card.matched = true;
  Panels::ShowCard(std::move(card), [=](int i) { Take(front, pictures[i], offer.okay); }, Gone(front));
  return true;
}

// --- A new level ---

static void FindSkills(Window parent, std::vector<Window>& skills) {
  for (auto w : parent.Children()) {
    if (w.Table() == vt::SkillIcon) skills.push_back(w);
    else if (w.Table() != vt::Toggle) FindSkills(w, skills);
  }
}

static MenuEntry EntryFor(Window skill, bool known) {
  auto box = skill.Bounds();
  return {HelpIn(skill), "", game::Snapshot(box.Inset(known ? 0 : box.w/8).Clip(Frame)), known};
}

// "Nefafareen will become a level 7 Fireguard." is long for a title.
static std::string Shorter(const std::string& name, const std::string& sentence) {
  constexpr std::string_view before = " will become a ";
  if (!sentence.starts_with(name+std::string(before))) return sentence;
  auto rest = sentence.substr(name.size()+before.size());
  if (rest.ends_with('.')) rest.pop_back();
  return name+": "+rest;
}

// The game marks one skill, and everything else in the window says what
// would come of it: the class, the numbers and the other skills.
struct Level {
  enum Texts { Name, Title, Sentence, Damage, HitPoints, Few };
  Offer offer;
  int marked = 0;
  std::vector<Window> known; // without the marked one, which it already counts
  explicit operator bool() const { return offer && offer.texts.size() >= Few; }
};

static int Marked(const std::vector<Window>& skills) {
  for (size_t i = 0; i < skills.size(); ++i)
    if (skills[i].Down()) return int(i);
  return 0;
}

static Level ReadLevel(Window front) {
  Level level;
  Read(front, level.offer);
  if (!level) return level;
  auto& skills = level.offer.pictures;
  level.marked = Marked(skills);
  FindSkills(front, level.known);
  auto name = HelpIn(skills[level.marked]);
  std::erase_if(level.known, [&](Window skill) { return HelpIn(skill) == name; });
  return level;
}

static void Describe(const Level& level, Menu& menu) {
  auto& texts = level.offer.texts;
  menu.title = Shorter(texts[Level::Name], texts[Level::Sentence]);
  menu.footer = "Damage "+texts[Level::Damage]+", hit points "+texts[Level::HitPoints];
  menu.tabs = {{"",{{"Learn"},{"Also knows"}}}};
  auto& sections = menu.tabs[0].sections;
  for (auto skill : level.offer.pictures) sections[0].entries.push_back(EntryFor(skill, false));
  for (auto skill : level.known) sections[1].entries.push_back(EntryFor(skill, true));
  if (level.known.empty()) sections.pop_back();
}

static bool ShowSkills(Window front) {
  auto level = ReadLevel(front);
  if (!level) return false;

  Menu menu;
  Describe(level, menu);
  menu.focus = level.marked;
  menu.mustChoose = true;
  menu.hints = {{Button::A,"Learn"}, {Button::X,"Explain"}};

  auto shown = std::make_shared<Level>(level); // what the panel is about now
  menu.pointed = [=](int i) {
    if (i >= int(shown->offer.pictures.size())) return;
    game::Order([front,skill = shown->offer.pictures[i]](game::Guest& guest) {
      if (game::Inspect().front == front && !skill.Down()) skill.Press(guest);
    });
  };
  // The pictures are copied off the screen, so give the game time to draw.
  menu.refresh = [=,since = uint64_t(0)](Menu& menu) mutable {
    constexpr uint64_t drawn = 80;
    auto now = SDL_GetTicks();
    if (Marked(shown->offer.pictures) == shown->marked) { since = now; return false; }
    if (now < since+drawn) return false;
    if (auto next = ReadLevel(front)) Describe(*shown = next, menu);
    return true;
  };
  menu.action = [=](Button b, int, int i) {
    auto& skills = shown->offer.pictures;
    int count = int(skills.size());
    // Only what has been shown can be learned.
    if (b == Button::A && i == shown->marked) Take(front, skills[i], shown->offer.okay);
    if (b == Button::X) game::Order([front,skill = i < count ? skills[i] : shown->known[i-count]](game::Guest&) {
      if (game::Inspect().front == front) Input::Click(skill.Bounds().Center(), true);
    });
  };
  menu.over = Gone(front);
  Panels::ShowMenu(std::move(menu));
  return true;
}

// --- Where a portal leads ---

// A point on the game's small picture of the whole map, in words.
static std::string PlaceOnMap(Point marker, bool underground) {
  constexpr int width = 58, height = 63, markerSize = 5;
  int x = 3*(marker.x+markerSize/2)/width, y = 3*(marker.y+markerSize/2)/height;
  std::string where = y < 1 ? "north" : y > 1 ? "south" : "";
  std::string side = x < 1 ? "west" : x > 1 ? "east" : "";
  if (!where.empty() && !side.empty()) where += "-";
  where += side;
  if (where.empty()) where = "middle";
  return "In the "+where+(underground ? ", underground" : "");
}

// It draws three destinations at a time and scrolls the rest, but knows
// all of them. Where it goes is the first one showing plus the place of
// the marked one (6FA300).
struct Portal {
  static constexpr int showing = 3;
  Window front;
  std::vector<MenuEntry> exits;

  static Portal Of(Window front) {
    constexpr unsigned nameSize = 16, most = 64;
    Portal portal{front,{}};
    auto names = front.At(0xEC), end = front.At(0xF0), levels = front.At(0xD8), markers = front.At(0x15C);
    if (!names || end < names) return portal;
    for (unsigned i = 0; i < std::min(most,(end-names)/nameSize); ++i) {
      auto where = PlaceOnMap(game::Read<Point>(markers+sizeof(Point)*i), game::Read(levels+4*i) == 1);
      portal.exits.push_back({OneLine(game::String(names+nameSize*i)),where});
    }
    return portal;
  }

  void Go(game::Guest& guest, int choice) const {
    constexpr game::Address ScrollTo = 0x6FA2E0, MarkPlace = 0x6FA310; // what its scrollbar and buttons call
    int scroll = std::clamp(choice, 0, std::max(0, int(exits.size())-showing));
    if (front.At<int>(0x144) != scroll) guest.Method(front.id, ScrollTo, {0, uint64_t(scroll)});
    guest.Method(front.id, MarkPlace, {0, uint64_t(choice-scroll)});
    Press(guest, game::key::Enter);
  }

  void Press(game::Guest& guest, uint32_t key) const {
    for (auto button : ButtonsIn(front))
      if (button.HasKey(key)) { button.Press(guest); return; }
  }
};

static bool ShowPortal(Window front) {
  auto portal = Portal::Of(front);
  if (portal.exits.empty()) return false;

  Menu menu;
  menu.title = "Where to?";
  menu.tabs = {{"",{{"",portal.exits}}}};
  menu.hints = {{Button::A,"Travel"}, {Button::B,"Back"}};
  menu.action = [=](Button b, int, int choice) {
    if (b != Button::A) return;
    Panels::Close();
    game::Order([=](game::Guest& guest) { if (game::Inspect().front == front) portal.Go(guest, choice); });
  };
  menu.cancelled = [=] {
    game::Order([=](game::Guest& guest) {
      if (game::Inspect().front == front) portal.Press(guest, game::key::Escape);
    });
  };
  menu.over = Gone(front);
  Panels::ShowMenu(std::move(menu));
  return true;
}

// --- An enemy who runs ---

static game::Address met; // the army that is being walked into

static std::string TextBeside(Window front, Window button) {
  auto box = button.Bounds();
  for (auto text : TextsIn(front)) {
    auto r = text.Bounds();
    int middle = r.Center().y;
    if (r.x >= box.Right() && middle > box.y && middle < box.Bottom()) return OneLine(text.Text());
  }
  return {};
}

static bool ShowFleeing(game::Guest& guest, Window front) {
  constexpr int fight = 1; // from the top: let them run, fight, quick combat
  auto buttons = ButtonsIn(front);
  auto texts = TextsIn(front);
  if (buttons.size() != 3 || texts.empty()) return false;
  std::sort(buttons.begin(), buttons.end(), [](Window a, Window b) { return a.Bounds().y < b.Bounds().y; });

  Card card{met ? game::ArmyName(guest, met) : "", OneLine(texts[0].Text())};
  if (!card.title.empty()) card.title[0] = char(std::toupper(card.title[0]));
  for (auto button : buttons) card.choices.push_back(TextBeside(front, button));
  card.focus = fight;
  card.cancel = false;
  Panels::ShowCard(std::move(card), [=](int choice) { PressIn(front, buttons[choice]); }, Gone(front));
  return true;
}

bool ShowChoice(game::Guest& guest, Window front) {
  switch (front.Table()) {
    case vt::Chest: return ShowChest(front);
    case vt::SkillChoice: return ShowSkills(front);
    case vt::Teleporter: return ShowPortal(front);
    case vt::EnemyRuns: return ShowFleeing(guest, front);
    default: return false;
  }
}
}

namespace recomp::gen {
void f_00522560_lifted(Ctx&);

// One army walks into this one. The question whether to let it run
// doesn't know, or say, who it's about.
void f_00522560(Ctx& c) {
  auto before = std::exchange(flip::met, c.ecx);
  f_00522560_lifted(c);
  flip::met = before;
}
}
