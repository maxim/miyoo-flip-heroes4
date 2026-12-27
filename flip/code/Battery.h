// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#pragma once
#include "Geometry.h"
#include <cstdint>

namespace flip {
struct Battery {
  int percent = -1; // unknown, as on a computer without one
  bool charging = false;
  bool operator==(const Battery&) const = default;
  bool Low() const { return percent >= 0 && percent <= 15 && !charging; }
};
// The last reading. Update() takes a new one now and then, and says
// whether it changed.
const Battery& Charge();
bool UpdateCharge(uint64_t now);

// A small battery and "64%", ending at a point on a line of text: amber
// when it's low, green while it charges. Nothing when it's unknown.
void DrawCharge(Point right);
}
