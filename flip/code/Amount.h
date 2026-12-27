// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#pragma once
#include "Paint.h"
#include <functional>

namespace flip {
// Picks a number in very large type: how many to recruit, split or trade.
struct Amount {
  std::string title;
  std::string action = "Done"; // what A does
  Paint::Icon picture;
  int least = 0, most = 0, value = 0;
  // What a number means, a line each: the cost, what's left.
  std::function<std::vector<std::string>(int)> describe;
  std::function<void(int)> changed; // tell the game's window at once
  std::function<void(bool taken)> done; // after closing
  std::function<bool()> over;
};
namespace Panels {
void ShowAmount(Amount);
}
}
