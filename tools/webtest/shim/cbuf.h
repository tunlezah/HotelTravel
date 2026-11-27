// cbuf.h for tools/webtest: the byte queue AsyncResponseStream keeps its text in.
#pragma once
#include <cstddef>
#include <string>
class cbuf {
 public:
  explicit cbuf(size_t n) : cap_(n) {}
  size_t size() const { return cap_; }
  size_t available() const { return b_.size(); }
  size_t room() const { return cap_ - b_.size(); }
  size_t resizeAdd(size_t n) { cap_ += n; return cap_; }
  size_t write(const char *d, size_t n) { if (n > room()) n = room(); b_.append(d, n); return n; }
  int read() { if (b_.empty()) return -1; int c = (unsigned char)b_[0]; b_.erase(0, 1); return c; }
  size_t read(char *d, size_t n) { if (n > b_.size()) n = b_.size(); b_.copy(d, n); b_.erase(0, n); return n; }
 private:
  size_t cap_;
  std::string b_;
};
