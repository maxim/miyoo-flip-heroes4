// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#pragma once
#include <cstdint>
#include <string>

namespace flip::files {
size_t Complete(const std::string& path, std::string* end = nullptr);
bool Flush(const std::string& path);
const char* Stage(uint32_t filename);
bool Finish(bool written, bool quick);
}
