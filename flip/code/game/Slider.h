// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#pragma once
#include "game/Window.h"

namespace flip::game {
// t_scrollbar: both the scrollbars beside lists and the sliders for
// amounts and settings.
struct Slider {
  Window window;
  int least = 0, most = 0, page = 1, value = 0;
  bool vertical = false;

  static Slider Of(Window);
  explicit operator bool() const { return most > least; }
  void Set(Guest&, int) const; // clamps, moves the knob and tells the window
};
}
