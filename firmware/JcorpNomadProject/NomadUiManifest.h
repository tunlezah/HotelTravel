// NomadUiManifest.h - the signed list of interface files (plan 6.6 §4.1, §4.5; decisions D2, D3).
//
// Pure: no card, no server, plain bytes in and out, so tools/uitest runs it unchanged on a PC
// (paths are checked with NomadGuard.h's rules, which the test builds against guardtest's String
// stand-in). The device's update flow (NomadUpdate.h) uses it like this:
//   1. nomadUiSplit: the last line must be "sig <hex>"; everything before it is what was signed
//   2. nomadSha256 + nomadVerifyAnyKey (NomadSign.h) over exactly those bytes. Nothing else is
//      read until that passes, so nothing is canonicalised and no parser difference matters.
//   3. nomadUiParseHeader: the fixed header, in order, each key once, nothing unknown
//   4. nomadUiParseBody: the file and removal lines, into arrays the caller allocates
//   5. nomadUiPolicy: this Nomad's channel, firmware, board and installed build
//
// The format, one text file, LF line ends, bytes 0x20-0x7E only, lines of 512 bytes at most:
//   NOMADUI 2
//   channels <chan>[ <chan>...]      1-4 of [a-z0-9-]{1,24}; this Nomad's channel must be one
//   build <n>                        1..4294967295, no leading zero (YYYYMMDDNN suggested)
//   version <token>                  15 characters at most, shown only
//   date <YYYY-MM-DD>                shown only, never used for expiry
//   minfw <ver>                      digits and dots; the firmware must be at least this
//   boards * | <board>[ <board>...]  1-8 of [a-z0-9-]{1,24}
//   base <token>                     where the phone fetches files; Nomad ignores it
//   files <n>                        1..NOMAD_UPDATE_MAX_FILES
//   removes <m>                      0..NOMAD_UI_MAX_REMOVES
//   f <size> <sha256 hex> <path>     n of them, strictly rising by lower-case path
//   d <path>                         m of them, the same, never also an f path
//   end
//   sig <hex>                        DER ECDSA P-256 signature over SHA-256 of every byte above
#ifndef NOMAD_UI_MANIFEST_H
#define NOMAD_UI_MANIFEST_H
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include "NomadGuard.h"

static const size_t NOMAD_UI_MANIFEST_MAX = 384 * 1024;   // about 3,500 files of headroom
static const uint16_t NOMAD_UPDATE_MAX_FILES = 2048;      // the template has about 900
static const uint16_t NOMAD_UI_MAX_REMOVES = 512;
static const uint32_t NOMAD_UI_FILE_MAX = 64UL << 20;
static const size_t NOMAD_UI_LINE_MAX = 512;

static const char *const NOMAD_STAGE_SUFFIX = ".nomad-new";
static const char *const NOMAD_OLD_SUFFIX = ".nomad-old";

enum NomadUiErr : uint8_t { UI_OK, UI_E_SIZE, UI_E_NOSIG, UI_E_SIG, UI_E_FORMAT, UI_E_PATH, UI_E_ORDER,
                            UI_E_CHANNEL, UI_E_OLDER, UI_E_FIRMWARE, UI_E_BOARD, UI_E_NOKEY };
// what each refusal is called in /api/update/check
static inline const char *nomadUiErrCode(NomadUiErr e) {
  static const char *const k[] = { "ok", "size", "sig", "sig", "format", "path", "format",
                                   "channel", "older", "firmware", "board", "nokey" };
  return e <= UI_E_NOKEY ? k[e] : "format";
}

// one f line: path is an offset into the manifest (NUL-ended once the body is parsed)
struct NomadUiFile { uint32_t path; uint16_t pathLen; uint8_t state; uint8_t isNew; uint32_t size; uint8_t sha[32]; };
struct NomadUiDel { uint32_t path; uint16_t pathLen; uint8_t present; uint8_t pad; };
enum : uint8_t { UI_F_SAME = 0, UI_F_NEED = 1, UI_F_STAGED = 2 };
struct NomadUiHeader {
  char channels[4][25]; uint8_t nChannels;
  uint32_t build;
  char version[16], date[11], minfw[16];
  char boards[8][25]; uint8_t nBoards; bool allBoards;
  char base[201];
  uint16_t nFiles, nRemoves;
  size_t bodyAt;            // where the first f line starts
};

// A file the updater may write: an interface file (NomadGuard.h's isInterfacePath: root files
// with an extension, /assets, /EmulatorJS), never /config or a system dotfile, no 8.3
// look-alike, and not one of the updater's own side files. Moved here from NomadUpdate.h.
static inline bool nomadUiEndsWith(const String &p, const char *suffix) {
  const int n = p.length(), k = (int)strlen(suffix);
  return n >= k && p.substring(n - k) == suffix;
}
static inline bool nomadUpdatablePath(const String &p) {
  return p.startsWith("/") && isCleanWritePath(p) && isInterfacePath(p) &&
         !isConfigPath(p) && !isSystemPath(p) && !hasShortNameAlias(p) &&
         !nomadUiEndsWith(p, NOMAD_STAGE_SUFFIX) && !nomadUiEndsWith(p, NOMAD_OLD_SUFFIX);
}

// ---- small pieces

static inline char nomadUiLower(char c) { return (c >= 'A' && c <= 'Z') ? (char)(c + 32) : c; }
// a < b, = 0, > 0, comparing lower-cased bytes (FAT treats case-only differences as one file)
static inline int nomadUiCmpLower(const uint8_t *a, size_t an, const uint8_t *b, size_t bn) {
  for (size_t i = 0; i < an && i < bn; i++) {
    const unsigned char x = (unsigned char)nomadUiLower((char)a[i]), y = (unsigned char)nomadUiLower((char)b[i]);
    if (x != y) return x < y ? -1 : 1;
  }
  return an == bn ? 0 : (an < bn ? -1 : 1);
}
static inline int nomadUiHex(uint8_t c) { return c >= '0' && c <= '9' ? c - '0' : (c >= 'a' && c <= 'f' ? c - 'a' + 10 : -1); }
// a decimal with no sign and no leading zero (bar "0" itself), at most max
static inline bool nomadUiNum(const uint8_t *p, size_t n, uint64_t max, uint64_t *out) {
  if (n == 0 || n > 10 || (n > 1 && p[0] == '0')) return false;
  uint64_t v = 0;
  for (size_t i = 0; i < n; i++) { if (p[i] < '0' || p[i] > '9') return false; v = v * 10 + (p[i] - '0'); }
  if (v > max) return false;
  *out = v;
  return true;
}
static inline bool nomadUiName(const uint8_t *p, size_t n) {   // [a-z0-9-]{1,24}
  if (n == 0 || n > 24) return false;
  for (size_t i = 0; i < n; i++) if (!((p[i] >= 'a' && p[i] <= 'z') || (p[i] >= '0' && p[i] <= '9') || p[i] == '-')) return false;
  return true;
}
static inline bool nomadUiToken(const uint8_t *p, size_t n, size_t max) {   // 0x21-0x7E
  if (n == 0 || n > max) return false;
  for (size_t i = 0; i < n; i++) if (p[i] < 0x21 || p[i] > 0x7E) return false;
  return true;
}
static inline void nomadUiCopy(char *dst, size_t cap, const uint8_t *p, size_t n) {
  const size_t k = n < cap - 1 ? n : cap - 1;
  memcpy(dst, p, k);
  dst[k] = 0;
}

// The next line from *at, without its LF: refused if it runs past end, has no LF, is longer
// than 512 bytes, or holds anything outside 0x20-0x7E (CR, TAB and NUL included).
static inline bool nomadUiLine(const uint8_t *b, size_t end, size_t *at, const uint8_t **line, size_t *len) {
  const size_t s = *at;
  size_t i = s;
  while (i < end && b[i] != '\n') {
    if (b[i] < 0x20 || b[i] > 0x7E) return false;
    if (i - s >= NOMAD_UI_LINE_MAX) return false;
    i++;
  }
  if (i >= end) return false;
  *line = b + s;
  *len = i - s;
  *at = i + 1;
  return true;
}
// "key value": the value when the line starts with key and a space
static inline bool nomadUiKey(const uint8_t *line, size_t len, const char *key, const uint8_t **val, size_t *vlen) {
  const size_t k = strlen(key);
  if (len < k + 2 || memcmp(line, key, k) != 0 || line[k] != ' ') return false;
  *val = line + k + 1;
  *vlen = len - k - 1;
  return true;
}

// A path a manifest may name: printable ASCII, 2-255 bytes, updatable, and already in the one
// spelling SdFat would open (canonicalPath equals its lower-case form: no "//", no leading
// spaces, no trailing dots or spaces).
static inline bool nomadUiPathOk(const uint8_t *p, size_t n) {
  if (n < 2 || n > 255 || p[0] != '/') return false;
  for (size_t i = 0; i < n; i++) if (p[i] < 0x20 || p[i] > 0x7E) return false;
  const String s((const char *)p, (unsigned)n);
  if (!nomadUpdatablePath(s)) return false;
  String low;
  low.reserve((int)n);
  for (size_t i = 0; i < n; i++) low += nomadUiLower((char)p[i]);
  return canonicalPath(s) == low;
}

// ---- 1. the signature line

// b, n: the whole file. *signedLen: the bytes the signature covers (up to the start of the last
// line). der: the signature, 72 bytes at most (a P-256 ECDSA-Sig-Value).
static inline NomadUiErr nomadUiSplit(const uint8_t *b, size_t n, size_t *signedLen, uint8_t der[72], size_t *derLen) {
  if (!b || n < 16 || n > NOMAD_UI_MANIFEST_MAX) return UI_E_SIZE;
  if (b[n - 1] != '\n') return UI_E_NOSIG;
  size_t s = n - 1;
  while (s > 0 && b[s - 1] != '\n') s--;
  if (s == 0) return UI_E_NOSIG;
  if (n - 1 - s < 4 || memcmp(b + s, "sig ", 4) != 0) return UI_E_NOSIG;
  const size_t hexLen = n - 1 - s - 4;
  if (hexLen < 16 || hexLen > 144 || (hexLen & 1)) return UI_E_NOSIG;
  for (size_t i = 0; i < hexLen; i += 2) {
    const int a = nomadUiHex(b[s + 4 + i]), c = nomadUiHex(b[s + 4 + i + 1]);
    if (a < 0 || c < 0) return UI_E_NOSIG;               // lower-case hex only
    der[i / 2] = (uint8_t)(a * 16 + c);
  }
  *derLen = hexLen / 2;
  *signedLen = s;
  return UI_OK;
}

// ---- 3. the header (only once the signature is good)

static inline NomadUiErr nomadUiParseHeader(const uint8_t *b, size_t signedLen, NomadUiHeader *h) {
  memset(h, 0, sizeof(*h));
  size_t at = 0, len, vlen;
  const uint8_t *line, *v;
  uint64_t num;
  if (!nomadUiLine(b, signedLen, &at, &line, &len) || len != 9 || memcmp(line, "NOMADUI 2", 9)) return UI_E_FORMAT;

  // channels: 1-4 names
  if (!nomadUiLine(b, signedLen, &at, &line, &len) || !nomadUiKey(line, len, "channels", &v, &vlen)) return UI_E_FORMAT;
  for (size_t i = 0, s = 0; i <= vlen; i++) {
    if (i < vlen && v[i] != ' ') continue;
    if (h->nChannels >= 4 || !nomadUiName(v + s, i - s)) return UI_E_FORMAT;
    nomadUiCopy(h->channels[h->nChannels++], 25, v + s, i - s);
    s = i + 1;
  }
  if (!nomadUiLine(b, signedLen, &at, &line, &len) || !nomadUiKey(line, len, "build", &v, &vlen) ||
      !nomadUiNum(v, vlen, 4294967295ULL, &num) || num == 0) return UI_E_FORMAT;
  h->build = (uint32_t)num;
  if (!nomadUiLine(b, signedLen, &at, &line, &len) || !nomadUiKey(line, len, "version", &v, &vlen) || !nomadUiToken(v, vlen, 15)) return UI_E_FORMAT;
  nomadUiCopy(h->version, sizeof(h->version), v, vlen);
  if (!nomadUiLine(b, signedLen, &at, &line, &len) || !nomadUiKey(line, len, "date", &v, &vlen) || vlen != 10) return UI_E_FORMAT;
  for (size_t i = 0; i < 10; i++) {
    const bool dash = i == 4 || i == 7;
    if (dash ? v[i] != '-' : (v[i] < '0' || v[i] > '9')) return UI_E_FORMAT;
  }
  nomadUiCopy(h->date, sizeof(h->date), v, vlen);
  if (!nomadUiLine(b, signedLen, &at, &line, &len) || !nomadUiKey(line, len, "minfw", &v, &vlen) || vlen == 0 || vlen > 15) return UI_E_FORMAT;
  for (size_t i = 0; i < vlen; i++) if (!((v[i] >= '0' && v[i] <= '9') || v[i] == '.')) return UI_E_FORMAT;
  nomadUiCopy(h->minfw, sizeof(h->minfw), v, vlen);
  // boards: "*" or 1-8 names
  if (!nomadUiLine(b, signedLen, &at, &line, &len) || !nomadUiKey(line, len, "boards", &v, &vlen)) return UI_E_FORMAT;
  if (vlen == 1 && v[0] == '*') h->allBoards = true;
  else {
    for (size_t i = 0, s = 0; i <= vlen; i++) {
      if (i < vlen && v[i] != ' ') continue;
      if (h->nBoards >= 8 || !nomadUiName(v + s, i - s)) return UI_E_FORMAT;
      nomadUiCopy(h->boards[h->nBoards++], 25, v + s, i - s);
      s = i + 1;
    }
  }
  if (!nomadUiLine(b, signedLen, &at, &line, &len) || !nomadUiKey(line, len, "base", &v, &vlen) || !nomadUiToken(v, vlen, 200)) return UI_E_FORMAT;
  nomadUiCopy(h->base, sizeof(h->base), v, vlen);
  if (!nomadUiLine(b, signedLen, &at, &line, &len) || !nomadUiKey(line, len, "files", &v, &vlen) ||
      !nomadUiNum(v, vlen, NOMAD_UPDATE_MAX_FILES, &num) || num == 0) return UI_E_FORMAT;
  h->nFiles = (uint16_t)num;
  if (!nomadUiLine(b, signedLen, &at, &line, &len) || !nomadUiKey(line, len, "removes", &v, &vlen) ||
      !nomadUiNum(v, vlen, NOMAD_UI_MAX_REMOVES, &num)) return UI_E_FORMAT;
  h->nRemoves = (uint16_t)num;
  h->bodyAt = at;
  return UI_OK;
}

// ---- 4. the body: n f lines, m d lines, "end", and nothing else up to the signature line.
// Writes a NUL over each path's LF (the signature is already checked), so a path is
// (const char *)b + e.path. f and d: arrays of h->nFiles and h->nRemoves entries.
static inline NomadUiErr nomadUiParseBody(uint8_t *b, size_t signedLen, const NomadUiHeader *h, NomadUiFile *f, NomadUiDel *d) {
  static const uint8_t EMPTY_SHA[32] = { 0xe3, 0xb0, 0xc4, 0x42, 0x98, 0xfc, 0x1c, 0x14, 0x9a, 0xfb, 0xf4, 0xc8, 0x99, 0x6f, 0xb9, 0x24,
                                         0x27, 0xae, 0x41, 0xe4, 0x64, 0x9b, 0x93, 0x4c, 0xa4, 0x95, 0x99, 0x1b, 0x78, 0x52, 0xb8, 0x55 };
  size_t at = h->bodyAt, len;
  const uint8_t *line;
  for (uint16_t i = 0; i < h->nFiles; i++) {
    if (!nomadUiLine(b, signedLen, &at, &line, &len) || len < 2 || line[0] != 'f' || line[1] != ' ') return UI_E_FORMAT;
    size_t p = 2, s = p;
    while (p < len && line[p] != ' ') p++;
    uint64_t size;
    if (p >= len || !nomadUiNum(line + s, p - s, NOMAD_UI_FILE_MAX, &size)) return UI_E_FORMAT;
    p++;
    if (p + 64 >= len || line[p + 64] != ' ') return UI_E_FORMAT;
    NomadUiFile &e = f[i];
    for (int k = 0; k < 32; k++) {
      const int a = nomadUiHex(line[p + 2 * k]), c = nomadUiHex(line[p + 2 * k + 1]);
      if (a < 0 || c < 0) return UI_E_FORMAT;
      e.sha[k] = (uint8_t)(a * 16 + c);
    }
    p += 65;                                   // the rest of the line is the path (spaces allowed)
    if (size == 0 && memcmp(e.sha, EMPTY_SHA, 32) != 0) return UI_E_FORMAT;
    if (!nomadUiPathOk(line + p, len - p)) return UI_E_PATH;
    e.path = (uint32_t)(line + p - b);
    e.pathLen = (uint16_t)(len - p);
    e.size = (uint32_t)size;
    e.state = UI_F_SAME;
    e.isNew = 0;
    if (i && nomadUiCmpLower(b + f[i - 1].path, f[i - 1].pathLen, b + e.path, e.pathLen) >= 0) return UI_E_ORDER;
  }
  for (uint16_t j = 0; j < h->nRemoves; j++) {
    if (!nomadUiLine(b, signedLen, &at, &line, &len) || len < 3 || line[0] != 'd' || line[1] != ' ') return UI_E_FORMAT;
    if (!nomadUiPathOk(line + 2, len - 2)) return UI_E_PATH;
    NomadUiDel &e = d[j];
    e.path = (uint32_t)(line + 2 - b);
    e.pathLen = (uint16_t)(len - 2);
    e.present = 0;
    e.pad = 0;
    if (j && nomadUiCmpLower(b + d[j - 1].path, d[j - 1].pathLen, b + e.path, e.pathLen) >= 0) return UI_E_ORDER;
    // never also a file to write: both lists are sorted, but a binary search keeps it simple
    int lo = 0, hi = (int)h->nFiles - 1;
    while (lo <= hi) {
      const int mid = (lo + hi) / 2;
      const int c = nomadUiCmpLower(b + f[mid].path, f[mid].pathLen, b + e.path, e.pathLen);
      if (c == 0) return UI_E_ORDER;
      if (c < 0) lo = mid + 1; else hi = mid - 1;
    }
  }
  if (!nomadUiLine(b, signedLen, &at, &line, &len) || len != 3 || memcmp(line, "end", 3)) return UI_E_FORMAT;
  if (at != signedLen) return UI_E_FORMAT;    // the signature line comes straight after "end"
  for (uint16_t i = 0; i < h->nFiles; i++) b[f[i].path + f[i].pathLen] = 0;
  for (uint16_t j = 0; j < h->nRemoves; j++) b[d[j].path + d[j].pathLen] = 0;
  return UI_OK;
}

// ---- 5. policy

// The same rule as fwCompare (NomadFirmware.h): up to four dotted numbers, a missing part is 0.
static inline int nomadUiVerCmp(const char *a, const char *b) {
  for (int part = 0; part < 4; part++) {
    unsigned long x = 0, y = 0;
    while (*a >= '0' && *a <= '9') x = x * 10 + (unsigned long)(*a++ - '0');
    while (*b >= '0' && *b <= '9') y = y * 10 + (unsigned long)(*b++ - '0');
    if (x != y) return x < y ? -1 : 1;
    while (*a && *a != '.') a++;              // like fwCompare: on to the next dot
    while (*b && *b != '.') b++;
    if (*a == '.') a++;
    if (*b == '.') b++;
  }
  return 0;
}

// channel: this Nomad's (nomadUpdateChannel, D2). fw: NOMAD_FW_VERSION. board: NOMAD_BOARD_ID.
// installed: the build this Nomad last installed, 0 for none. An equal build is fine, so the
// same build can be installed again to repair a card.
static inline NomadUiErr nomadUiPolicy(const NomadUiHeader *h, const char *channel, const char *fw, const char *board,
                                       uint32_t installed, bool allowOlder) {
  bool chanOk = false;
  for (uint8_t i = 0; i < h->nChannels; i++) if (!strcmp(h->channels[i], channel)) chanOk = true;
  if (!chanOk) return UI_E_CHANNEL;
  if (nomadUiVerCmp(fw, h->minfw) < 0) return UI_E_FIRMWARE;
  if (!h->allBoards) {
    bool boardOk = false;
    for (uint8_t i = 0; i < h->nBoards; i++) if (!strcmp(h->boards[i], board)) boardOk = true;
    if (!boardOk) return UI_E_BOARD;
  }
  if (!allowOlder && h->build < installed) return UI_E_OLDER;
  return UI_OK;
}

#endif  // NOMAD_UI_MANIFEST_H
