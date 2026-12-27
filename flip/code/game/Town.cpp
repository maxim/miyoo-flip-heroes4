// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#include "game/Town.h"

namespace flip::game {
constexpr unsigned town = 0xCC; // in the window

bool BuiltToday(Window front) { return Read<uint8_t>(uint64_t(front.At(town))+0x120); }

// The button's click handler remembers which building it's for. The game
// has a table with a row for each building of each alignment.
Building BuildingOn(Window front, Window button) {
  constexpr unsigned alignment = 0x118, handler = 0xCC, argument = 0xC;
  constexpr unsigned alignments = 6, buildings = 43, size = 0x44, price = 0x14, about = 0x30;
  constexpr Address Traits = 0xAA1530;

  if (!front.At(town) || !button.At(handler)) return {};
  auto kind = Read(front.At(town)+alignment);
  auto building = Read(button.At(handler)+argument);
  if (kind >= alignments || building >= buildings) return {};
  auto row = Traits+uint64_t(kind*buildings+building)*size;
  return {Read<Resources>(row+price), String(row+about)};
}
}
