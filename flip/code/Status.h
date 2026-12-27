// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#pragma once
#include <iosfwd>
#include <string>

namespace flip {
// Answers the console's questions (console.h) about the handheld layer: where,
// layer, strip, view or pad. False for any other command.
bool Status(const std::string& command, std::ostream& out);
}
