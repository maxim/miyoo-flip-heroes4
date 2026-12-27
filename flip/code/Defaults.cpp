// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#include "Defaults.h"
#include "runtime/runtime.h"
#include <fstream>

namespace flip {
void SetDefaults(game::Guest& guest) {
  static bool done;
  if (done) return;
  done = true;

  auto mark = recomp::DataDir()+"/flip-defaults";
  if (std::ifstream(mark)) return;
  std::ofstream(mark) << "The speeds have been set once.\n";

  // In percent. The game starts at 150, where walking across the screen
  // takes several seconds. In battle, one still wants to see who hits
  // whom. The sliders have steps of 100, 141, 200, 283, 400, 566 and 800.
  constexpr game::Address SetArmySpeed = 0x7C8F40, SetCombatSpeed = 0x7C8F60;
  guest.Call(SetArmySpeed, {400});
  guest.Call(SetCombatSpeed, {283});
}
}
