// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#pragma once
#include "game/Window.h"

namespace flip {
// Shows one of our cards or menus over a window of the game, if ours can
// say and do everything that window does. The game's window stays open
// underneath, and an answer presses its real buttons. `topic` is what the
// highlight was on, for windows without a title of their own.
bool StandIn(game::Guest&, game::Window front, const std::string& topic);
}
