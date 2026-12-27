// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#pragma once
#include "Geometry.h"
#include <SDL3/SDL_scancode.h>

namespace flip::Input {
// Queued Win32 input, not synchronous calls. Coordinates are game pixels.
void Update();
void Move(Point p);
void Mouse(Point p, bool down, bool right = false);
void Click(Point p, bool right = false, bool twice = false);
// Picks up at one place and drops at another, a step at a time, because
// the game only reads the mouse once a frame.
void Drag(Point from, Point to, SDL_Scancode modifier = SDL_SCANCODE_UNKNOWN);
bool Dragging();
void Key(SDL_Scancode key, bool down);
void Tap(SDL_Scancode key, SDL_Scancode modifier = SDL_SCANCODE_UNKNOWN);
}
