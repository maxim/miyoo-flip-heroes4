// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#include "game/Window.h"
#include "Input.h"

namespace flip::game {
Rect Window::Bounds() const {
  struct Edges { int x,y,r,b; };
  auto [x,y,r,b] = At<Edges>(0x90);
  if (x < -32768 || y < -32768 || r > 32768 || b > 32768 || r <= x || b <= y) return {};
  return {x,y,r-x,b-y};
}

std::string Window::Text() const {
  switch (Table()) {
    case vt::Text: case vt::ScrollingText: case vt::Edit: case vt::Balloon:
      return String(uint64_t(id)+0xE0);
    default: return {};
  }
}

std::vector<Window> Window::Children(bool includeHidden) const {
  std::vector<Window> result;
  const auto head = At(0x34);
  unsigned left = 1024;
  for (uint64_t node = Read(head); node && node != head && left--; node = Read(node)) {
    Window child{Read(node+8)};
    if (child && (includeHidden || child.Visible())) result.push_back(child);
  }
  return result;
}

bool Window::IsButton() const {
  auto t = Table();
  return t == vt::Button || t == vt::Toggle || t == vt::MenuButton || t == vt::ShopButton;
}
bool Window::Enabled() const {
  return Visible() && (!IsButton() || !At<uint8_t>(0xE4));
}

bool Window::Down() const { return IsButton() && At<uint8_t>(0x138); }

bool Window::HasKey(uint32_t virtualKey) const {
  if (!IsButton()) return false;
  struct Key { uint32_t code; uint8_t control, alt, shift, pad; }; // 7D2970
  Address key = At(0x12C), end = At(0x130);
  for (int i = 0; i < 8 && key < end; ++i, key += sizeof(Key)) {
    auto k = Read<Key>(key);
    if (k.code == virtualKey && !k.control && !k.alt && !k.shift) return true;
  }
  return false;
}

bool Window::Overrides(unsigned slot) const {
  Address own = Read(uint64_t(Table())+4*slot);
  return own && own != Read(vt::Window+4*slot);
}

Window Hit(Guest& guest, Point p) {
  if (!Frame.Contains(p) || !Modal()) return {};
  return {guest.Call(va::Hit, {Address(p.x), Address(p.y)})};
}

bool Reaches(Guest& guest, Point p, Window target) {
  auto w = Hit(guest, p);
  for (int depth = 0; w && depth < 16; ++depth, w = w.Parent())
    if (w == target) return true;
  return false;
}

bool Window::Press(Guest& guest) const {
  if (!IsButton() || !Enabled()) return false;
  auto p = Bounds().Center();
  if (!Reaches(guest, p, *this)) return false;
  Input::Click(p);
  return true;
}

// Through the field's own key handlers, so its length limit and whoever
// listens for changes keep working. Send only printable ASCII.
void Window::Type(Guest& guest, const std::string& text) const {
  if (Table() != vt::Edit) return;
  enum : unsigned { KeyDown = 6, Character = 7, Focus = 28 };
  enum : Address { Backspace = 8, Right = 0x27 };
  constexpr unsigned longest = 256;

  guest.Virtual(id, Focus);
  auto length = std::min(At(0xE8), longest);
  for (unsigned i = 0; i < length; ++i) guest.Virtual(id, KeyDown, {Right, 0});
  for (unsigned i = 0; i < length; ++i) guest.Virtual(id, KeyDown, {Backspace, 0});
  for (char c : text)
    if (c >= ' ' && c < 127) guest.Virtual(id, Character, {Address(c)});
}
}
