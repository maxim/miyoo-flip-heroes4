// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#pragma once
#include "game/Window.h"

namespace flip {
// A window with the numbers of one hero or creature, small and spread
// around it.
bool HasStats(game::Window front);

// The large picture in there, which tells a hero's life story when pressed.
bool IsPortrait(game::Window);

// All of them on one card: what each picture's tooltip says, with the
// number beside it, the skills, and what the creature can do.
// The area is where the window has them, if it shows several at once.
void ShowStats(game::Window front, const std::string& name, Rect area = Frame);
}
