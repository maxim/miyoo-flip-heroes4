// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#pragma once
#include "game/Window.h"

namespace flip {
// "Mackinaw, week 2 day 3", and not the name of a save there already is.
std::string SaveName();

// Saves right away, through the game's own window. From the map or a
// battle, whenever the game would let its own save command through.
void SaveAs(const std::string& name);
bool SaveNow(game::Guest&, const std::string& name); // waits, false if it failed
bool QuickSaveRequested();

// For when the game is about to ask for a name itself.
void NameNextSave(const std::string& name);

// Draws the game's save and load windows as a list, newest first.
bool ShowSaves(game::Window front);
}
