// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#include "Counts.h"
#include "View.h"
#include "game/Creature.h"
#include <algorithm>

namespace flip {
using namespace Paint;

// Hangs where the game's own tag does: over the last rows of the portrait
// and the frame under it, short of the next army.
constexpr int Overlap = 8, Height = 20, Padding = 6;

static void PaintPlate(Canvas& plate, int count) {
  auto number = std::to_string(count);
  int width = Width(Type::Read,number)+2*Padding;
  plate.Paint({0,0,width,Height},[&] {
    Plate({0,0,width,Height},5,Color{30,21,12},Colors::Gold);
    Text(Type::Read,{Padding,(Height-LineHeight(Type::Read))/2},number);
  });
}

void Counts::Draw(const std::vector<Target>& targets, int bottom) {
  for (auto& t : targets) {
    int count = game::StackIn(t.window).count;
    if (!count) continue;
    auto [plate,isNew] = plates.try_emplace(count);
    if (isNew) PaintPlate(plate->second,count);
    int width = Width(Type::Read,std::to_string(count))+2*Padding;
    auto under = CurrentView().ToScreen({t.box.Center().x,t.box.Bottom()-Overlap});
    plate->second.MoveTo({under.x-width/2,std::min(under.y,bottom-Height)});
    plate->second.Show();
  }
}
}
