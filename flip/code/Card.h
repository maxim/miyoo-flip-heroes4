// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#pragma once
#include "Paint.h"
#include <functional>

namespace flip {
struct CardPicture {
  Paint::Icon icon;
  std::string label;
};
struct CardFact { std::string name, value; };
struct Card {
  std::string title, text;
  Paint::Icon picture; // beside the text
  std::vector<std::string> choices;
  bool cancel = true;
  int focus = 0;
  std::vector<CardPicture> pictures; // in a row under the text
  bool matched = false; // each picture stands above its own choice
  std::vector<CardFact> facts; // in two columns above the text
  struct { std::string label; std::function<void()> action; } more; // on X; the card stays
};
namespace Panels {
// Close before calling chosen. -1 means cancelled. Empty choices = OK.
// The card also closes by itself, without an answer, once over() is true.
void ShowCard(Card card, std::function<void(int)> chosen, std::function<bool()> over = {});
}
}
