// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#include "Layer.h"
#include "runtime/runtime.h"

namespace recomp::gen {
// These cdecl getters are also used by Options. Only change the mover's
// answers, not the stored settings or the local player's animation.
void f_007C8ED0(Ctx& c) {
  constexpr uint32_t fastest = 800;
  c.eax = Rd32(c.esp) == 0x544B4D ? fastest : Rd32(0xA75654);
  c.esp += 4;
}

void f_007C91B0(Ctx& c) {
  auto caller = Rd32(c.esp);
  bool mover = caller == 0x544CAA || caller == 0x545303;
  // Use the original don't-show-enemy-movement path while hurrying.
  // The normal fog and turn tests are outside this option check.
  bool show = mover ? !flip::Buttons().Down(flip::Button::R2) : Rd8(0xA7565D);
  c.eax = (c.eax & ~255u) | show;
  c.esp += 4;
}
}
