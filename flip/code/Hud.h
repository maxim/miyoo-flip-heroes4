// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#pragma once
#include "Layer.h"

namespace flip::Hud {
void Strip(const std::string&, bool actionable = true);
const std::string& Strip();
void RaiseStrip(bool);
bool StripOnTop();
void Toast(std::string text, int milliseconds = 2200);
void Update(uint64_t now);
void Draw();
}
