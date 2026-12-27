// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#include "Score.h"
#include "Menu.h"
#include "Panel.h"
#include "Pieces.h"
#include "Targets.h"
#include "game/Screen.h"
#include <algorithm>
#include <cstdlib>

namespace flip {
using game::Window;
namespace vt = game::vt;

struct Words { Rect box; std::string text; };

// A value stands on the same line as its label, or in the taller box under
// it, with a picture between them.
static bool IsValueOf(Rect label, Rect value) {
  int gap = value.x-label.Right(), below = value.y-label.Bottom();
  bool beside = std::abs(value.y-label.y) < 4 && gap >= 0 && gap < 8;
  bool under = value.h > label.h+8 && std::abs(value.Center().x-label.Center().x) < 4 && below > 0 && below < 130;
  return beside || under;
}

// From the top down, and across.
static std::vector<Words> WordsIn(Window front) {
  std::vector<Words> words;
  for (auto w : TextsIn(front)) {
    auto text = w.Text();
    std::replace(text.begin(), text.end(), '\n', '|'); // "Week 4", and its points
    if (auto bar = text.find('|'); bar != text.npos) text.replace(bar, 1, "  ·  ");
    words.push_back({w.Bounds(), OneLine(text)});
  }
  std::sort(words.begin(), words.end(), [](auto& a, auto& b) {
    return a.box.y == b.box.y ? a.box.x < b.box.x : a.box.y < b.box.y;
  });
  return words;
}

static void Rename(Window front, Window name) {
  constexpr size_t longest = 24;
  Panels::Close(); // it comes back with the new name
  Panels::Keyboard(name.Text(), [=](std::string text) {
    game::Order([=](game::Guest& guest) {
      if (game::Inspect().front == front && !text.empty()) name.Type(guest, text);
    });
  }, longest);
}

bool ShowScore(Window front) {
  if (front.Table() != vt::Score && front.Table() != vt::CampaignScore) return false;
  Window okay, name;
  for (auto w : front.Children()) {
    if (w.HasKey(game::key::Enter)) okay = w;
    if (w.Table() == vt::Edit) name = w;
  }
  auto words = WordsIn(front);
  if (!okay || words.empty()) return false;

  // The sums, like "Rank: Gargoyle", say it all at once. They go first.
  MenuSection sums, parts;
  std::vector<bool> used(words.size());
  for (size_t i = 1; i < words.size(); ++i) {
    if (used[i]) continue;
    bool sum = words[i].text.find(':') != std::string::npos;
    if (sum && !words[i].text.ends_with(':')) {
      sums.entries.push_back({words[i].text});
      continue;
    }
    if (sum && name) { // still to be typed
      sums.entries.push_back({words[i].text, name.Text()});
      continue;
    }

    size_t value = i+1;
    while (value < words.size() && (used[value] || !IsValueOf(words[i].box, words[value].box))) ++value;
    bool found = value < words.size();
    if (found) used[value] = true;
    (sum ? sums : parts).entries.push_back({words[i].text, found ? words[value].text : ""});
  }

  Menu menu;
  menu.title = words[0].text;
  menu.tabs = {{"", {sums, parts}}};
  menu.hints = {{Button::A,"Continue"}};
  if (name) menu.hints.emplace_back(Button::Y, "Name");
  menu.action = [=](Button b, int, int) {
    if (b == Button::A) PressIn(front, okay);
    if (b == Button::Y && name) Rename(front, name);
  };
  menu.cancelled = [=] { PressIn(front, okay); };
  menu.over = Gone(front);
  Panels::ShowMenu(std::move(menu));
  return true;
}
}
