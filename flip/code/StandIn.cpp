// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#include "StandIn.h"
#include "Caravans.h"
#include "Card.h"
#include "Choices.h"
#include "Guild.h"
#include "Input.h"
#include "Market.h"
#include "Menu.h"
#include "Mission.h"
#include "Numbers.h"
#include "Overview.h"
#include "Panel.h"
#include "Pieces.h"
#include "Quests.h"
#include "Saves.h"
#include "Score.h"
#include "Targets.h"
#include "Tavern.h"
#include "TownPanels.h"
#include "game/Creature.h"
#include "game/Picture.h"
#include "game/Screen.h"
#include <SDL3/SDL_timer.h>
#include <cstdlib>

namespace flip {
using game::Window;
namespace vt = game::vt;

// --- Cards ---

// The window takes a moment to close. Without this, its card would come
// straight back. The next message can reuse the same address, so what it
// says decides, not where it is.
static struct { std::string words; uint64_t until = 0; } answered;

static void Answered(std::string words) {
  constexpr uint64_t patience = 700;
  answered = {std::move(words), SDL_GetTicks()+patience};
}
static bool JustAnswered(const std::string& words) {
  return words == answered.words && SDL_GetTicks() < answered.until;
}

static void Answer(Window front, Window button) {
  game::Order([front,button](game::Guest& guest) {
    if (game::Inspect().front != front) return;
    // A popup has no buttons. A click anywhere puts it away.
    if (button) button.Press(guest);
    else Input::Click(front.Bounds().Center());
  });
}

// It says "Purchase" above the name, whether or not one can.
static void NameBuilding(Pieces& pieces) {
  if (pieces.lines.size() < 2) return;
  pieces.lines.erase(pieces.lines.begin());
  pieces.lines[0].title = true;
}

// Where a hasty yes loses creatures, a hero, gold or a file. The
// game keeps its texts under keys, resolved by the time one is asked.
static bool Loses(Window front, const std::string& text) {
  constexpr game::Address dismiss = 0xA99BB8, overwrite = 0xAB9C58, resetScores = 0xAB9238, leave = 0xA987D0;
  constexpr game::Address retreat = 0xAA0E30, homeless = 0xAA0E90, surrender = 0xAA0D70, surrenderHomeless = 0xAA0DB8;
  // Auto combat supplies its own question to the same retreat dialog.
  constexpr game::Address hopeless = 0xAA6A88, instead = 0xAA6AB8, refused = 0xAA6AA0;
  if (front.Table() == vt::Coliseum) return true;
  for (auto key : {dismiss, overwrite, resetScores, leave, retreat, homeless, surrender, surrenderHomeless,
                   hopeless, instead, refused}) {
    auto question = game::String(key);
    question.resize(std::min(question.find('%'), question.size())); // up to a name
    constexpr size_t few = 8;
    if (question.size() >= few && text.starts_with(question)) return true;
  }
  return false;
}

// Picks a hero and accepts, in one go.
static bool AskWho(Window front, const Pieces& pieces, Window offer, Card card) {
  auto& buttons = pieces.buttons;
  int accept = offer ? 0 : ChoiceWithKey(buttons, game::key::Enter);
  int leave = offer ? 1 : ChoiceWithKey(buttons, game::key::Escape);
  if (accept < 0) return false;
  auto words = card.title+"\n"+card.text;
  auto people = pieces.people;
  auto okay = buttons[accept], cancel = leave < 0 ? Window{} : buttons[leave];

  // What it gives goes beside the text, and the heroes under it.
  if (!card.pictures.empty()) {
    card.picture = card.pictures[0].icon;
    if (!card.pictures[0].label.empty()) card.text += "\n\n"+card.pictures[0].label;
  }
  card.pictures.clear();
  card.choices.clear();
  card.matched = true;
  for (size_t i = 0; i < people.size(); ++i) {
    if (people[i].Down()) card.focus = int(i);
    card.choices.push_back(OneLine(people[i].Help()));
    card.pictures.push_back({game::Snapshot(people[i].Bounds().Clip(Frame)), ""});
  }
  card.cancel = bool(cancel);
  int no = int(people.size());
  if (cancel && Loses(front, card.text)) {
    card.choices.push_back(NameOf(cancel));
    card.pictures.push_back({});
    card.focus = no;
  }
  Panels::ShowCard(std::move(card), [=](int choice) {
    Answered(words);
    if (choice < 0 || choice == no) return Answer(front, cancel);
    game::Order([=](game::Guest& guest) {
      auto hero = people[choice];
      if (game::Inspect().front != front) return;
      if (!hero.Down()) hero.Press(guest);
      okay.Press(guest);
    });
  }, Gone(front));
  return true;
}

// The only hero who can have it is a picture. Several are a choice.
static void ShowWho(Pieces& pieces) {
  if (pieces.people.size() != 1) return;
  auto hero = pieces.people[0];
  pieces.pictures.push_back({{},"",OneLine(hero.Help()),hero.Bounds()});
  pieces.people.clear();
}

// Four buttons don't fit in a row, but B can leave without one.
static Window TakeLeave(std::vector<Window>& buttons) {
  int i = ChoiceWithKey(buttons, game::key::Escape);
  if (i < 0) return {};
  auto leave = buttons[i];
  buttons.erase(buttons.begin()+i);
  return leave;
}

// Some places offer something with a button like "Learn", which has no key.
// Enter only leaves them, though it says "Okay". The offer comes first. When
// it isn't open to the only hero there, leaving is all that's left.
static Window TakeOffer(Pieces& pieces) {
  auto& buttons = pieces.buttons;
  int leave = ChoiceWithKey(buttons, game::key::Enter);
  if (leave < 0 || ChoiceWithKey(buttons, game::key::Escape) >= 0 || buttons.size() != 2) return {};

  auto offer = buttons[1-leave], okay = buttons[leave];
  if (offer.Enabled()) buttons = {offer, okay};
  else if (pieces.people.empty()) buttons = {okay};
  return offer.Enabled() ? offer : Window{};
}

static bool ShowDialog(Window front, const std::string& topic) {
  auto pieces = Pieces::Of(front);
  if (front.Table() == vt::BuildingDetail) NameBuilding(pieces);
  ShowWho(pieces);
  constexpr size_t mostPictures = 5, mostButtons = 3;
  Window leave;
  if (pieces.buttons.size() > mostButtons) leave = TakeLeave(pieces.buttons);
  auto offer = TakeOffer(pieces);
  if (offer) leave = pieces.buttons[1];
  if (pieces.strange || pieces.lines.empty()) return false;
  if (pieces.pictures.size() > mostPictures || pieces.buttons.size() > mostButtons) return false;
  for (auto button : pieces.buttons) if (!button.Enabled()) return false;
  if (pieces.buttons.empty() && front.Table() != vt::Popup) return false;

  auto card = Describe(pieces, topic);
  for (auto& name : card.choices) if (name.empty()) return false;
  if (offer) card.choices[1] = "Leave";
  auto words = card.title+"\n"+card.text;
  if (JustAnswered(words)) return true;
  card.more = {"Explain",Explanation(front, pieces)};

  if (!pieces.people.empty()) return AskWho(front, pieces, offer, std::move(card));

  auto buttons = pieces.buttons;
  int enter = ChoiceWithKey(buttons, game::key::Enter), escape = ChoiceWithKey(buttons, game::key::Escape);
  card.focus = offer ? 0 : std::max(escape >= 0 && Loses(front, card.text) ? escape : enter, 0);
  // Never lose a game by pressing A twice.
  int saves = -1;
  for (size_t i = 0; i < card.choices.size(); ++i) {
    if (card.choices[i] == "Save and Quit") card.focus = saves = int(i);
    if (card.choices[i] == "Quit to Desktop") card.choices[i] = "Quit without saving";
  }
  if (escape >= 0) leave = buttons[escape];
  card.cancel = bool(leave);
  Panels::ShowCard(std::move(card), [front,buttons,leave,words,saves](int choice) {
    Answered(words);
    if (choice < 0) return Answer(front, leave);
    if (choice == saves) NameNextSave(SaveName());
    Answer(front, choice < int(buttons.size()) ? buttons[choice] : Window{});
  }, Gone(front));
  return true;
}

// --- A school with two skills to choose from ---

// The game marks one skill and has another button to learn it.
static bool ShowSchool(Window front) {
  auto pieces = Pieces::Of(front);
  std::vector<Window> skills;
  Window learn, leave;
  for (auto button : pieces.buttons) {
    if (button.Table() == vt::Toggle) skills.push_back(button);
    else (button.HasKey(game::key::Enter) ? leave : learn) = button;
  }
  if (skills.size() < 2 || pieces.people.size() > 1 || !leave || !learn || !learn.Enabled()) return false;

  Card card;
  int tallest = 0, top = Frame.h;
  for (auto& line : pieces.lines) {
    if (line.box.y < top) {
      top = line.box.y;
      card.title = OneLine(line.text);
    }
    if (line.box.h <= tallest) continue;
    tallest = line.box.h;
    card.text = line.text;
  }
  for (auto& line : pieces.lines)
    if (int price = std::atoi(line.text.c_str())) card.text += "\n\nIt costs "+game::Thousands(price)+" gold.";

  card.matched = true;
  for (auto skill : skills) {
    card.choices.push_back(HelpIn(skill));
    card.pictures.push_back({game::Snapshot(skill.Bounds().Inset(20).Clip(Frame)), ""});
  }

  auto words = card.title+"\n"+card.text;
  if (JustAnswered(words)) return true;
  Panels::ShowCard(std::move(card), [=](int choice) {
    Answered(words);
    if (choice < 0) return Answer(front, leave);
    game::Order([=](game::Guest& guest) {
      if (game::Inspect().front != front) return;
      if (!skills[choice].Down()) skills[choice].Press(guest);
      learn.Press(guest);
    });
  }, Gone(front));
  return true;
}

// --- Leaving a guard at a mine ---

// The words on a card, and the armies in the game's own window.
static bool ShowGarrison(Window front) {
  constexpr unsigned army = 0xD0; // in the row of an army's places
  static uint64_t guarded; // by whom, or at which mine
  uint64_t place = 0;
  Card card;
  Window okay;
  for (auto w : front.Children()) {
    if (w.Table() == vt::CreatureArray) place = place*31+w.At(army);
    if (w.HasKey(game::key::Enter)) okay = w;
    if (w.Table() != vt::Text) continue;
    auto& text = card.title.empty() ? card.title : card.text;
    text = OneLine(w.Text());
  }
  if (!okay || card.text.empty() || place == guarded) return false;

  card.choices = {"Leave a guard", "Not now"};
  Panels::ShowCard(std::move(card), [=](int choice) {
    if (choice == 0) guarded = place;
    else PressIn(front, okay);
  }, Gone(front));
  return true;
}

// --- Menus on a scroll ---

static Window FindScroll(Window front) {
  for (auto w : front.Children())
    if (w.Table() == vt::ScrollMenu) return w;
  return {};
}

// The scroll holds on to the mouse until it's clicked, or something else is.
static Point Beside(Rect scroll) {
  for (Point corner : {Point{2,2},Point{797,2},Point{2,597},Point{797,597}})
    if (!scroll.Contains(corner)) return corner;
  return {2,2};
}

static bool ShowScroll(Window front, Window scroll, const std::string& topic) {
  auto buttons = ButtonsIn(scroll);
  if (buttons.empty()) return false;

  Menu menu;
  menu.title = topic.empty() ? "Choose" : topic;
  menu.battery = true;
  menu.tabs = {{"",{{"",{}}}}};
  std::string words = "menu\n";
  for (auto button : buttons) {
    auto name = LabelOf(button, button.Bounds());
    if (name.empty()) return false;
    words += name+"\n";
    menu.tabs[0].sections[0].entries.push_back({name,"",{},!button.Enabled()});
  }
  if (JustAnswered(words)) return true;

  auto click = [front,scroll,words](Point p) {
    Answered(words);
    game::Order([front,scroll,p](game::Guest&) {
      if (game::Inspect().front == front && FindScroll(front) == scroll) Input::Click(p);
    });
  };
  menu.action = [click,buttons](Button b, int, int entry) {
    if (b != Button::A) return;
    Panels::Close();
    click(buttons[entry].Bounds().Center());
  };
  menu.cancelled = [click,scroll] { click(Beside(scroll.Bounds())); };
  menu.over = [front,scroll] { return game::Here().front != front || FindScroll(front) != scroll; };
  Panels::ShowMenu(std::move(menu));
  return true;
}

bool StandIn(game::Guest& guest, Window front, const std::string& topic) {
  if (auto scroll = FindScroll(front)) return ShowScroll(front, scroll, topic);
  switch (front.Table()) {
    case vt::BasicDialog: case vt::Popup: case vt::BuildingDetail: case vt::MagicGem:
    case vt::KnowledgeTree: case vt::Altar: case vt::Beastmaster: case vt::ManaVortex:
    case vt::Coliseum: case vt::Charm: case vt::Seminary: case vt::Caravans:
    case vt::Sanctuary:
      return ShowDialog(front, topic);
    case vt::School: case vt::WarInstitute: return ShowSchool(front) || ShowDialog(front, topic);
    case vt::Garrison: return ShowGarrison(front);
    default: return ShowChoice(guest, front) || ShowSaves(front) || ShowNumber(front) || ShowMarket(front) ||
                    ShowTownPanel(front) || ShowTavern(front) || ShowGuild(front) ||
                    ShowCaravans(front) || ShowMission(front) || ShowOverview(guest, front) ||
                    ShowScore(front) || ShowQuests(front);
  }
}
}
