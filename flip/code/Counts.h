// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#pragma once
#include "Paint.h"
#include "Targets.h"
#include <map>

namespace flip {
// How many creatures are in each place of an army, in our type. The game's
// numbers are 9 pixels tall on the Flip.
class Counts {
 public:
  void Draw(const std::vector<Target>&, int bottom); // nothing below that
 private:
  std::map<int,Paint::Canvas> plates; // by the number on them
};
}
