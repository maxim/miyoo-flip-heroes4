// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#include "Caption.h"

namespace flip {
using namespace Paint;

static constexpr int height = 38, gap = 16, bottom = Display.h-height;

static int Wide(const HintsList& hints) {
  int width = 0;
  for (auto& [button,label] : hints) width += gap+KeyWidth(button)+6+Width(Type::Label,label);
  return width;
}

void Caption::Say(std::string text, HintsList buttons) {
  if (text == name && buttons == hints) return;
  name = std::move(text);
  hints = std::move(buttons);
  canvas.Drop();
}

int Caption::Above(Rect highlight) {
  bool covers = highlight.w && highlight.Bottom() > bottom-6;
  return covers ? Display.h : bottom;
}

void Caption::Draw(Rect highlight) {
  if (name.empty() && hints.empty()) return;
  bool covers = Above(highlight) > bottom;
  canvas.Paint({0,covers ? 0 : bottom,Display.w,height},[this] {
    Plate({0,0,Display.w,height},0,{18,14,10,235});

    // A long name matters more than the last hint, which is the least useful.
    auto shown = hints;
    constexpr int room = Display.w-24;
    while (shown.size() > 1 && Wide(shown)+Width(Type::Title,name) > room) shown.pop_back();

    int hintsWidth = Wide(shown);
    auto type = Width(Type::Title,name)+hintsWidth <= room ? Type::Title : Type::Read;
    auto text = Fit(type,name,room-hintsWidth);
    Text(type,{12,(height-LineHeight(type))/2},text,Colors::Gold);

    int x = Display.w-12-hintsWidth;
    for (auto& [button,label] : shown) {
      x += gap;
      x += Key({x,7},button)+6;
      x += Text(Type::Label,{x,8},label);
    }
  });
  canvas.MoveTo({0,covers ? 0 : bottom});
  canvas.Show();
}

void Load::Take(Icon picture) {
  icon = std::move(picture);
  canvas.Drop();
}

void Load::Draw(Rect highlight) {
  constexpr int size = 64;
  int x = std::clamp(highlight.x+highlight.w/2,0,Display.w-size);
  int y = highlight.y-size-6;
  if (y < 0) y = highlight.Bottom()+6;
  canvas.Paint({x,y,size,size},[this] {
    Plate({0,0,size,size},9,{18,14,10,235},Colors::Gold);
    Picture({4,4,size-8,size-8},icon);
  });
  canvas.MoveTo({x,y});
  canvas.Show();
}
}
