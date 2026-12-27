// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#pragma once
#include "Layer.h"
#include "game/Window.h"

namespace flip {
// Something in one of the game's windows that the highlight can stand on.
struct Target {
  enum class Kind {
    Press,   // a button, a building, a link
    Slot,    // holds a creature stack or a hero, can be picked up
    Edit,    // a text field
    Bar,     // a slider
    Picture, // only explains itself: a skill, a spell, an artifact
  };
  game::Window window;
  Kind kind = Kind::Press;
  Rect box;    // what to draw the highlight around
  Point spot;  // where a click reaches it and nothing covers it
  std::string name;
};

// Everything in front that can be pressed now, in paint order. Asks the
// game's own hit test about each one, so call it only after a change.
std::vector<Target> FindTargets(game::Guest&, game::Window root);

// The scrollbars of its lists and long texts, where there's more to see.
std::vector<game::Window> FindScrollbars(game::Window root);

// The text on, in or over a rectangle, for buttons that only have a label.
std::string LabelOf(game::Window root, Rect box);

// Everything longer than a few words: stories, descriptions, conditions.
std::string LongTexts(game::Window root);

// The tooltip on it, or on the picture inside it.
std::string HelpIn(game::Window);
bool SameWord(std::string_view, std::string_view); // whatever the case

// Every button inside, at any depth.
std::vector<game::Window> ButtonsIn(game::Window);

// One line: the game breaks its tooltips over several.
std::string OneLine(std::string text);

// Picks the neighbour in a direction: along the same row or column first.
// With wrap, the one at the far end. -1 when there is nothing that way.
// Only looks among the ones a test allows, if there is one.
using Allowed = bool (*)(const Target&);
int Neighbour(const std::vector<Target>&, Rect from, Button direction, bool wrap, Allowed = nullptr);
int Nearest(const std::vector<Target>&, Point, Allowed = nullptr);
}
