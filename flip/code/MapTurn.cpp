// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#include "MapTurn.h"
#include "Hud.h"
#include "Input.h"
#include "Panel.h"
#include "Paint.h"
#include "View.h"
#include <SDL3/SDL.h>

namespace flip {
using enum Button;
using game::Guest;
using game::Turn;
using game::Window;

void ChangeArmy(const Turn& t, int direction) {
  game::Order([t,direction](Guest& g) {
    if (game::AdventureTurn(game::Inspect()) != t || Panels::Top()) return;
    if (!game::SelectArmy(g,t,direction)) Hud::Toast("No army left to move");
  });
}

namespace {
class Reminder final : public Panel {
  Turn turn;
  std::string army;
  Window question;
  std::function<void()> goToArmy;
  Paint::Canvas card;
  uint64_t confirmAt = 0;

 public:
  Reminder(Turn t, std::string name, Window dialog, std::function<void()> next)
    : turn(t), army(std::move(name)), question(dialog), goToArmy(std::move(next)) {}

  bool Over() const override {
    if (question) return game::Here().Dialog() != question;
    return game::AdventureTurn(game::Here()) != turn;
  }

  void Press(Button b) override {
    if (b != A && b != B && b != Y) return;
    // Switching panels already requires release. A second quick press
    // mustn't spend the day before the question has even been read.
    if (b == Y && (!confirmAt || SDL_GetTicks() < confirmAt)) return;
    Panels::Close();
    if (question) {
      // Answer only this native reminder, never another dialog that
      // might have appeared while the player was deciding.
      if (!game::MovementQuestion(question)) return;
      if (b == A) goToArmy();
      Input::Tap(b == Y ? SDL_SCANCODE_RETURN : SDL_SCANCODE_ESCAPE);
    } else if (b == A) goToArmy();
    else if (b == Y) game::Order([t=turn](Guest& g){ game::EndTurn(g,t); });
  }

  Guide Help() const override {
    return {{{A},"","Go to army"},{{Y},"","End turn"},{{B},"","Back"}};
  }

  void Draw() override {
    using namespace Paint;
    DimScreen();
    // Cover the small original question, even near a map edge.
    int y = question ? CurrentView().ToScreen(question.Bounds().Center()).y : 240;
    card.Paint({42,std::clamp(y-92,8,288),556,184},[&] {
      Slab({0,0,556,184});
      Text(Type::Title,{24,18},"End the turn?",Colors::Gold);
      Rule({24,54},508);
      Text(Type::Read,{24,76},Fit(Type::Read,army+" can still move today.",506));
      Hints({24,131},{{A,"Go to army"},{Y,"End turn"},{B,"Back"}},534);
    });
    card.Show();
    if (!confirmAt) confirmAt = SDL_GetTicks()+350;
  }
};
}

void FinishDay(const Turn& t, std::function<void()> focusArmy) {
  game::Order([t,focusArmy](Guest& g) {
    if (game::AdventureTurn(game::Inspect()) != t || Panels::Top()) return;
    auto next = game::Available(g,t,1);
    if (!next.id) return game::EndTurn(g,t);

    // Even when the desktop preference is off, don't waste a turn.
    if (!game::ReminderEnabled()) {
      Panels::Show(std::make_unique<Reminder>(t,next.name,Window{},[t,focusArmy] {
        focusArmy();
        ChangeArmy(t,1);
      }));
      return;
    }

    // The reminder opens a nested pump. Queue the reader before the
    // end-turn handler, then wait for that handler to unwind before
    // changing the selected army. A different prompt is not ours.
    auto jump = std::make_shared<bool>(false);
    game::Order([jump,t,name=next.name](Guest&) {
      auto front = game::Inspect().Dialog();
      if (game::MovementQuestion(front))
        Panels::Show(std::make_unique<Reminder>(t,name,front,[jump]{ *jump = true; }));
    });
    game::EndTurn(g,t);
    if (*jump && game::SelectArmy(g,t,1)) focusArmy();
  });
}
}
