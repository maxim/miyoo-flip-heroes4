// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#include "Status.h"
#include "game/Screen.h"
#include "Layer.h"
#include "Hud.h"
#include "Pace.h"
#include "Panel.h"
#include "View.h"
#include <ostream>

namespace flip {
bool Status(const std::string& command, std::ostream& out) {
  auto& s = game::Here();
  if (command == "where") {
    out << game::Name(s.screen) << " " << s.front.Class() << " 0x" << std::hex << s.front.id
        << " modal=0x" << game::Modal().id << " focus=0x" << game::Focus().id << std::dec;
  } else if (command == "layer") {
    auto& layer = ActiveLayer();
    out << layer.Name() << " guide=" << Panels::Guiding() << " " << layer.Inspect();
  } else if (command == "strip") {
    out << Hud::Strip();
  } else if (command == "view") {
    auto v = CurrentView();
    auto p = Pointer();
    auto r = v.source;
    out << r.x << " " << r.y << " " << r.w << " " << r.h << " step=" << v.step
        << " pointer=" << p.x << "," << p.y << " visible=" << ShowingPointer();
  } else if (command == "pad") {
    auto& pad = Buttons();
    for (size_t i = 0; i < ButtonCount; ++i) if (pad.down[i]) out << Label(Button(i)) << " ";
    out << "left=" << pad.left.x << "," << pad.left.y << " right=" << pad.right.x << "," << pad.right.y;
  } else if (command == "pace") {
    out << pace::Report();
  } else return false;
  out << '\n';
  return true;
}
}
