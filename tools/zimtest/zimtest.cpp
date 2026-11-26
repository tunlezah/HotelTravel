// zimtest: run Nomad's ZIM reader (firmware/JcorpNomadProject/NomadZimCore.h) on a PC, against
// small archives written here, under AddressSanitizer and UndefinedBehaviorSanitizer.
//
//   tools/zimtest/run.sh                 every case
//   tools/zimtest/run.sh --only NAME     one case (as its own process: a crash stops only it)
//   tools/zimtest/run.sh --list          the case names
//
// The core is compiled unchanged. Its card reads and big allocations go through nzim::hooks,
// which point here at an in-memory card and plain malloc. Clusters are zstd frames made of raw
// blocks, so no compressor is needed: the decoder still parses every frame and block header.
// ZIMTEST_CORE=path compiles against another copy of the header (run.sh's NOMAD_ZIM_CORE), so
// the same cases can be run on an older version to show what it did.

#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <algorithm>
#include <functional>
#include <initializer_list>
#include <new>
#include <string>
#include <vector>

#ifndef ZIMTEST_CORE
#define ZIMTEST_CORE "../../firmware/JcorpNomadProject/NomadZimCore.h"
#endif
#include ZIMTEST_CORE

using Bytes = std::vector<uint8_t>;

// ---------------------------------------------------------------- the card

struct Card { Bytes bytes; };
static size_t g_largestFree = (size_t)1 << 40;
static size_t g_bigAllocs = 0;
static bool cardRead(void *file, uint64_t off, uint8_t *buf, size_t n) {
  const Card *c = (const Card *)file;
  if (off > c->bytes.size() || n > c->bytes.size() - off) return false;
  if (n) memcpy(buf, c->bytes.data() + off, n);
  return true;
}
static void *bigAlloc(size_t n) { g_bigAllocs++; return n > g_largestFree ? nullptr : malloc(n); }
static void bigFree(void *p) { free(p); }
static size_t largestFree() { return g_largestFree; }

static void put16(Bytes &b, size_t at, uint16_t v) { b[at] = v; b[at + 1] = v >> 8; }
static void put32(Bytes &b, size_t at, uint32_t v) { for (int i = 0; i < 4; i++) b[at + i] = v >> (8 * i); }
static void put64(Bytes &b, size_t at, uint64_t v) { for (int i = 0; i < 8; i++) b[at + i] = v >> (8 * i); }
static void add32(Bytes &b, uint32_t v) { b.resize(b.size() + 4); put32(b, b.size() - 4, v); }
static void add64(Bytes &b, uint64_t v) { b.resize(b.size() + 8); put64(b, b.size() - 8, v); }
static Bytes str(const std::string &s) { return Bytes(s.begin(), s.end()); }

// ---------------------------------------------------------------- zstd frames, no compressor

// one zstd frame of raw blocks. withSize: single segment with a 4-byte content size (what
// zim_prepare.py's clusters look like); without: a window descriptor and no size (libzim's own
// clusters), which takes the streaming path in the core
static Bytes zstdRaw(const Bytes &d, bool withSize = true) {
  Bytes f = {0x28, 0xB5, 0x2F, 0xFD};
  if (withSize) { f.push_back(0xA0); f.resize(f.size() + 4); put32(f, 5, (uint32_t)d.size()); }
  else { f.push_back(0x00); f.push_back(0x58); }          // window 4 MB, no content size
  size_t at = 0;
  do {
    size_t n = std::min<size_t>(d.size() - at, 131072);
    bool last = at + n >= d.size();
    uint32_t h = (last ? 1 : 0) | ((uint32_t)n << 3);    // block type 0: raw
    f.push_back(h); f.push_back(h >> 8); f.push_back(h >> 16);
    f.insert(f.end(), d.begin() + at, d.begin() + at + n);
    at += n;
  } while (at < d.size());
  return f;
}

// a cluster's unpacked bytes: the offset table, then the blobs
static Bytes blobTable(const std::vector<Bytes> &blobs, int os = 4) {
  Bytes t;
  uint64_t at = (blobs.size() + 1) * os;
  auto put = [&](uint64_t v) { if (os == 8) add64(t, v); else add32(t, (uint32_t)v); };
  put(at);
  for (auto &b : blobs) { at += b.size(); put(at); }
  for (auto &b : blobs) t.insert(t.end(), b.begin(), b.end());
  return t;
}

// ---------------------------------------------------------------- a tiny ZIM writer

struct Entry {
  char ns; std::string url;
  uint16_t mime = 0;                 // index into the mime list
  int redirectTo = -1;               // index into the entry list (before sorting)
  uint32_t cluster = 0, blob = 0;
};
struct Cluster { uint8_t info; Bytes payload; };   // info: 1 raw, 5 zstd, +0x10 extended offsets

// header, mime list, dirents, URL pointer list, title pointer list, cluster pointers, clusters,
// checksum. Entries are written in URL order, as libzim does.
static Bytes writeZim(std::vector<Entry> es, const std::vector<Cluster> &cs,
                      const std::vector<std::string> &mimes, int mainEntry = -1) {
  std::vector<size_t> order(es.size());
  for (size_t i = 0; i < order.size(); i++) order[i] = i;
  std::sort(order.begin(), order.end(), [&](size_t a, size_t b) {
    if (es[a].ns != es[b].ns) return es[a].ns < es[b].ns;
    return es[a].url < es[b].url;
  });
  std::vector<uint32_t> rank(es.size());
  for (size_t i = 0; i < order.size(); i++) rank[order[i]] = (uint32_t)i;
  Bytes z(80, 0);
  put32(z, 0, 0x044D495A); put16(z, 4, 6); put16(z, 6, 1);
  const uint64_t mimeAt = z.size();
  for (auto &m : mimes) { z.insert(z.end(), m.begin(), m.end()); z.push_back(0); }
  z.push_back(0);
  std::vector<uint64_t> direntAt(es.size());
  for (size_t k = 0; k < order.size(); k++) {
    const Entry &e = es[order[k]];
    direntAt[k] = z.size();
    Bytes d(e.redirectTo >= 0 ? 12 : 16, 0);
    put16(d, 0, e.redirectTo >= 0 ? 0xFFFF : e.mime);
    d[3] = (uint8_t)e.ns;
    if (e.redirectTo >= 0) put32(d, 8, rank[e.redirectTo]);
    else { put32(d, 8, e.cluster); put32(d, 12, e.blob); }
    z.insert(z.end(), d.begin(), d.end());
    z.insert(z.end(), e.url.begin(), e.url.end()); z.push_back(0);
    z.push_back(0);                                         // empty title
  }
  const uint64_t urlPtr = z.size();
  for (auto a : direntAt) add64(z, a);
  const uint64_t titlePtr = z.size();
  for (size_t k = 0; k < order.size(); k++) add32(z, (uint32_t)k);
  const uint64_t clusterPtr = z.size();
  z.resize(z.size() + 8 * cs.size());
  for (size_t c = 0; c < cs.size(); c++) {
    put64(z, clusterPtr + 8 * c, z.size());
    z.push_back(cs[c].info);
    z.insert(z.end(), cs[c].payload.begin(), cs[c].payload.end());
  }
  const uint64_t checksum = z.size();
  z.resize(z.size() + 16, 0);
  put32(z, 24, (uint32_t)es.size()); put32(z, 28, (uint32_t)cs.size());
  put64(z, 32, urlPtr); put64(z, 40, titlePtr); put64(z, 48, clusterPtr); put64(z, 56, mimeAt);
  put32(z, 64, mainEntry >= 0 ? rank[mainEntry] : 0xFFFFFFFF); put32(z, 68, 0xFFFFFFFF);
  put64(z, 72, checksum);
  return z;
}

// an archive over one in-memory part (or several, split at `splits`)
struct Open {
  std::vector<Card> cards;
  nzim::Archive a;
  int r = 0;
  explicit Open(const Bytes &z, std::vector<size_t> splits = {}) {
    size_t at = 0;
    splits.push_back(z.size());
    cards.reserve(splits.size());
    for (size_t s : splits) { cards.push_back({Bytes(z.begin() + at, z.begin() + s)}); at = s; }
    for (auto &c : cards) a.parts.push_back({&c, c.bytes.size()});
    r = a.open();
  }
};

// ---------------------------------------------------------------- cases

static int g_pass = 0, g_fail = 0;
static void check(bool ok, const char *what, int line) {
  if (ok) { g_pass++; return; }
  g_fail++;
  printf("FAIL  line %d: %s\n", line, what);
}
#define T(expr) check((expr), #expr, __LINE__)

static std::string asString(const uint8_t *d, size_t n) { return std::string((const char *)d, n); }

// read blob b of cluster c through Clusters, unpin, and give back the bytes (or the error)
static int readBlob(nzim::Clusters &k, nzim::Archive &a, uint32_t c, uint32_t b, std::string *out = nullptr) {
  const uint8_t *data = nullptr; size_t len = 0; nzim::Clusters::Slot *slot = nullptr;
  int r = k.blob(a, c, b, data, len, slot);
  if (r == nzim::OK) {
    if (out) *out = asString(data, len);
    k.unpin(slot);
  }
  return r;
}

static const std::vector<std::string> MIMES = {"text/html", "text/css", "image/png", "application/pdf"};

static void goodPaths() {
  // a prepared cluster (known size: unpacked whole) with two blobs, a raw cluster with one, a
  // libzim-style streaming cluster, redirects and a main page
  Bytes css = str("body{color:red}"), page = str("<html><head><title>A</title></head><body>hi</body></html>");
  Bytes png = str("\x89PNG fake image bytes");
  Bytes big(3u << 20);
  for (size_t i = 0; i < big.size(); i++) big[i] = (uint8_t)(i * 7 + (i >> 9));
  std::vector<Cluster> cs = {
    {5, zstdRaw(blobTable({page, css}))},
    {1, blobTable({png})},
    {5, zstdRaw(blobTable({str("streamed one"), str("streamed two")}), false)},
    {5, zstdRaw(blobTable({str("small"), big}), false)},
    {0x15, zstdRaw(blobTable({str("ext a"), str("ext bb")}, 8))},
  };
  std::vector<Entry> es = {
    {'C', "A/Page.html", 0, -1, 0, 0}, {'C', "s/style.css", 1, -1, 0, 1}, {'C', "i/pic.png", 2, -1, 1, 0},
    {'C', "Old_Name", 0, 0}, {'C', "s/one", 0, -1, 2, 0}, {'C', "s/two", 0, -1, 2, 1},
    {'C', "big/blob", 0, -1, 3, 1}, {'C', "ext/b", 0, -1, 4, 1}, {'W', "mainPage", 0, 0},
  };
  es[3].redirectTo = 0; es[8].redirectTo = 0;
  Open o(writeZim(es, cs, MIMES, 0));
  T(o.r == nzim::OK);
  T(o.a.entryCount == es.size() && o.a.clusterCount == cs.size());
  nzim::Clusters k(4);
  std::string got;
  T(readBlob(k, o.a, 0, 0, &got) == nzim::OK && got == asString(page.data(), page.size()));
  T(readBlob(k, o.a, 0, 1, &got) == nzim::OK && got == "body{color:red}");
  T(readBlob(k, o.a, 2, 1, &got) == nzim::OK && got == "streamed two");   // streaming path
  T(readBlob(k, o.a, 2, 0, &got) == nzim::OK && got == "streamed one");   // same slot, already unpacked
  T(readBlob(k, o.a, 3, 1, &got) == nzim::OK && got.size() == big.size() && memcmp(got.data(), big.data(), big.size()) == 0);
  T(readBlob(k, o.a, 4, 1, &got) == nzim::OK && got == "ext bb");          // 8-byte offsets
  uint64_t off = 0, size = 0;
  T(o.a.rawBlob(1, 0, off, size) == nzim::OK && size == png.size());
  T(o.a.rawBlob(0, 0, off, size) == nzim::NOT_FOUND);                    // compressed: Clusters' job

  nzim::Answer ans = nzim::resolve(o.a, 3, "C/A/Page.html", "", "");
  T(ans.kind == nzim::Answer::PACKED && ans.mime == "text/html" && ans.entry.cluster == 0);
  ans = nzim::resolve(o.a, 3, "C/i/pic.png", "", "");
  T(ans.kind == nzim::Answer::RAW && ans.rawSize == png.size());
  ans = nzim::resolve(o.a, 3, "C/Old_Name", "", "?x=1");
  T(ans.kind == nzim::Answer::REDIRECT && ans.location == "/zimview/3/C/A/Page.html?x=1");
  ans = nzim::resolve(o.a, 3, "", "", "");
  T(ans.kind == nzim::Answer::REDIRECT && ans.location == "/zimview/3/C/A/Page.html");
  ans = nzim::resolve(o.a, 3, "C/nope", "", "");
  T(ans.kind == nzim::Answer::NOT_FOUND);
  ans = nzim::resolve(o.a, 3, "A/Page.html", "", "");                    // no namespace: found under C
  T(ans.kind == nzim::Answer::REDIRECT && ans.location == "/zimview/3/C/A/Page.html");

  // the same archive split in three parts (.zimaa ...), with reads that cross the joins
  Bytes z = writeZim(es, cs, MIMES, 0);
  Open split(z, {z.size() / 3, 2 * z.size() / 3});
  T(split.r == nzim::OK);
  nzim::Clusters k2(4);
  T(readBlob(k2, split.a, 3, 1, &got) == nzim::OK && got.size() == big.size());
  T(readBlob(k2, split.a, 0, 1, &got) == nzim::OK && got == "body{color:red}");

  // where zim-frame.js goes into a page
  const char *p1 = "<!doctype html><html><head><title>x</title>";
  T(nzim::frameScriptAt((const uint8_t *)p1, strlen(p1)) == strlen("<!doctype html><html><head>"));
  const char *p2 = "<html lang=en><body>";
  T(nzim::frameScriptAt((const uint8_t *)p2, strlen(p2)) == strlen("<html lang=en>"));
  const char *p3 = "<p>no tags</p>";
  T(nzim::frameScriptAt((const uint8_t *)p3, strlen(p3)) == 0);
}

// ---------------------------------------------------------------- crafted clusters (6.4 §7.1)

// an archive whose cluster 0 unpacks to `unpacked` (zstd, info 5 or 0x15 for 8-byte offsets,
// or 1/0x11 for an uncompressed cluster), plus one ordinary cluster after it
static Bytes oneCluster(const Bytes &unpacked, uint8_t info = 5, bool withSize = true) {
  Bytes payload = (info & 0x0F) == 5 ? zstdRaw(unpacked, withSize) : unpacked;
  std::vector<Cluster> cs = {{info, payload}, {5, zstdRaw(blobTable({str("ok")}))}};
  std::vector<Entry> es = {{'C', "a", 0, -1, 0, 0}, {'C', "b", 0, -1, 1, 0}};
  return writeZim(es, cs, MIMES);
}
static Bytes words(std::initializer_list<uint64_t> v, int os, size_t tail = 0) {
  Bytes b;
  for (uint64_t x : v) { if (os == 8) add64(b, x); else add32(b, (uint32_t)x); }
  b.resize(b.size() + tail, 'x');
  return b;
}
static int crafted(const Bytes &unpacked, uint32_t blob, uint8_t info = 5, std::string *out = nullptr) {
  Open o(oneCluster(unpacked, info));
  if (o.r != nzim::OK) return 100 + o.r;
  nzim::Clusters k(4);
  return readBlob(k, o.a, 0, blob, out);
}
static void showLen(const char *what, int r, const std::string &got) {
  if (r == nzim::OK) printf("      %s returned OK with %zu bytes\n", what, got.size());
}

// V1: os 4, first 0xFFFFFFF8, blob 0x20000000: the table read lands 2 GB past the buffer
static void v1() { std::string g; int r = crafted(words({0xFFFFFFF8u}, 4, 12), 0x20000000u, 5, &g); showLen("V1", r, g); T(r == nzim::BAD); }
// V2: offsets [8, 4000] in a cluster that unpacks to 18 bytes: 3992 bytes of whatever the
// buffer held before (another cluster, another archive) would go out
static void v2() { std::string g; int r = crafted(words({8, 4000}, 4, 10), 0, 5, &g); showLen("V2", r, g); T(r == nzim::BAD); }
// V3: blob 0xFFFFFFFF: b + 2 wraps to 1 in 32 bits
static void v3() { std::string g; int r = crafted(words({8, 12}, 4, 4), 0xFFFFFFFFu, 5, &g); showLen("V3", r, g); T(r == nzim::BAD); }
// V4: first 0x100 in a cluster that unpacks to 4 bytes: the rest of the table is unwritten buffer
static void v4() { std::string g; int r = crafted(words({0x100}, 4), 0, 5, &g); showLen("V4", r, g); T(r == nzim::BAD); }
// V5: an uncompressed cluster's end offset UINT64_MAX (1 + e wraps), and a table past the cluster
static void v5() {
  Open o(oneCluster(words({16, UINT64_MAX}, 8, 8), 0x11));
  uint64_t off = 0, size = 0;
  int r = o.a.rawBlob(0, 0, off, size);
  if (r == nzim::OK) printf("      V5 rawBlob returned OK with size %llu\n", (unsigned long long)size);
  T(r == nzim::BAD);
  Open o2(oneCluster(words({8, 10}, 4, 2), 0x01));
  T(o2.a.rawBlob(0, 1000, off, size) == nzim::BAD);            // the pair is past the cluster
  T(o2.a.rawBlob(0, 0, off, size) == nzim::OK && size == 2);   // and the real one still reads
}
// V6: a misaligned first offset, a first offset under two entries, a blob starting inside the
// table, offsets going down
static void v6() {
  T(crafted(words({6, 8}, 4, 4), 0) == nzim::BAD);
  T(crafted(words({4}, 4, 8), 0) == nzim::BAD);
  std::string g;
  int r = crafted(words({12, 4, 8}, 4, 4), 1, 5, &g); showLen("V6 st<first", r, g);
  T(r == nzim::BAD);
  T(crafted(words({12, 10, 8}, 4, 4), 0) == nzim::BAD);
  T(crafted(words({12, 13, 14}, 4, 2), 1, 5, &g) == nzim::OK && g == "x");   // a good one beside them
}
// V7: V1-V4 with 8-byte offsets
static void v7() {
  std::string g; int r;
  r = crafted(words({0xFFFFFFF0u}, 8, 16), 0x10000000u, 0x15, &g); showLen("V7.1", r, g); T(r == nzim::BAD);
  r = crafted(words({16, 4000}, 8, 10), 0, 0x15, &g); showLen("V7.2", r, g); T(r == nzim::BAD);
  r = crafted(words({16, 24}, 8, 8), 0xFFFFFFFFu, 0x15, &g); showLen("V7.3", r, g); T(r == nzim::BAD);
  r = crafted(words({0x100}, 8), 0, 0x15, &g); showLen("V7.4", r, g); T(r == nzim::BAD);
}
// V8: a frame that says it unpacks to 64 MB: refused before any buffer is placed, so the arena
// (and the other clusters in it) stay where they are
static void v8() {
  Bytes f = zstdRaw(words({8, 9}, 4, 1));
  put32(f, 5, 64u << 20);                                   // the declared size, a lie
  std::vector<Cluster> cs = {{5, f}, {5, zstdRaw(blobTable({str("ok")}))}};
  std::vector<Entry> es = {{'C', "a", 0, -1, 0, 0}, {'C', "b", 0, -1, 1, 0}};
  Open o(writeZim(es, cs, MIMES));
  g_largestFree = 8u << 20;                                 // about what an S3 has free
  nzim::Clusters k(4);
  T(k.claim());
  const size_t arena = k.arenaSize();
  std::string g;
  T(readBlob(k, o.a, 1, 0, &g) == nzim::OK && g == "ok");
  int r = readBlob(k, o.a, 0, 0);
  if (r != nzim::BAD) printf("      V8 returned %d, arena %zu -> %zu\n", r, arena, k.arenaSize());
  T(r == nzim::BAD);
  T(k.arenaSize() == arena);
  T(k.held() == 1);                                         // cluster 1 is still there
}
// V9: frameScriptAt on buffers exactly as long as the text, so ASan sees a read one past it
static void v9() {
  const char *tests[] = {"<head", "<html", "<!doctype", "<", "\xFF", ""};
  for (const char *t : tests) {
    size_t n = strlen(t);
    uint8_t *b = (uint8_t *)malloc(n ? n : 1);
    memcpy(b, t, n);
    T(nzim::frameScriptAt(b, n) == 0);
    free(b);
  }
  uint8_t *b = (uint8_t *)malloc(6);
  memcpy(b, "<head>", 6);
  T(nzim::frameScriptAt(b, 6) == 6);
  free(b);
}
// V12: a cluster of size 0, a cluster pointer past the archive, a dirent index past the end
static void v12() {
  Bytes z = oneCluster(words({8, 9}, 4, 1));
  const uint64_t cp = nzim::u64(z.data() + 48);
  Bytes zeroSize = z;
  put64(zeroSize, cp, nzim::u64(z.data() + cp + 8));       // cluster 0 starts where 1 does
  Open a(zeroSize);
  uint64_t off, size; uint8_t info;
  T(a.a.clusterExtent(0, off, size, info) == nzim::BAD);
  Bytes past = z;
  put64(past, cp, z.size() + 100);
  Open b(past);
  T(b.a.clusterExtent(0, off, size, info) == nzim::BAD);
  Open c(z);
  nzim::Dirent d;
  T(c.a.direntByIndex(c.a.entryCount, d) == nzim::BAD);
  T(c.a.direntByIndex(c.a.entryCount - 1, d) == nzim::OK);
}

// V10: the manifest parser, on text in a buffer exactly its length (no NUL after it), so ASan
// sees any read past the end
static std::vector<std::string> parts(const std::string &text, int idx) {
  char *b = (char *)malloc(text.size() ? text.size() : 1);
  memcpy(b, text.data(), text.size());
  std::vector<std::string> r = nzim::manifestParts(b, text.size(), idx);
  free(b);
  return r;
}
static void v10() {
  // what the card tools write (JSON.stringify(..., null, 2)), two archives, one split
  const std::string good =
    "{\n  \"version\": 2,\n  \"archives\": [\n    {\n      \"idx\": 0,\n      \"id\": \"wiki\",\n"
    "      \"parts\": [\n        {\n          \"path\": \"/Archive/wiki.zimaa\",\n          \"size\": 4000000000\n        },\n"
    "        {\n          \"path\": \"/Archive/wiki.zimab\",\n          \"size\": 12\n        }\n      ]\n    },\n"
    "    {\n      \"idx\": 1,\n      \"parts\": [ { \"path\": \"/Archive/a]\\\"b.zim\", \"size\": 1 } ]\n    }\n  ]\n}\n";
  std::vector<std::string> p0 = parts(good, 0), p1 = parts(good, 1);
  T(p0.size() == 2 && p0[0] == "/Archive/wiki.zimaa" && p0[1] == "/Archive/wiki.zimab");
  T(p1.size() == 1 && p1[0] == "/Archive/a]\"b.zim");                   // a ] and a quote inside a name
  T(parts(good, 2).empty());
  T(parts("{\"archives\":[{\"idx\":0,\"parts\":[{\"path\":\"/Archive/\\u00e9.zim\"}]}]}", 0)[0] == "/Archive/\xc3\xa9.zim");
  // every prefix of the good text: a power cut at any byte gives no parts or the right ones,
  // and never a read past the end
  bool prefixesOk = true;
  for (size_t n = 0; n < good.size(); n++) {
    std::vector<std::string> q = parts(good.substr(0, n), 0);
    if (!q.empty() && q != p0) prefixesOk = false;
  }
  T(prefixesOk);
  const char *bad[] = {
    "{\"archives\":[{\"idx\"",                                                  // cut after "idx"
    "{\"archives\":[{\"idx\" 0,\"parts\":[{\"path\":\"/Archive/x.zim\"}]}]}",       // no colon
    "{\"archives\":[{\"idx\":\"x\",\"parts\":[{\"path\":\"/Archive/x.zim\"}]}]}",   // not a number
    "{\"archives\":[{\"idx\":0.5,\"parts\":[{\"path\":\"/Archive/x.zim\"}]}]}",     // not a whole number
    "{\"archives\":[{\"idx\":0,\"parts\":[{\"path\":\"/Archive/x\\u0000/../config/settings.json\"}]}]}",
    "{\"archives\":[{\"idx\":0,\"name\":\"a\"},{\"idx\":1,\"parts\":[{\"path\":\"/Archive/b.zim\"}]}]}",  // the next archive's parts
    "{\"archives\":[{\"idx\":0,\"parts\":[{\"path\":5}]}]}",                         // not a string
    "{\"archives\":[{\"idx\":0,\"parts\":[{\"path\":\"\"}]}]}",                     // empty
    "{\"archives\":[{\"idx\":0,\"parts\":[{\"path\":\"/Archive/x.zim\"},{\"path\":\"/Arch",   // cut in a path
    "{\"archives\":[{\"idx\":0,\"parts\":[{\"path\":\"/Archive/x.zim\"}",           // cut before the ]
    "{\"archives\":[{\"idx\":0,\"parts\":[{\"path\":\"/Archive/x\\u12\"}]}]}",      // a broken escape
    "{\"idx\":0,\"parts\":[{\"path\":\"/Archive/x.zim\"}]}",                         // no "archives"
  };
  for (const char *b : bad) {
    std::vector<std::string> q = parts(b, 0);
    if (!q.empty()) printf("      V10 gave %zu part(s) for: %s\n", q.size(), b);
    T(q.empty());
  }
  std::string many = "{\"archives\":[{\"idx\":0,\"parts\":[";
  for (int i = 0; i < 65; i++) many += std::string(i ? "," : "") + "{\"path\":\"/Archive/x.zim" + (char)('a' + i / 26) + (char)('a' + i % 26) + "\"}";
  T(parts(many + "]}]}", 0).empty());                                       // 65 parts
  T(parts("{\"archives\":[{\"idx\":0,\"parts\":[{\"path\":\"/Archive/" + std::string(300, 'a') + ".zim\"}]}]}", 0).empty());
  T(parts("{\"archives\":[{\"idx\":0,\"parts\":[{\"path\":\"/Archive/" + std::string(240, 'a') + ".zim\"}]}]}", 0).size() == 1);
}

// V11: mime strings from the archive, made safe for a header and classified
static void v11() {
  using nzim::cleanMime; using nzim::mimeKind;
  const std::string OCT = "application/octet-stream";
  T(cleanMime("TEXT/HTML") == "text/html" && mimeKind(cleanMime("TEXT/HTML")) == nzim::MK_PAGE);
  T(cleanMime("text/html; charset=UTF-8") == "text/html; charset=UTF-8");    // parameters keep their case
  T(mimeKind(cleanMime("text/html; charset=UTF-8")) == nzim::MK_PAGE);
  T(mimeKind(cleanMime(" Application/XHTML+xml ;q=1")) == nzim::MK_PAGE);
  T(cleanMime("text/html\r\nSet-Cookie: a=b") == OCT && mimeKind(cleanMime("text/html\r\nSet-Cookie: a=b")) == nzim::MK_OTHER);
  T(cleanMime("text/html\nRefresh: 0") == OCT);
  T(cleanMime(std::string(200, 'a').c_str()) == OCT);
  T(cleanMime(("text/" + std::string(122, 'a')).c_str()).size() == 127);   // 127: kept
  T(cleanMime(("text/" + std::string(123, 'a')).c_str()) == OCT);           // 128: not
  T(cleanMime("text/h\xe9ml") == OCT);                                     // non-ASCII
  T(cleanMime("texthtml") == OCT && cleanMime("") == OCT && cleanMime(nullptr) == OCT);
  T(cleanMime("text;/html") == OCT);                                       // the '/' must be in the type
  T(mimeKind(cleanMime("image/svg+xml")) == nzim::MK_DOC);
  T(mimeKind(cleanMime("application/pdf")) == nzim::MK_PDF);
  T(mimeKind(cleanMime("image/png")) == nzim::MK_OTHER);
  T(mimeKind(cleanMime("text/htmlx")) == nzim::MK_OTHER);
  // and through resolve(): what reaches the header is the cleaned one
  std::vector<std::string> mimes = {"text/html\r\nSet-Cookie: x=1", "TEXT/HTML"};
  std::vector<Cluster> cs = {{5, zstdRaw(blobTable({str("<html>"), str("<p>")}))}};
  std::vector<Entry> es = {{'C', "evil", 0, -1, 0, 0}, {'C', "loud", 1, -1, 0, 1}};
  Open o(writeZim(es, cs, mimes));
  T(nzim::resolve(o.a, 0, "C/evil", "", "").mime == OCT);
  nzim::Answer a = nzim::resolve(o.a, 0, "C/loud", "", "");
  T(a.mime == "text/html" && mimeKind(a.mime) == nzim::MK_PAGE);
}

// V13: an oversize cluster on a unit with 2 MB free: refused without giving up the arena
static void v13() {
  Bytes f = zstdRaw(words({8, 9}, 4, 1));
  put32(f, 5, 9u << 20);                                    // says 9 MB (under the 32 MB cap)
  std::vector<Cluster> cs = {{5, f}, {5, zstdRaw(blobTable({str("ok")}))}};
  std::vector<Entry> es = {{'C', "a", 0, -1, 0, 0}, {'C', "b", 0, -1, 1, 0}};
  Open o(writeZim(es, cs, MIMES));
  nzim::Clusters k(4);
  T(k.claim());
  const size_t arena = k.arenaSize();
  g_largestFree = 2u << 20;
  std::string g;
  T(readBlob(k, o.a, 1, 0, &g) == nzim::OK && g == "ok");
  int r = readBlob(k, o.a, 0, 0);
  if (k.arenaSize() != arena) printf("      V13 returned %d, arena %zu -> %zu\n", r, arena, k.arenaSize());
  T(r == nzim::TOO_BIG);
  T(k.arenaSize() == arena && k.held() == 1);
  // and when the arena is gone (a cluster that really needed it), reclaim() takes it back
  g_largestFree = (size_t)1 << 40;
  T(k.release(true) && k.arenaSize() == 0);
  T(k.reclaim() && k.arenaSize() == arena);
}

// V14: an archive closed while a response still sends from one of its slots, and a new
// Archive made at the same address: the old slot must never be found for it, and goes away
// at its last unpin
static void v14() {
  std::vector<Cluster> one = {{5, zstdRaw(blobTable({str("old bytes")}))}};
  std::vector<Cluster> two = {{5, zstdRaw(blobTable({str("new bytes")}))}};
  std::vector<Entry> es = {{'C', "a", 0, -1, 0, 0}};
  Open first(writeZim(es, one, MIMES)), second(writeZim(es, two, MIMES));
  nzim::Clusters k(4);
  alignas(nzim::Archive) unsigned char room[sizeof(nzim::Archive)];
  nzim::Archive *a = new (room) nzim::Archive();
  a->parts = first.a.parts;
  T(a->open() == nzim::OK);
  const uint8_t *data = nullptr; size_t len = 0; nzim::Clusters::Slot *pinned = nullptr;
  T(k.blob(*a, 0, 0, data, len, pinned) == nzim::OK && asString(data, len) == "old bytes");
  k.forget(a);                                              // the archive closes mid-send
  T(k.held() == 1 && k.orphans == 1);
  T(asString(data, len) == "old bytes");                    // the response can still finish
  a->~Archive();
  nzim::Archive *b = new (room) nzim::Archive();            // the same address, other content
  b->parts = second.a.parts;
  T(b->open() == nzim::OK && b == a);
  std::string g;
  T(readBlob(k, *b, 0, 0, &g) == nzim::OK && g == "new bytes");   // not the orphan's
  T(k.held() == 2);
  T(k.slotIndex(pinned) >= 0 && k.slotAt(k.slotIndex(pinned)) == pinned);
  k.unpin(pinned);                                          // its last byte is out
  T(k.held() == 1);
  b->~Archive();
}

// --mutate N [SEED]: random byte, word and length damage to small archives, every entry point on
// each. Deterministic for a seed. Nothing may crash, hang or trip a sanitizer
static uint64_t g_rng = 0;
static uint32_t rnd() { g_rng ^= g_rng << 13; g_rng ^= g_rng >> 7; g_rng ^= g_rng << 17; return (uint32_t)(g_rng >> 11); }
static void fuzz(long n, uint64_t seed) {
  g_rng = seed * 0x9E3779B97F4A7C15ull + 1;
  g_largestFree = 8u << 20;                                 // as on the device: no huge buffers
  std::vector<Bytes> bases;
  {
    std::vector<Cluster> cs = {
      {5, zstdRaw(blobTable({str("<html><head><title>A</title></head><body>hi</body></html>"), str("body{}")}))},
      {1, blobTable({str("raw bytes"), str("more")})},
      {5, zstdRaw(blobTable({str("streamed one"), str("streamed two")}), false)},
      {0x15, zstdRaw(blobTable({str("ext a"), str("ext bb")}, 8))},
      {0x11, blobTable({str("raw ext")}, 8)},
    };
    std::vector<Entry> es = {
      {'C', "A/Page.html", 0, -1, 0, 0}, {'C', "s/style.css", 1, -1, 0, 1}, {'C', "i/raw", 2, -1, 1, 1},
      {'C', "Old", 0, 0}, {'C', "s/one", 0, -1, 2, 0}, {'C', "x/e", 3, -1, 3, 1}, {'C', "x/r", 2, -1, 4, 0},
      {'W', "mainPage", 0, 0},
    };
    es[3].redirectTo = 0; es[7].redirectTo = 0;
    bases.push_back(writeZim(es, cs, MIMES, 0));
    bases.push_back(oneCluster(words({8, 12, 16}, 4, 8)));
    bases.push_back(oneCluster(words({16, 24, 32}, 8, 16), 0x15));
  }
  const std::string manifest = "{\"archives\":[{\"idx\":0,\"parts\":[{\"path\":\"/Archive/a.zimaa\"},{\"path\":\"/Archive/a.zimab\"}]}]}";
  nzim::Clusters k(6);
  long blobs = 0, oks = 0;
  for (long it = 0; it < n; it++) {
    Bytes z = bases[rnd() % bases.size()];
    const int edits = 1 + rnd() % 4;
    for (int e = 0; e < edits; e++) {
      const uint32_t kind = rnd() % 10;
      size_t at = rnd() % z.size();
      if (kind < 2) at = rnd() % 80;                        // the header
      if (kind < 5) z[at] ^= (uint8_t)(1u << (rnd() % 8));
      else if (kind < 8 && at + 4 <= z.size()) {
        static const uint32_t magic[] = {0, 1, 0xFFFFFFFF, 0x7FFFFFFF, 0x80000000, 8, 16, 0xFFFFFFF8};
        put32(z, at, rnd() % 2 ? magic[rnd() % 8] : rnd());
      } else if (kind == 8) z.resize(at + 1);               // cut short
      else z.insert(z.begin() + at, (uint8_t)rnd());        // a byte too many
    }
    Open o(z);
    if (o.r == nzim::OK) {
      for (const char *u : {"C/A/Page.html", "C/Old", ""}) nzim::resolve(o.a, 0, u, "", "");
      const uint32_t entries = o.a.entryCount < 32 ? o.a.entryCount : 32;
      for (uint32_t i = 0; i < entries; i++) {
        nzim::Dirent d;
        if (o.a.direntByIndex(i, d) != nzim::OK || d.redirect) continue;
        uint64_t off, size;
        o.a.rawBlob(d.cluster, d.blob, off, size);
        const uint8_t *data = nullptr; size_t len = 0; nzim::Clusters::Slot *slot = nullptr;
        blobs++;
        if (k.blob(o.a, d.cluster, d.blob, data, len, slot) == nzim::OK) {
          oks++;
          volatile uint8_t sum = 0;
          for (size_t j = 0; j < len; j++) sum ^= data[j];   // every byte claimed must be readable
          nzim::frameScriptAt(data, len);
          k.unpin(slot);
        }
        nzim::cleanMime(o.a.mimeOf(d));
      }
    }
    k.forget(&o.a);
    std::string m = manifest;
    for (int e = 0; e < 3; e++) m[rnd() % m.size()] = (char)rnd();
    if (rnd() % 4 == 0) m.resize(rnd() % m.size());
    char *mb = (char *)malloc(m.size() ? m.size() : 1);
    memcpy(mb, m.data(), m.size());
    nzim::manifestParts(mb, m.size(), 0);
    free(mb);
  }
  T(k.held() == 0);
  printf("mutate: %ld archives, %ld blob reads (%ld OK), seed %llu\n", n, blobs, oks, (unsigned long long)seed);
}

// --write-vectors DIR: the crafted archives as files, for the on-device test (6.4 §7.2 step 5).
// Copy DIR/Archive/* to the card's /Archive and DIR/manifest.json to
// /Archive/.nomad-zim/manifest.json; each archive's entry C/a is the crafted blob.
// manifest-truncated.json is the same list cut off after an "idx" (the old parser's crash).
static int writeVectors(const char *dir) {
  struct V { const char *name; Bytes zim; };
  Bytes v8 = zstdRaw(words({8, 9}, 4, 1));
  put32(v8, 5, 64u << 20);
  std::vector<V> vs = {
    {"v1-huge-blob-index", oneCluster(words({0xFFFFFFF8u}, 4, 12))},
    {"v2-stale-bytes", oneCluster(words({8, 4000}, 4, 10))},
    {"v4-table-past-data", oneCluster(words({0x100}, 4))},
    {"v5-raw-wrap", oneCluster(words({16, UINT64_MAX}, 8, 8), 0x11)},
    {"v6-blob-in-table", oneCluster(words({12, 4, 8}, 4, 4))},
    {"v7-ext-huge-index", oneCluster(words({0xFFFFFFF0u}, 8, 16), 0x15)},
    {"v8-64mb-frame", writeZim({{'C', "a", 0, -1, 0, 0}}, {{5, v8}}, MIMES)},
  };
  // V1/V3/V7 need a blob index no dirent of the archive itself would name: point C/a at it
  auto setBlob = [](Bytes &z, uint32_t blob) {
    const uint64_t urlPtr = nzim::u64(z.data() + 32);
    const uint64_t first = nzim::u64(z.data() + urlPtr);   // C/a sorts first
    put32(z, first + 12, blob);
  };
  setBlob(vs[0].zim, 0x20000000u);
  setBlob(vs[5].zim, 0x10000000u);
  setBlob(vs[4].zim, 1);
  std::string manifest = "{\n  \"version\": 2,\n  \"archives\": [\n";
  for (size_t i = 0; i < vs.size(); i++) {
    std::string path = std::string(dir) + "/Archive/" + vs[i].name + ".zim";
    FILE *f = fopen(path.c_str(), "wb");
    if (!f) { printf("can't write %s (make %s/Archive first)\n", path.c_str(), dir); return 1; }
    fwrite(vs[i].zim.data(), 1, vs[i].zim.size(), f);
    fclose(f);
    // what the reader makes of its C/a, so the device can be compared with it
    Open o(vs[i].zim);
    nzim::Answer a = nzim::resolve(o.a, (int)i, "C/a", "", "");
    int r = a.kind == nzim::Answer::RAW ? o.a.rawBlob(a.entry.cluster, a.entry.blob, a.rawOff, a.rawSize) : 0;
    if (a.kind == nzim::Answer::PACKED) { nzim::Clusters k(4); r = readBlob(k, o.a, a.entry.cluster, a.entry.blob); }
    printf("  %-22s /zimview/%zu/C/a -> %s (%d)\n", vs[i].name, i,
           r == nzim::OK ? "SERVED (unexpected)" : "refused", r);
    if (r == nzim::OK) return 1;
    manifest += std::string(i ? ",\n" : "") + "    {\n      \"idx\": " + std::to_string(i) + ",\n      \"id\": \"" + vs[i].name +
                "\",\n      \"parts\": [ { \"path\": \"/Archive/" + vs[i].name + ".zim\", \"size\": " +
                std::to_string(vs[i].zim.size()) + " } ]\n    }";
  }
  manifest += "\n  ]\n}\n";
  const std::string cut = manifest.substr(0, manifest.find("\"idx\"") + 5);
  for (auto out : {std::make_pair(std::string("/manifest.json"), manifest), std::make_pair(std::string("/manifest-truncated.json"), cut)}) {
    FILE *f = fopen((std::string(dir) + out.first).c_str(), "wb");
    if (!f) return 1;
    fwrite(out.second.data(), 1, out.second.size(), f);
    fclose(f);
  }
  printf("wrote %zu archives, manifest.json and manifest-truncated.json in %s\n", vs.size(), dir);
  return 0;
}

struct Case { const char *name; std::function<void()> run; };
static std::vector<Case> cases() {
  return {
    {"good", goodPaths},
    {"V1", v1}, {"V2", v2}, {"V3", v3}, {"V4", v4}, {"V5", v5}, {"V6", v6},
    {"V7", v7}, {"V8", v8}, {"V9", v9}, {"V10", v10}, {"V11", v11}, {"V12", v12}, {"V13", v13}, {"V14", v14},
  };
}

int main(int argc, char **argv) {
  nzim::hooks.read = cardRead;
  nzim::hooks.bigAlloc = bigAlloc;
  nzim::hooks.bigFree = bigFree;
  nzim::hooks.largestFree = largestFree;
  const char *only = nullptr;
  for (int i = 1; i < argc; i++) {
    if (!strcmp(argv[i], "--only") && i + 1 < argc) only = argv[++i];
    else if (!strcmp(argv[i], "--list")) { for (auto &c : cases()) printf("%s\n", c.name); return 0; }
    else if (!strcmp(argv[i], "--write-vectors") && i + 1 < argc) return writeVectors(argv[++i]);
    else if (!strcmp(argv[i], "--mutate") && i + 1 < argc) {
      const long n = atol(argv[++i]);
      const uint64_t seed = i + 1 < argc ? strtoull(argv[++i], nullptr, 10) : 1;
      fuzz(n, seed);
      printf("%d passed, %d failed\n", g_pass, g_fail);
      return g_fail ? 1 : 0;
    }
  }
  for (auto &c : cases()) {
    if (only && strcmp(only, c.name)) continue;
    g_largestFree = (size_t)1 << 40;
    c.run();
  }
  printf("%d passed, %d failed\n", g_pass, g_fail);
  return g_fail ? 1 : 0;
}
