// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#include "game/Slider.h"

namespace flip::game {
constexpr Address SetValue = 0x83B110; // t_scrollbar::set(value)

Slider Slider::Of(Window w) {
  if (w.Table() != vt::Scrollbar) return {};
  Slider s{w, w.At<int>(0x108), w.At<int>(0x10C), w.At<int>(0x110), w.At<int>(0x118)};
  s.vertical = w.At<uint8_t>(0x11C);
  s.page = std::max(s.page,1);
  return s;
}

void Slider::Set(Guest& guest, int wanted) const {
  if (window.Table() == vt::Scrollbar) guest.Method(window.id, SetValue, {Address(wanted)});
}
}
