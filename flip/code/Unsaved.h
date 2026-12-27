// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#pragma once
#include "game/Screen.h"

// Has the game moved on since it was last saved, loaded or started? When
// that can't be told cheaply, the answer is yes. Autosaves don't count:
// the next game overwrites them within two turns.
namespace flip::unsaved {
void Watch(const game::Scene&, bool switched); // every pass
void Saved();
void Restored(); // back from switching off: no save the player can load
}
