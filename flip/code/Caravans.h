// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#pragma once
#include "game/Window.h"

namespace flip {
// The caravans on their way, as a list. False for any other window, or
// for more of them than it shows at a time.
bool ShowCaravans(game::Window front);

// Filling a caravan takes the game's own window. This repeats what it says
// about the route in large type, over the small one. For Draw().
void DrawRoute(game::Window front);
}
