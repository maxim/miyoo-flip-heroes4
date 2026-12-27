// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#include "Panel.h"
#include "Paint.h"

namespace flip::Panels {
using namespace Paint;
using enum Button;

// Four rows. The highlight wraps around, and shift lasts for one letter.
struct Board final : Panel {
  std::string value;
  size_t limit;
  std::function<void(std::string)> done;
  std::function<void()> cancel;
  Canvas canvas;
  int row = 2, col = 4;
  bool shift = false;

  char Letter(int y,int x) const {
    static const char* keys[]{"1234567890","qwertyuiop","asdfghjkl'","zxcvbnm,.-"};
    char c = keys[y][x];
    bool upper = (value.empty() || value.back() == ' ') != shift;
    return upper && c >= 'a' && c <= 'z' ? c-'a'+'A' : c;
  }

  void Press(Button b) override {
    switch (b) {
      case Up: row = (row+3)%4; break;
      case Down: row = (row+1)%4; break;
      case Left: col = (col+9)%10; break;
      case Right: col = (col+1)%10; break;
      case L1: shift = !shift; break;
      case B:
        if (!value.empty()) {
          auto last = value.size()-1;
          while (last && (value[last]&0xc0) == 0x80) --last;
          value.resize(last);
        }
        break;
      case A: case X:
        if (value.size() < limit) value += b == A ? Letter(row,col) : ' ';
        shift = false;
        break;
      case Y: Close(); if (done) done(value); return;
      case Start: Close(); if (cancel) cancel(); return;
      default: return;
    }
    canvas.Drop();
  }
  void Repeat(Button b) override { if (IsDirection(b) || b == B) Press(b); }
  Guide Help() const override {
    return {{{A},"","Type"},{{B},"","Delete"},{{X},"","Space"},{{L1},"","Shift"},
            {{Y},"","Done"},{{Start},"","Cancel"}};
  }

  void Draw() override {
    DimScreen();
    canvas.Paint({0,140,640,340},[this] {
      Slab({0,0,640,340});
      Plate({23,19,594,36},6,{0,0,0,150},{120,94,48});
      std::string_view tail = value;
      while (Width(Type::Title,tail) > 563) {
        tail.remove_prefix(1);
        while (!tail.empty() && (tail.front()&0xc0)==0x80) tail.remove_prefix(1);
      }
      int w = Text(Type::Title,{35,22},tail);
      Fill({37+w,26,2,22},Colors::Gold);
      for (int y = 0; y < 4; ++y) {
        for (int x = 0; x < 10; ++x) {
          Rect key{23+60*x,65+47*y,54,41};
          bool active = x == col && y == row;
          Plate(key,6,active ? Colors::Gold : Color{66,52,36});
          std::string name(1,Letter(y,x));
          Text(Type::Title,{key.Center().x-Width(Type::Title,name)/2,key.y+6},name,
               active ? Colors::Ink : Colors::Text);
        }
      }
      Row(258,{{A,"Type"},{B,"Delete"},{X,"Space"},{L1,"Shift"}});
      Row(290,{{Y,"Done"},{Start,"Cancel"}});
    });
    canvas.Show();
  }

  static void Row(int y,const HintsList& hints) {
    int w = -22;
    for (auto& [b,s] : hints) w += KeyWidth(b)+7+Width(Type::Read,s)+22;
    int x = (640-w)/2;
    for (auto& [b,s] : hints) {
      x += Key({x,y},b)+7;
      x += Text(Type::Read,{x,y-1},s)+22;
    }
  }
};

void Keyboard(std::string text,std::function<void(std::string)> done,size_t maxBytes,
              std::function<void()> cancel) {
  auto board = std::make_unique<Board>();
  board->value = std::move(text);
  board->limit = maxBytes;
  board->done = std::move(done);
  board->cancel = std::move(cancel);
  Show(std::move(board));
}
}
