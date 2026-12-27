// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#include "runtime/runtime.h"
#include <cstring>

namespace recomp::gen {
void f_00497810_lifted(Ctx&);

namespace {
using Address = uint32_t;
struct Tile { uint32_t x, y, z, level; };
struct Result {
  Tile tiles[8];
  uint8_t blocked[8];
  uint8_t valid[8];
  Address last;
};

// 497810, 4D7BD0 and 4D79D0 each initialize their own pointer to
// 705B80's compass. Leave initialization and any other layout alone.
bool CompassReady() {
  static constexpr int steps[][2] = {
    {-1,0}, {-1,1}, {0,1}, {1,1}, {1,0}, {1,-1}, {0,-1}, {-1,-1}
  };
  return (Rd8(0xA982F0)&1) && (Rd8(0xA99300)&1) && (Rd8(0xA99308)&1) &&
         Rd32(0xA982EC) == 0xABA3D0 && Rd32(0xA992FC) == 0xABA3D0 &&
         Rd32(0xA99304) == 0xABA3D0 && !std::memcmp(GPtr(0xABA3D0),steps,sizeof steps);
}

// 406110 uses a different half-open y range for each column.
bool Interior(Address world, Tile p) {
  auto geometry = Rd32(Rd32(world+4)+8);
  auto bounds = Rd32(geometry+0x18);
  if (p.x < 1 || p.x >= Rd32(geometry+4)-1 || p.z >= Rd32(geometry+8)) return false;
  for (auto x = p.x-1; x <= p.x+1; ++x) {
    if (int(p.y) <= int(Rd32(bounds+8*x)) || int(p.y+1) >= int(Rd32(bounds+8*x+4)))
      return false;
  }
  return true;
}

// 44C930 calls world and owner getters. Only inline the two known
// t_army thunks. Shift zero means no player to test against.
bool Viewer(Address army, unsigned& shift) {
  if (!army) return false;
  auto info = army+4+Rd32(Rd32(army+4)+4);
  if (Rd32(info) != 0x97AA9C) return false;
  auto base = info-Rd32(info-4);
  auto world = Rd32(base-0x14C);
  int owner = Rd32(base-0x74);
  if (!world || owner < 0) return true;
  auto ref = Rd32(Rd32(world+0x640)+4*owner);
  if (!ref) return true;
  auto player = Rd32(ref-4+0x2B8);
  if (player > 6) return false;
  shift = 11+3*player;
  return true;
}

// 4CBC10 gives objects precedence over terrain in three search modes.
// Only skip a virtual call if its target is the constant-false stub.
bool Terrain(Address world, Address cell, unsigned mode, uint8_t& blocked) {
  blocked = Rd8(cell+0x14) != 0;
  bool objectsFirst = mode == 8 || mode == 9 || mode == 15;
  if (blocked && !objectsFirst) return true;
  auto first = Rd32(cell+0x28), end = Rd32(cell+0x2C);
  if (!first || first == end) return true;
  auto objects = Rd32(world+0x5FC);
  for (auto p = first; p < end; p += 4) {
    auto object = Rd32(objects+12*Rd32(p));
    if (Rd32(Rd32(object)+0x18) != 0x652640) return false;
  }
  blocked = 0;
  return true;
}

// An edge is stored on just one side. 4D79D0 checks all four sides
// of the square before allowing a diagonal. Reuse the two near edges.
bool Wall(Address from, Address to, unsigned d) {
  auto side = d == 0 || d == 6 ? from : to;
  return Rd8(side + (d == 0 || d == 4 ? 0x18 : 0x16));
}

void Walls(Address center, const Address* cells, uint8_t* blocked) {
  bool walls[8];
  for (unsigned i = 0; i < 8; i += 2) walls[i] = Wall(center,cells[i],i);
  for (unsigned i = 1; i < 8; i += 2) {
    auto a = (i+1)&7, b = i-1;
    walls[i] = walls[a] || walls[b] || Wall(cells[i],cells[a],(i+3)&7)
                                    || Wall(cells[i],cells[b],(i+5)&7);
  }
  for (unsigned i = 0; i < 8; ++i) blocked[i] |= walls[i];
}

// No guest writes until we know the entire ring is ordinary. In
// particular, 4D7BD0 can change level at a bridge. At ground level
// with no neighbouring bridges it always returns false.
bool Ordinary(const Ctx& c, Result& out) {
  auto world = Rd32(c.ecx+0x24);
  auto point = Rd32(c.esp+4)+0x40;
  Tile p;
  std::memcpy(&p,GPtr(point),sizeof p);
  if (uint8_t(p.level) || !CompassReady() || !Interior(world,p)) return false;

  auto mode = Rd32(c.ecx+0x28);
  unsigned viewer = 0;
  if ((mode == 0 || mode == 2) && Rd8(0xA75650) && !Viewer(Rd32(c.esp+8),viewer))
    return false;

  auto layer = Rd32(world+0x30C) + 68*p.z*Rd32(world+0x2F4);
  auto rows = Rd32(Rd32(world+0x300)+8);
  Address cells[8];
  for (unsigned i = 0; i < 8; ++i) {
    auto x = p.x+Rd32(0xABA3D0+8*i);
    auto y = p.y+Rd32(0xABA3D4+8*i);
    auto cell = layer + 68*(Rd32(rows+12*x)+y);
    if (Rd8(cell+0x1C) || !Terrain(world,cell,mode,out.blocked[i])) return false;
    if (viewer && !((Rd32(cell) >> viewer)&7)) out.blocked[i] = 1;
    cells[i] = cell;
    out.tiles[i] = {x,y,p.z,p.level};
    out.valid[i] = 1;
  }
  Walls(layer + 68*(Rd32(rows+12*p.x)+p.y),cells,out.blocked);
  out.last = cells[7];
  return true;
}
}

bool TryNeighbours(Ctx& c) {
  Result result;
  if (!Ordinary(c,result)) return false;
  auto tiles = Rd32(c.esp+16), blocked = Rd32(c.esp+20), valid = Rd32(c.esp+24);
  std::memcpy(GPtr(tiles),result.tiles,sizeof result.tiles);
  std::memcpy(GPtr(blocked),result.blocked,sizeof result.blocked);
  std::memcpy(GPtr(valid),result.valid,sizeof result.valid);
  // Even the argument slots used as scratch match the original.
  Wr32(c.esp+16,result.last);
  Wr32(c.esp+20,tiles+128);
  Wr32(c.esp+24,valid-blocked);
  c.esp += 28;
  return true;
}

// A local timing tool can define this and bring its own version.
#ifndef H4_TURN_TEST
void f_00497810(Ctx& c) {
  if (!TryNeighbours(c)) f_00497810_lifted(c);
}
#endif
}
