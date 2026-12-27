// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#pragma once
#include "Paint.h"
#include <optional>

namespace flip {
struct MenuEntry {
  std::string name, note;
  Paint::Icon icon;
  bool dim = false;
  std::string about; // a line at the bottom while it's highlighted
};
struct MenuSection {
  std::string label;
  std::vector<MenuEntry> entries;
};
struct MenuTab {
  std::string label;
  std::vector<MenuSection> sections;
  Paint::HintsList hints; // instead of the menu's
};
struct Menu {
  std::string title;
  std::vector<MenuTab> tabs;
  bool grid = false;
  int tab = 0, focus = 0;
  std::string empty = "Nothing here", footer;
  bool mustChoose = false; // B does nothing
  bool battery = false; // shows its charge beside the title
  Paint::HintsList hints{{Button::A,"Choose"},{Button::B,"Back"}};
  // Entry index is flat within the current tab. A is blocked on dim
  // entries, X still works. Close explicitly if the choice ends the menu.
  std::function<void(Button,int tab,int entry)> action;
  // For entries that are settings: left, right and A step through the
  // answers. Gives the new note, or nothing for an ordinary entry.
  std::function<std::optional<std::string>(int entry,int direction)> change;
  // For entries that change what the rest says: where the highlight went,
  // and then the new contents, once there are any. Asked every tick.
  std::function<void(int entry)> pointed;
  std::function<bool(Menu&)> refresh;
  std::function<void()> cancelled; // B, after closing
  std::function<bool()> over; // closes by itself once true
};
namespace Panels {
void ShowMenu(Menu menu);
}
}
