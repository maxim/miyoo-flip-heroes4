// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#include "Paint.h"
#include <cmath>

namespace flip::Paint {
void Fill(Rect r, Color c) {
  for (int y = r.y; y < r.Bottom(); ++y)
    for (int x = r.x; x < r.Right(); ++x) Pixel({x,y},c);
}

static float Coverage(int x,int y,Rect r,int radius) {
  if (!r.Contains({x,y})) return 0;
  float dx = std::max({r.x+radius-x, x+1-r.Right()+radius,0})-0.5f;
  float dy = std::max({r.y+radius-y, y+1-r.Bottom()+radius,0})-0.5f;
  if (dx < 0 || dy < 0) return 1;
  return std::clamp(radius+0.5f-std::sqrt(dx*dx+dy*dy),0.f,1.f);
}

void Plate(Rect r, int radius, Color fill, Color border) {
  for (int y = r.y; y < r.Bottom(); ++y) {
    for (int x = r.x; x < r.Right(); ++x) {
      float a = Coverage(x,y,r,radius);
      if (!border.a) Pixel({x,y},fill,int(255*a));
      else {
        float b = Coverage(x,y,r.Inset(2),std::max(radius-2,0));
        Pixel({x,y},border,int(255*(a-b)));
        Pixel({x,y},fill,int(255*b));
      }
    }
  }
}

static void Outline(Rect r, Color top, Color bottom) {
  Fill({r.x,r.y,r.w,1},top);
  Fill({r.x,r.y,1,r.h},top);
  Fill({r.x,r.Bottom()-1,r.w,1},bottom);
  Fill({r.Right()-1,r.y,1,r.h},bottom);
}

Rect Slab(Rect r) {
  // Keep the warm stone look without depending on another game's art.
  uint32_t grain = 1;
  Rect well = r.Inset(8);
  for (int y = r.y; y < r.Bottom(); ++y) {
    for (int x = r.x; x < r.Right(); ++x) {
      grain = grain*1664525u + 1013904223u;
      int n = grain>>26;
      if (well.Contains({x,y})) n = 12+n/8;
      else n += 60;
      Pixel({x,y},{uint8_t(n+3),uint8_t(n),uint8_t(n*3/4)});
    }
  }
  Outline(r,{227,213,170},{25,19,11});
  Outline(r.Inset(7),Colors::Ink,Colors::Ink);
  Outline(well,Colors::Gold,Colors::Gold);
  return well.Inset(1);
}

void Rule(Point p,int w) { Fill({p.x,p.y,w,1},{190,146,66,140}); }
void Scroll(Rect r,int first,int shown,int total) {
  if (shown >= total) return;
  Fill(r,{0,0,0,110});
  int h = std::max(r.h*shown/total,16);
  Fill({r.x,r.y+(r.h-h)*first/(total-shown),r.w,h},Colors::Gold);
}
int KeyWidth(Button b) {
  return IsDirection(b) ? 24 : std::max(24,Width(Type::Label,Label(b))+14);
}
int Key(Point p,std::string_view s) {
  int w = std::max(24,Width(Type::Label,s)+14);
  Plate({p.x,p.y,w,24},s.size()==1 ? 12 : 7,Colors::Text);
  Text(Type::Label,p+Point{(w-Width(Type::Label,s)+1)/2,1},s,Colors::Ink);
  return w;
}
int Key(Point p,Button b) {
  if (!IsDirection(b)) return Key(p,Label(b));
  Rect h{p.x,p.y+8,24,8}, v{p.x+8,p.y,8,24};
  bool vertical = b == Button::Up || b == Button::Down;
  Plate(vertical ? h : v,2,{122,112,94});
  Plate(vertical ? v : h,2,Colors::Text);
  return 24;
}
void Hints(Point p,const HintsList& hints,int right) {
  for (auto& [b,label] : hints) {
    if (p.x+KeyWidth(b)+12 >= right) break;
    p.x += Key(p,b)+6;
    p.x += Text(Type::Label,p+Point{0,1},Fit(Type::Label,label,right-p.x))+18;
  }
}
void Picture(Rect r, const Icon& icon) {
  if (!icon || r.w <= 0 || r.h <= 0) return;
  int w = icon->w, h = icon->h;
  if (w <= 0 || h <= 0 || size_t(w)*h > icon->pixels.size()) return;
  float scale = std::min(float(r.w)/w,float(r.h)/h);
  int width = int(w*scale+0.5f), height = int(h*scale+0.5f);
  auto start = r.Center()-Point{width/2,height/2};

  // Blend pre-multiplied samples so transparent edges don't get a halo.
  for (int y = 0; y < height; ++y) {
    float sy = std::clamp((y+0.5f)*h/height-0.5f,0.f,float(h-1));
    for (int x = 0; x < width; ++x) {
      float sx = std::clamp((x+0.5f)*w/width-0.5f,0.f,float(w-1));
      float red = 0, green = 0, blue = 0, alpha = 0;
      for (int i = 0; i < 4; ++i) {
        int u = int(sx)+i%2, v = int(sy)+i/2;
        if (u >= w || v >= h) continue;
        auto c = icon->pixels[v*w+u];
        float weight = (1-std::abs(sx-u))*(1-std::abs(sy-v))*(c>>24);
        red += ((c>>16)&255)*weight;
        green += ((c>>8)&255)*weight;
        blue += (c&255)*weight;
        alpha += weight;
      }
      if (alpha < 0.5f) continue;
      auto component = [alpha](float n) { return uint8_t(n/alpha+0.5f); };
      Pixel(start+Point{x,y},{component(red),component(green),component(blue),uint8_t(alpha+0.5f)});
    }
  }
}
}
