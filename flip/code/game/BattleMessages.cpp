// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#include "FightLog.h"
#include "runtime/runtime.h"

namespace flip::game {
static std::string NameOf(Address creature) {
  auto text = combat::StackName(creature);
  if (!text.empty() && text[0] >= 'a' && text[0] <= 'z') text[0] -= 'a'-'A';
  return text;
}

static void Damage(Address board,Address victim,int damage,int deaths) {
  // Match the player's floating-number settings; never reveal a raw
  // count of overkill casualties. This runs before dead units are removed.
  std::string text;
  if (Read<uint8_t>(0xA7565B) && damage > 0) {
    text = "took "+std::to_string(damage)+" damage";
    // 5EF301 copies both fields into the same damage record.
    // Periodic effects use their victim as the source; +9C8 still
    // names the effect. Keep real attackers, including reflections.
    auto attacker = Read(victim+0x9C4);
    auto source = attacker == victim ? String(victim+0x9C8) : NameOf(attacker);
    if (!source.empty()) text += " from "+source;
  }
  deaths = std::min(deaths,Read<int>(victim+0xB0));
  if (Read<uint8_t>(0xA7565C) && deaths > 0)
    text += (text.empty() ? "" : ", ")+std::to_string(deaths)+" killed";
  fight::Message(board,NameOf(victim),text);
}
}

namespace recomp::gen {
void f_00631D80_lifted(Ctx&);
void f_005661F0_lifted(Ctx&);

void f_00631D80(Ctx& c) {
  using namespace flip::game;
  Window window{c.ecx};
  auto message = Rd32(c.esp+8);
  auto actor = Read(message);
  auto action = String(message+4);
  // The sidebar groups the animation's matching events together
  // (+D0 is its outstanding event count). Don't announce every stage
  // again, even if damage numbers arrived in between them.
  auto matches = [&] {
    return window.At(0xD4) == actor && String(window.id+0xD8) == action;
  };
  bool continuing = window.At(0xD0) && matches();
  f_00631D80_lifted(c);
  if (!continuing && window.At(0xD0) && matches())
    flip::fight::Message(window.At(0x104),NameOf(actor),action,actor);
}

void f_005661F0(Ctx& c) {
  flip::game::Damage(c.ecx,Rd32(c.esp+4),Rd32(c.esp+8),Rd32(c.esp+12));
  f_005661F0_lifted(c);
}
}
