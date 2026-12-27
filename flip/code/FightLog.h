// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#pragma once
#include "game/Combat.h"

namespace flip::fight {
void Message(game::Address board,std::string actor,std::string text,game::Address actionOwner = 0);
void Update(game::Window battle);
void Draw(const game::combat::Army&,Point cursor,Rect actor = {});
std::string Lines();
}
