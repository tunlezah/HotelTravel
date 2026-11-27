// NomadCastCore.h - Play on TV: the Google Cast sender, as pure rules (docs/play-on-tv.md).
//
// Travel tells a Chromecast on the same network to play a film from Travel itself: it opens
// the Cast channel (TLS to port 8009), starts Google's Default Media Receiver and hands it
// http://<Travel's address>/media?file=..., which the Chromecast then fetches on its own. The
// phone only talks to Travel, so any browser can do it, an iPhone's included.
//
// No Arduino and no sockets here, so tools/casttest runs this file unchanged on a PC:
//   - the Cast channel's framing: a 4-byte big-endian length, then a protobuf CastMessage
//     (cast_channel.proto: protocol_version 1, source_id 2, destination_id 3, namespace 4,
//     payload_type 5, payload_utf8 6, payload_binary 7)
//   - a small JSON writer and reader for the messages' payloads
//   - the messages Travel sends, and what it reads out of the receiver's and the player's status
//   - .srt to WebVTT, the same rules as the pages' NomadSubs.srtToVtt (nomad-utils.js)
//   - Session: the request and reply rules over any byte transport (NomadCast.h gives it TLS)
//   - deviceCheck: which addresses Travel may open the Cast channel to at all
//
// Whatever answers on the network for _googlecast._tcp is a "Chromecast" to Travel, so what
// a receiver sends is read as hostile: a message is at most MAX_FRAME (longer ones are
// dropped unread), the JSON reader has a value budget and a depth limit, its memory and the
// channel's buffer come from memAlloc (PSRAM on the device, never the internal RAM the films
// need), and the strings Travel keeps from it are cut short.
//
// What Travel relies on (from Google's receiver code and the pychromecast and catt senders):
// a sender that only drops its connection leaves the film playing; only a CLOSE from the last
// sender stops the Default Media Receiver. So Travel never sends CLOSE, and holds a connection
// only while someone is using the remote. A new connection joins the running film the way catt
// does: the receiver's status names the app's transportId, CONNECT to it, ask the player's
// status for its mediaSessionId.
#pragma once
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <new>
#include <string>
#include <utility>
#include <vector>

namespace nomadcast {

static const char *const NS_CONNECTION = "urn:x-cast:com.google.cast.tp.connection";
static const char *const NS_HEARTBEAT = "urn:x-cast:com.google.cast.tp.heartbeat";
static const char *const NS_RECEIVER = "urn:x-cast:com.google.cast.receiver";
static const char *const NS_MEDIA = "urn:x-cast:com.google.cast.media";
static const char *const RECEIVER_ID = "receiver-0";
static const char *const SENDER_ID = "sender-travel";
static const char *const DEFAULT_MEDIA_RECEIVER = "CC1AD845";
static const uint16_t CAST_PORT = 8009;
// The Cast channel's own limit for one message: a length past it is not a message at all (a
// broken or hostile channel), and Travel hangs up.
static const uint32_t MAX_WIRE = 64 * 1024;
// The longest message Travel reads. The receiver's statuses are far below it: a MEDIA_STATUS
// for the longest path and title Travel sends, with the media repeated in items[] and
// extendedStatus as the CAF receiver may, is about 11 KB and 260 JSON values; a
// RECEIVER_STATUS is about 1 KB and 70 values (casttest builds both). A longer message, up to
// MAX_WIRE, is dropped as it arrives, never held, and counted (Framer::skipped).
static const uint32_t MAX_FRAME = 16 * 1024;
static const int MAX_DEPTH = 16;      // JSON nesting; a real status goes 10 deep
static const int MAX_VALUES = 1024;   // JSON values in one message; a real status has 60 to 260

// ---------------------------------------------------------------- memory

// Where the channel's buffer and the JSON reader's values live: malloc on a PC; NomadCast.h
// points these at PSRAM, so nothing a receiver sends (a status every 5 s, or a hostile frame of
// small values) takes the internal RAM the films need. Set once, before the first Session. An
// allocation that fails throws std::bad_alloc, which the Framer and the reader catch: the
// message is dropped (or the channel given up), never the task.
inline void *(*memAlloc)(size_t) = ::malloc;
inline void (*memFree)(void *) = ::free;

template <class T>
struct Alloc {
  using value_type = T;
  Alloc() noexcept {}
  template <class U> Alloc(const Alloc<U> &) noexcept {}
  T *allocate(size_t n) {
    if (n > (size_t)-1 / sizeof(T)) throw std::bad_alloc();
    void *p = memAlloc(n * sizeof(T));
    if (!p) throw std::bad_alloc();
    return static_cast<T *>(p);
  }
  void deallocate(T *p, size_t) noexcept { memFree(p); }
};
template <class T, class U> inline bool operator==(const Alloc<T> &, const Alloc<U> &) { return true; }
template <class T, class U> inline bool operator!=(const Alloc<T> &, const Alloc<U> &) { return false; }

// A string in that memory
using Str = std::basic_string<char, std::char_traits<char>, Alloc<char>>;

// A number from a receiver as an integer: anything outside +-2^31 (or not a number) is held at
// the edge, so a hostile 1e300 can't make the conversion undefined.
inline long clampLong(double v) {
  if (!(v == v)) return 0;
  if (v >= 2147483647.0) return 2147483647L;
  if (v <= -2147483648.0) return -2147483647L - 1;
  return (long)v;
}

// At most `max` of the n bytes at p, cut on a character boundary, copied: what Travel keeps of
// a receiver's ids, names and reasons lives in the ordinary heap, so it is kept short.
inline std::string cut(const char *p, size_t n, size_t max) {
  if (n > max) {
    n = max;
    while (n > 0 && ((uint8_t)p[n] & 0xc0) == 0x80) n--;   // not inside a UTF-8 sequence
  }
  return n ? std::string(p, n) : std::string();
}

// ---------------------------------------------------------------- which devices

// Anything on the network can answer mDNS for _googlecast._tcp, with any address and port,
// so an answer alone can't decide where Travel opens TLS. A device is one Travel may connect
// to only when it is:
//   - on Travel's own WiFi Mode network: the address and mask the router gave it (a contiguous
//     mask, /8 to /30), so never the internet, loopback, multicast or "this network"
//   - not Travel itself, not the router (the gateway), not the network's own or broadcast address
//   - on port 8009, the Cast channel's port
// The same rule goes for the admin's saved address, and it is asked again just before each
// connection, against the network as it is then.
enum DeviceVerdict : uint8_t {
  DEVICE_OK,
  DEVICE_NO_NETWORK,         // Travel has no usable address and mask (not joined, or a mask wider than /8)
  DEVICE_BAD_ADDRESS,        // 0.x, 127.x, multicast or reserved
  DEVICE_OTHER_NETWORK,      // not on Travel's subnet
  DEVICE_NETWORK_OR_BROADCAST,
  DEVICE_SELF,
  DEVICE_GATEWAY,
  DEVICE_PORT,               // not 8009
};

inline uint32_t ip4(const uint8_t a[4]) {
  return ((uint32_t)a[0] << 24) | ((uint32_t)a[1] << 16) | ((uint32_t)a[2] << 8) | a[3];
}
inline bool ip4Usable(uint32_t a) {   // not 0.x, loopback, multicast or reserved
  const uint32_t top = a >> 24;
  return top != 0 && top != 127 && top < 224;
}

// ip and port: the device; self, mask, gateway: Travel's WiFi Mode interface (gateway 0.0.0.0: none)
inline DeviceVerdict deviceCheck(const uint8_t ip[4], uint16_t port, const uint8_t self[4], const uint8_t mask[4],
                                 const uint8_t gateway[4]) {
  const uint32_t a = ip4(ip), s = ip4(self), m = ip4(mask), g = ip4(gateway);
  const uint32_t host = ~m;
  if (!ip4Usable(s) || (host & (host + 1)) != 0 || m < 0xff000000u || m > 0xfffffffcu) return DEVICE_NO_NETWORK;
  if (!ip4Usable(a)) return DEVICE_BAD_ADDRESS;
  if ((a ^ s) & m) return DEVICE_OTHER_NETWORK;
  if ((a & host) == 0 || (a & host) == host) return DEVICE_NETWORK_OR_BROADCAST;
  if (a == s) return DEVICE_SELF;
  if (g && a == g) return DEVICE_GATEWAY;
  if (port != CAST_PORT) return DEVICE_PORT;
  return DEVICE_OK;
}
inline bool deviceOk(const uint8_t ip[4], uint16_t port, const uint8_t self[4], const uint8_t mask[4], const uint8_t gateway[4]) {
  return deviceCheck(ip, port, self, mask, gateway) == DEVICE_OK;
}
inline const char *deviceVerdictText(DeviceVerdict v) {
  switch (v) {
    case DEVICE_OK: return "ok";
    case DEVICE_NO_NETWORK: return "Travel isn't on a network";
    case DEVICE_BAD_ADDRESS: return "not a device's address";
    case DEVICE_OTHER_NETWORK: return "not on Travel's network";
    case DEVICE_NETWORK_OR_BROADCAST: return "the network's own or broadcast address";
    case DEVICE_SELF: return "Travel itself";
    case DEVICE_GATEWAY: return "the router";
    case DEVICE_PORT: return "not port 8009";
  }
  return "?";
}

// ---------------------------------------------------------------- the frame

struct Message {
  std::string src, dst, ns, payload;
  bool binary = false;
};

inline void putVarint(std::string &o, uint64_t v) {
  while (v >= 0x80) { o += (char)(uint8_t)((v & 0x7f) | 0x80); v >>= 7; }
  o += (char)(uint8_t)v;
}

inline void putBytes(std::string &o, unsigned field, const std::string &s) {
  putVarint(o, ((uint64_t)field << 3) | 2);
  putVarint(o, s.size());
  o += s;
}

// The whole frame: length, then the message. proto2 writes required fields even at their
// default, so protocol_version (0) and payload_type are always there, as Google's library does.
inline std::string encode(const Message &m) {
  std::string body;
  putVarint(body, (1u << 3) | 0); putVarint(body, 0);   // CASTV2_1_0
  putBytes(body, 2, m.src);
  putBytes(body, 3, m.dst);
  putBytes(body, 4, m.ns);
  putVarint(body, (5u << 3) | 0); putVarint(body, m.binary ? 1 : 0);
  putBytes(body, m.binary ? 7 : 6, m.payload);
  std::string frame;
  const uint32_t n = (uint32_t)body.size();
  frame += (char)(uint8_t)(n >> 24); frame += (char)(uint8_t)(n >> 16);
  frame += (char)(uint8_t)(n >> 8); frame += (char)(uint8_t)n;
  return frame + body;
}

inline bool getVarint(const uint8_t *&p, const uint8_t *end, uint64_t &v) {
  v = 0;
  for (int shift = 0; shift < 64; shift += 7) {
    if (p >= end) return false;
    const uint8_t b = *p++;
    v |= (uint64_t)(b & 0x7f) << shift;
    if (!(b & 0x80)) return true;
  }
  return false;   // more than 10 bytes: not a varint
}

// Bytes inside a frame: what the session reads a message through, so a message is never
// copied out of the channel's buffer (PSRAM) into the internal heap.
struct Span {
  const char *p = nullptr;
  size_t n = 0;
  bool is(const char *s) const { const size_t k = strlen(s); return k == n && (n == 0 || !memcmp(p, s, n)); }
  bool is(const std::string &s) const { return s.size() == n && (n == 0 || !memcmp(p, s.data(), n)); }
  std::string str() const { return n ? std::string(p, n) : std::string(); }
};
struct MessageView {
  Span src, dst, ns, payload;
  bool binary = false;
};

// One message, without its length, as spans into p. Unknown fields are skipped; groups (wire
// types 3 and 4, never used here) and anything truncated are refused.
inline bool decodeView(const uint8_t *p, size_t n, MessageView &m) {
  m = MessageView();
  const uint8_t *end = p + n;
  bool haveNs = false;
  while (p < end) {
    uint64_t key;
    if (!getVarint(p, end, key)) return false;
    const unsigned field = (unsigned)(key >> 3), wire = (unsigned)(key & 7);
    if (field == 0) return false;
    if (wire == 0) {
      uint64_t v;
      if (!getVarint(p, end, v)) return false;
      if (field == 5) m.binary = (v == 1);
    } else if (wire == 2) {
      uint64_t len;
      if (!getVarint(p, end, len) || len > (uint64_t)(end - p)) return false;
      const Span s{(const char *)p, (size_t)len};
      p += len;
      if (field == 2) m.src = s;
      else if (field == 3) m.dst = s;
      else if (field == 4) { m.ns = s; haveNs = true; }
      else if (field == 6 || field == 7) m.payload = s;
    } else if (wire == 1) {
      if (end - p < 8) return false;
      p += 8;
    } else if (wire == 5) {
      if (end - p < 4) return false;
      p += 4;
    } else {
      return false;
    }
  }
  return haveNs;
}

inline void copyOut(const MessageView &v, Message &m) {
  m.src = v.src.str();
  m.dst = v.dst.str();
  m.ns = v.ns.str();
  m.payload = v.payload.str();
  m.binary = v.binary;
}

// The same, copied out (casttest, the fake receiver)
inline bool decode(const uint8_t *p, size_t n, Message &m) {
  MessageView v;
  m = Message();
  if (!decodeView(p, n, v)) return false;
  copyOut(v, m);
  return true;
}

// Bytes in, messages out, across any split. The buffer is in memAlloc's memory and holds at
// most one message (MAX_FRAME) and part of the next. A message longer than MAX_FRAME (and no
// longer than MAX_WIRE) is dropped as its bytes arrive, never held, and counted. A length of 0
// or past MAX_WIRE, a message that doesn't decode, or no memory for the buffer is a broken
// channel: next() says -1 from then on.
class Framer {
 public:
  void feed(const uint8_t *p, size_t n) {
    if (broken_) return;
    consume();
    if (skip_) {   // the rest of an over-long message: dropped, never stored
      const size_t k = n < skip_ ? n : (size_t)skip_;
      skip_ -= (uint32_t)k;
      p += k;
      n -= k;
    }
    if (!n) return;
    try {
      buf_.append((const char *)p, n);
    } catch (const std::bad_alloc &) {
      fail();
    }
  }
  // 1: m is the next message, its spans valid until the next feed(), next() or reset()
  int next(MessageView &m) {
    if (broken_) return -1;
    consume();
    for (;;) {
      if (buf_.size() < 4) return 0;
      const uint8_t *b = (const uint8_t *)buf_.data();
      const uint32_t len = ((uint32_t)b[0] << 24) | ((uint32_t)b[1] << 16) | ((uint32_t)b[2] << 8) | b[3];
      if (len == 0 || len > MAX_WIRE) { fail(); return -1; }
      if (len > MAX_FRAME) {
        skipped_++;
        lastSkipped_ = len;
        const size_t have = buf_.size() - 4;
        if (have >= len) { buf_.erase(0, 4 + (size_t)len); continue; }
        skip_ = len - (uint32_t)have;
        buf_.clear();
        return 0;
      }
      if (buf_.size() < 4 + (size_t)len) return 0;
      if (!decodeView(b + 4, len, m)) { fail(); return -1; }
      used_ = 4 + (size_t)len;
      return 1;
    }
  }
  int next(Message &m) {
    MessageView v;
    const int r = next(v);
    if (r == 1) copyOut(v, m);
    return r;
  }
  bool broken() const { return broken_; }
  void reset() {
    Str().swap(buf_);
    used_ = 0;
    skip_ = 0;
    broken_ = false;
  }
  uint32_t skipped() const { return skipped_; }           // messages over MAX_FRAME dropped, ever
  uint32_t lastSkipped() const { return lastSkipped_; }   // the last one's length
  size_t held() const { return buf_.capacity(); }         // bytes the buffer holds now

 private:
  Str buf_;
  size_t used_ = 0;        // the message the last view points into: dropped on the next call
  uint32_t skip_ = 0;      // bytes of an over-long message still to come
  uint32_t skipped_ = 0, lastSkipped_ = 0;
  bool broken_ = false;

  void consume() {
    if (!used_) return;
    buf_.erase(0, used_);
    used_ = 0;
    if (buf_.empty() && buf_.capacity() > 4096) Str().swap(buf_);   // a big message's room, back
  }
  void fail() {
    broken_ = true;
    Str().swap(buf_);
    used_ = 0;
    skip_ = 0;
  }
};

// ---------------------------------------------------------------- JSON out

// A JSON string, quoted. Bytes that aren't UTF-8 become U+FFFD, so a file name in some old
// encoding can't make the whole message unreadable to the receiver.
inline void jsonStr(std::string &o, const std::string &s) {
  o += '"';
  const uint8_t *p = (const uint8_t *)s.data(), *end = p + s.size();
  while (p < end) {
    const uint8_t c = *p;
    if (c == '"') { o += "\\\""; p++; continue; }
    if (c == '\\') { o += "\\\\"; p++; continue; }
    if (c < 0x20) {
      char u[8];
      if (c == '\n') o += "\\n";
      else if (c == '\r') o += "\\r";
      else if (c == '\t') o += "\\t";
      else { snprintf(u, sizeof(u), "\\u%04x", c); o += u; }
      p++;
      continue;
    }
    if (c < 0x80) { o += (char)c; p++; continue; }
    // a whole, shortest-form UTF-8 sequence, or U+FFFD for the first byte
    int len = (c >= 0xc2 && c <= 0xdf) ? 2 : (c >= 0xe0 && c <= 0xef) ? 3 : (c >= 0xf0 && c <= 0xf4) ? 4 : 0;
    bool ok = len > 0 && end - p >= len;
    for (int i = 1; ok && i < len; i++) ok = (p[i] & 0xc0) == 0x80;
    if (ok && len == 3 && ((c == 0xe0 && p[1] < 0xa0) || (c == 0xed && p[1] >= 0xa0))) ok = false;   // overlong, surrogate
    if (ok && len == 4 && ((c == 0xf0 && p[1] < 0x90) || (c == 0xf4 && p[1] >= 0x90))) ok = false;   // overlong, > U+10FFFF
    if (ok) { o.append((const char *)p, len); p += len; }
    else { o += "\xef\xbf\xbd"; p++; }
  }
  o += '"';
}

// A number as JSON: at most 3 decimals, no exponent, no trailing zeros; not-a-number is 0, and
// anything past +-1e15 (no time, volume or id comes near) is held there, so it always fits.
inline void jsonNum(std::string &o, double v) {
  if (!isfinite(v)) v = 0;
  if (v > 1e15) v = 1e15;
  if (v < -1e15) v = -1e15;
  char b[40];
  snprintf(b, sizeof(b), "%.3f", v);
  size_t n = strlen(b);
  while (n > 0 && b[n - 1] == '0') n--;
  if (n > 0 && b[n - 1] == '.') n--;
  b[n] = 0;
  if (!strcmp(b, "-0")) strcpy(b, "0");
  o += b;
}

// ---------------------------------------------------------------- JSON in

// A JSON value. Its strings and lists are in memAlloc's memory (PSRAM on the device).
struct Json {
  enum Type : uint8_t { NUL, BOOL, NUM, STR, ARR, OBJ };
  Type t = NUL;
  bool b = false;
  double n = 0;
  Str s;
  std::vector<Json, Alloc<Json>> a;
  std::vector<std::pair<Str, Json>, Alloc<std::pair<Str, Json>>> o;

  const Json *get(const char *k) const {
    if (t != OBJ) return nullptr;
    for (const auto &kv : o) if (kv.first == k) return &kv.second;
    return nullptr;
  }
  // a copy in the ordinary heap, at most `max` bytes (cut on a character boundary)
  std::string str(const char *k, const char *def = "", size_t max = (size_t)-1) const {
    const Json *v = get(k);
    return v && v->t == STR ? cut(v->s.data(), v->s.size(), max) : std::string(def);
  }
  // the string at k is exactly `want`, without copying it
  bool strIs(const char *k, const char *want) const {
    const Json *v = get(k);
    return v && v->t == STR && v->s == want;
  }
  double num(const char *k, double def = 0) const {
    const Json *v = get(k);
    return v && v->t == NUM ? v->n : def;
  }
  bool has(const char *k) const { return get(k) != nullptr; }
};

// Why the reader refused a message (Session counts them, /api/cast/debug shows the last)
enum JsonRefusal : uint8_t { JSON_OK, JSON_SYNTAX, JSON_DEPTH, JSON_TOO_MANY, JSON_NO_MEMORY };
inline const char *jsonRefusalText(JsonRefusal r) {
  switch (r) {
    case JSON_OK: return "ok";
    case JSON_SYNTAX: return "not JSON";
    case JSON_DEPTH: return "nested too deep";
    case JSON_TOO_MANY: return "too many values";
    case JSON_NO_MEMORY: return "no memory";
  }
  return "?";
}

// At most maxDepth levels of nesting and maxValues values, checked before a list grows: one
// 16 KB message can't become thousands of small allocations (a refused one takes about 20 in
// casttest, an ordinary MEDIA_STATUS about 40), and the recursion stays within a few hundred
// bytes of the cast task's stack per level.
class JsonParser {
 public:
  JsonParser(const char *p, size_t n, int maxDepth, int maxValues = MAX_VALUES)
      : p_(p), end_(p + n), maxDepth_(maxDepth), maxValues_(maxValues) {}
  bool parse(Json &out) {
    try {
      if (!value(out, 0)) return false;
    } catch (const std::bad_alloc &) {
      why_ = JSON_NO_MEMORY;
      return false;
    }
    ws();
    if (p_ != end_) return false;
    why_ = JSON_OK;
    return true;
  }
  JsonRefusal why() const { return why_; }

 private:
  const char *p_, *end_;
  int maxDepth_, maxValues_, values_ = 0;
  JsonRefusal why_ = JSON_SYNTAX;

  void ws() { while (p_ < end_ && (*p_ == ' ' || *p_ == '\t' || *p_ == '\n' || *p_ == '\r')) p_++; }
  bool lit(const char *w) {
    const size_t n = strlen(w);
    if ((size_t)(end_ - p_) < n || memcmp(p_, w, n)) return false;
    p_ += n;
    return true;
  }
  static void utf8(Str &o, uint32_t cp) {
    if (cp < 0x80) o += (char)cp;
    else if (cp < 0x800) { o += (char)(0xc0 | (cp >> 6)); o += (char)(0x80 | (cp & 0x3f)); }
    else if (cp < 0x10000) { o += (char)(0xe0 | (cp >> 12)); o += (char)(0x80 | ((cp >> 6) & 0x3f)); o += (char)(0x80 | (cp & 0x3f)); }
    else { o += (char)(0xf0 | (cp >> 18)); o += (char)(0x80 | ((cp >> 12) & 0x3f)); o += (char)(0x80 | ((cp >> 6) & 0x3f)); o += (char)(0x80 | (cp & 0x3f)); }
  }
  bool hex4(uint32_t &v) {
    if (end_ - p_ < 4) return false;
    v = 0;
    for (int i = 0; i < 4; i++) {
      const char c = *p_++;
      v <<= 4;
      if (c >= '0' && c <= '9') v |= (uint32_t)(c - '0');
      else if (c >= 'a' && c <= 'f') v |= (uint32_t)(c - 'a' + 10);
      else if (c >= 'A' && c <= 'F') v |= (uint32_t)(c - 'A' + 10);
      else return false;
    }
    return true;
  }
  bool string(Str &s) {
    if (p_ >= end_ || *p_ != '"') return false;
    p_++;
    // room for it at once: the text as written is never shorter than what it decodes to
    const char *q = p_;
    while (q < end_ && *q != '"') q += (*q == '\\') ? 2 : 1;
    if (q > end_) q = end_;
    s.reserve((size_t)(q - p_));
    while (p_ < end_) {
      const char c = *p_++;
      if (c == '"') return true;
      if ((uint8_t)c < 0x20) return false;
      if (c != '\\') { s += c; continue; }
      if (p_ >= end_) return false;
      const char e = *p_++;
      switch (e) {
        case '"': s += '"'; break;
        case '\\': s += '\\'; break;
        case '/': s += '/'; break;
        case 'b': s += '\b'; break;
        case 'f': s += '\f'; break;
        case 'n': s += '\n'; break;
        case 'r': s += '\r'; break;
        case 't': s += '\t'; break;
        case 'u': {
          uint32_t cp;
          if (!hex4(cp)) return false;
          if (cp >= 0xd800 && cp <= 0xdbff) {   // a pair makes one character above U+FFFF
            uint32_t lo;
            if (end_ - p_ >= 6 && p_[0] == '\\' && p_[1] == 'u') {
              p_ += 2;
              if (!hex4(lo)) return false;
              if (lo >= 0xdc00 && lo <= 0xdfff) cp = 0x10000 + ((cp - 0xd800) << 10) + (lo - 0xdc00);
              else { utf8(s, 0xfffd); cp = lo; }
            } else {
              cp = 0xfffd;
            }
          }
          if (cp >= 0xd800 && cp <= 0xdfff) cp = 0xfffd;   // a lone half
          utf8(s, cp);
          break;
        }
        default: return false;
      }
    }
    return false;
  }
  bool number(double &v) {
    const char *start = p_;
    if (p_ < end_ && *p_ == '-') p_++;
    if (p_ >= end_ || !(*p_ >= '0' && *p_ <= '9')) return false;
    while (p_ < end_ && ((*p_ >= '0' && *p_ <= '9') || *p_ == '.' || *p_ == 'e' || *p_ == 'E' || *p_ == '+' || *p_ == '-')) p_++;
    const size_t n = (size_t)(p_ - start);
    if (n > 40) return false;
    char b[48];
    memcpy(b, start, n);
    b[n] = 0;
    char *e = nullptr;
    v = strtod(b, &e);
    return e == b + n && isfinite(v);
  }
  bool value(Json &v, int depth) {
    if (depth >= maxDepth_) { why_ = JSON_DEPTH; return false; }
    if (++values_ > maxValues_) { why_ = JSON_TOO_MANY; return false; }
    ws();
    if (p_ >= end_) return false;
    const char c = *p_;
    if (c == '{') {
      p_++;
      v.t = Json::OBJ;
      ws();
      if (p_ < end_ && *p_ == '}') { p_++; return true; }
      for (;;) {
        ws();
        Str k;
        if (!string(k)) return false;
        ws();
        if (p_ >= end_ || *p_ != ':') return false;
        p_++;
        if (values_ >= maxValues_) { why_ = JSON_TOO_MANY; return false; }   // before the list grows for it
        v.o.emplace_back(std::move(k), Json());
        if (!value(v.o.back().second, depth + 1)) return false;
        ws();
        if (p_ < end_ && *p_ == ',') { p_++; continue; }
        if (p_ < end_ && *p_ == '}') { p_++; return true; }
        return false;
      }
    }
    if (c == '[') {
      p_++;
      v.t = Json::ARR;
      ws();
      if (p_ < end_ && *p_ == ']') { p_++; return true; }
      for (;;) {
        if (values_ >= maxValues_) { why_ = JSON_TOO_MANY; return false; }
        v.a.emplace_back();
        if (!value(v.a.back(), depth + 1)) return false;
        ws();
        if (p_ < end_ && *p_ == ',') { p_++; continue; }
        if (p_ < end_ && *p_ == ']') { p_++; return true; }
        return false;
      }
    }
    if (c == '"') { v.t = Json::STR; return string(v.s); }
    if (c == 't') { v.t = Json::BOOL; v.b = true; return lit("true"); }
    if (c == 'f') { v.t = Json::BOOL; v.b = false; return lit("false"); }
    if (c == 'n') { v.t = Json::NUL; return lit("null"); }
    v.t = Json::NUM;
    return number(v.n);
  }
};

// A refused message leaves `out` empty, its memory given back at once.
inline bool parseJson(const char *text, size_t n, Json &out, JsonRefusal *why = nullptr, int maxDepth = MAX_DEPTH,
                      int maxValues = MAX_VALUES) {
  out = Json();
  JsonParser p(text, n, maxDepth, maxValues);
  const bool ok = p.parse(out);
  if (!ok) out = Json();
  if (why) *why = p.why();
  return ok;
}
inline bool parseJson(const std::string &text, Json &out, int maxDepth = MAX_DEPTH) {
  return parseJson(text.data(), text.size(), out, nullptr, maxDepth);
}

// ---------------------------------------------------------------- what Travel sends

inline std::string msgType(const char *type) { return std::string("{\"type\":\"") + type + "\"}"; }
inline std::string msgConnect() { return "{\"type\":\"CONNECT\",\"origin\":{}}"; }
inline std::string msgClose() { return "{\"type\":\"CLOSE\"}"; }

inline std::string withRequest(const char *type, int req) {
  std::string o = "{\"type\":\"";
  o += type;
  o += "\",\"requestId\":";
  jsonNum(o, req);
  return o;
}

// receiver
inline std::string msgGetStatus(int req) { return withRequest("GET_STATUS", req) + "}"; }
inline std::string msgLaunch(int req, const char *appId) {
  std::string o = withRequest("LAUNCH", req) + ",\"appId\":";
  jsonStr(o, appId);
  return o + "}";
}
inline std::string msgStopApp(int req, const std::string &sessionId) {
  std::string o = withRequest("STOP", req) + ",\"sessionId\":";
  jsonStr(o, sessionId);
  return o + "}";
}
inline std::string msgSetVolume(int req, double level) {
  if (!(level >= 0)) level = 0;
  if (level > 1) level = 1;
  std::string o = withRequest("SET_VOLUME", req) + ",\"volume\":{\"level\":";
  jsonNum(o, level);
  return o + "}}";
}
inline std::string msgSetMuted(int req, bool muted) {
  return withRequest("SET_VOLUME", req) + ",\"volume\":{\"muted\":" + (muted ? "true" : "false") + "}}";
}

// media
struct LoadRequest {
  std::string url;                     // http://<Travel>/media?file=...
  std::string contentType = "video/mp4";
  std::string title, imageUrl;
  std::string subUrl, subLang, subName;   // a WebVTT track, or none
  bool subOn = true;                      // shown from the start (else loaded, for the remote to turn on)
  double start = 0;
  bool autoplay = true;
};

static const int SUB_TRACK_ID = 1;

inline std::string msgLoad(int req, const std::string &sessionId, const LoadRequest &r) {
  std::string o = withRequest("LOAD", req);
  if (!sessionId.empty()) { o += ",\"sessionId\":"; jsonStr(o, sessionId); }
  o += ",\"media\":{\"contentId\":";
  jsonStr(o, r.url);
  o += ",\"contentUrl\":";
  jsonStr(o, r.url);
  o += ",\"streamType\":\"BUFFERED\",\"contentType\":";
  jsonStr(o, r.contentType);
  o += ",\"metadata\":{\"metadataType\":0,\"title\":";
  jsonStr(o, r.title);
  if (!r.imageUrl.empty()) { o += ",\"images\":[{\"url\":"; jsonStr(o, r.imageUrl); o += "}]"; }
  o += "}";
  if (!r.subUrl.empty()) {
    o += ",\"tracks\":[{\"trackId\":";
    jsonNum(o, SUB_TRACK_ID);
    o += ",\"type\":\"TEXT\",\"subtype\":\"SUBTITLES\",\"trackContentType\":\"text/vtt\",\"trackContentId\":";
    jsonStr(o, r.subUrl);
    o += ",\"language\":";
    jsonStr(o, r.subLang.empty() ? std::string("en") : r.subLang);
    o += ",\"name\":";
    jsonStr(o, r.subName.empty() ? std::string("Subtitles") : r.subName);
    o += "}],\"textTrackStyle\":{\"backgroundColor\":\"#00000000\",\"edgeType\":\"OUTLINE\",\"edgeColor\":\"#000000FF\"}";
  }
  o += "},\"autoplay\":";
  o += r.autoplay ? "true" : "false";
  o += ",\"currentTime\":";
  jsonNum(o, r.start > 0 ? r.start : 0);
  if (!r.subUrl.empty() && r.subOn) { o += ",\"activeTrackIds\":["; jsonNum(o, SUB_TRACK_ID); o += "]"; }
  return o + "}";
}
inline std::string msgMedia(int req, const char *type, long mediaSessionId) {
  std::string o = withRequest(type, req) + ",\"mediaSessionId\":";
  jsonNum(o, (double)mediaSessionId);
  return o + "}";
}
inline std::string msgSeek(int req, long mediaSessionId, double t) {
  std::string o = withRequest("SEEK", req) + ",\"mediaSessionId\":";
  jsonNum(o, (double)mediaSessionId);
  o += ",\"currentTime\":";
  jsonNum(o, t > 0 ? t : 0);
  return o + "}";
}
inline std::string msgTracks(int req, long mediaSessionId, bool on) {
  std::string o = withRequest("EDIT_TRACKS_INFO", req) + ",\"mediaSessionId\":";
  jsonNum(o, (double)mediaSessionId);
  o += ",\"activeTrackIds\":[";
  if (on) jsonNum(o, SUB_TRACK_ID);
  return o + "]}";
}

// ---------------------------------------------------------------- what Travel reads

static const size_t MAX_ID = 128;   // a receiver's sessionId or transportId Travel takes (real ones: 36)

struct ReceiverStatus {
  bool have = false;            // a RECEIVER_STATUS was read
  bool appRunning = false;      // the app asked about is the one running
  std::string sessionId, transportId;
  std::string otherApp;         // what runs instead (Netflix, the backdrop, ...), its name
  bool volKnown = false;
  double volume = 1;
  bool muted = false;
};

// msg: a RECEIVER_STATUS payload. Keeps what it doesn't find (volume comes on its own at times).
inline bool parseReceiverStatus(const Json &msg, const char *appId, ReceiverStatus &rs) {
  if (!msg.strIs("type", "RECEIVER_STATUS")) return false;
  const Json *st = msg.get("status");
  if (!st || st->t != Json::OBJ) return false;
  rs.have = true;
  if (const Json *vol = st->get("volume")) {
    if (vol->t == Json::OBJ) {
      if (vol->get("level") && vol->get("level")->t == Json::NUM) { rs.volume = vol->num("level"); rs.volKnown = true; }
      if (const Json *m = vol->get("muted")) if (m->t == Json::BOOL) rs.muted = m->b;
    }
  }
  const Json *apps = st->get("applications");
  if (!apps) {
    // no applications list at all: a volume-only update, the running app is unchanged
    return true;
  }
  rs.appRunning = false;
  rs.sessionId.clear();
  rs.transportId.clear();
  rs.otherApp.clear();
  if (apps->t != Json::ARR) return true;
  for (const Json &a : apps->a) {
    if (a.t != Json::OBJ) continue;
    // a real sessionId and transportId are UUIDs (36 bytes); Travel sends them back, so a longer
    // one is not taken for the app
    const Json *sid = a.get("sessionId"), *tid = a.get("transportId");
    const bool idsOk = tid && tid->t == Json::STR && !tid->s.empty() && tid->s.size() <= MAX_ID &&
                       (!sid || (sid->t == Json::STR && sid->s.size() <= MAX_ID));
    if (a.strIs("appId", appId) && idsOk) {
      rs.appRunning = true;
      rs.sessionId = a.str("sessionId");
      rs.transportId = a.str("transportId");
    } else if (!a.get("isIdleScreen") || !a.get("isIdleScreen")->b) {
      rs.otherApp = a.str("displayName", "another app", 64);
    }
  }
  return true;
}

struct MediaStatus {
  bool have = false;           // the player has a film (a status entry)
  long mediaSessionId = 0;
  std::string playerState;     // PLAYING, PAUSED, BUFFERING, IDLE, LOADING
  std::string idleReason;      // FINISHED, CANCELLED, INTERRUPTED, ERROR (IDLE only)
  double currentTime = 0;
  double duration = 0;
  bool hasDuration = false;
  std::string contentId;
  bool subsOn = false;
  bool hasSubs = false;
};

// msg: a MEDIA_STATUS payload. A status entry only lists what changed (media only at first, or
// after a load), so what isn't there is kept from `ms`. An empty list means no film.
inline bool parseMediaStatus(const Json &msg, MediaStatus &ms) {
  if (!msg.strIs("type", "MEDIA_STATUS")) return false;
  const Json *st = msg.get("status");
  if (!st || st->t != Json::ARR) return false;
  if (st->a.empty() || st->a[0].t != Json::OBJ) { ms = MediaStatus(); return true; }
  const Json &s = st->a[0];
  const long id = clampLong(s.num("mediaSessionId", 0));
  if (id != ms.mediaSessionId) {   // another film: nothing carries over
    const MediaStatus fresh;
    ms = fresh;
  }
  ms.have = true;
  ms.mediaSessionId = id;
  if (s.get("playerState")) ms.playerState = s.str("playerState", "", 32);
  ms.idleReason = s.str("idleReason", "", 32);
  if (s.get("currentTime") && s.get("currentTime")->t == Json::NUM) ms.currentTime = s.num("currentTime");
  if (const Json *m = s.get("media")) {
    if (m->t == Json::OBJ) {
      // compared with the URL Travel sent (under 1 KB): a longer one is cut, and still can't match
      if (m->get("contentId")) ms.contentId = m->str("contentId", "", 2048);
      if (m->get("duration") && m->get("duration")->t == Json::NUM) { ms.duration = m->num("duration"); ms.hasDuration = ms.duration > 0; }
      if (const Json *tr = m->get("tracks")) ms.hasSubs = tr->t == Json::ARR && !tr->a.empty();
    }
  }
  if (const Json *at = s.get("activeTrackIds")) {
    ms.subsOn = false;
    if (at->t == Json::ARR) for (const Json &x : at->a) if (x.t == Json::NUM && clampLong(x.n) == SUB_TRACK_ID) ms.subsOn = true;
  }
  return true;
}

// An error the receiver sent: unasked on the media channel (ERROR, as the player fails, with
// Google's detailedErrorCode) or as the reply to a request (LOAD_FAILED, LAUNCH_ERROR,
// INVALID_REQUEST ...). Kept until the next one; count says how many have come.
struct TvError {
  std::string type;     // ERROR, LOAD_FAILED, ... (letters, digits and _ only, at most 40)
  long code = 0;        // detailedErrorCode, 0 if none
  std::string reason;   // its reason, if any (at most 64)
  uint32_t count = 0;
};

// Words for a detailedErrorCode, by its range in Google's DetailedErrorCode list (cast.framework
// .events): 1xx the media element (decode, format), 3xx fetching the media, 4xx a manifest,
// 6xx a text track, 9xx the app. What the pages show; the code goes with it.
inline const char *tvErrorText(long code) {
  if (code >= 100 && code < 200) return "The TV couldn't play this film (is it H.264 or VP9 video?)";
  if (code >= 300 && code < 500) return "The TV couldn't fetch the film";
  if (code >= 600 && code < 700) return "The TV couldn't read the subtitles";
  return "The TV couldn't play this film";
}

// ---------------------------------------------------------------- subtitles

inline bool validUtf8(const std::string &s) {
  const uint8_t *p = (const uint8_t *)s.data(), *end = p + s.size();
  while (p < end) {
    const uint8_t c = *p;
    if (c < 0x80) { p++; continue; }
    int len = (c >= 0xc2 && c <= 0xdf) ? 2 : (c >= 0xe0 && c <= 0xef) ? 3 : (c >= 0xf0 && c <= 0xf4) ? 4 : 0;
    if (!len || end - p < len) return false;
    for (int i = 1; i < len; i++) if ((p[i] & 0xc0) != 0x80) return false;
    if (len == 3 && ((c == 0xe0 && p[1] < 0xa0) || (c == 0xed && p[1] >= 0xa0))) return false;
    if (len == 4 && ((c == 0xf0 && p[1] < 0x90) || (c == 0xf4 && p[1] >= 0x90))) return false;
    p += len;
  }
  return true;
}

// Windows-1252 to UTF-8, what the pages fall back to for a file that isn't UTF-8
inline std::string fromCp1252(const std::string &s) {
  static const uint16_t hi[32] = {0x20ac, 0xfffd, 0x201a, 0x0192, 0x201e, 0x2026, 0x2020, 0x2021, 0x02c6, 0x2030, 0x0160,
                                  0x2039, 0x0152, 0xfffd, 0x017d, 0xfffd, 0xfffd, 0x2018, 0x2019, 0x201c, 0x201d, 0x2022,
                                  0x2013, 0x2014, 0x02dc, 0x2122, 0x0161, 0x203a, 0x0153, 0xfffd, 0x017e, 0x0178};
  std::string o;
  o.reserve(s.size() + s.size() / 8);
  for (unsigned char c : s) {
    uint32_t cp = c < 0x80 ? c : (c < 0xa0 ? hi[c - 0x80] : c);
    if (cp < 0x80) o += (char)cp;
    else if (cp < 0x800) { o += (char)(0xc0 | (cp >> 6)); o += (char)(0x80 | (cp & 0x3f)); }
    else { o += (char)(0xe0 | (cp >> 12)); o += (char)(0x80 | ((cp >> 6) & 0x3f)); o += (char)(0x80 | (cp & 0x3f)); }
  }
  return o;
}

// .srt to WebVTT, as NomadSubs.srtToVtt: no BOM, no \r, "00:01:02,345" -> "00:01:02.345", trimmed,
// "WEBVTT" and a blank line in front. A file that isn't UTF-8 is read as Windows-1252.
inline std::string srtToVtt(const std::string &raw) {
  std::string s = validUtf8(raw) ? raw : fromCp1252(raw);
  if (s.size() >= 3 && (uint8_t)s[0] == 0xef && (uint8_t)s[1] == 0xbb && (uint8_t)s[2] == 0xbf) s.erase(0, 3);
  std::string t;
  t.reserve(s.size());
  for (char c : s) if (c != '\r') t += c;
  auto d = [&](size_t i) { return t[i] >= '0' && t[i] <= '9'; };
  for (size_t i = 0; i + 12 <= t.size();) {
    if (d(i) && d(i + 1) && t[i + 2] == ':' && d(i + 3) && d(i + 4) && t[i + 5] == ':' && d(i + 6) && d(i + 7) &&
        t[i + 8] == ',' && d(i + 9) && d(i + 10) && d(i + 11)) {
      t[i + 8] = '.';
      i += 12;
    } else {
      i++;
    }
  }
  size_t a = 0, b = t.size();
  auto sp = [](char c) { return c == ' ' || c == '\t' || c == '\n' || c == '\v' || c == '\f'; };
  while (a < b && sp(t[a])) a++;
  while (b > a && sp(t[b - 1])) b--;
  return "WEBVTT\n\n" + t.substr(a, b - a) + "\n";
}

// A .vtt as it is, minus a BOM; one that doesn't start with WEBVTT gets the header.
inline std::string vttAsIs(const std::string &raw) {
  std::string s = validUtf8(raw) ? raw : fromCp1252(raw);
  if (s.size() >= 3 && (uint8_t)s[0] == 0xef && (uint8_t)s[1] == 0xbb && (uint8_t)s[2] == 0xbf) s.erase(0, 3);
  if (s.compare(0, 6, "WEBVTT") != 0) s = "WEBVTT\n\n" + s;
  return s;
}

// ---------------------------------------------------------------- the session

// Bytes to and from the Chromecast. NomadCast.h gives it a TLS socket; casttest a fake receiver
// in memory and a TLS socket to a fake receiver in Python.
class Transport {
 public:
  virtual ~Transport() {}
  virtual bool write(const uint8_t *p, size_t n) = 0;
  virtual int read(uint8_t *p, size_t n, uint32_t waitMs) = 0;   // >0 bytes, 0 nothing yet, <0 closed
  virtual uint32_t millis() = 0;
};

// One connection to one Chromecast: request and reply, the heartbeat, and the last statuses it
// heard (the receiver also sends them unasked, to every connected sender, when anything changes).
class Session {
 public:
  explicit Session(Transport &t) : t_(t) {}

  ReceiverStatus rs;
  MediaStatus ms;
  TvError tvErr;   // the last error the receiver sent, asked or not
  const std::string &error() const { return err_; }
  bool alive() const { return alive_; }
  uint32_t lastHeard() const { return lastHeard_; }
  // Anything at all came back on this connection (a PONG will do): a device that speaks Cast.
  // Until then a failure is "couldn't reach", whatever the reason.
  bool heard() const { return heard_; }
  // The last message heard, other than the heartbeat, for the failure log: its namespace's
  // last word and the start of its payload (at most LAST_IN bytes, in memAlloc's memory)
  static const size_t LAST_IN = 240;
  const Str &lastIn() const { return lastIn_; }

  // CONNECT to the receiver; nothing comes back for it
  bool open() {
    alive_ = true;
    lastSent_ = lastHeard_ = t_.millis();
    return send(RECEIVER_ID, NS_CONNECTION, msgConnect());
  }

  // The receiver's status: is the Default Media Receiver running, and its transportId.
  bool receiverStatus(uint32_t timeoutMs = 6000) {
    Json r;
    if (!request(RECEIVER_ID, NS_RECEIVER, msgGetStatus, r, timeoutMs, "RECEIVER_STATUS")) return false;
    return true;
  }

  // The Default Media Receiver running and joined: launched if it isn't (which replaces any
  // other app on the TV), then CONNECTed to.
  bool ensureApp(uint32_t launchTimeoutMs = 20000) {
    if (!receiverStatus()) return false;
    if (!rs.appRunning) {
      const int req = nextReq();
      if (!send(RECEIVER_ID, NS_RECEIVER, msgLaunch(req, DEFAULT_MEDIA_RECEIVER))) return false;
      const uint32_t t0 = t_.millis();
      uint32_t asked = t0;
      while (!rs.appRunning) {
        if (t_.millis() - t0 > launchTimeoutMs) return fail("the TV didn't start the player");
        if (!pump(250)) return false;
        if (!lastError_.empty()) { std::string e = lastError_; lastError_.clear(); return fail(e); }
        if (!rs.appRunning && t_.millis() - asked > 2000) {   // some receivers only say it when asked
          asked = t_.millis();
          if (!send(RECEIVER_ID, NS_RECEIVER, msgGetStatus(nextReq()))) return false;
        }
      }
    }
    if (joined_ != rs.transportId) {
      if (!send(rs.transportId, NS_CONNECTION, msgConnect())) return false;
      joined_ = rs.transportId;
    }
    return true;
  }

  bool load(const LoadRequest &r, uint32_t timeoutMs = 25000) {
    if (!ensureApp()) return false;
    Json reply;
    const std::string sid = rs.sessionId;
    auto make = [&](int req) { return msgLoad(req, sid, r); };
    return request(rs.transportId, NS_MEDIA, make, reply, timeoutMs, "MEDIA_STATUS");
  }

  // The player's status, joining the app first. No app, or no film: ms.have is false.
  bool mediaStatus(uint32_t timeoutMs = 6000) {
    if (!receiverStatus()) return false;
    if (!rs.appRunning) { ms = MediaStatus(); return true; }
    if (joined_ != rs.transportId) {
      if (!send(rs.transportId, NS_CONNECTION, msgConnect())) return false;
      joined_ = rs.transportId;
    }
    Json reply;
    return request(rs.transportId, NS_MEDIA, msgGetStatus, reply, timeoutMs, "MEDIA_STATUS");
  }

  // PLAY, PAUSE or STOP on the film playing
  bool command(const char *type) {
    if (!needFilm()) return false;
    Json reply;
    const long id = ms.mediaSessionId;
    auto make = [&](int req) { return msgMedia(req, type, id); };
    return request(rs.transportId, NS_MEDIA, make, reply, 8000, "MEDIA_STATUS");
  }
  bool seek(double t) {
    if (!needFilm()) return false;
    Json reply;
    const long id = ms.mediaSessionId;
    auto make = [&](int req) { return msgSeek(req, id, t); };
    return request(rs.transportId, NS_MEDIA, make, reply, 8000, "MEDIA_STATUS");
  }
  bool subtitles(bool on) {
    if (!needFilm()) return false;
    Json reply;
    const long id = ms.mediaSessionId;
    auto make = [&](int req) { return msgTracks(req, id, on); };
    return request(rs.transportId, NS_MEDIA, make, reply, 8000, "MEDIA_STATUS");
  }
  bool volume(double level) {
    Json reply;
    auto make = [&](int req) { return msgSetVolume(req, level); };
    return request(RECEIVER_ID, NS_RECEIVER, make, reply, 6000, "RECEIVER_STATUS");
  }
  bool mute(bool on) {
    Json reply;
    auto make = [&](int req) { return msgSetMuted(req, on); };
    return request(RECEIVER_ID, NS_RECEIVER, make, reply, 6000, "RECEIVER_STATUS");
  }
  // Quit the player: the TV goes back to its backdrop.
  bool stopApp() {
    if (!receiverStatus()) return false;
    if (!rs.appRunning) return true;
    Json reply;
    const std::string sid = rs.sessionId;
    auto make = [&](int req) { return msgStopApp(req, sid); };
    if (!request(RECEIVER_ID, NS_RECEIVER, make, reply, 8000, "RECEIVER_STATUS")) return false;
    ms = MediaStatus();
    joined_.clear();
    return true;
  }

  // Read what has come in for up to waitMs, answer PINGs, keep the statuses. Also sends a PING
  // after 5 s of quiet, so the receiver (it drops a sender after 10 s) keeps us. false once the
  // connection has gone.
  bool pump(uint32_t waitMs) {
    if (!alive_) return false;
    if (t_.millis() - lastSent_ > 5000 && !send(RECEIVER_ID, NS_HEARTBEAT, msgType("PING"))) return false;
    uint8_t buf[512];
    const int n = t_.read(buf, sizeof(buf), waitMs);
    if (n < 0) return lost("the TV closed the connection");
    if (n > 0) framer_.feed(buf, (size_t)n);
    MessageView m;
    int r = 0;
    while (alive_ && (r = framer_.next(m)) > 0) handle(m);
    if (!alive_) return false;
    if (r < 0) return lost("the TV sent something unreadable");
    if (t_.millis() - lastHeard_ > 20000) return lost("the TV stopped answering");
    return true;
  }

  // Drops nothing: the caller closes the socket. Travel never says CLOSE (see the top).

  // What was refused on this connection, for /api/cast/debug: messages the JSON reader turned
  // down (and why, the last time), messages over MAX_FRAME dropped unread (and the last length)
  uint32_t refused() const { return refused_; }
  JsonRefusal lastRefusal() const { return lastRefusal_; }
  uint32_t skipped() const { return framer_.skipped(); }
  uint32_t lastSkipped() const { return framer_.lastSkipped(); }

 private:
  Transport &t_;
  Framer framer_;
  std::string err_, lastError_, joined_;
  bool alive_ = false;
  int req_ = 0;
  uint32_t lastSent_ = 0, lastHeard_ = 0;
  int waitReq_ = -1;
  bool gotReply_ = false;
  Json reply_;
  uint32_t refused_ = 0;
  JsonRefusal lastRefusal_ = JSON_OK;
  bool heard_ = false;
  Str lastIn_;

  int nextReq() { if (++req_ > 1000000) req_ = 1; return req_; }
  bool fail(const std::string &e) { err_ = e; return false; }
  bool lost(const std::string &e) { alive_ = false; return fail(e); }

  bool needFilm() {
    if (!mediaStatus()) return false;
    if (!ms.have || !ms.mediaSessionId) return fail("nothing is playing on the TV");
    return true;
  }

  bool send(const std::string &dst, const char *ns, const std::string &payload) {
    Message m;
    m.src = SENDER_ID;
    m.dst = dst;
    m.ns = ns;
    m.payload = payload;
    const std::string f = encode(m);
    if (!t_.write((const uint8_t *)f.data(), f.size())) return lost("couldn't send to the TV");
    lastSent_ = t_.millis();
    return true;
  }

  // Send what make(requestId) gives, then wait for the reply with that requestId. A reply of
  // another kind than `want` (LOAD_FAILED, LAUNCH_ERROR, INVALID_REQUEST ...) is a failure.
  template <class F>
  bool request(const std::string &dst, const char *ns, F make, Json &reply, uint32_t timeoutMs, const char *want) {
    const int req = nextReq();
    waitReq_ = req;
    gotReply_ = false;
    if (!send(dst, ns, make(req))) { waitReq_ = -1; return false; }
    const uint32_t t0 = t_.millis();
    const uint32_t skipped0 = framer_.skipped(), refused0 = refused_;
    while (!gotReply_) {
      if (t_.millis() - t0 > timeoutMs) {
        waitReq_ = -1;
        // the reply may have come and been too long, or unreadable: say so, it is what to look at
        if (framer_.skipped() != skipped0)
          return fail("the TV's reply was too long to read (" + std::to_string(framer_.lastSkipped()) + " bytes)");
        if (refused_ != refused0) return fail(std::string("the TV's reply was unreadable (") + jsonRefusalText(lastRefusal_) + ")");
        return fail("the TV didn't answer");
      }
      if (!pump(200)) { waitReq_ = -1; return false; }
    }
    waitReq_ = -1;
    reply = std::move(reply_);
    reply_ = Json();
    if (reply.strIs("type", want)) return true;
    // the reply was an error (handle() kept it in tvErr): its type, its reason, its code
    const std::string type = word(reply.str("type", "", 40));
    std::string why = word(reply.str("reason", "", 64));
    const Json *code = reply.get("detailedErrorCode");
    if (code && code->t == Json::NUM) why += (why.empty() ? "error " : ", error ") + std::to_string(clampLong(code->n));
    return fail("the TV said " + type + (why.empty() ? "" : " (" + why + ")"));
  }

  // An error message from the receiver, asked for or not: kept in tvErr
  void noteError(const Json &j) {
    tvErr.type = word(j.str("type", "", 40));
    tvErr.reason = word(j.str("reason", "", 64));
    const Json *code = j.get("detailedErrorCode");
    tvErr.code = code && code->t == Json::NUM ? clampLong(code->n) : 0;
    tvErr.count++;
  }

  // A receiver's word, for text the pages show: letters, digits, _ - . and spaces; others as '?'
  static std::string word(std::string s) {
    for (auto &c : s) {
      const unsigned char u = (unsigned char)c;
      if (!((u >= 'A' && u <= 'Z') || (u >= 'a' && u <= 'z') || (u >= '0' && u <= '9') || u == '_' || u == '-' || u == '.' || u == ' ')) c = '?';
    }
    return s;
  }

  // One message, read in place in the Framer's buffer: nothing of it is copied but what is kept.
  void handle(const MessageView &m) {
    lastHeard_ = t_.millis();
    heard_ = true;
    if (m.binary) return;
    if (!m.ns.is(NS_HEARTBEAT)) {   // the last thing said, for the failure log
      try {
        const char *tail = m.ns.p + m.ns.n;
        while (tail > m.ns.p && tail[-1] != '.') tail--;
        lastIn_.assign(tail, (size_t)(m.ns.p + m.ns.n - tail));
        lastIn_ += ' ';
        const size_t room = LAST_IN > lastIn_.size() ? LAST_IN - lastIn_.size() : 0;
        lastIn_.append(m.payload.p ? m.payload.p : "", m.payload.n < room ? m.payload.n : room);
      } catch (const std::bad_alloc &) {
        lastIn_.clear();
      }
    }
    Json j;
    JsonRefusal why = JSON_OK;
    if (!parseJson(m.payload.p, m.payload.n, j, &why) || j.t != Json::OBJ) {
      refused_++;
      lastRefusal_ = why == JSON_OK ? JSON_SYNTAX : why;   // JSON, but not an object
      return;
    }
    if (m.ns.is(NS_HEARTBEAT)) {
      if (j.strIs("type", "PING")) send(cut(m.src.p, m.src.n, MAX_ID), NS_HEARTBEAT, msgType("PONG"));
      return;
    }
    if (m.ns.is(NS_CONNECTION)) {
      // the app (or the receiver) closed our virtual connection: the film was stopped elsewhere
      if (j.strIs("type", "CLOSE")) {
        if (!joined_.empty() && m.src.is(joined_)) { joined_.clear(); rs.appRunning = false; ms = MediaStatus(); }
        else if (m.src.is(RECEIVER_ID)) lost("the TV closed the connection");
      }
      return;
    }
    if (m.ns.is(NS_RECEIVER)) {
      if (j.strIs("type", "RECEIVER_STATUS")) parseReceiverStatus(j, DEFAULT_MEDIA_RECEIVER, rs);
      else if (j.strIs("type", "LAUNCH_ERROR") || j.strIs("type", "INVALID_REQUEST")) noteError(j);
      if (j.strIs("type", "LAUNCH_ERROR")) lastError_ = "the TV couldn't start the player (" + word(j.str("reason", "LAUNCH_ERROR", 64)) + ")";
    } else if (m.ns.is(NS_MEDIA)) {
      if (j.strIs("type", "MEDIA_STATUS")) parseMediaStatus(j, ms);
      // the player's errors: ERROR comes unasked when the film fails (with detailedErrorCode),
      // the others as replies
      else if (j.strIs("type", "ERROR") || j.strIs("type", "LOAD_FAILED") || j.strIs("type", "LOAD_CANCELLED") ||
               j.strIs("type", "INVALID_REQUEST") || j.strIs("type", "INVALID_PLAYER_STATE"))
        noteError(j);
    }
    const Json *rid = j.get("requestId");
    if (waitReq_ > 0 && rid && rid->t == Json::NUM && clampLong(rid->n) == waitReq_) {
      reply_ = std::move(j);
      gotReply_ = true;
    }
  }
};

}  // namespace nomadcast
