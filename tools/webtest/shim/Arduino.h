// Arduino.h for tools/webtest: just enough of the Arduino core for the carried ESPAsyncWebServer
// (firmware/JcorpNomadProject/src/AsyncWebServer) to compile on a PC with -DHOST. String is a
// std::string with Arduino's semantics for the calls the library makes (substring clamps and
// swaps, indexOf returns -1, toInt stops at the first non-digit). Its bytes come through
// operator new, which webtest.cpp counts.
#pragma once
#include <cctype>
#include <cstdarg>
#include <cstddef>
#include <cinttypes>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <type_traits>
#include <utility>

#define PROGMEM
#define PGM_P const char *
#define PSTR(s) (s)
#define FPSTR(p) (reinterpret_cast<const __FlashStringHelper *>(p))
#define F(s) (reinterpret_cast<const __FlashStringHelper *>(s))
#define strlen_P strlen
#define snprintf_P snprintf
#define sprintf_P sprintf
#define strcpy_P strcpy
#define strncpy_P strncpy
#define memcpy_P memcpy
#define pgm_read_byte(p) (*(const uint8_t *)(p))
class __FlashStringHelper;

uint32_t millis();
uint32_t micros();
void delay(uint32_t ms);
void yield();

class String {
 public:
  String() {}
  String(const char *s) { assign(s ? s : ""); }
  String(const char *s, unsigned int n) { assign(std::string(s, n)); }
  String(const String &o) { assign(o.s_); }
  String(String &&o) noexcept : s_(std::move(o.s_)) { o.s_.clear(); }
  String(const __FlashStringHelper *s) : String(reinterpret_cast<const char *>(s)) {}
  explicit String(char c) { assign(std::string(1, c)); }
  explicit String(unsigned char v, unsigned char base = 10) { num(v, base); }
  explicit String(int v, unsigned char base = 10) { num(v, base); }
  explicit String(unsigned int v, unsigned char base = 10) { num(v, base); }
  explicit String(long v, unsigned char base = 10) { num(v, base); }
  explicit String(unsigned long v, unsigned char base = 10) { num(v, base); }
  explicit String(long long v, unsigned char base = 10) { num(v, base); }
  explicit String(unsigned long long v, unsigned char base = 10) { num(v, base); }
  explicit String(double v, unsigned int decimals = 2) {
    char b[64];
    snprintf(b, sizeof(b), "%.*f", (int)decimals, v);
    assign(b);
  }

  String &operator=(const String &o) { if (this != &o) assign(o.s_); return *this; }
  String &operator=(String &&o) noexcept {
    if (this != &o) { s_ = std::move(o.s_); o.s_.clear(); }
    return *this;
  }
  String &operator=(const char *s) { assign(s ? s : ""); return *this; }
  String &operator=(const __FlashStringHelper *s) { assign(reinterpret_cast<const char *>(s)); return *this; }

  unsigned int length() const { return (unsigned int)s_.size(); }
  bool isEmpty() const { return s_.empty(); }
  const char *c_str() const { return s_.c_str(); }
  char *begin() { return &s_[0]; }
  char *end() { return &s_[0] + s_.size(); }
  const char *begin() const { return s_.c_str(); }
  const char *end() const { return s_.c_str() + s_.size(); }
  bool reserve(unsigned int n) { s_.reserve(n); return true; }
  void clear() { s_.clear(); }

  bool concat(const String &o) { s_ += o.s_; return true; }
  bool concat(const char *c) { if (!c) return false; s_ += c; return true; }
  bool concat(const char *c, unsigned int n) { if (!c) return false; s_.append(c, n); return true; }
  bool concat(char c) { s_ += c; return true; }
  bool concat(unsigned char v) { return concat(String(v)); }
  bool concat(int v) { return concat(String(v)); }
  bool concat(unsigned int v) { return concat(String(v)); }
  bool concat(long v) { return concat(String(v)); }
  bool concat(unsigned long v) { return concat(String(v)); }
  bool concat(long long v) { return concat(String(v)); }
  bool concat(unsigned long long v) { return concat(String(v)); }
  bool concat(double v) { return concat(String(v)); }
  bool concat(const __FlashStringHelper *s) { return concat(reinterpret_cast<const char *>(s)); }
  bool concat(const uint8_t *b, unsigned int n) { return concat((const char *)b, n); }
  template <typename T> String &operator+=(const T &v) { concat(v); return *this; }
  String &operator+=(const char *c) { concat(c); return *this; }

  bool equals(const String &o) const { return s_ == o.s_; }
  bool equals(const char *o) const { return o && s_ == o; }
  bool equalsIgnoreCase(const String &o) const {
    if (s_.size() != o.s_.size()) return false;
    for (size_t i = 0; i < s_.size(); i++) if (tolower((unsigned char)s_[i]) != tolower((unsigned char)o.s_[i])) return false;
    return true;
  }
  bool equalsIgnoreCase(const char *o) const { return equalsIgnoreCase(String(o)); }
  bool operator==(const String &o) const { return s_ == o.s_; }
  bool operator==(const char *o) const { return o && s_ == o; }
  bool operator!=(const String &o) const { return !(*this == o); }
  bool operator!=(const char *o) const { return !(*this == o); }
  bool operator<(const String &o) const { return s_ < o.s_; }
  bool operator>(const String &o) const { return s_ > o.s_; }
  int compareTo(const String &o) const { return s_.compare(o.s_); }
  explicit operator bool() const { return true; }

  bool startsWith(const String &p) const { return s_.compare(0, p.s_.size(), p.s_) == 0 && s_.size() >= p.s_.size(); }
  bool startsWith(const char *p) const { return startsWith(String(p)); }
  bool startsWith(const String &p, unsigned int off) const { return off <= s_.size() && s_.compare(off, p.s_.size(), p.s_) == 0 && s_.size() - off >= p.s_.size(); }
  bool endsWith(const String &p) const { return s_.size() >= p.s_.size() && s_.compare(s_.size() - p.s_.size(), p.s_.size(), p.s_) == 0; }
  bool endsWith(const char *p) const { return endsWith(String(p)); }

  char charAt(unsigned int i) const { return i < s_.size() ? s_[i] : 0; }
  void setCharAt(unsigned int i, char c) { if (i < s_.size()) s_[i] = c; }
  char operator[](unsigned int i) const { return charAt(i); }
  char &operator[](unsigned int i) { static char dummy; if (i >= s_.size()) { dummy = 0; return dummy; } return s_[i]; }
  void getBytes(unsigned char *buf, unsigned int n, unsigned int idx = 0) const {
    if (!n || !buf) return;
    std::string t = idx < s_.size() ? s_.substr(idx, n - 1) : std::string();
    memcpy(buf, t.c_str(), t.size() + 1);
  }
  void toCharArray(char *buf, unsigned int n, unsigned int idx = 0) const { getBytes((unsigned char *)buf, n, idx); }

  int indexOf(char c, unsigned int from = 0) const { return pos(s_.find(c, from)); }
  int indexOf(const String &o, unsigned int from = 0) const { return from > s_.size() ? -1 : pos(s_.find(o.s_, from)); }
  int indexOf(const char *o, unsigned int from = 0) const { return indexOf(String(o), from); }
  int lastIndexOf(char c) const { return pos(s_.rfind(c)); }
  int lastIndexOf(char c, unsigned int from) const { return pos(s_.rfind(c, from)); }
  int lastIndexOf(const String &o) const { return pos(s_.rfind(o.s_)); }
  int lastIndexOf(const String &o, unsigned int from) const { return pos(s_.rfind(o.s_, from)); }

  // Arduino: from > to swaps them, to past the end is the end, from past the end is ""
  String substring(unsigned int from) const { return substring(from, length()); }
  String substring(unsigned int from, unsigned int to) const {
    if (from > to) { unsigned int t = from; from = to; to = t; }
    if (from >= s_.size()) return String();
    if (to > s_.size()) to = (unsigned int)s_.size();
    return String(s_.substr(from, to - from).c_str(), to - from);
  }
  void replace(char a, char b) { for (auto &c : s_) if (c == a) c = b; }
  void replace(const String &a, const String &b) {
    if (a.s_.empty()) return;
    std::string out;
    size_t i = 0, j;
    while ((j = s_.find(a.s_, i)) != std::string::npos) { out.append(s_, i, j - i); out += b.s_; i = j + a.s_.size(); }
    out.append(s_, i, std::string::npos);
    s_ = out;
   
  }
  void replace(const char *a, const char *b) { replace(String(a), String(b)); }
  void remove(unsigned int idx) { if (idx < s_.size()) s_.erase(idx); }
  void remove(unsigned int idx, unsigned int n) { if (idx < s_.size()) s_.erase(idx, n); }
  void toLowerCase() { for (auto &c : s_) c = (char)tolower((unsigned char)c); }
  void toUpperCase() { for (auto &c : s_) c = (char)toupper((unsigned char)c); }
  void trim() {
    size_t b = 0, e = s_.size();
    while (b < e && isspace((unsigned char)s_[b])) b++;
    while (e > b && isspace((unsigned char)s_[e - 1])) e--;
    s_ = s_.substr(b, e - b);
   
  }
  long toInt() const { return strtol(s_.c_str(), nullptr, 10); }
  float toFloat() const { return strtof(s_.c_str(), nullptr); }
  double toDouble() const { return strtod(s_.c_str(), nullptr); }

 private:
  static int pos(size_t p) { return p == std::string::npos ? -1 : (int)p; }
  void assign(const std::string &s) { s_ = s; }
  template <typename T> void num(T v, unsigned char base) {
    char b[72];
    if (base == 16) snprintf(b, sizeof(b), "%llx", (unsigned long long)v);
    else if (base == 10) {
      if ((T)-1 < (T)0) snprintf(b, sizeof(b), "%lld", (long long)v);
      else snprintf(b, sizeof(b), "%llu", (unsigned long long)v);
    } else {
      unsigned long long u = (unsigned long long)v;
      std::string r;
      do { r.insert(r.begin(), "0123456789abcdefghijklmnopqrstuvwxyz"[u % base]); u /= base; } while (u);
      snprintf(b, sizeof(b), "%s", r.c_str());
    }
    assign(b);
  }
  std::string s_;
};

inline String operator+(const String &a, const String &b) { String r(a); r.concat(b); return r; }
inline String operator+(const String &a, const char *b) { String r(a); r.concat(b); return r; }
inline String operator+(const char *a, const String &b) { String r(a); r.concat(b); return r; }
inline String operator+(const String &a, char b) { String r(a); r.concat(b); return r; }
inline String operator+(const String &a, int b) { String r(a); r.concat(b); return r; }
inline String operator+(const String &a, unsigned int b) { String r(a); r.concat(b); return r; }
inline String operator+(const String &a, long b) { String r(a); r.concat(b); return r; }
inline String operator+(const String &a, unsigned long b) { String r(a); r.concat(b); return r; }
inline bool operator==(const char *a, const String &b) { return b == a; }

class Print {
 public:
  virtual ~Print() {}
  virtual size_t write(uint8_t c) = 0;
  virtual size_t write(const uint8_t *b, size_t n) { size_t k = 0; while (n--) k += write(*b++); return k; }
  size_t write(const char *s) { return s ? write((const uint8_t *)s, strlen(s)) : 0; }
  size_t write(const char *s, size_t n) { return write((const uint8_t *)s, n); }
  size_t print(const String &s) { return write((const uint8_t *)s.c_str(), s.length()); }
  size_t print(const char *s) { return write(s); }
  size_t print(char c) { return write((uint8_t)c); }
  size_t print(const __FlashStringHelper *s) { return write(reinterpret_cast<const char *>(s)); }
  template <typename T, typename = typename std::enable_if<std::is_integral<T>::value && !std::is_same<T, char>::value>::type>
  size_t print(T v) { return print(String((long long)v)); }
  template <typename T> size_t println(const T &v) { return print(v) + print("\r\n"); }
  size_t println() { return print("\r\n"); }
  size_t printf(const char *fmt, ...) __attribute__((format(printf, 2, 3))) {
    char b[512];
    va_list a;
    va_start(a, fmt);
    int n = vsnprintf(b, sizeof(b), fmt, a);
    va_end(a);
    return n > 0 ? write((const uint8_t *)b, (size_t)n < sizeof(b) ? (size_t)n : sizeof(b) - 1) : 0;
  }
  virtual int availableForWrite() { return 0; }
  virtual void flush() {}
};

class Stream : public Print {
 public:
  virtual int available() = 0;
  virtual int read() = 0;
  virtual int peek() = 0;
  virtual size_t readBytes(char *b, size_t n) { size_t k = 0; while (k < n) { int c = read(); if (c < 0) break; b[k++] = (char)c; } return k; }
  size_t readBytes(uint8_t *b, size_t n) { return readBytes((char *)b, n); }
};

class IPAddress {
 public:
  IPAddress() {}
  IPAddress(uint8_t a, uint8_t b, uint8_t c, uint8_t d) : v_((uint32_t)a | (uint32_t)b << 8 | (uint32_t)c << 16 | (uint32_t)d << 24) {}
  IPAddress(uint32_t v) : v_(v) {}
  operator uint32_t() const { return v_; }
  String toString() const {
    char b[16];
    snprintf(b, sizeof(b), "%u.%u.%u.%u", v_ & 255, v_ >> 8 & 255, v_ >> 16 & 255, v_ >> 24 & 255);
    return String(b);
  }
 private:
  uint32_t v_ = 0;
};

#ifndef log_e
#define log_e(...)
#define log_w(...)
#define log_i(...)
#define log_d(...)
#define log_v(...)
#endif
