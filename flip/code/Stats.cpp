// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#include "Stats.h"
#include "Card.h"
#include "Pieces.h"
#include "Targets.h"
#include "game/Screen.h"
#include <cctype>
#include <cstdlib>

namespace flip {
using game::Window;
namespace vt = game::vt;

bool HasStats(Window front) {
  auto t = front.Table();
  return t == vt::ArmyDialog || t == vt::ArmyDialogGarrison || t == vt::ArmyDialogTown || t == vt::ArmyInfo;
}

struct Labels {
  struct Piece { Rect box; std::string text; bool complete; };
  std::vector<Piece> numbers, pictures;
  std::vector<std::string> skills;
  std::string rank, story;
};

static bool HasDigit(const std::string& text) { return text.find_first_of("0123456789") != std::string::npos; }

static void Read(Window parent, Rect area, Labels& labels) {
  constexpr std::string_view rank = "Level ";
  for (auto w : parent.Children()) {
    if (!area.Contains(w.Bounds().Center())) { Read(w, area, labels); continue; }
    auto text = OneLine(w.Text());
    switch (w.Table()) {
      case vt::CreatureArray: continue; // every stack has its count
      case vt::Text:
        if (text.starts_with(rank)) labels.rank = text;
        else if (HasDigit(text) || text == "N/A") labels.numbers.push_back({w.Bounds(),text,true});
        break;
      case vt::ScrollingText: labels.story = text; break;
      case vt::SkillIcon: case vt::SpellIcon: 
        if (auto skill = HelpIn(w); !skill.empty()) labels.skills.push_back(skill);
        break;
      case vt::Morale: case vt::Luck: // say it all: "+1 morale", "neutral luck"
        labels.pictures.push_back({w.Bounds(),OneLine(w.Help()),true});
        break;
      case vt::BitmapLayer:
        if (!w.Help().empty()) labels.pictures.push_back({w.Bounds(),OneLine(w.Help()),false});
        break;
    }
    Read(w, area, labels);
  }
}

// To the right of the picture, or under it.
static bool Belongs(Rect number, Rect picture) {
  int right = number.x-picture.Right(), below = number.y-picture.Bottom();
  bool beside = std::abs(right) < 18 && std::abs(number.Center().y-picture.Center().y) < 14;
  bool under = std::abs(below) < 18 && std::abs(number.Center().x-picture.Center().x) < 14;
  return beside || under;
}

// "+1 morale" and "neutral luck" say the number first.
static CardFact TurnedAround(const std::string& text) {
  auto space = text.rfind(' ');
  if (space == std::string::npos) return {text, ""};
  auto name = text.substr(space+1);
  name[0] = char(std::toupper(name[0]));
  return {name, text.substr(0, space)};
}

bool IsPortrait(Window w) {
  constexpr uint32_t biography = 'B';
  return w.HasKey(biography);
}

static Window PortraitIn(Window front) {
  for (auto w : front.Children())
    if (IsPortrait(w)) return w;
  return {};
}

void ShowStats(Window front, const std::string& name, Rect area) {
  Labels labels;
  Read(front, area, labels);

  Card card{name};
  if (!labels.rank.empty()) card.title += ", l"+labels.rank.substr(1);
  for (auto& picture : labels.pictures)
    for (auto& number : labels.numbers) {
      if (!Belongs(number.box, picture.box)) continue;
      card.facts.push_back(picture.complete ? TurnedAround(picture.text) : CardFact{picture.text, number.text});
      break;
    }
  for (auto& skill : labels.skills) card.text += (card.text.empty() ? "" : ", ")+skill;
  if (!labels.story.empty()) card.text += (card.text.empty() ? "" : ". ")+labels.story;
  card.choices = {"Close"};
  if (auto portrait = PortraitIn(front); portrait && !labels.rank.empty())
    card.more = {"Life story",[front,portrait] { PressIn(front, portrait); }};
  Panels::ShowCard(std::move(card), {}, Gone(front));
}
}
