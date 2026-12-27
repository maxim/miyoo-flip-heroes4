// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#include "game/Creature.h"

namespace flip::game {
std::string Thousands(int n) {
  auto digits = std::to_string(n);
  for (int i = int(digits.size())-3; i > (n < 0 ? 1 : 0); i -= 3) digits.insert(i, ",");
  return digits;
}

std::string Written(const Resources& amounts, int times) {
  std::string text;
  for (size_t i = 0; i < amounts.size(); ++i) {
    if (!amounts[i]) continue;
    if (!text.empty()) text += ", ";
    text += Thousands(amounts[i]*times)+" "+ResourceNames[i];
  }
  return text.empty() ? "free" : text;
}

Resources Lacking(const Resources& price, const Resources& owned) {
  Resources lacking;
  for (size_t i = 0; i < price.size(); ++i) lacking[i] = std::max(0, price[i]-owned[i]);
  return lacking;
}

// The table 6555A0 hands out. The game has filled it in by the time
// there is a window about creatures.
Resources Price(int kind) {
  constexpr Address Traits = 0xAB1F30;
  constexpr unsigned size = 0xE0, price = 0x78;
  if (kind < 0) return {};
  return Read<Resources>(Traits+uint64_t(kind)*size+price);
}

static Stack StackAt(Address id) {
  constexpr Address Creature = 0x984624, Hero = 0x989298; // at +8; empty places have another
  auto kind = Read(uint64_t(id)+8);
  if (kind == Hero) return {id, true};
  if (kind != Creature) return {};
  return {id, false, Read<int>(uint64_t(id)+0x9C), Read<int>(uint64_t(id)+0xA0)};
}

Stack StackIn(Window slot) {
  if (slot.Table() != vt::DropTarget) return {};
  constexpr unsigned places = 7;
  unsigned place = slot.At(0xC8);
  Window army{slot.At(0xC4)};
  return StackAt(place < places ? Read(uint64_t(army.At(0xD0))+0x10+4*place) : 0);
}

Stack StackOn(Window button) {
  constexpr unsigned handler = 0xCC, stack = 0xC;
  return button.Table() == vt::Toggle ? StackAt(Read(uint64_t(button.At(handler))+stack)) : Stack{};
}

bool Fits(Guest& guest, Window army, Window from, Window to) {
  constexpr Address CanDrop = 0x537B00;
  // It expects what the mouse is holding, but only reads which artifact
  // that is. The place it's from has the same number a little earlier.
  constexpr unsigned heldArtifact = 0xD8, artifactIn = 0xCC;
  return guest.Method(army.id, CanDrop, {from.id-(heldArtifact-artifactIn), to.id}) & 255;
}

std::string NameOf(Guest& guest, const Stack& stack) {
  constexpr Address ClearString = 0x401CE0;
  constexpr int DisplayName = 14;
  if (!stack) return {};
  auto out = guest.Temp(std::array<Address,4>{});
  guest.Virtual(stack.id+8, DisplayName, {out, 0, ~0u});
  auto name = String(out);
  guest.Method(out, ClearString, {1});
  return stack.hero ? name : Thousands(stack.count)+" "+name;
}
}
