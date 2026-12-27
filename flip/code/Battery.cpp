// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#include "Battery.h"
#include "Paint.h"
#include <cstdlib>
#include <dirent.h>
#include <fstream>

namespace flip {
static Battery battery;
const Battery& Charge() { return battery; }

// USB/AC online counts even when the battery doesn't report Charging.
// A computer may have no battery, so FLIP_POWER_SUPPLY can name a folder
// with a pretend one.
static Battery Read() {
  const char* pretend = std::getenv("FLIP_POWER_SUPPLY");
  const std::string root = pretend ? pretend : "/sys/class/power_supply/";
  DIR* folder = opendir(root.c_str());
  if (!folder) return {};

  Battery now;
  while (auto entry = readdir(folder)) {
    if (entry->d_name[0] == '.') continue;
    auto path = root+"/"+entry->d_name+"/";
    int n;
    if (std::ifstream(path+"capacity") >> n) {
      std::string status;
      std::ifstream(path+"status") >> status;
      now.charging |= status == "Charging" || status == "Full";
      if (n >= 0 && (now.percent < 0 || n < now.percent)) now.percent = std::min(n,100);
    } else if (std::ifstream(path+"online") >> n) now.charging |= n > 0;
  }
  closedir(folder);
  return now;
}

bool UpdateCharge(uint64_t now) {
  constexpr uint64_t pause = 10000;
  static uint64_t next;
  if (now < next) return false;
  next = now+pause;
  auto before = battery;
  battery = Read();
  return battery != before;
}

void DrawCharge(Point right) {
  using namespace Paint;
  if (battery.percent < 0) return;
  auto color = battery.charging ? Colors::Good : battery.Low() ? Colors::Fair : Colors::Text;
  auto label = std::to_string(battery.percent)+"%";
  int x = right.x-Width(Type::Label,label);
  Text(Type::Label,{x,right.y},label,color);

  x -= 32;
  Rect body{x,right.y+5,22,12};
  Fill(body,color);
  Fill({body.x+2,body.y+2,body.w-4,body.h-4},{18,14,10});
  Fill({body.x+3,body.y+3,std::max(1,(body.w-6)*battery.percent/100),body.h-6},color);
  Fill({body.Right(),body.y+3,3,body.h-6},color);
}
}
