// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#pragma once
#include "game/Adventure.h"

namespace flip {
void ChangeArmy(const game::Turn&, int direction);
void AimAt(game::Tile); // as soon as the map is back in sight
void FinishDay(const game::Turn&, std::function<void()> focusArmy);
}
