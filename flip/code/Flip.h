// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#pragma once

namespace recomp { struct Ctx; }

namespace flip {
namespace game { void RunOrders(recomp::Ctx&); }
void Pump(recomp::Ctx& c);
void BeforePresent(recomp::Ctx& c);
void BeforePaint();
void LayerFailed(const char* reason);
void Changed(); // re-present the existing frame, even when the guest is still
}
