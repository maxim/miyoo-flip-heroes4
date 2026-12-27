// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#include "game/Screen.h"

namespace flip::game {
const char* Name(Screen s) {
  switch (s) {
    case Screen::Loading: return "loading";
    case Screen::Movie: return "movie";
    case Screen::MainMenu: return "menu";
    case Screen::Map: return "map";
    case Screen::AI: return "ai";
    case Screen::Battle: return "battle";
    case Screen::Town: return "town";
    case Screen::Dialog: return "dialog";
  }
  return "?";
}

static void Foreground(Scene& s, Window w) {
  switch (w.Table()) {
    case vt::Mouse: case vt::Balloon: case vt::Drag: return;
    case vt::Cinematic: case vt::Bink: s.screen = Screen::Movie; break;
    case vt::Progress: s.screen = Screen::Loading; break;
    case vt::MainMenu: s.screen = Screen::MainMenu; break;
    case vt::Adventure: s.adventure = w; s.screen = Screen::Map; break;
    case vt::Map: s.map = w; return;
    case vt::AIProgress: s.screen = Screen::AI; break;
    case vt::Combat: s.battle = w; s.screen = Screen::Battle; break;
    case vt::Town: s.town = w; s.screen = Screen::Town; break;
    default: s.screen = Screen::Dialog;
  }
  s.front = w;
}

Scene Inspect() {
  Scene s;
  auto top = Top();
  // The paint tree changes before modal input is transferred, notably
  // while loading a save. Respect the last visible sibling, not focus.
  for (Window w : top.Children()) {
    Foreground(s, w);
    if (w != s.adventure) continue;
    for (Window child : w.Children()) {
      auto type = child.Table();
      if (type == vt::BitmapLayer || type == vt::Button) continue;
      Foreground(s, child);
    }
  }

  auto modal = Modal();
  if (modal && modal != top && modal.Visible()) {
    // E.g. a spellbook may sit inside the combat or town window.
    Window w = modal;
    for (int depth = 0; w && w != s.front && depth < 32; ++depth) {
      auto parent = w.Parent();
      if (parent == s.front) { Foreground(s, modal); break; }
      if (!parent || parent == w || parent == top) break;
      w = parent;
      if (w == modal) break;
    }
  }
  if (s.battle) {
    Window battlefield{s.battle.At(0x104)};
    Window field{battlefield.At(0x524)};
    if (field.Table() == vt::Battlefield) s.field = field;
  }
  if (s.OnMap() && !s.map) s.screen = Screen::Loading;
  return s;
}
}
