// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#include "Panel.h"

namespace flip {
namespace Panels {
// A panel can pop itself or open another one inside Press(). Retire it
// only once its callbacks have returned.
static std::vector<std::unique_ptr<Panel>> stack, retired;
Panel* Top() { return stack.empty() ? nullptr : stack.back().get(); }
void Show(std::unique_ptr<Panel> panel) {
  if (!panel) return;
  stack.push_back(std::move(panel));
  Changed();
}
void Close() {
  if (!Top()) return;
  retired.push_back(std::move(stack.back()));
  stack.pop_back();
  retired.back()->Closed();
  Changed();
}
void Clear() { while (Top()) Close(); }
void Update() {
  retired.clear();
  while (Top() && Top()->Over()) Close();
}
}

class PanelInput final : public Layer {
 public:
  const char* Name() const override { return "panel"; }
  bool Active() const override { return Panels::Top(); }
  void Press(Button b) override { Panels::Top()->Press(b); Changed(); }
  void Tap(Button b) override { Panels::Top()->Tap(b); }
  void Hold(Button b) override { Panels::Top()->Hold(b); }
  void Release(Button b) override { Panels::Top()->Release(b); }
  void Tick(const Pad& pad, float dt) override { Panels::Top()->Tick(pad,dt); }
  void Repeat(Button b) override { Panels::Top()->Repeat(b); }
  void Draw() override { if (auto* top = Panels::Top()) top->Draw(); }
  std::string Inspect() const override {
    auto top = Panels::Top();
    return top ? top->Inspect() : "";
  }
  Guide Help() const override { return Panels::Top()->Help(); }
};
Layer& PanelLayer() { static PanelInput layer; return layer; }
}
