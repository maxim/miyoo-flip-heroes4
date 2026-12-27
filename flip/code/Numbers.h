// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#pragma once
#include "Amount.h"
#include "game/Slider.h"

namespace flip {
// Draws the game's recruiting and splitting windows as one big number.
// The game's own slider and buttons still do the work underneath. False
// when it isn't one of those, or there's nothing to choose.
bool ShowNumber(game::Window front);

// What any of the game's windows with one slider needs: its range, and
// passing on each change. Say what the number means, and what to do when
// it's chosen.
game::Slider FindSlider(game::Window front);
Amount NumberFor(game::Window front, const game::Slider&);
void PressWithKey(game::Window front, uint32_t key);
}
