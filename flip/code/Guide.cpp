// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#include "Panel.h"
#include "Battery.h"
#include "Paint.h"

namespace flip::Panels {
using namespace Paint;
static Guide lines;
static Canvas guide;
bool Guiding() { return !lines.empty(); }
void ShowGuide(Guide entries) {
  lines = std::move(entries);
  guide.Drop();
}
void HideGuide() {
  if (Guiding()) { lines.clear(); Changed(); }
}
void DrawGuide() {
  if (!Guiding()) return;
  DimScreen();
  int h = 46 + 27*std::min<int>(15,lines.size());
  guide.Paint({12,(480-h)/2,616,h},[&] {
    Slab({0,0,616,h});
    Text(Type::Label,{178,12},"Tap",Colors::Gold);
    Text(Type::Label,{412,12},"Hold",Colors::Gold);
    DrawCharge({594,12});
    Rule({22,34},572);
    int y = 38;
    for (auto& line : lines) {
      if (y+24 >= h) break;
      int x = 22;
      for (auto b : line.buttons) x += Key({x,y},b)+6;
      if (!line.key.empty()) Key({x,y},line.key);
      Text(Type::Read,{178,y-1},Fit(Type::Read,line.tap,228));
      Text(Type::Read,{412,y-1},Fit(Type::Read,line.hold,188));
      y += 27;
    }
  });
  guide.Show();
}
}
