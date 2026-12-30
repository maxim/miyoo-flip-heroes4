// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#pragma once
#include "Geometry.h"
#include "Layer.h"
#include <functional>
#include <memory>
#include <string_view>

namespace flip::Paint {
struct Color { uint8_t r,g,b,a=255; };
namespace Colors {
constexpr Color Text{238,228,204}, Muted{172,157,128}, Gold{226,184,94};
constexpr Color Ink{36,24,12}, Shade{18,14,10,205}, Clear{0,0,0,0};
constexpr Color Good{112,200,92}, Fair{238,190,62}, Poor{230,74,52};
}

enum class Type { Label, Read, Title, Huge }; // Huge is for a single number
int LineHeight(Type);
int Width(Type, std::string_view);
std::vector<std::string> Wrap(Type, std::string_view, int width);
std::string Fit(Type, std::string_view, int width);
int Text(Type, Point, std::string_view, Color color = Colors::Text);
void Fill(Rect, Color);
void Plate(Rect, int radius, Color fill, Color border = Colors::Clear);
Rect Slab(Rect);
void Rule(Point, int width);
void Scroll(Rect, int first, int shown, int total);
int KeyWidth(Button);
int Key(Point, Button);
int Key(Point, std::string_view);
using HintsList = std::vector<std::pair<Button,std::string>>;
void Hints(Point, const HintsList&, int right = 620);

struct Image {
  int w = 0, h = 0;
  std::vector<uint32_t> pixels; // ARGB8888
};
using Icon = std::shared_ptr<const Image>;
void Picture(Rect, const Icon&); // fit preserving aspect, bilinear

// Paint in local coordinates, Show on every present. No CPU drawing or
// upload until invalidated. MoveTo is for the next Show, and asks for no
// other present: that would never end when it's called on each one.
class Canvas {
 public:
  Canvas();
  ~Canvas();
  Canvas(const Canvas&) = delete;
  void Paint(Rect, const std::function<void()>&);
  void Drop();
  void MoveTo(Point);
  void Show(uint8_t opacity = 255);
 private:
  struct Buffer;
  std::unique_ptr<Buffer> buffer;
};
void DimScreen();
void Highlight(Rect); // a gold frame just outside it, drawn directly: call in Draw()
void Pixel(Point, Color, int coverage = 255);
}
