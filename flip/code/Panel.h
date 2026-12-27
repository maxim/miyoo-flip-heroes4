// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#pragma once
#include "Layer.h"
#include <functional>
#include <memory>

namespace flip {
class Panel {
 public:
  virtual ~Panel() = default;
  virtual void Press(Button) = 0;
  virtual void Tap(Button) {}
  virtual void Hold(Button) {}
  virtual void Release(Button) {}
  virtual void Tick(const Pad&, float) {}
  virtual void Repeat(Button b) { if (IsDirection(b)) Press(b); }
  virtual void Draw() = 0;
  virtual std::string Inspect() const { return {}; }
  virtual void Redraw() {} // something outside it changed, like the battery
  virtual Guide Help() const { return {}; }
  virtual bool Over() const { return false; }
  virtual void Closed() {}
};

namespace Panels {
void Show(std::unique_ptr<Panel>);
Panel* Top();
void Close();
void Clear();
void Update();
void TextPage(std::string title, std::string text);
void Keyboard(std::string text, std::function<void(std::string)> done, size_t maxBytes = 64,
              std::function<void()> cancel = {});
void ShowGuide(Guide);
bool Guiding();
void HideGuide();
void DrawGuide();
}
}
