// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#include "Pieces.h"
#include "Input.h"
#include "Targets.h"
#include "game/Picture.h"
#include "game/Screen.h"

namespace flip {
using game::Window;
namespace vt = game::vt;

static void Take(Window parent, Pieces& pieces, bool ribbon = false) {
  auto picture = [&](Window w) { pieces.pictures.push_back({w,HelpIn(w),"",w.Bounds()}); };
  for (auto w : parent.Children()) {
    if (!w.Bounds().w) continue;
    if (w.IsButton()) { pieces.buttons.push_back(w); continue; }
    switch (w.Table()) {
      case vt::Text: case vt::ScrollingText: {
        auto text = w.Text();
        if (!text.empty()) pieces.lines.push_back({w.Bounds(),text,ribbon});
        break;
      }
      case vt::IconGroup: case vt::CreatureIcon: case vt::ArtifactIcon: case vt::SkillIcon: case vt::SpellIcon:
      case vt::LuckIcon: case vt::MoraleIcon:
        picture(w);
        break;
      // Frames, and the ribbon that holds the title. One that has a
      // tooltip is a picture of something.
      case vt::BitmapLayer: case vt::CachedLayer: case vt::Background: case vt::RawBitmap:
        if (!w.Help().empty()) picture(w);
        else Take(w, pieces, w.Table() == vt::BitmapLayer);
        break;
      case vt::CombatModel: { // a hero in a new class, small on a lot of grass
        auto close = w.Bounds().Inset(w.Bounds().w/5);
        close.y -= close.h/8; // the feet are in the middle
        pieces.pictures.push_back({w,"","",close});
        break;
      }
      case vt::People: case vt::CreatureSelect: {
        auto found = ButtonsIn(w);
        pieces.people.insert(pieces.people.end(), found.begin(), found.end());
        break;
      }
      case vt::BasicDialog:
        Take(w, pieces);
        break;
      // A creature's portrait, in several layers.
      case vt::Window:
        if (HelpIn(w).empty() || !ButtonsIn(w).empty()) pieces.strange = true;
        else picture(w);
        break;
      default:
        pieces.strange = true;
    }
  }
}

Pieces Pieces::Of(Window front) {
  Pieces pieces;
  Take(front, pieces);
  return pieces;
}

std::string NameOf(Window button) {
  auto name = OneLine(button.Help());
  if (name.empty()) name = LabelOf(button, button.Bounds());
  // Some crosses and check marks have no words at all.
  if (name.empty() && button.HasKey(game::key::Escape)) return "Cancel";
  if (name.empty() && button.HasKey(game::key::Enter)) return "Okay";
  return name;
}

// "+500 gold" belongs to the picture right above it, "Yes" to the button.
static bool Captions(const Pieces::Line& line, Rect picture) {
  int below = line.box.y-picture.Bottom();
  int middle = line.box.Center().x;
  return below > -8 && below < 24 && middle > picture.x && middle < picture.Right();
}

// Without a ribbon, it's the single line above the rest of the text.
static int TitleIn(const std::vector<Pieces::Line>& lines, const std::vector<bool>& captions) {
  constexpr int tallest = 46;
  int top = -1, texts = 0;
  for (size_t i = 0; i < lines.size(); ++i) {
    if (captions[i]) continue;
    if (lines[i].title) return int(i);
    if (top < 0 || lines[i].box.y < lines[top].box.y) top = int(i);
    ++texts;
  }
  return texts > 1 && lines[top].box.h < tallest ? top : -1;
}

Card Describe(const Pieces& pieces, const std::string& topic) {
  Card card;
  std::vector<bool> used(pieces.lines.size());
  for (auto& [window,help,name,box] : pieces.pictures) {
    CardPicture picture{game::Snapshot(box.Clip(Frame)),name};
    for (size_t i = 0; i < used.size(); ++i) {
      if (used[i] || !Captions(pieces.lines[i],box)) continue;
      picture.label = OneLine(pieces.lines[i].text);
      // "26 bandits", not "26". "Basic Life Magic", not "Life Magic".
      if (help.starts_with(picture.label+" ") || help.ends_with(" "+picture.label)) picture.label = help;
      used[i] = true;
      break;
    }
    card.pictures.push_back(std::move(picture));
  }

  for (auto button : pieces.buttons) {
    card.choices.push_back(NameOf(button));
    for (size_t i = 0; i < used.size(); ++i) {
      if (used[i] || !Captions(pieces.lines[i],button.Bounds())) continue;
      card.choices.back() = OneLine(pieces.lines[i].text);
      used[i] = true;
      break;
    }
  }

  int title = TitleIn(pieces.lines, used);
  card.title = title < 0 ? topic : OneLine(pieces.lines[title].text);
  for (size_t i = 0; i < used.size(); ++i) {
    auto& line = pieces.lines[i];
    if (used[i] || int(i) == title) continue;
    if (!card.text.empty()) card.text += "\n\n";
    card.text += line.text;
  }
  return card;
}

static void FindTexts(Window parent, std::vector<Window>& texts) {
  for (auto w : parent.Children()) {
    if (w.Table() == vt::Text) texts.push_back(w);
    else FindTexts(w, texts);
  }
}
std::vector<Window> TextsIn(Window parent) {
  std::vector<Window> texts;
  FindTexts(parent, texts);
  return texts;
}

int ChoiceWithKey(const std::vector<Window>& buttons, uint32_t key) {
  for (size_t i = 0; i < buttons.size(); ++i)
    if (buttons[i].HasKey(key)) return int(i);
  return -1;
}

void PressIn(Window front, Window button) {
  game::Order([front,button](game::Guest& guest) {
    if (game::Inspect().front == front) button.Press(guest);
  });
}

std::function<void()> Explanation(Window front, const Pieces& pieces) {
  constexpr unsigned RightRelease = 20;
  for (auto& picture : pieces.pictures) {
    if (!picture.window.Overrides(RightRelease)) continue;
    auto spot = picture.box.Center();
    return [front,spot] {
      game::Order([=](game::Guest&) { if (game::Inspect().front == front) Input::Click(spot, true); });
    };
  }
  return {};
}

std::function<bool()> Gone(Window front) {
  return [front] { return game::Here().front != front; };
}
}
