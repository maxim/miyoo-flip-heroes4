// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#pragma once
#include "game/Addresses.h"
#include <functional>
#include <initializer_list>
#include <string>
#include <type_traits>

namespace recomp { struct Ctx; }
namespace flip::game {
// Guest addresses, not host pointers. If Copy fails, Read<T> returns T{}.
bool Copy(uint64_t address, void* dest, size_t size);
template<class T = Address> T Read(uint64_t address) {
  static_assert(std::is_trivially_copyable_v<T>);
  T value{};
  Copy(address, &value, sizeof value);
  return value;
}
void AssignString(recomp::Ctx&, Address object, const char* text); // VC6 string in a lifted hook
std::string String(uint64_t object); // VC6 std::string -> UTF-8 (English game)
std::string Characters(uint64_t start); // the same for a plain text that ends with a zero
std::string ClassOf(Address object);

class Guest {
 public:
  Guest(const Guest&) = delete;
  Guest& operator=(const Guest&) = delete;
  ~Guest();
  using Args = std::initializer_list<uint64_t>;
  Address Call(Address fn, Args args = {});
  Address Method(Address self, Address fn, Args args = {});
  Address Virtual(Address self, unsigned slot, Args args = {});

  // Temporary input/output arguments on the guest stack, valid for this callback.
  template<class T> Address Temp(const T& value = {}) {
    static_assert(std::is_trivially_copyable_v<T>);
    return Push(&value, sizeof value);
  }
 private:
  friend void RunOrders(recomp::Ctx&);
  friend void Layout(recomp::Ctx&);
  explicit Guest(recomp::Ctx&);
  Address Push(const void*, size_t);
  recomp::Ctx& ctx;
  Address stack;
};

// Order callbacks may enter a nested modal loop. Reacquire objects inside,
// and again after any call that might close a window. Capture by value!
void Order(std::function<void(Guest&)>);
void RunOrders(recomp::Ctx&); // only at the start of main_loop_pass
}
