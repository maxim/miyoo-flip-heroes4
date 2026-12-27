// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#include "Input.h"
#include "Paint.h"
#include "View.h"
#include "game/Screen.h"
#include "game/Picture.h"

namespace flip {
using namespace Paint;

// Keep the animated picture and commanders. The native rows of fallen
// stacks have only 14 display pixels between portraits, so lay out
// those two groups ourselves using the game's own portrait pixels.
class Results final : public Layer {
 public:
  const char* Name() const override { return "results"; }
  bool Active() const override {
    auto w = game::Here().Dialog();
    return w.Table() == 0x98686C && w == game::Modal();
  }
  void Press(Button b) override {
    if ((b == Button::A || b == Button::B) && Active()) Input::Tap(SDL_SCANCODE_RETURN);
  }
  void Tick(const Pad&,float) override { HidePointer(); }
  void Leave() override { labels.Drop(); details.clear(); }
  std::string Inspect() const override { return details; }
  void Draw() override {
    auto dialog = game::Here().Dialog();
    // Quick combat can switch straight from the cropped map. Do not
    // cache positions or portraits from that last adventure frame.
    if (!Painted(dialog)) return;
    labels.Paint(Display,[&] {
      details.clear();
      Fill({0,284,640,196},Colors::Ink);
      Rule({12,284},616);
      Fill({319,296,2,143},Colors::Muted);
      for (auto child : dialog.Children()) {
        if (child.Table() == game::vt::Text) Caption(child);
        else if (child.Bounds().y >= 390) Losses(child);
      }
      Hints({16,449},{{Button::A,"Continue"}});
    });
    labels.Show();
  }
 private:
  Canvas labels;
  std::string details;
  static void Center(int x,int y,const std::string& text,int width,Color ink) {
    auto label = Fit(Type::Read,text,width-12);
    Plate({x-width/2,y,width,28},7,Colors::Ink);
    Text(Type::Read,{x-Width(Type::Read,label)/2,y+1},label,ink);
  }
  static void Caption(game::Window child) {
    auto r = child.Bounds();
    auto p = View{}.ToScreen(r.Center());
    auto text = child.Text();
    if (r.y < 40) return Center(320,3,text,246,Colors::Gold);
    if (r.y < 150) {
      auto lines = Wrap(Type::Read,text,550);
      Plate({28,33,584,87},9,Colors::Ink);
      int y = 76-13*int(lines.size());
      for (auto& line : lines) {
        Text(Type::Read,{320-Width(Type::Read,line)/2,y},line);
        y += 26;
      }
      return;
    }
    if (r.y < 350) Center(p.x,p.y-14,text,150,Colors::Gold);
    else Center(p.x < 320 ? 160 : 480,286,text,290,Colors::Gold);
  }
  void Losses(game::Window group) {
    std::vector<game::Window> fallen;
    for (auto button : group.Children())
      if (button.Table() == game::vt::Toggle) fallen.push_back(button);
    int middle = group.Bounds().Center().x < 400 ? 160 : 480;
    int n = int(fallen.size());
    if (!n) return;
    int row = n <= 4 ? n : (n+1)/2;
    for (int i=0; i<n; ++i) {
      auto button = fallen[i];
      int columns = i < row ? row : n-row;
      int x = middle+(2*(i%row)+1-columns)*38;
      int y = 315+(n<=4 ? 32 : i/row*65);
      auto box = button.Bounds();
      // Stop just above the small native count banner.
      auto face = game::Snapshot({box.Center().x-22,box.y+14,44,41});
      Picture({x-25,y,50,39},face);
      std::string count = "1"; // fallen heroes have a portrait but no counter
      for (auto w : button.Children()) if (!w.Text().empty()) count = w.Text();
      Text(Type::Read,{x-Width(Type::Read,count)/2,y+39},count);
      details += "\nloss "+count+" at="+std::to_string(x)+","+std::to_string(y);
    }
  }
};

Layer& ResultLayer() { static Results layer; return layer; }
}
