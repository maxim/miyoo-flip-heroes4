// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#include "runtime/runtime.h"

namespace recomp::gen {
void f_00497420_lifted(Ctx&);

// 4976D0 already creates this many null references. On the first
// search, 497420 drops them all and fills the same vector with nulls.
// Only elide the reset if no release or allocation can occur.
bool TryReset(Ctx& c) {
  auto width = Rd32(c.ecx);
  auto first = Rd32(c.ecx+0x10);
  auto end = Rd32(c.ecx+0x14);
  auto bytes = uint64_t(width)*width*Rd32(c.ecx+4)*8;
  if (!first || end <= first || end > Rd32(c.ecx+0x18) || end-first != bytes)
    return false;
  for (auto p = first; p < end; p += 4)
    if (Rd32(p)) return false;
  c.esp += 4;
  return true;
}

// A local timing tool can define this and bring its own version.
#ifndef H4_TURN_TEST
void f_00497420(Ctx& c) {
  if (!TryReset(c)) f_00497420_lifted(c);
}
#endif
}
