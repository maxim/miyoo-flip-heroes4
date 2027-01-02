// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#include "Layer.h"
#include "Spells.h"
#include "Hud.h"
#include "FightLog.h"
#include "BattleMenu.h"
#include "Saves.h"
#include "View.h"
#include "Paint.h"
#include "game/Combat.h"
#include <SDL3/SDL.h>
#include <cmath>
#include <sstream>

namespace flip {
using namespace game::combat;
using enum Button;

static Unit* Nearest(Army& army,const Preview& from,Button b,bool casting) {
  Point axis{int(b==Right)-int(b==Left),int(b==Down)-int(b==Up)};
  int best = INT32_MAX;
  Unit* result = nullptr;
  for (auto& u : army) {
    if (casting && u.eligibility == Eligibility::Bad) continue;
    Point d = u.pick-from.at;
    int along = d.x*axis.x+d.y*axis.y;
    if (u.id == from.target || along <= 0) continue;
    int across = d.x*axis.y-d.y*axis.x;
    int score = along*along+across*across*2;
    if (score >= best) continue;
    best = score;
    result = &u;
  }
  return result;
}

static std::string AttackText(const Preview& p,const Unit* u) {
  std::string plain = p.text;
  std::replace(plain.begin(),plain.end(),'\n',' ');
  if (!u || p.low < 0) return plain;
  auto range = [](int l,int h) {
    return std::to_string(l)+(l == h ? "" : "–"+std::to_string(h));
  };
  auto name = (u->count > 1 ? std::to_string(u->count)+" " : "")+u->name;
  auto verb = p.action == Action::Shoot ? "Shoot: " : p.mode == 1 ? "Special attack: " : "Attack: ";
  auto reply = p.canReply ? " · Can strike back" : "";
  return verb+name+" · "+range(p.low,p.high)+" damage, kills "+range(p.minKills,p.maxKills)+reply;
}

static bool InArea(const Preview& p,const Unit& u) {
  return std::find(p.area.begin(),p.area.end(),u.id) != p.area.end();
}

static std::string Question(Stage stage) {
  switch (stage) {
    case Stage::MoveWho: return "Teleport · Choose who to move";
    case Stage::Destination: return "Teleport · Choose where";
    case Stage::Protector: return "Martyr · Choose who takes the damage";
    case Stage::Client: return "Martyr · Choose who to protect";
    case Stage::Offering: return "Sacrifice · Choose who to sacrifice";
    case Stage::Revive: return "Sacrifice · Choose who to revive";
    case Stage::Push: return "Displacement · Choose who to push";
    default: return {};
  }
}

static std::string Prompt(const Preview& p,const Army& army,Turn turn) {
  auto u = Find(army,p.target);
  if (turn.aim || p.action == Action::Cast) {
    auto text = p.text;
    std::replace(text.begin(),text.end(),'\n',' ');
    if (text.ends_with('.')) text.pop_back();
    if (p.direction >= 0) return "Displacement · Push "+(u ? u->name : "target");
    auto question = Question(turn.stage);
    if (!question.empty()) {
      if (p.action == Action::None && !text.empty()) return question+" · "+text;
      if (turn.stage == Stage::Destination) return question+" · Use stick";
      if (u) question += ": "+u->name;
      return question;
    }
    if (p.areaSpell && p.action == Action::Cast) {
      int enemy = 0, friendly = 0;
      for (auto& unit : army)
        if (InArea(p,unit)) ++(unit.enemy ? enemy : friendly);
      if (enemy) text += "  ·  "+std::to_string(enemy)+(enemy == 1 ? " enemy" : " enemies");
      if (friendly) text += "  ·  "+std::to_string(friendly)+" friendly";
      if (!enemy && !friendly) text += "  ·  No visible targets";
    }
    if (!text.empty()) return text;
    return p.action == Action::Cast ? "Cast here" : "Choose a target";
  }
  switch (p.action) {
    case Action::Move: return "Move here";
    case Action::Approach: return u ? "Move toward "+u->name : "Move partway";
    case Action::Shoot: case Action::Attack: return AttackText(p,u);
    case Action::Cast: break;
    case Action::Area: return "Attack area: "+p.text;
    case Action::None:
      if (u) return u->enemy ? "Can't reach: "+u->name : u->name;
      return "Can't reach";
  }
  return {};
}

static Paint::Color Banner(unsigned owner) {
  constexpr Paint::Color flags[]{{159,38,30},{31,68,158},{30,108,47},
                                 {165,73,8},{109,51,147},{4,103,107}};
  return owner < std::size(flags) ? flags[owner] : Paint::Color{73,73,73};
}

struct Badge {
  explicit Badge(int count) : label(std::to_string(count)), width(Paint::Width(Paint::Type::Read,label)+16) {}
  std::string label;
  int width;
  Rect box;
  Paint::Canvas canvas;

  void Place(Point p,bool above,bool target,const std::vector<Rect>& placed) {
    int w = width;
    int gap = target ? 13 : 3; // clear the arms of the crosshair
    int best = INT32_MAX;
    for (int y : {gap,gap-28,gap+28,gap-56}) for (int x : {0,-w/2,w/2,-w,w}) {
      Rect r{std::clamp(p.x+x-w/2,3,637-w),std::clamp(p.y+y,above ? 48 : 3,above ? 451 : 406),w,26};
      int cost = x*x+(y-gap)*(y-gap);
      if (target && r.Inset(-12).Contains(p)) cost += 5000;
      for (auto other : placed) {
        auto overlap = r.Inset(-2).Clip(other);
        if (overlap.w > 0 && overlap.h > 0) cost += 10000+overlap.w*overlap.h;
      }
      if (cost < best) { best = cost; box = r; }
    }
  }
};
class Battle final : public Layer {
 public:
  const char* Name() const override { return "battle"; }
  bool Active() const override { return game::Here().screen == game::Screen::Battle; }

  void Press(Button b) override {
    if (b == L3 || b == R3) return Zoom(b == R3 ? 1 : -1,Pointer());
    if (turn.automatic) {
      if (b == A || b == B) { Consume(b); CommandButton(Command::Auto); }
      return;
    }
    if (b == A && ready && !committing && !overview && preview.action != Action::None)
      return Commit();
    if (!Ready()) return;
    if (IsDirection(b)) return Seek(b);
    if (b == B) {
      if (turn.aim) return CommandButton(Command::Cancel);
      return Jump(Find(army,turn.actor));
    }
    if (b == X && preview.target) {
      auto target = Find(army,preview.target);
      if (target && target->count) Explain(turn,preview);
      return;
    }
    if (b == Y && !turn.aim) { defending = true; Changed(); }
    if (b == R1 && !turn.aim) return OpenSpells();
    if (b == L2 && !turn.aim && preview.target) return Aim(preview.at,true);
    if (b == Start) return BattleGameMenu(turn);
    if (b == R2 && Buttons().Down(Select)) {
      Consume(Select);
      return BattleSave(turn,SaveName());
    }
  }
  void Tap(Button b) override {
    if (b == Y && defending) { EndHold(); CommandButton(Command::Wait); }
    if (b == L1 && Ready()) Seek(b);
    if (b == Select && Ready()) BattleMenu(turn);
  }
  void Hold(Button b) override {
    if (b == Y && defending) { EndHold(); CommandButton(Command::Defend); }
    if (b == L1 && Ready()) {
      game::Order([this,t=turn](game::Guest& g) {
        if (t != Current(game::Inspect()) || !Ready() || !Buttons().Down(L1) || &ActiveLayer() != this) return;
        ReadStats(g,army);
        overview = true;
        HidePointer();
        Hud::Strip("");
        Changed();
      });
    }
  }
  void Release(Button b) override {
    if (b == L1 && overview) { overview = false; restore = true; Changed(); }
  }
  void Repeat(Button b) override {
    if (IsDirection(b)) Press(b);
  }
  void Leave() override {
    EndHold();
    Release(L1);
    HidePointer();
    if (game::Here().battle != turn.window) {
      turn = {};
      army.clear();
      badges.clear();
      ready = false;
    }
    restore = true;
  }
  void Tick(const Pad& pad,float seconds) override {
    fight::Update(game::Here().battle);
    auto now = Current(game::Here());
    if (now != turn) {
      EndHold();
      Release(L1);
      turn = now;
      roster.Drop();
      if (turn.Ready() || !turn.window) army.clear();
      preview = {};
      choices.clear();
      ready = false;
      restore = false;
      HidePointer();
      Hud::Strip("");
      badges.clear();
      hold.Drop();
      status.Drop();
      acting.Drop();
      actorBox = {};
    }
    if (!turn.Ready() || pending || committing || overview) return;
    if (!ready) return Begin();
    if (restore || Pointer() != preview.at) {
      restore = false;
      return Aim(preview.at);
    }
    Move(pad.right.Centered() ? pad.left : pad.right,seconds);
  }

  void Draw() override;
  std::string Inspect() const override;
  Guide Help() const override {
    return {{{Up},"","Jump to creature"},{{},"Either stick","Aim on ground"},
            {{A},"","Give order"},{{B},"","Cancel spell / return"},
            {{X},"","Creature card"},{{Y},"","Wait","Defend"},{{L1},"","Next target","Turn order"},
            {{L2},"","Attack type / side"},{{R1},"","Spells"},
            {{R2},"","","Faster animations"},{{L3,R3},"","Zoom out / in"},
            {{Start},"","Game menu"},{{Select,R2},"","Save"},{{Select},"","Battle menu","Guide"}};
  }

 private:
  Turn turn;
  Army army;
  Preview preview;
  Choices choices;
  std::vector<std::unique_ptr<Badge>> badges;
  std::vector<size_t> drawOrder;
  Paint::Canvas status, hold, stand, targetMark, roster, arrow, acting;
  std::string actorLabel;
  Point actorFeet;
  int actorWidth = 0;
  Rect actorBox;
  bool overview = false, committing = false;
  bool pending = false, ready = false, restore = false, defending = false;
  float rx = 0, ry = 0;
  uint64_t entryUs = 0;
  int probes = 0;
  View badgeView;
  bool stripAbove = false, bottomCrowded = false, laidOut = false;
  void PlaceBadges(View);

  bool Ready() const { return ready && !pending && !committing && !overview && turn.Ready() && turn == Current(game::Here()); }
  void EndHold() { if (defending) Changed(); defending = false; }
  void CommandButton(Command cmd) { game::combat::Press(turn,cmd); }

  void Begin() {
    pending = true;
    game::Order([this,t=turn](game::Guest& g) {
      pending = false;
      if (t != Current(game::Inspect()) || &ActiveLayer() != this) return;
      auto then = SDL_GetTicksNS();
      probes = 0;
      army = Creatures(g,t);
      PreferAttack(g,t);
      auto actor = Find(army,t.actor);
      Point start = actor ? actor->pick : t.field.Bounds().Center();
      actorFeet = actor ? actor->feet : start;
      actorLabel = actor ? (actor->count > 1 ? std::to_string(actor->count)+" " : "")+actor->name : "";
      actorWidth = Paint::Width(Paint::Type::Read,actorLabel)+72;
      // Prefer a nearby, reachable opponent; a move is never an attack.
      std::stable_sort(army.begin(),army.end(),[start](const Unit& a,const Unit& b) {
        auto distance = [start](Point p) {
          auto d = p-start;
          return d.x*d.x+d.y*d.y;
        };
        return distance(a.pick) < distance(b.pick);
      });
      laidOut = false;
      for (auto& u : army) badges.push_back(std::make_unique<Badge>(u.count));
      Show(First(g,start));
      entryUs = (SDL_GetTicksNS()-then)/1000;
    });
  }
  Preview First(game::Guest& g,Point start) {
    if (turn.stage == Stage::Destination) {
      auto source = Find(army,turn.source);
      return Hover(g,turn,source ? source->pick : start);
    }
    // Put a fallen hero first, then the nearest fallen stack,
    // before partial losses in a living stack.
    if (turn.remains) {
      for (bool hero : {true,false}) for (auto& u : army) {
        if (u.count || u.fallenHero != hero) continue;
        auto p = Probe(g,u);
        if (u.eligibility == Eligibility::Good) return p;
      }
    }
    for (auto& u : army) {
      if (!u.count || (!turn.aim && !u.enemy)) continue;
      auto p = Probe(g,u);
      if (u.eligibility == Eligibility::Good) return p;
    }
    return Hover(g,turn,start);
  }
  Preview Probe(game::Guest& g,Unit& u) {
    ++probes;
    auto p = Hover(g,turn,u.pick);
    bool good = p.target == u.id && (turn.aim ? p.action == Action::Cast : p.Attack());
    u.eligibility = good ? Eligibility::Good : Eligibility::Bad;
    return p;
  }
  void Show(Preview p) {
    ready = true;
    if (preview.target != p.target) choices.clear();
    if (preview.target != p.target || preview.areaSpell != p.areaSpell || preview.area != p.area) {
      laidOut = false;
      for (auto& badge : badges) badge->canvas.Drop();
    }
    if (p.direction != preview.direction) arrow.Drop();
    preview = std::move(p);
    PlacePointer(preview.at);
    // If everyone fits at 1x, don't throw the other side offscreen
    // each time the cursor crosses the field.
    if (!turn.remains && CurrentView().step == 1 && preview.target) {
      int top = preview.at.y-110, bottom = preview.at.y+24;
      for (auto& u : army) {
        top = std::min(top,u.feet.y-110);
        bottom = std::max(bottom,u.feet.y+24);
      }
      if (bottom-top <= Display.h) Follow({preview.at.x,(top+bottom)/2});
    }
    Hud::Strip(Prompt(preview,army,turn),preview.action != Action::None);
  }
  void Commit() {
    committing = true;
    game::Order([this,t=turn,shown=preview](game::Guest& g) {
      if (&ActiveLayer() == this && !Confirm(g,t,shown)) {
        Hud::Toast("Target changed");
        restore = true;
      }
      committing = false;
    });
  }
  void Aim(Point at,bool rotate=false) {
    pending = true;
    game::Order([this,t=turn,at,rotate](game::Guest& g) {
      pending = false;
      if (committing || t != Current(game::Inspect()) || &ActiveLayer() != this) return;
      auto target = Find(army,preview.target);
      if (rotate && target) return Show(Cycle(g,t,*target,preview,choices));
      if (at != preview.at) ResetChoice(g);
      Show(Hover(g,t,at));
    });
  }
  void Move(Stick stick,float dt) {
    auto [x,y] = stick;
    if (stick.Centered()) { rx = ry = 0; return; }
    auto scale = std::hypot(x,y)*510*dt*CurrentView().source.w/Display.w;
    rx += x*scale;
    ry += y*scale;
    Point d{int(rx),int(ry)};
    rx -= d.x;
    ry -= d.y;
    Point p = turn.field.Bounds().Clamp(preview.at+d);
    if (p != preview.at) Aim(p);
  }
  void Jump(const Unit* u) { if (u) Aim(u->pick); }
  void ResetChoice(game::Guest& g) {
    if (choices.empty()) return;
    choices.clear();
    PreferAttack(g,turn);
  }
  void Seek(Button b) {
    pending = true;
    game::Order([this,t=turn,b](game::Guest& g) {
      pending = false;
      if (committing || t != Current(game::Inspect()) || &ActiveLayer() != this) return;
      ResetChoice(g);
      if (b == L1) return Next(g);
      while (auto u = Nearest(army,preview,b,t.aim)) {
        auto p = Probe(g,*u);
        if (!t.aim || u->eligibility == Eligibility::Good) return Show(std::move(p));
      }
      // A failed probe also changed the native highlight.
      Show(Hover(g,t,preview.at));
    });
  }
  void Next(game::Guest& g) {
    auto it = std::find_if(army.begin(),army.end(),[this](auto& u){ return u.id == preview.target; });
    const Unit* fallback = nullptr;
    for (size_t i=0; i<army.size(); ++i) {
      if (it != army.end()) ++it;
      if (it == army.end()) it = army.begin();
      if (!turn.aim && !it->enemy) continue;
      if (!fallback && !turn.aim) fallback = &*it;
      if (it->eligibility == Eligibility::Bad) continue;
      auto p = Probe(g,*it);
      if (it->eligibility == Eligibility::Good) return Show(std::move(p));
    }
    Show(Hover(g,turn,fallback ? fallback->pick : preview.at));
  }
};

static void DrawPush(int sector) {
  using namespace Paint;
  // Release uses (-cos, sin) in world coordinates. Project the
  // direction to the same isometric plane as the creature's feet.
  double angle = (sector-2)*3.14159265/8;
  double x = std::cos(angle), y = .5*std::sin(angle);
  double length = std::hypot(x,y);
  x /= length;
  y /= length;
  for (int border : {1,0}) {
    for (int i=0; i<30; ++i) {
      int w = i<17 ? 2 : (30-i)*3/4;
      for (int j=-w; j<=w; ++j) {
        int px = 54+int(std::round((i+19)*x-j*y));
        int py = 54+int(std::round((i+19)*y+j*x));
        Fill({px-1-border,py-1-border,3+2*border,3+2*border},border ? Colors::Ink : Colors::Gold);
      }
    }
  }
}

// Keep each count at its own feet. Give the target and actor first
// choice of space and draw them last if a crush forces an overlap.
void Battle::PlaceBadges(View view) {
  auto aim = view.ToScreen(preview.at);
  if (!laidOut || view != badgeView) {
    int top = Display.h, bottom = 0;
    for (auto& u : army) {
      auto p = view.ToScreen(u.feet);
      if (!u.count || !Display.Contains(p)) continue;
      top = std::min(top,p.y);
      bottom = std::max(bottom,p.y);
    }
    bottomCrowded = bottom > 405 && top >= 85;
  }
  Hud::RaiseStrip(bottomCrowded && aim.y >= 72);
  bool above = Hud::StripOnTop();
  // Keep the damage prediction intact. Only add a name when following
  // the target has taken the acting stack out of the picture.
  Rect label;
  if (!actorLabel.empty() && !Display.Contains(view.ToScreen(actorFeet))) {
    label = {632-actorWidth,above ? 436 : 8,actorWidth,34};
    if (label.Inset(-70).Contains(aim)) label.x = 8;
  }
  if (laidOut && view == badgeView && above == stripAbove && label == actorBox) return;
  actorBox = label;
  badgeView = view;
  stripAbove = above;
  laidOut = true;
  auto priority = [&](size_t i) {
    auto& u = army[i];
    if (u.id == preview.target || (preview.areaSpell && InArea(preview,u))) return 2;
    return u.id == turn.actor ? 1 : 0;
  };
  drawOrder.clear();
  for (size_t i=0; i<army.size(); ++i)
    if (army[i].count && Display.Contains(view.ToScreen(army[i].feet))) drawOrder.push_back(i);
  std::stable_sort(drawOrder.begin(),drawOrder.end(),[&](size_t a,size_t b) {
    return priority(a) < priority(b);
  });

  std::vector<Rect> placed;
  if (actorBox.w) placed.push_back(actorBox);
  for (auto it=drawOrder.rbegin(); it!=drawOrder.rend(); ++it) {
    auto& badge = *badges[*it];
    auto p = view.ToScreen(army[*it].feet);
    badge.Place(p,above,army[*it].id == preview.target,placed);
    placed.push_back(badge.box);
  }
}

void Battle::Draw() {
  using namespace Paint;
  if (overview) {
    DimScreen();
    roster.Paint({12,11,616,458},[&]{ DrawOrder(turn,army); });
    return roster.Show();
  }
  if (!ready) {
    fight::Draw(army,Pointer());
    status.Paint({8,436,320,36},[&] {
      auto text = turn.automatic ? "Auto combat · A or B to stop" : turn.phase == 4 ? "Enemy turn…" :
                  turn.phase == 6 ? "Battle over" : "Battle in progress…";
      Plate({0,0,Width(Type::Read,text)+24,36},14,Colors::Shade);
      Text(Type::Read,{12,5},text);
    });
    return status.Show();
  }
  auto view = CurrentView();
  PlaceBadges(view);
  // Marks grow with the creatures, but don't get too small to see.
  auto larger = [&](int size) { return std::max(size,view.Zoomed(size)); };
  if (auto target = Find(army,preview.target); target && Display.Contains(view.ToScreen(target->feet))) {
    auto p = view.ToScreen(target->feet);
    if (preview.direction >= 0) {
      int y = std::clamp(p.y,66,380);
      arrow.Paint({std::clamp(p.x,54,586)-54,y-54,108,108},[&]{ DrawPush(preview.direction); });
      arrow.Show();
    } else {
      // Flank the sprite rather than drawing over its face or weapon.
      int gap = larger(32), center = gap+12;
      targetMark.Paint({p.x-center,p.y-larger(13)-13,2*center,24},[&] {
        for (int side : {-1,1}) {
          for (int n=0; n<10; ++n) {
            int x = center+side*(gap+n);
            Fill({x-1,10-n,3,6+n*2},Colors::Ink);
          }
          for (int n=0; n<10; ++n)
            Fill({center+side*(gap+n),12-n,1,2+n*2},Colors::Gold);
        }
      });
      targetMark.Show();
    }
  }
  if (preview.action == Action::Attack) {
    auto p = view.ToScreen(preview.stand);
    int w = larger(30), h = larger(12);
    stand.Paint({p.x-w/2,p.y-h/2+1,w,h},[&] {
      Plate({0,0,w,h},h/2,Colors::Ink,Colors::Gold);
      Plate({3,3,w-6,h-6},h/2-3,Colors::Gold);
    });
    stand.Show();
  }
  for (auto i : drawOrder) {
    auto& u = army[i];
    auto& badge = *badges[i];
    badge.canvas.Paint(badge.box,[&] {
      bool lit = u.id == preview.target || (preview.areaSpell && InArea(preview,u));
      auto rim = lit ? Colors::Gold : u.id == turn.actor ? Colors::Text : Colors::Ink;
      Plate({0,0,badge.width,26},6,rim);
      Plate({2,2,badge.width-4,22},4,Banner(u.owner));
      Text(Type::Read,{8,0},badge.label,Colors::Text);
    });
    badge.canvas.Show();
  }
  if (actorBox.w) {
    acting.Paint(actorBox,[&] {
      Plate({0,0,actorWidth,34},12,Colors::Shade);
      Text(Type::Read,{10,4},"Now",Colors::Gold);
      Text(Type::Read,{60,4},actorLabel);
    });
    acting.Show();
  }
  fight::Draw(army,Pointer(),actorBox);
  if (defending) {
    hold.Paint({8,52,268,36},[&] {
      Plate({0,0,268,36},10,Colors::Shade);
      Key({6,6},Y);
      Text(Type::Read,{40,5},turn.waited ? "Hold to defend" : "Wait · hold to defend");
    });
    hold.Show();
  }
}

std::string Battle::Inspect() const {
  std::ostringstream out;
  out << "phase=" << turn.phase << " auto=" << turn.automatic << " ready=" << Ready()
      << " board=" << std::hex << turn.board << " actor=" << turn.actor << " aim=" << turn.aim
      << " target=" << preview.target << std::dec << " stand=" << preview.stand.x << "," << preview.stand.y
      << " stage=" << int(turn.stage) << " direction=" << preview.direction
      << " mode=" << preview.mode << " turns=" << preview.turns
      << " choices=" << choices.size() << " probes=" << probes << " entry_us=" << entryUs
      << " overview=" << overview << " text=" << preview.text;
  if (ready) for (auto& u : army)
    out << "\n" << std::hex << u.id << std::dec << " " << u.name << " at=" << u.feet.x << "," << u.feet.y
        << " size=" << u.size << " enemy=" << u.enemy
        << (u.maximum ? " speed="+std::to_string(u.speed)+" hp="+std::to_string(u.hp)+"/"+std::to_string(u.maximum) : "");
  if (ready && laidOut) {
    out << "\nhidden flags=" << hiddenFlags;
    for (auto i : drawOrder) {
      auto r = badges[i]->box;
      auto p = badgeView.ToScreen(army[i].feet);
      out << "\nbadge " << r.x << " " << r.y << " " << r.w << " " << p.x << " " << p.y
          << " owner=" << army[i].owner << " id=" << std::hex << army[i].id << std::dec;
    }
  }
  if (ready && actorBox.w) out << "\nnow: " << actorLabel;
  out << fight::Lines();
  return out.str();
}

Layer& BattleLayer() { static Battle layer; return layer; }
}
