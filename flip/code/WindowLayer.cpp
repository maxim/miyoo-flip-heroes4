// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#include "Caption.h"
#include "Caravans.h"
#include "Counts.h"
#include "Defaults.h"
#include "Hud.h"
#include "Input.h"
#include "Panel.h"
#include "Pointer.h"
#include "RandomMap.h"
#include "Settings.h"
#include "Shop.h"
#include "StandIn.h"
#include "Stats.h"
#include "Targets.h"
#include "View.h"
#include "game/Creature.h"
#include "game/Kingdom.h"
#include "game/Picture.h"
#include "game/Screen.h"
#include "game/Slider.h"
#include <SDL3/SDL.h>
#include <algorithm>
#include <climits>
#include <cmath>
#include <iomanip>
#include <map>
#include <sstream>
#include <utility>

namespace flip {
using enum Button;
namespace key = game::key;

// Moves a highlight between whatever the game's windows have to press. The
// right stick is still a mouse, and hides the highlight until the D-pad
// is used again.
class Windows final : public MouseLayer {
 public:
  const char* Name() const override { return "window"; }

  bool Active() const override {
    using enum game::Screen;
    auto screen = game::Here().screen;
    return screen == MainMenu || screen == Dialog || screen == Town;
  }

  void Press(Button b) override {
    if (Input::Dragging()) { waiting = b; return; } // the mouse is busy
    if (IsDirection(b)) return Move(b);
    if (ShowingPointer() && (b == A || b == X)) return MouseLayer::Press(b == X ? B : A);
    switch (b) {
      case A: return Act();
      case B: return Back();
      case X: return Carrying() ? Drop(true) : Explain();
      case Y: return DoObvious();
      case L2: return Turn(-1);
      case R2: return Turn(1);
      case Start: return Finish();
      case L1: return InTown() ? Recruit() : OnWorldMap() ? Magnify(-1) : Page(-1);
      case R1: return InTown() ? MoveEveryone() : OnWorldMap() ? Magnify(1) : Page(1);
      case L3: return OnWorldMap() ? Magnify(-1) : Resize(-1);
      case R3: return OnWorldMap() ? Magnify(1) : Resize(1);
      default: return;
    }
  }
  void Tap(Button b) override {
    if (Input::Dragging()) return;
    const Target* menu = Named("Town Menu");
    if (b == Select && root && root.Table() == game::vt::NewMap) return ShowRandomMap();
    if (b == Select && menu) {
      Remember("Town");
      return Input::Click(menu->spot);
    }
    Release(b);
  }
  void Release(Button b) override {
    repeats = 0;
    MouseLayer::Release(b == X ? B : b);
  }
  void Repeat(Button b) override {
    ++repeats;
    if (IsDirection(b)) Move(b);
  }

  void Tick(const Pad& pad, float seconds) override {
    if (!Input::Dragging()) {
      MouseLayer::Tick(pad, seconds);
      Steer(pad.left, seconds);
    }
    Watch();
    if (waiting != Button::Count && Settled()) Press(std::exchange(waiting, Button::Count));
  }

  void Draw() override {
    DrawRoute(root);
    if (ShowingPointer()) return;
    Rect on = Focused() && !OnWorldMap() ? OnScreen(Focused()->box) : Rect{};
    if (on.w) Paint::Highlight(on);
    counts.Draw(everything,Caption::Above(on));
    if (Focused() && Carrying()) load.Draw(on);
    caption.Draw(on);
  }

  void Leave() override {
    MouseLayer::Leave();
    Wait();
  }
  void Cover() override { MouseLayer::Leave(); } // still carrying, still here

  Guide Help() const override {
    Guide guide;
    if (!OnWorldMap()) guide.push_back({{Up},"","Move"});
    for (auto& [button,label] : caption.Hints())
      if (button != B && !(InTown() && IsForTown(button))) guide.push_back({{button},"",label});
    guide.push_back({{B},"",Carrying() ? "Put back" : "Back"});
    if (Focused() && WareOn(Focused()->window)) guide.push_back({{L1,R1},"","One less / more"});
    else if (OnWorldMap()) guide.push_back({{L1,R1},"","Closer / farther"});
    else if (!bars.empty()) guide.push_back({{L1,R1},"","Page up / down"});
    if (InTown()) guide.push_back({{Y},"","Build"});
    if (InTown()) guide.push_back({{L1},"","Recruit"});
    if (InTown() && ToOtherArmy()) guide.push_back({{R1},"","Move all to the other army"});
    if (InTown()) guide.push_back({{L2,R2},"","Other town"});
    if (HasStats(root)) guide.push_back({{L2,R2},"","Next in the army"});
    if (InTown()) guide.push_back({{Select},"","Everything here"});
    guide.push_back({{Start},"","Done"});
    if (!OnWorldMap()) guide.push_back({{L3,R3},"","Zoom out / in"});
    guide.push_back({{},"Right stick","Mouse pointer"});
    return guide;
  }

  std::string Inspect() const override {
    std::ostringstream all;
    all << "on=" << std::quoted(Focused() ? Focused()->name : "") << "\nsays " << std::quoted(caption.Name());
    for (auto& [button,label] : caption.Hints()) all << " " << std::quoted(label);
    for (auto& t : targets) {
      auto [x,y,w,h] = t.box;
      all << "\n" << t.window.Class() << " " << x << " " << y << " " << w << " " << h
          << " at " << t.spot.x << " " << t.spot.y << " " << std::quoted(t.name);
    }
    return all.str();
  }

 private:
  const Target* Focused() const {
    return focus >= 0 && focus < int(targets.size()) ? &targets[focus] : nullptr;
  }

  static Rect OnScreen(Rect box) {
    auto a = CurrentView().ToScreen({box.x,box.y});
    auto b = CurrentView().ToScreen({box.Right()-1,box.Bottom()-1});
    return {a.x, a.y, b.x-a.x+1, b.y-a.y+1};
  }

  // --- Keeping up with the game ---

  // Changes whenever something appears, moves, or gets greyed out. Only
  // reading, so it's cheap enough to do a few times a second.
  static void Mix(uint64_t& sum, game::Window w, int& left) {
    for (auto child : w.Children()) {
      if (--left < 0) return;
      auto r = child.Bounds();
      uint64_t state = child.id*31ull + r.x*7 + r.y*4099 + r.w*65537 + r.h + (child.Enabled() ? 0 : 1ull<<40);
      sum = (sum^state)*0x100000001B3ull;
      Mix(sum, child, left);
    }
  }

  static uint64_t Sum(game::Window w) {
    uint64_t sum = 0xCBF29CE484222325ull;
    int left = 2000;
    Mix(sum, w, left);
    return sum;
  }

  void Watch() {
    constexpr uint64_t pause = 120;
    auto now = SDL_GetTicks();
    auto front = game::Here().front;
    // Whatever is being dragged holds the mouse, so nothing else would
    // seem to be there.
    if (Input::Dragging() || Buttons().Down(A)) return LookAgain();
    if (toMark.window && now > markAt && front == root) Mark();
    if (moreAt && now > moreAt && front == root) {
      moreAt = 0;
      return HasStats(root) ? ShowStats(root, topic) : ShowTexts();
    }
    if (now < nextLook || pending || !Painted(front)) return;
    nextLook = now+pause;

    auto sum = Sum(front);
    if (front == root && sum == signature) return;
    signature = sum;
    pending = true;
    game::Order([this,front](game::Guest& guest) {
      pending = false;
      if (game::Inspect().front == front) Look(guest, front);
    });
  }

  // Whether it has looked since the last thing that was done.
  bool Settled() const { return signature && !pending && !Input::Dragging(); }

  void Look(game::Guest& guest, game::Window front) {
    if (front.Table() == game::vt::MainMenu) SetDefaults(guest);
    if (ShowSettings(guest, front)) return Wait();
    if (StandIn(guest, front, Topic(front))) return Wait();

    bool opened = front != root;
    if (opened) kind = front.Class();
    auto held = Focused() ? Focused()->window : game::Window{};

    root = front;
    everything = FindTargets(guest, front);
    Sift();
    bars = FindScrollbars(front);
    int next = -1;
    for (int i = 0; i < int(targets.size()); ++i)
      if (!opened && targets[i].window == held) next = i;
    if (auto* moved = Named(putDown); moved && !putDown.empty()) next = int(moved-targets.data());
    putDown.clear();
    if (next < 0) next = opened ? First() : Nearest(targets, focusBox.Center());
    // It starts on what A is for, as our cards do: not on a refusal, or
    // on a picture that only explains itself.
    if (opened && next >= 0 && (targets[next].window.HasKey(key::Escape) || targets[next].kind == Target::Kind::Picture))
      if (auto* okay = WithKey(key::Enter)) next = int(okay-targets.data());
    Land(next);
  }

  // An empty place is only good for putting something down, and then
  // there's nothing else to do. Leaving out the rest saves many presses.
  void Sift() {
    using enum Target::Kind;
    targets = everything;
    std::erase_if(targets, [this](const Target& t) {
      if (!Carrying()) return t.kind == Slot && t.name.empty();
      bool alike = t.window.Table() == carried.window.Table();
      bool hero = t.window.Table() == game::vt::DropTarget && !t.name.empty(); // can be given an artifact
      return !alike && !hero;
    });
  }

  // The same place, in the new list.
  void SiftAround(game::Window here) {
    Sift();
    for (int i = 0; i < int(targets.size()); ++i)
      if (targets[i].window == here) return Land(i);
    Land(Nearest(targets, focusBox.Center()));
  }

  // Where the player left off in this kind of window, or what it's asking for.
  int First() const {
    if (AboutScenarios()) return FirstScenario();
    if (HasStats(root)) // it opens on the one that was pressed
      if (auto* pressed = Named(topic); pressed && IsStack(*pressed)) return int(pressed-targets.data());
    if (root.Table() == game::vt::CombatResults)
      if (auto* okay = WithKey(key::Enter)) return int(okay-targets.data());
    auto last = memory.find(kind);
    Point spot = last == memory.end() ? Point{} : last->second.box.Center();
    // Never on what changes the formation. A would go through with it.
    if (int stack = HasStats(root) ? Nearest(targets, spot, IsStack) : -1; stack >= 0) return stack;
    int near = Nearest(targets, spot);
    if (last != memory.end()) {
      if (near >= 0 && targets[near].name == last->second.name) return near;
      for (int i = 0; i < int(targets.size()); ++i)
        if (targets[i].name == last->second.name) return i;
    }
    constexpr size_t few = 4; // more, and it isn't about the name
    for (int i = 0; i < int(targets.size()) && targets.size() <= few; ++i)
      if (targets[i].kind == Target::Kind::Edit) return i;
    return near; // a stack that was split has another name now
  }

  // The chosen map in the list, or what starts the game.
  int FirstScenario() const {
    for (int i = 0; i < int(targets.size()); ++i)
      if (IsRow(targets[i]) && targets[i].window.Down()) return i;
    return Obvious() ? int(Obvious()-targets.data()) : 0;
  }

  // Something of ours is over the game's window, or it's about to close.
  void Wait() {
    root = {};
    everything.clear();
    targets.clear();
    bars.clear();
    focus = -1;
    signature = 0;
    waiting = Button::Count;
    carried = {};
    toMark = {};
    marked = {};
    caption.Say("", {});
  }

  void Land(int next) {
    focus = next;
    Changed();
    if (auto* on = Focused()) {
      focusBox = on->box;
      memory[kind] = {on->name, on->box};
      if (!ShowingPointer()) Reveal(on->box);
      if (HasMark(*on) && !IsMarked(*on)) {
        constexpr uint64_t rest = 150; // not everything on the way
        toMark = *on;
        markAt = SDL_GetTicks()+rest;
      }
    }
    Describe();
  }

  // Some windows have a mark of their own, and their buttons and texts
  // are about whatever has it. So it follows the highlight, and stays
  // on the last of its kind.
  bool HasMark(const Target& t) const {
    if (Carrying() || ShowingPointer()) return false;
    return (AboutScenarios() && IsRow(t)) || (HasStats(root) && IsStack(t));
  }
  bool IsMarked(const Target& t) const { return IsRow(t) ? t.window.Down() : t.window == marked; }

  void Mark() {
    if (!toMark.window) return;
    marked = toMark.window;
    Input::Click(toMark.spot);
    toMark = {};
    LookAgain();
  }

  // Scrolls no further than it has to, so the window stays put while the
  // highlight moves around inside what's already on the screen.
  static void Reveal(Rect box) {
    constexpr int margin = 40;
    auto view = CurrentView().source;
    Point middle = view.Center();
    auto shift = [](int low, int high, int from, int to) {
      if (high-low >= to-from) return (low+high-from-to)/2;
      return low < from ? low-from : high > to ? high-to : 0;
    };
    middle.x += shift(box.x-margin, box.Right()+margin, view.x, view.Right());
    middle.y += shift(box.y-margin, box.Bottom()+margin, view.y, view.Bottom());
    Follow(middle);
  }

  void Describe() {
    if (OnWorldMap()) return caption.Say("World map", {{Up,"Look around"}, {R1,"Closer"}, {Y,"Other level"}, {B,"Back"}});
    auto* on = Focused();
    if (!on) return caption.Say("", {{A,"Go on"}}); // a scene, like the one for winning
    Paint::HintsList hints;
    using enum Target::Kind;
    auto name = on->name;
    if (on->kind == Slot && Carrying() && Misfit(*on)) {
      name = carried.name+" doesn't fit here";
      hints = {{B,"Put back"}};
    } else if (on->kind == Slot && Carrying()) {
      bool back = on->window == carried.window;
      if (!back) name = Landing(*on);
      if (!back) hints = {{A,"Put down"}, {B,"Put back"}};
      else if (Opens(*on)) hints = {{A,"Look closer"}, {B,"Put back"}};
      else hints = {{A,"Put back"}};
      if (game::StackIn(carried.window).count > 1) hints.insert(hints.begin()+1, {X,"Split"});
    } else if (on->kind == Slot) {
      if (name.empty()) name = "Empty";
      else if (root.Table() == game::vt::Shop) hints = {{A,"Buy for them"}, {X,"Explain"}};
      else if (ToOtherArmy()) hints = {{A,"Pick up"}, {InTown() ? R1 : Y,"Move all"}, {X,"Explain"}};
      else hints = {{A,"Pick up"}, {X,"Explain"}};
      if (AtSpoils()) hints.insert(hints.begin()+1, {Y,"All to "+Keeper()});
    } else if (on->kind == Bar) {
      auto slider = game::Slider::Of(on->window);
      name += (name.empty() ? "" : ": ")+std::to_string(slider.value)+" of "+std::to_string(slider.most);
      hints = {{Left,"Less / more"}, {X,"Explain"}};
    } else if (IsCheckBox(*on)) {
      bool now = on->window.Down();
      name += now ? ": on" : ": off";
      hints = {{A,now ? "Turn off" : "Turn on"}, {X,"Explain"}};
    } else if (AboutScenarios()) {
      hints = {{X,"Read"}};
      if (auto* obvious = Obvious(); obvious && IsRow(*on) && on->window.Down()) hints.insert(hints.begin(), {A,obvious->name});
      else hints.insert(hints.begin(), {A,IsFolder(*on) ? "Open" : "Choose"});
      if (root.Table() == game::vt::NewMap) hints.push_back({Select,"Random map"});
    } else if (auto ware = WareOn(on->window)) {
      name += ", "+ware.price+" gold";
      if (ware.count) name += ": "+std::to_string(ware.count);
      hints = {{A,"Add one"}};
      if (ware.count) hints.push_back({L1,"One less"});
    } else {
      if (on->kind == Edit) hints = {{A,"Type"}};
      else if (on->kind != Picture) hints = {{A,"Choose"}};
      hints.push_back({X,"Explain"});
    }
    if (InTown() && !Carrying()) hints.insert(hints.end()-1, {Y,"Build"});
    if (InTown() && on->kind == Press) hints.insert(hints.end()-1, {L1,"Recruit"});
    if (auto* obvious = Obvious(); obvious && obvious != on && !hints.empty() && hints[0].second != obvious->name)
      hints.insert(hints.begin()+std::min<size_t>(1,hints.size()), {Y,obvious->name});
    caption.Say(name, std::move(hints));
  }

  // The rows of a list are the same kind of button, but wide.
  static bool IsCheckBox(const Target& on) {
    constexpr int widest = 44;
    return on.window.Table() == game::vt::Toggle && on.box.w <= widest;
  }
  static bool IsRow(const Target& on) {
    constexpr int narrowest = 500;
    return on.window.Table() == game::vt::Toggle && on.box.w >= narrowest;
  }

  // Among the scenarios, only a folder can't be gone on with.
  bool IsFolder(const Target& on) const {
    return root.Table() == game::vt::NewMap && IsRow(on) && on.window.Down() && !Obvious();
  }

  // Windows with a lot to read in small type.
  bool AboutScenarios() const {
    namespace vt = game::vt;
    auto t = root.Table();
    return t == vt::NewMap || t == vt::NewMapOptions || t == vt::Campaign || t == vt::Scenario || t == vt::ScenarioInfo;
  }

  // What putting it down here will do.
  std::string Landing(const Target& on) const {
    if (on.name.empty()) return "Move "+carried.name+" here";
    if (carried.window.Table() != on.window.Table()) return "Give to "+on.name; // an artifact
    auto from = game::StackIn(carried.window), to = game::StackIn(on.window);
    bool join = from && to && !from.hero && !to.hero && from.kind == to.kind;
    return (join ? "Join " : "Swap with ")+on.name;
  }

  // What was taken in a fight. Closing it hands whatever is left to the
  // first living hero, or else a dead one (6760D0, 7FB560).
  bool AtSpoils() const { return root && root.Table() == game::vt::Spoils; }
  std::string Keeper() const {
    std::string name;
    for (auto& t : everything) {
      auto stack = game::StackIn(t.window);
      if (!stack.hero) continue;
      if (!game::DeadHero(stack.id)) return t.name;
      if (name.empty()) name = t.name;
    }
    return name.empty() ? "the army" : name;
  }

  // --- The map of the whole world ---

  bool OnWorldMap() const { return root && root.Table() == game::vt::ViewWorld; }

  // The game pans it by dragging.
  void Pan(Button direction) {
    constexpr int stride = 180;
    if (Input::Dragging()) return;
    Point from{270,300}, to = from; // the middle of the map there
    (direction == Left || direction == Right ? to.x : to.y) += direction == Left || direction == Up ? stride : -stride;
    Input::Drag(from, to);
  }

  void Magnify(int direction) {
    constexpr const char* names[]{"Lowest Magnification","Medium Magnification","Highest Magnification"};
    for (int i = 0; i < 3; ++i) {
      auto* now = Named(names[i]);
      int next = i+direction;
      if (!now || !now->window.Down() || next < 0 || next > 2) continue;
      if (auto* button = Named(names[next])) Input::Click(button->spot);
      return LookAgain();
    }
  }

  void ShowOtherLevel() {
    for (auto name : {"View Underground","View Surface"})
      if (auto* button = Named(name)) Input::Click(button->spot);
    LookAgain();
  }

  // --- Moving ---

  void Move(Button direction) {
    if (OnWorldMap()) return Pan(direction);
    if (ShowingPointer()) {
      HidePointer();
      return Land(Nearest(targets, Pointer()));
    }
    if (!Focused()) return Land(Nearest(targets, {0,0}));
    if (Focused()->kind == Target::Kind::Bar && (direction == Left || direction == Right))
      return Slide(direction == Left ? -1 : 1);

    if (InTown()) {
      if (int next = NextInTown(direction); next >= 0) Land(next);
      return;
    }
    auto from = Focused()->box;
    int next = Neighbour(targets, from, direction, false);
    if (next < 0 && (direction == Up || direction == Down) && Scroll(direction == Up ? -1 : 1, false)) return;
    if (next < 0) next = Neighbour(targets, from, direction, true);
    if (next >= 0) Land(next);
  }

  // A town has its buildings above, and a board with the armies below.
  // Down goes through the buildings and then always to the armies, and
  // Up from there returns to the building.
  static constexpr int boardTop = 400;
  static bool OnBoard(const Target& t) { return t.box.Center().y > boardTop; }
  static bool IsBuilding(const Target& t) { return !OnBoard(t); }
  static bool IsSlot(const Target& t) { return t.kind == Target::Kind::Slot; }

  int NextInTown(Button direction) {
    auto from = Focused()->box;
    bool onBoard = OnBoard(*Focused()), sideways = direction == Left || direction == Right;
    auto here = onBoard ? OnBoard : IsBuilding;
    int next = Neighbour(targets, from, direction, false, here);
    if (next >= 0) return next;
    if (sideways) return Neighbour(targets, from, direction, true, here);
    if (direction == Up) return onBoard ? Nearest(targets, building.Center(), IsBuilding) : -1;
    if (onBoard) return -1;
    building = from;
    Point below = {from.Center().x,boardTop};
    int army = Nearest(targets, below, IsSlot);
    return army >= 0 ? army : Nearest(targets, below, OnBoard);
  }

  // Whether it had anywhere to go.
  bool SetBar(game::Window bar, int value) {
    auto slider = game::Slider::Of(bar);
    value = std::clamp(value, slider.least, slider.most);
    if (value == slider.value) return false;
    game::Order([this,front = root,bar,value](game::Guest& guest) {
      if (game::Inspect().front != front) return;
      game::Slider::Of(bar).Set(guest, value);
      Describe();
      LookAgain();
    });
    return true;
  }

  // A tenth of the way at a time, once it's clear that it's a long way.
  void Slide(int direction) {
    constexpr int patience = 8;
    auto slider = game::Slider::Of(Focused()->window);
    int step = repeats < patience ? 1 : std::max(1, (slider.most-slider.least)/10);
    SetBar(slider.window, slider.value+direction*step);
  }

  // The list the highlight is in, or the only one there is.
  bool Scroll(int direction, bool page) {
    game::Window near;
    int nearest = INT_MAX;
    for (auto bar : bars) {
      auto r = bar.Bounds();
      Point from = Focused() ? Focused()->box.Center() : Point{0,0};
      int away = std::abs(r.Clamp(from).x-from.x)+std::abs(r.Clamp(from).y-from.y);
      if (away < nearest) { nearest = away; near = bar; }
    }
    if (!near) return false;
    auto bar = game::Slider::Of(near);
    return SetBar(near, bar.value+direction*(page ? bar.page : 1));
  }
  void Page(int direction) {
    auto ware = Focused() ? WareOn(Focused()->window) : Ware{};
    if (!ware) { Scroll(direction, true); return; }
    PressInside(direction < 0 ? ware.less : ware.more);
  }

  // One of the game's buttons that the highlight can't stand on.
  void PressInside(game::Window button) {
    game::Order([front = root,button](game::Guest& guest) {
      if (game::Inspect().front == front) button.Press(guest);
    });
    LookAgain();
  }

  // The left stick is a second D-pad here.
  void Steer(Stick stick, float seconds) {
    constexpr float tilt = 0.45f, wait = 0.32f, pace = 0.1f;
    Button direction = Button::Count;
    if (std::abs(stick.x) > tilt && std::abs(stick.x) >= std::abs(stick.y)) direction = stick.x > 0 ? Right : Left;
    else if (std::abs(stick.y) > tilt) direction = stick.y > 0 ? Down : Up;

    untilStep -= seconds;
    if (direction != Button::Count && (direction != steering || untilStep <= 0)) {
      untilStep = direction == steering ? pace : wait;
      Move(direction);
    }
    steering = direction;
  }

  void Resize(int direction) {
    Point middle = ShowingPointer() || !Focused() ? Pointer() : Focused()->box.Center();
    Zoom(direction, middle);
  }

  // --- Pressing ---

  void Act() {
    auto* on = Focused();
    if (Input::Dragging()) return;
    Mark();
    // Nothing to choose: leave the scene, but only one that was looked at.
    if (!on && root && root == game::Here().front) return Back();
    if (!on) return;
    if (on->kind == Target::Kind::Edit) return Write(on->window);
    if (Carrying()) return Drop(false);
    if (auto ware = WareOn(on->window)) return PressInside(ware.more);
    // "Accept" is no title for what comes of it.
    if (!on->window.HasKey(key::Enter)) Remember(on->name);
    // The second press on the same map goes on with it.
    if (IsRow(*on) && on->window.Down() && Obvious()) return Input::Click(Obvious()->spot);
    if (IsFolder(*on)) return Open(*on);
    // In the shop, a click says who the things are for.
    bool canCarry = on->kind == Target::Kind::Slot && root.Table() != game::vt::Shop;
    Point spot = on->spot;
    if (canCarry && !on->name.empty()) PickUp(*on);
    Input::Click(spot);
    LookAgain();
  }

  // The list then has other rows, and starts over.
  void Open(const Target& folder) {
    Input::Click(folder.spot,false,true);
    root = {};
    LookAgain();
  }

  void Remember(std::string name) {
    constexpr uint64_t patience = 2000;
    topic = std::move(name);
    topicFrom = root;
    topicUntil = SDL_GetTicks()+patience;
  }

  // Only for what opens over the window it was in. The story of a new
  // mission isn't about the button that started it.
  std::string Topic(game::Window front) const {
    bool open = front == topicFrom;
    for (auto w : game::Top().Children()) {
      open |= w == topicFrom;
      for (auto inside : w.Children()) open |= inside == topicFrom;
    }
    return open && SDL_GetTicks() < topicUntil ? topic : "";
  }

  // The tree doesn't change when only a tooltip does, so look again anyway.
  void LookAgain() {
    signature = 0;
    nextLook = SDL_GetTicks()+200;
  }

  void Write(game::Window field) {
    auto front = root;
    Panels::Keyboard(field.Text(), [front,field](std::string text) {
      game::Order([front,field,text](game::Guest& guest) {
        if (game::Inspect().front == front) field.Type(guest, text);
      });
    });
  }

  const Target* WithKey(uint32_t code) const {
    for (auto& t : targets)
      if (t.window.HasKey(code)) return &t;
    return nullptr;
  }

  // A window with only an OK button has no other way out, so B presses it.
  void Back() {
    HidePointer();
    if (Carrying()) return PutBack();
    if (auto* cancel = WithKey(key::Escape)) return Input::Click(cancel->spot);
    if (auto* okay = WithKey(key::Enter)) return Input::Click(okay->spot);
    Input::Tap(SDL_SCANCODE_ESCAPE);
  }

  void Finish() {
    HidePointer();
    if (auto* okay = WithKey(key::Enter)) return Input::Click(okay->spot);
    Back();
  }

  bool InTown() const { return root && root.Table() == game::vt::Town; }
  static bool IsForTown(Button b) { return b == Y || b == L1 || b == R1; } // the same everywhere in it

  // The town's own keys for them.
  void Build() { PutBack(); Input::Tap(SDL_SCANCODE_B); }
  void Recruit() { PutBack(); Input::Tap(SDL_SCANCODE_C); }

  const Target* Named(std::string_view name) const {
    for (auto& t : targets)
      if (t.name == name) return &t;
    return nullptr;
  }

  // What one opens this window for, more often than not.
  void DoObvious() {
    if (InTown()) return Build();
    if (OnWorldMap()) return ShowOtherLevel();
    if (ToOtherArmy()) return MoveEveryone();
    if (AtSpoils()) return Finish();
    Mark();
    if (auto* obvious = Obvious()) Input::Click(obvious->spot);
  }

  // Where the window is for doing one thing, the button that does it:
  // Enter, when there's an Escape as well, or the game's key for buying.
  const Target* Obvious() const {
    constexpr uint32_t buying = 'B';
    if (InTown() || OnWorldMap()) return nullptr;
    bool sells = root.Table() == game::vt::Shop || root.Table() == game::vt::Tavern;
    if (auto* buy = WithKey(buying); buy && sells) return buy;
    return WithKey(key::Escape) ? WithKey(key::Enter) : nullptr;
  }

  // The next town, or the next one in the army.
  void Turn(int direction) {
    if (HasStats(root)) return TurnTo(direction);
    if (!InTown()) return;
    PutBack();
    game::Order([window = root, direction](game::Guest& guest) {
      if (window == game::Here().front) game::NextTown(guest, window, direction);
    });
    Wait(); // the same window is about to hold another town's armies
    LookAgain();
  }

  void TurnTo(int direction) {
    if (Carrying()) return;
    std::vector<int> stacks;
    for (int i = 0; i < int(targets.size()); ++i)
      if (IsStack(targets[i])) stacks.push_back(i);
    if (stacks.empty()) return;
    auto here = std::find(stacks.begin(), stacks.end(), focus);
    int n = int(stacks.size()), at = here == stacks.end() ? 0 : (int(here-stacks.begin())+n+direction)%n;
    Land(stacks[at]);
    Input::Click(Focused()->spot); // shows them in the rest of the window
    LookAgain();
  }

  static bool IsStack(const Target& t) {
    auto kind = t.window.Table();
    return (kind == game::vt::DropTarget || kind == game::vt::Portrait) && !t.name.empty();
  }

  // --- Carrying creatures and artifacts ---

  // The game wants them dragged. Nothing leaves its place until it's put
  // down, so changing one's mind, or closing the window, costs nothing.
  bool Carrying() const { return bool(carried.window); }

  void PickUp(const Target& on) {
    carried = on;
    load.Take(game::Snapshot(on.box.Clip(Frame)));
    FindMisfits();
    SiftAround(carried.window);
  }

  // A ring goes on a finger. The game only says so by putting it back.
  void FindMisfits() {
    misfits.clear();
    if (carried.window.Table() != game::vt::DragArtifact || !HasStats(root)) return;
    game::Order([this,held = carried.window](game::Guest& guest) {
      if (carried.window != held) return;
      for (auto& t : everything)
        if (t.window.Table() == held.Table() && !game::Fits(guest, root, held, t.window)) misfits.push_back(t.window);
      Describe();
    });
  }
  bool Misfit(const Target& t) const {
    return t.window != carried.window && std::find(misfits.begin(), misfits.end(), t.window) != misfits.end();
  }

  void PutBack() {
    if (!Carrying()) return;
    auto here = Focused() ? Focused()->window : carried.window;
    carried = {};
    SiftAround(here);
  }

  // The game shows everything about a stack on a double click, but not
  // when it's already doing that.
  bool Opens(const Target& t) const { return IsStack(t) && !HasStats(root); }

  void Drop(bool split) {
    auto* on = Focused();
    if (!on || on->kind != Target::Kind::Slot || Misfit(*on) || Input::Dragging()) return;
    if (on->window == carried.window && !split) {
      if (Opens(*on)) Input::Click(on->spot, false, true);
      return PutBack();
    }
    auto to = on->window == carried.window ? EmptySlot() : on;
    if (!split) putDown = carried.name;
    if (to)
      Input::Drag(carried.spot, to->spot, split ? SDL_SCANCODE_LSHIFT : SDL_SCANCODE_UNKNOWN);
    PutBack();
    LookAgain();
  }

  // Splitting without moving anywhere means into the same army.
  const Target* EmptySlot() const {
    for (auto& t : everything)
      if (t.name.empty() && t.window.Table() == carried.window.Table() &&
          t.window.Parent() == carried.window.Parent()) return &t;
    return nullptr;
  }

  // The armies are one above the other, and the game's own buttons for
  // moving everyone are on the up and down keys. The other army may have
  // only empty places.
  const Target* ToOtherArmy() const {
    auto* from = Movers();
    if (!from) return nullptr;
    auto army = from->window.Parent();
    for (auto& t : everything)
      if (t.window.Table() == game::vt::DropTarget && t.window.Parent() != army)
        return WithKey(t.box.y < from->box.y ? key::Up : key::Down);
    return nullptr;
  }

  // Somebody in the army that would move: the highlighted one. From
  // anywhere else in a town, it's the garrison, or who's visiting when
  // there is none. So what was hired joins the army that can leave.
  const Target* Movers() const {
    if (auto* on = Focused(); on && on->window.Table() == game::vt::DropTarget) return on;
    if (!InTown()) return nullptr;
    const Target* top = nullptr;
    for (auto& t : everything)
      if (game::StackIn(t.window) && (!top || t.box.y < top->box.y)) top = &t;
    return top;
  }

  void MoveEveryone() {
    PutBack();
    if (auto* button = ToOtherArmy()) Input::Click(button->spot);
    else Hud::Toast("Nobody here to move");
    LookAgain();
  }

  void Explain() {
    if (!Focused()) return;
    Remember(Focused()->name);
    bool row = IsRow(*Focused());
    if (HasStats(root) && IsPortrait(Focused()->window)) return ShowStats(root, Focused()->name);
    if ((HasStats(root) && IsStack(*Focused())) || AboutScenarios()) {
      // The window tells more about a stack or a map once it's chosen.
      constexpr uint64_t moment = 250;
      if (IsStack(*Focused()) || (row && !Focused()->window.Down())) Input::Click(Focused()->spot);
      moreAt = SDL_GetTicks()+moment;
      return;
    }
    Input::Click(Focused()->spot, true);
  }

  void ShowTexts() {
    auto text = LongTexts(root);
    auto title = Focused() && IsRow(*Focused()) ? Focused()->name : std::string{};
    if (!text.empty()) Panels::TextPage(title, text);
  }

  game::Window root;
  std::string kind; // its class
  std::string topic; // what the last press was on, a title for what it opens
  game::Window topicFrom;
  uint64_t topicUntil = 0;
  std::vector<Target> everything, targets; // targets are what the highlight can go to now
  Rect focusBox; // the last place it was
  std::vector<game::Window> bars; // of its lists
  int focus = -1;
  std::vector<game::Window> misfits; // places what's carried can't go
  Counts counts;
  uint64_t signature = 0, nextLook = 0;
  uint64_t moreAt = 0; // when the window will have caught up
  bool pending = false;
  struct Place { std::string name; Rect box; };
  std::map<std::string,Place> memory; // where it was last, by kind
  Caption caption;
  Target carried;
  std::string putDown; // to follow it to wherever the game puts it
  Load load;
  Button steering = Button::Count;
  float untilStep = 0;
  Rect building; // the last one before going down to the armies
  Target toMark; // once the highlight has rested on it
  uint64_t markAt = 0;
  game::Window marked;
  int repeats = 0; // of the button being held
  Button waiting = Button::Count; // pressed while something was being put down
};
Layer& WindowLayer() { static Windows layer; return layer; }
}
