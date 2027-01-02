// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#pragma once
#include "Geometry.h"
#include "game/Window.h"

namespace flip {
struct View {
  Rect source = Frame;
  int step = 0;
  bool operator==(const View&) const = default;
  Point ToScreen(Point p) const;
  Point ToGame(Point p) const;
  int Zoomed(int gamePixels) const; // how many of the screen's they take
};

const View& CurrentView(); // displayed guest pixels, not tiles
void Follow(Point game);
void Zoom(int direction, Point game);
void SetZoom(int step, Point game);
void PlacePointer(Point game, bool show = true);
Point Pointer();
bool ShowingPointer();
void HidePointer();
// Whether the game has drawn this window, so its pixels can be copied.
bool Painted(game::Window);

namespace view {
Rect MapSize(int step);
Rect Crop(Rect bounds, int step, Point focus);
}
}
