// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#pragma once
#include <cstdint>

namespace flip {
// Guest main thread, every input pass (including panels, AI and animations).
// Read signal flags here; use game::Order for any guest call.
void PollPower(uint64_t now);
}
