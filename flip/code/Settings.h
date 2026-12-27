// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#pragma once
#include "game/Window.h"

namespace flip {
// Draws the game's options as a list, without the ones that would break
// the screen here. False when the window isn't that one.
bool ShowSettings(game::Guest&, game::Window front);
void BattleQuit(game::Guest&, game::Window battle, game::Window options);
}
