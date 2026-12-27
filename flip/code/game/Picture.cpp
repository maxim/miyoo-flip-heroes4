// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#include "game/Picture.h"
#include "runtime/hle/ddraw_impl.h"
#include <array>

namespace flip::game {
Paint::Icon RGB565(Address bits, int w, int h, int pitch) {
  if (!bits || w <= 0 || h <= 0 || w > 1024 || h > 1024 || pitch < w*2 || pitch > 16384) return {};
  auto result = std::make_shared<Paint::Image>();
  result->w = w;
  result->h = h;
  result->pixels.reserve(w*h);
  std::array<uint16_t,1024> row;
  for (int y = 0; y < h; ++y) {
    if (!Copy(uint64_t(bits)+pitch*y,row.data(),w*2)) return {};
    for (int x = 0; x < w; ++x) {
      unsigned c = row[x];
      result->pixels.push_back(0xff000000u | (c>>11)*255/31<<16 |
                               ((c>>5)&63)*255/63<<8 | (c&31)*255/31);
    }
  }
  return result;
}

Paint::Icon Bitmap(Address p) {
  struct MemoryBitmap { Address vt; int w,h,pitch; Address data; };
  auto b = Read<MemoryBitmap>(p);
  if (b.vt != vt::Memory16 && b.vt != vt::Raw16) return {};
  return RGB565(b.data,b.w,b.h,b.pitch);
}

Paint::Icon Snapshot(Rect r) {
  using Surface = recomp::ddraw::Surface;
  auto s = recomp::com::As<Surface>(Read(va::Back));
  if (!s || s->kind != Surface::Kind::Offscreen || !s->mem ||
      s->fmt != recomp::gfx::Format::R5G6B5 || r.x < 0 || r.y < 0 ||
      r.w <= 0 || r.h <= 0 || r.x > s->width-r.w || r.y > s->height-r.h) return {};
  return RGB565(s->mem+r.y*s->pitch+r.x*2,r.w,r.h,s->pitch);
}
}

