// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#include "Power.h"
#include "Place.h"
#include "game/Screen.h"

#include <cerrno>
#include <csignal>
#include <cstdio>

namespace flip {

// The sleep marker alone mustn't interrupt a walk or a decision. spruce
// writes its PID here when it wakes the Flip just to power it off.
bool PoweringOff() {
  auto file = fopen("/tmp/save_poweroff.lock/pid", "r");
  if (!file) return false;
  int pid = 0;
  if (fscanf(file, "%d", &pid) != 1) pid = 0;
  fclose(file);
  return pid > 0 && (kill(pid, 0) == 0 || errno != ESRCH);
}

void PollPower(uint64_t now) {
  static bool started = false;
  const auto& scene = game::Here();
  if (!started && scene.screen == game::Screen::MainMenu) {
    started = true;
    game::Order(ReopenPlace);
  }

  static uint64_t next = 0;
  if (now < next) return;
  next = now + 60;
  // Keep polling a cancellation even if the last window has just gone
  // away. Never carry a failed request into a different game.
  if (!PoweringOff()) RequestPlace(0);
  else if (scene.adventure || scene.battle) RequestPlace(now);
}

}  // namespace flip
