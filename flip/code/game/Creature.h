// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#pragma once
#include "game/Guest.h"
#include "game/Window.h"
#include <array>

namespace flip::game {
// In the order the game keeps them everywhere.
constexpr const char* ResourceNames[]{"gold","wood","ore","crystal","sulfur","mercury","gems"};
using Resources = std::array<int,std::size(ResourceNames)>;

// "2,160 gold, 4 gems", or "free".
std::string Written(const Resources&, int times = 1);
std::string Thousands(int);
Resources Lacking(const Resources& price, const Resources& owned);

Resources Price(int creatureKind);

// What stands in one of an army's places, given the window that shows it.
struct Stack {
  Address id = 0;
  bool hero = false;
  int kind = -1, count = 0; // for creatures
  explicit operator bool() const { return id; }
};
Stack StackIn(Window slot);
Stack StackOn(Window button); // in a list to pick or look at
std::string NameOf(Guest&, const Stack&); // "7 centaurs", or a hero's name

// Whether an army window would let an artifact go from one place to another.
bool Fits(Guest&, Window army, Window from, Window to);
}
