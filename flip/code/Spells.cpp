// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#include "Spells.h"
#include "Input.h"
#include "Panel.h"
#include "View.h"
#include "game/Combat.h"
#include "game/Spellbook.h"
#include <SDL3/SDL.h>
#include <map>
#include <sstream>

namespace flip {
using namespace Paint;
using enum Button;

void OpenSpells() {
  auto s = game::Inspect();
  if (s.screen == game::Screen::Map) return Input::Tap(SDL_SCANCODE_C);
  game::combat::Press(game::combat::Current(s),game::combat::Command::Book);
}

// The game owns the book, including filters, item variants and selection.
// Draw over it rather than opening a second spellbook at a different time.
class Spells final : public Layer {
 public:
  const char* Name() const override { return "spells"; }
  bool Active() const override { return bool(game::Spellbook::Current(game::Here()).book); }
  void Leave() override {
    HidePointer();
    if (game::Here().front != model.book) model = {};
  }
  void Tick(const Pad&,float) override;
  void Press(Button) override;
  void Repeat(Button b) override { if (IsDirection(b)) Press(b); }
  void Draw() override;
  std::string Inspect() const override;
  Guide Help() const override {
    return {{{Up},"","Choose spell"},{{A},"","Use spell or item"},
            {{B},"","Close"},{{X},"","Read description"},{{L1,R1},"","Change tab"},
            {{L2,R2},"","Previous / next page"}};
  }

 private:
  static constexpr int columns = 3, rows = 3;
  game::Spellbook model{};
  std::vector<game::Spell> spells;
  std::map<game::Address,int> used;
  Canvas canvas;
  int focus = 0;
  bool capture = false, ready = false, choosing = false;
  uint64_t settle = 0;
  void DrawGrid();
  void Cell(const game::Spell&,int index,Rect);
};

void Spells::Tick(const Pad&,float) {
  HidePointer();
  auto now = game::Spellbook::Current(game::Here());
  if (now == model) {
    if (settle && SDL_GetTicks() >= settle) {
      settle = 0;
      capture = true;
      Changed();
    }
    return;
  }
  // Native descriptions and selections can turn to an earlier page.
  // The visible grid already has every page.
  auto page = model;
  page.first = now.first;
  if (ready && now == page) {
    model = now;
    return;
  }
  bool next = !ready && now == page && int(spells.size()) == now.first;
  model = now;
  if (!next) {
    spells.clear();
    focus = 0;
  }
  ready = false;
  capture = false;
  // A tab can change between paint and present. Allow the dirty icon
  // children to repaint before reading the game's offscreen bitmap.
  settle = SDL_GetTicks()+65;
  if (!next && model.first) {
    settle = 0;
    model.Page(0);
  }
  canvas.Drop();
}

void Spells::Press(Button b) {
  if (choosing) return;
  if (b == B) return model.Cancel();
  if (!ready) return;
  if (b == L1 || b == R1) return model.ChangeTab(b == L1 ? -1 : 1);
  int n = int(spells.size());
  if (!n) return;
  auto& spell = spells[focus];
  if (b == X || (b == A && !spell.enabled)) return model.Describe(spell);
  if (b == A) {
    choosing = true;
    return game::Order([this,book=model,spell](game::Guest& g) {
      if (&ActiveLayer() == this && book.Choose(g,spell)) ++used[spell.id];
      choosing = false;
    });
  }
  if (b == L2 || b == R2)
    focus = std::clamp(focus+(b == L2 ? -1 : 1)*rows*columns,0,n-1);
  else if (!IsDirection(b)) return;
  else if (b == Left || b == Right) focus = (focus+n+(b == Left ? -1 : 1))%n;
  else {
    int height = (n+columns-1)/columns;
    int row = (focus/columns+height+(b == Up ? -1 : 1))%height;
    focus = std::min(row*columns+focus%columns,n-1);
  }
  canvas.Drop();
}

void Spells::Draw() {
  // Take one snapshot per row, after the game has painted that page.
  // No guest call from here: paging itself runs through Order.
  if (capture && model == game::Spellbook::Current(game::Here())) {
    capture = false;
    model.ReadPage(spells);
    if (int(spells.size()) < model.count) model.Page(int(spells.size()));
    else {
      std::stable_sort(spells.begin(),spells.end(),[this](const auto& a,const auto& b) {
        if (a.enabled != b.enabled) return a.enabled;
        return used[a.id] > used[b.id];
      });
      ready = true;
    }
    canvas.Drop();
  }
  DimScreen();
  canvas.Paint({12,8,616,464},[this]{ DrawGrid(); });
  canvas.Show();
}

void Spells::Cell(const game::Spell& s,int index,Rect r) {
  bool selected = index == focus;
  auto ink = selected ? Colors::Ink : s.enabled ? Colors::Text : Colors::Muted;
  if (selected) Plate(r,7,s.enabled ? Colors::Gold : Colors::Muted);
  constexpr int size = 46;
  Rect icon{r.x+5,r.Center().y-size/2,size,size};
  Picture(icon,s.icon);
  if (!s.enabled) Fill(icon,Colors::Shade);

  // Beside it, the name in as many as two lines, and the cost. The longest
  // word, "Enchantments", just fits.
  constexpr int gap = 6, line = 23;
  int x = icon.Right()+gap, room = r.Right()-x;
  auto lines = Wrap(Type::Read,s.name,room);
  if (lines.size() > 2) lines.resize(2);
  lines.push_back(s.cost);
  int y = r.Center().y-line*int(lines.size())/2;
  for (auto& text : lines) {
    Text(Type::Read,{x,y},Fit(Type::Read,text,room),ink);
    y += line;
  }
}

void Spells::DrawGrid() {
  Slab({0,0,616,464});
  auto heading = model.Title();
  Key({24,18},L1);
  Key({553,18},R1);
  Text(Type::Title,{308-Width(Type::Title,heading)/2,15},heading,Colors::Gold);
  Rule({24,53},568);
  if (!ready || spells.empty()) {
    Text(Type::Read,{26,76},ready ? "No spells in this tab" : "Opening book…");
    Hints({24,420},{{B,"Close"}});
    return;
  }

  int first = std::max(0,focus/columns-rows+1);
  for (int i=0; i<rows*columns; ++i) {
    int index = first*columns+i;
    if (index >= int(spells.size())) break;
    Cell(spells[index],index,{24+i%columns*188,63+i/columns*88,184,85});
  }
  Scroll({590,64,5,258},first,rows,(int(spells.size())+columns-1)/columns);
  if (spells.size() > rows*columns) {
    Key({449,420},L2);
    Key({489,420},R2);
    Text(Type::Read,{532,419},"Page");
  }
  Rule({24,333},568);
  auto& s = spells[focus];
  Text(Type::Read,{24,344},Fit(Type::Read,s.name+"  ·  "+s.cost,566),Colors::Gold);
  Text(Type::Read,{24,370},Fit(Type::Read,s.enabled ? s.note : s.reason,566));
  Hints({24,420},{{A,s.enabled ? "Use" : "Why?"},{X,"Description"},{B,"Close"}});
}

std::string Spells::Inspect() const {
  std::ostringstream out;
  out << model.Title() << " ready=" << ready << " count=" << spells.size();
  for (int i=0; i<int(spells.size()); ++i)
    out << "\n" << (i == focus ? "> " : "  ") << spells[i].name << " " << spells[i].cost
        << (spells[i].enabled ? "" : " disabled");
  return out.str();
}

Layer& SpellLayer() { static Spells layer; return layer; }
}
