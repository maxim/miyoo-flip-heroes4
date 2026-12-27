// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#pragma once
#include "game/Combat.h"

namespace flip {
void BattleGameMenu(game::combat::Turn);
void BattleSave(game::combat::Turn, const std::string& name);
void BattleMenu(game::combat::Turn);
void DrawOrder(game::combat::Turn,const game::combat::Army&);
}
