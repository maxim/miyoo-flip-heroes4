// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#include "View.h"
#include "Flip.h"
#include "Input.h"
#include "game/Screen.h"
#include "runtime/runtime.h"
#include "runtime/gfx/device.h"

namespace flip {
using game::Scene;
using game::Screen;

static View current;
static int mapZoom, battleZoom = 1, windowZoom;
static Point pointer = Frame.Center(), focus = pointer;
static bool visible, refocus;
static Scene painted;

const View& CurrentView() { return current; }
Point Pointer() { return pointer; }
bool ShowingPointer() { return visible; }

bool Painted(game::Window front) { return painted.front == front; }

void HidePointer() {
  if (visible) Changed();
  visible = false;
}

static void Apply(View next) {
  if (current == next) return;
  current = next;
  const auto r = next.source;
  recomp::gfx::SetView({float(r.x)/Frame.w, float(r.y)/Frame.h,
                        float(r.w)/Frame.w, float(r.h)/Frame.h});
  Changed();
}

static int& Level(const Scene& s) {
  if (s.OnMap()) return mapZoom;
  return s.screen == Screen::Battle ? battleZoom : windowZoom;
}

static Rect Crop(const Scene& s, int step) {
  // A 691x600 battlefield in an 800x600 combat window. Fit includes
  // the action bar; every other step stops at the battlefield edge.
  auto bounds = s.field.Bounds();
  if (step && s.screen == Screen::Battle && bounds.w >= 640 && bounds.h >= 480)
    return view::Crop(bounds, step, bounds.Clamp(focus));
  return view::Crop(Frame, step, focus);
}

void Follow(Point p) {
  focus = Frame.Clamp(p);
  if (painted.OnMap()) {
    refocus = true;
  } else {
    int step = Level(painted);
    Apply({Crop(painted, step), step});
  }
}

void SetZoom(int step, Point p) {
  int& zoom = Level(painted);
  int next = std::clamp(step, 0, painted.OnMap() ? 2 : 3);
  if (next == zoom) return;
  zoom = next;
  Follow(p);
}

void Zoom(int direction, Point p) { SetZoom(Level(painted)+direction, p); }

void PlacePointer(Point p, bool show) {
  p = Frame.Clamp(p);
  if (p != pointer || show != visible) Changed();
  pointer = p;
  visible = show;
  Input::Move(p);
  if (!painted.OnMap()) Follow(p);
}

namespace game {
static Address Renderer(Window m) { return m.At(0xCC); } // t_map_renderer (M+C8) -> impl
Point MapOrigin(Window m) { return Read<Point>(uint64_t(Renderer(m))+0x4C); }
void ScrollTo(Guest& guest, Window map, Point p) {
  if (map.Table() == vt::Map && map.At(0xE0) && Renderer(map) && MapOrigin(map) != p)
    guest.Method(map.id, va::MapScroll, {Address(p.x), Address(p.y)});
}

struct Edges { int l,t,r,b; };
static void Resize(Guest& guest, Window map, Rect box) {
  // As in WideAdventure: move() changes the bounds before on_size, which
  // then sees no size change. Empty the old terrain cache and prime first.
  for (auto size : {Edges{}, Edges{0,0,box.w,box.h}})
    guest.Method(map.id, va::MapResize, {guest.Temp(size)});
  Edges bounds{box.x, box.y, box.Right(), box.Bottom()};
  guest.Method(map.id, va::Move, {guest.Temp(bounds), 1});
}

// Only touch the original 800 frame's own decoration. Keep the windows
// attached: army selection and the game's commands still reference them.
static bool HideFrame(Window frame) {
  bool changed = false;
  for (Window w : frame.Children()) {
    if (w.Table() != vt::BitmapLayer && w.Table() != vt::Button) continue;
    recomp::GPtr(w.id+0xA0)[0] = 0;
    changed = true;
  }
  return changed;
}

void Layout(recomp::Ctx& c) {
  auto s = Inspect();
  if (!s.map || s.adventure.Bounds() != Frame || !s.map.At(0xE0) || !Renderer(s.map)) return;
  Rect old = s.map.Bounds(), box = view::MapSize(mapZoom);
  if (old.w <= 0 || old.h <= 0) return;
  // Small native dialogs can straddle the crop. Fill their entire
  // background, or the stale pixels outside the map show through.
  if (s.screen == Screen::Dialog && !s.battle && !s.town) box = Frame;

  bool dirty = HideFrame(s.adventure);
  Guest guest(c);
  if (s.screen == Screen::AI) {
    // The game's progress indicator normally sits against the bottom
    // of the 600-row frame. Keep the entire indicator in the crop.
    auto bar = s.front.Bounds();
    int x = box.Center().x - bar.w/2;
    int y = box.Bottom() - bar.h;
    if (bar.w > 0 && bar.h > 0 && (bar.x != x || bar.y != y))
      guest.Method(s.front.id, va::Move, {guest.Temp(Edges{x,y,x+bar.w,y+bar.h}), 1});
  }
  if (old != box || (refocus && s.OnMap())) {
    // The larger dialog crop may hit a world edge and shift the anchor.
    // Undo just that clamp, not a camera move made by the game itself.
    static Window expanded;
    static Point before, after;
    Point anchor = refocus ? focus : old.Center();
    auto origin = MapOrigin(s.map);
    if (old != box) Resize(guest, s.map, box);
    Point target = origin + anchor - Point{old.x,old.y} - Point{box.w/2,box.h/2};
    if (old == Frame && expanded == s.map && origin == after && !refocus)
      target = before;
    ScrollTo(guest, s.map, target);
    expanded = {};
    if (box == Frame) {
      expanded = s.map;
      before = origin;
      after = MapOrigin(s.map);
    }
    if (refocus) {
      // Near a map limit, the game may clamp before reaching the anchor.
      auto delta = origin - MapOrigin(s.map) + Point{box.x-old.x, box.y-old.y};
      PlacePointer(box.Clamp(pointer+delta), visible);
    }
    refocus = false;
    dirty = true;
  }
  if (dirty) guest.Method(Top().id, va::Invalidate, {guest.Temp(Edges{0,0,Frame.w,Frame.h})});
}
} // namespace game

void BeforePaint() {
  // The frame and its crop must change together. A PeekMessage can happen
  // halfway through a town constructor, while the old map is still on glass.
  for (auto w : game::Top().Children())
    if (w.Table() == game::vt::Mouse) recomp::GPtr(w.id+0xA0)[0] = 0;
  auto s = game::Inspect();
  if (s.front != painted.front || s.screen != painted.screen) {
    windowZoom = 0;
    focus = pointer = s.screen == Screen::Battle && s.field ? s.field.Bounds().Center() : Frame.Center();
    HidePointer();
    Changed();
  }
  painted = s;
  int step = Level(s);
  Rect box = s.OnMap() ? s.map.Bounds() : Crop(s, step);
  if (box.w > 0 && box.h > 0) Apply({box, step});
}
}
