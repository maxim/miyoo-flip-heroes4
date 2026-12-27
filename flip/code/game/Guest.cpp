// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#include "game/Guest.h"
#include "Flip.h"
#include "runtime/runtime.h"
#include "runtime/hle/user32_window.h"
#include <cstring>
#include <deque>
#include <exception>
#include <stdexcept>

namespace recomp { bool HasGameFunction(uint32_t); }

namespace flip::game {
static bool Mapped(uint64_t p, size_t n, recomp::Prot access) {
  if (!recomp::OnMainThread() || !recomp::g_proc || !p) return false;
  const auto& mem = recomp::g_proc->mem;
  if (p >= mem.size() || n > mem.size() - p) return false;
  constexpr auto page = recomp::GuestMemory::kPageSize;
  for (auto i = p - p % page; i < p+n; i += page)
    if (!(int(mem.QueryProt(i)) & int(access))) return false;
  return true;
}

bool Copy(uint64_t p, void* dest, size_t n) {
  if (!Mapped(p, n, recomp::Prot::R)) return false;
  std::memcpy(dest, recomp::GPtr(p), n);
  return true;
}

static std::string FromWindows(const std::string& bytes) {
  static constexpr char32_t cp1252[] = U"€�‚ƒ„…†‡ˆ‰Š‹Œ�Ž��‘’“”•–—˜™š›œ�žŸ";
  std::string out;
  for (unsigned char byte : bytes) {
    if (byte == '\r') continue;
    char32_t c = byte >= 128 && byte < 160 ? cp1252[byte-128] : byte;
    if (c < 128) out += char(c);
    else {
      if (c >= 2048) {
        out += char(224 | (c >> 12));
        out += char(128 | ((c >> 6) & 63));
      } else out += char(192 | (c >> 6));
      out += char(128 | (c & 63));
    }
  }
  return out;
}

// A VC string owns its buffer. Give the game's assignment operator a
// temporary C string on the guest stack, never a pointer into host memory.
void AssignString(recomp::Ctx& c, Address object, const char* text) {
  constexpr Address assign = 0x401D30;
  auto saved = c;
  auto size = std::strlen(text);
  c.esp -= (size + 4) & ~3u;
  std::memcpy(recomp::GPtr(c.esp), text, size + 1);
  c.ecx = object;
  recomp::CallGuest(c, assign, {c.esp, size});
  c = saved;
}

std::string String(uint64_t object) {
  auto data = Read(object+4);
  auto size = Read(object+8);
  if (!size || size > 65536) return {};
  std::string bytes(size, 0);
  if (!Copy(data, bytes.data(), size)) return {};
  return FromWindows(bytes);
}

std::string Characters(uint64_t start) {
  constexpr size_t most = 65536;
  std::string bytes;
  while (char c = Read<char>(start+bytes.size())) {
    if (bytes.size() == most) return {};
    bytes += c;
  }
  return FromWindows(bytes);
}

std::string ClassOf(Address object) {
  // VC6 RTTI: vtable[-1] -> complete object locator -> type descriptor.
  uint64_t vt = Read(object);
  if (vt < 4) return {};
  uint64_t locator = Read(vt-4), descriptor = Read(locator+12);
  char name[192];
  if (!Copy(descriptor+8, name, sizeof name) || std::memcmp(name, ".?AV", 4)) return {};
  std::string result(name+4, strnlen(name+4, sizeof name-4));
  return result.substr(0, result.find('@'));
}

Guest::Guest(recomp::Ctx& c) : ctx(c), stack(c.esp) {}
Guest::~Guest() { ctx.esp = stack; }

Address Guest::Push(const void* source, size_t n) {
  if (n > 4096 || stack-ctx.esp > 4096-n) throw std::length_error("guest scratch");
  auto p = (ctx.esp - n) & ~size_t(3);
  if (!Mapped(p, n, recomp::Prot::W)) throw std::runtime_error("guest stack");
  ctx.esp = p;
  std::memcpy(recomp::GPtr(p), source, n);
  return p;
}

Address Guest::Call(Address fn, Args args) { return Method(0, fn, args); }
Address Guest::Method(Address self, Address fn, Args args) {
  if (!fn || !recomp::OnMainThread() || !recomp::HasGameFunction(fn)) return 0;
  // The lifter keeps flags, FPU and SIMD state here too. Restore it all,
  // not just EAX/ECX. CallGuest handles the return sentinel and cdecl.
  struct Restore {
    recomp::Ctx& c;
    recomp::Ctx saved;
    ~Restore() { c = saved; }
  } restore{ctx, ctx};
  ctx.ecx = self;
  return recomp::CallGuest(ctx, fn, args);
}

Address Guest::Virtual(Address self, unsigned slot, Args args) {
  uint64_t table = Read(self);
  if (!table || slot >= 256) return 0;
  return Method(self, Read(table + 4*slot), args);
}

static std::deque<std::function<void(Guest&)>> orders;
void Order(std::function<void(Guest&)> order) {
  if (recomp::OnMainThread() && order) orders.push_back(std::move(order));
}

void RunOrders(recomp::Ctx& c) {
  if (orders.empty() || !recomp::OnMainThread()) return;
  auto order = std::move(orders.front());
  orders.pop_front(); // a nested modal must be able to run its own orders
  Guest guest(c);
  try {
    order(guest);
  } catch (const std::exception& e) {
    LayerFailed(e.what());
  }
}
}
