// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#include "game/Combat.h"
#include "Input.h"
#include "Hud.h"
#include "runtime/runtime.h"
#include <cmath>

namespace flip::game::combat {
static constexpr Address creature = 0x982540, pick = 0x56C800, hover = 0x571A50;

Turn Current(const Scene& s) {
  if (s.screen != Screen::Battle || !s.field || Modal() != s.battle) return {};
  auto b = s.battle.At(0x104);
  if (Read(b) != 0x97CBDC || s.field.At(0xC4) != b) return {};
  Turn t{s.battle,s.field,b,Read(b+0x28),Read(b+0x4E0),Read<int>(b+0x500)};
  if (Read(t.actor) != creature || Read<uint8_t>(b+0x2F1)) t.actor = 0;
  t.waited = t.actor && Read<uint8_t>(t.actor+0xC08);
  t.round = Read(b+0x51C);
  t.automatic = t.Control(Command::Auto).At<uint8_t>(0x138);
  // These handlers change in place. The same spell pointer can be
  // asking an entirely different question after the first release.
  switch (Read(t.aim)) {
    case 0x99587C: t.stage = Read<uint8_t>(t.aim+0x44) ? Stage::MoveWho : Stage::Destination; break;
    case 0x98BEA4: t.stage = Read<uint8_t>(t.aim+0x50) ? Stage::Protector : Stage::Client; break;
    case 0x99054C: t.stage = Read<uint8_t>(t.aim+0x58) ? Stage::Offering : Stage::Revive; break;
    case 0x9948EC: t.stage = Stage::Push; break;
  }
  if (t.stage == Stage::Destination || t.stage == Stage::Client || t.stage == Stage::Revive)
    t.source = Read(t.aim+0x38);
  // Resurrection, Rebirth, Animate Dead, Raise Undead and Acid
  // share this hover. Sacrifice delegates to it after the offering.
  t.remains = t.stage == Stage::Revive || (t.aim && Read(Read(t.aim)+14*4) == 0x804710);
  return t;
}

Moment Now(Window battle) {
  auto board = battle.At(0x104);
  auto actor = Read(board+0x28);
  if (Read(board) != 0x97CBDC || Read<int>(board+0x500) != 2 || Read(actor) != creature) return {};
  return {actor,Read(board+0x51C),Read<uint8_t>(actor+0xC08) != 0};
}

void Press(Turn t, Command command) {
  Order([t,command](Guest& g) {
    auto now = Current(Inspect());
    bool stopping = command == Command::Auto && now.automatic && t.window == now.window;
    if (!stopping && (!t.Ready() || t != now)) return;
    if (command == Command::Auto && t.automatic != now.automatic) return;
    auto button = now.Control(command);
    auto at = button.Bounds().Center();
    auto hit = Hit(g,at);
    if (button.IsButton() && button.Enabled() && (hit == button || hit.Parent() == button))
      Input::Click(at);
    else
      Hud::Toast(command == Command::Book ? "No spells available" : "Not available now");
  });
}

struct Position { int x,y,z; };

// Project like 56C8A4. The sprite is anchored at the back of its
// footprint. Move half the creature's width on both axes to its feet.
static Point Project(Turn t, Position p, int size) {
  auto b = t.board;
  int x = (Read<int>(0xAA12E8)+2*(p.y-p.x))/2;
  int y = (p.x+p.y-16*Read<int>(b+0x68)+Read<int>(0xAA12EC))/2;
  y += Read<int>(b+0x50)-p.z+8*size;
  auto r = 0xAA1348 + 24*Read(b+0x520);
  auto scale = [](int n,Address pair) {
    int d = Read<int>(pair+4);
    return d ? n*Read<int>(pair)/d : 0;
  };
  return t.field.At<Point>(0x90)+Point{scale(x,r+8),scale(y,r+16)};
}

static int Size(Guest& g, Address u) {
  return std::clamp(int(g.Virtual(u+8,2)),1,8);
}

static Address Pick(Guest& g,Turn t,Point p) {
  return g.Method(t.board,pick,{g.Temp(p-t.field.At<Point>(0x90))});
}

std::string StackName(Address creature) {
  if (Read(creature) != 0x982540) return {};
  auto stack = Read(creature+0xA4);
  if (Read(stack+8) == 0x989298) return String(stack+0x6A8);
  if (Read(stack+8) != 0x984624) return {};
  auto type = Read(stack+0x9C);
  // The same singular/plural pair as 656890. No guest calls from
  // inside the damage notification, where a stack may be dying.
  return String(0xAB1F30+type*0xE0+(Read(creature+0xB0) == 1 ? 0 : 16));
}

void ReadStats(Guest& g,Army& army) {
  for (auto& u : army) {
    if (!u.count || u.maximum) continue;
    u.hp = g.Method(u.id,0x5F70D0);
    // The popup adds both shields to the maximum (6A54EA).
    // 5F70D0 already did this, then subtracted the top unit's wounds.
    auto wounds = Read<int>(u.id+0xA0+Read(Read(u.id+0x9C)+8));
    u.maximum = u.hp+wounds;
    u.speed = g.Virtual(u.id+0x98,21);
  }
}

unsigned hiddenFlags;

Army Creatures(Guest& g,Turn t) {
  Army army;
  auto head = Read(t.board+0xD4);
  auto side = uint8_t(g.Virtual(t.actor+0x98,29));
  int limit = 64;
  for (auto n = Read(head); n && n != head && limit--; n = Read(n)) {
    auto u = Read(n+8);
    if (Read(u) != creature) continue;
    int count = Read<int>(u+0xB0);
    if (count < 0 || (!count && (!t.remains || !Read(u+0x18)))) continue;
    int size = Size(g,u);
    Point feet = Project(t,Read<Position>(u+12),size);
    // Never snap to an obscured unit the player can't actually pick.
    for (int dy : {0,-12,-24,6}) {
      Point p = feet+Point{0,dy};
      if (!t.field.Bounds().Contains(p)) continue;
      if (count) {
        if (Pick(g,t,p) != u) continue;
      } else {
        // 56C800 ignores the dead. Only expose a body if this spell
        // actually selects it, not a living stack standing over it.
        auto hit = Hover(g,t,p);
        if (hit.action != Action::Cast || hit.target != u) continue;
      }
      // Same palette index as the native flag (5EBAF6), not friend/foe.
      auto owner = g.Method(t.board,0x5768A0,{Read<uint8_t>(u+0xA0)});
      army.push_back({u,feet,p,StackName(u),count,0,0,size,owner,
                      uint8_t(g.Virtual(u+0x98,29)) != side,0,
                      bool(Read<uint8_t>(u+0xA8)),bool(Read<uint8_t>(u+0xC08)),
                      !count && Read(Read(u+0xA4)+8) == 0x989298});
      break;
    }
  }
  return army;
}

const Unit* Find(const Army& army, Address id) {
  for (auto& u : army) if (u.id == id) return &u;
  return nullptr;
}

// Fireball and Fire Ring pass their actual footprint to the game's
// hover check. Copy it there, before the temporary list is destroyed.
static thread_local Preview* capture;

static void Footprint(Address list) {
  if (!capture) return;
  capture->areaSpell = true;
  auto head = Read(list+4);
  int limit = 64;
  for (auto n = Read(head); n && n != head && limit--; n = Read(n))
    capture->area.push_back(Read(n+8));
}

// 8048DC highlights the first entry in the spell's filtered list.
// +378 can be zero, or a different living creature under the cursor.
// 576BD0 keeps the actor highlighted alongside the chosen target.
static Address SpellTarget(Turn t) {
  auto head = Read(t.board+0x4A4);
  Address target = 0;
  int limit = 64;
  for (auto n = Read(head); n && n != head && limit--; n = Read(n)) {
    target = Read(n+8);
    if (target != t.actor) break;
  }
  return target;
}

Preview Hover(Guest& g,Turn t,Point at) {
  auto local = at-t.field.At<Point>(0x90);
  Preview result;
  result.at = at;
  struct Reset { ~Reset() { capture = nullptr; } } reset;
  capture = &result;
  auto cursor = g.Method(t.board,hover,{Address(local.x),Address(local.y)});
  capture = nullptr;
  result.target = Read(t.board+0x378);
  result.text = String(t.board+0x350);
  if (t.aim) {
    // Single-target and ground spells return the game's no-target
    // or rejected cursor. Keep warnings even for invalid targets.
    if (cursor && cursor != Read(t.board+0x54) && cursor != Read(t.board+0x4E4))
      result.action = Action::Cast;
    if (t.remains && result.action == Action::Cast) result.target = SpellTarget(t);
    return result;
  }
  result.mode = Read<int>(t.board+0xDC);
  auto a = Read(t.board+0xE4);
  auto turns = [&](unsigned offset) {
    auto cell = Read<Point>(a+offset);
    // Some special previews omit the estimate. Never use one that
    // was computed for a different destination.
    if (!result.turns || result.cell != cell)
      result.turns = g.Method(t.board,0x5714A0,{t.actor,a+offset});
    result.cell = cell;
    return result.turns;
  };
  switch (Read(a)) {
    case 0x984250: {
      if (turns(0x10) > 0) result.action = result.turns == 1 ? Action::Move : Action::Approach;
      break;
    }
    case 0x98423C: {
      // The game offers a melee action even several turns away! In
      // that case its commit path only walks towards the opponent.
      if (Read(a+0x28) != result.target || turns(0x14) < 1) break;
      result.action = result.turns == 1 ? Action::Attack : Action::Approach;
      Point cell = result.cell;
      Point ground{cell.x*16,cell.y*16};
      int z = g.Method(t.board,0x563470,{t.actor,g.Temp(ground)});
      result.stand = Project(t,{ground.x,ground.y,z},Size(g,t.actor));
      break;
    }
    case 0x984278:
      if (Read(a+0x10) == result.target) result.action = Action::Shoot;
      break;
    case 0x984214: result.action = Action::Area; break;
    case 0x98428C:
      result.remembered = int(g.Method(t.actor,0x5F2AE0));
      if (result.remembered >= 0) result.action = Action::Cast;
      break;
  }
  if (result.Attack() && Read(result.target) == creature && result.low >= 0) {
    // Use the same survivor estimate as the game, including shields
    // and the casualties that Guardian Angel would restore.
    auto losses = [&](int damage) {
      return Read<int>(result.target+0xB0)-int(g.Method(result.target,0x5EE850,{Address(damage)}));
    };
    result.minKills = losses(result.low);
    result.maxKills = result.low == result.high ? result.minKills : losses(result.high);
    // The defender's own eligibility query, also used for computer
    // estimates. First strike, casualties or a blocked line can still
    // change what actually happens. Advertise ability, not a promise.
    auto defender = result.target+0x9B4;
    bool ranged = result.action == Action::Shoot;
    result.canReply = (g.Method(defender,0x5560F0) & 255) &&
                      (g.Virtual(defender,4,{t.actor,ranged,1}) & 255);
  }
  return result;
}

// Match F5/F7/F8, including the shooter's ammo and the special
// attack test. 5657B0 updates both the actor and the native controls.
static constexpr int shoot = 0, special = 1, melee = 2, spell = 3;

static void Prefer(Guest& g,Turn t,int mode) {
  if (Read<int>(t.board+0xDC) != mode) g.Method(t.board,0x5657B0,{Address(mode)});
}

static int AttackMode(Guest& g,Turn t) {
  if (g.Method(t.board,0x5708E0,{t.actor}) & 255) return shoot;
  if (g.Virtual(t.actor+0x98,26,{0x45}) & 255) return special;
  return melee;
}

void PreferAttack(Guest& g,Turn t) {
  if (!t.aim) Prefer(g,t,AttackMode(g,t));
}

static Choices Options(Guest& g,Turn t,const Unit& target,const Preview& old) {
  Choices options;
  std::vector<Point> sides;
  bool shot = false, cast = false, extra = false;
  auto offer = [&](const Preview& p) {
    if (p.target != target.id) return;
    if (p.action == Action::Cast && !cast) cast = true;
    else if ((p.action == Action::Shoot || p.action == Action::Area) && !shot) shot = true;
    else if (p.action == Action::Attack && p.mode == special && !extra) extra = true;
    else if (p.action == Action::Attack && p.mode != special &&
             std::find(sides.begin(),sides.end(),p.cell) == sides.end()) sides.push_back(p.cell);
    else if (p.action != Action::Approach || !options.empty()) return;
    options.push_back({p.mode,p.at});
  };

  offer(old);
  int mode = AttackMode(g,t);
  if (mode != melee && mode != old.mode) {
    Prefer(g,t,mode);
    offer(Hover(g,t,target.pick));
  }
  Prefer(g,t,melee);
  auto center = Hover(g,t,target.pick);
  offer(center);
  if (center.action == Action::Attack || center.action == Action::Approach) {
    for (int i=0; i<16; ++i) {
      double angle = i*3.14159265/8;
      int radius = target.size*7;
      Point p = target.feet+Point{int(radius*std::cos(angle)),int(radius*std::sin(angle)/2)};
      if (!t.field.Bounds().Contains(p) || Pick(g,t,p) != target.id) continue;
      auto side = Hover(g,t,p);
      if (side.action == Action::Attack) offer(side);
    }
  }
  if (!cast && Read(t.board+0x2E8)) {
    Prefer(g,t,spell);
    auto p = Hover(g,t,target.pick);
    if (p.action == Action::Cast) offer(p);
  }
  return options;
}

Preview Cycle(Guest& g,Turn t,const Unit& target,const Preview& old,Choices& choices) {
  if (choices.empty()) choices = Options(g,t,target,old);
  if (choices.size() < 2) {
    Hud::Toast("No other attack");
    Prefer(g,t,old.mode);
    return Hover(g,t,old.at);
  }
  std::rotate(choices.begin(),choices.begin()+1,choices.end());
  auto next = choices.front();
  Prefer(g,t,next.mode);
  auto p = Hover(g,t,next.at);
  if (p.target == target.id) return p;
  choices.clear();
  Prefer(g,t,old.mode);
  return Hover(g,t,old.at);
}

bool Confirm(Guest& g,Turn t,const Preview& shown) {
  if (!t.Ready() || t != Current(Inspect()) || Hit(g,shown.at) != t.field) return false;
  if (Hover(g,t,shown.at) != shown) return false;

  // Field release runs the currently installed action. Posting a click
  // would let another hover replace it before the release arrived.
  struct Mouse { Point local,screen; uint8_t left,middle,right,ctrl,shift; };
  auto local = shown.at-t.field.At<Point>(0x90);
  g.Virtual(t.field.id,9,{g.Temp(Mouse{local,shown.at,1})});
  if (t == Current(Inspect()))
    g.Virtual(t.field.id,10,{g.Temp(Mouse{local,shown.at,0})});
  return true;
}
}

namespace recomp::gen {
using flip::game::combat::capture;
void f_00601260_lifted(Ctx&);
void f_00601260(Ctx& c) {
  auto u = Rd32(c.ecx+0x7C), board = Rd32(u+0xA18);
  // t_combat_label paints either a count or a hero's health and mana.
  // Leave the bars alone, and keep the original flags during animation.
  if (Rd32(board+0x500) == 2 && !Rd8(board+0x2F1) && Rd32(Rd32(u+0xA4)+8) == 0x984624) {
    ++flip::game::combat::hiddenFlags;
    c.esp += 20; // ret 16
    return;
  }
  f_00601260_lifted(c);
}
void f_00626EF0_lifted(Ctx&);
void f_00626EF0(Ctx& c) {
  // The mouse keeps the previous action within five pixels of a
  // boundary. Give the native chooser no previous action for pad
  // previews: a precise jump or mode change must take effect now.
  if (capture) Wr32(c.esp+8,0);
  f_00626EF0_lifted(c);
}

void f_005714A0_lifted(Ctx&);
void f_005714A0(Ctx& c) {
  auto cell = Rd32(c.esp+8);
  f_005714A0_lifted(c);
  if (capture) {
    capture->cell = flip::game::Read<flip::Point>(cell);
    capture->turns = int(c.eax);
  }
}

void f_0056FC20_lifted(Ctx&);
void f_0056FC20(Ctx& c) {
  if (capture) {
    capture->low = int(Rd32(c.esp+8));
    capture->high = int(Rd32(c.esp+12));
  }
  f_0056FC20_lifted(c);
}

void f_0085FDC0_lifted(Ctx&);
void f_0085FDC0(Ctx& c) {
  // +C8 can stay at -1. Take the actual cursor argument, not the
  // object's stale cache key, before the animation starts.
  if (capture) capture->direction = int(Rd32(c.esp+4));
  f_0085FDC0_lifted(c);
}

void f_005B7370_lifted(Ctx&);
void f_005B7370(Ctx& c) {
  flip::game::combat::Footprint(Rd32(c.esp+12));
  f_005B7370_lifted(c);
}
}
