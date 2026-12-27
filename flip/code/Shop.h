// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#pragma once
#include "game/Window.h"

namespace flip {
// Something on a shelf in the town's shop, with the small arrows under it
// that say how many to take.
struct Ware {
  game::Window less, more;
  int count = 0;
  std::string price;
  explicit operator bool() const { return bool(more); }
};
Ware WareOn(game::Window button);
}
