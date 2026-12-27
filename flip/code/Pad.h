// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#pragma once
#include "Layer.h"

namespace flip {
Pad ReadPad(uint64_t now);
enum class Action { None, Press, Tap, Hold, Repeat, Release };

// A layer change cancels ownership but does not manufacture another press.
class Held {
 public:
  void Cancel() { owned = false; }
  Action Update(bool down, uint64_t now) {
    if (!down) {
      bool report = owned;
      wasDown = owned = false;
      if (report) return held ? Action::Release : Action::Tap;
    } else if (!wasDown) {
      held = false;
      wasDown = owned = true;
      since = now;
      repeat = now + 320;
      return Action::Press;
    } else if (owned && !held && now-since >= 240) {
      held = true;
      return Action::Hold;
    } else if (owned && now >= repeat) {
      repeat = now + 90;
      return Action::Repeat;
    }
    return Action::None;
  }
 private:
  uint64_t since = 0, repeat = 0;
  bool held = false, wasDown = false, owned = false;
};
}
