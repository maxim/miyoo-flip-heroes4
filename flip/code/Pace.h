// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#pragma once
#include <cstdint>
#include <string>

// Whether the Flip keeps up with the game, for h4.log: one line for each battle.
namespace flip::pace {
void Painted(uint64_t ns);               // one paint, and how long it took
void Shown(uint64_t ns);                 // one picture brought to the screen
void Ran(int32_t late,int32_t interval); // one of the game's timers, in ms
void Watch(bool battle);                 // every pass
std::string Report();                    // since the last one, or since the battle began
}
