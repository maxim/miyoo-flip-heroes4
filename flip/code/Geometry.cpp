// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#include "View.h"

namespace flip {
// Map pixel centres. ToGame(ToScreen(p)) is exact in the unscaled
// and enlarged views; in fit mode some guest pixels share a pixel.
static int Scale(int v, int src, int dst) {
  int scaled = (2*v+1)*dst;
  return scaled >= 0 ? scaled/(2*src) : -1-((-1-scaled)/(2*src));
}
Point View::ToScreen(Point p) const {
  return {Scale(p.x-source.x, source.w, Display.w), Scale(p.y-source.y, source.h, Display.h)};
}
Point View::ToGame(Point p) const {
  return {source.x+Scale(p.x, Display.w, source.w), source.y+Scale(p.y, Display.h, source.h)};
}
int View::Zoomed(int n) const { return (2*n*Display.w+source.w)/(2*source.w); }

namespace view {
Rect MapSize(int step) {
  constexpr Rect sizes[]{{80,60,640,480}, {187,140,427,320}, {240,180,320,240}};
  return sizes[std::clamp(step,0,2)];
}
Rect Crop(Rect bounds, int step, Point focus) {
  if (step <= 0) return bounds;
  Rect box = MapSize(step-1);
  box.w = std::min(box.w, bounds.w);
  box.h = std::min(box.h, bounds.h);
  box.x = std::clamp(focus.x-box.w/2, bounds.x, bounds.Right()-box.w);
  box.y = std::clamp(focus.y-box.h/2, bounds.y, bounds.Bottom()-box.h);
  return box;
}
}
}
