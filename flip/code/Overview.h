// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#pragma once
#include "game/Window.h"

namespace flip {
// The kingdom overview: every town, hero and army in a list, with the rest
// of what it says about each on a card. False for any other window.
bool ShowOverview(game::Guest&, game::Window front);
}
