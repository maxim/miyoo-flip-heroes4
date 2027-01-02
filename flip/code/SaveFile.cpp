// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#include "SaveFile.h"
#include "Hud.h"
#include "Saves.h"
#include "saved_notes.h"
#include "runtime/runtime.h"
#include "runtime/hle/kernel32_state.h"
#include <algorithm>
#include <cstring>
#include <fcntl.h>
#include <unistd.h>
#include <zlib.h>

namespace flip::files {
// H4S is gzip. Inflate to the end, checking both the trailer's CRC and
// uncompressed length. gzread alone also accepts uncompressed data.
// In end, if it's given, come the last 8 bytes.
size_t Complete(const std::string& path, std::string* end) {
  auto file = gzopen(path.c_str(), "rb");
  if (!file) return 0;
  char buffer[32768];
  constexpr char signature[] = "H4_SAVE_GAME"; // includes the trailing NUL
  int n = gzread(file, buffer, sizeof buffer);
  bool valid = n > int(sizeof signature) && !gzdirect(file) &&
               !std::memcmp(buffer, signature, sizeof signature);
  size_t size = 0;
  while (valid && n > 0) {
    size += n;
    if (end) {
      end->append(buffer,n);
      if (end->size() > 8) end->erase(0,end->size()-8);
    }
    n = gzread(file, buffer, sizeof buffer);
  }
  return gzclose(file) == Z_OK && valid && n == 0 ? size : 0;
}

bool Flush(const std::string& path) {
  int fd = open(path.c_str(), O_RDONLY);
  if (fd < 0) return false;
  bool ok = fsync(fd) == 0;
  return close(fd) == 0 && ok;
}

// How much of a save is notes behind its end, by its last 8 bytes: see saved_notes.cpp.
static size_t Notes(const std::string& end) {
  uint32_t notes[2];
  if (end.size() != sizeof notes) return 0;
  std::memcpy(notes,end.data(),sizeof notes);
  return notes[1] == h4::kSavedNotesEnd ? notes[0] : 0;
}

// Only compare successive quick saves from the map. The writer saves
// the next object ID (world+25C) at 4D3131. Opening the save window
// itself advances it. In a non-combat save 134 bytes follow that word, and then the notes.
static bool SameMap(const std::string& a, const std::string& b, size_t size, size_t notes) {
  const size_t rest = 138+notes;
  if (a.empty() || size < rest) return false;
  auto first = gzopen(a.c_str(),"rb");
  if (!first) return false;
  auto second = gzopen(b.c_str(),"rb");
  auto equal = [&](size_t bytes) {
    char x[16384], y[16384];
    while (bytes) {
      int n = std::min(bytes,sizeof x);
      if (gzread(first,x,n) != n || gzread(second,y,n) != n || std::memcmp(x,y,n)) return false;
      bytes -= n;
    }
    return true;
  };
  char id[4];
  bool same = second && equal(size-rest) &&
              gzread(first,id,4) == 4 && gzread(second,id,4) == 4 &&
              equal(rest-4) && !gzread(first,id,1) && gzeof(first);
  if (second) gzclose(second);
  return gzclose(first) == Z_OK && same;
}

static std::string path, name, pending;

const char* Stage(uint32_t filename) {
  using namespace recomp;
  Hud::Toast("");
  constexpr auto temp = "games\\flip-saving.tmp";
  path = HostPath(GStr(Rd32(filename+4)),PathAccess::kWrite);
  name = game::String(filename);
  name.erase(0,name.find_last_of("/\\")+1);
  if (name.ends_with(".h4s")) name.resize(name.size()-4);
  pending = HostPath(temp,PathAccess::kWrite);
  unlink(pending.c_str());
  return temp;
}

static bool Publish(bool quick) {
  static std::string last, label;
  std::string end;
  auto size = Complete(pending,&end);
  if (!size) return false;
  if (quick && SameMap(last,pending,size,Notes(end))) {
    name = label;
    return true;
  }
  if (!Flush(pending) || rename(pending.c_str(),path.c_str()) ||
      !Flush(path.substr(0,path.rfind('/')))) return false;
  last = quick ? path : "";
  label = name;
  return true;
}

bool Finish(bool written, bool quick) {
  if (pending.empty()) return written; // picker cancelled
  bool ok = written && Publish(quick);
  unlink(pending.c_str());
  pending.clear();
  Hud::Toast(ok ? "Saved: "+name : "Save failed: "+name,ok ? 2200 : 5000);
  return ok;
}
}
