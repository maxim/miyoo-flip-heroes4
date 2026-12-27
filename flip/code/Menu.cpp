// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#include "Menu.h"
#include "Battery.h"
#include "Panel.h"

namespace flip::Panels {
using namespace Paint;
using enum Button;

class Picker final : public Panel {
 public:
  explicit Picker(Menu model) : menu(std::move(model)) {
    if (menu.tabs.empty()) menu.tabs.emplace_back();
    menu.tab = std::clamp(menu.tab,0,int(menu.tabs.size())-1);
    Index();
  }
  void Press(Button b) override {
    int n = int(entries.size());
    if (b == B && menu.mustChoose) return;
    if (b == B) {
      auto cancelled = menu.cancelled; // Close retires this menu
      Close();
      if (cancelled) cancelled();
      return;
    }
    if (n && menu.change && (b == Left || b == Right || b == A)) {
      if (auto note = menu.change(menu.focus,b == Left ? -1 : 1)) {
        entries[menu.focus]->note = *note;
        canvas.Drop();
        return;
      }
    }
    if (b == L1 || b == R1) {
      int tabs = int(menu.tabs.size());
      int d = b == L1 ? -1 : 1;
      if (tabs == 1) Page(d);
      else {
        menu.tab = (menu.tab+tabs+d)%tabs;
        first = menu.focus = 0;
        Index();
      }
    } else if (IsDirection(b) && n) {
      int d = b == Up || b == Left ? -1 : 1;
      if (!menu.grid || b == Left || b == Right) menu.focus = (menu.focus+n+d)%n;
      else MoveRow(d);
    } else {
      if (b == A && (!n || entries[menu.focus]->dim)) return;
      if (b == X && !n) return;
      if (menu.action) menu.action(b,menu.tab,n ? menu.focus : -1);
      return;
    }
    if (menu.pointed) menu.pointed(menu.focus);
    canvas.Drop();
  }

  void Tick(const Pad&,float) override {
    if (!menu.refresh || !menu.refresh(menu)) return;
    Index();
    canvas.Drop();
  }

  void Repeat(Button b) override {
    if (IsDirection(b) || (menu.tabs.size() == 1 && (b == L1 || b == R1))) Press(b);
  }

  void Redraw() override { canvas.Drop(); }

  bool Over() const override { return menu.over && menu.over(); }

  std::string Inspect() const override {
    if (entries.empty()) return menu.title;
    auto& on = *entries[menu.focus];
    return menu.title+"\n> "+on.name+" "+on.note;
  }

  Guide Help() const override {
    Guide guide{{{Up},"","Choose entry"}};
    if (menu.tabs.size() > 1) guide.push_back({{L1,R1},"","Change tab"});
    else if (int(rows.size()) > shown) guide.push_back({{L1,R1},"","A page up / down"});
    for (auto& [b,label] : Available()) guide.push_back({{b},"",label});
    return guide;
  }

  void Draw() override {
    DimScreen();
    canvas.Paint({12,(Display.h-height)/2,616,height},[this] { DrawMenu(); });
    canvas.Show();
  }

 private:
  static constexpr int tallest = 464, pitch = 39;
  struct Row {
    std::string label;
    int start, count;
  };
  Menu menu;
  Canvas canvas;
  std::vector<MenuEntry*> entries;
  std::vector<Row> rows;
  int first = 0, shown = 1; // rows on the screen
  int height = tallest;
  static constexpr int line = 26; // at the bottom, for an entry's or the menu's
  bool explains = false; // some entry has more to say

  // A heading takes a row but never a press. A short last row must
  // not jump to the wrong section when moving vertically in a grid.
  void Index() {
    entries.clear();
    rows.clear();
    int columns = menu.grid ? 4 : 1;
    for (auto& section : menu.tabs[menu.tab].sections) {
      if (!section.label.empty()) rows.push_back({section.label,0,0});
      int col = 0;
      for (auto& entry : section.entries) {
        if (!col) rows.push_back({{},int(entries.size()),0});
        rows.back().count++;
        entries.push_back(&entry);
        col = (col+1)%columns;
      }
    }
    menu.focus = std::clamp(menu.focus,0,std::max(0,int(entries.size())-1));
    explains = std::any_of(entries.begin(),entries.end(),[](auto* e) { return !e->about.empty(); });

    // A short list leaves the rest of the screen in sight. Tabs keep the
    // size, or the panel would jump about while going through them.
    constexpr int around = 49+52; // the title and the hints
    if (menu.tabs.size() == 1 && !menu.grid)
      height = std::min(tallest,around+pitch*std::max(1,int(rows.size()))+line*(int(!menu.footer.empty())+explains));
  }

  int RowIndex() const {
    for (int i = 0; i < int(rows.size()); ++i)
      if (menu.focus >= rows[i].start && menu.focus < rows[i].start+rows[i].count) return i;
    return 0;
  }
  void MoveRow(int d) {
    int row = RowIndex(), col = menu.focus-rows[row].start;
    int n = int(rows.size());
    do { row = (row+n+d)%n; } while (!rows[row].count);
    menu.focus = rows[row].start+std::min(col,rows[row].count-1);
  }

  // A screenful, stopping at the ends: a wrap would lose the place.
  void Page(int d) {
    if (entries.empty()) return;
    int row = std::clamp(RowIndex()+d*shown,0,int(rows.size())-1);
    if (!rows[row].count) ++row; // a heading has its entries below it
    menu.focus = rows[row].start;
  }

  HintsList Available() const {
    HintsList hints;
    auto& own = menu.tabs[menu.tab].hints;
    for (auto& hint : own.empty() ? menu.hints : own) {
      if (hint.first == A && (entries.empty() || entries[menu.focus]->dim)) continue;
      if (hint.first == X && entries.empty()) continue;
      hints.push_back(hint);
    }
    return hints;
  }
  void DrawCell(Rect r,int index) {
    auto& e = *entries[index];
    bool selected = index == menu.focus;
    if (selected) Plate(r,6,e.dim ? Colors::Muted : Colors::Gold);
    Color color = selected ? Colors::Ink : e.dim ? Colors::Muted : Colors::Text;
    Color sub = selected ? Colors::Ink : Colors::Muted;
    if (menu.grid) {
      if (e.icon) Picture({r.x,r.y+3,r.w,44},e.icon);
      auto s = Fit(Type::Label,e.name,r.w-6);
      Text(Type::Label,{r.Center().x-Width(Type::Label,s)/2,r.y+(e.icon ? 48 : 26)},s,color);
    } else {
      int left = r.x+9;
      if (e.icon) { Picture({left,r.y+2,33,33},e.icon); left += 41; }
      constexpr int least = 218;
      int room = r.Right()-left-30-Width(Type::Read,e.name);
      auto note = Fit(Type::Label,e.note,std::max(least,room));
      int right = r.Right()-10-Width(Type::Label,note);
      Text(Type::Label,{right,r.y+8},note,sub);
      Text(Type::Read,{left,r.y+5},Fit(Type::Read,e.name,right-left-10),color);
    }
  }

  void DrawTabs(int y) {
    int n = int(menu.tabs.size()), shown = std::min(n,4);
    int firstTab = std::clamp(menu.tab-1,0,n-shown);
    Key({22,y},L1);
    Key({558,y},R1);
    int pitch = 484/shown;
    for (int i = 0; i < shown; ++i) {
      auto name = Fit(Type::Label,menu.tabs[firstTab+i].label,pitch-12);
      int x = 66+pitch*i;
      bool selected = firstTab+i == menu.tab;
      if (selected) Plate({x,y,pitch,24},6,Colors::Gold);
      Text(Type::Label,{x+(pitch-Width(Type::Label,name))/2,y+1},name,
           selected ? Colors::Ink : Colors::Text);
    }
  }
  void DrawMenu() {
    Slab({0,0,616,height});
    Text(Type::Title,{24,14},Fit(Type::Title,menu.title,470),Colors::Gold);
    if (menu.battery) DrawCharge({592,17});
    int top = 49;
    if (menu.tabs.size() > 1) { DrawTabs(top); top += 33; }
    Rule({24,top-4},568);
    Hints({24,height-40},Available(),596);
    int bottom = height-46;
    if (!menu.footer.empty()) {
      bottom -= line;
      Text(Type::Label,{24,bottom},Fit(Type::Label,menu.footer,566),Colors::Muted);
    }
    if (explains) {
      bottom -= line;
      Text(Type::Label,{24,bottom},Fit(Type::Label,entries[menu.focus]->about,566));
    }
    if (entries.empty()) {
      Text(Type::Read,{24,top+10},Fit(Type::Read,menu.empty,566),Colors::Muted);
      return;
    }
    if (menu.grid) {
      bottom -= 56;
      const auto& e = *entries[menu.focus];
      Text(Type::Read,{24,bottom},Fit(Type::Read,e.name,566),Colors::Gold);
      Text(Type::Read,{24,bottom+26},Fit(Type::Read,e.note,566));
    }
    int pitch = menu.grid ? 76 : this->pitch;
    shown = (bottom-top)/pitch;
    int row = RowIndex();
    first = std::clamp(first,row-shown+1,row);
    first = std::clamp(first,0,std::max(0,int(rows.size())-shown));
    for (int i = first; i < std::min<int>(first+shown,rows.size()); ++i) {
      auto& line = rows[i];
      int y = top+(i-first)*pitch;
      if (!line.count) Text(Type::Label,{28,y+pitch-29},Fit(Type::Label,line.label,550),Colors::Gold);
      int cell = menu.grid ? 140 : 560;
      for (int j = 0; j < line.count; ++j) DrawCell({24+j*cell,y,cell-3,pitch-2},line.start+j);
    }
    Scroll({589,top,5,shown*pitch-3},first,shown,int(rows.size()));
  }
};

void ShowMenu(Menu menu) { Show(std::make_unique<Picker>(std::move(menu))); }
}
