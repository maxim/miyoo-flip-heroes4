// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#include "MapTurn.h"
#include "Hud.h"
#include "Input.h"
#include "MapPanels.h"
#include "Paint.h"
#include "Panel.h"
#include "Saves.h"
#include "Spells.h"
#include "View.h"
#include "game/Kingdom.h"
#include <SDL3/SDL.h>
#include <cmath>
#include <map>
#include <optional>
#include <sstream>
#include <utility>

namespace flip {
using enum Button;

using game::Tile;
using game::Turn;
using game::Guest;
using game::Route;
using std::to_string;

// Screen axes bisect the diamond's sides. A diagonal chord reaches
// the staggered file between two horizontal (or vertical) neighbours.
static Point Step(Point d) {
  return {std::clamp(d.y-d.x,-1,1),std::clamp(d.y+d.x,-1,1)};
}

static Point Heading(Stick stick) {
  auto [x,y] = stick;
  if (std::hypot(x,y) < .35f) return {};
  return Step({std::abs(x) < .42f*std::abs(y) ? 0 : x > 0 ? 1 : -1,
               std::abs(y) < .42f*std::abs(x) ? 0 : y > 0 ? 1 : -1});
}

// The engine counts hundredths, which are too fussy to read. Rounding
// everything the same way never makes a journey for today look too long.
static std::string Points(int hundredths) {
  int whole = (hundredths+50)/100;
  return to_string(hundredths > 0 ? std::max(1,whole) : 0);
}

static std::string Describe(const Route& r, bool includeName = true) {
  if (r.self) return "Open army: " + r.name;
  if (r.garrison) return r.action + ": " + r.name;
  if (r.directTown) return "Enter: " + r.name;
  if (!r.Reachable()) return "Can't get there   ·   " + r.name;
  std::string cost = "Costs " + Points(r.cost);
  if (r.days == 1) cost += "   ·   Tomorrow";
  if (r.days > 1) cost += "   ·   In " + to_string(r.days) + " days";
  if (r.endsMovement)
    cost = r.days ? "Ends movement on arrival" : "Ends today's movement";
  if (r.kind == "t_adv_whirlpool") cost += "   ·   Risk losses";
  if (r.guarded && r.action != "Attack") cost += "   ·   Guarded";
  if (r.action == "Board ship" || r.action == "Land") includeName = false;
  if (!includeName || r.action == "Move") return r.action + "   ·   " + cost;
  auto name = Paint::Fit(Paint::Type::Read,r.name,555-Paint::Width(Paint::Type::Read,r.action+":    ·   "+cost));
  return r.action + ": " + name + "   ·   " + cost;
}

// A window has closed that wants to show this place.
static std::optional<Tile> wanted;
static bool switching; // to its level
void AimAt(Tile place) { wanted = place; switching = false; }

class Adventure final : public Layer {
  Turn turn, beforeTown;
  Tile tile;
  Point aim;
  game::Movement moves;
  Route route;
  bool dirty = true, pending = false, refresh = true, freeAim = false;
  float dx = 0, dy = 0;
  uint64_t repeatAt = 0, chordUntil = 0, previewAt = 0;
  Point direction;
  Tile stepFrom;
  bool snap = false, resuming = false;

  // Remember the object as well as the tile: a moving army or a
  // collected treasure mustn't turn into a walk to empty ground.
  struct Order { game::Destination goal; game::Address subject; };
  std::map<game::Address,Order> orders;
  bool rightHeld = false, returnToArmy = false;
  Paint::Canvas badge, marker, dots[3];
  std::string status, opponent;
  uint64_t enemySince = 0, lastEnemyMs = 0;
  bool stepping = false, blocked = false, named = false, searched = false;
  std::vector<game::Place> places, labels;
  Paint::Canvas names;

  std::string noArmy, hint;
  std::vector<game::Town> towns;

  void FindTown(bool next) {
    if (towns.empty()) return Hud::Toast(noArmy);
    auto it = towns.begin();
    if (next) {
      it = std::find_if(towns.begin(),towns.end(),[&](auto& town){ return town.id == route.directTown; });
      if (it == towns.end() || ++it == towns.end()) it = towns.begin();
    }
    // The town's map anchor, where the game's town list centers it.
    auto center = game::Read<Tile>(it->id+0x2C);
    if (turn.Contains(center)) AimAt(center);
  }

  void WithoutArmy() {
    auto k = game::CurrentKingdom();
    towns = game::Towns(k);
    bool empty = game::ArmiesOf(k.player).empty();
    noArmy = empty ? "No army on the map" : "No army selected";
    hint = noArmy;
    if (!empty) hint += "   ·   R2 to select";
    else if (!towns.empty()) hint += "   ·   B for " + towns.front().name;
    else hint += "   ·   Select for armies";
    if (empty && !towns.empty() && tile == Tile{} && !wanted) FindTown(false);
  }

  void Jump(Guest& g) {
    if (!searched) {
      places = turn.targeter ? game::SpellTargets(g,turn) : game::Places(g,turn,turn.home,false);
      searched = true;
    }
    if (places.empty()) return Hud::Toast(turn.targeter ? "No valid targets in sight" : "Nothing reachable nearby");
    auto found = std::find_if(places.begin(),places.end(),[&](auto& p){ return p.tile == tile; });
    if (found == places.end() || ++found == places.end()) found = places.begin();
    Aim(found->tile);
  }

  void DrawNames() {
    using namespace Paint;
    names.Paint(Display,[&] {
      std::vector<Rect> taken;
      for (const auto& place : labels) {
        auto p = CurrentView().ToScreen(turn.Screen(turn.Project(place.tile)));
        auto text = Fit(Type::Read,place.name,206);
        int w = Width(Type::Read,text)+16;
        for (int offset : {-39,10,-73,44,-107,78}) {
          Rect box{std::clamp(p.x-w/2,4,636-w),p.y+offset,w,30};
          if (box.y < 46 || box.Bottom() > 430) continue;
          auto overlaps = [&](Rect r) {
            return r.x < box.Right()+3 && box.x < r.Right()+3 &&
                   r.y < box.Bottom()+3 && box.y < r.Bottom()+3;
          };
          if (std::any_of(taken.begin(),taken.end(),overlaps)) continue;
          taken.push_back(box);
          Plate(box,7,{20,14,8,234},Colors::Gold);
          Text(Type::Read,{box.x+8,box.y+2},text);
          break;
        }
      }
    });
    names.Show();
  }

  void Walk(Guest& g, Point heading) {
    auto t = turn;
    if (game::AdventureTurn(game::Inspect()) != t || &ActiveLayer() != this ||
        Heading(Buttons().left) != heading || blocked || t.walking) return;
    Tile next{t.home.xy+heading,t.home.layer};
    if (!t.Contains(next) || t.home.layer != t.layer) { blocked = true; return; }
    auto pixel = t.Project(next);
    if (!t.map.Bounds().Contains(t.Screen(pixel))) {
      Home();
      return;
    }
    auto movement = game::Moves(g,t.army);
    auto step = game::Preview(g,t,pixel,movement);
    if (game::SafeStep(t,next,step) && step.cost <= movement.left) {
      orders.erase(t.army);
      game::Act(g,t,pixel,step);
      if (game::AdventureTurn(game::Inspect()) != t) return;
    }
    // Keep the obstacle selected. A can deliberately engage it.
    blocked = true;
    Aim(next);
  }

  void Aim(Tile next) {
    if (!turn.Contains(next) || next.layer != turn.layer) return;
    tile = next;
    aim = turn.Project(tile);
    freeAim = false;
    Invalidate();
  }

  void ShowWanted() {
    if (wanted->layer == turn.layer) {
      Aim(*wanted);
      wanted.reset();
    } else if (!std::exchange(switching, true)) {
      Input::Tap(SDL_SCANCODE_U); // the game's own surface or underground
    }
  }

  void Invalidate() {
    snap = resuming = false;
    route = {};
    dirty = true;
    previewAt = 0;
    Hud::Strip("");
    Changed();
  }

  void Home() {
    if (turn.army && turn.home.layer == turn.layer && turn.Contains(turn.home)) {
      Aim(turn.home);
      Follow(turn.Screen(aim));
    } else {
      aim = turn.Origin()+Point{turn.map.Bounds().w/2,turn.map.Bounds().h/2};
      freeAim = true;
      tile = {};
      Invalidate();
    }
  }

  void CheckOrder(bool focus) {
    auto it = orders.find(turn.army);
    if (turn.targeter || turn.walking || it == orders.end()) return;
    auto goal = it->second.goal;
    if (goal.tile == turn.home || !turn.Contains(goal.tile) || game::PendingGoal(turn) != goal) {
      orders.erase(it);
      // A visit can finish beside the target, inside a modal dialog.
      if (tile == goal.tile) Home();
    } else if (focus && goal.tile.layer == turn.layer) {
      Aim(goal.tile);
      resuming = true;
    }
  }

  static Point Hat(const Pad& pad) {
    return {pad.Down(Right)-pad.Down(Left),pad.Down(Down)-pad.Down(Up)};
  }

  void Nudge(Point d, uint64_t now, bool first) {
    if (d == Point{}) return;
    // Respond to the first contact immediately. If the other half of
    // a diagonal lands a frame later, correct that step, don't add one.
    bool joining = first && d.x && d.y && repeatAt && now < chordUntil;
    if (!joining) stepFrom = tile;
    chordUntil = first && !joining ? now+65 : 0;
    direction = d;
    if (turn.Contains(stepFrom)) {
      Tile next{stepFrom.xy+Step(d),turn.layer};
      Aim(next);
      // Only correct a straight tap. Chords, spell targets and the
      // repeat glide must stay exact. Guest calls run in Update.
      snap = first && !turn.targeter && !(d.x && d.y) && tile == next;
    } else Home();
    repeatAt = now+(first ? 240 : 80);
  }

  void Navigate(const Pad& pad, float seconds) {
    auto now = SDL_GetTicks();
    auto d = Hat(pad);
    if (d != Point{}) {
      if (repeatAt && now >= repeatAt) Nudge(d,now,false);
      return;
    }
    repeatAt = 0;
    direction = {};
    auto stick = turn.targeter && pad.right.Centered() ? pad.left : pad.right;
    if (stick.Centered()) { dx = dy = 0; rightHeld = false; return; }
    if (rightHeld) return;

    auto [x,y] = stick;
    float distance = (pad.Down(R1) ? 110 : 590)*seconds*std::hypot(x,y)*turn.map.Bounds().w/640;
    dx += distance*x;
    dy += distance*y;
    Point delta{int(dx),int(dy)};
    dx -= delta.x;
    dy -= delta.y;
    if (delta == Point{}) return;
    aim = aim+delta;
    freeAim = true;
    Invalidate();
    previewAt = now+65;
  }

  void UpdateBadge() {
    auto next = game::Date(turn.day) + "    ·    Gold " + game::Thousands(turn.Gold());
    next[0] = char(std::toupper(next[0]));
    if (turn.layer) next += "    ·    Below";
    if (turn.army) next += "    ·    Movement " + Points(moves.left) + " / " + Points(moves.daily);
    if (status != next) { status = next; badge.Drop(); }
  }

  void Update(Guest& g) {
    if (refresh) {
      auto prior = std::exchange(beforeTown,Turn{});
      if (!turn.army && prior.army && prior.frame == turn.frame && prior.world == turn.world &&
          prior.day == turn.day && prior.player == turn.player) {
        // Select checks the current mobile list: the army may have
        // joined the garrison while we were in the town.
        game::Select(g,game::CurrentKingdom(),prior.army);
        if (game::AdventureTurn(game::Inspect()) != turn) return;
      }
      if (!turn.army) WithoutArmy();
      moves = game::Moves(g,turn.army);
      UpdateBadge();
      CheckOrder(false);
      refresh = false;
    }
    if (turn.walking) { dirty = false; return; }
    if (snap) Aim(game::Snap(g,turn,stepFrom,tile));
    auto box = turn.map.Bounds();
    auto screen = turn.Screen(aim);
    auto inner = Rect{box.x+box.w/7,box.y+box.h/5,box.w*5/7,box.h*3/5};
    auto delta = screen-inner.Clamp(screen);
    if (delta != Point{}) game::ScrollTo(g,turn.map,turn.Origin()+delta);
    screen = turn.Screen(aim);
    if (freeAim) {
      aim = aim+(box.Inset(5).Clamp(screen)-screen);
      tile = game::PickTile(g,turn,aim);
    }
    if (SDL_GetTicks() < previewAt) return;
    dirty = false;
    if (!box.Contains(turn.Screen(aim))) return;
    if (turn.targeter) {
      auto [spell,target] = game::SpellAt(g,turn,aim);
      if (target.empty()) Hud::Strip(spell + "   ·   Choose a target with L1",false);
      else Hud::Strip("Cast " + spell + " on " + target);
    } else {
      route = game::Preview(g,turn,aim,moves);
      if (resuming) {
        resuming = false;
        auto it = orders.find(turn.army);
        if (it == orders.end() || !route.Reachable() || route.goal != it->second.goal ||
            route.subject != it->second.subject) {
          orders.erase(turn.army);
          return Home();
        }
      }
      if (!turn.army && !route.garrison && !route.directTown) Hud::Strip(hint,false);
      else if (!turn.army && route.directTown) Hud::Strip(noArmy + "   ·   " + Describe(route));
      else Hud::Strip(Describe(route));
    }
    Changed();
  }

 public:
  const char* Name() const override { return "map"; }
  bool Active() const override { return game::Here().OnMap(); }

  void Leave() override {
    // Walking into a town bypasses the quick panel's Enter(). Cycling
    // towns can leave the frame pointing at a town instead of the army.
    if (game::Here().screen == game::Screen::Town) beforeTown = turn;
    wanted.reset();
    refresh = true;
    named = searched = false;
    labels.clear();
    places.clear();
    blocked = true;
    repeatAt = 0;
    direction = {};
    rightHeld = true;
    dx = dy = 0;
    Invalidate();
  }

  void Tick(const Pad& pad, float seconds) override {
    HidePointer();
    auto current = game::AdventureTurn(game::Here());
    if (current != turn) {
      if (!turn.ready || !current.ready || current.day != turn.day || current.army != turn.army) {
        blocked = rightHeld = true;
        repeatAt = 0;
        direction = {};
      }
      if (turn.world != current.world || current.day < turn.day) orders.clear();
      bool resume = !turn.ready || current.day != turn.day || current.army != turn.army || turn.walking;
      turn = current;
      opponent = turn.ready ? "" : game::Opponent(turn);
      places.clear();
      searched = named = false;
      refresh = true;
      Invalidate();
      if (turn.ready && !turn.walking) {
        Home();
        if (resume) CheckOrder(true);
      }
    }
    auto heading = Heading(pad.left);
    if (heading == Point{}) blocked = false;
    if (!turn.ready) {
      if (!enemySince) enemySince = SDL_GetTicks();
      std::string next = opponent.empty() ? "Wait for your turn" : opponent + "’s turn";
      next += pad.Down(R2) ? "    ·    Hurrying" : "    ·    Hold R2 to hurry";
      if (status != next) { status = next; badge.Drop(); }
      return;
    }
    if (enemySince) {
      lastEnemyMs = SDL_GetTicks()-enemySince;
      enemySince = 0;
      // For the log: how long the other players keep you waiting.
      if (lastEnemyMs > 1000) SDL_Log("Flip: waited %.1f s for day %d",lastEnemyMs/1000.,turn.day+1);
    }
    if (returnToArmy && !turn.walking) {
      returnToArmy = false;
      Home();
      CheckOrder(true);
    }
    if (wanted && !turn.walking) ShowWanted();
    if (named) return;
    if (turn.walking) {
      repeatAt = 0;
      direction = {};
      Hud::Strip("Stop");
    } else if (!turn.targeter && heading != Point{} && !blocked) {
      if (!turn.army) {
        blocked = true;
        return Hud::Toast(noArmy);
      }
      if (!stepping) {
        stepping = true;
        game::Order([this,heading](Guest& g) {
          stepping = false;
          Walk(g,heading);
        });
      }
      return;
    } else Navigate(pad,seconds);
    if (!dirty || pending) return;
    if (previewAt > SDL_GetTicks() && pad.right.Centered()) return;
    pending = true;
    game::Order([this](Guest& g) {
      pending = false;
      if (&ActiveLayer() == this && turn.ready && game::AdventureTurn(game::Inspect()) == turn)
        Update(g);
    });
  }

  void Tap(Button b) override {
    if (!turn.ready || turn.walking || (turn.targeter && b != L1)) return;
    if (b == Select) return ShowQuickPanels();
    if (!turn.army && b == R1) return Hud::Toast(noArmy);
    if (!turn.army && b == L1) return FindTown(true);
    if (b == R1) return OpenSpells();
    if (b != L1) return;
    game::Order([this,t=turn](Guest& g) {
      if (&ActiveLayer() == this && t == turn && game::AdventureTurn(game::Inspect()) == t) Jump(g);
    });
  }

  void Hold(Button b) override {
    if (b != L1 || !turn.ready || turn.walking || turn.targeter) return;
    game::Order([this,t=turn](Guest& g) {
      if (&ActiveLayer() != this || t != turn || game::AdventureTurn(game::Inspect()) != t ||
          !Buttons().Down(L1)) return;
      auto box = t.map.Bounds();
      auto center = game::PickTile(g,t,t.Origin()+Point{box.w/2,box.h/2});
      labels = game::Places(g,t,t.Contains(center) ? center : tile,true);
      named = true;
      names.Drop();
    });
  }

  void Release(Button b) override {
    if (b == L1) { named = false; labels.clear(); Changed(); }
  }

  void Press(Button b) override {
    if (!turn.ready || game::AdventureTurn(game::Here()) != turn) return;
    if (named) return;
    if (b == A || b == B) blocked = true;
    if (b == L3 || b == R3) {
      auto focus = turn.walking && turn.Contains(turn.home) ? turn.Project(turn.home) : aim;
      return Zoom(b == L3 ? -1 : 1,turn.Screen(focus));
    }
    if (turn.walking) {
      if (b == A || b == B) game::Order([t=turn](Guest& g){ game::StopWalk(g,t); });
      return;
    }
    if (IsDirection(b)) {
      auto d = Hat(Buttons());
      if (d != direction) Nudge(d,SDL_GetTicks(),true);
      return;
    }
    if (turn.targeter) {
      if (b == B) game::Order([t=turn](Guest& g){ game::CancelTarget(g,t); });
      if (b == A) game::Order([t=turn,p=aim](Guest& g){ game::Act(g,t,p,{}); });
      if (b == Start) ShowSystemMenu();
      return;
    }
    if (Buttons().Down(Select) && (b == L1 || b == L2 || b == R2)) {
      Consume(Select);
      if (b == L1) {
        Consume(L1);
        return Input::Tap(SDL_SCANCODE_V);
      }
      if (b == R2) return SaveAs(SaveName());
      return Input::Tap(SDL_SCANCODE_L, SDL_SCANCODE_LALT);
    }
    if (b == L2 || b == R2) {
      ChangeArmy(turn,b == R2 ? 1 : -1);
      return Home();
    }
    if (b == Y) return FinishDay(turn,[this]{ returnToArmy = true; });
    if (b == Start) return ShowSystemMenu();
    if (!turn.army && b == B) return FindTown(false);
    if (!turn.army && b == A && !route.directTown && !route.garrison) return Hud::Toast(hint);
    if (b == B) {
      // The engine's layer command also updates the minimap. Home
      // will follow the selected army once the layer change lands.
      if (turn.army && turn.layer != turn.home.layer) return Input::Tap(SDL_SCANCODE_U);
      return Home();
    }
    if (b == X && !dirty) {
      game::Order([this,t=turn,point=aim,r=route](Guest& g) {
        if (&ActiveLayer() != this || game::AdventureTurn(game::Inspect()) != t) return;
        auto text = game::Explain(g,t,point,r);
        if (game::AdventureTurn(game::Inspect()) != t) return;
        if (text.starts_with(r.name+": ")) text.erase(0,r.name.size()+2);
        auto title = r.self ? "Your army" : r.name;
        if (r.kind == "t_army") title = r.action == "Attack" ? "Enemy army" : "Army";
        if (text == title) text.clear();
        if (r.Reachable()) {
          if (!text.empty()) text += "\n\n";
          text += Describe(r,false);
        }
        if (text.empty()) text = "No more information.";
        Panels::TextPage(title,text);
      });
    }
    if (b == A && !dirty && (route.Reachable() || route.self || route.garrison || route.directTown)) {
      game::Order([this,t=turn,point=aim,r=route,left=moves.left](Guest& g) {
        if (game::AdventureTurn(game::Inspect()) != t) return;
        if (r.Reachable()) {
          orders[t.army] = {r.goal,r.subject};
          if (r.firstCost > left)
            Hud::Toast("Not enough movement left today");
        }
        game::Act(g,t,point,r);
      });
      Invalidate();
    }
  }

  void Draw() override {
    using namespace Paint;
    badge.Paint({8,8,624,34},[&] {
      Plate({0,0,Width(Type::Read,status)+26,34},12,Colors::Shade);
      Text(Type::Read,{13,4},status);
    });
    badge.Show();
    if (!turn.ready || turn.walking) return;

    auto view = CurrentView();
    auto offset = turn.Screen({});
    int r = view.Zoomed(6);
    for (auto& step : route.steps) {
      auto p = view.ToScreen(step.pixel+offset);
      if (!Display.Contains(p)) continue;
      auto& dot = dots[step.guarded ? 2 : step.today ? 1 : 0];
      dot.Paint({p.x-r,p.y-r,2*r,2*r},[&] {
        Plate({0,0,2*r,2*r},r,Colors::Ink);
        Plate({2,2,2*r-4,2*r-4},r-2,step.guarded ? Colors::Fair : step.today ? Colors::Good : Colors::Poor);
      });
      dot.Show();
    }
    auto p = view.ToScreen(aim+offset);
    // A tile is 64x32 of the game's pixels. Stay just inside it at every zoom.
    int half = view.Zoomed(24), line = view.Zoomed(2)+1;
    Point center{half+2,half/2+line/2+3};
    marker.Paint({p.x-center.x,p.y-center.y,2*center.x+1,2*center.y+1},[&] {
      for (int edge : {2,0}) { // dark around the line, then the line itself
        for (int x = -half; x <= half; ++x) {
          int h = half/2-std::abs(x)/2;
          for (int sign : {-1,1})
            Fill({center.x+x-edge/2,center.y+sign*h-line/2-edge,1+edge,line+2*edge},edge ? Colors::Ink : Color{255,229,109});
        }
      }
    });
    marker.Show();
    if (named) DrawNames();
  }

  std::string Inspect() const override {
    std::ostringstream out;
    auto p = turn.Origin();
    out << "origin=" << p.x << "," << p.y << " day=" << turn.day+1
        << " player=" << turn.player << " viewer=" << turn.viewer << " ready=" << turn.ready
        << " army=" << std::hex << turn.army << " map=" << turn.map.id << std::dec
        << " home=" << turn.home.xy.x << "," << turn.home.xy.y << "," << turn.home.layer
        << " tile=" << tile.xy.x << "," << tile.xy.y << "," << turn.layer
        << " aim=" << aim.x << "," << aim.y << " walking=" << turn.walking
        << " enemy_ms=" << lastEnemyMs << " cost=" << route.cost << " kind=" << route.kind << " " << status;
    out << " yellow=" << std::count_if(route.steps.begin(),route.steps.end(),
                                       [](auto& step){ return step.guarded; });
    out << " goal=" << route.goal.tile.xy.x << "," << route.goal.tile.xy.y << " places=" << places.size();
    for (const auto& p : places) out << " [" << p.name << " " << p.cost << "]";
    return out.str();
  }

  Guide Help() const override {
    if (!turn.ready) return {{{R2},"","","Hurry enemy turn"}};
    if (turn.targeter) return {{{},"D-pad","Aim by tile"},{{},"Either stick","Aim freely"},
                               {{L1},"","Next target"},{{A},"","Cast here"},{{B},"","Cancel"},{{Start},"","Game menu"}};
    if (!turn.army) return {{{},"D-pad","Aim by tile"},{{},"Right stick","Aim freely"},
                             {{A},"","Enter town / open garrison"},{{B},"","Find town"},
                             {{L1},"","Next town"},{{X},"","Explain"},{{Y},"","End turn"},
                             {{L2,R2},"","Look for a mobile army"},{{L3,R3},"","Zoom out / in"},
                             {{Select},"","Quick panels","This guide"},{{Start},"","Game menu"},
                             {{Select,L1},"","World map"},{{Select},"L2 / R2","Load / save"}};
    if (turn.walking) return {{{A,B},"","Stop"},{{L3,R3},"","Zoom out / in"}};
    return {{{},"D-pad","Aim by tile","Glide"},{{},"Right stick","Aim freely"},
            {{A},"","Go / open army / stop"},{{B},"","Back to army / stop"},
            {{X},"","Explain"},{{Y},"","End turn"},{{},"Left stick","","Walk"},
            {{L1},"","Next destination","Show names"},{{R1},"","Spells","Fine aim"},{{L2,R2},"","Previous / next army"},{{L3,R3},"","Zoom out / in"},
            {{Select},"","Quick panels","This guide"},{{Start},"","Game menu"},
            {{Select,L1},"","World map"},{{Select},"L2 / R2","Load / save"}};
  }
};
Layer& MapLayer() { static Adventure layer; return layer; }
}
