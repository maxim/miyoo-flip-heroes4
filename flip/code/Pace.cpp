// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#include "Pace.h"
#include <SDL3/SDL.h>
#include <algorithm>
#include <array>
#include <ctime>
#include <fstream>
#include <sstream>

namespace flip::pace {
static struct {
  uint64_t start, cpu, painting, longest;
  uint64_t shown, showing, longestShow;
  uint64_t timers, late, tooLate; // how many, by how many ms in all, and by more than an interval
  int32_t latest;
  std::array<unsigned,200> paints; // by how many ms they took
} now;

static uint64_t Processor() {
  timespec t;
  clock_gettime(CLOCK_THREAD_CPUTIME_ID,&t);
  return t.tv_sec*1000000000ull + t.tv_nsec;
}

static void Begin() {
  now = {};
  now.start = SDL_GetTicksNS();
  now.cpu = Processor();
}

void Painted(uint64_t ns) {
  now.painting += ns;
  now.longest = std::max(now.longest,ns);
  ++now.paints[std::min<uint64_t>(ns/1000000,now.paints.size()-1)];
}

void Shown(uint64_t ns) {
  ++now.shown;
  now.showing += ns;
  now.longestShow = std::max(now.longestShow,ns);
}

// A timer that's later than its whole interval isn't run again for what it missed.
// Walks and flights go further then, but other animations fall behind.
void Ran(int32_t late,int32_t interval) {
  ++now.timers;
  now.late += late;
  now.tooLate += late > interval;
  now.latest = std::max(now.latest,late);
}

static std::string Speed() {
  const std::string folder = "/sys/devices/system/cpu/cpufreq/policy0/";
  int khz;
  std::string governor;
  if (!(std::ifstream(folder+"scaling_cur_freq") >> khz)) return {};
  std::ifstream(folder+"scaling_governor") >> governor;
  return ", processor at "+std::to_string(khz/1000)+" MHz, "+governor;
}

std::string Report() {
  unsigned count = 0;
  for (auto n : now.paints) count += n;
  size_t most = 0; // of the time, a paint takes less than this many ms
  for (unsigned seen = 0; most < now.paints.size() && seen < .9*count;) seen += now.paints[most++];

  double ns = std::max<uint64_t>(SDL_GetTicksNS()-now.start,1), seconds = ns/1e9;
  double timers = std::max<uint64_t>(now.timers,1);
  std::ostringstream out;
  out.precision(1);
  out << std::fixed << seconds << " s, " << now.shown/seconds << " pictures shown and " << count/seconds
      << " painted a second. A paint took " << now.painting/1e6/std::max(count,1u) << " ms, 9 of 10 less than "
      << most << ", the longest " << now.longest/1e6 << ". Showing one took "
      << now.showing/1e6/std::max<uint64_t>(now.shown,1) << " ms, the longest " << now.longestShow/1e6
      << ". The game's timers ran " << now.late/timers << " ms late, " << 100*now.tooLate/timers
      << "% of them by more than their interval, the worst by " << now.latest << " ms. Game busy "
      << int(100*(Processor()-now.cpu)/ns) << "% of the time" << Speed();
  Begin();
  return out.str();
}

void Watch(bool battle) {
  static bool before;
  if (battle == before) return;
  before = battle;
  if (battle) Begin();
  else SDL_Log("Flip: battle: %s",Report().c_str());
}
}
