// FS.h for tools/webtest: the file types the carried web server names. No file ever opens:
// the tests never serve from a file system.
#pragma once
#include <Arduino.h>
#include <ctime>
#include <memory>

namespace fs {
enum SeekMode { SeekSet = 0, SeekCur = 1, SeekEnd = 2 };
class File : public Stream {
 public:
  File() {}
  size_t write(uint8_t) override { return 0; }
  size_t write(const uint8_t *, size_t) override { return 0; }
  int available() override { return 0; }
  int read() override { return -1; }
  int peek() override { return -1; }
  size_t read(uint8_t *, size_t) { return 0; }
  bool seek(uint32_t, SeekMode = SeekSet) { return false; }
  size_t position() const { return 0; }
  size_t size() const { return 0; }
  void close() {}
  operator bool() const { return false; }
  time_t getLastWrite() { return 0; }
  const char *path() const { return ""; }
  const char *name() const { return ""; }
  bool isDirectory() { return false; }
  File openNextFile(const char * = "r") { return File(); }
};
class FS {
 public:
  File open(const char *, const char * = "r", bool = false) { return File(); }
  File open(const String &p, const char *m = "r", bool c = false) { return open(p.c_str(), m, c); }
  bool exists(const char *) { return false; }
  bool exists(const String &) { return false; }
};
}  // namespace fs
using fs::File;
using fs::FS;
