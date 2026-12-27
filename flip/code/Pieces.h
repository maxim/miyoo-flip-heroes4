// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#pragma once
#include "Card.h"
#include "game/Window.h"

namespace flip {
// What one of the game's smaller windows is made of, sorted by what a
// card can do with it.
struct Pieces {
  struct Line { Rect box; std::string text; bool title; };
  struct Picture { game::Window window; std::string help, name; Rect box; };
  std::vector<Line> lines;
  std::vector<Picture> pictures;
  std::vector<game::Window> buttons;
  std::vector<game::Window> people; // heroes to pick from
  bool strange = false; // it has something a card can't show

  static Pieces Of(game::Window front);
};

// Every text in it, however deep.
std::vector<game::Window> TextsIn(game::Window);

// What a button says or its tooltip does.
std::string NameOf(game::Window button);

// All of its words and pictures, and a choice for each button. `topic` is
// the title of a window that has none.
Card Describe(const Pieces&, const std::string& topic);

int ChoiceWithKey(const std::vector<game::Window>& buttons, uint32_t key); // or -1

// A mouse click on one of its buttons, if it's still in front by then.
void PressIn(game::Window front, game::Window button);

// What the game says about a picture on a right click, or nothing.
std::function<void()> Explanation(game::Window front, const Pieces&);

std::function<bool()> Gone(game::Window front);
}
