// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#pragma once
#include "game/Creature.h"

namespace flip::game {
struct Building {
  Resources price{};
  std::string about; // Building description read from the player's game.
};
// The one a button in the window for building is for.
Building BuildingOn(Window front, Window button);
bool BuiltToday(Window front); // it's one a day in each town
}
