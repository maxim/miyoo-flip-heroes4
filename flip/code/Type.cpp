// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#include "Paint.h"
#include <SDL3/SDL_stdinc.h>
#include <cmath>
#include <map>
#define STB_TRUETYPE_IMPLEMENTATION
#define STBTT_STATIC
#include "stb_truetype.h"

// The fonts and their OFL text travel with the executable on your own
// device. /src is where the build container has this folder.
asm(".pushsection .rodata\n"
    ".global flip_read,flip_bold\n.hidden flip_read,flip_bold\n"
    ".balign 4\nflip_read: .incbin \"/src/flip/fonts/flipread.ttf\"\n"
    ".balign 4\nflip_bold: .incbin \"/src/flip/fonts/flipbold.ttf\"\n"
    ".incbin \"/src/flip/fonts/flipfont-OFL.txt\"\n.popsection");
extern "C" const unsigned char flip_read[], flip_bold[];

namespace flip::Paint {
struct Glyph {
  int x, y, w, h;
  float advance;
  std::vector<uint8_t> coverage;
};
struct Font {
  stbtt_fontinfo face{};
  std::map<int,Glyph> cache;
  float scale;
  int baseline;

  Font(const unsigned char* data,int size) {
    stbtt_InitFont(&face,data,0);
    scale = stbtt_ScaleForMappingEmToPixels(&face,size);
    int ascent,descent;
    stbtt_GetFontVMetrics(&face,&ascent,&descent,nullptr);
    baseline = int(std::round((size+5+(ascent+descent)*scale)/2));
  }

  const Glyph& Get(int c) {
    auto [it,added] = cache.try_emplace(c);
    Glyph& g = it->second;
    if (added) {
      int advance;
      stbtt_GetCodepointHMetrics(&face,c,&advance,nullptr);
      g.advance = advance*scale;
      auto* data = stbtt_GetCodepointBitmap(&face,scale,scale,c,&g.w,&g.h,&g.x,&g.y);
      if (data) g.coverage.assign(data,data+g.w*g.h);
      else g.w = g.h = 0;
      stbtt_FreeBitmap(data,nullptr);
    }
    return g;
  }
};

static Font& Face(Type t) {
  static Font fonts[]{{flip_bold,17},{flip_read,21},{flip_bold,23},{flip_bold,64}};
  return fonts[int(t)];
}

static int Next(std::string_view& s) {
  auto p = s.data();
  size_t length = s.size();
  auto c = SDL_StepUTF8(&p,&length);
  s.remove_prefix(std::max<size_t>(1,p-s.data()));
  return c;
}
int LineHeight(Type t) {
  constexpr int heights[]{22,26,28,72};
  return heights[int(t)];
}
int Width(Type t, std::string_view s) {
  auto& font = Face(t);
  float advance = 0;
  while (!s.empty()) advance += font.Get(Next(s)).advance;
  return std::lround(advance);
}

int Text(Type t, Point pos, std::string_view s, Color color) {
  auto& font = Face(t);
  float advance = 0;
  while (!s.empty()) {
    auto& g = font.Get(Next(s));
    auto origin = pos+Point{int(std::lround(advance))+g.x,font.baseline+g.y};
    for (int y = 0; y < g.h; ++y)
      for (int x = 0; x < g.w; ++x)
        Pixel(origin+Point{x,y},color,g.coverage[y*g.w+x]);
    advance += g.advance;
  }
  return std::lround(advance);
}

// Number of complete UTF-8 bytes fitting the measure.
static size_t Prefix(Type t, std::string_view s, int width) {
  auto& font = Face(t);
  size_t size = s.size(), used = 0;
  float advance = 0;
  while (!s.empty()) {
    advance += font.Get(Next(s)).advance;
    if (std::lround(advance) > width) break;
    used = size-s.size();
  }
  return used;
}

std::string Fit(Type t, std::string_view s, int width) {
  if (Width(t,s) <= width) return std::string(s);
  int room = width-Width(t,"…");
  if (room < 0) return {};
  return std::string(s.substr(0,Prefix(t,s,room)))+"…";
}

std::vector<std::string> Wrap(Type t, std::string_view s, int width) {
  std::vector<std::string> lines;
  while (!s.empty()) {
    size_t end = std::min(s.size(),s.find('\n'));
    auto line = s.substr(0,end);
    s.remove_prefix(std::min(s.size(),end+1));
    if (line.empty()) lines.emplace_back();
    while (!line.empty()) {
      size_t n = Prefix(t,line,width);
      if (n < line.size()) {
        auto space = line.rfind(' ',n);
        if (space != line.npos && space) n = space;
      }
      if (!n) { // Even a single character doesn't fit; still make progress.
        auto rest = line;
        Next(rest);
        n = line.size()-rest.size();
      }
      lines.emplace_back(line.substr(0,n));
      line.remove_prefix(n);
      while (line.starts_with(' ')) line.remove_prefix(1);
    }
  }
  return lines;
}
}
