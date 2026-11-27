// casttest - NomadCastCore.h on a PC (docs/play-on-tv.md): the Cast channel's framing against
// Google's protobuf library (vectors.txt), the JSON writer and reader, the messages, the status
// rules, .srt to WebVTT, and the Session against a scripted Default Media Receiver in memory.
//
//   casttest vectors.txt
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <deque>
#include <fstream>
#include <functional>
#include <sstream>
#include <string>
#include <vector>

#include "../../firmware/JcorpNomadProject/NomadCastCore.h"

using namespace nomadcast;

// What a receiver's messages cost, counted. memAlloc's memory (PSRAM on the device) through
// counting hooks main() installs, which can also be told to fail; the ordinary heap (internal
// RAM first on the device, for anything under 4 KB) through operator new.
static long g_memAllocs = 0, g_memLive = 0, g_memPeak = 0, g_memFailAfter = -1;
static long g_heapAllocs = 0;
static const size_t kHead = 16;   // keeps malloc's alignment
static void *countAlloc(size_t n) {
  if (g_memFailAfter == 0) return nullptr;
  if (g_memFailAfter > 0) g_memFailAfter--;
  char *p = (char *)malloc(n + kHead);
  if (!p) return nullptr;
  memcpy(p, &n, sizeof(n));
  g_memAllocs++;
  g_memLive += (long)n;
  if (g_memLive > g_memPeak) g_memPeak = g_memLive;
  return p + kHead;
}
static void countFree(void *q) {
  if (!q) return;
  char *p = (char *)q - kHead;
  size_t n;
  memcpy(&n, p, sizeof(n));
  g_memLive -= (long)n;
  free(p);
}
void *operator new(size_t n) {
  g_heapAllocs++;
  if (void *p = malloc(n ? n : 1)) return p;
  throw std::bad_alloc();
}
void operator delete(void *p) noexcept { free(p); }
void operator delete(void *p, size_t) noexcept { free(p); }

static int g_pass = 0, g_fail = 0;
static void check(bool ok, const char *what, int line) {
  if (ok) { g_pass++; return; }
  g_fail++;
  printf("FAIL  line %d: %s\n", line, what);
}
#define T(expr) check((expr), #expr, __LINE__)

static std::string unhex(const std::string &h) {
  std::string o;
  for (size_t i = 0; i + 1 < h.size(); i += 2) o += (char)strtol(h.substr(i, 2).c_str(), nullptr, 16);
  return o;
}

// decode one frame (with its length) from a std::string, through an exactly sized buffer so
// ASan sees any read past the end
static bool decodeFrame(const std::string &f, Message &m) {
  Framer fr;
  std::vector<uint8_t> b(f.begin(), f.end());
  uint8_t *p = new uint8_t[b.size() ? b.size() : 1];
  if (!b.empty()) memcpy(p, b.data(), b.size());
  fr.feed(p, b.size());
  delete[] p;
  return fr.next(m) == 1;
}

// ---------------------------------------------------------------- framing

static void testVectors(const char *path) {
  std::ifstream in(path);
  T(in.good());
  std::string line;
  int n = 0;
  while (std::getline(in, line)) {
    if (line.empty()) continue;
    std::vector<std::string> f;
    std::stringstream ss(line);
    std::string part;
    while (std::getline(ss, part, '\t')) f.push_back(part);
    T(f.size() == 5);
    if (f.size() != 5) continue;
    Message m;
    m.src = f[0]; m.dst = f[1]; m.ns = f[2]; m.payload = unhex(f[3]);
    const std::string want = unhex(f[4]);
    const std::string got = encode(m);
    check(got == want, ("encode matches protobuf: " + f[2]).c_str(), __LINE__);
    Message back;
    T(decodeFrame(want, back));
    T(back.src == m.src && back.dst == m.dst && back.ns == m.ns && back.payload == m.payload && !back.binary);
    n++;
  }
  T(n >= 7);
}

static void testDecoder() {
  Message m;
  m.src = "a"; m.dst = "b"; m.ns = NS_MEDIA; m.payload = "{}";
  const std::string f = encode(m);
  const std::string body = f.substr(4);
  Message out;
  // every truncation of the body fails or, where it ends between fields, lacks something
  for (size_t cut = 0; cut < body.size(); cut++) {
    std::vector<uint8_t> b(body.begin(), body.begin() + cut);
    uint8_t *p = new uint8_t[cut ? cut : 1];
    if (cut) memcpy(p, b.data(), cut);
    const bool ok = decode(p, cut, out);
    delete[] p;
    if (ok) T(out.payload != "{}" || out.ns != NS_MEDIA);
  }
  // unknown fields of every wire type are skipped
  std::string extra = body;
  putVarint(extra, (9u << 3) | 0); putVarint(extra, 300);
  putVarint(extra, (10u << 3) | 1); extra.append(8, 'x');
  putVarint(extra, (11u << 3) | 5); extra.append(4, 'y');
  putBytes(extra, 12, "zz");
  T(decode((const uint8_t *)extra.data(), extra.size(), out) && out.payload == "{}" && out.ns == NS_MEDIA);
  // groups and field 0 are refused
  std::string grp = body; putVarint(grp, (13u << 3) | 3);
  T(!decode((const uint8_t *)grp.data(), grp.size(), out));
  std::string zero = body; putVarint(zero, 0); putVarint(zero, 1);
  T(!decode((const uint8_t *)zero.data(), zero.size(), out));
  // a length past the end, and a varint that never ends
  std::string past = body; putVarint(past, (12u << 3) | 2); putVarint(past, 50); past += "short";
  T(!decode((const uint8_t *)past.data(), past.size(), out));
  std::string forever = body; forever.append(11, (char)0x80);
  T(!decode((const uint8_t *)forever.data(), forever.size(), out));
  // no namespace: not a message
  std::string nons; putBytes(nons, 2, "a"); putBytes(nons, 6, "{}");
  T(!decode((const uint8_t *)nons.data(), nons.size(), out));
  // binary payloads are marked
  Message bin = m; bin.binary = true; bin.payload = std::string("\x00\x01\x02", 3);
  T(decodeFrame(encode(bin), out) && out.binary && out.payload == bin.payload);
}

static void testFramer() {
  Message a, b;
  a.src = "s"; a.dst = "d"; a.ns = NS_HEARTBEAT; a.payload = "{\"type\":\"PING\"}";
  b = a;
  b.payload = "{\"x\":\"" + std::string(MAX_FRAME - 200, 'q') + "\"}";   // big, but under the limit
  const std::string both = encode(a) + encode(b);
  Framer fr;
  Message m;
  int got = 0;
  for (size_t i = 0; i < both.size(); i++) {   // a byte at a time
    fr.feed((const uint8_t *)both.data() + i, 1);
    int r;
    while ((r = fr.next(m)) == 1) { got++; T(m.ns == NS_HEARTBEAT); }
    T(r == 0);
  }
  T(got == 2 && m.payload == b.payload);
  Framer whole;
  whole.feed((const uint8_t *)both.data(), both.size());
  T(whole.next(m) == 1 && m.payload == a.payload);
  T(whole.next(m) == 1 && m.payload == b.payload);
  T(whole.next(m) == 0);
  // a length over 64 KB (the Cast channel's own limit) breaks the channel for good
  Framer big;
  const uint8_t huge[4] = {0x00, 0x01, 0x00, 0x01};
  big.feed(huge, 4);
  T(big.next(m) == -1 && big.broken());
  const std::string fine = encode(a);
  big.feed((const uint8_t *)fine.data(), fine.size());
  T(big.next(m) == -1);
  // over MAX_FRAME but within 64 KB: dropped as it comes, never held, and the channel goes on
  Message tooLong = a;
  tooLong.payload = "{\"x\":\"" + std::string(40000, 'q') + "\"}";
  const std::string three = encode(a) + encode(tooLong) + encode(b) + encode(a);
  for (int split : {1, 7, 512, 70000}) {   // a byte at a time, odd pieces, socket-sized, all at once
    Framer sk;
    int msgs = 0;
    size_t most = 0;
    for (size_t i = 0; i < three.size(); i += split) {
      const size_t n = three.size() - i < (size_t)split ? three.size() - i : (size_t)split;
      sk.feed((const uint8_t *)three.data() + i, n);
      most = sk.held() > most ? sk.held() : most;
      int r;
      while ((r = sk.next(m)) == 1) {
        msgs++;
        T(m.payload == (msgs == 2 ? b.payload : a.payload));
      }
      T(r == 0);
    }
    T(msgs == 3 && sk.skipped() == 1 && sk.lastSkipped() == encode(tooLong).size() - 4);
    // never more than one message's worth held (plus a piece of the next), however it arrived
    if (split < 70000) T(most <= 2 * (MAX_FRAME + 4 + (size_t)split));
  }
  // exactly at the limit is read; one byte more is dropped
  Message edge = a;
  size_t fill = MAX_FRAME - 100;
  for (;;) {   // the payload's length is a varint: find the fill that makes the body MAX_FRAME exactly
    edge.payload = "{\"x\":\"" + std::string(fill, 'q') + "\"}";
    const size_t body = encode(edge).size() - 4;
    if (body == MAX_FRAME) break;
    fill += MAX_FRAME - body;
  }
  T(encode(edge).size() == 4 + MAX_FRAME && decodeFrame(encode(edge), m) && m.payload == edge.payload);
  edge.payload += " ";
  Framer over;
  over.feed((const uint8_t *)encode(edge).data(), encode(edge).size());
  T(over.next(m) == 0 && over.skipped() == 1 && !over.broken());
  Framer zero;
  const uint8_t z[4] = {0, 0, 0, 0};
  zero.feed(z, 4);
  T(zero.next(m) == -1);
  // a frame whose message doesn't decode breaks it too
  Framer bad;
  const uint8_t junk[6] = {0, 0, 0, 2, 0x1b, 0x00};   // wire type 3
  bad.feed(junk, 6);
  T(bad.next(m) == -1);
}

// ---------------------------------------------------------------- JSON

static std::string js(const std::string &s) { std::string o; jsonStr(o, s); return o; }
static std::string jn(double v) { std::string o; jsonNum(o, v); return o; }

static void testJsonOut() {
  T(js("plain") == "\"plain\"");
  T(js("a\"b\\c") == "\"a\\\"b\\\\c\"");
  T(js("l1\nl2\r\t") == "\"l1\\nl2\\r\\t\"");
  T(js(std::string("\x01\x1f", 2)) == "\"\\u0001\\u001f\"");
  T(js("caf\xc3\xa9 \xe4\xb8\xad \xf0\x9f\x8e\xac") == "\"caf\xc3\xa9 \xe4\xb8\xad \xf0\x9f\x8e\xac\"");
  T(js("bad \xe9 byte") == "\"bad \xef\xbf\xbd byte\"");             // Latin-1 é: not UTF-8
  T(js("\xc0\xaf") == "\"\xef\xbf\xbd\xef\xbf\xbd\"");                 // overlong /
  T(js("\xed\xa0\x80") == "\"\xef\xbf\xbd\xef\xbf\xbd\xef\xbf\xbd\"");   // a surrogate, encoded
  T(js("\xf4\x90\x80\x80") == "\"\xef\xbf\xbd\xef\xbf\xbd\xef\xbf\xbd\xef\xbf\xbd\"");   // past U+10FFFF
  T(js("cut \xe4\xb8") == "\"cut \xef\xbf\xbd\xef\xbf\xbd\"");
  T(jn(0) == "0" && jn(12) == "12" && jn(12.5) == "12.5" && jn(1.0 / 3) == "0.333" && jn(-0.0001) == "0");
  T(jn(5400.25) == "5400.25" && jn(-3) == "-3");
  volatile double big = 1e308;
  T(jn(big * 10) == "0");                                  // infinity
  T(jn(1e301) == "1000000000000000" && jn(-1e301) == "-1000000000000000");
  // whatever jsonStr writes, the reader takes back
  const char *samples[] = {"x", "\"q\"", "a\\b", "\n\t", "caf\xc3\xa9", "\xe9\xff", "\xf0\x9f\x8e\xac end"};
  for (const char *s : samples) {
    Json j;
    T(parseJson(js(s), j) && j.t == Json::STR);
  }
}

static void testJsonIn() {
  Json j;
  T(parseJson("{\"a\":1,\"b\":[true,false,null],\"c\":{\"d\":\"e\"},\"n\":-2.5e1}", j));
  T(j.t == Json::OBJ && j.num("a") == 1 && j.get("b")->a.size() == 3 && j.get("b")->a[0].b && j.get("b")->a[2].t == Json::NUL);
  T(j.get("c")->str("d") == "e" && j.num("n") == -25);
  T(j.str("missing", "dflt") == "dflt" && j.num("missing", 7) == 7 && !j.has("missing"));
  T(j.str("a", "notastring") == "notastring");
  T(parseJson("  [ ] ", j) && j.t == Json::ARR && j.a.empty());
  T(parseJson("{}", j) && j.t == Json::OBJ);
  T(parseJson("\"\\u00e9\\n\\/\"", j) && j.s == "\xc3\xa9\n/");
  T(parseJson("\"\\ud83c\\udfac\"", j) && j.s == "\xf0\x9f\x8e\xac");
  T(parseJson("\"\\ud83c\"", j) && j.s == "\xef\xbf\xbd");               // a lone high half
  T(parseJson("\"\\udfac\"", j) && j.s == "\xef\xbf\xbd");               // a lone low half
  T(parseJson("\"\\ud83cx\"", j) && j.s == "\xef\xbf\xbdx");
  T(parseJson("\"\\ud83c\\u0041\"", j) && j.s == "\xef\xbf\xbd" "A");
  // refused
  const char *bad[] = {"", " ", "{", "[1,]", "{\"a\":}", "{\"a\" 1}", "{a:1}", "tru", "nul", "01x", "-", "1 2",
                       "\"unterminated", "\"ctl\x01\"", "\"\\x\"", "\"\\u12\"", "{\"a\":1}}", "[1 2]", "1e999", "NaN"};
  for (const char *b : bad) check(!parseJson(b, j), (std::string("refused: ") + b).c_str(), __LINE__);
  // deep nesting stops at the limit (16 levels) instead of the stack
  JsonRefusal why = JSON_OK;
  std::string deep(100000, '[');
  T(!parseJson(deep.data(), deep.size(), j, &why) && why == JSON_DEPTH && j.t == Json::NUL);
  std::string ok16 = std::string(MAX_DEPTH, '[') + std::string(MAX_DEPTH, ']');
  T(parseJson(ok16.data(), ok16.size(), j, &why) && why == JSON_OK);
  std::string over = std::string(MAX_DEPTH + 1, '[') + std::string(MAX_DEPTH + 1, ']');
  T(!parseJson(over.data(), over.size(), j, &why) && why == JSON_DEPTH);
  std::string deepObj;
  for (int i = 0; i <= MAX_DEPTH; i++) deepObj += "{\"a\":";
  deepObj += "1" + std::string(MAX_DEPTH + 1, '}');
  T(!parseJson(deepObj.data(), deepObj.size(), j, &why) && why == JSON_DEPTH);
  // at most MAX_VALUES values: the array and 1023 numbers is the most
  auto list = [](int n, const char *v) {
    std::string s = "[";
    for (int i = 0; i < n; i++) { if (i) s += ","; s += v; }
    return s + "]";
  };
  std::string most = list(MAX_VALUES - 1, "0");
  T(parseJson(most.data(), most.size(), j, &why) && j.a.size() == (size_t)MAX_VALUES - 1);
  std::string tooMany = list(MAX_VALUES, "0");
  T(!parseJson(tooMany.data(), tooMany.size(), j, &why) && why == JSON_TOO_MANY && j.t == Json::NUL);
  std::string manyKeys = "{";
  for (int i = 0; i < MAX_VALUES; i++) manyKeys += (i ? ",\"k" : "\"k") + std::to_string(i) + "\":null";
  T(!parseJson(manyKeys + "}", j));
  std::string nested = list(600, "[0]");   // 1 + 600 + 600 values
  T(!parseJson(nested.data(), nested.size(), j, &why) && why == JSON_TOO_MANY);
  T(!parseJson("[1,", 3, j, &why) && why == JSON_SYNTAX);
  for (int r = JSON_OK; r <= JSON_NO_MEMORY; r++) T(strcmp(jsonRefusalText((JsonRefusal)r), "?") != 0);
}

// ---------------------------------------------------------------- messages

static Json parsed(const std::string &s) {
  Json j;
  check(parseJson(s, j), ("parses: " + s.substr(0, 60)).c_str(), __LINE__);
  return j;
}

static void testMessages() {
  T(parsed(msgConnect()).str("type") == "CONNECT");
  T(parsed(msgType("PING")).str("type") == "PING");
  Json l = parsed(msgLaunch(4, DEFAULT_MEDIA_RECEIVER));
  T(l.str("type") == "LAUNCH" && l.str("appId") == "CC1AD845" && l.num("requestId") == 4);
  Json g = parsed(msgGetStatus(9));
  T(g.str("type") == "GET_STATUS" && g.num("requestId") == 9);
  Json st = parsed(msgStopApp(3, "sess-\"1\""));
  T(st.str("type") == "STOP" && st.str("sessionId") == "sess-\"1\"");
  Json v = parsed(msgSetVolume(5, 1.7));
  T(v.str("type") == "SET_VOLUME" && v.get("volume")->num("level") == 1);
  T(parsed(msgSetVolume(5, -1)).get("volume")->num("level") == 0);
  T(parsed(msgSetVolume(5, 0.25)).get("volume")->num("level") == 0.25);
  Json mu = parsed(msgSetMuted(6, true));
  T(mu.get("volume")->get("muted")->b && !mu.get("volume")->has("level"));

  LoadRequest r;
  r.url = "http://192.168.8.20/media?file=%2FMovies%2FA%20%22B%22.mp4";
  r.title = "A \"B\"\n";
  r.imageUrl = "http://192.168.8.20/media?file=%2FMovies%2FA.jpg";
  r.start = 61.5;
  Json load = parsed(msgLoad(7, "sess-1", r));
  T(load.str("type") == "LOAD" && load.num("requestId") == 7 && load.str("sessionId") == "sess-1");
  const Json *media = load.get("media");
  T(media && media->str("contentId") == r.url && media->str("contentUrl") == r.url);
  T(media->str("streamType") == "BUFFERED" && media->str("contentType") == "video/mp4");
  T(media->get("metadata")->str("title") == r.title && media->get("metadata")->num("metadataType", -1) == 0);
  T(media->get("metadata")->get("images")->a[0].str("url") == r.imageUrl);
  T(!media->has("tracks") && !load.has("activeTrackIds"));
  T(load.num("currentTime") == 61.5 && load.get("autoplay")->b);
  r.subUrl = "http://192.168.8.20/api/cast/sub?file=%2FMovies%2FA.en.srt";
  r.subLang = "en";
  r.subName = "EN";
  r.start = -5;
  r.imageUrl.clear();
  Json load2 = parsed(msgLoad(8, "", r));
  T(!load2.has("sessionId") && load2.num("currentTime", -1) == 0);
  const Json *tr = load2.get("media")->get("tracks");
  T(tr && tr->a.size() == 1 && tr->a[0].num("trackId") == SUB_TRACK_ID && tr->a[0].str("type") == "TEXT");
  T(tr->a[0].str("subtype") == "SUBTITLES" && tr->a[0].str("trackContentType") == "text/vtt");
  T(tr->a[0].str("trackContentId") == r.subUrl && tr->a[0].str("language") == "en" && tr->a[0].str("name") == "EN");
  T(load2.get("activeTrackIds")->a.size() == 1 && !load2.get("media")->get("metadata")->has("images"));
  T(load2.get("media")->has("textTrackStyle"));
  r.subOn = false;   // the track loaded, not shown: the remote turns it on
  Json load3 = parsed(msgLoad(9, "", r));
  T(load3.get("media")->get("tracks") && !load3.has("activeTrackIds"));
  Json p = parsed(msgMedia(10, "PAUSE", 3));
  T(p.str("type") == "PAUSE" && p.num("mediaSessionId") == 3);
  Json sk = parsed(msgSeek(11, 3, 125.125));
  T(sk.str("type") == "SEEK" && sk.num("currentTime") == 125.125);
  T(parsed(msgSeek(11, 3, -9)).num("currentTime", -1) == 0);
  T(parsed(msgTracks(12, 3, true)).get("activeTrackIds")->a.size() == 1);
  T(parsed(msgTracks(12, 3, false)).get("activeTrackIds")->a.empty());
}

static void testStatus() {
  ReceiverStatus rs;
  Json j = parsed("{\"type\":\"RECEIVER_STATUS\",\"requestId\":1,\"status\":{\"applications\":[{\"appId\":\"E8C28D3C\","
                  "\"displayName\":\"Backdrop\",\"isIdleScreen\":true,\"sessionId\":\"x\",\"transportId\":\"x\"}],"
                  "\"volume\":{\"level\":0.4,\"muted\":false}}}");
  T(parseReceiverStatus(j, DEFAULT_MEDIA_RECEIVER, rs) && rs.have && !rs.appRunning && rs.otherApp.empty());
  T(rs.volKnown && rs.volume == 0.4 && !rs.muted);
  j = parsed("{\"type\":\"RECEIVER_STATUS\",\"status\":{\"applications\":[{\"appId\":\"CA5E8412\",\"displayName\":\"Netflix\","
             "\"sessionId\":\"n\",\"transportId\":\"n\"}]}}");
  T(parseReceiverStatus(j, DEFAULT_MEDIA_RECEIVER, rs) && !rs.appRunning && rs.otherApp == "Netflix" && rs.volume == 0.4);
  j = parsed("{\"type\":\"RECEIVER_STATUS\",\"status\":{\"applications\":[{\"appId\":\"CC1AD845\",\"displayName\":\"Default Media Receiver\","
             "\"sessionId\":\"s-1\",\"transportId\":\"web-7\"}],\"volume\":{\"level\":1,\"muted\":true}}}");
  T(parseReceiverStatus(j, DEFAULT_MEDIA_RECEIVER, rs) && rs.appRunning && rs.sessionId == "s-1" && rs.transportId == "web-7" && rs.muted);
  // a volume-only status keeps the app
  j = parsed("{\"type\":\"RECEIVER_STATUS\",\"status\":{\"volume\":{\"level\":0.2,\"muted\":false}}}");
  T(parseReceiverStatus(j, DEFAULT_MEDIA_RECEIVER, rs) && rs.appRunning && rs.volume == 0.2 && !rs.muted);
  // no applications: the app has gone
  j = parsed("{\"type\":\"RECEIVER_STATUS\",\"status\":{\"applications\":[]}}");
  T(parseReceiverStatus(j, DEFAULT_MEDIA_RECEIVER, rs) && !rs.appRunning && rs.transportId.empty());
  T(!parseReceiverStatus(parsed("{\"type\":\"MEDIA_STATUS\",\"status\":{}}"), DEFAULT_MEDIA_RECEIVER, rs));
  T(!parseReceiverStatus(parsed("{\"type\":\"RECEIVER_STATUS\",\"status\":[]}"), DEFAULT_MEDIA_RECEIVER, rs));

  MediaStatus ms;
  j = parsed("{\"type\":\"MEDIA_STATUS\",\"status\":[{\"mediaSessionId\":2,\"playerState\":\"BUFFERING\",\"currentTime\":0,"
             "\"media\":{\"contentId\":\"http://x/media?file=a\",\"duration\":5400.5,\"tracks\":[{\"trackId\":1}]},\"activeTrackIds\":[1]}]}");
  T(parseMediaStatus(j, ms) && ms.have && ms.mediaSessionId == 2 && ms.playerState == "BUFFERING" && ms.hasDuration);
  T(ms.duration == 5400.5 && ms.contentId == "http://x/media?file=a" && ms.hasSubs && ms.subsOn);
  // an update without media keeps the duration and the film
  j = parsed("{\"type\":\"MEDIA_STATUS\",\"status\":[{\"mediaSessionId\":2,\"playerState\":\"PLAYING\",\"currentTime\":42.5,\"activeTrackIds\":[]}]}");
  T(parseMediaStatus(j, ms) && ms.playerState == "PLAYING" && ms.currentTime == 42.5 && ms.duration == 5400.5 && ms.hasSubs && !ms.subsOn);
  // without currentTime the last one stays
  j = parsed("{\"type\":\"MEDIA_STATUS\",\"status\":[{\"mediaSessionId\":2,\"playerState\":\"PAUSED\"}]}");
  T(parseMediaStatus(j, ms) && ms.playerState == "PAUSED" && ms.currentTime == 42.5);
  j = parsed("{\"type\":\"MEDIA_STATUS\",\"status\":[{\"mediaSessionId\":2,\"playerState\":\"IDLE\",\"idleReason\":\"FINISHED\"}]}");
  T(parseMediaStatus(j, ms) && ms.playerState == "IDLE" && ms.idleReason == "FINISHED");
  // another film: nothing carries over
  j = parsed("{\"type\":\"MEDIA_STATUS\",\"status\":[{\"mediaSessionId\":3,\"playerState\":\"PLAYING\"}]}");
  T(parseMediaStatus(j, ms) && ms.mediaSessionId == 3 && !ms.hasDuration && ms.contentId.empty() && ms.idleReason.empty());
  // an empty list: no film
  T(parseMediaStatus(parsed("{\"type\":\"MEDIA_STATUS\",\"status\":[]}"), ms) && !ms.have && ms.mediaSessionId == 0);
  T(!parseMediaStatus(parsed("{\"type\":\"MEDIA_STATUS\",\"status\":{}}"), ms));
}

// ---------------------------------------------------------------- subtitles

static void testSubtitles() {
  const std::string srt = "\xef\xbb\xbf" "1\r\n00:00:01,000 --> 00:00:02,500\r\nHello, world\r\n\r\n2\r\n00:01:02,345 --> 01:02:03,456\r\n"
                          "Second at 12:34:56,789 too\r\n\r\n\r\n";
  T(srtToVtt(srt) == "WEBVTT\n\n1\n00:00:01.000 --> 00:00:02.500\nHello, world\n\n2\n00:01:02.345 --> 01:02:03.456\n"
                     "Second at 12:34:56.789 too\n");
  // the pages' regex (\d{2}:\d{2}:\d{2},\d{3}) also matches inside longer runs
  T(srtToVtt("100:00:00,000") == "WEBVTT\n\n100:00:00.000\n");
  T(srtToVtt("00:00:00,0000") == "WEBVTT\n\n00:00:00.0000\n");
  T(srtToVtt("00:00:00,00") == "WEBVTT\n\n00:00:00,00\n");
  T(srtToVtt("  \n") == "WEBVTT\n\n\n");
  T(srtToVtt("") == "WEBVTT\n\n\n");
  // not UTF-8: read as Windows-1252, as the pages do
  T(srtToVtt("caf\xe9 \x93q\x94 \x80") == "WEBVTT\n\ncaf\xc3\xa9 \xe2\x80\x9cq\xe2\x80\x9d \xe2\x82\xac\n");
  T(fromCp1252("\x81\x9f\xff") == "\xef\xbf\xbd\xc5\xb8\xc3\xbf");
  T(validUtf8("caf\xc3\xa9") && !validUtf8("caf\xe9") && !validUtf8("\xed\xa0\x80") && !validUtf8("\xc3"));
  T(vttAsIs("\xef\xbb\xbfWEBVTT\n\nx") == "WEBVTT\n\nx");
  T(vttAsIs("00:01.000 --> 00:02.000\nx") == "WEBVTT\n\n00:01.000 --> 00:02.000\nx");
}

// ---------------------------------------------------------------- which devices

struct Ip { uint8_t b[4]; };
static Ip ip(int a, int b, int c, int d) { return Ip{{(uint8_t)a, (uint8_t)b, (uint8_t)c, (uint8_t)d}}; }
// Travel on 192.168.8.20/24 behind the router at 192.168.8.1, as in docs/play-on-tv.md
static DeviceVerdict dev(Ip d, uint16_t port = CAST_PORT, Ip self = ip(192, 168, 8, 20), Ip mask = ip(255, 255, 255, 0),
                         Ip gw = ip(192, 168, 8, 1)) {
  const DeviceVerdict v = deviceCheck(d.b, port, self.b, mask.b, gw.b);
  T(deviceOk(d.b, port, self.b, mask.b, gw.b) == (v == DEVICE_OK));
  return v;
}

static void testDevices() {
  T(dev(ip(192, 168, 8, 120)) == DEVICE_OK);                       // the Chromecast
  T(dev(ip(192, 168, 8, 2)) == DEVICE_OK && dev(ip(192, 168, 8, 254)) == DEVICE_OK);
  // what a lying mDNS answer could name
  T(dev(ip(127, 0, 0, 1)) == DEVICE_BAD_ADDRESS);                  // loopback
  T(dev(ip(0, 0, 0, 0)) == DEVICE_BAD_ADDRESS && dev(ip(0, 1, 2, 3)) == DEVICE_BAD_ADDRESS);
  T(dev(ip(224, 0, 0, 251)) == DEVICE_BAD_ADDRESS && dev(ip(255, 255, 255, 255)) == DEVICE_BAD_ADDRESS);
  T(dev(ip(240, 1, 2, 3)) == DEVICE_BAD_ADDRESS);                  // reserved
  T(dev(ip(8, 8, 8, 8)) == DEVICE_OTHER_NETWORK);                  // the internet
  T(dev(ip(192, 168, 9, 120)) == DEVICE_OTHER_NETWORK);            // the next subnet
  T(dev(ip(192, 168, 4, 1)) == DEVICE_OTHER_NETWORK);              // Travel's own hotspot address
  T(dev(ip(10, 0, 0, 5)) == DEVICE_OTHER_NETWORK && dev(ip(169, 254, 1, 1)) == DEVICE_OTHER_NETWORK);
  T(dev(ip(192, 168, 8, 20)) == DEVICE_SELF);
  T(dev(ip(192, 168, 8, 1)) == DEVICE_GATEWAY);                    // the router's admin pages and services
  T(dev(ip(192, 168, 8, 0)) == DEVICE_NETWORK_OR_BROADCAST && dev(ip(192, 168, 8, 255)) == DEVICE_NETWORK_OR_BROADCAST);
  // the port: 8009 only (the router's 80 and 443, Travel's 80, anything else)
  T(dev(ip(192, 168, 8, 120), 8008) == DEVICE_PORT && dev(ip(192, 168, 8, 120), 443) == DEVICE_PORT);
  T(dev(ip(192, 168, 8, 120), 0) == DEVICE_PORT && dev(ip(192, 168, 8, 120), 80) == DEVICE_PORT);
  T(dev(ip(192, 168, 8, 120), 65535) == DEVICE_PORT);
  // the address comes first: a wrong host is never reported as just a wrong port
  T(dev(ip(127, 0, 0, 1), 22) == DEVICE_BAD_ADDRESS && dev(ip(192, 168, 8, 20), 80) == DEVICE_SELF);
  // other masks: a /16 hotel network, a /30, a /8
  T(dev(ip(172, 16, 200, 9), CAST_PORT, ip(172, 16, 3, 4), ip(255, 255, 0, 0), ip(172, 16, 0, 1)) == DEVICE_OK);
  T(dev(ip(172, 16, 255, 255), CAST_PORT, ip(172, 16, 3, 4), ip(255, 255, 0, 0), ip(172, 16, 0, 1)) == DEVICE_NETWORK_OR_BROADCAST);
  T(dev(ip(172, 17, 0, 9), CAST_PORT, ip(172, 16, 3, 4), ip(255, 255, 0, 0), ip(172, 16, 0, 1)) == DEVICE_OTHER_NETWORK);
  T(dev(ip(10, 0, 0, 2), CAST_PORT, ip(10, 0, 0, 1), ip(255, 255, 255, 252), ip(0, 0, 0, 0)) == DEVICE_OK);
  T(dev(ip(10, 0, 0, 3), CAST_PORT, ip(10, 0, 0, 1), ip(255, 255, 255, 252), ip(0, 0, 0, 0)) == DEVICE_NETWORK_OR_BROADCAST);
  T(dev(ip(10, 200, 1, 1), CAST_PORT, ip(10, 0, 0, 1), ip(255, 0, 0, 0), ip(10, 0, 0, 254)) == DEVICE_OK);
  // no router known (0.0.0.0): nothing is taken for it
  T(dev(ip(192, 168, 8, 1), CAST_PORT, ip(192, 168, 8, 20), ip(255, 255, 255, 0), ip(0, 0, 0, 0)) == DEVICE_OK);
  // no usable network: not joined, a mask wider than /8 (it would reach past the LAN), holes in
  // the mask, a /31 or /32, Travel itself on a reserved address
  T(dev(ip(192, 168, 8, 120), CAST_PORT, ip(0, 0, 0, 0)) == DEVICE_NO_NETWORK);
  T(dev(ip(8, 8, 8, 8), CAST_PORT, ip(192, 168, 8, 20), ip(0, 0, 0, 0)) == DEVICE_NO_NETWORK);
  T(dev(ip(192, 168, 8, 120), CAST_PORT, ip(192, 168, 8, 20), ip(254, 0, 0, 0)) == DEVICE_NO_NETWORK);
  T(dev(ip(192, 168, 8, 120), CAST_PORT, ip(192, 168, 8, 20), ip(255, 255, 0, 255)) == DEVICE_NO_NETWORK);
  T(dev(ip(192, 168, 8, 21), CAST_PORT, ip(192, 168, 8, 20), ip(255, 255, 255, 254)) == DEVICE_NO_NETWORK);
  T(dev(ip(192, 168, 8, 20), CAST_PORT, ip(192, 168, 8, 20), ip(255, 255, 255, 255)) == DEVICE_NO_NETWORK);
  T(dev(ip(127, 0, 0, 2), CAST_PORT, ip(127, 0, 0, 1), ip(255, 0, 0, 0)) == DEVICE_NO_NETWORK);
  // every verdict has words for /api/cast/debug
  for (int v = DEVICE_OK; v <= DEVICE_PORT; v++) T(strcmp(deviceVerdictText((DeviceVerdict)v), "?") != 0);
}

// ---------------------------------------------------------------- the session

// A Default Media Receiver in memory, close enough to the real one for the Session's rules:
// CONNECT, PING/PONG, GET_STATUS, LAUNCH, STOP, SET_VOLUME, LOAD, PLAY/PAUSE/STOP/SEEK,
// EDIT_TRACKS_INFO, and statuses sent to everyone when something changes. Virtual time:
// reading with nothing waiting moves the clock on by the wait.
struct FakeReceiver : public Transport {
  // how it behaves
  bool appRunning = false;
  bool launchFails = false, loadFails = false, silent = false, launchQuiet = false, dropAfterLoad = false;
  int loadFailCode = 0;   // LOAD_FAILED's detailedErrorCode, as a real receiver sends it
  int oneByteReads = 0;
  bool garbageNext = false;
  // what it saw
  std::vector<Message> seen;
  std::vector<std::string> types;
  int closes = 0, pongs = 0, pingsFromSender = 0;
  Json lastLoad;
  // its state
  long msid = 0;
  std::string state = "IDLE";
  double t = 0, dur = 0, vol = 0.5;
  bool muted = false, subs = false;
  uint32_t clock = 1000;
  std::string out;
  Framer in;
  bool closed = false;

  uint32_t millis() override { return clock; }
  bool write(const uint8_t *p, size_t n) override {
    if (closed) return false;
    in.feed(p, n);
    Message m;
    while (in.next(m) == 1) onMessage(m);
    return true;
  }
  int read(uint8_t *p, size_t n, uint32_t waitMs) override {
    if (garbageNext) { garbageNext = false; const uint8_t g[4] = {0xff, 0xff, 0xff, 0xff}; memcpy(p, g, 4); return 4; }
    if (out.empty()) {
      clock += waitMs ? waitMs : 1;
      return closed ? -1 : 0;
    }
    size_t k = out.size() < n ? out.size() : n;
    if (oneByteReads) k = 1;
    memcpy(p, out.data(), k);
    out.erase(0, k);
    return (int)k;
  }

  void sendTo(const std::string &dst, const std::string &src, const char *ns, const std::string &payload) {
    Message m;
    m.src = src; m.dst = dst; m.ns = ns; m.payload = payload;
    out += encode(m);
  }
  std::string receiverStatus(int req) {
    std::string apps = appRunning
        ? "[{\"appId\":\"CC1AD845\",\"displayName\":\"Default Media Receiver\",\"sessionId\":\"sess-1\",\"transportId\":\"web-7\"}]"
        : "[{\"appId\":\"E8C28D3C\",\"displayName\":\"Backdrop\",\"isIdleScreen\":true,\"sessionId\":\"b\",\"transportId\":\"b\"}]";
    std::string o = "{\"type\":\"RECEIVER_STATUS\",\"requestId\":" + std::to_string(req) + ",\"status\":{\"applications\":" + apps +
                    ",\"volume\":{\"level\":";
    jsonNum(o, vol);
    return o + ",\"muted\":" + (muted ? "true" : "false") + "}}}";
  }
  std::string mediaStatus(int req, bool withMedia) {
    if (!msid) return "{\"type\":\"MEDIA_STATUS\",\"requestId\":" + std::to_string(req) + ",\"status\":[]}";
    std::string o = "{\"type\":\"MEDIA_STATUS\",\"requestId\":" + std::to_string(req) + ",\"status\":[{\"mediaSessionId\":" +
                    std::to_string(msid) + ",\"playerState\":\"" + state + "\",\"currentTime\":";
    jsonNum(o, t);
    o += ",\"activeTrackIds\":[" + std::string(subs ? "1" : "") + "]";
    if (withMedia) { o += ",\"media\":{\"contentId\":\"c\",\"duration\":"; jsonNum(o, dur); o += ",\"tracks\":[{\"trackId\":1}]}"; }
    return o + "}]}";
  }

  void onMessage(const Message &m) {
    seen.push_back(m);
    Json j;
    if (!parseJson(m.payload, j)) return;
    const std::string type = j.str("type");
    types.push_back(type);
    const int req = (int)j.num("requestId", 0);
    if (m.ns == NS_CONNECTION) { if (type == "CLOSE") closes++; return; }
    if (m.ns == NS_HEARTBEAT) {
      if (type == "PING") { pingsFromSender++; sendTo(m.src, m.dst, NS_HEARTBEAT, "{\"type\":\"PONG\"}"); }
      if (type == "PONG") pongs++;
      return;
    }
    if (silent) return;
    if (m.ns == NS_RECEIVER) {
      if (type == "GET_STATUS") sendTo(m.src, RECEIVER_ID, NS_RECEIVER, receiverStatus(req));
      else if (type == "LAUNCH") {
        if (launchFails) { sendTo(m.src, RECEIVER_ID, NS_RECEIVER, "{\"type\":\"LAUNCH_ERROR\",\"requestId\":" + std::to_string(req) + ",\"reason\":\"NOT_FOUND\"}"); return; }
        appRunning = true;
        // a real one says it first to everyone, without the requestId, and may not answer at all
        sendTo("*", RECEIVER_ID, NS_RECEIVER, receiverStatus(0));
        if (!launchQuiet) sendTo(m.src, RECEIVER_ID, NS_RECEIVER, receiverStatus(req));
      } else if (type == "STOP") {
        appRunning = false; msid = 0;
        sendTo("*", "web-7", NS_CONNECTION, "{\"type\":\"CLOSE\"}");
        sendTo(m.src, RECEIVER_ID, NS_RECEIVER, receiverStatus(req));
      } else if (type == "SET_VOLUME") {
        const Json *v = j.get("volume");
        if (v && v->has("level")) vol = v->num("level");
        if (v && v->has("muted")) muted = v->get("muted")->b;
        sendTo(m.src, RECEIVER_ID, NS_RECEIVER, receiverStatus(req));
      }
      return;
    }
    if (m.ns == NS_MEDIA) {
      if (m.dst != "web-7" || !appRunning) {
        sendTo(m.src, m.dst, NS_MEDIA, "{\"type\":\"INVALID_REQUEST\",\"requestId\":" + std::to_string(req) + ",\"reason\":\"INVALID_COMMAND\"}");
        return;
      }
      if (type == "LOAD") {
        lastLoad = j;
        if (loadFails) {
          sendTo(m.src, "web-7", NS_MEDIA, "{\"type\":\"LOAD_FAILED\",\"requestId\":" + std::to_string(req) +
                                                (loadFailCode ? ",\"detailedErrorCode\":" + std::to_string(loadFailCode) : std::string()) + "}");
          return;
        }
        msid++;
        state = "PLAYING";
        t = j.num("currentTime");
        dur = 5400;
        subs = j.get("activeTrackIds") && !j.get("activeTrackIds")->a.empty();
        sendTo(m.src, "web-7", NS_MEDIA, mediaStatus(req, true));
        if (dropAfterLoad) closed = true;
        return;
      }
      if (type == "GET_STATUS") { sendTo(m.src, "web-7", NS_MEDIA, mediaStatus(req, true)); return; }
      if ((long)j.num("mediaSessionId", -1) != msid || !msid) {
        sendTo(m.src, "web-7", NS_MEDIA, "{\"type\":\"INVALID_REQUEST\",\"requestId\":" + std::to_string(req) + ",\"reason\":\"INVALID_MEDIA_SESSION_ID\"}");
        return;
      }
      if (type == "PAUSE") state = "PAUSED";
      else if (type == "PLAY") state = "PLAYING";
      else if (type == "STOP") { state = "IDLE"; }
      else if (type == "SEEK") t = j.num("currentTime");
      else if (type == "EDIT_TRACKS_INFO") subs = !j.get("activeTrackIds")->a.empty();
      sendTo(m.src, "web-7", NS_MEDIA, mediaStatus(req, false));
    }
  }
  bool sentType(const char *type) const { for (const auto &x : types) if (x == type) return true; return false; }
  int count(const char *type) const { int n = 0; for (const auto &x : types) n += x == type; return n; }
};

static LoadRequest film(bool withSubs) {
  LoadRequest r;
  r.url = "http://192.168.8.20/media?file=%2FMovies%2FFilm.mp4";
  r.title = "Film";
  r.start = 30;
  if (withSubs) { r.subUrl = "http://192.168.8.20/api/cast/sub?file=%2FMovies%2FFilm.en.srt"; r.subLang = "en"; r.subName = "EN"; }
  return r;
}

static void testSession() {
  {  // from the backdrop: launch, join, load
    FakeReceiver rx;
    rx.oneByteReads = 1;
    Session s(rx);
    T(s.open());
    T(s.load(film(true)));
    T(rx.sentType("LAUNCH") && rx.sentType("LOAD") && rx.count("CONNECT") == 2);
    T(rx.seen[0].dst == RECEIVER_ID && rx.seen[0].ns == NS_CONNECTION && rx.seen[0].src == SENDER_ID);
    bool connectedApp = false, loadToApp = false;
    for (const auto &m : rx.seen) {
      if (m.dst == "web-7" && m.ns == NS_CONNECTION) connectedApp = true;
      if (m.dst == "web-7" && m.ns == NS_MEDIA) loadToApp = connectedApp;
    }
    T(connectedApp && loadToApp);
    T(rx.lastLoad.str("sessionId") == "sess-1" && rx.lastLoad.num("currentTime") == 30 && rx.lastLoad.get("activeTrackIds"));
    T(s.ms.have && s.ms.playerState == "PLAYING" && s.ms.mediaSessionId == 1 && s.ms.duration == 5400 && s.ms.subsOn);
    T(s.rs.appRunning && s.rs.transportId == "web-7");
    T(s.command("PAUSE") && s.ms.playerState == "PAUSED");
    T(s.seek(1200) && s.ms.currentTime == 1200);
    T(s.subtitles(false) && !s.ms.subsOn);
    T(s.subtitles(true) && s.ms.subsOn);
    T(s.volume(0.8) && s.rs.volume == 0.8);
    T(s.mute(true) && s.rs.muted);
    T(s.command("PLAY") && s.ms.playerState == "PLAYING");
    T(s.stopApp() && !rx.appRunning && !s.rs.appRunning && !s.ms.have);
    T(rx.closes == 0);   // never CLOSE: only that would stop the film
  }
  {  // subtitles loaded but off, then turned on from the remote
    FakeReceiver rx;
    Session s(rx);
    LoadRequest r = film(true);
    r.subOn = false;
    T(s.open() && s.load(r) && !s.ms.subsOn && !rx.subs);
    T(s.subtitles(true) && s.ms.subsOn && rx.subs);
  }
  {  // the player already running: no LAUNCH; a second load is a new film
    FakeReceiver rx;
    rx.appRunning = true;
    Session s(rx);
    T(s.open() && s.load(film(false)));
    T(!rx.sentType("LAUNCH") && !rx.lastLoad.has("activeTrackIds") && !s.ms.subsOn);
    T(s.load(film(false)) && s.ms.mediaSessionId == 2 && rx.count("CONNECT") == 2);
  }
  {  // a new connection joins the running film (as after Travel dropped the last one)
    FakeReceiver rx;
    rx.appRunning = true; rx.msid = 5; rx.state = "PLAYING"; rx.t = 600; rx.dur = 3000;
    Session s(rx);
    T(s.open() && s.mediaStatus());
    T(s.ms.have && s.ms.mediaSessionId == 5 && s.ms.currentTime == 600 && s.ms.duration == 3000);
    T(s.command("PAUSE") && rx.state == "PAUSED");
    T(!rx.sentType("LAUNCH") && rx.closes == 0);
  }
  {  // nothing to control
    FakeReceiver rx;
    Session s(rx);
    T(s.open() && s.mediaStatus() && !s.ms.have);
    T(!s.command("PAUSE") && s.error() == "nothing is playing on the TV");
    rx.appRunning = true;
    T(!s.seek(5) && s.error() == "nothing is playing on the TV");
  }
  {  // a launch the receiver refuses
    FakeReceiver rx;
    rx.launchFails = true;
    Session s(rx);
    T(s.open() && !s.load(film(false)));
    T(s.error().find("couldn't start the player") != std::string::npos && s.error().find("NOT_FOUND") != std::string::npos);
  }
  {  // a launch it doesn't answer: the broadcast status is enough
    FakeReceiver rx;
    rx.launchQuiet = true;
    Session s(rx);
    T(s.open() && s.load(film(false)) && s.ms.playerState == "PLAYING");
  }
  {  // a load it refuses
    FakeReceiver rx;
    rx.loadFails = true;
    Session s(rx);
    T(s.open() && !s.load(film(false)) && s.error() == "the TV said LOAD_FAILED");
    T(s.tvErr.type == "LOAD_FAILED" && s.tvErr.code == 0 && s.tvErr.count == 1 && s.heard());
    // what the failure log shows: the reply itself, its namespace's last word first
    T(std::string(s.lastIn().c_str()).rfind("media {\"type\":\"LOAD_FAILED\"", 0) == 0);
  }
  {  // with Google's detailedErrorCode, as a real receiver sends it
    FakeReceiver rx;
    rx.loadFails = true;
    rx.loadFailCode = 104;
    Session s(rx);
    T(s.open() && !s.load(film(false)) && s.error() == "the TV said LOAD_FAILED (error 104)");
    T(s.tvErr.code == 104 && std::string(tvErrorText(s.tvErr.code)).find("H.264") != std::string::npos);
  }
  {  // the player's own ERROR, sent unasked while the film plays: kept, with its code and reason
    FakeReceiver rx;
    rx.appRunning = true;
    Session s(rx);
    T(s.open() && s.load(film(true)) && s.tvErr.count == 0);
    rx.sendTo("*", "web-7", NS_MEDIA, "{\"type\":\"ERROR\",\"requestId\":0,\"detailedErrorCode\":301,\"reason\":\"MEDIA_ERROR\",\"itemId\":1}");
    T(s.pump(10) && s.tvErr.count == 1 && s.tvErr.type == "ERROR" && s.tvErr.code == 301 && s.tvErr.reason == "MEDIA_ERROR");
    T(std::string(tvErrorText(301)) == "The TV couldn't fetch the film");
    // what a receiver puts in it is cut short and made plain: it ends up in the pages' text
    rx.sendTo("*", "web-7", NS_MEDIA, "{\"type\":\"ERROR\",\"detailedErrorCode\":1e300,\"reason\":\"<img src=x onerror=alert(1)>" +
                                         std::string(300, 'r') + "\"}");
    T(s.pump(10) && s.tvErr.count == 2 && s.tvErr.code == 2147483647L && s.tvErr.reason.size() == 64);
    T(s.tvErr.reason.find('<') == std::string::npos && s.tvErr.reason.find('=') == std::string::npos);
    rx.sendTo("*", "web-7", NS_MEDIA, "{\"type\":\"LOAD_FAILED\",\"detailedErrorCode\":\"905\"}");   // a code that isn't a number
    T(s.pump(10) && s.tvErr.count == 3 && s.tvErr.code == 0);
    // a MEDIA_STATUS isn't an error, nor is an unknown type
    rx.sendTo("*", "web-7", NS_MEDIA, "{\"type\":\"SOMETHING_NEW\"}");
    T(s.pump(10) && s.tvErr.count == 3);
    T(s.lastIn().size() <= Session::LAST_IN);
  }
  {  // nothing heard at all: what makes the status say "couldn't reach", whatever went wrong
    struct Mute : FakeReceiver { bool write(const uint8_t *, size_t) override { return true; } } mute;
    Session s(mute);
    T(s.open() && !s.receiverStatus(1000) && !s.heard() && s.lastIn().empty());
  }
  for (long c : {0L, 100L, 104L, 199L, 200L, 300L, 321L, 400L, 499L, 600L, 905L, 999L, -1L})
    T(tvErrorText(c) && *tvErrorText(c));
  {  // a receiver that says nothing: a timeout, quickly in virtual time
    FakeReceiver rx;
    rx.silent = true;
    Session s(rx);
    const uint32_t t0 = rx.millis();
    T(s.open() && !s.receiverStatus(6000) && s.error() == "the TV didn't answer");
    T(rx.millis() - t0 >= 6000 && rx.millis() - t0 < 8000);
    T(rx.pingsFromSender >= 1);   // the heartbeat goes on while waiting
  }
  {  // its PINGs are answered, statuses it sends unasked are kept
    FakeReceiver rx;
    rx.appRunning = true;
    Session s(rx);
    T(s.open() && s.load(film(false)));
    rx.sendTo(SENDER_ID, RECEIVER_ID, NS_HEARTBEAT, "{\"type\":\"PING\"}");
    rx.state = "BUFFERING"; rx.t = 77;
    rx.sendTo("*", "web-7", NS_MEDIA, rx.mediaStatus(0, false));
    T(s.pump(10));
    T(rx.pongs == 1 && s.ms.playerState == "BUFFERING" && s.ms.currentTime == 77 && s.ms.duration == 5400);
    // quiet for a while: Travel PINGs
    const int pings = rx.pingsFromSender;
    for (int i = 0; i < 30; i++) T(s.pump(250));
    T(rx.pingsFromSender > pings);
    // the app closes our virtual connection (stopped from another phone)
    rx.sendTo(SENDER_ID, "web-7", NS_CONNECTION, "{\"type\":\"CLOSE\"}");
    T(s.pump(10) && !s.rs.appRunning && !s.ms.have);
  }
  {  // the socket closes
    FakeReceiver rx;
    rx.appRunning = true;
    rx.dropAfterLoad = true;
    Session s(rx);
    T(s.open() && s.load(film(false)));
    T(!s.pump(10) && !s.alive() && s.error() == "the TV closed the connection");
    T(!s.pump(10));
  }
  {  // garbage on the channel
    FakeReceiver rx;
    Session s(rx);
    T(s.open());
    rx.garbageNext = true;
    T(!s.pump(10) && s.error() == "the TV sent something unreadable");
  }
  {  // a receiver that keeps the socket open but goes quiet for good
    FakeReceiver rx;
    rx.appRunning = true;
    Session s(rx);
    T(s.open() && s.load(film(false)));
    rx.silent = true;
    bool alive = true;
    for (int i = 0; i < 200 && alive; i++) alive = s.pump(250);
    // PONGs still come (the heartbeat is answered even when silent), so it stays up
    T(alive);
    FakeReceiver dead;
    Session s2(dead);
    T(s2.open());
    dead.closed = false;
    dead.silent = true;
    // nothing at all for 20 s, not even PONG: gone
    struct Mute : FakeReceiver { bool write(const uint8_t *, size_t) override { return true; } } mute;
    Session s3(mute);
    T(s3.open());
    alive = true;
    for (int i = 0; i < 200 && alive; i++) alive = s3.pump(250);
    T(!alive && s3.error() == "the TV stopped answering");
  }
}

// ---------------------------------------------------------------- what a receiver can cost

// A MEDIA_STATUS as the CAF Default Media Receiver writes it, every field its reference lists.
// worst: the longest path Travel sends (255 bytes, every one %-encoded), a 200-byte title, and
// the media repeated in items[] and extendedStatus; else an ordinary film.
static std::string cafMedia(const std::string &url, const std::string &img, const std::string &title) {
  std::string o = "{\"contentId\":";
  jsonStr(o, url);
  o += ",\"contentUrl\":";
  jsonStr(o, url);
  o += ",\"streamType\":\"BUFFERED\",\"contentType\":\"video/x-matroska\",\"metadata\":{\"metadataType\":0,\"title\":";
  jsonStr(o, title);
  o += ",\"images\":[{\"url\":";
  jsonStr(o, img);
  o += "}]},\"duration\":5400.123456,\"tracks\":[{\"trackId\":1,\"type\":\"TEXT\",\"subtype\":\"SUBTITLES\","
       "\"trackContentType\":\"text/vtt\",\"trackContentId\":\"http://192.168.100.200/api/cast/sub?v=4294967295\","
       "\"language\":\"en\",\"name\":\"EN\",\"customData\":null}],\"textTrackStyle\":{\"backgroundColor\":\"#00000000\","
       "\"edgeType\":\"OUTLINE\",\"edgeColor\":\"#000000FF\",\"fontScale\":1,\"foregroundColor\":\"#FFFFFFFF\"},"
       "\"breakClips\":[],\"breaks\":[],\"mediaCategory\":\"VIDEO\",\"entity\":null,\"startAbsoluteTime\":null}";
  return o;
}
static std::string cafUrl(bool worst) {
  if (!worst) return "http://192.168.8.20/media?file=%2FMovies%2FFilm.mp4";
  std::string u = "http://192.168.100.200/media?file=";
  for (int i = 0; i < 85; i++) u += "%E2%96%88";
  return u;
}
static std::string cafStatus(int req, bool worst) {
  const std::string url = cafUrl(worst);
  std::string title = "Film";
  if (worst) { title.clear(); for (int i = 0; i < 100; i++) title += "\xc3\xa9"; }
  const std::string media = cafMedia(url, url.substr(0, url.size() - 9) + "%2Ejpg", title);
  std::string st = "{\"mediaSessionId\":1,\"playbackRate\":1,\"playerState\":\"PLAYING\",\"currentTime\":1234.567,"
                   "\"supportedMediaCommands\":274447,\"volume\":{\"level\":1,\"muted\":false},\"activeTrackIds\":[1],"
                   "\"media\":" + media + ",\"currentItemId\":1";
  if (worst)
    st += ",\"items\":[{\"itemId\":1,\"media\":" + media + ",\"orderId\":0,\"autoplay\":true,\"startTime\":0,\"activeTrackIds\":[1]}],"
          "\"repeatMode\":\"REPEAT_OFF\",\"queueData\":{\"repeatMode\":\"REPEAT_OFF\",\"shuffle\":false,\"startIndex\":0},"
          "\"extendedStatus\":{\"playerState\":\"LOADING\",\"media\":" + media + "},\"videoInfo\":{\"width\":1920,\"height\":1080,"
          "\"hdrType\":\"sdr\"},\"liveSeekableRange\":null,\"customData\":{}";
  return "{\"type\":\"MEDIA_STATUS\",\"status\":[" + st + "}],\"requestId\":" + std::to_string(req) + "}";
}
static std::string cafReceiverStatus() {
  std::string ns;
  for (const char *n : {"cac", "debugoverlay", "broadcast", "media", "debuglogger", "cast.receiver.debugoverlay", "sse", "remotecontrol"})
    ns += std::string(ns.empty() ? "" : ",") + "{\"name\":\"urn:x-cast:com.google.cast." + n + "\"}";
  return "{\"type\":\"RECEIVER_STATUS\",\"requestId\":1,\"status\":{\"applications\":[{\"appId\":\"CC1AD845\",\"appType\":\"WEB\","
         "\"displayName\":\"Default Media Receiver\",\"iconUrl\":\"\",\"isIdleScreen\":false,\"launchedFromCloud\":false,"
         "\"namespaces\":[" + ns + "],\"sessionId\":\"a1b2c3d4-e5f6-7890-abcd-ef1234567890\",\"statusText\":\"Default Media Receiver\","
         "\"transportId\":\"a1b2c3d4-e5f6-7890-abcd-ef1234567890\",\"universalAppId\":\"CC1AD845\"}],\"userEq\":{},"
         "\"volume\":{\"controlType\":\"attenuation\",\"level\":1,\"muted\":false,\"stepInterval\":0.05}}}";
}
static int countValues(const Json &j) {
  int n = 1;
  for (const auto &x : j.a) n += countValues(x);
  for (const auto &kv : j.o) n += countValues(kv.second);
  return n;
}
static int depthOf(const Json &j) {
  int d = 0;
  for (const auto &x : j.a) { const int k = depthOf(x); d = k > d ? k : d; }
  for (const auto &kv : j.o) { const int k = depthOf(kv.second); d = k > d ? k : d; }
  return (j.t == Json::ARR || j.t == Json::OBJ) ? d + 1 : 0;
}

struct Cost { long mem, heap, peak; };
// what s.pump() costs until the receiver has nothing more to send
static Cost pumpAll(Session &s, std::string &out) {
  const long m0 = g_memAllocs, h0 = g_heapAllocs, live0 = g_memLive;
  g_memPeak = g_memLive;
  while (!out.empty() && s.pump(0)) {}
  return Cost{g_memAllocs - m0, g_heapAllocs - h0, g_memPeak - live0};
}

static void testLimits() {
  // the real messages fit with room: the frame limit, the value budget, the depth limit
  for (bool worst : {false, true}) {
    const std::string st = cafStatus(3, worst);
    Message m;
    m.src = "web-7"; m.dst = SENDER_ID; m.ns = NS_MEDIA; m.payload = st;
    const size_t body = encode(m).size() - 4;
    Json j;
    T(parseJson(st, j));
    const int values = countValues(j), depth = depthOf(j);
    printf("casttest: a%s MEDIA_STATUS is %zu bytes, %d values, %d deep\n", worst ? " worst-case" : "n ordinary", body, values, depth);
    T(body < MAX_FRAME * 3 / 4 && values < MAX_VALUES / 3 && depth <= MAX_DEPTH - 6);
    MediaStatus ms;
    T(parseMediaStatus(j, ms) && ms.contentId == cafUrl(worst) && ms.hasSubs && ms.subsOn && ms.playerState == "PLAYING");
  }
  {
    Json j;
    const std::string rs = cafReceiverStatus();
    T(parseJson(rs, j) && rs.size() < 2048 && countValues(j) < 100);
    ReceiverStatus r;
    T(parseReceiverStatus(j, DEFAULT_MEDIA_RECEIVER, r) && r.appRunning && r.transportId.size() == 36);
  }

  FakeReceiver rx;
  rx.appRunning = true;
  Session s(rx);
  T(s.open() && s.load(film(false)));
  // an ordinary status, sent unasked: what it costs every 5 s
  rx.sendTo("*", "web-7", NS_MEDIA, cafStatus(0, false));
  Cost c = pumpAll(s, rx.out);
  printf("casttest: an ordinary MEDIA_STATUS read: %ld allocations (peak %ld bytes) in PSRAM, %ld in the ordinary heap\n", c.mem, c.peak, c.heap);
  T(c.heap <= 2 && c.mem > 0 && c.mem < 120 && c.peak < 24 * 1024);
  rx.sendTo("*", "web-7", NS_MEDIA, cafStatus(0, true));
  c = pumpAll(s, rx.out);
  printf("casttest: a worst-case MEDIA_STATUS read: %ld allocations (peak %ld bytes) in PSRAM, %ld in the ordinary heap\n", c.mem, c.peak, c.heap);
  T(c.heap <= 2 && c.peak < 96 * 1024 && s.ms.contentId == cafUrl(true));

  // frames that must be refused, each ~16 KB: none costs the ordinary heap anything, none
  // ends the connection, and the PSRAM each takes is bounded and given back
  const size_t room = MAX_FRAME - 200;
  struct Bad { const char *what; std::string payload; JsonRefusal why; };
  std::string wide = "[0";
  while (wide.size() < room) wide += ",0";
  wide += "]";
  std::string keys = "{\"a\":1";
  while (keys.size() < room) keys += ",\"a\":1";
  keys += "}";
  std::string arrays = "[[]";
  while (arrays.size() < room) arrays += ",[]";
  arrays += "]";
  std::string strings = "[\"\"";
  while (strings.size() < room) strings += ",\"\"";
  strings += "]";
  std::string escapes = "\"";
  while (escapes.size() < room) escapes += "\\u00e9";
  escapes += "\"";   // valid: one string, read, then refused as not an object
  const Bad bad[] = {
      {"deep arrays", std::string(room, '['), JSON_DEPTH},
      {"deep objects", [&] { std::string d; while (d.size() < room) d += "{\"a\":"; return d; }(), JSON_DEPTH},
      {"8k numbers", wide, JSON_TOO_MANY},
      {"5k keys", keys, JSON_TOO_MANY},
      {"5k empty arrays", arrays, JSON_TOO_MANY},
      {"5k empty strings", strings, JSON_TOO_MANY},
      {"16 KB of escapes, not an object", escapes, JSON_SYNTAX},
      {"not JSON", std::string(room, 'x'), JSON_SYNTAX},
  };
  uint32_t refused = s.refused();
  const long live0 = g_memLive;
  for (const Bad &b : bad) {
    rx.sendTo(SENDER_ID, RECEIVER_ID, NS_RECEIVER, b.payload);
    c = pumpAll(s, rx.out);
    printf("casttest: refused %s: %ld allocations (peak %ld bytes) in PSRAM, %ld in the ordinary heap\n", b.what, c.mem, c.peak, c.heap);
    check(s.alive() && s.refused() == ++refused && s.lastRefusal() == b.why, b.what, __LINE__);
    check(c.heap == 0 && c.mem <= 40 && c.peak < 320 * 1024, b.what, __LINE__);
  }
  T(g_memLive <= live0 + (long)(2 * MAX_FRAME));   // only the channel's buffer is left
  // longer than MAX_FRAME: dropped as it arrives, never held
  rx.sendTo(SENDER_ID, RECEIVER_ID, NS_RECEIVER, std::string(60000, ' '));
  c = pumpAll(s, rx.out);
  T(s.alive() && s.skipped() == 1 && s.lastSkipped() > 60000 && c.heap == 0 && c.peak < 4096);
  // and through all that the session still works
  T(s.mediaStatus() && s.ms.have && s.command("PAUSE") && rx.state == "PAUSED");

  // a hostile 1e300 where Travel wants an integer: held at the edge, not undefined
  {
    Json j;
    MediaStatus ms;
    T(parseJson("{\"type\":\"MEDIA_STATUS\",\"status\":[{\"mediaSessionId\":1e300,\"activeTrackIds\":[1e300,-1e300,1]}]}", j));
    T(parseMediaStatus(j, ms) && ms.mediaSessionId == 2147483647L && ms.subsOn);
    T(clampLong(-1e300) == -2147483647L - 1 && clampLong(12.9) == 12 && clampLong(0) == 0);
  }
  // what Travel keeps of a receiver's strings is cut short
  {
    Json j;
    const std::string longId(5000, 'x');
    ReceiverStatus r;
    T(parseJson("{\"type\":\"RECEIVER_STATUS\",\"status\":{\"applications\":[{\"appId\":\"CC1AD845\",\"sessionId\":\"s\",\"transportId\":\"" +
                    longId + "\"},{\"appId\":\"X\",\"displayName\":\"" + std::string(500, 'N') + "\"}]}}", j));
    T(parseReceiverStatus(j, DEFAULT_MEDIA_RECEIVER, r) && !r.appRunning && r.otherApp.size() == 64);
    MediaStatus ms;
    T(parseJson("{\"type\":\"MEDIA_STATUS\",\"status\":[{\"mediaSessionId\":1,\"playerState\":\"" + std::string(300, 'P') +
                    "\",\"media\":{\"contentId\":\"" + std::string(9000, 'c') + "\"}}]}", j));
    T(parseMediaStatus(j, ms) && ms.playerState.size() == 32 && ms.contentId.size() == 2048);
    T(cut("\xc3\xa9\xc3\xa9", 4, 3) == "\xc3\xa9" && cut("abc", 3, 9) == "abc" && cut("", 0, 4).empty());
  }
  // the reply Travel waits for, too long or unreadable: the error says so
  {
    struct Big : FakeReceiver {
      std::string reply;
      bool write(const uint8_t *p, size_t n) override {
        in.feed(p, n);
        Message m;
        while (in.next(m) == 1) {
          Json j;
          if (parseJson(m.payload, j) && j.str("type") == "GET_STATUS") sendTo(m.src, RECEIVER_ID, NS_RECEIVER, reply);
        }
        return true;
      }
    };
    Big tooLong;
    tooLong.reply = "{\"type\":\"RECEIVER_STATUS\",\"requestId\":1,\"x\":\"" + std::string(30000, 'x') + "\"}";
    Session a(tooLong);
    T(a.open() && !a.receiverStatus(2000) && a.error().find("too long to read") != std::string::npos && a.alive());
    Big deep;
    deep.reply = std::string(100, '[');
    Session b(deep);
    T(b.open() && !b.receiverStatus(2000) && b.error() == "the TV's reply was unreadable (nested too deep)");
  }
  // out of PSRAM: the message is dropped (and the channel, if its buffer can't grow), never the task
  {
    FakeReceiver r2;
    r2.appRunning = true;
    Session s2(r2);
    T(s2.open() && s2.load(film(false)));
    r2.sendTo("*", "web-7", NS_MEDIA, cafStatus(0, false));
    g_memFailAfter = 3;   // the buffer grows, then the reader runs out
    pumpAll(s2, r2.out);
    g_memFailAfter = -1;
    T(s2.alive() && s2.lastRefusal() == JSON_NO_MEMORY);
    r2.sendTo("*", "web-7", NS_MEDIA, cafStatus(0, true));
    g_memFailAfter = 0;
    bool alive = true;
    while (!r2.out.empty() && (alive = s2.pump(0))) {}
    g_memFailAfter = -1;
    T(!alive && s2.error() == "the TV sent something unreadable");
  }
}

int main(int argc, char **argv) {
  if (argc < 2) { fprintf(stderr, "usage: casttest vectors.txt\n"); return 2; }
  memAlloc = countAlloc;   // before anything is allocated through it
  memFree = countFree;
  testVectors(argv[1]);
  testDecoder();
  testFramer();
  testJsonOut();
  testJsonIn();
  testMessages();
  testStatus();
  testSubtitles();
  testDevices();
  testSession();
  testLimits();
  printf("%d passed, %d failed\n", g_pass, g_fail);
  return g_fail ? 1 : 0;
}
