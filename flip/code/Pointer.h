// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#pragma once
#include "Layer.h"
#include "Geometry.h"

namespace flip {
// Free aim and nudge shared by the fallback and the first adventure layer.
class MouseLayer : public Layer {
 public:
  void Press(Button) override;
  void Repeat(Button) override;
  void Tap(Button b) override { Release(b); }
  void Release(Button) override;
  void Tick(const Pad&, float) override;
  void Leave() override;
  Guide Help() const override;
 protected:
  virtual void Edge(Point) {}
 private:
  void Move(int dx, int dy);
  float rx = 0, ry = 0;
  bool left = false, right = false;
};
}
