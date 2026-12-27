// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#include "Amount.h"
#include "Panel.h"

namespace flip::Panels {
using namespace Paint;
using enum Button;

class Dial final : public Panel {
 public:
  explicit Dial(Amount content) : model(std::move(content)) {}

  bool Over() const override { return model.over && model.over(); }

  void Press(Button b) override {
    switch (b) {
      case Left: return Turn(-1);
      case Right: return Turn(1);
      case Down: return Turn(-10);
      case Up: return Turn(10);
      case L1: return Set(model.least);
      case R1: case Y: return Set(model.most);
      case X: return Set((model.least+model.most+1)/2);
      case A: case Start: return Finish(true);
      case B: return Finish(false);
      default: return;
    }
  }

  // Faster the longer it's held, or a big stack takes all day.
  void Repeat(Button b) override {
    if (!IsDirection(b)) return;
    int turns = ++held > 12 ? 5 : 1;
    for (int i = 0; i < turns; ++i) Press(b);
  }
  void Tap(Button) override { held = 0; }
  void Release(Button) override { held = 0; }

  void Draw() override {
    DimScreen();
    canvas.Paint({(Display.w-width)/2,(Display.h-height)/2,width,height},[this] { DrawDial(); });
    canvas.Show();
  }

  Guide Help() const override {
    return {{{Left,Right},"","One less / more"}, {{Down,Up},"","Ten less / more"}, {{Y},"","All"},
            {{X},"","Half"}, {{L1},"","None, or the fewest"}, {{A},"",model.action}, {{B},"","Cancel"}};
  }

 private:
  static constexpr int width = 560, height = 344;

  void Turn(int by) { Set(model.value+by); }
  void Set(int wanted) {
    int next = std::clamp(wanted,model.least,std::max(model.least,model.most));
    if (next == model.value) return;
    model.value = next;
    if (model.changed) model.changed(next);
    canvas.Drop();
  }
  void Finish(bool taken) {
    if (taken && !model.value) return; // nothing to do yet
    auto done = model.done;
    Close();
    if (done) done(taken);
  }

  static void Centre(Type type, int y, const std::string& text, Color color, int left, int right) {
    auto s = Fit(type,text,right-left);
    Text(type,{(left+right-Width(type,s))/2,y},s,color);
  }

  void DrawDial() {
    Slab({0,0,width,height});
    Centre(Type::Title,14,model.title,Colors::Gold,24,width-24);
    Rule({24,46},width-48);

    int left = 24;
    if (model.picture) {
      Picture({28,62,150,150},model.picture);
      left = 190;
    }
    Centre(Type::Huge,58,std::to_string(model.value),Colors::Text,left,width-24);
    int track = width-48-left+24, travel = track-18;
    int knob = model.most > model.least ? travel*(model.value-model.least)/(model.most-model.least) : 0;
    Plate({left,136,track,8},4,{0,0,0,160});
    Plate({left,136,knob+9,8},4,Colors::Gold);
    Plate({left+knob,131,18,18},9,Colors::Text);

    int y = 158;
    for (auto& line : model.describe(model.value)) {
      Centre(Type::Read,y,line,Colors::Text,left,width-24);
      y += 27;
    }
    HintsList hints{{B,"Cancel"},{Y,"All"},{X,"Half"}};
    if (model.value) hints.insert(hints.begin(),{A,model.action});
    Hints({26,height-68},hints,width-20);
    Hints({26,height-38},{{Left,"One less / more"},{Up,"Ten more / less"}},width-20);
  }

  Amount model;
  Canvas canvas;
  int held = 0;
};

void ShowAmount(Amount amount) { Show(std::make_unique<Dial>(std::move(amount))); }
}
