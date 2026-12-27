// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#pragma once
#include "Paint.h"
#include "game/Guest.h"

namespace flip::game {
// Owned snapshots. Capture once after the guest painted (not inside Tick
// while a dialog is being built), then keep the icon in the panel model.
Paint::Icon Snapshot(Rect gamePixels);
Paint::Icon Bitmap(Address memoryBitmap);
Paint::Icon RGB565(Address bits, int w, int h, int pitchBytes);
}
