// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#include "game/Combat.h"
#include "Panel.h"
#include "Hud.h"
#include <array>

namespace flip::game::combat {
// The combat popup is a child, not a modal root. Its displayed stat
// cells include equipment, effects and wounds; base stats do not.
static std::string Effects(Guest& g,Window dialog) {
  std::string effects;
  auto name = g.Temp<std::array<Address,4>>();
  // Each scroller only builds four icons. Read both complete vectors
  // of spell IDs and resolve the same localized names as those icons.
  for (unsigned offset : {0x100,0xE0}) {
    auto first = dialog.At(offset), end = dialog.At(offset+4);
    constexpr unsigned spells = 0xDA; // descriptor count at 864149
    if (!first || (end-first)%4 || end-first > spells*4) continue;
    for (auto item = first; item < end; item += 4) {
      auto id = Read(item);
      if (id >= spells) continue;
      g.Call(0x864E70,{name,id});
      auto text = String(name);
      g.Method(name,0x401CE0,{1});
      if (!text.empty()) effects += (effects.empty() ? "" : ", ")+text;
    }
  }
  return effects;
}

static void ReadCard(Guest& g,Window dialog) {
  std::array<std::string,7> upper, lower;
  std::string name, kind, skills;
  auto effects = Effects(g,dialog);
  auto origin = dialog.Bounds();
  for (auto w : dialog.Children()) {
    auto box = w.Bounds();
    if (!box.w) continue;
    if (w.Table() == 0x994494) {
      auto help = w.Help();
      if (!help.empty()) skills += (skills.empty() ? "" : ", ")+help;
    }
    if (w.Table() != vt::Text) continue;
    auto text = w.Text();
    int y = box.y-origin.y;
    if (y == 13) name = text;
    if (y == 36) kind += (kind.empty() ? "" : "  ·  ")+text;
    // The two rows share columns 67 guest pixels apart at 800x600.
    int column = (box.Center().x-origin.x-48)/67;
    if (column < 0 || column >= 7) continue;
    if (y == 208 || y == 209) upper[column] = text;
    if (y == 305) lower[column] = text;
  }
  if (name.empty()) return Hud::Toast("No creature details");
  auto line = kind+"  ·  Health "+upper[4]+" / "+upper[3];
  line += "\nDamage "+upper[0]+"  ·  Attack "+upper[1]+"  ·  Defence "+upper[2];
  if (lower[1] != "N/A") line += "\nRanged attack "+lower[1]+"  ·  "+lower[0];
  line += "\nRanged defence "+lower[2]+"  ·  Speed "+lower[5]+"  ·  Move "+lower[4];
  line += "\nMorale "+upper[5]+"  ·  Luck "+upper[6]+"  ·  Spell points "+lower[3];
  if (!skills.empty()) line += "\n\nAbilities: "+skills;
  if (!effects.empty()) line += "\n\nEffects: "+effects;
  Panels::TextPage(name,line);
}

void Explain(Turn t,Preview p) {
  Order([t,p](Guest& g) {
    if (!t.Ready() || Current(Inspect()) != t || !p.target || Hit(g,p.at) != t.field) return;
    struct Mouse { Point local,screen; uint32_t buttons,modifiers; };
    auto event = g.Temp(Mouse{p.at-t.field.At<Point>(0x90),p.at,0,0});
    g.Virtual(t.field.id,20,{event});
    if (Current(Inspect()) != t) return;
    Window popup{Read(t.board+0x360)};
    if (popup.Table() != 0x986704 || !popup.Visible()) return;
    ReadCard(g,popup);
    // Run the normal close handler now; otherwise the first press
    // after reading the card would go to the underlying popup.
    g.Method(popup.id,0x71F5F0,{1});
  });
}
}
