// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#pragma once
#include <cstdint>

namespace recomp { struct Ctx; }
namespace flip::game { class Guest; }

namespace flip {
bool PoweringOff();
void RequestPlace(uint64_t now);
void ReopenPlace(game::Guest& guest);
void WatchPower(recomp::Ctx& c);
bool SkipFrame();
}
