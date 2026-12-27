// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#include "runtime/ctx.h"

namespace recomp::gen {
// cdecl show_help_balloon(x, y). Skip only the dwell timer's balloon;
// dynamic help strings and right-click inspection still work.
void f_007209E0(Ctx& c) { c.esp += 4; }
}
