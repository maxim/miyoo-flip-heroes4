// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#pragma once
#include "game/Screen.h"
#include "game/Picture.h"

namespace flip::game {
struct Spell {
  int index;
  Address id;
  bool enabled;
  std::string name, note, cost, reason;
  Paint::Icon icon;
};

struct Spellbook {
  static constexpr int pageSize = 12;
  Window book;
  int tab, first, count;
  bool combat;
  bool operator==(const Spellbook&) const = default;

  static Spellbook Current(const Scene&);
  std::string Title() const;
  void ReadPage(std::vector<Spell>& entries) const;
  void ChangeTab(int direction) const;
  void Page(int index) const;
  void Describe(Spell) const;
  bool Choose(Guest&,const Spell&) const;
  void Cancel() const;
 private:
  Address Record(int index) const;
  Window Cell(int index, unsigned offset) const;
  Window Icon(Guest&, const Spell&) const;
};
}
