// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#include "FightLog.h"
#include "Paint.h"
#include "Hud.h"
#include "View.h"
#include <SDL3/SDL.h>
#include <deque>

namespace flip::fight {
using namespace Paint;
struct Line { std::string actor, text; game::Address actionOwner; };
static std::deque<Line> messages;
static game::Address source;
static uint64_t received;
static uint8_t strength;
static int width;
static Canvas canvas;

void Message(game::Address board,std::string actor,std::string text,game::Address actionOwner) {
  if (actor.empty() || text.empty()) return;
  if (source != board) messages.clear();
  source = board;
  std::replace(text.begin(),text.end(),'\n',' ');
  // Separate animation groups sometimes re-post the same caption.
  // Coalesce only adjacent captions from that exact stack. Damage
  // has no actionOwner: two equal hits are still two hits.
  if (actionOwner && !messages.empty() && messages.back().actionOwner == actionOwner &&
      messages.back().text == text) return;
  messages.push_back({std::move(actor),std::move(text),actionOwner});
  if (messages.size() > 3) messages.pop_front();
  width = 0;
  strength = 255;
  received = SDL_GetTicks();
  canvas.Drop();
}

void Update(game::Window battle) {
  if (messages.empty()) return;
  auto age = SDL_GetTicks()-received;
  constexpr uint64_t read = 7000, fade = 400;
  if (source != battle.At(0x104) || age >= read+fade) {
    messages.clear();
    Changed();
  } else if (age > read) {
    strength = (read+fade-age)*255/fade;
    Changed();
  }
}

static Rect Corner(const game::combat::Army& army,Point cursor,int height,Rect actor) {
  auto view = CurrentView();
  int best = INT32_MAX;
  Rect result{};
  bool stripOnTop = Hud::StripOnTop();
  for (int y : {stripOnTop ? 472-height : 428-height,stripOnTop ? 56 : 8}) {
    for (int x : {8,632-width}) {
      Rect box{x,y,width,height};
      int cost = box.Inset(-25).Contains(view.ToScreen(cursor)) ? 100 : 0;
      auto overlap = box.Clip(actor);
      if (overlap.w > 0 && overlap.h > 0) cost += 1000;
      for (auto& u : army) {
        auto p = view.ToScreen(u.feet);
        if (box.Inset(-25).Contains(p) || box.Inset(-25).Contains(p-Point{0,70})) ++cost;
      }
      if (cost < best) { best = cost; result = box; }
    }
  }
  return result;
}

void Draw(const game::combat::Army& army,Point cursor,Rect actor) {
  if (messages.empty()) return;
  if (!width) {
    for (auto& line : messages)
      width = std::max(width,Width(Type::Read,line.actor+": "+line.text)+24);
    width = std::min(width,500);
  }
  int height = 10+26*int(messages.size());
  canvas.Paint(Corner(army,cursor,height,actor),[&] {
    Plate({0,0,width,height},9,Colors::Shade);
    int y = 5;
    for (auto& line : messages) {
      int start = 12+Text(Type::Read,{12,y},Fit(Type::Read,line.actor+": ",255),Colors::Gold);
      Text(Type::Read,{start,y},Fit(Type::Read,line.text,width-start-10));
      y += 26;
    }
  });
  canvas.Show(strength);
}

std::string Lines() {
  std::string text;
  for (auto& line : messages) text += "\nlog: "+line.actor+": "+line.text;
  return text;
}
}
