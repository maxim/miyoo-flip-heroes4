// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#include "RandomMap.h"
#include "Card.h"
#include "Menu.h"
#include "Panel.h"
#include "random_map/generator.h"
#include "random_map_ui.h"
#include <random>

namespace flip {
using h4::random_map::MapSetup;
using h4::random_map::PlayerSetup;

// One thing to decide, and which answer is chosen.
struct Question {
  const char* name;
  std::vector<const char*> answers;
  int chosen;
};

enum { Size, Opponents, Teams, Faction, Monsters, Water, Underground };
// Kept until the game is closed. A small map suits a small screen, and
// the console needs less time for the other players' turns.
static std::vector<Question> questions{
  {"Size", {"Small","Medium","Large","Extra large"}, 0},
  {"Opponents", {"1","2","3","4","5"}, 1},
  {"Teams", {"Everyone for themselves","All against me"}, 0},
  {"My faction", {"Any","Life","Order","Death","Chaos","Nature","Might"}, 0},
  {"Monsters", {"Weak","Normal","Strong"}, 1},
  {"Water", {"None","Lakes and rivers","Islands"}, 1},
  {"Underground", {"No","Yes"}, 0},
};

static MapSetup Setup() {
  auto chosen = [](int question) { return questions[question].chosen; };
  MapSetup setup;
  setup.seed = std::random_device{}()%2'000'000'000;
  setup.size = h4::random_map::kMapSizes[chosen(Size)];
  setup.monsters = chosen(Monsters);
  setup.water = chosen(Water);
  setup.underground = chosen(Underground);

  setup.players.push_back({true, chosen(Faction)-1});
  for (int i = 0; i <= chosen(Opponents); ++i) {
    PlayerSetup computer{false};
    if (chosen(Teams)) computer.team = 1;
    setup.players.push_back(computer);
  }
  return setup;
}

// The answer comes from another thread, a while later.
static void ShowResult() {
  std::string message;
  h4::MakingRandomMap(&message);
  Panels::ShowCard({"Random map",message}, {});
}

class Waiting final : public Panel {
 public:
  void Press(Button) override {}
  bool Over() const override {
    std::string message;
    return !h4::MakingRandomMap(&message);
  }
  void Closed() override { ShowResult(); }
  Guide Help() const override { return {}; }
  void Draw() override {
    using namespace Paint;
    DimScreen();
    canvas.Paint({120,204,400,72},[] {
      Slab({0,0,400,72});
      constexpr std::string_view text = "Making the map...";
      Text(Type::Title,{(400-Width(Type::Title,text))/2,22},text,Colors::Gold);
    });
    canvas.Show();
  }
 private:
  Paint::Canvas canvas;
};

static void Make() {
  Panels::Close();
  if (h4::MakeRandomMap(Setup())) Panels::Show(std::make_unique<Waiting>());
  else Panels::ShowCard({"Random map","The game is still reading what it needs. Try again in a moment."}, {});
}

void ShowRandomMap() {
  Menu menu;
  menu.title = "Random map";
  menu.tabs = {{"",{{"",{{"Make the map"}}}}}};
  for (auto& q : questions) menu.tabs[0].sections[0].entries.push_back({q.name,q.answers[q.chosen]});
  menu.hints = {{Button::A,"Choose"}, {Button::Left,"Change"}, {Button::Start,"Make it"}, {Button::B,"Back"}};
  menu.change = [](int entry, int direction) -> std::optional<std::string> {
    if (!entry) return {};
    auto& q = questions[entry-1];
    int n = int(q.answers.size());
    q.chosen = (q.chosen+n+direction)%n;
    return q.answers[q.chosen];
  };
  menu.action = [](Button b, int, int) {
    if (b == Button::A || b == Button::Start) Make();
  };
  Panels::ShowMenu(std::move(menu));
}
}
