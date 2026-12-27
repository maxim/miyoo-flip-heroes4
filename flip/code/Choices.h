// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#pragma once
#include "game/Window.h"

namespace flip {
// The game's windows for picking one of a few pictures and then pressing
// OK: a treasure chest, the skill at a new level, where a portal leads,
// and what to do about an enemy who runs. Here, one press does both.
// False when it isn't one of those.
bool ShowChoice(game::Guest&, game::Window front);
}
