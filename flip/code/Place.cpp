// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

// Use the game's save and load commands. Only their two filename pickers
// differ from a manual save. Addresses are for GOG Complete 3.0.
#include "Place.h"
#include "SaveFile.h"
#include "Saves.h"
#include "Unsaved.h"
#include "Hud.h"
#include "game/Screen.h"
#include "runtime/runtime.h"
#include "runtime/watchdog.h"
#include "runtime/hle/user32_window.h"
#include <SDL3/SDL.h>
#include <cstdio>
#include <cstring>
#include <fcntl.h>
#include <string>
#include <sys/stat.h>
#include <unistd.h>

namespace {
using namespace recomp;
using namespace flip::game;
using namespace flip::files;
constexpr uint32_t beforeAI = 0x4B2F2C;
constexpr uint32_t mainLoop = 0x71DC59, modalLoop = 0x720F2D, walkingLoop = 0x4F8167;
uint64_t start = 0;
enum class Picker { None, Save, Load };
Picker picker = Picker::None;
bool busy = false;
bool loaded = false;
bool started = false;
bool hurrying = false;

uint32_t Call(Ctx& c, uint32_t object, uint32_t method,
              std::initializer_list<uint64_t> args = {}) {
  auto saved = c;
  c.ecx = object;
  auto result = CallGuest(c, method, args);
  c = saved;
  return uint32_t(result);
}

std::string Folder() { return DataDir() + "/install/place"; }
std::string Temp() { return Folder() + "/pending"; }
std::string Place() { return Folder() + "/ready"; }
std::string Loading() { return Folder() + "/return.h4s"; }

bool Save(Ctx& c, uint32_t screen) {
  picker = Picker::Save;
  auto result = Call(c, screen, Rd32(screen) == vt::Combat ? 0x632400 : 0x4B4AB0);
  picker = Picker::None;
  return (result & 0xff) && Complete(Temp()) && Flush(Temp()) &&
         !rename(Temp().c_str(), Place().c_str()) && Flush(Folder());
}

bool Waiting() {
  return !access(Place().c_str(), F_OK) || !access(Temp().c_str(), F_OK) ||
         !access(Loading().c_str(), F_OK);
}

// Move the timer queue forward by one idle interval. Keep the game's
// ordering, durations and callbacks; don't guess how an action ends.
void Hurry(Ctx& c) {
  auto timers = Rd32(0xABDC98);
  if (!timers) return;
  auto head = Rd32(timers + 12);
  if (!head) return;
  auto first = Rd32(head);
  if (first == head) return;
  auto now = Call(c, 0, 0x71E180);
  auto wait = int32_t(Rd32(Rd32(first + 8) + 0x14) - now);
  if (wait <= 0 || wait > 100) return;
  for (auto node = first; node != head; node = Rd32(node)) {
    auto deadline = Rd32(node + 8) + 0x14;
    Wr32(deadline, Rd32(deadline) - wait);
  }
}

// Whose turn it is: a t_player, or 0.
uint32_t CurrentPlayer(uint32_t frame) {
  auto world = frame ? Rd32(frame + 0xE4) : 0;
  if (!world) return 0;
  world -= 8;
  auto index = Rd32(world + 0xE4);
  auto players = Rd32(world + 0x640);
  if (!players || index >= 8) return 0;
  auto current = Rd32(players + index * 4);
  return current ? current - 4 : 0;
}
bool IsComputer(uint32_t player) { return Rd8(player + 0x88); }

bool HumanTurn(uint32_t frame) {
  auto player = CurrentPlayer(frame);
  return player && !Rd32(frame + 0x188) && !IsComputer(player);
}

bool Bound(Window button, unsigned code) {
  if (!button.Enabled()) return false;
  auto end = button.At(0x130);
  for (auto key = button.At(0x12C); key < end; key += 8)
    if (Read(key) == code && !(Read(key + 4) & 0xFFFFFF)) return true;
  return false;
}

// Prefer an explicit Cancel. Only acknowledge a plain information box:
// text and decoration, one OK, no editable fields or rewards to choose.
unsigned DismissKey(Window window) {
  constexpr uint32_t background = 0x99836C; // t_window_background
  bool plain = window.Table() == 0x97CA98; // t_basic_dialog
  unsigned buttons = 0;
  bool ok = false;
  for (auto child : window.Children()) {
    auto type = child.Table();
    if (type == vt::Button) {
      if (Bound(child, 27)) return 27;
      ++buttons;
      ok = Bound(child, 13);
    } else if (type != vt::Text && type != vt::BitmapLayer && type != background) {
      plain = false;
    }
  }
  return plain && buttons == 1 && ok ? 13 : 0;
}

void Close(Ctx& c, uint32_t root) {
  auto type = Rd32(root);
  constexpr uint32_t close = 0x71F5F0, enter = 13;
  switch (type) {
    case 0x9876AC: // save picker
    case 0x986E54: // load picker
    case 0x986704: // creature stats
    case 0x9952C0: // spellbook
      Call(c, root, close, {1});
      return;
    // Enter is Done in these lists, not Buy or Trade.
    case vt::Build:
    case vt::Castle:
    case vt::Marketplace:
    case vt::Town:
    case 0x98EEB0: // quest log
    case 0x97AD24: // army
      Call(c, root, Rd32(type + 6 * 4), {enter, 0});
      return;
    default:
      if (auto key = DismissKey({root})) Call(c, root, Rd32(type + 6 * 4), {key, 0});
  }
}

bool CanSave(Ctx& c, const Scene& scene, uint32_t caller) {
  auto frame = scene.adventure.id;
  if (caller == walkingLoop && frame && HumanTurn(frame)) {
    auto map = scene.map;
    if (map.At(0x120)) Call(c, map.id, 0x4F7F50);
    return false;
  }
  if (caller == beforeAI) return frame && frame == Rd32(c.esp + 4);
  if (caller != mainLoop && caller != modalLoop) return false;
  auto root = Modal();
  if (!root || Read(0xABACF8)) return false; // don't drop a stack or artifact
  if (root != Top() && root != scene.battle) {
    Close(c, root.id);
    return false;
  }
  if (!scene.battle) return frame && root == Top() && scene.OnMap() && HumanTurn(frame);
  if (root != scene.battle) return false;

  auto field = scene.battle.At(0x104);
  if (!field || Rd32(field + 0x500) != 2 || Rd8(field + 0x2F1)) return false;
  auto context = scene.battle.At(0x140);
  return context && (Call(c, context, Rd32(Rd32(context) + 7 * 4)) & 0xff);
}

void Forget() {
  unlink(Place().c_str());
  unlink(Temp().c_str());
  Flush(Folder());
  start = 0;
  hurrying = false;
}

void Step(Ctx& c) {
  auto scene = Inspect();
  if (!scene.adventure && !scene.battle) {
    hurrying = false;
    return;
  }
  bool timedOut = SDL_GetTicks() - start >= 6000;
  if (!timedOut && !CanSave(c, scene, Rd32(c.esp))) {
    hurrying = scene.battle && scene.battle == Modal();
    if (hurrying) Hurry(c);
    return;
  }

  hurrying = false;
  auto screen = scene.battle ? scene.battle : scene.adventure;
  bool kept = !timedOut && !access(Temp().c_str(), W_OK) && Save(c, screen.id);
  fprintf(stderr, "Flip: %s in %llu ms\n", kept ? "saved place" : "cannot save here",
          (unsigned long long)(SDL_GetTicks() - start));
  // Keep the game still until spruce kills it. This is an intentional
  // pause, not a hang: don't start writing stack dumps during unmount.
  while (flip::PoweringOff()) {
    WatchdogHeartbeat();
    WatchdogFrame();
    SDL_Delay(50);
  }
  Forget();
}
}  // namespace

namespace flip {
bool SkipFrame() {
  static const bool resume = Waiting();
  return (resume && !started) || picker == Picker::Load || hurrying;
}

void ReopenPlace(game::Guest& guest) {
  started = true;
  if (!Waiting()) return;
  auto scene = game::Inspect();
  // Claim it before entering the reader. Even a crash in the reader
  // mustn't make the next launch try to read the same save.
  bool ready = !rename(Place().c_str(), Loading().c_str()) && Flush(Folder()) && Complete(Loading());
  unlink(Temp().c_str());
  if (ready && scene.screen == game::Screen::MainMenu) {
    picker = Picker::Load;
    guest.Method(scene.front.id, 0x771850, {0});
    picker = Picker::None;
  }
  if (!loaded) {
    unlink(Loading().c_str());
    Hud::Toast("Couldn't return to your place. Load a saved game.", 6000);
    fprintf(stderr, "Flip: could not restore place\n");
  }
}

void RequestPlace(uint64_t now) {
  if (busy || picker != Picker::None) return;
  if (!now) {
    if (start) Forget();
    return;
  }
  if (start) return;
  start = now;
  mkdir(Folder().c_str(), 0700);
  // An interrupted write or unresolved choice should explain the missing
  // place next time. The writer will truncate this empty file.
  int fd = open(Temp().c_str(), O_CREAT | O_TRUNC | O_WRONLY, 0600);
  if (fd >= 0) {
    close(fd);
    Flush(Folder());
  }
  auto scene = game::Inspect();
  auto player = CurrentPlayer(scene.adventure.id);
  // The window alone can't tell: the map is in front at first in the computer's turn, too.
  fprintf(stderr, "Flip: saving from %s (%s)%s\n", game::Name(scene.screen), scene.front.Class().c_str(),
          player && IsComputer(player) ? ", the computer's turn" : "");
}

// Unlike an ordinary queued order, this must distinguish the guest call
// site: a walk and an AI search also run the pump over a live map.
void WatchPower(recomp::Ctx& c) {
  if (!start || busy || !recomp::OnMainThread()) return;
  busy = true;
  Step(c);
  busy = false;
}
}  // namespace flip

namespace recomp::gen {
void f_0047B720_lifted(Ctx&);
// A local timing tool can define this and bring its own version.
#ifdef H4_TURN_TEST
void MeasureTurn(Ctx&);
#endif
void f_00770540_lifted(Ctx&);
void f_006B1280_lifted(Ctx&);
void f_00720C80_lifted(Ctx&);
void f_006EF190_lifted(Ctx&);
void f_004B45C0_lifted(Ctx&);

// The native writer returns after closing the compressed stream.
void f_004B45C0(Ctx& c) {
  if (picker == Picker::Save) return f_004B45C0_lifted(c);
  bool quick = !Rd32(c.esp+12) && flip::QuickSaveRequested();
  f_004B45C0_lifted(c);
  if (Finish(c.eax & 255,quick)) flip::unsaved::Saved();
  else c.eax &= ~255u;
}

// The load branch knows how to begin a computer turn, not resume its
// search halfway. Don't wait for every remaining player on large maps.
void f_0047B720(Ctx& c) {
  if (Rd32(c.esp) == beforeAI && flip::PoweringOff()) {
    flip::RequestPlace(SDL_GetTicks());
    flip::WatchPower(c);
  }
#ifdef H4_TURN_TEST
  MeasureTurn(c);
#else
  f_0047B720_lifted(c);
#endif
}

// Finish before 771850 installs the map: a resumed combat can run its
// entire nested event loop without ever returning to the menu callback.
void f_00770540(Ctx& c) {
  bool reopening = picker == Picker::Load;
  f_00770540_lifted(c);
  if (!reopening) return;
  picker = Picker::None;
  if (!flip::game::Read(c.eax)) return;

  loaded = true;
  flip::unsaved::Restored();
  unlink(Loading().c_str());
  Flush(Folder());
  fprintf(stderr, "Flip: restored place\n");
}

// Enumerate a sibling of games, so even a player save named "return"
// cannot be selected or overwritten. Both constructors pass a local string.
void f_006B1280(Ctx& c) {
  if (picker != Picker::None) AssignString(c, Rd32(c.esp + 4), "place");
  f_006B1280_lifted(c);
}

void f_00720C80(Ctx& c) {
  auto caller = Rd32(c.esp);
  if (picker == Picker::Save && caller == 0x4B4630) {
    c.eax = 1;
  } else if (picker == Picker::Load && caller == 0x7705BB) {
    auto first = Rd32(c.ecx + 0x100);
    auto last = Rd32(c.ecx + 0x104);
    c.eax = 0;
    for (auto row = first; row < last; row += 0xCC) {
      if (!Rd8(row) && Rd32(row + 12) == 6 &&
          !std::memcmp(GPtr(Rd32(row + 8)), "return", 6)) {
        Wr32(c.ecx + 0x120, (row - first) / 0xCC);
        c.eax = 1;
        break;
      }
    }
  } else return f_00720C80_lifted(c);
  Call(c, c.ecx, 0x71F5F0, {1});
  c.esp += 8;
}

void f_006EF190(Ctx& c) {
  if (Rd32(c.esp) != 0x4B4644) return f_006EF190_lifted(c);
  if (picker != Picker::Save) {
    f_006EF190_lifted(c);
    AssignString(c, c.eax, Stage(c.eax));
    return;
  }
  auto out = Rd32(c.esp + 4);
  std::memset(GPtr(out), 0, 16);
  AssignString(c, out, "place\\pending");
  c.eax = out;
  c.esp += 8;
}
}  // namespace recomp::gen
