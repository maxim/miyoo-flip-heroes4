// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#include "Shop.h"
#include <cstdlib>

namespace flip {
// The game makes an item's windows in this order: the item, less, more,
// how many, and the price, with some pictures in between.
Ware WareOn(game::Window button) {
  namespace vt = game::vt;
  std::vector<game::Window> parts;
  for (auto w : button.Parent().Children()) {
    if (w == button) parts = {w};
    else if (!parts.empty() && w.Table() != vt::BitmapLayer) parts.push_back(w);
  }
  if (parts.size() < 5 || parts[1].Table() != vt::ShopButton || parts[2].Table() != vt::ShopButton) return {};
  return {parts[1], parts[2], std::atoi(parts[3].Text().c_str()), parts[4].Text()};
}
}
