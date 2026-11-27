// webtest: the carried web server (firmware/JcorpNomadProject/src/AsyncWebServer) on a PC, fed
// whole HTTP requests through a fake connection (shim/AsyncTCP.h), with the firmware's own size
// limit in front (NomadLimit.h). It checks the NOMAD PATCH limits on multipart bodies
// (NOMAD_WS_MAX_FIELD, NOMAD_WS_MAX_LINE, NOMAD_WS_MAX_FORM: a part too big ends in 413, and
// the memory a request takes stays bounded whatever it sends), that real uploads still arrive
// byte for byte however the body is split, and that a route whose body handler answers can
// tell, in its request handler, that nothing answered (the firmware's nomadAnswerUnanswered).
//
//   tools/webtest/run.sh        (AddressSanitizer and UndefinedBehaviorSanitizer)
//
// Every heap allocation made through operator new is counted, so each exchange reports the
// most memory the server held while taking it.

#include <cstdio>
#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <map>
#include <new>
#include <string>
#include <vector>

#include <Arduino.h>
#include "ESPAsyncWebServer.h"
#include "../../firmware/JcorpNomadProject/NomadLimit.h"

// ---- the platform the server expects
static uint32_t g_ms = 0;
uint32_t millis() { return ++g_ms; }
uint32_t micros() { return g_ms * 1000; }
void delay(uint32_t ms) { g_ms += ms; }
void yield() {}
// WebAuthentication.cpp needs base64 and MD5 code the tests never reach: not linked
bool checkBasicAuthentication(const char *, const char *, const char *) { return false; }
bool checkDigestAuthentication(const char *, const char *, const char *, const char *, const char *, bool, const char *, const char *, const char *) { return false; }
String generateDigestHash(const char *, const char *, const char *) { return String(); }
String generateBasicHash(const char *, const char *) { return String(); }
String genRandomMD5() { return String(); }
String requestDigestAuthentication(const char *) { return String(); }

// ---- every byte held through operator new, and the most at once
static size_t g_live = 0, g_peak = 0;
static void *track(size_t n) {
  size_t *p = (size_t *)malloc(n + 16);
  if (!p) return nullptr;
  p[0] = n;
  g_live += n;
  if (g_live > g_peak) g_peak = g_live;
  return (char *)p + 16;
}
static void untrack(void *q) {
  if (!q) return;
  size_t *p = (size_t *)((char *)q - 16);
  g_live -= p[0];
  free(p);
}
void *operator new(size_t n) { void *p = track(n); if (!p) throw std::bad_alloc(); return p; }
void *operator new[](size_t n) { void *p = track(n); if (!p) throw std::bad_alloc(); return p; }
void *operator new(size_t n, const std::nothrow_t &) noexcept { return track(n); }
void *operator new[](size_t n, const std::nothrow_t &) noexcept { return track(n); }
void operator delete(void *p) noexcept { untrack(p); }
void operator delete[](void *p) noexcept { untrack(p); }
void operator delete(void *p, size_t) noexcept { untrack(p); }
void operator delete[](void *p, size_t) noexcept { untrack(p); }

static int g_pass = 0, g_fail = 0;
static void check(bool ok, const char *what, int line) {
  if (ok) { g_pass++; return; }
  g_fail++;
  printf("FAIL  line %d: %s\n", line, what);
}
#define T(expr) check((expr), #expr, __LINE__)

// ---- what the routes saw
struct Seen {
  int requests = 0, middleware = 0, bodies = 0;
  std::map<std::string, std::string> post;   // POST parameters the request handler saw
  std::vector<std::string> files;            // file names the upload handler started
  const std::string *expect = nullptr;       // the file the test sent, checked in place
  size_t got = 0;                            // file bytes the upload handler was given
  bool same = true;                          // ...each where it belongs, and equal
  int finals = 0;
  size_t bodyBytes = 0;
};
static Seen g_seen;

static void noteParams(AsyncWebServerRequest *r) {
  g_seen.requests++;
  for (size_t i = 0; i < r->params(); i++) {
    const AsyncWebParameter *p = r->getParam(i);
    if (p->isPost() && !p->isFile()) g_seen.post[p->name().c_str()] = p->value().c_str();
  }
}
// the firmware's nomadAnswerUnanswered (NomadGuardWeb.h): nothing answered by now, so 400
static void answerUnanswered(AsyncWebServerRequest *r, const char *msg) {
  if (!r->getResponse()) r->send(400, "application/json", String("{\"error\":\"") + msg + "\"}");
}

static void routes(AsyncWebServer &server) {
  server.addHandler(new NomadLimitHandler());   // first, as in setup()
  server.addMiddleware([](AsyncWebServerRequest *, ArMiddlewareNext next) { g_seen.middleware++; next(); });
  // /upload as the firmware has it: the upload handler answers on the last chunk
  server.on("/upload", HTTP_POST,
    [](AsyncWebServerRequest *r) { noteParams(r); answerUnanswered(r, "Missing or incomplete file"); },
    [](AsyncWebServerRequest *r, const String &filename, size_t index, uint8_t *data, size_t len, bool final) {
      if (index == 0) g_seen.files.push_back(filename.c_str());
      const std::string *e = g_seen.expect;
      g_seen.same = g_seen.same && index == g_seen.got && e && index + len <= e->size() && !memcmp(e->data() + index, data, len);
      g_seen.got += len;
      if (final) {
        g_seen.finals++;
        r->send(200, "application/json", "{\"status\":\"done\"}");
      }
    });
  // a form route (the guard's /delete, /mkdir...): answers from its request handler
  server.on("/delete", HTTP_POST, [](AsyncWebServerRequest *r) { noteParams(r); r->send(200, "application/json", "{}"); });
  // a raw body streamed to the card, past the 16 KB limit (the interface stage)
  server.on("/api/update/stage", HTTP_POST,
    [](AsyncWebServerRequest *r) { r->send(200, "application/json", String(g_seen.bodyBytes)); }, nullptr,
    [](AsyncWebServerRequest *, uint8_t *, size_t len, size_t, size_t) { g_seen.bodyBytes += len; });
  // a JSON body route, the way the LED routes were (empty request handler) and are now
  auto led = [](AsyncWebServerRequest *r, uint8_t *data, size_t len, size_t, size_t) {
    g_seen.bodies++;
    if (len && data[0] == '{') r->send(200, "text/plain", "LED toggled");
    else r->send(400, "text/plain", "Invalid JSON");
  };
  server.on("/old/onoff", HTTP_POST, [](AsyncWebServerRequest *) { g_seen.requests++; }, nullptr, led);
  server.on("/led/onoff", HTTP_POST, [](AsyncWebServerRequest *r) { g_seen.requests++; answerUnanswered(r, "Missing JSON body"); }, nullptr, led);
}

// ---- one request, start to finish, fed `chunk` bytes at a time
struct Reply {
  int status = 0;
  std::string body;
  bool closed = false, aborted = false;
  size_t peak = 0;   // the most the server held for it, over what it held before
};
static Reply exchange(const std::string &raw, size_t chunk = 1460, const std::string *file = nullptr) {
  g_seen = Seen();
  g_seen.files.reserve(8);
  g_seen.expect = file;
  const size_t base = g_live;
  g_peak = g_live;
  AsyncClient *c = new AsyncClient();
  AsyncServer::last()->accept(c);
  for (size_t i = 0; i < raw.size() && !c->closed; i += chunk) c->feed(raw.data() + i, std::min(chunk, raw.size() - i));
  for (int k = 0; k < 64 && !c->closed; k++) c->ackAll();
  Reply r;
  r.closed = c->closed;
  r.aborted = c->aborted;
  if (c->out.compare(0, 9, "HTTP/1.1 ") == 0) r.status = atoi(c->out.c_str() + 9);
  const size_t at = c->out.find("\r\n\r\n");
  if (at != std::string::npos) r.body = c->out.substr(at + 4);
  c->disconnect();   // as AsyncTCP does after a close: the request, and c, are deleted here
  r.peak = g_peak - base;
  return r;
}

static const std::string B = "nomadtestboundary";
static std::string field(const std::string &name, const std::string &value) {
  return "--" + B + "\r\nContent-Disposition: form-data; name=\"" + name + "\"\r\n\r\n" + value + "\r\n";
}
static std::string filePart(const std::string &name, const std::string &filename, const std::string &bytes) {
  return "--" + B + "\r\nContent-Disposition: form-data; name=\"" + name + "\"; filename=\"" + filename +
         "\"\r\nContent-Type: application/octet-stream\r\n\r\n" + bytes + "\r\n";
}
static std::string end() { return "--" + B + "--\r\n"; }
static std::string post(const std::string &path, const std::string &body,
                        const std::string &type = "multipart/form-data; boundary=" + B) {
  return "POST " + path + " HTTP/1.1\r\nHost: 192.168.4.1\r\nContent-Type: " + type +
         "\r\nContent-Length: " + std::to_string(body.size()) + "\r\n\r\n" + body;
}
static std::string bytes(size_t n, unsigned seed = 1) {
  std::string s(n, 0);
  for (size_t i = 0; i < n; i++) { seed = seed * 1103515245u + 12345u; s[i] = (char)(seed >> 16); }
  return s;
}

int main() {
  AsyncWebServer server(80);
  routes(server);
  server.begin();
  const size_t BOUND = 40 * 1024;   // what a request may hold: the limits, Strings' slack, the request itself

  // --- a real upload: the page's FormData (nomad-utils.js), "dir" first, then the file
  {
    const std::string file = bytes(100 * 1024);
    const std::string body = field("dir", "/Gallery") + filePart("file", "IMG_0001.jpg", file) + end();
    for (size_t chunk : {(size_t)1460, (size_t)536, (size_t)7}) {
      Reply r = exchange(post("/upload?dir=/Gallery&total=102400&offset=0", body), chunk, &file);
      T(r.status == 200 && r.body == "{\"status\":\"done\"}");
      T(g_seen.same && g_seen.got == file.size());                    // byte for byte
      T(g_seen.files.size() == 1 && g_seen.files[0] == "IMG_0001.jpg" && g_seen.finals == 1);
      T(g_seen.post["dir"] == "/Gallery");
      T(r.peak < BOUND);
    }
    // a 20 MB file: the limit lets /upload's multipart through, and nothing grows with it
    const std::string film = bytes(20 * 1024 * 1024, 7);
    Reply r = exchange(post("/upload", field("dir", "/Files") + filePart("file", "film.mp4", film) + end()), 5744, &film);
    T(r.status == 200 && g_seen.same && g_seen.got == film.size() && g_seen.finals == 1);
    T(r.peak < BOUND);
  }
  // long but real: a 1,000-byte folder and a 255-character name in three-byte UTF-8 (765 bytes)
  {
    std::string name;
    for (int i = 0; i < 255; i++) name += "\xE6\x97\xA5";
    const std::string dir = "/Files/" + std::string(993, 'd');
    Reply r = exchange(post("/upload", field("dir", dir) + filePart("file", name, "x") + end()));
    T(r.status == 200 && g_seen.files.size() == 1 && g_seen.files[0] == name && g_seen.post["dir"] == dir);
  }

  // --- NOMAD_WS_MAX_FIELD: a non-file part's value
  {
    Reply r = exchange(post("/upload", field("dir", std::string(2048, 'a')) + filePart("file", "a.txt", "hi") + end()));
    T(r.status == 200 && g_seen.post["dir"].size() == 2048);        // 2048: kept
    for (size_t chunk : {(size_t)1460, (size_t)1}) {
      r = exchange(post("/upload", field("dir", std::string(2049, 'a')) + filePart("file", "a.txt", "hi") + end()), chunk);
      T(r.status == 413 && r.body == "{\"error\":\"Too large\"}");  // 2049: refused
      T(g_seen.requests == 0 && g_seen.middleware == 0 && g_seen.files.empty());   // nothing saw it
    }
    // a field that ends in what looks like the start of a boundary still counts every byte
    r = exchange(post("/upload", field("dir", std::string(2046, 'a') + "\r\n--" + B.substr(0, 5)) + end()));
    T(r.status == 413);
    // the attack: one part of 4 MB from any phone. Before the limit it took 4 MB.
    r = exchange(post("/upload", field("x", std::string(4 * 1024 * 1024, 'A')) + end()), 5744);
    T(r.status == 413 && r.peak < BOUND);
    // a field after the file: the upload answered first, and its answer stands
    r = exchange(post("/upload", filePart("file", "a.txt", "hi") + field("late", std::string(5000, 'z')) + end()));
    T(r.status == 200 && g_seen.finals == 1 && g_seen.requests == 0);
  }

  // --- NOMAD_WS_MAX_LINE: a part's header line
  {
    const std::string pad4096 = "Content-Disposition: form-data; name=\"dir\"; x=\"" + std::string(4096 - 48, 'p') + "\"";
    T(pad4096.size() == 4096);
    Reply r = exchange(post("/upload", "--" + B + "\r\n" + pad4096 + "\r\n\r\n/Gallery\r\n" + filePart("file", "a.txt", "hi") + end()));
    T(r.status == 200 && g_seen.finals == 1);                        // 4096 bytes: kept
    r = exchange(post("/upload", "--" + B + "\r\n" + pad4096 + "q\r\n\r\n/Gallery\r\n" + end()));
    T(r.status == 413 && g_seen.requests == 0);                      // 4097: refused
    // one header line of 4 MB, never ended
    r = exchange(post("/upload", "--" + B + "\r\nX-Pad: " + std::string(4 * 1024 * 1024, 'H') + "\r\n\r\n" + end()), 5744);
    T(r.status == 413 && r.peak < BOUND);
    // many header lines of 4 KB each in one part: each is dropped, only one is ever held
    std::string many = "--" + B + "\r\nContent-Disposition: form-data; name=\"dir\"\r\n";
    for (int i = 0; i < 500; i++) many += "X-Pad: " + std::string(4000, 'h') + "\r\n";
    r = exchange(post("/upload", many + "\r\n/Gallery\r\n" + filePart("file", "a.txt", "hi") + end()));
    T(r.status == 200 && r.peak < BOUND);
  }

  // --- NOMAD_WS_MAX_FORM: everything the parts keep, in all
  {
    std::string body;
    for (int i = 0; i < 40; i++) body += field("f" + std::to_string(i), std::string(250, 'v'));
    Reply r = exchange(post("/upload", body + end()));
    T(r.status == 413 && g_seen.requests == 0 && r.peak < BOUND);   // 40 x 250 bytes: past 8 KB
    body.clear();
    for (int i = 0; i < 20; i++) body += field("f" + std::to_string(i), std::string(250, 'v'));
    r = exchange(post("/upload", body + filePart("file", "a.txt", "hi") + end()));
    T(r.status == 200 && g_seen.post.size() == 20);                  // 20 x 250: fine
    // 48 parameters of a 2 KB value each: what the parameter cap alone would allow (~100 KB)
    body.clear();
    for (int i = 0; i < 48; i++) body += field("f" + std::to_string(i), std::string(2048, 'v'));
    r = exchange(post("/upload", body + end()));
    T(r.status == 413 && r.peak < BOUND);
    // long part names cost too: 48 of 4,000 bytes would be ~190 KB
    body.clear();
    for (int i = 0; i < 48; i++) body += field(std::string(3990, 'n') + std::to_string(i), "v");
    r = exchange(post("/upload", body + end()));
    T(r.status == 413 && r.peak < BOUND);
    // file parts with long names: the budget is taken before the upload handler hears of one
    body.clear();
    for (int i = 0; i < 4; i++) body += filePart("file", std::string(3000, 'f') + std::to_string(i), "x");
    r = exchange(post("/upload", body + end()));
    T(r.status == 200 && g_seen.files.size() == 1);                  // the first; then over
    // one file part repeating its Content-Disposition line: each repeat is counted
    body = "--" + B + "\r\n";
    for (int i = 0; i < 40; i++) body += "Content-Disposition: form-data; name=\"file\"; filename=\"" + std::string(400, 'r') + "\"\r\n";
    r = exchange(post("/upload", body + "\r\nx\r\n" + end()));
    T(r.status == 413 && g_seen.files.empty() && r.peak < BOUND);
  }

  // --- NomadLimitHandler: only /upload takes a multipart body past 16 KB
  {
    const std::string big = field("filename", "/Files/x") + field("pad", std::string(2000, 'p')) +
                            filePart("file", "f.bin", bytes(20 * 1024)) + end();
    Reply r = exchange(post("/delete", big));
    T(r.status == 413 && g_seen.requests == 0);                      // a form route: 16 KB
    r = exchange(post("/delete", field("filename", "/Files/x") + end()));
    T(r.status == 200 && g_seen.post["filename"] == "/Files/x");     // small: parsed as before
    r = exchange(post("/delete", field("filename", std::string(3000, 'x')) + end()));
    T(r.status == 413 && g_seen.requests == 0);                      // small body, field too big
    r = exchange(post("/upload", big, "MULTIPART/form-data; boundary=" + B));
    T(r.status == 200 && g_seen.got == 20 * 1024);                   // the type in any case
    r = exchange(post("/upload", bytes(20 * 1024), "application/octet-stream"));
    T(r.status == 413);                                              // /upload, but not multipart
    r = exchange(post("/upload/x", big));
    T(r.status == 413);                                              // only /upload itself
    r = exchange(post("/api/update/stage?i=0&path=/a.js", bytes(100 * 1024), "application/octet-stream"));
    T(r.status == 200 && r.body == "102400");                        // the stages still stream
    // ...but only raw bytes: as a form, the server parses the body into one growing String
    r = exchange(post("/api/update/stage", "a=" + std::string(4 * 1024 * 1024, 'A'), "application/x-www-form-urlencoded"), 5744);
    T(r.status == 413 && r.peak < BOUND);
    r = exchange(post("/api/firmware/stage", "a=" + std::string(4 * 1024 * 1024, 'A'), "text/plain"), 5744);
    T(r.status == 413 && r.peak < BOUND);
    r = exchange(post("/api/update/stage", field("x", "y") + filePart("f", "a.js", bytes(20 * 1024)) + end()));
    T(r.status == 413);
  }

  // --- a route whose body handler answers: a request it never got is answered 400, not left
  {
    Reply r = exchange(post("/old/onoff", "", "application/json"));
    T(r.status == 501 && g_seen.bodies == 0);                        // before: the library's fallback
    r = exchange(post("/led/onoff", "", "application/json"));
    T(r.status == 400 && r.body == "{\"error\":\"Missing JSON body\"}" && g_seen.bodies == 0);
    r = exchange(post("/led/onoff", "enabled=1", "application/x-www-form-urlencoded"));
    T(r.status == 400 && g_seen.bodies == 0);                        // a form never reaches the body handler
    r = exchange(post("/led/onoff", "{\"enabled\":true}", "application/json"));
    T(r.status == 200 && r.body == "LED toggled" && g_seen.requests == 1);   // its answer stands
    r = exchange(post("/led/onoff", "x", "application/json"));
    T(r.status == 400 && r.body == "Invalid JSON");                  // the body handler's own 400
    r = exchange(post("/upload", field("dir", "/Gallery") + end()));
    T(r.status == 400 && r.body == "{\"error\":\"Missing or incomplete file\"}");   // no file part
    const std::string half = bytes(3000);   // past the parser's 1,460-byte buffer, so the handler starts it
    r = exchange(post("/upload", field("dir", "/Gallery") + filePart("file", "a.txt", half)), 1460, &half);
    T(r.status == 400 && g_seen.files.size() == 1 && g_seen.finals == 0 && g_seen.same);   // no closing boundary
    r = exchange(post("/upload", "", "multipart/form-data; boundary=" + B));
    T(r.status == 400);                                              // no body at all
  }

  printf("%d passed, %d failed\n", g_pass, g_fail);
  return g_fail ? 1 : 0;
}
