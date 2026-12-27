// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#pragma once
#include "game/Window.h"

namespace flip {
// The start of a campaign's mission: its goals, how hard it is and the
// rest of the game's small print, under the picture and the story. False
// for any other window.
bool ShowMission(game::Window front);
}
