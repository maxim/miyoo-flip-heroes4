// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#include "game/Adventure.h"
#include "game/Kingdom.h"
#include <array>

namespace flip::game {
namespace {
constexpr Address ArmyTable = 0x97AC4C;
constexpr Address PathPoint = 0x978E68, Path = 0x978E00;
constexpr Address PickGround = 0x786340, PickDestination = 0x4F7300;
constexpr Address FindPath = 0x500160, ClearVector = 0x42E870;
constexpr Address VisitAt = 0x4D7580, TilePath = 0x4F6D30;
constexpr Address UnderPath = 0x4D7300, Hidden = 0x4FAE90;
constexpr Address ClearString = 0x401CE0;
constexpr Address ClearArrows = 0x4D7DF0, ConfirmMove = 0xA7565F;
constexpr Address ArmyDialog = 0x4B6340;
constexpr Address Stop = 0x4F7F50;
constexpr int Stride = 0x50;

bool Visible(Address cell, int viewer) {
  // 413670: explored (1) is not enough to see a roaming army.
  return viewer >= 0 && viewer < 6 && ((Read(cell) >> (11+viewer*3)) & 7) >= 2;
}

bool Occupied(Address cell, unsigned level) {
  auto list = cell + 0x28 + 16*level;
  return Read(list) != Read(list+4);
}

Address Geometry(Address world) { return Read(Read(world+4)+8); }

Address Cell(Address world, Tile t, bool height = false) {
  auto grid = world + (height ? 0xA68 : 0x2EC);
  auto rows = Read(Read(grid+0x14)+8);
  auto index = Read(rows+12*t.xy.x) + t.xy.y + t.layer*Read(grid+8);
  return Read(grid+0x20) + index*(height ? 6 : 0x44);
}

Destination Goal(Address p) {
  auto result = Read<Destination>(p);
  result.level &= 255;
  return result;
}

Address MapInfo(Address army) { return army+4+Read(Read(army+4)+8); }

Tile Position(Address army) {
  // A+4 virtual base v10: 527D10 adjusts this, then 419CB0 copies
  // the four-word position. Only the first three identify a tile.
  auto info = MapInfo(army);
  return Read<Tile>(info-Read(info-4)-0x124-0x20);
}
}

Turn AdventureTurn(const Scene& scene) {
  Turn t{scene.adventure,scene.map};
  if (!scene.OnMap() || !t.map || !t.frame || !t.map.At(0xE0)) return t;

  t.world = t.map.At(0xE0)-8;
  t.day = Read<int>(t.world+0xEC);
  t.player = Read<int>(t.world+0xE4);
  auto renderer = t.map.At(0xCC);
  t.viewer = Read<int>(renderer+0x10C);
  t.layer = Read<int>(renderer+0x48);
  auto player = Player(t.world,t.player);
  t.ready = scene.screen == Screen::Map && t.player == Read<int>(t.world+0x278) && player &&
            Read<uint8_t>(player+0x108) && !Read<uint8_t>(player+0x88) &&
            !t.frame.At(0x188) && renderer;
  if (!t.ready) return t;

  t.targeter = t.map.At(0x148);
  t.walking = t.map.At(0x120);
  auto army = t.frame.At(0x2D4);
  if (army && t.frame.At<uint8_t>(0x1B0) && Read(army-12) == ArmyTable) {
    t.army = army-12;
    t.home = Position(t.army);
  }
  return t;
}

int Turn::Gold() const { return Read<int>(Player(world,player)+0xC8); }

bool Turn::Contains(Tile t) const {
  auto g = Geometry(world);
  if (t.layer < 0 || t.layer >= Read<int>(g+8) || t.xy.x < 0 || t.xy.x >= Read<int>(g+4)) return false;
  auto limits = Read<Point>(Read(g+0x18)+8*t.xy.x);
  return t.xy.y >= limits.x && t.xy.y < limits.y;
}

Point Turn::Project(Tile t) const {
  auto g = Geometry(world);
  auto [x,y] = t.xy;
  return {(y-x)*32 + Read<int>(g+12)/2,
          (x+y-Read<int>(g+4))*16 + Read<int>(g+16)/2 - Read<uint16_t>(Cell(world,t,true))};
}

Point Turn::Screen(Point pixel) const {
  auto box = map.Bounds();
  return pixel - Origin() + Point{box.x,box.y};
}

// The movement at sea and on land are separate numbers.
Movement Moves(Guest& guest, Address army) {
  if (!army || Read(army) != ArmyTable) return {};
  auto sailing = guest.Virtual(MapInfo(army),14);
  return {int(guest.Virtual(army+0x74,9,{sailing})),int(guest.Virtual(army+0x74,10,{sailing}))};
}

Tile PickTile(Guest& guest, const Turn& t, Point pixel) {
  auto out = guest.Temp<Point>();
  if (!(guest.Method(t.map.id+0xC8,PickGround,{guest.Temp(pixel-t.Origin()),out}) & 255)) return {};
  return {Read<Point>(out),t.layer};
}

namespace {
struct Query {
  Address point[20]{PathPoint};
  Address path[5]{Path};
};
struct Event {
  Point local, screen;
  uint8_t left = 0, middle = 0, right = 0, ctrl = 0, shift = 0;
};

Address Pick(Guest& g, const Turn& t, Address local) {
  if (!t.army || !t.frame.At(0x284)) return 0;
  auto p = g.Temp(Query{});
  return (g.Method(t.map.id,PickDestination,{local,p}) & 255) ? p : 0;
}

std::string Hover(Guest& g, const Turn& t, Point local) {
  auto out = g.Temp<std::array<Address,4>>();
  g.Virtual(t.map.id,4,{out,Address(local.x),Address(local.y)});
  auto text = String(out);
  g.Method(out,ClearString,{1});
  auto prefix = text.find("]: ");
  if (prefix != std::string::npos) text.erase(0,prefix+3);
  return text;
}

std::string ObjectName(Guest& g, Address obj, Address out) {
  g.Virtual(obj,2,{out});
  auto text = String(out);
  g.Method(out,ClearString,{1});
  // A shrine's second line names the spell. Our labels are one line.
  std::replace(text.begin(),text.end(),'\n',' ');
  return text;
}

Address Subject(Guest& g, const Turn& t, Address point) {
  // Same target and visibility check as right click (4F64B0).
  int direction = int(Read(point+4) << 26) >> 27;
  auto obj = g.Method(t.world,UnderPath,{point+0x1C,Address(direction),t.army+0x74});
  if (!obj || (g.Method(obj,Hidden,{Address(t.viewer)}) & 255)) return 0;
  return obj;
}

Address ObjectAt(Guest& g, const Turn& t, Point local) {
  int index = g.Method(t.map.id,0x4F70E0,{g.Temp(local)});
  if (index < 0) return 0;
  auto obj = Read(Read(t.world+0x5FC)+12*index);
  if (!obj || (g.Method(obj,Hidden,{Address(t.viewer)}) & 255)) return 0;
  return obj;
}

// The road itself has no subject. Follow the pathfinder's guard
// directions as the mover does (543C5C), then apply map visibility.
Address Guard(Guest& g, const Turn& t, Destination goal) {
  auto [xy,layer] = goal.tile;
  auto army = g.Call(0x4FDF80,{t.world,t.frame.At(0x284),Address(xy.x),Address(xy.y),
                                Address(layer),goal.level,t.army+0x74,0});
  if (!army || Read(army) != ArmyTable) return 0;
  auto tile = Position(army);
  if (!t.Contains(tile) || !Visible(Cell(t.world,tile),t.viewer)) return 0;
  if (g.Method(army+12,Hidden,{Address(t.viewer)}) & 255) return 0;
  return army+12;
}

std::string Verb(Guest& g, const Turn& t, Address point, Route& route) {
  auto obj = Subject(g,t,point);
  route.subject = obj;
  if (!obj) {
    // 5439E0: without an object trigger the mover lands a sailing
    // army when the destination passes the game's shore test.
    if ((g.Virtual(MapInfo(t.army),14) & 255) &&
        (g.Method(Cell(t.world,route.goal.tile),0x405350) & 255)) return "Land";
    if (!(Read(point+4) & 0x200000)) return "Move";
    route.intercepted = route.guarded = true;
    route.subject = Guard(g,t,route.goal);
    if (!route.subject) {
      route.name = "Guarded route";
      return "Move";
    }
    route.kind = "t_army";
    route.name = ObjectName(g,route.subject,g.Temp<std::array<Address,4>>());
    return "Attack";
  }
  route.kind = ClassOf(obj);
  route.name = ObjectName(g,obj,g.Temp<std::array<Address,4>>());
  if (route.kind == "t_army") {
    // 522560 checks for an empty ship before considering ownership.
    // The cursor alone says Meet for a ship we own.
    auto other = obj-12;
    if ((g.Method(other+0x74,0x63FCB0) & 255) && (g.Virtual(MapInfo(other),14) & 255) &&
        !(g.Virtual(MapInfo(t.army),14) & 255)) return "Board ship";
    auto cursor = g.Virtual(obj,8,{t.map.id,t.army}) - t.map.id;
    if (cursor == 0x14C) return "Meet";
    if (cursor == 0xE4 || cursor == 0xEC) return "Board";
    return "Attack";
  }
  if (route.kind == "t_town" || route.kind == "t_adv_garrison") {
    // Town v8 (894E60) compares owners and teams. Garrison v8
    // (4429E0) also checks that there's actually someone to fight.
    auto cursor = g.Virtual(obj,8,{t.map.id,t.army});
    return cursor == t.map.id+0xFC ? "Attack" : "Enter";
  }
  if (route.kind == "t_quest_gate" || route.kind == "t_adv_border_gate") return "Try to pass";
  if (route.kind == "t_adv_subterranean_gate") return t.layer ? "Go to surface" : "Go underground";
  if (route.kind == "t_gateway" || route.kind == "t_adv_teleporter_entrance") return "Teleport";
  if (route.kind == "t_adv_whirlpool") return "Sail through";
  if (route.kind == "t_campfire" || route.kind == "t_adv_travelers_backpack") return "Take";
  if (route.kind.find("chest") != std::string::npos) return "Open";
  if (route.kind.find("artifact") != std::string::npos ||
      route.kind == "t_material_pile" || route.kind.find("resource") != std::string::npos) return "Take";
  return "Visit";
}

void Trace(const Turn& t, Address path, Movement moves, Route& route) {
  auto start = Read(path+8), end = Read(path+12);
  if (!start || end <= start || (end-start)%Stride || (end-start)/Stride > 8192) return;

  route.cost = Read<int>(start+0x2C);
  route.firstCost = Read<int>(end-Stride+0x2C);
  if (moves.daily > 0 && route.cost > moves.left)
    route.days = 1 + (route.cost-moves.left-1)/moves.daily;

  for (auto p = end; p != start;) {
    p -= Stride;
    auto [tile,level] = Goal(p+0x40);
    if (!t.Contains(tile)) continue;
    bool today = Read<int>(p+0x2C) <= moves.left;
    // Match the original yellow arrow (4D8250), not the undisclosed
    // guards beyond today's red part of the route.
    bool guard = today && Read<uint8_t>(Cell(t.world,tile)+13+level);
    route.guarded |= guard;
    if (tile.layer == t.layer) route.steps.push_back({t.Project(tile),today,guard});
  }
}
}

Route Preview(Guest& g, const Turn& t, Point pixel, Movement moves) {
  // Stopping the mover restores the old arrows. Hide that decoration
  // without changing the army's actual saved path.
  if (Read(t.world+0x620) != Read(t.world+0x624)) g.Method(t.world,ClearArrows);
  Route route;
  auto local = pixel-t.Origin();
  route.name = Hover(g,t,local);
  if (t.army && t.layer == t.home.layer && t.Contains(t.home) && pixel == t.Project(t.home)) {
    route.self = true;
    route.name = ArmyName(g,t.army);
    return route;
  }

  auto object = ObjectAt(g,t,local);
  if (!t.army && OwnsTown(CurrentKingdom(),object)) {
    route.directTown = object;
    return route;
  }
  // An army can visit a mine to exchange troops. Double-clicking it
  // instead would open the remote view without that army.
  if (object && (!t.army || Sanctuary(object)) && HoldsArmy(g,object)) {
    route.garrison = object;
    route.action = Sanctuary(object) ? "Leave" : "Open garrison";
    route.kind = ClassOf(object);
    route.name = ObjectName(g,object,g.Temp<std::array<Address,4>>());
    return route;
  }
  auto p = Pick(g,t,g.Temp(local));
  if (!p) return route;
  route.goal = Goal(p+0x40);
  auto [xy,layer] = route.goal.tile;
  auto path = p+Stride;
  auto found = g.Method(t.frame.At(0x284),FindPath,
      {Address(xy.x),Address(xy.y),Address(layer),route.goal.level,path,0xFFFFFFFF});
  if (found & 255) {
    // The native arrow painter (4D830F) refreshes these cells lazily.
    // Our dots bypass it, so a load can leave blank cells and a battle
    // can leave old ones. The game invalidates W+E8 with the search.
    g.Method(t.world,0x4D7E90);
    Trace(t,path,moves,route);
  }
  g.Method(path+4,ClearVector);
  if (route.Reachable()) {
    route.action = Verb(g,t,p,route);
    // 5228D1 (board) and 52161A (land) both skip clearing movement
    // when a hero in this army has the movement-preserving ability.
    if (route.action == "Board ship" || route.action == "Land")
      route.endsMovement = !(g.Method(t.army+0x74,0x641D00) & 255);
  }
  return route;
}

// The map cursor asks the active handler's v2 whether this point is
// legal. An invalid click would still dismiss the spell in 4F5C80.
static bool CanTarget(Guest& g, const Turn& t, Point pixel) {
  return t.targeter && (g.Virtual(t.targeter,2,{t.map.id,g.Temp(pixel-t.Origin())}) & 255);
}

// 508447: Mire is the only spell that installs a map targeter. Its
// copy of the spellbook record starts at +14, with the spell ID at +24.
static bool Mire(const Turn& t) { return t.targeter && Read(t.targeter) == 0x979DFC; }

SpellAim SpellAt(Guest& g, const Turn& t, Point pixel) {
  SpellAim aim;
  if (!Mire(t)) return aim;
  auto id = Read(t.targeter+0x24);
  if (id < 188) aim.spell = String(0xAC75D0+id*0x88);
  if (!CanTarget(g,t,pixel)) return aim;

  // Use the same pick as the actual cast (505B70), including hits on
  // the drawing rather than the ground under the army.
  auto local = pixel-t.Origin();
  auto obj = g.Method(t.map.id,0x4F7610,{Address(local.x),Address(local.y)});
  if (obj && Read(obj-12) == ArmyTable && !(g.Method(obj,Hidden,{Address(t.viewer)}) & 255))
    aim.target = ObjectName(g,obj,g.Temp<std::array<Address,4>>());
  return aim;
}

std::vector<Place> SpellTargets(Guest& g, const Turn& t) {
  std::vector<Place> targets;
  if (!Mire(t) || !t.army) return targets;
  // Walk the same army ring as the guard map, not the list of places
  // reachable on foot. 505F40 is the targeter's own army test for
  // allegiance, range, layer, immunity and existing effects.
  auto head = Read(t.world+0x68);
  auto text = g.Temp<std::array<Address,4>>();
  for (auto p = Read(head); p && p != head; p = Read(p)) {
    auto obj = Read(p+8);
    if (!obj || Read(obj-12) != ArmyTable) continue;
    auto tile = Position(obj-12);
    if (tile.layer != t.layer || !t.Contains(tile) || !Visible(Cell(t.world,tile),t.viewer)) continue;
    if (g.Method(obj,Hidden,{Address(t.viewer)}) & 255) continue;
    if (!(g.Method(t.targeter,0x505F40,{obj-12}) & 255)) continue;
    auto d = tile.xy-t.home.xy;
    targets.push_back({tile,ObjectName(g,obj,text),d.x*d.x+d.y*d.y});
  }
  std::stable_sort(targets.begin(),targets.end(),[](auto& a,auto& b){ return a.cost < b.cost; });
  return targets;
}

void CancelTarget(Guest& g, const Turn& t) {
  if (t.targeter && AdventureTurn(Inspect()) == t) g.Method(t.map.id,0x4F89F0);
}

void Act(Guest& g, const Turn& t, Point pixel, const Route& route) {
  auto screen = t.Screen(pixel);
  if (AdventureTurn(Inspect()) != t || !t.map.Bounds().Contains(screen) || Hit(g,screen) != t.map) return;

  Event e{pixel-t.Origin(),screen,1};
  auto click = [&] {
    g.Virtual(t.map.id,9,{g.Temp(e)});
    g.Virtual(t.map.id,10,{g.Temp(Event{e.local,screen})});
  };
  if (t.targeter) {
    if (CanTarget(g,t,pixel)) click();
    return;
  }
  if (route.self) {
    // The map's double-click slot is a no-op on an army. Use the
    // army list command, including its check for a live mover.
    g.Method(t.frame.id,ArmyDialog,{t.army});
    return;
  }
  if (route.garrison) {
    if (ObjectAt(g,t,e.local) == route.garrison) Manage(g,route.garrison);
    return;
  }
  if (route.directTown) {
    if (!t.army && ObjectAt(g,t,e.local) == route.directTown)
      Enter(g,CurrentKingdom(),route.directTown);
    return;
  }
  auto target = Pick(g,t,g.Temp(e.local));
  if (!target || Goal(target+0x40) != route.goal) return;

  // Dispatch synchronously: two queued SDL clicks could put the second
  // into a new dialog or stop a move in single-click mode.
  for (int press = 0; press < 2; ++press) {
    click();
    if (press || !Read<uint8_t>(ConfirmMove) || AdventureTurn(Inspect()) != t || t.Screen(pixel) != screen ||
        Goal(t.army+0x120) != route.goal || !Read(t.army+0x114)) return;
  }
}

namespace {
std::string Stacks(Guest& g, Address array, int knowledge) {
  std::string result;
  auto out = g.Temp<std::array<Address,4>>();
  for (int i = 0; i < 7; ++i) {
    auto stack = Read(array+0x10+4*i);
    if (!stack) continue;
    // 64F7CD reveals creature quantities at 1, not hero details.
    bool hero = Read(stack+8) == 0x989298;
    bool exact = knowledge >= (hero ? 4 : 1);
    if (exact) g.Virtual(stack+8,14,{out,0,0xFFFFFFFF});
    else g.Virtual(stack,20,{out});
    auto line = String(out);
    g.Method(out,ClearString,{1});
    if (line.empty()) continue;
    if (exact && hero) {
      if (DeadHero(stack)) line += " (dead)";
      line += "   ·   Level " + std::to_string(Read(stack+0x6A0));
    } else if (exact) {
      auto count = g.Virtual(stack+8,16);
      if (!count) continue;
      line = std::to_string(count) + " " + line;
    }
    if (!result.empty()) result += "\n";
    result += line;
  }
  return result;
}

void ReadPopup(Window window, std::string& text, int depth = 0) {
  if (depth > 8) return;
  auto line = window.Text();
  if (!line.empty()) {
    if (!text.empty()) text += "\n";
    text += line;
  }
  for (auto child : window.Children()) ReadPopup(child,text,depth+1);
}
}

std::string InspectGarrison(Guest& g, Address object) {
  return HoldsArmy(g,object) ? Stacks(g,object+0x54,4) : "";
}

std::string Explain(Guest& g, const Turn& t, Point pixel, const Route& route) {
  if (route.self) return Stacks(g,t.army+0x74,4);
  if (route.garrison) return InspectGarrison(g,route.garrison);

  auto local = pixel-t.Origin();
  auto path = Pick(g,t,g.Temp(local));
  auto obj = path ? Subject(g,t,path) : 0;
  if (route.intercepted) {
    obj = Guard(g,t,route.goal);
    if (!obj || obj != route.subject) return "The guards are out of sight.";
  } else if (!obj) obj = ObjectAt(g,t,local);
  if (obj && (Read(obj) == 0x97ABA0 || Read(Read(obj)+37*4) == 0x442A60)) {
    // Army and garrison right-clicks go to 53FCE0 with two different
    // array offsets. Match scouting; don't enumerate an unseen force.
    int knowledge = g.Method(obj,0x4FAF40);
    if (knowledge < 0) return route.name;
    auto array = obj + (Read(obj) == 0x97ABA0 ? 0x68 : 0x54);
    auto stacks = Stacks(g,array,knowledge);
    return stacks.empty() ? "No troops" : stacks;
  }

  // Map right click builds a modeless popup. Read only its actual
  // text children, then close it before the next paint. A specialized
  // modal (e.g. a garrison) still gets its own input loop.
  auto screen = t.Screen(pixel);
  if (Hit(g,screen) != t.map) return {};
  g.Virtual(t.map.id,20,{g.Temp(Event{local,screen})});
  auto popup = Inspect().Dialog();
  if (popup.Table() != 0x98EC1C) return {};
  std::string text;
  ReadPopup(popup,text);
  g.Method(popup.id,0x71F5F0,{1});
  return text;
}

bool SafeStep(const Turn& t, Tile next, const Route& r) {
  if (r.steps.size() != 1 || r.days || r.guarded || r.action != "Move" ||
      r.goal.tile != next || !t.Contains(next)) return false;
  auto cell = Cell(t.world,next);
  return Visible(cell,t.viewer) && !Occupied(cell,r.goal.level);
}

namespace {
bool AnyHero(Guest& g, Address army, auto qualifies) {
  for (int i = 0; i < 7; ++i) {
    auto stack = Read(army+0x84+4*i);
    if (!stack || DeadHero(stack)) continue;
    auto hero = g.Virtual(stack+8,5);
    if (hero && qualifies(hero)) return true;
  }
  return false;
}

// Fountains don't change their name. 441950 tests existing bonuses
// before granting them; the fourth type combines two of the others.
bool Fountain(Guest& g, Address army, Address type) {
  return AnyHero(g,army,[&](Address hero) {
    auto missing = [&](Address effect){ return !(g.Virtual(hero,46,{effect}) & 255); };
    switch (type) {
      case 0: return missing(0x99);
      case 1: return missing(0x92);
      case 2: return missing(0x39);
      case 3: return missing(0x99) || missing(0x39);
      default: return true;
    }
  });
}

// The name methods consult different state before appending visited.object
// or no_benefit.object. Ask the same questions, not the translated text.
bool Useful(Guest& g, const Turn& t, Address obj) {
  constexpr Address Owner = 0x44C930, Effect = 0x875CA0, Type = 0x875CB0;
  if (Read(obj) == 0x98CCEC) { // t_mine, same owner lookup as 4429E0
    auto info = obj+0x40+Read(Read(obj+0x40)+8);
    return g.Method(info,Owner) != Player(t.world,t.player);
  }
  if (Read(obj) == 0x974B4C) return Fountain(g,t.army,Read(g.Method(obj,Effect)+4));
  // Don't consult a spell or skill until the player knows what it is.
  auto discovered = [&](Address offset) {
    auto p = Read(obj+offset);
    return p && p+t.player < Read(obj+offset+4) && Read<uint8_t>(p+t.player);
  };
  switch (Read(Read(obj)+8)) {
    case 0x46C550: // shrine visit (46B8A0): not known and learnable
      return !discovered(0x68) || AnyHero(g,t.army,[&](Address hero) {
        auto spell = Read(obj+0x48);
        return !(g.Method(hero+0x780,0x46D240,{spell}) & 255) && (g.Virtual(hero,63,{spell}) & 255);
      });
    case 0x58BA90: // hut visit (58AE80): room for another primary skill
      return !discovered(0x60) || AnyHero(g,t.army,[&](Address hero) {
        return g.Method(hero,0x72A860) < 5 && int(g.Virtual(hero+8,20,{Read(obj+0x58)})) < 0;
      });
    case 0x443730: // keymaster's tent: the whole player has the key
      return !(g.Method(Player(t.world,t.player),0x7E10C0,{Read(obj+0x4C)}) & 255);
    case 0x779BA0: // mana source
      return g.Method(obj,0x779A00,{t.army}) & 255;
    case 0x4489E0: // movement booster
      return int(g.Method(t.army+0x74,0x642050,{g.Method(obj,Effect)})) <= 0;
    case 0x473670: // temple
      return g.Call(0x4735A0,{t.army,g.Method(obj,Type),g.Method(obj,Effect)}) > 1;
    case 0x84A050: // single-use: each hero has a separate visit history
      return AnyHero(g,t.army,[&](Address hero) {
        return !(g.Method(hero,0x72C480,{obj}) & 255);
      });
    case 0x75E010: // luck or morale: one unaffected stack is enough
      for (int i = 0; i < 7; ++i) {
        auto stack = Read(t.army+0x84+4*i);
        if (stack && g.Virtual(stack+8,16) && !(g.Method(stack,0x652200,{g.Method(obj,Effect)}) & 255))
          return true;
      }
      return false;
    default: return true;
  }
}
}

// The straight screen step crosses a staggered pair of half-steps.
// Keep a direct target; otherwise prefer a useful nearer neighbour.
// Ties go to the same grid axis in either direction.
Tile Snap(Guest& g, const Turn& t, Tile from, Tile straight) {
  auto useful = [&](Tile tile) {
    if (!t.Contains(tile)) return false;
    if (t.army && tile == t.home) return true;
    auto cell = Cell(t.world,tile);
    if (!Visible(cell,t.viewer)) return false;
    for (unsigned level : {0,1}) {
      if (!Occupied(cell,level)) continue;
      auto at = g.Temp(Destination{tile,level});
      auto obj = g.Method(t.world,VisitAt,{at,t.army ? t.army+0x74 : 0});
      if (!obj || (g.Method(obj,Hidden,{Address(t.viewer)}) & 255)) continue;
      if (!t.army) return OwnsTown(CurrentKingdom(),obj);
      if (Useful(g,t,obj)) return true;
    }
    return false;
  };
  if (useful(straight)) return straight;
  Tile x{{straight.xy.x,from.xy.y},from.layer};
  Tile y{{from.xy.x,straight.xy.y},from.layer};
  if (useful(x)) return x;
  if (useful(y)) return y;
  return straight;
}

std::vector<Place> Places(Guest& g, const Turn& t, Tile center, bool labels) {
  std::vector<Place> result;
  if (!t.army || !t.Contains(center) || !t.frame.At(0x284)) return result;
  auto path = g.Temp(Query{});
  auto text = g.Temp<std::array<Address,4>>();
  auto box = t.map.Bounds();
  // One neighbourhood on demand, never the whole world. Budget 16
  // bytes of guest scratch per occupied site, even on a packed map.
  constexpr int radius = 18;
  int remaining = 220;
  std::vector<Address> objects;
  for (int x = -radius; x <= radius; ++x) {
    for (int y = -radius; y <= radius; ++y) {
      Tile tile{center.xy+Point{x,y},center.layer};
      if (!t.Contains(tile) || tile == t.home) continue;
      auto cell = Cell(t.world,tile);
      if (!Visible(cell,t.viewer)) continue;
      if (labels && !box.Contains(t.Screen(t.Project(tile)))) continue;

      for (unsigned level : {0,1}) {
        if (!Occupied(cell,level) || !remaining) continue;
        --remaining;
        auto dest = g.Temp(Destination{tile,level});
        auto obj = g.Method(t.world,VisitAt,{dest,t.army+0x74});
        if (!obj || obj == t.army+12 || (g.Method(obj,Hidden,{Address(t.viewer)}) & 255)) continue;

        int cost = 0;
        if (!labels) {
          if (!(g.Method(t.map.id,TilePath,{dest,path}) & 255)) continue;
          cost = Read<int>(path+0x2C);
          if (cost <= 0) continue;
        }

        auto match = std::find(objects.begin(),objects.end(),obj);
        if (match != objects.end()) {
          auto& old = result[match-objects.begin()];
          if (cost < old.cost) { old.tile = tile; old.cost = cost; }
          continue;
        }
        auto name = ObjectName(g,obj,text);
        if (name.empty() || (!labels && !Useful(g,t,obj))) continue;
        objects.push_back(obj);
        result.push_back({tile,name,cost});
      }
    }
  }
  std::stable_sort(result.begin(),result.end(),[](const Place& a,const Place& b){ return a.cost < b.cost; });
  return result;
}

MovableArmy Available(Guest& g, const Turn& t, int direction) {
  // Match 4B2930: skip sleeping armies and those that can't afford
  // the next point of their queued path.
  auto armies = ArmiesOf(Player(t.world,t.player));
  int count = armies.size();
  int index = direction > 0 ? -1 : 0;
  for (int i = 0; i < count; ++i)
    if (armies[i] == t.army) index = i;

  for (int i = 0; i < count; ++i) {
    index = (index+direction+count)%count;
    auto army = armies[index];
    if (Read<uint8_t>(army+0x13C)) continue;
    auto movement = Moves(g,army);
    if (movement.left <= 0 || movement.left < int(g.Method(army,0x523220))) continue;
    return {army,ArmyName(g,army)};
  }
  return {};
}

bool SelectArmy(Guest& g, const Turn& t, int direction) {
  if (!t.ready || t.walking || AdventureTurn(Inspect()) != t) return false;
  auto army = Available(g,t,direction);
  if (!army.id) return false;
  g.Method(t.frame.id,0x4B5EB0,{army.id});
  return true;
}

bool ReminderEnabled() { return Read<uint8_t>(0xA75644); }

bool MovementQuestion(Window w) {
  if (w.Table() != 0x97CA98 || w != Modal()) return false;
  auto message = String(0xA98F30);
  if (message.empty()) return false;
  for (auto child : w.Children()) if (child.Text() == message) return true;
  return false;
}

void EndTurn(Guest& g, const Turn& t) {
  if (t.ready && !t.walking && AdventureTurn(Inspect()) == t)
    g.Method(t.frame.id,0x4B2930,{0});
}

std::string Opponent(const Turn& t) {
  auto player = Player(t.world,t.player);
  if (!player) return {};
  // 7E5C80 names computer players by banner colour, not "Computer".
  auto color = Read(player+0x84);
  if (color < 6 && Read<uint8_t>(player+0x88)) {
    auto key = 0xAC1420 + 20*color;
    if (Read<uint8_t>(key+16)) return String(key);
    constexpr const char* names[]{"Red","Blue","Green","Orange","Purple","Teal"};
    return names[color];
  }
  return String(player+0x13C);
}

Destination PendingGoal(const Turn& t) {
  // 523220: only a nonempty path is an unfinished order. The goal
  // coordinates alone can outlive the last step.
  if (!t.army || !Read(t.army+0x114) || Read(t.army+0x114) >= Read(t.army+0x118)) return {};
  return Goal(t.army+0x120);
}

void StopWalk(Guest& g, const Turn& t) {
  if (t.walking && AdventureTurn(Inspect()) == t) g.Method(t.map.id,Stop);
}
}
