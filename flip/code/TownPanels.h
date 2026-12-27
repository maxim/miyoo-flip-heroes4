// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#pragma once
#include "game/Window.h"

namespace flip {
// Our own panels for the crowded windows a town opens. They press the
// game's real buttons. False when it isn't one of those.
bool ShowTownPanel(game::Window front);
}
