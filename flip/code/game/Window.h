// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#pragma once
#include "game/Guest.h"
#include "Geometry.h"
#include <vector>

namespace flip::game {
// The hot keys the game gives its buttons, as Windows numbers them.
namespace key { constexpr uint32_t Enter = 0x0D, Escape = 0x1B, Up = 0x26, Down = 0x28; }

// Borrowed for one pass only. Rectangles are in 800x600 game coordinates.
struct Window {
  Address id = 0;
  explicit operator bool() const { return id != 0; }
  bool operator==(const Window&) const = default;
  template<class T = Address> T At(unsigned offset) const {
    return id ? Read<T>(uint64_t(id)+offset) : T{};
  }
  Address Table() const { return At(0); }
  std::string Class() const { return ClassOf(id); }
  Window Parent() const { return {At(0x7C)}; }
  bool Visible() const { return At<uint8_t>(0xA0); }
  Rect Bounds() const;
  std::string Text() const;
  std::string Help() const { return id ? String(uint64_t(id)+0x44) : ""; }
  std::vector<Window> Children(bool includeHidden = false) const; // paint order
  bool IsButton() const;
  bool Enabled() const;
  bool Down() const; // a check box that's on, a list's chosen row
  bool HasKey(uint32_t virtualKey) const; // a button's own hot key, unmodified
  bool Overrides(unsigned slot) const; // t_window's virtual function
  bool Press(Guest&) const; // validates live hit, posts ordinary mouse input
  void Type(Guest&, const std::string&) const; // replaces an edit field's text
};

inline Window Top() { return {Read(va::Top)}; }
inline Window Modal() { return {Read(va::Modal)}; }
inline Window Focus() { return {Read(va::Focus)}; }
Window Hit(Guest&, Point);
// Whether a click there lands on this window, or on a picture inside it.
bool Reaches(Guest&, Point, Window);
}
