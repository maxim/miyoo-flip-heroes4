// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#include "Layer.h"
#include "runtime/runtime.h"

namespace recomp::gen {
// While R2 is held, return the fastest combat speed except to the options
// window, which would show and keep it.
void f_007C8EA0(Ctx& c) {
  constexpr uint32_t optionsWindow = 0x6EC7AC, fastest = 800;
  bool hurry = Rd32(c.esp) != optionsWindow && flip::Buttons().Down(flip::Button::R2);
  c.eax = hurry ? fastest : Rd32(0xA7564C);
  c.esp += 4;
}
}
