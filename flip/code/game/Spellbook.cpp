// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#include "game/Spellbook.h"
#include "Input.h"
#include "Hud.h"
#include "Panel.h"

namespace flip::game {
static constexpr Address page = 0x86E5F0, details = 0x86F7B0, cycle = 0x86AC70;
static constexpr unsigned stride = 0x1C;

Spellbook Spellbook::Current(const Scene& s) {
  auto w = s.Dialog();
  if (w.Table() != 0x9952C0 || w != Modal()) return {};
  auto length = w.At(0x290)-w.At(0x28C);
  if (length%stride || length > stride*512) return {};
  return {w,w.At<int>(0x380),w.At<int>(0xE4),int(length/stride),bool(s.battle)};
}

std::string Spellbook::Title() const {
  // The same filters as the original Page Up / Page Down keys.
  static constexpr const char* tabs[] = {
    "Damage","Curses","Blessings","Summoning","All","Adventure","Combat","Items"
  };
  std::string name = tab >= 0 && tab < 8 ? tabs[tab] : "Spells";
  for (auto child : book.Children()) {
    if (child.Bounds().y < 530) continue;
    for (auto label : child.Children()) {
      auto points = label.Text();
      if (!points.empty()) return name+"  ·  "+points+" spell points";
    }
  }
  return name;
}

Address Spellbook::Record(int index) const {
  return index >= 0 && index < count ? book.At(0x28C)+index*stride : 0;
}

Window Spellbook::Cell(int index,unsigned offset) const {
  if (index < first || index >= first+pageSize) return {};
  return {book.At(0x12C+stride*(index-first)+offset)};
}

void Spellbook::ReadPage(std::vector<Spell>& entries) const {
  for (int i=first; i<std::min(first+pageSize,count); ++i) {
    auto button = Cell(i,0);
    auto name = Cell(i,0x10).Text();
    auto note = name.find('\n');
    std::string extra;
    if (note != std::string::npos) {
      extra = name.substr(note+1);
      name.resize(note);
    }
    auto id = Read(Record(i)+0x10);
    // Spellbook tabs include the other mode's spells for reference.
    // The row's disabled bit alone only checks available points.
    auto flags = id < 188 ? Read(0xAC75D0+id*0x88+0x3C) : 0;
    std::string reason;
    if (flags && !(flags & (combat ? 0x800 : 1)))
      reason = combat ? "Adventure map only" : "Battle only";
    else if (!button.Enabled()) reason = "Not enough spell points";
    entries.push_back({i,id,reason.empty(),name,extra,Cell(i,0x14).Text(),
                       reason,Snapshot(button.Bounds())});
  }
}

void Spellbook::ChangeTab(int direction) const {
  Order([self=*this,direction](Guest& g) {
    if (Current(Inspect()) == self) g.Method(self.book.id,cycle,{direction < 0});
  });
}

void Spellbook::Page(int index) const {
  Order([self=*this,index](Guest& g) {
    if (Current(Inspect()) == self && self.Record(index))
      g.Method(self.book.id,page,{Address(index)});
  });
}

Window Spellbook::Icon(Guest& g,const Spell& spell) const {
  if (Current(Inspect()) != *this || !Record(spell.index) || Read(Record(spell.index)+0x10) != spell.id)
    return {};
  int start = spell.index/pageSize*pageSize;
  if (start != first) g.Method(book.id,page,{Address(start)});
  auto now = Current(Inspect());
  if (now.book != book || now.tab != tab || now.first != start) return {};
  auto label = now.Cell(spell.index,0x10).Text();
  if (label.substr(0,label.find('\n')) != spell.name) return {};
  return now.Cell(spell.index,0);
}

static void Collect(Window w,std::string& text,int depth) {
  if (!depth) return;
  for (auto child : w.Children()) {
    auto line = child.Text();
    if (!line.empty()) {
      // The original breaks lines to fit a narrow facing page.
      std::replace(line.begin(),line.end(),'\n',' ');
      text += (text.empty() ? "" : "\n\n")+line;
    }
    Collect(child,text,depth-1);
  }
}

void Spellbook::Describe(Spell spell) const {
  Order([self=*this,spell](Guest& g) {
    auto button = self.Icon(g,spell);
    if (!button) return;
    // The game's ? callback fills both facing pages, including the
    // caster-dependent quantities. Read just the one the player asked for.
    g.Method(self.book.id,details,{0,Address(spell.index)});
    if (Modal() != self.book) return;
    Window side{self.book.At(spell.index%2 ? 0xE0 : 0xDC)};
    std::string text;
    Collect(side,text,4);
    g.Method(self.book.id,page,{Address(self.first)});
    if (!spell.enabled) text = spell.reason+"\n\n"+text;
    Panels::TextPage(spell.name,text.empty() ? spell.cost : text);
  });
}

bool Spellbook::Choose(Guest& g,const Spell& spell) const {
  auto button = Icon(g,spell);
  if (button.Table() != vt::Button || !button.Enabled()) return false;
  auto at = button.Bounds().Center();
  auto hit = Hit(g,at);
  for (int i=0; hit && hit != button && i<4; ++i) hit = hit.Parent();
  if (hit != button) {
    Hud::Toast("Spell unavailable");
    return false;
  }
  // Page and tab changes rebind the callback at +CC. Keep the real
  // row's down and up together, including for potions and scrolls.
  auto callback = button.At(0xCC);
  auto page = Current(Inspect());
  if (!callback || button.At<uint8_t>(0x138)) return false;
  g.Virtual(button.id,9,{0});
  if (Current(Inspect()) != page || button.At(0xCC) != callback ||
      !button.Enabled() || !button.At<uint8_t>(0x138)) return false;
  g.Virtual(button.id,10,{0});
  return true;
}

void Spellbook::Cancel() const {
  Order([self=*this](Guest& g) {
    if (Current(Inspect()) != self) return;
    // Escape is not bound in this book. The check mark at the bottom
    // right closes it without selecting an entry.
    for (auto child : self.book.Children()) {
      auto at = child.Bounds().Center();
      if (child.Table() == vt::Button && at.y > 540 && at.x > 600) {
        auto hit = Hit(g,at);
        if (hit == child || hit.Parent() == child) Input::Click(at);
        return;
      }
    }
  });
}
}
