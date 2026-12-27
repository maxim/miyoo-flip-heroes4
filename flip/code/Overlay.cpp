// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#include "Paint.h"
#include "Panel.h"
#include "View.h"
#include "Hud.h"
#include <SDL3/SDL.h>
#include <exception>

namespace flip {
static SDL_Renderer* renderer;
static unsigned generation;
static Paint::Image* target;

struct Paint::Canvas::Buffer {
  Rect frame;
  Image bitmap;
  SDL_Texture* texture = nullptr;
  unsigned owner = 0;
  bool stale = true;
  ~Buffer() {
    if (texture && owner == generation) SDL_DestroyTexture(texture);
  }
};

Paint::Canvas::Canvas() = default;
Paint::Canvas::~Canvas() = default;
void Paint::Canvas::Drop() {
  if (buffer) buffer->stale = true;
  Changed();
}
void Paint::Canvas::MoveTo(Point pos) {
  if (!buffer) return;
  buffer->frame.x = pos.x;
  buffer->frame.y = pos.y;
  Changed();
}
void Paint::Canvas::Paint(Rect r, const std::function<void()>& draw) {
  if (r.w <= 0 || r.h <= 0 || r.w > Display.w || r.h > Display.h) return;
  if (!buffer || buffer->frame.w != r.w || buffer->frame.h != r.h) buffer = std::make_unique<Buffer>();
  buffer->frame = r;
  if (!buffer->stale) return;
  auto& image = buffer->bitmap;
  image.w = r.w;
  image.h = r.h;
  image.pixels.assign(r.w*r.h,0);
  struct Scope {
    Image* previous = target;
    ~Scope() { target = previous; }
  } scope;
  target = &image;
  draw();
  buffer->stale = false;
  if (buffer->owner == generation && buffer->texture)
    SDL_UpdateTexture(buffer->texture,nullptr,image.pixels.data(),r.w*4);
}

void Paint::Canvas::Show(uint8_t opacity) {
  if (!buffer || !renderer) return;
  auto& b = *buffer;
  auto r = b.frame;
  if (!b.texture || b.owner != generation) {
    b.owner = generation;
    b.texture = SDL_CreateTexture(renderer,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_STATIC,r.w,r.h);
    if (!b.texture) return;
    SDL_SetTextureBlendMode(b.texture,SDL_BLENDMODE_BLEND_PREMULTIPLIED);
    SDL_UpdateTexture(b.texture,nullptr,b.bitmap.pixels.data(),r.w*4);
  }
  // Premultiplied pixels need both channels dimmed together.
  SDL_SetTextureColorMod(b.texture,opacity,opacity,opacity);
  SDL_SetTextureAlphaMod(b.texture,opacity);
  SDL_FRect dest{float(r.x),float(r.y),float(r.w),float(r.h)};
  SDL_RenderTexture(renderer,b.texture,nullptr,&dest);
}

void Paint::Pixel(Point p, Color c, int coverage) {
  if (!target || p.x < 0 || p.y < 0 || p.x >= target->w || p.y >= target->h) return;
  auto& pixel = target->pixels[p.x + p.y*target->w];
  uint32_t alpha = c.a*coverage/255;
  if (alpha == 255) {
    pixel = 0xff000000u | c.r<<16 | c.g<<8 | c.b;
    return;
  }
  auto channel = [&](uint32_t value,int shift) {
    uint32_t dest = (pixel>>shift)&255;
    return ((value*alpha + dest*(255-alpha)+127)/255)<<shift;
  };
  pixel = channel(255,24)|channel(c.r,16)|channel(c.g,8)|channel(c.b,0);
}

void Paint::DimScreen() {
  SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_BLEND);
  SDL_SetRenderDrawColor(renderer,0,0,0,130);
  SDL_RenderFillRect(renderer,nullptr);
}

void Paint::Highlight(Rect r) {
  // Dark edges keep the gold visible on parchment as well as on lava.
  constexpr struct { int out; Color color; } rings[]{
    {5,{20,12,0}}, {4,{255,202,58}}, {3,{255,240,170}}, {2,{255,202,58}}, {1,{20,12,0}}};
  for (auto [out,c] : rings) {
    SDL_FRect edge{float(r.x-out),float(r.y-out),float(r.w+2*out),float(r.h+2*out)};
    // Keep it on the glass around something as large as the screen.
    float left = std::max(edge.x,float(5-out)), top = std::max(edge.y,float(5-out));
    float right = std::min(edge.x+edge.w,float(Display.w-5+out));
    float bottom = std::min(edge.y+edge.h,float(Display.h-5+out));
    edge = {left,top,right-left,bottom-top};
    SDL_SetRenderDrawColor(renderer,c.r,c.g,c.b,c.a);
    SDL_RenderRect(renderer,&edge);
  }
}

static void DrawPointer() {
  auto p = CurrentView().ToScreen(Pointer());
  // An open centre keeps the hit pixel visible against either snow or fog.
  for (int thickness : {4,2}) {
    if (thickness == 4) SDL_SetRenderDrawColor(renderer,20,12,0,255);
    else SDL_SetRenderDrawColor(renderer,255,220,112,255);
    float t = thickness, x = p.x, y = p.y;
    SDL_FRect arms[]{{x-t/2,y-12,t,9},{x-t/2,y+3,t,9},{x-12,y-t/2,9,t},{x+3,y-t/2,9,t}};
    SDL_RenderFillRects(renderer,arms,4);
  }
}

void Overlay(SDL_Renderer* r) {
  renderer = r;
  if (!r) {
    ++generation; // SDL destroys textures with their renderer
    return;
  }
  try {
    auto& layer = ActiveLayer();
    if (&layer != &PanelLayer() || Panels::Top()) layer.Draw();
    if (&layer != &PanelLayer() && ShowingPointer()) DrawPointer();
    Hud::Draw();
    Panels::DrawGuide();
  } catch (const std::exception& e) {
    LayerFailed(e.what());
  }
}
}
