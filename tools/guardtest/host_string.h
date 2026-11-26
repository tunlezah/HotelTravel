// host_string.h - the small Arduino String stand-in the firmware's pure headers (NomadGuard.h,
// NomadUiManifest.h) are compiled against on a PC: only the calls those headers make.
// Shared by tools/guardtest and tools/uitest.
#pragma once
#include <cstring>
#include <string>

class String {
 public:
  String() {}
  String(const char *s) : s_(s ? s : "") {}
  String(const std::string &s) : s_(s) {}
  String(const char *s, size_t n) : s_(s, n) {}             // for embedded NULs
  int length() const { return (int)s_.size(); }
  char charAt(int i) const { return (i >= 0 && i < length()) ? s_[i] : 0; }
  void reserve(int n) { s_.reserve(n); }
  String &operator+=(char c) { s_ += c; return *this; }
  String &operator+=(const char *c) { s_ += c; return *this; }
  String &operator+=(const String &o) { s_ += o.s_; return *this; }
  bool startsWith(const char *p) const { return s_.compare(0, strlen(p), p) == 0; }
  int indexOf(char c, int from = 0) const {
    size_t r = s_.find(c, from); return r == std::string::npos ? -1 : (int)r;
  }
  int lastIndexOf(char c) const {
    size_t r = s_.rfind(c); return r == std::string::npos ? -1 : (int)r;
  }
  String substring(int b) const { return String(s_.substr(b)); }
  String substring(int b, int e) const { return String(s_.substr(b, e - b)); }
  bool operator==(const char *o) const { return s_ == o; }
  bool operator==(const String &o) const { return s_ == o.s_; }
  const char *c_str() const { return s_.c_str(); }
 private:
  std::string s_;
};
