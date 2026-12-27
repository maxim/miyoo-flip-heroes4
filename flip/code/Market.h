// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#pragma once
#include "game/Window.h"

namespace flip {
// Trading in three plain questions: what to sell, what for, how much.
// False when it isn't the marketplace.
bool ShowMarket(game::Window front);
}
