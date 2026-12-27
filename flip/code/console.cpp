// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

// Optional local diagnostics, off by default. With FLIP_QA=1 a program on
// the same device can ask what's on the screen, through files in /tmp/qa.
// Run from the guest's message pump, never from an SDL callback or a
// second thread. Commands inspect the guest; none call back into it.
#include "console.h"
#include "Status.h"
#include "runtime/runtime.h"

#include <fcntl.h>
#include <unistd.h>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <string>

namespace flip {
namespace {
using Address = recomp::gaddr;

// An invalid address must not trip the runtime's guest fault handler. Use
// wide addresses for all pointer arithmetic so e.g. ffffffff+4 can't wrap.
bool Readable(Address addr, size_t length) {
  const auto& mem = recomp::g_proc->mem;
  if (addr >= mem.size() || length > mem.size() - addr) return false;
  constexpr auto page = recomp::GuestMemory::kPageSize;
  for (auto p = addr - addr % page; p < addr + length; p += page)
    if (!(int(mem.QueryProt(p)) & int(recomp::Prot::R))) return false;
  return true;
}

template<class T = uint32_t>
T Read(Address addr) {
  return Readable(addr, sizeof(T)) ? recomp::g_proc->mem.read<T>(addr) : T{};
}

// MSVC RTTI: vtable[-1] -> complete object locator -> type descriptor.
std::string ClassOf(Address window) {
  Address table = Read(window);
  Address locator = Read(table - 4);
  Address type = Read(locator + 12);
  std::string name;
  for (unsigned i = 0; i < 128; ++i) {
    char c = Read<char>(type + 8 + i);
    if (c < ' ' || c > '~') break;
    name += c;
  }
  if (name.starts_with(".?AV") && name.ends_with("@@")) {
    name = name.substr(4, name.size() - 6);
    // Anonymous scopes include a build-machine path and a numeric suffix.
    return name.substr(0, name.find("@?%"));
  }
  return name.empty() ? "?" : name;
}

constexpr unsigned textString = 0xE0, helpString = 0x44; // both std::string

// A string: char pointer, length, capacity at +4. Keep each node on one
// line, even for multi-paragraph messages in the game's code page.
std::string Text(Address window, unsigned string = textString) {
  Address data = Read(window + string + 4);
  unsigned length = Read(window + string + 8);
  if (!length || length > 8192 || !Readable(data, length)) return {};
  std::string result;
  for (unsigned i = 0; i < length; ++i) {
    auto c = recomp::Rd8(data + i);
    result += c >= 32 && c < 127 ? char(c) : ' ';
  }
  return result;
}

// See resolution.cpp. Child lists have a sentinel and {next, prev, window}
// nodes. Bound even malformed cycles across the whole walk.
constexpr Address topWindow = 0xABACF4;
constexpr unsigned children = 0x34, rect = 0x90, visible = 0xA0;
struct Rect { int32_t left, top, right, bottom; };

// What a button is: its tooltip, whether it can be pressed, and its hot
// keys (1b is Escape, d is Enter).
void Describe(std::ostream& out, Address window, const std::string& name) {
  auto help = Text(window, helpString);
  if (!help.empty()) out << " help=" << std::quoted(help);
  if (!name.ends_with("_button")) return;
  if (Read<uint8_t>(window + 0xE4)) out << " disabled";
  if (Read<uint8_t>(window + 0x138)) out << " down";
  Address keys = Read(window + 0x12C), end = Read(window + 0x130);
  for (; keys && keys < end && end - keys < 64; keys += 8)
    out << " key=" << std::hex << Read(keys) << std::dec;
}

void Visit(std::ostream& out, Address window, int depth, int& remaining) {
  if (!window || depth > 32 || (depth && !Read<uint8_t>(window + visible))) return;
  auto r = Read<Rect>(window + rect);
  auto name = ClassOf(window);
  out << depth << " 0x" << std::hex << window << std::dec << " " << name
      << " " << r.left << " " << r.top << " " << r.right << " " << r.bottom;
  if (name.starts_with("t_text_") || name == "t_scrolling_text_window")
    out << " " << std::quoted(Text(window));
  Describe(out, window, name);
  out << '\n';
  Address head = Read(window + children);
  for (Address node = Read(head); node && node != head && remaining > 0; node = Read(node)) {
    --remaining;
    Visit(out, Read(node + 8), depth + 1, remaining);
  }
}

void Tree(std::istream&, std::ostream& out) {
  int remaining = 4096;
  Visit(out, Read(topWindow), 0, remaining);
}

void Peek(std::istream& args, std::ostream& out) {
  Address addr;
  unsigned n = 16;
  std::string extra;
  if (!(args >> std::hex >> addr) ||
      (!(args >> std::ws).eof() && !(args >> std::dec >> n)) ||
      args >> extra || !n || n > 4096) {
    out << "error: peek HEX_ADDRESS [1..4096 bytes]\n";
    return;
  }
  if (!Readable(addr, n)) {
    out << "error: unreadable guest range\n";
    return;
  }
  out << std::hex << std::setfill('0');
  for (unsigned i = 0; i < n; ++i) {
    if (i % 16 == 0) out << std::setw(8) << addr + i << ":";
    out << " " << std::setw(2) << unsigned(recomp::Rd8(addr + i));
    if (i % 16 == 15 || i + 1 == n) out << '\n';
  }
}

void Answer(const std::string& line, std::ostream& out) {
  std::istringstream args(line);
  std::string command;
  args >> command;
  if (command == "tree") return Tree(args, out);
  if (command == "peek") return Peek(args, out);
  if (Status(command, out)) return;
  out << "error: unknown command\n";
}

int OpenConsole() {
  const char* enabled = std::getenv("FLIP_QA");
  if (!enabled || std::string(enabled) != "1") return -1;
  int fd = open("/tmp/qa/in", O_RDWR | O_NONBLOCK | O_CLOEXEC | O_NOFOLLOW);
  if (fd >= 0) std::ofstream("/tmp/qa/console") << "ready\n";
  return fd;
}
}  // namespace

void PollConsole() {
  static int fd = OpenConsole();
  if (fd < 0) return;
  static std::string line;
  char buffer[512];
  ssize_t n = read(fd, buffer, sizeof buffer);
  for (ssize_t i = 0; i < n; ++i) {
    if (buffer[i] != '\n') {
      if (line.size() < sizeof buffer) line += buffer[i];
      continue;
    }
    // Publish a complete reply, never a partial tree. One request at a time.
    std::ofstream out("/tmp/qa/out.part");
    if (line.size() == sizeof buffer) out << "error: command too long\n";
    else Answer(line, out);
    out.close();
    std::rename("/tmp/qa/out.part", "/tmp/qa/out");
    line.clear();
  }
}
}  // namespace flip
