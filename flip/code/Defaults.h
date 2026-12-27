// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#pragma once
#include "game/Guest.h"

namespace flip {
// Sets the game's speeds to what suits a handheld, once. What the
// player chooses in the options afterwards stays.
void SetDefaults(game::Guest&);
}
