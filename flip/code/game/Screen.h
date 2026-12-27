// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#pragma once
#include "game/Window.h"

namespace flip::game {
enum class Screen { Loading, Movie, MainMenu, Map, AI, Battle, Town, Dialog };
const char* Name(Screen);

struct Scene {
  Screen screen = Screen::Loading;
  Window front, adventure, map, battle, field, town;
  Window Dialog() const { return screen == Screen::Dialog ? front : Window{}; }
  bool OnMap() const { return screen == Screen::Map || screen == Screen::AI; }
  bool operator==(const Scene&) const = default;
};

Scene Inspect(); // fresh snapshot, including hidden-by-dialog parents
const Scene& Here(); // current input pass
void Layout(recomp::Ctx&);
Point MapOrigin(Window map); // world pixels of top left
void ScrollTo(Guest&, Window map, Point world);
}
