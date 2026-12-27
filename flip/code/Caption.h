// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#pragma once
#include "Paint.h"

namespace flip {
// The line that names what the highlight is on, in large type, and what
// the buttons do to it. It stays at the bottom, unless that would cover
// the very thing it names.
class Caption {
 public:
  void Say(std::string name, Paint::HintsList hints);
  void Draw(Rect highlight); // on the screen
  static int Above(Rect highlight); // where it starts, or the end of the screen
  const std::string& Name() const { return name; }
  const Paint::HintsList& Hints() const { return hints; }
 private:
  std::string name;
  Paint::HintsList hints;
  Paint::Canvas canvas;
};

// What's being carried, beside the highlight.
class Load {
 public:
  void Take(Paint::Icon);
  void Draw(Rect highlight);
 private:
  Paint::Icon icon;
  Paint::Canvas canvas;
};
}
