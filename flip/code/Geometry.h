// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#pragma once
#include <algorithm>

namespace flip {
struct Point {
  int x = 0, y = 0;
  bool operator==(const Point&) const = default;
  Point operator+(Point p) const { return {x + p.x, y + p.y}; }
  Point operator-(Point p) const { return {x - p.x, y - p.y}; }
};

struct Rect {
  int x = 0, y = 0, w = 0, h = 0;
  bool operator==(const Rect&) const = default;
  int Right() const { return x + w; }
  int Bottom() const { return y + h; }
  Point Center() const { return {x + w / 2, y + h / 2}; }
  bool Contains(Point p) const { return p.x >= x && p.x < Right() && p.y >= y && p.y < Bottom(); }
  Point Clamp(Point p) const {
    if (w <= 0 || h <= 0) return {x, y};
    return {std::clamp(p.x, x, Right() - 1), std::clamp(p.y, y, Bottom() - 1)};
  }
  Rect Clip(Rect to) const {
    int l = std::max(x,to.x), t = std::max(y,to.y);
    return {l, t, std::min(Right(),to.Right())-l, std::min(Bottom(),to.Bottom())-t};
  }
  Rect Inset(int d) const { return {x+d, y+d, w-2*d, h-2*d}; }
};

inline constexpr Rect Display{0, 0, 640, 480};
inline constexpr Rect Frame{0, 0, 800, 600};
}
