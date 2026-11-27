// NomadCast.h - Play on TV: the device side of the Cast sender (docs/play-on-tv.md).
//
// The protocol is NomadCastCore.h's; this file gives it a TLS socket and a task, finds the
// Chromecasts, and answers the pages:
//   GET  /api/cast/status    what the TV is doing (and keeps the remote's connection 20 s more)
//   GET  /api/cast/devices   the Chromecasts on the network (a 3 s search when the list is old)
//   POST /api/cast/play      body={device, file, title, start, sub, subName, image}
//   POST /api/cast/control   body={cmd: play|pause|seek|stop|volume|mute|subs, t, level, on}
//   GET  /api/cast/sub       the cast film's subtitle, as WebVTT (made when the film was cast)
//   GET  /api/cast/debug     the admin's: what was found and left out, failures, the TV's requests
// Visitor routes: the front handler already refuses writes from other sites. Off (403) until
// the admin turns on settings.castEnabled; WiFi Mode only (409). /api/cast/status answers 200
// {"enabled":false} instead, and /api/cast/sub is never 409 (docs/play-on-tv.md, The routes).
//
// The rules it keeps (the design rules' exceptions, docs/play-on-tv.md):
//   - a task only while there is a command or a connection; a connection only while a command
//     runs or a remote has asked for the status in the last CAST_REMOTE_MS. With Play on TV off,
//     nothing here runs.
//   - it connects only to a Chromecast it found, or the admin's saved address, and only when
//     nomadcast::deviceCheck allows it (Travel's own subnet, not Travel, not the router, port
//     8009), asked again just before each connection: neither a visitor nor anything that
//     answers mDNS can point it anywhere else
//   - its TLS memory is in PSRAM (castCalloc): the film the TV fetches can't be paused for it
//   - never a CLOSE (NomadCastCore.h): dropping the connection leaves the film playing
//   - CORS only for https://www.gstatic.com, only on the film and subtitle being cast
#pragma once
#include <ESPmDNS.h>
#include <NetworkClientSecure.h>
#include <esp_heap_caps.h>
#include <mbedtls/platform.h>
#include <memory>
#include <new>
#include <deque>
#include <stdarg.h>
#include "NomadCastCore.h"


static const uint32_t CAST_REMOTE_MS = 20000;      // a remote that asked within this keeps the connection
static const uint32_t CAST_LIST_MS = 60000;        // a device list older than this is searched again
static const int CAST_MAX_DEVICES = 8;
static const int CAST_MAX_ANSWERS = 32;            // mDNS answers looked at in one search
static const size_t CAST_NAME_MAX = 64;            // bytes of a TV's name kept (mDNS allows 255)
static const size_t CAST_SUB_MAX = 1024 * 1024;    // a subtitle file bigger than this isn't cast
static const char *const CAST_ORIGIN = "https://www.gstatic.com";   // where Google's receiver runs

// ---------------------------------------------------------------- addresses

bool nomadCastHostOk(const String &h) {
  if (!h.length()) return true;
  uint8_t ip[4];
  if (!nomadParseIPv4(h.c_str(), h.length(), ip)) return false;
  return ip[0] != 0 && ip[0] != 127 && ip[0] < 224;   // not "this", loopback, multicast or reserved
}

// ---------------------------------------------------------------- state

struct CastDevice {
  String name, model;
  IPAddress ip;
  uint16_t port = nomadcast::CAST_PORT;
  bool saved = false;   // the admin's address
};

// An mDNS answer the last search left out, and why: a nomadcast::DeviceVerdict, or one of these.
// Plain bytes, kept in PSRAM beside the list, for /api/cast/debug.
enum : uint8_t { CAST_SKIP_NO_ADDRESS = 100, CAST_SKIP_GROUP, CAST_SKIP_NO_VIDEO, CAST_SKIP_DUPLICATE, CAST_SKIP_FULL };
struct CastSkipped {
  char name[48];
  uint8_t ip[4];
  uint16_t port;
  uint8_t why;
};

static const char *castSkipText(uint8_t why) {
  switch (why) {
    case CAST_SKIP_NO_ADDRESS: return "no address";
    case CAST_SKIP_GROUP: return "a speaker group";
    case CAST_SKIP_NO_VIDEO: return "no video out";
    case CAST_SKIP_DUPLICATE: return "listed already";
    case CAST_SKIP_FULL: return "the list is full";
  }
  return nomadcast::deviceVerdictText((nomadcast::DeviceVerdict)why);
}

enum CastKind : uint8_t { CAST_DISCOVER, CAST_PLAY, CAST_CONTROL, CAST_REFRESH, CAST_OFF };

struct CastCmd {
  CastKind kind = CAST_REFRESH;
  IPAddress ip;
  uint16_t port = nomadcast::CAST_PORT;
  String deviceName;
  String file, title, sub, subName, image;
  double start = 0;
  bool subOn = false;     // PLAY: show the subtitles from the start
  String cmd;             // CONTROL: play, pause, seek, stop, volume, mute, subs
  double t = 0, level = 0;
  bool on = false;
};

struct CastStatus {
  String state = "idle";  // idle, connecting, loading, playing, paused, buffering, ended, error
  String error;
  String deviceName;
  IPAddress ip;
  uint16_t port = nomadcast::CAST_PORT;
  String file, title, sub, url;
  double time = 0, duration = 0;
  uint32_t at = 0;        // millis() when time was read
  double volume = 1;
  bool volKnown = false, muted = false, hasSubs = false, subsOn = false;
  bool busy = false;      // a command is running
  // the last error the TV sent for this film (nomadcast::TvError): its type, code and reason
  String tvErrType, tvErrReason;
  long tvErrCode = 0;
};

static SemaphoreHandle_t s_castLock = nullptr;
static TaskHandle_t s_castTask = nullptr;
static std::deque<CastCmd *> s_castQueue;
static CastStatus s_cast;
static CastDevice *s_castDevices = nullptr;   // CAST_MAX_DEVICES of them, in PSRAM, made at the first search
static int s_castDeviceCount = 0;
static CastSkipped *s_castSkipped = nullptr;  // CAST_MAX_DEVICES of them, in PSRAM, made with the list
static int s_castSkippedCount = 0, s_castAnswers = 0;
static uint32_t s_castListAt = 0;
static volatile bool s_castScanning = false;
static volatile uint32_t s_castLastPoll = 0;
static std::shared_ptr<const std::string> s_castVtt;   // the cast film's subtitle, WebVTT
static bool s_castAllocInstalled = false;
static volatile uint32_t s_castLockMiss = 0;   // the lock not taken in time, since boot (/api/cast/debug)

// The lock on everything above that the routes and the cast task share. Nothing shared is read
// or written without it held (s_castScanning, one word, aside): a route on the network task
// waits at most CAST_LOCK_NET_MS (that task must never wait long) and answers 503 if it didn't
// get it; the cast task waits CAST_LOCK_TASK_MS and, on a miss, leaves that update out. Every
// miss is counted and logged.
static const uint32_t CAST_LOCK_NET_MS = 500, CAST_LOCK_TASK_MS = 2000;
struct CastLock {
  bool held;
  explicit CastLock(uint32_t waitMs = CAST_LOCK_NET_MS)
      : held(s_castLock && xSemaphoreTake(s_castLock, pdMS_TO_TICKS(waitMs)) == pdTRUE) {
    if (!held && s_castLock) {
      s_castLockMiss = s_castLockMiss + 1;
      Serial.printf("[Cast] lock not taken in %u ms (%u times since boot)\n", (unsigned)waitMs, (unsigned)s_castLockMiss);
    }
  }
  ~CastLock() { if (held) xSemaphoreGive(s_castLock); }
  CastLock(const CastLock &) = delete;
  CastLock &operator=(const CastLock &) = delete;
};
// the cast task's own updates
struct CastTaskLock : CastLock {
  CastTaskLock() : CastLock(CAST_LOCK_TASK_MS) {}
};

static bool castOn() { return settings.castEnabled && g_staMode && WiFi.status() == WL_CONNECTED; }

// nomadcast::deviceCheck against Travel's WiFi Mode interface as it is now
static nomadcast::DeviceVerdict castCheckDevice(const IPAddress &ip, uint16_t port) {
  if (!g_staMode || WiFi.status() != WL_CONNECTED) return nomadcast::DEVICE_NO_NETWORK;
  const IPAddress self = WiFi.localIP(), mask = WiFi.subnetMask(), gw = WiFi.gatewayIP();
  uint8_t a[4], s[4], m[4], g[4];
  for (int i = 0; i < 4; i++) { a[i] = ip[i]; s[i] = self[i]; m[i] = mask[i]; g[i] = gw[i]; }
  return nomadcast::deviceCheck(a, port, s, m, g);
}

// At most `max` bytes of s, cut on a character boundary (an mDNS name can be 255 bytes)
static String castCut(const String &s, size_t max) {
  if (s.length() <= max) return s;
  size_t n = max;
  while (n > 0 && ((uint8_t)s[n] & 0xc0) == 0x80) n--;
  return s.substring(0, n);
}

// ---------------------------------------------------------------- what went wrong

// The serial log says why each failure happened; the last few also stay for /api/cast/debug (the
// admin's), with the start of the receiver's last message. Plain bytes in one PSRAM block, made
// the first time it is needed and kept (a few KB); its own lock, so the network task never
// waits on the cast task's for it.
static const int CAST_DBG_ERRORS = 8, CAST_DBG_REQUESTS = 12;
struct CastDbgError {
  uint32_t at;                                  // millis()
  char text[224];                               // a TLS failure's line, mbedTLS's words included, fits
  char raw[nomadcast::Session::LAST_IN + 1];    // what the receiver last said, if anything
};
// A request the Chromecast made of Travel (castWatch): what a real receiver asked for, and what
// it was answered, is most of what can go wrong once the TV has the URL.
struct CastDbgRequest {
  uint32_t at, from;                            // millis(); its address
  uint16_t code;                                // what Travel answered (0: not known yet)
  char method[8];
  char path[72];                                // the file asked for, or the route
  char range[40], origin[40], ua[112];
};
struct CastDebug {
  CastDbgError err[CAST_DBG_ERRORS];
  uint8_t errNext, errCount;
  uint32_t errTotal;
  CastDbgRequest req[CAST_DBG_REQUESTS];
  uint8_t reqNext, reqCount;
  uint32_t reqTotal;
  // the last TLS connection: when, how long the handshake took, and how it ended
  uint32_t tlsAt, tlsMs;
  int32_t tlsErr;                               // NetworkClientSecure::lastError, 0 when it connected
  char tlsText[80];
  bool tlsTried;
  // what the sessions refused, since boot (nomadcast::Session)
  uint32_t jsonRefused, framesSkipped, lastSkipped;
  uint8_t lastRefusal;                          // nomadcast::JsonRefusal
};
static CastDebug *s_castDbg = nullptr;
static SemaphoreHandle_t s_castDbgLock = nullptr;

// The store, made on first use; nullptr without PSRAM (the serial log still has everything).
// Call with s_castDbgLock held.
static CastDebug *castDbg() {
  if (!s_castDbg) s_castDbg = static_cast<CastDebug *>(heap_caps_calloc(1, sizeof(CastDebug), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
  return s_castDbg;
}
struct CastDbgLock {
  bool held;
  explicit CastDbgLock(uint32_t waitMs) : held(s_castDbgLock && xSemaphoreTake(s_castDbgLock, pdMS_TO_TICKS(waitMs)) == pdTRUE) {}
  ~CastDbgLock() { if (held) xSemaphoreGive(s_castDbgLock); }
  CastDbgLock(const CastDbgLock &) = delete;
  CastDbgLock &operator=(const CastDbgLock &) = delete;
};

// A failure: to the serial log, and into the store. raw: the receiver's last message, or nullptr.
static void castFail(const char *raw, const char *fmt, ...) __attribute__((format(printf, 2, 3)));
static void castFail(const char *raw, const char *fmt, ...) {
  char text[sizeof(CastDbgError::text)];
  va_list ap;
  va_start(ap, fmt);
  vsnprintf(text, sizeof(text), fmt, ap);
  va_end(ap);
  Serial.printf("[Cast] %s\n", text);
  if (raw && *raw) Serial.printf("[Cast]   the TV last said: %s\n", raw);
  CastDbgLock l(200);
  CastDebug *d = l.held ? castDbg() : nullptr;
  if (!d) return;
  CastDbgError &e = d->err[d->errNext];
  e.at = millis();
  strlcpy(e.text, text, sizeof(e.text));
  strlcpy(e.raw, raw ? raw : "", sizeof(e.raw));
  d->errNext = (uint8_t)((d->errNext + 1) % CAST_DBG_ERRORS);
  if (d->errCount < CAST_DBG_ERRORS) d->errCount++;
  d->errTotal++;
}

static void castDbgTls(uint32_t ms, int32_t err, const char *text) {
  CastDbgLock l(200);
  CastDebug *d = l.held ? castDbg() : nullptr;
  if (!d) return;
  d->tlsTried = true;
  d->tlsAt = millis();
  d->tlsMs = ms;
  d->tlsErr = err;
  strlcpy(d->tlsText, text ? text : "", sizeof(d->tlsText));
}

// The cast task's stack: the least it has had spare, over every run since boot (bytes;
// UINT32_MAX until it has run), set by the task itself after each command and as it ends
static const uint32_t CAST_STACK = 12 * 1024;
static volatile uint32_t s_castStackLeast = UINT32_MAX;
static void castNoteStack() {
  const uint32_t spare = (uint32_t)uxTaskGetStackHighWaterMark(nullptr);   // bytes, on this FreeRTOS
  if (spare < s_castStackLeast) s_castStackLeast = spare;
}

// The device being cast to (its address as lwIP keeps it), for castWatch; 0: none yet
static volatile uint32_t s_castDbgTv = 0;

// What the session refused (counted once, when it ends)
static void castDbgSession(const nomadcast::Session &ses) {
  if (!ses.refused() && !ses.skipped()) return;
  CastDbgLock l(200);
  CastDebug *d = l.held ? castDbg() : nullptr;
  if (!d) return;
  d->jsonRefused += ses.refused();
  if (ses.refused()) d->lastRefusal = (uint8_t)ses.lastRefusal();
  d->framesSkipped += ses.skipped();
  if (ses.skipped()) d->lastSkipped = ses.lastSkipped();
}

// ---------------------------------------------------------------- TLS memory in PSRAM

// mbedTLS's allocator for the whole firmware: the cast task's allocations (its two 16 KB
// record buffers and the contexts) go to PSRAM; everyone else's (the WiFi supplicant, the
// firmware pull, the sign-in's hashing) where they went before: what the IDF's own
// esp_mbedtls_mem_calloc does in this build (CONFIG_MBEDTLS_INTERNAL_MEM_ALLOC). heap_caps_free
// frees from either.
#if !CONFIG_MBEDTLS_INTERNAL_MEM_ALLOC
#error "NomadCast.h's castCalloc copies CONFIG_MBEDTLS_INTERNAL_MEM_ALLOC: check what the IDF's esp_mem.c does now"
#endif
static void *castCalloc(size_t n, size_t size) {
  const TaskHandle_t t = s_castTask;
  // the cast task: PSRAM or nothing (design rule 5: no silent fall back to internal RAM). Short
  // of PSRAM, the handshake fails and the page says the TV couldn't be reached.
  if (t && xTaskGetCurrentTaskHandle() == t) return heap_caps_calloc(n, size, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
  return heap_caps_calloc(n, size, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
}
static void castFree(void *p) { heap_caps_free(p); }

// The Cast channel's buffer and the JSON reader's values (NomadCastCore.h's memAlloc): PSRAM
// only, whoever asks (only the cast task does). With CONFIG_SPIRAM_MALLOC_ALWAYSINTERNAL each
// small std::string and vector would otherwise come from internal RAM first, and a status every
// 5 s, or a hostile frame of small values, would be paid for by the films. Short of PSRAM the
// message is dropped and the TV can't be reached (design rule 5: no fallback to internal RAM).
static void *castPsramAlloc(size_t n) { return heap_caps_malloc(n ? n : 1, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT); }

// ---------------------------------------------------------------- the socket

class CastTls : public nomadcast::Transport {
 public:
  NetworkClientSecure c;
  bool open(const IPAddress &ip, uint16_t port) {
    c.setInsecure();              // a Chromecast's certificate is its own, self-signed
    c.setHandshakeTimeout(10);    // seconds
    return c.connect(ip, port, 5000) == 1;
  }
  bool write(const uint8_t *p, size_t n) override { return c.write(p, n) == n; }
  int read(uint8_t *p, size_t n, uint32_t waitMs) override {
    const uint32_t t0 = ::millis();
    for (;;) {
      const int a = c.available();
      if (a > 0) {
        const int r = c.read(p, n < (size_t)a ? n : (size_t)a);
        return r > 0 ? r : 0;
      }
      if (!c.connected()) return -1;
      if (::millis() - t0 >= waitMs) return 0;
      vTaskDelay(pdMS_TO_TICKS(10));
    }
  }
  uint32_t millis() override { return ::millis(); }
};

// ---------------------------------------------------------------- what the pages read

static String castJsonStr(const String &s) {
  std::string o;
  nomadcast::jsonStr(o, std::string(s.c_str(), s.length()));
  return String(o.c_str());
}

// false: the lock wasn't taken in time (the route answers 503, and the remote asks again)
static bool castStatusJson(String &o) {
  CastLock l;
  if (!l.held) return false;
  const CastStatus &c = s_cast;
  double t = c.time;
  if (c.state == "playing" && c.at) t += (millis() - c.at) / 1000.0;
  if (c.duration > 0 && t > c.duration) t = c.duration;
  std::string n;
  o = "{\"enabled\":true,\"state\":" + castJsonStr(c.state) + ",\"busy\":" + (c.busy ? "true" : "false");
  o += ",\"error\":" + castJsonStr(c.error);
  if (c.ip != IPAddress()) o += ",\"device\":{\"name\":" + castJsonStr(c.deviceName) + ",\"ip\":\"" + c.ip.toString() + "\"}";
  o += ",\"file\":" + castJsonStr(c.file) + ",\"title\":" + castJsonStr(c.title) + ",\"sub\":" + castJsonStr(c.sub);
  n.clear(); nomadcast::jsonNum(n, t); o += ",\"time\":"; o += n.c_str();
  n.clear(); nomadcast::jsonNum(n, c.duration); o += ",\"duration\":"; o += n.c_str();
  n.clear(); nomadcast::jsonNum(n, c.volume); o += ",\"volume\":"; o += n.c_str();
  o += String(",\"volKnown\":") + (c.volKnown ? "true" : "false") + ",\"muted\":" + (c.muted ? "true" : "false");
  o += String(",\"hasSubs\":") + (c.hasSubs ? "true" : "false") + ",\"subs\":" + (c.subsOn ? "true" : "false");
  // the TV's own error for this film, as it sent it (ERROR, LOAD_FAILED ...): what to look up
  if (c.tvErrType.length())
    o += ",\"tvError\":{\"type\":" + castJsonStr(c.tvErrType) + ",\"code\":" + String(c.tvErrCode) + ",\"reason\":" + castJsonStr(c.tvErrReason) + "}";
  o += "}";
  return true;
}

// ---------------------------------------------------------------- the queue and the task

static void castTaskMain(void *);

// Hand a command to the cast task, making the task if there isn't one. Commands that a newer
// one makes pointless are dropped: a new film replaces what's waiting, a seek or a volume the
// one before it. false: no memory for the task (the caller answers 503).
static bool castEnqueue(CastCmd *c) {
  CastLock l;
  if (!l.held) { delete c; return false; }
  for (auto it = s_castQueue.begin(); it != s_castQueue.end();) {
    CastCmd *o = *it;
    const bool drop = (c->kind == CAST_PLAY && (o->kind == CAST_PLAY || o->kind == CAST_CONTROL || o->kind == CAST_REFRESH)) ||
                      (c->kind == CAST_CONTROL && o->kind == CAST_CONTROL && o->cmd == c->cmd &&
                       (c->cmd == "seek" || c->cmd == "volume")) ||
                      (c->kind == o->kind && (c->kind == CAST_REFRESH || c->kind == CAST_DISCOVER)) ||
                      c->kind == CAST_OFF;
    if (drop) { delete o; it = s_castQueue.erase(it); } else ++it;
  }
  if (s_castQueue.size() >= 8) { delete c; return false; }
  s_castQueue.push_back(c);
  if (!s_castTask) {
    if (!s_castAllocInstalled) {
      mbedtls_platform_set_calloc_free(castCalloc, castFree);
      s_castAllocInstalled = true;
    }
    // internal stack, like the firmware pull: mbedTLS's hardware AES and SHA may DMA from it.
    // Priority 1 on core 1, below the streaming task.
    TaskHandle_t h = nullptr;
    if (xTaskCreatePinnedToCore(castTaskMain, "CastTask", CAST_STACK, nullptr, 1, &h, 1) != pdPASS) {
      s_castQueue.pop_back();
      delete c;
      return false;
    }
    s_castTask = h;
  } else {
    xTaskNotifyGive(s_castTask);
  }
  return true;
}

static CastCmd *castTake() {
  CastTaskLock l;
  if (!l.held || s_castQueue.empty()) return nullptr;
  CastCmd *c = s_castQueue.front();
  s_castQueue.pop_front();
  return c;
}

static void castSetState(const char *state, const String &error = String()) {
  CastTaskLock l;
  if (!l.held) return;
  s_cast.state = state;
  s_cast.error = error;
}

static String castFriendly(const std::string &e) {
  if (e.empty()) return "Something went wrong with the TV";
  String s(e.c_str());
  s.setCharAt(0, toupper(s.charAt(0)));
  return s;
}

// Every failure before the device has said anything in Cast (no TLS, no answer, or an address
// the device rule refused) reads the same to the pages: anything on the network can name a
// "Chromecast", so the status mustn't tell it which addresses answer. The serial log and
// /api/cast/debug have the reason.
static String castReach(const String &name) {
  return "Couldn't reach " + name + ". Is it on the same WiFi as " NOMAD_APP_NAME "?";
}

// A TV error in words, with its code (nomadcast::tvErrorText)
static String castTvText(long code) {
  return String(nomadcast::tvErrorText(code)) + " (TV error " + String(code) + ")";
}

// What the pages read when a command failed: "couldn't reach" until the device has spoken Cast;
// then the TV's own error, if it sent one since `seen`; else the session's words.
static String castFailText(const nomadcast::Session &ses, const String &name, uint32_t seen) {
  if (!ses.heard()) return castReach(name);
  if (ses.tvErr.count != seen && ses.tvErr.code) return castTvText(ses.tvErr.code);
  return castFriendly(ses.error());
}

// The TV's errors since the last look: logged, and kept with the film for the status
static uint32_t s_castTvSeen = 0;
static void castNoteTv(const nomadcast::Session &ses) {
  if (ses.tvErr.count == s_castTvSeen) return;
  s_castTvSeen = ses.tvErr.count;
  const nomadcast::TvError &e = ses.tvErr;
  castFail(ses.lastIn().c_str(), "the TV sent %s (detailedErrorCode %ld%s%s)", e.type.c_str(), e.code, e.reason.length() ? ", " : "",
           e.reason.c_str());
  CastTaskLock l;
  if (!l.held) return;
  s_cast.tvErrType = e.type.c_str();
  s_cast.tvErrCode = e.code;
  s_cast.tvErrReason = e.reason.c_str();
}

// What the session heard, into what the pages read.
static void castPublish(const nomadcast::Session &ses) {
  CastTaskLock l;
  if (!l.held) return;
  CastStatus &c = s_cast;
  const nomadcast::ReceiverStatus &rs = ses.rs;
  const nomadcast::MediaStatus &ms = ses.ms;
  if (rs.volKnown) { c.volume = rs.volume; c.muted = rs.muted; c.volKnown = true; }
  const bool ours = ms.have && (ms.contentId.empty() || c.url.isEmpty() || c.url.equals(ms.contentId.c_str()));
  if (!rs.appRunning || !ms.have || !ours) {
    // the player went (stopped on the TV, another app, the TV's own timeout): nothing to remote
    if (c.state != "idle" && c.state != "error" && c.state != "ended") c.state = "idle";
    c.hasSubs = c.subsOn = false;
    return;
  }
  const std::string &ps = ms.playerState;
  if (ps == "PLAYING") c.state = "playing";
  else if (ps == "PAUSED") c.state = "paused";
  else if (ps == "BUFFERING" || ps == "LOADING") c.state = "buffering";
  else if (ps == "IDLE") {
    if (ms.idleReason == "FINISHED") c.state = "ended";
    else if (ms.idleReason == "ERROR") {
      c.state = "error";
      c.error = c.tvErrCode ? castTvText(c.tvErrCode) : String("The TV couldn't play this film (is it H.264 or VP9 video?)");
    }
    else c.state = "idle";
  }
  c.time = ms.currentTime;
  c.at = millis();
  if (ms.hasDuration) c.duration = ms.duration;
  c.hasSubs = ms.hasSubs;
  c.subsOn = ms.subsOn;
  if (c.state != "error") c.error = "";
}

// The subtitle, read and made WebVTT here (not in the route: the card is slow and the network
// task mustn't wait). Kept in PSRAM until the next film.
static bool castLoadSub(const String &path) {
  std::shared_ptr<const std::string> vtt;
  if (path.length()) {
    std::string raw;
    bool ok = false;
    if (!sdMutex || xSemaphoreTake(sdMutex, pdMS_TO_TICKS(3000)) == pdTRUE) {
      File f = SD_MMC.open(path, FILE_READ);
      if (f && !f.isDirectory() && f.size() > 0 && f.size() <= CAST_SUB_MAX) {
        raw.resize(f.size());
        ok = f.read((uint8_t *)&raw[0], raw.size()) == raw.size();
      }
      if (f) f.close();
      if (sdMutex) xSemaphoreGive(sdMutex);
    }
    if (!ok) return false;
    String lower = path;
    lower.toLowerCase();
    vtt = std::make_shared<const std::string>(lower.endsWith(".vtt") ? nomadcast::vttAsIs(raw) : nomadcast::srtToVtt(raw));
  }
  CastTaskLock l;
  if (!l.held) return false;
  s_castVtt = vtt;
  return true;
}

static bool castFileExists(const String &path) {
  if (sdMutex && xSemaphoreTake(sdMutex, pdMS_TO_TICKS(3000)) != pdTRUE) return true;   // can't tell: let the TV try
  const bool ok = SD_MMC.exists(path);
  if (sdMutex) xSemaphoreGive(sdMutex);
  return ok;
}

static String castMediaUrl(const String &path) {
  return "http://" + nomadLocalIP().toString() + "/media?file=" + nomadQueryEncode(path);
}

static const char *castContentType(const String &path) {
  String l = path;
  l.toLowerCase();
  if (l.endsWith(".webm")) return "video/webm";
  if (l.endsWith(".mkv")) return "video/x-matroska";
  return "video/mp4";   // .mp4, .m4v, .mov: what the Default Media Receiver plays as MP4
}

static void castDiscover() {
  s_castScanning = true;   // one word, read by the list route under the lock: no lock needed to raise it
  CastDevice found[CAST_MAX_DEVICES];
  CastSkipped skipped[CAST_MAX_DEVICES];
  int n = 0, k = 0;
  const int got = MDNS.queryService("googlecast", "tcp");   // 3 s
  for (int i = 0; i < got && i < CAST_MAX_ANSWERS; i++) {
    const IPAddress a = MDNS.address(i);
    // an answer without its SRV record says no port: the Cast port is the only one allowed anyway
    const uint16_t port = MDNS.port(i) ? MDNS.port(i) : nomadcast::CAST_PORT;
    const String model = castCut(MDNS.txt(i, "md"), 48);
    String name = castCut(MDNS.txt(i, "fn"), CAST_NAME_MAX);
    if (!name.length()) name = model.length() ? model : "Chromecast";
    uint8_t why = 0;
    if (a == IPAddress()) why = CAST_SKIP_NO_ADDRESS;
    else if (model == "Google Cast Group") why = CAST_SKIP_GROUP;                     // speaker groups: no picture
    else {
      const String ca = MDNS.txt(i, "ca");
      if (ca.length() && !(ca.toInt() & 1)) why = CAST_SKIP_NO_VIDEO;               // capability bit 0: video out
      else why = (uint8_t)castCheckDevice(a, port);                                  // 0: allowed
    }
    for (int j = 0; !why && j < n; j++) if (found[j].ip == a) why = CAST_SKIP_DUPLICATE;
    if (!why && n >= CAST_MAX_DEVICES) why = CAST_SKIP_FULL;
    if (why) {
      Serial.printf("[Cast] left out %s at %s:%u: %s\n", name.c_str(), a.toString().c_str(), port, castSkipText(why));
      if (k < CAST_MAX_DEVICES) {
        CastSkipped &s = skipped[k++];
        strlcpy(s.name, name.c_str(), sizeof(s.name));
        for (int b = 0; b < 4; b++) s.ip[b] = a[b];
        s.port = port;
        s.why = why;
      }
      continue;
    }
    found[n].name = name;
    found[n].model = model;
    found[n].ip = a;
    found[n].port = port;
    n++;
  }
  CastTaskLock l;
  if (!l.held) {   // the old list stays; a search can start again
    s_castScanning = false;
    return;
  }
  if (!s_castDevices) {   // kept from here on: nothing in internal RAM until Play on TV is used
    void *mem = heap_caps_malloc(sizeof(CastDevice) * CAST_MAX_DEVICES, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if (mem) {
      s_castDevices = static_cast<CastDevice *>(mem);
      for (int i = 0; i < CAST_MAX_DEVICES; i++) new (&s_castDevices[i]) CastDevice();
    }
  }
  if (!s_castSkipped)
    s_castSkipped = static_cast<CastSkipped *>(heap_caps_calloc(CAST_MAX_DEVICES, sizeof(CastSkipped), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
  if (!s_castDevices) n = 0;
  if (!s_castSkipped) k = 0;
  for (int i = 0; i < n; i++) s_castDevices[i] = found[i];
  for (int i = 0; i < k; i++) s_castSkipped[i] = skipped[i];
  s_castDeviceCount = n;
  s_castSkippedCount = k;
  s_castAnswers = got;
  s_castListAt = millis();
  s_castScanning = false;
}

// The devices a visitor may cast to: what the search found, and the admin's saved address, each
// only while nomadcast::deviceCheck allows it on the network Travel is on now. 0, or the HTTP
// code to answer: 404 not on the list, 409 on it but not on this network, 503 busy.
static int castDeviceFor(const String &ipText, CastDevice &out) {
  IPAddress ip;
  if (!ip.fromString(ipText)) return 404;
  bool listed = false;
  {
    CastLock l;
    if (!l.held) return 503;
    for (int i = 0; i < s_castDeviceCount; i++)
      if (s_castDevices[i].ip == ip) { out = s_castDevices[i]; listed = true; break; }
  }
  IPAddress saved;
  if (!listed && settings.castHost.length() && saved.fromString(settings.castHost) && saved == ip) {
    out = CastDevice();
    out.ip = ip;
    out.name = "TV at " + settings.castHost;
    out.saved = true;
    listed = true;
  }
  if (!listed) return 404;
  return castCheckDevice(out.ip, out.port) == nomadcast::DEVICE_OK ? 0 : 409;
}

// The task's work, in a function of its own so its TLS client is destroyed before the task ends.
static void castWork() {
  std::unique_ptr<CastTls> tls;
  std::unique_ptr<nomadcast::Session> ses;
  IPAddress sesIp;
  uint16_t sesPort = 0;
  uint32_t lastAsk = 0;

  auto drop = [&]() {   // hang up: no CLOSE, the film plays on
    if (ses) castDbgSession(*ses);
    ses.reset();
    if (tls) tls->c.stop();
    tls.reset();
    sesIp = IPAddress();
  };
  auto connect = [&](const IPAddress &ip, uint16_t port) -> bool {
    if (ses && ses->alive() && sesIp == ip && sesPort == port) return true;
    drop();
    if (!castOn()) return false;
    // the device rule again, against the network as it is now (Travel may have moved networks
    // since the search, or since the film was cast and the remote came back)
    const nomadcast::DeviceVerdict v = castCheckDevice(ip, port);
    if (v != nomadcast::DEVICE_OK) {
      castFail(nullptr, "not connecting to %s:%u: %s", ip.toString().c_str(), port, nomadcast::deviceVerdictText(v));
      return false;
    }
    const uint32_t before = heap_caps_get_free_size(MALLOC_CAP_INTERNAL);
    const uint32_t t0 = millis();
    tls.reset(new CastTls());
    if (!tls->open(ip, port)) {
      // what to look at: the mbedTLS error (-1: the socket itself, refused or timed out, which
      // the time tells apart: about 0 s refused, 5 s no answer, 10 s a handshake that stalled),
      // and whether memory was short (the TLS buffers are PSRAM; the socket is internal)
      const uint32_t ms = millis() - t0;
      char e[80] = "";
      const int err = tls->c.lastError(e, sizeof(e));
      castDbgTls(ms, err, e);
      castFail(nullptr, "TLS to %s:%u failed after %u ms: %d %s; errno %d; internal free %u (largest %u), PSRAM free %u (largest %u)",
               ip.toString().c_str(), port, (unsigned)ms, err, e, errno, (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL),
               (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL), (unsigned)heap_caps_get_free_size(MALLOC_CAP_SPIRAM),
               (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_SPIRAM));
      drop();
      return false;
    }
    const uint32_t ms = millis() - t0;
    castDbgTls(ms, 0, "connected");
    Serial.printf("[Cast] connected to %s:%u in %u ms, internal free %u (was %u), PSRAM free %u\n", ip.toString().c_str(), port,
                  (unsigned)ms, (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL), (unsigned)before,
                  (unsigned)heap_caps_get_free_size(MALLOC_CAP_SPIRAM));
    ses.reset(new nomadcast::Session(*tls));
    s_castTvSeen = 0;   // a new session counts its TV errors from 0
    if (!ses->open()) {
      castFail(nullptr, "couldn't send to %s: %s", ip.toString().c_str(), ses->error().c_str());
      drop();
      return false;
    }
    sesIp = ip;
    sesPort = port;
    lastAsk = millis();
    return true;
  };

  for (;;) {
    CastCmd *raw = castTake();
    if (raw) {
      std::unique_ptr<CastCmd> c(raw);
      if (c->kind == CAST_OFF) {
        drop();
        CastTaskLock l;
        if (l.held) {
          s_cast = CastStatus();
          s_castVtt.reset();
        }
        continue;
      }
      if (c->kind == CAST_DISCOVER) { castDiscover(); continue; }
      if (!castOn()) continue;
      { CastTaskLock l; if (l.held) s_cast.busy = true; }
      if (c->kind == CAST_PLAY) {
        bool started;
        {
          CastTaskLock l;
          started = l.held;
          if (started) {
            s_cast = CastStatus();
            s_cast.state = "connecting";
            s_cast.busy = true;
            s_cast.deviceName = c->deviceName;
            s_cast.ip = c->ip;
            s_cast.port = c->port;
            s_cast.file = c->file;          // from now on the receiver may read it (nomadCastCors)
            s_cast.title = c->title;
            s_cast.sub = c->sub;
            s_cast.url = castMediaUrl(c->file);
            s_castVtt.reset();
          }
        }
        s_castDbgTv = (uint32_t)c->ip;   // its requests to /media from now on are castWatch's
        if (!started) {
          // the film couldn't be recorded as the one being cast: not played (the lock miss is logged)
        } else if (!castFileExists(c->file)) {
          castFail(nullptr, "%s isn't on the card", c->file.c_str());
          castSetState("error", "That film isn't on the card any more");
        } else if (c->sub.length() && !castLoadSub(c->sub)) {
          castFail(nullptr, "couldn't read %s (at most %u KB)", c->sub.c_str(), (unsigned)(CAST_SUB_MAX / 1024));
          castSetState("error", "Couldn't read the subtitles");
        } else if (!connect(c->ip, c->port)) {
          castSetState("error", castReach(c->deviceName));
        } else {
          castSetState("loading");
          nomadcast::LoadRequest r;
          r.url = castMediaUrl(c->file).c_str();
          r.contentType = castContentType(c->file);
          r.title = c->title.c_str();
          if (c->image.length()) r.imageUrl = castMediaUrl(c->image).c_str();
          if (c->sub.length()) {
            r.subUrl = ("http://" + nomadLocalIP().toString() + "/api/cast/sub?v=" + String(millis())).c_str();
            r.subName = c->subName.length() ? c->subName.c_str() : "Subtitles";
            // the pages name a track by its file's language suffix ("EN"); anything else is English
            r.subLang = c->subName.length() == 2 ? c->subName.c_str() : "en";
            for (auto &ch : r.subLang) ch = (char)tolower((unsigned char)ch);
          }
          r.subOn = c->subOn;
          r.start = c->start;
          const uint32_t seen = ses->tvErr.count, t0 = millis();
          const bool loaded = ses->load(r);
          castNoteTv(*ses);
          if (loaded) {
            castPublish(*ses);
            webLog("Playing on TV: " + c->title + " on " + c->deviceName, "media");
          } else {
            castFail(ses->lastIn().c_str(), "playing %s on %s failed after %u ms: %s%s", c->file.c_str(), c->ip.toString().c_str(),
                     (unsigned)(millis() - t0), ses->error().c_str(), ses->heard() ? "" : " (nothing heard from it)");
            castSetState("error", castFailText(*ses, c->deviceName, seen));
            if (!ses->alive()) drop();
          }
        }
      } else {
        IPAddress ip;
        uint16_t port = 0;
        String name;
        {
          CastTaskLock l;
          if (l.held) {   // else: as if nothing had been cast, the command is left out
            ip = s_cast.ip;
            port = s_cast.port;
            name = s_cast.deviceName;
          }
        }
        if (ip == IPAddress()) {
          // nothing cast since Travel started: nothing to control or ask
        } else if (!connect(ip, port)) {
          castSetState("error", castReach(name));
        } else {
          const uint32_t seen = ses->tvErr.count;
          bool ok = true;
          if (c->kind == CAST_REFRESH) ok = ses->mediaStatus();
          else if (c->cmd == "play") ok = ses->command("PLAY");
          else if (c->cmd == "pause") ok = ses->command("PAUSE");
          else if (c->cmd == "seek") ok = ses->seek(c->t);
          else if (c->cmd == "volume") ok = ses->volume(c->level);
          else if (c->cmd == "mute") ok = ses->mute(c->on);
          else if (c->cmd == "subs") ok = ses->subtitles(c->on);
          else if (c->cmd == "stop") {
            ok = ses->stopApp();
            if (ok) {
              CastTaskLock l;
              if (l.held) {
                s_cast.state = "idle";
                s_cast.hasSubs = s_cast.subsOn = false;
              }
            }
          }
          castNoteTv(*ses);
          if (ok) {
            if (c->cmd != "stop") castPublish(*ses);
          } else {
            const char *what = c->kind == CAST_REFRESH ? "the status" : c->cmd.c_str();
            if (ses->error() == "nothing is playing on the TV") {
              castSetState("idle");
            } else {
              castFail(ses->lastIn().c_str(), "%s on %s failed: %s", what, ip.toString().c_str(), ses->error().c_str());
              const String e = castFailText(*ses, name, seen);
              CastTaskLock l;
              if (l.held) s_cast.error = e;
            }
            if (!ses->alive()) drop();
          }
          lastAsk = millis();
        }
      }
      { CastTaskLock l; if (l.held) s_cast.busy = false; }
      castNoteStack();
      continue;
    }

    // no command: keep the connection while a remote is asking, otherwise hang up and end
    const bool remote = castOn() && millis() - s_castLastPoll < CAST_REMOTE_MS;
    if (ses && remote) {
      bool up = ses->pump(200);
      if (up && millis() - lastAsk > 5000) {
        lastAsk = millis();
        if (!ses->mediaStatus()) {
          if (!ses->alive()) up = false;
          else castFail(ses->lastIn().c_str(), "the status from %s: %s", sesIp.toString().c_str(), ses->error().c_str());
        }
      }
      castNoteTv(*ses);
      if (!up) {
        castFail(ses->lastIn().c_str(), "the connection to %s ended: %s", sesIp.toString().c_str(), ses->error().c_str());
        drop();
      } else {
        castPublish(*ses);
      }
      continue;
    }
    drop();
    castNoteStack();
    {
      CastTaskLock l;
      if (l.held && s_castQueue.empty()) {
        s_castTask = nullptr;   // castEnqueue makes a new task from here on
        return;
      }
    }
    ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(100));
  }
}

static void castTaskMain(void *) {
  castWork();
  vTaskDelete(nullptr);
}

// Play on TV turned off (POST /settings): the connection goes, CORS stops.
void nomadCastOff() {
  if (!s_castLock) return;
  bool running = true;   // can't tell: send the task the word (it also ends on its own once castOn() is false)
  {
    CastLock l;
    if (l.held) {
      running = s_castTask != nullptr;
      if (!running) { s_cast = CastStatus(); s_castVtt.reset(); }
    }
  }
  if (running) castEnqueue(new CastCmd{CAST_OFF});
}

// ---------------------------------------------------------------- CORS for the receiver

static bool castOriginOk(AsyncWebServerRequest *r) {
  return r->hasHeader("Origin") && r->header("Origin") == CAST_ORIGIN;
}

// /media and /api/cast/sub: the receiver's origin, on what is being cast, nothing else.
void nomadCastCors(AsyncWebServerRequest *request, AsyncWebServerResponse *response, const String &path) {
  if (!response || !settings.castEnabled || !castOriginOk(request)) return;
  bool cast;
  {
    CastLock l;
    cast = l.held && s_cast.file.length() && (path == s_cast.file || (path == "/api/cast/sub" && s_castVtt));
  }
  if (!cast) return;
  response->addHeader("Access-Control-Allow-Origin", CAST_ORIGIN);
  response->addHeader("Access-Control-Expose-Headers", "Content-Length, Content-Range, Accept-Ranges");
  response->addHeader("Vary", "Origin");
}

static void castPreflight(AsyncWebServerRequest *r, AsyncWebServerResponse *res) {
  String path = r->url();
  if (path == "/media") {
    if (!r->hasParam("file")) return;
    path = r->getParam("file")->value();
    if (!path.startsWith("/")) path = "/" + path;
    path = normalizePath(path);   // as handleRangeRequest does, so it matches s_cast.file
  } else if (path != "/api/cast/sub") {
    return;
  }
  bool cast;
  {
    CastLock l;
    cast = l.held && settings.castEnabled && castOriginOk(r) && s_cast.file.length() &&
           (path == s_cast.file || (path == "/api/cast/sub" && s_castVtt));
  }
  if (!cast) return;
  res->addHeader("Access-Control-Allow-Origin", CAST_ORIGIN);
  res->addHeader("Access-Control-Allow-Methods", "GET, HEAD");
  res->addHeader("Access-Control-Allow-Headers", "Range, Content-Type, Accept-Encoding");
  res->addHeader("Access-Control-Max-Age", "600");
  res->addHeader("Vary", "Origin");
}

// ---------------------------------------------------------------- what the Chromecast asked for

static void castCopyHeader(AsyncWebServerRequest *r, const char *name, char *out, size_t n) {
  const AsyncWebHeader *h = r->getHeader(name);
  strlcpy(out, h ? h->value().c_str() : "", n);
}

// Every request to /media and /api/cast/sub (preflights included) from the device being cast
// to, or with the receiver's Origin, goes into the ring /api/cast/debug shows, with what Travel
// answered. On every request while Play on TV is on, so it is a few compares and nothing else
// for all the others; for the TV's own, a copy of four headers into PSRAM. Never waits: if the
// store's lock is busy, that one isn't kept. Run as server middleware, around the handler.
static void castWatch(AsyncWebServerRequest *r, ArMiddlewareNext next) {
  if (!settings.castEnabled) { next(); return; }
  const String &url = r->url();
  if (url != "/media" && url != "/api/cast/sub") { next(); return; }
  const uint32_t from = r->client() ? (uint32_t)r->client()->remoteIP() : 0;
  const AsyncWebHeader *origin = r->getHeader("Origin");
  if (!((from && from == s_castDbgTv) || (origin && origin->value() == CAST_ORIGIN))) { next(); return; }
  next();
  if (!s_castDbgLock || xSemaphoreTake(s_castDbgLock, 0) != pdTRUE) return;
  CastDebug *d = castDbg();
  if (d) {
    CastDbgRequest &q = d->req[d->reqNext];
    q.at = millis();
    q.from = from;
    const AsyncWebServerResponse *res = r->getResponse();
    q.code = res ? (uint16_t)res->code() : 0;
    strlcpy(q.method, r->methodToString(), sizeof(q.method));
    const AsyncWebParameter *f = url == "/media" && r->hasParam("file") ? r->getParam("file") : nullptr;
    strlcpy(q.path, f ? f->value().c_str() : url.c_str(), sizeof(q.path));
    castCopyHeader(r, "Range", q.range, sizeof(q.range));
    strlcpy(q.origin, origin ? origin->value().c_str() : "", sizeof(q.origin));
    castCopyHeader(r, "User-Agent", q.ua, sizeof(q.ua));
    d->reqNext = (uint8_t)((d->reqNext + 1) % CAST_DBG_REQUESTS);
    if (d->reqCount < CAST_DBG_REQUESTS) d->reqCount++;
    d->reqTotal++;
  }
  xSemaphoreGive(s_castDbgLock);
}

// ---------------------------------------------------------------- routes

static void castSendJson(AsyncWebServerRequest *r, int code, const String &body) {
  AsyncWebServerResponse *res = r->beginResponse(code, "application/json", body);
  if (!res) { r->send(503); return; }
  res->addHeader("Cache-Control", "no-store");
  r->send(res);
}

// The lock wasn't taken in time (CastLock): the page asks again
static void castBusy(AsyncWebServerRequest *r) {
  castSendJson(r, 503, "{\"error\":\"" NOMAD_APP_NAME " is busy. Try again.\",\"busy\":true}");
}

// Off, or not in WiFi Mode: an answer, and false.
static bool castGate(AsyncWebServerRequest *r) {
  if (!settings.castEnabled) { castSendJson(r, 403, "{\"error\":\"Play on TV is off. The admin can turn it on in Pages.\",\"enabled\":false}"); return false; }
  if (!g_staMode) { castSendJson(r, 409, "{\"error\":\"Play on TV works in WiFi Mode, with the TV on the same network.\",\"enabled\":false}"); return false; }
  return true;
}

static bool castBody(AsyncWebServerRequest *r, JsonDocument &doc) {
  if (!r->hasParam("body", true)) { castSendJson(r, 400, "{\"error\":\"Missing body\"}"); return false; }
  const String &b = r->getParam("body", true)->value();
  if (b.length() > 2048 || deserializeJson(doc, b) || !doc.is<JsonObject>()) { castSendJson(r, 400, "{\"error\":\"Invalid JSON\"}"); return false; }
  return true;
}

// a card path from a page: normalised, never /config in any spelling, and of the kind asked for
static bool castPathOk(String &p, const char *const *exts) {
  if (!p.length() || p.length() > 255) return false;
  if (!p.startsWith("/")) p = "/" + p;
  p = normalizePath(p);
  if (nomadReadBlocked(p) || p.indexOf("/../") >= 0 || p.endsWith("/..")) return false;
  String l = p;
  l.toLowerCase();
  for (const char *const *e = exts; *e; ++e) if (l.endsWith(*e)) return true;
  return false;
}

static String castAgo(uint32_t at) { return String((unsigned long)(millis() - at)); }
static String castIp(uint32_t a) { return IPAddress(a).toString(); }

// GET /api/cast/debug (the admin's): what to look at when a check on the TV fails. Answers
// whether Play on TV is on or not; it only reads.
static void castDebugJson(String &o) {
  o.reserve(8192);   // over 4 KB: PSRAM, not the internal heap (only appended to from here, never assigned)
  const bool sta = g_staMode && WiFi.status() == WL_CONNECTED;
  o += "{\"enabled\":";
  o += settings.castEnabled ? "true" : "false";
  o += ",\"wifiMode\":";
  o += g_staMode ? "true" : "false";
  o += ",\"network\":";
  o += sta ? "{\"self\":\"" + WiFi.localIP().toString() + "\",\"mask\":\"" + WiFi.subnetMask().toString() + "\",\"gateway\":\"" +
                 WiFi.gatewayIP().toString() + "\"}"
           : String("null");
  o += ",\"savedAddress\":" + castJsonStr(settings.castHost);
  if (settings.castHost.length()) {
    IPAddress saved;
    o += ",\"savedAddressOk\":";
    o += saved.fromString(settings.castHost) ? castJsonStr(nomadcast::deviceVerdictText(castCheckDevice(saved, nomadcast::CAST_PORT))) : String("\"not an address\"");
  }
  // the task: its stack now (while it runs) and the least it has had spare since boot
  {
    CastLock l;
    const bool running = l.held && s_castTask;
    o += String(",\"task\":{\"running\":") + (running ? "true" : "false") + ",\"stackSize\":" + String(CAST_STACK);
    o += ",\"stackFree\":" + (running ? String((unsigned)uxTaskGetStackHighWaterMark(s_castTask)) : String("null"));
    o += ",\"stackLeastFree\":" + (s_castStackLeast == UINT32_MAX ? String("null") : String((unsigned)s_castStackLeast));
    o += ",\"lockMisses\":" + String((unsigned)s_castLockMiss) + ",\"queued\":" + String(l.held ? (unsigned)s_castQueue.size() : 0u) + "}";
    if (l.held) {
      // the devices the last search found, and what it left out and why
      o += ",\"discovery\":{\"ageMs\":" + (s_castListAt ? castAgo(s_castListAt) : String("null")) + ",\"scanning\":" +
           (s_castScanning ? "true" : "false") + ",\"answers\":" + String(s_castAnswers) + ",\"found\":[";
      for (int i = 0; i < s_castDeviceCount; i++) {
        const CastDevice &d = s_castDevices[i];
        o += String(i ? "," : "") + "{\"name\":" + castJsonStr(d.name) + ",\"model\":" + castJsonStr(d.model) + ",\"ip\":\"" +
             d.ip.toString() + "\",\"port\":" + String(d.port) + "}";
      }
      o += "],\"leftOut\":[";
      for (int i = 0; i < s_castSkippedCount && s_castSkipped; i++) {
        const CastSkipped &s = s_castSkipped[i];
        o += String(i ? "," : "") + "{\"name\":" + castJsonStr(String(s.name)) + ",\"ip\":\"" + IPAddress(s.ip[0], s.ip[1], s.ip[2], s.ip[3]).toString() +
             "\",\"port\":" + String(s.port) + ",\"why\":" + castJsonStr(castSkipText(s.why)) + "}";
      }
      o += "]}";
    }
  }
  String st;
  o += ",\"status\":";
  o += castStatusJson(st) ? st : String("null");
  // the last TLS connection, the sessions' refusals, the last failures, the TV's requests
  {
    CastDbgLock l(300);
    const CastDebug *d = l.held ? s_castDbg : nullptr;
    if (d && d->tlsTried) {
      o += ",\"tls\":{\"agoMs\":" + castAgo(d->tlsAt) + ",\"ms\":" + String((unsigned)d->tlsMs) + ",\"error\":" + String((int)d->tlsErr) +
           ",\"text\":" + castJsonStr(String(d->tlsText)) + "}";
    } else {
      o += ",\"tls\":null";
    }
    if (d) {
      o += ",\"refused\":{\"json\":" + String((unsigned)d->jsonRefused) + ",\"lastJson\":" +
           castJsonStr(nomadcast::jsonRefusalText((nomadcast::JsonRefusal)d->lastRefusal)) + ",\"tooLong\":" +
           String((unsigned)d->framesSkipped) + ",\"lastTooLongBytes\":" + String((unsigned)d->lastSkipped) + "}";
      o += ",\"errorsTotal\":" + String((unsigned)d->errTotal) + ",\"errors\":[";
      for (int i = 0; i < d->errCount; i++) {   // newest first
        const CastDbgError &e = d->err[(d->errNext + CAST_DBG_ERRORS - 1 - i) % CAST_DBG_ERRORS];
        o += String(i ? "," : "") + "{\"agoMs\":" + castAgo(e.at) + ",\"text\":" + castJsonStr(String(e.text)) + ",\"tvSaid\":" +
             castJsonStr(String(e.raw)) + "}";
      }
      o += "],\"requestsTotal\":" + String((unsigned)d->reqTotal) + ",\"requests\":[";
      for (int i = 0; i < d->reqCount; i++) {
        const CastDbgRequest &q = d->req[(d->reqNext + CAST_DBG_REQUESTS - 1 - i) % CAST_DBG_REQUESTS];
        o += String(i ? "," : "") + "{\"agoMs\":" + castAgo(q.at) + ",\"from\":\"" + castIp(q.from) + "\",\"method\":" +
             castJsonStr(String(q.method)) + ",\"path\":" + castJsonStr(String(q.path)) + ",\"range\":" + castJsonStr(String(q.range)) +
             ",\"origin\":" + castJsonStr(String(q.origin)) + ",\"ua\":" + castJsonStr(String(q.ua)) + ",\"code\":" + String(q.code) + "}";
      }
      o += "]";
    } else {
      o += ",\"errors\":[],\"requests\":[]";
    }
  }
  o += ",\"mem\":{\"internalFree\":" + String((unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL)) +
       ",\"internalLargest\":" + String((unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL)) +
       ",\"dmaLargest\":" + String((unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_DMA)) +
       ",\"psramFree\":" + String((unsigned)heap_caps_get_free_size(MALLOC_CAP_SPIRAM)) +
       ",\"psramLargest\":" + String((unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_SPIRAM)) + "}}";
}

static const char *const kCastFilms[] = {".mp4", ".m4v", ".mov", ".mkv", ".webm", nullptr};
static const char *const kCastSubs[] = {".srt", ".vtt", nullptr};
static const char *const kCastImages[] = {".jpg", ".jpeg", ".png", ".webp", nullptr};

static void nomadCastRegister(AsyncWebServer &server) {
  if (!s_castLock) s_castLock = xSemaphoreCreateMutex();
  if (!s_castDbgLock) s_castDbgLock = xSemaphoreCreateMutex();
  nomadcast::memAlloc = castPsramAlloc;   // before any Session: what it allocates, it frees through castFree
  nomadcast::memFree = castFree;
  g_nomadPreflightHook = castPreflight;
  server.addMiddleware(castWatch);   // after the guard's: what it refuses never gets here

  // The admin's, as /api/support: what to read when a check on the TV fails (docs/play-on-tv.md)
  server.on("/api/cast/debug", HTTP_GET, [](AsyncWebServerRequest *r) {
    if (!checkAdminAuth(r)) { r->send(401, "application/json", "{\"error\":\"Unauthorized\"}"); return; }
    String o;
    castDebugJson(o);
    castSendJson(r, 200, o);
  });

  server.on("/api/cast/status", HTTP_GET, [](AsyncWebServerRequest *r) {
    if (!settings.castEnabled || !g_staMode) {
      castSendJson(r, 200, String("{\"enabled\":false,\"reason\":\"") + (settings.castEnabled ? "wifi" : "off") + "\"}");
      return;
    }
    s_castLastPoll = millis();
    bool ask;
    {
      CastLock l;
      ask = l.held && !s_castTask && s_cast.ip != IPAddress() &&
            (s_cast.state == "playing" || s_cast.state == "paused" || s_cast.state == "buffering");
    }
    if (ask) castEnqueue(new CastCmd{CAST_REFRESH});   // a remote is back: join the film again
    String o;
    if (!castStatusJson(o)) { castBusy(r); return; }
    castSendJson(r, 200, o);
  });

  server.on("/api/cast/devices", HTTP_GET, [](AsyncWebServerRequest *r) {
    if (!castGate(r)) return;
    bool search;
    String o = "{\"enabled\":true,\"devices\":[";
    {
      CastLock l;
      if (!l.held) { castBusy(r); return; }
      search = !s_castScanning && (!s_castListAt || millis() - s_castListAt > CAST_LIST_MS || r->hasParam("fresh"));
      bool savedListed = false;
      int k = 0;
      for (int i = 0; i < s_castDeviceCount; i++) {
        const CastDevice &d = s_castDevices[i];
        if (settings.castHost.length() && d.ip.toString() == settings.castHost) savedListed = true;
        o += String(k++ ? "," : "") + "{\"name\":" + castJsonStr(d.name) + ",\"model\":" + castJsonStr(d.model) + ",\"ip\":\"" + d.ip.toString() + "\"}";
      }
      // the saved address only while Travel would connect to it (on this network: /api/cast/debug says why not)
      IPAddress saved;
      if (settings.castHost.length() && !savedListed && saved.fromString(settings.castHost) &&
          castCheckDevice(saved, nomadcast::CAST_PORT) == nomadcast::DEVICE_OK)
        o += String(k++ ? "," : "") + "{\"name\":" + castJsonStr("TV at " + settings.castHost) + ",\"model\":\"\",\"ip\":\"" + settings.castHost + "\",\"saved\":true}";
      if (search) s_castScanning = true;
      o += String("],\"scanning\":") + (s_castScanning ? "true" : "false") + "}";
    }
    if (search && !castEnqueue(new CastCmd{CAST_DISCOVER})) s_castScanning = false;
    castSendJson(r, 200, o);
  });

  server.on("/api/cast/play", HTTP_POST, [](AsyncWebServerRequest *r) {
    if (!castGate(r)) return;
    JsonDocument doc;
    if (!castBody(r, doc)) return;
    CastDevice dev;
    const int devCode = castDeviceFor(doc["device"] | "", dev);
    if (devCode == 404) { castSendJson(r, 404, "{\"error\":\"That TV isn't on the list. Search again.\"}"); return; }
    if (devCode == 503) { castBusy(r); return; }
    if (devCode) { castSendJson(r, devCode, "{\"error\":\"That TV isn't on " NOMAD_APP_NAME "'s network. Search again.\"}"); return; }
    std::unique_ptr<CastCmd> c(new CastCmd());
    c->kind = CAST_PLAY;
    c->ip = dev.ip;
    c->port = dev.port;
    c->deviceName = dev.name;
    c->file = doc["file"] | "";
    if (!castPathOk(c->file, kCastFilms)) { castSendJson(r, 400, "{\"error\":\"Only films (.mp4, .m4v, .mov, .mkv, .webm) can play on the TV\"}"); return; }
    c->sub = doc["sub"] | "";
    if (c->sub.length() && !castPathOk(c->sub, kCastSubs)) { castSendJson(r, 400, "{\"error\":\"Subtitles must be .srt or .vtt\"}"); return; }
    c->image = doc["image"] | "";
    if (c->image.length() && !castPathOk(c->image, kCastImages)) c->image = "";
    c->title = doc["title"] | "";
    if (c->title.length() > 200) c->title = c->title.substring(0, 200);
    if (!c->title.length()) c->title = c->file.substring(c->file.lastIndexOf('/') + 1);
    c->subOn = doc["subOn"] | false;
    c->subName = doc["subName"] | "";
    if (c->subName.length() > 24) c->subName = c->subName.substring(0, 24);
    const double start = doc["start"] | 0.0;
    c->start = (start > 0 && start < 1e6) ? start : 0;
    if (!castEnqueue(c.release())) { castSendJson(r, 503, "{\"error\":\"" NOMAD_APP_NAME " is busy. Try again.\"}"); return; }
    castSendJson(r, 202, "{\"ok\":true}");
  });

  server.on("/api/cast/control", HTTP_POST, [](AsyncWebServerRequest *r) {
    if (!castGate(r)) return;
    JsonDocument doc;
    if (!castBody(r, doc)) return;
    const String cmd = doc["cmd"] | "";
    if (cmd != "play" && cmd != "pause" && cmd != "seek" && cmd != "stop" && cmd != "volume" && cmd != "mute" && cmd != "subs") {
      castSendJson(r, 400, "{\"error\":\"Unknown command\"}");
      return;
    }
    {
      CastLock l;
      if (!l.held) { castBusy(r); return; }
      if (s_cast.ip == IPAddress()) { castSendJson(r, 409, "{\"error\":\"Nothing is playing on a TV\"}"); return; }
    }
    CastCmd *c = new CastCmd();
    c->kind = CAST_CONTROL;
    c->cmd = cmd;
    const double t = doc["t"] | 0.0;
    c->t = (t > 0 && t < 1e6) ? t : 0;
    const double level = doc["level"] | 0.0;
    c->level = level < 0 ? 0 : level > 1 ? 1 : level;
    c->on = doc["on"] | false;
    if (!castEnqueue(c)) { castSendJson(r, 503, "{\"error\":\"" NOMAD_APP_NAME " is busy. Try again.\"}"); return; }
    s_castLastPoll = millis();
    castSendJson(r, 202, "{\"ok\":true}");
  });

  // The cast film's subtitle (castLoadSub made it). The receiver asks with a ?v= that changes
  // per film; the answer doesn't depend on it.
  server.on("/api/cast/sub", HTTP_GET, [](AsyncWebServerRequest *r) {
    if (!settings.castEnabled) { castSendJson(r, 403, "{\"error\":\"Play on TV is off\"}"); return; }
    std::shared_ptr<const std::string> vtt;
    {
      CastLock l;
      if (!l.held) { castBusy(r); return; }
      vtt = s_castVtt;
    }
    if (!vtt) { castSendJson(r, 404, "{\"error\":\"No subtitles are being cast\"}"); return; }
    const size_t len = vtt->size();
    AsyncWebServerResponse *res = r->beginResponse("text/vtt; charset=utf-8", len,
        [vtt, len](uint8_t *buf, size_t maxLen, size_t index) -> size_t {
          if (index >= len) return 0;
          const size_t n = (len - index) < maxLen ? (len - index) : maxLen;
          memcpy(buf, vtt->data() + index, n);
          return n;
        });
    if (!res) { r->send(503); return; }
    res->addHeader("Cache-Control", "no-store");
    nomadCastCors(r, res, "/api/cast/sub");
    r->send(res);
  });
}
