// NomadAuth.h - the admin password and who is signed in.
//
// Nobody is admin until an admin password is set, and the first one can only be set with a
// code from Nomad's screen (/auth/setup-code, /auth/setup, the /setup page): so only someone
// holding Nomad can claim it (plan 6.1). A forgotten password is reset the same way, with a
// code the BOOT button brings up.
//
// The card holds  v2$<iterations>$<salt hex>$<key hex>,  key = PBKDF2-HMAC-SHA256 of
// the password. Signing in:
//   GET  /auth/challenge  {"mode":"setup"|"legacy"|"v2","salt","iter","nonce"}
//   POST /auth/login      body={"nonce","proof","remember"}, proof = HMAC-SHA256(key, nonce)
// so the password itself never leaves the phone and a proof can't be replayed (each nonce
// is good once, for a minute). A password stored the old way (as typed, or the SHA-256 hex
// an older page sent) is taken once as {"password"} and turned into a v2 record on the spot.
// A typed password is never checked against a v2 record (PBKDF2 on the network task would
// stall every film for each guess): /auth/login answers it 400 without looking.
// Up to AUTH_SESSIONS devices stay signed in at once (plan 6.3 §4.5):
//   - The token is an HttpOnly, SameSite=Strict cookie (nomad_admin) when the page asks for
//     one ("cookie":true), so no script on Nomad can read it, and it only counts on a request
//     that also carries the header X-Nomad-Admin: 1, which a link, a form or a picture can't
//     send. Pages from before this release get the token in the reply and send it back as
//     X-Admin-Token, as they always have.
//   - Not kept: ends after AUTH_IDLE_MS unused, or AUTH_SESSION_MAX_MS at most.
//   - Kept ("Keep me signed in"): AUTH_KEPT_MAX_MS at most and AUTH_KEPT_IDLE_MS unused, on
//     Nomad's clock, across restarts, in /config/sessions.json (SHA-256 hashes of the tokens
//     only, so the file can't be used to sign in).
//   - A session is used from one address. Another phone holding a copy is turned away, and
//     the owner stays signed in. A kept one takes the address it is first used from after a
//     restart (the hotspot's addresses don't survive one).
//   POST /auth/logout     body={"all":true} signs every device out
//   GET  /auth/sessions   {"signedIn":n,"kept":n,"cookie":true,"me":{"kept","confirmed"}}  (admin)
//   POST /auth/password   body={"salt","iter","key"} | {"password"}  (admin; it can't be removed)
//   POST /auth/confirm    body={"nonce","proof"} | {"password"}  the password again (admin)
// Changes that outlast the visit (the interface, the firmware, the password, who can join the
// WiFi, the pages' own files) also need the password typed in the last few minutes:
// checkAdminConfirmed(), answered 403 {"confirm":true} so the page can ask and try again.
#pragma once
#include <Arduino.h>
#include <ArduinoJson.h>
#include "src/AsyncWebServer/ESPAsyncWebServer.h"   // carried here, with Nomad's limits (src/AsyncWebServer/README.md)
#include <esp_random.h>
#include <mbedtls/md.h>
#include <mbedtls/pkcs5.h>
#include <mbedtls/sha256.h>
#include "NomadSetup.h"       // the setup code
#include "NomadSetupPage.h"   // the /setup page
#include "NomadAuthCore.h"    // the cookie parser and kept-session expiry (host-tested)

#define AUTH_ITER 10000
#define AUTH_SESSIONS 8
#define AUTH_NONCES 8
#define AUTH_NONCE_MS 60000UL
// Lifetimes. Each can be set from the build (-D) to try them out in minutes.
#ifndef AUTH_IDLE_MS
#define AUTH_IDLE_MS (60UL * 60 * 1000)               // not kept: unused this long
#endif
#ifndef AUTH_SESSION_MAX_MS
#define AUTH_SESSION_MAX_MS (12UL * 60 * 60 * 1000)   // not kept: at most this long at all
#endif
#ifndef AUTH_KEPT_MAX_MS
#define AUTH_KEPT_MAX_MS (30LL * 24 * 3600 * 1000)    // kept: at most 30 days (Nomad's clock)
#endif
#ifndef AUTH_KEPT_IDLE_MS
#define AUTH_KEPT_IDLE_MS (14LL * 24 * 3600 * 1000)   // kept: unused 14 days
#endif
#ifndef AUTH_CONFIRM_MS
#define AUTH_CONFIRM_MS (5UL * 60 * 1000)             // a typed password covers the next 5 minutes
#endif
#ifndef AUTH_CONFIRM_CAP_MS
#define AUTH_CONFIRM_CAP_MS (30UL * 60 * 1000)        // ...extended by use, never past 30 minutes
#endif
static const char *const AUTH_SESSIONS_PATH = "/config/sessions.json";

struct AuthSession {
  uint8_t hash[32];
  uint32_t lastMs, bornMs;            // millis(): the idle and 12-hour limits (not kept)
  uint32_t confirmUntil, confirmAt;   // millis(): the password re-check window, 0 = none
  int64_t issuedWall, usedWall;       // nomadNowMs(): the 30-day and 14-day limits (kept)
  uint32_t ip;                        // the address it is used from; 0 = not yet (restored)
  bool remember, used, cookie;        // cookie: made for a page that holds the token as a cookie
};
static AuthSession g_authSessions[AUTH_SESSIONS];
struct AuthNonce { uint8_t n[16]; uint32_t at; bool used; };
static AuthNonce g_authNonces[AUTH_NONCES];
static portMUX_TYPE g_authMux = portMUX_INITIALIZER_UNLOCKED;   // short critical sections only

static String authHex(const uint8_t *b, size_t n) {
  static const char *H = "0123456789abcdef";
  String s;
  s.reserve(n * 2);
  for (size_t i = 0; i < n; ++i) { s += H[b[i] >> 4]; s += H[b[i] & 15]; }
  return s;
}
static bool authUnhex(const String &s, uint8_t *out, size_t n) {
  if (s.length() != n * 2) return false;
  for (size_t i = 0; i < n; ++i) {
    int v = 0;
    for (int k = 0; k < 2; ++k) {
      const char c = s.charAt(i * 2 + k);
      const int d = c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1;
      if (d < 0) return false;
      v = v * 16 + d;
    }
    out[i] = (uint8_t)v;
  }
  return true;
}
static bool authSame(const uint8_t *a, const uint8_t *b, size_t n) {   // constant time
  uint8_t d = 0;
  for (size_t i = 0; i < n; ++i) d |= a[i] ^ b[i];
  return d == 0;
}
static void authSha(const uint8_t *in, size_t n, uint8_t out[32]) { mbedtls_sha256(in, n, out, 0); }
static void authRandom(uint8_t *out, size_t n) { esp_fill_random(out, n); }

struct AuthRecord { uint32_t iter; uint8_t salt[16]; uint8_t key[32]; };
// The most rounds a new password may be stored with (the page uses 10,000): the phone runs
// them at every sign-in, and a typed password is only ever derived at AUTH_ITER.
static const uint32_t AUTH_MAX_NEW_ITER = 20000;
static bool authParse(const String &stored, AuthRecord &r) {
  if (!stored.startsWith("v2$")) return false;
  const int a = stored.indexOf('$', 3), b = a > 0 ? stored.indexOf('$', a + 1) : -1;
  if (a < 0 || b < 0) return false;
  r.iter = (uint32_t)strtoul(stored.substring(3, a).c_str(), nullptr, 10);
  return r.iter >= 1000 && r.iter <= 200000 && authUnhex(stored.substring(a + 1, b), r.salt, 16) &&
         authUnhex(stored.substring(b + 1), r.key, 32);
}
static String authRecordString(uint32_t iter, const uint8_t salt[16], const uint8_t key[32]) {
  return "v2$" + String(iter) + "$" + authHex(salt, 16) + "$" + authHex(key, 32);
}
static void authDerive(const String &pw, const uint8_t *salt, uint32_t iter, uint8_t out[32]) {
  mbedtls_pkcs5_pbkdf2_hmac_ext(MBEDTLS_MD_SHA256, (const unsigned char *)pw.c_str(), pw.length(), salt, 16, iter, 32, out);
}

// an admin password has been set (6.5 gates WiFi Mode on it)
bool nomadAdminPasswordSet() {
  return settings.adminPassword.length() > 0 && settings.adminPassword != "null";
}
bool isAdminAuthRequired() { return nomadAdminPasswordSet(); }   // kept: other modules call it

// ---- the setup code (plan 6.1 §4.3)
//
// The first admin password, and a reset of a forgotten one, need a code from Nomad's screen,
// so only someone holding Nomad can do either: a guest who joins first can't take the unit.
// RAM only, never on the card. Under g_authMux, except the fail counters (async_tcp only).
#define SETUP_CODE_MS (10UL * 60UL * 1000UL)   // a code lasts 10 minutes
#define SETUP_TRIES 5                          // wrong codes before it is used up
static char g_setupCode[9] = "";               // the live code, "" for none
static uint32_t g_setupUntil = 0;              // millis() it goes, 0 = none
static bool g_setupIsReset = false;            // made by the BOOT hold: may replace a set password
static uint8_t g_setupFails = 0, g_setupBurns = 0;
static uint32_t g_setupNextAt = 0;             // no new code before this (after one was used up)
extern volatile bool g_setupScreenDirty;       // the screen redraws (the sketch's UI loop)
extern volatile bool g_mainPageDirty;
static uint32_t authRnd32() { return esp_random(); }

static bool setupLive() { return g_setupUntil && (int32_t)(millis() - g_setupUntil) < 0 && g_setupCode[0]; }
static uint32_t setupLeftS() { return setupLive() ? (g_setupUntil - millis() + 999) / 1000 : 0; }
// the code goes: expired, used, or used up by wrong guesses (burn)
static void setupEnd(bool burn) {
  portENTER_CRITICAL(&g_authMux);
  g_setupCode[0] = 0;
  g_setupUntil = 0;
  g_setupIsReset = false;
  portEXIT_CRITICAL(&g_authMux);
  g_setupFails = 0;
  if (burn) {
    if (g_setupBurns < 5) g_setupBurns++;
    uint32_t wait = 60000UL << (g_setupBurns - 1);
    if (wait > 16UL * 60 * 1000) wait = 16UL * 60 * 1000;
    g_setupNextAt = (millis() + wait) | 1;
  }
  g_setupScreenDirty = true;
}
static void setupMake(bool reset) {
  char c[9];
  nomadMakeSetupCode(c, authRnd32);
  portENTER_CRITICAL(&g_authMux);
  memcpy(g_setupCode, c, 9);
  g_setupUntil = (millis() + SETUP_CODE_MS) | 1;
  g_setupIsReset = reset;
  portEXIT_CRITICAL(&g_authMux);
  g_setupFails = 0;
  g_setupScreenDirty = true;
  // whoever holds the USB cable can reflash the board anyway; this helps a broken screen
  Serial.printf("[Auth] %s code %.4s %.4s\n", reset ? "reset" : "setup", c, c + 4);
}
// from the UI loop's 200 ms pass: one compare
void nomadSetupExpireTick() {
  if (g_setupUntil && (int32_t)(millis() - g_setupUntil) >= 0) setupEnd(false);
}
// the BOOT hold (plan 6.1 §4.6): a code that may replace the password that is set
void nomadSetupStartReset() {
  setupMake(true);
  webLogf("warning", "Admin reset code shown on " NOMAD_APP_NAME "'s screen (BOOT button held)");
}
// for the screen: the live code, "4829 1375", and whether it is a reset
bool nomadSetupCodeShown(char out[10], bool *reset) {
  bool live;
  portENTER_CRITICAL(&g_authMux);
  live = g_setupUntil && (int32_t)(millis() - g_setupUntil) < 0 && g_setupCode[0];
  if (live) { memcpy(out, g_setupCode, 4); out[4] = ' '; memcpy(out + 5, g_setupCode + 4, 4); out[9] = 0; }
  if (reset) *reset = g_setupIsReset;
  portEXIT_CRITICAL(&g_authMux);
  return live;
}
static const char *authMode() {
  if (!nomadAdminPasswordSet()) return "setup";   // nobody is admin yet: claim with the screen code
  AuthRecord r;
  return authParse(settings.adminPassword, r) ? "v2" : "legacy";
}

// Kept sessions on the card: {"v":2,"s":[{"h":"<sha256 hex>","i":<issued>,"u":<last use>}]},
// times on Nomad's clock. "c":false marks one made for an older page (no cookie, no re-check).
static void authSaveKept() {
  struct Kept { uint8_t h[32]; int64_t i, u; bool c; };
  Kept k[AUTH_SESSIONS];
  int n = 0;
  // copied under the lock, turned into text after it (no allocating inside a critical section)
  portENTER_CRITICAL(&g_authMux);
  for (auto &x : g_authSessions)
    if (x.used && x.remember) { memcpy(k[n].h, x.hash, 32); k[n].i = x.issuedWall; k[n].u = x.usedWall; k[n].c = x.cookie; ++n; }
  portEXIT_CRITICAL(&g_authMux);
  JsonDocument d;
  d["v"] = 2;
  JsonArray a = d["s"].to<JsonArray>();
  for (int i = 0; i < n; ++i) {
    JsonObject o = a.add<JsonObject>();
    o["h"] = authHex(k[i].h, 32);
    o["i"] = k[i].i;
    o["u"] = k[i].u;
    if (!k[i].c) o["c"] = false;
  }
  String json;
  serializeJson(d, json);
  queueConfigWrite(AUTH_SESSIONS_PATH, json);
}
// At start-up, after the clock (nomadClockBoot). Sign-ins kept by an older version (v1: bare
// hashes, their tokens kept in the browser's localStorage, where any page on Nomad could read
// them) are ended, once, and the file rewritten empty.
void nomadAuthLoad() {
  File f = SD_MMC.open(AUTH_SESSIONS_PATH, FILE_READ);
  if (!f) return;
  JsonDocument d;
  const bool ok = !deserializeJson(d, f);
  f.close();
  if (!ok || !isAdminAuthRequired()) return;
  if ((d["v"] | 1) < 2) {
    if (d["s"].as<JsonArray>().size()) Serial.println("[Auth] sign-ins kept by an older version ended: sign in again");
    authSaveKept();   // nothing is restored yet: an empty v2
    return;
  }
  const int64_t now = nomadNowMs();
  int i = 0, dropped = 0;
  for (JsonObject o : d["s"].as<JsonArray>()) {
    if (i >= AUTH_SESSIONS) { ++dropped; continue; }
    AuthSession &s = g_authSessions[i];
    const int64_t issued = o["i"] | (int64_t)0, used = o["u"] | (int64_t)0;
    if (!authUnhex(String((const char *)(o["h"] | "")), s.hash, 32) ||
        authKeptExpired(now, issued, used, AUTH_KEPT_MAX_MS, AUTH_KEPT_IDLE_MS)) { ++dropped; continue; }
    s.issuedWall = issued;
    s.usedWall = used;
    s.lastMs = s.bornMs = millis();
    s.confirmUntil = s.confirmAt = 0;
    s.ip = 0;
    s.cookie = o["c"] | true;
    s.remember = s.used = true;
    ++i;
  }
  if (i) Serial.printf("[Auth] %d kept sign-in(s) restored\n", i);
  if (dropped) authSaveKept();   // the ones past their time, gone from the card too
}

// A new signed-in device, returns its token (64 hex). Typing the password counts as the
// re-check, so a session starts confirmed for AUTH_CONFIRM_MS.
static String authNewSession(bool remember, bool cookieMode, uint32_t who) {
  uint8_t tok[32], h[32];
  authRandom(tok, sizeof(tok));
  authSha(tok, sizeof(tok), h);
  const int64_t wall = nomadNowMs();   // takes its own lock: before ours
  portENTER_CRITICAL(&g_authMux);
  int slot = -1;
  // a free slot, else the longest-idle session that isn't kept, else the longest-idle one
  for (int i = 0; i < AUTH_SESSIONS && slot < 0; ++i) if (!g_authSessions[i].used) slot = i;
  for (int pass = 0; pass < 2 && slot < 0; ++pass) {
    uint32_t oldest = 0;
    for (int i = 0; i < AUTH_SESSIONS; ++i) {
      if (pass == 0 && g_authSessions[i].remember) continue;
      const uint32_t idle = millis() - g_authSessions[i].lastMs;
      if (slot < 0 || idle > oldest) { slot = i; oldest = idle; }
    }
  }
  AuthSession &s = g_authSessions[slot];
  memcpy(s.hash, h, 32);
  s.lastMs = s.bornMs = s.confirmAt = millis();
  s.confirmUntil = (s.confirmAt + AUTH_CONFIRM_MS) | 1;
  s.issuedWall = s.usedWall = wall;
  s.ip = who;
  s.remember = remember;
  s.cookie = cookieMode;
  s.used = true;
  portEXIT_CRITICAL(&g_authMux);
  return authHex(tok, sizeof(tok));
}

// The session this request carries, or -1. A legacy X-Admin-Token header counts; the cookie
// counts only with X-Nomad-Admin beside it. Nothing is allocated: the headers are read in place.
static int authFindSession(AsyncWebServerRequest *request) {
  uint8_t h[2][32];
  int nt = 0;
  {
    uint8_t tok[32];
    const AsyncWebHeader *x = request->getHeader("X-Admin-Token");
    if (x && authUnhex(x->value(), tok, 32)) authSha(tok, 32, h[nt++]);
    const AsyncWebHeader *c = request->hasHeader("X-Nomad-Admin") ? request->getHeader("Cookie") : nullptr;
    if (c && authCookieToken(c->value().c_str(), tok)) authSha(tok, 32, h[nt++]);
  }
  if (!nt) return -1;
  // read before our lock: nomadNowMs takes its own
  const uint32_t who = request->client() ? (uint32_t)request->client()->remoteIP() : 0;
  const int64_t now = nomadNowMs();
  int found = -1;
  bool dirty = false;
  portENTER_CRITICAL(&g_authMux);
  for (int k = 0; k < nt && found < 0; ++k) {
    for (int i = 0; i < AUTH_SESSIONS; ++i) {
      AuthSession &s = g_authSessions[i];
      if (!s.used || !authSame(s.hash, h[k], 32)) continue;
      const uint32_t ms = millis();
      if (!s.remember ? (ms - s.lastMs > AUTH_IDLE_MS || ms - s.bornMs > AUTH_SESSION_MAX_MS)
                      : authKeptExpired(now, s.issuedWall, s.usedWall, AUTH_KEPT_MAX_MS, AUTH_KEPT_IDLE_MS)) {
        s.used = false;   // a kept one leaves the card at its next save or start-up
        break;
      }
      if (!s.ip) s.ip = who;          // a kept one, first use since the restart
      else if (s.ip != who) break;    // another phone with a copy: not a match, the owner keeps it
      s.lastMs = ms;
      if (s.remember && now - s.usedWall > 86400000LL) { s.usedWall = now; dirty = true; }   // a card write a day at most
      found = i;
      break;
    }
  }
  portEXIT_CRITICAL(&g_authMux);
  if (dirty) authSaveKept();
  return found;
}
static void authEndAll() {
  portENTER_CRITICAL(&g_authMux);
  for (auto &s : g_authSessions) s.used = false;
  portEXIT_CRITICAL(&g_authMux);
}

// Returns true if the request is allowed to perform an admin/state-changing action: a signed-in
// session, nothing else. There is no "no password set, so everyone is admin" any more:
// sessions only come from /auth/login (needs a password), /auth/setup (sets one with the screen
// code) and /auth/password (admin). An unclaimed unit has no admin at all.
bool checkAdminAuth(AsyncWebServerRequest *request) {
  return authFindSession(request) >= 0;
}

// The changes that would outlast this visit need the password typed in the last
// AUTH_CONFIRM_MS, not just a session; each one in that time slides the window on, never past
// AUTH_CONFIRM_CAP_MS from the typing. Sessions made for pages from before this release
// (X-Admin-Token, no cookie) are not asked: those pages can't answer, and could then never
// install the update that can.
bool checkAdminConfirmed(AsyncWebServerRequest *request) {
  const int i = authFindSession(request);
  if (i < 0) return false;
  bool ok;
  portENTER_CRITICAL(&g_authMux);
  AuthSession &s = g_authSessions[i];
  const uint32_t now = millis();
  ok = !s.cookie || (s.confirmUntil && (int32_t)(s.confirmUntil - now) > 0);
  if (ok && s.cookie) {
    const uint32_t cap = s.confirmAt + AUTH_CONFIRM_CAP_MS, next = now + AUTH_CONFIRM_MS;
    s.confirmUntil = ((int32_t)(cap - next) < 0 ? cap : next) | 1;
  }
  portEXIT_CRITICAL(&g_authMux);
  return ok;
}
// The answer when it is needed: the page asks for the password (NomadAdmin.confirm) and
// sends the request again.
void nomadSendConfirm(AsyncWebServerRequest *request) {
  AsyncWebServerResponse *r = request->beginResponse(403, "application/json", "{\"error\":\"Confirm your password\",\"confirm\":true}");
  if (!r) { request->send(403); return; }
  r->addHeader("Cache-Control", "no-store");
  request->send(r);
}

// a password typed on an older page (the plain path): the page's rules can't be trusted to
// have run there, so the basic ones are checked here (string compares only)
static const char *authPlainProblem(const String &pw) {
  if (pw.length() < 10) return "Use at least 10 characters.";
  if (pw.equalsIgnoreCase(settings.wifiPassword) || pw.equalsIgnoreCase(settings.wifiSSID))
    return "Guests know the WiFi name and password: choose a different admin password.";
  if (nomadHotspotPasswordPublished(pw.c_str(), nullptr)) return "That password is published. Choose another.";
  return nullptr;
}

// the password as typed, against a record kept one of the two old ways (as typed, or its
// SHA-256 hex): compares and one SHA-256. Never against a v2 record: that would be PBKDF2 on
// the network task, so a v2 record signs in and confirms by challenge only (authLoginCheck).
static bool authPlainMatches(const String &pw) {
  AuthRecord r;
  if (authParse(settings.adminPassword, r)) return false;
  uint8_t h[32];
  authSha((const uint8_t *)pw.c_str(), pw.length(), h);
  return nomadSecretEquals(pw, settings.adminPassword) || nomadSecretEquals(authHex(h, 32), settings.adminPassword);
}
// A new admin record: into Nomad's NVS (NomadSecrets.h, decision D6), every session ends.
// The settings file is saved too, which keeps it free of the record (or, if NVS failed, keeps
// the record there rather than lose it). False when neither took it.
static bool authStoreRecord(const String &rec) {
  settings.adminPassword = rec;
  const bool nvs = nomadAdminSave(rec);
  const bool card = saveSettings();
  authEndAll();
  authSaveKept();
  return nvs || card;
}
static bool authSetPlain(const String &pw) {
  uint8_t salt[16], k[32];
  authRandom(salt, sizeof(salt));
  authDerive(pw, salt, AUTH_ITER, k);
  return authStoreRecord(authRecordString(AUTH_ITER, salt, k));
}

static void authSend(AsyncWebServerRequest *request, int code, const String &body) {
  AsyncWebServerResponse *r = request->beginResponse(code, "application/json", body);
  if (!r) { request->send(code); return; }
  r->addHeader("Cache-Control", "no-store");
  request->send(r);
}
static bool authBody(AsyncWebServerRequest *request, JsonDocument &d) {
  return request->hasParam("body", true) && !deserializeJson(d, request->getParam("body", true)->value());
}
static uint32_t authWho(AsyncWebServerRequest *request) {
  return request->client() ? (uint32_t)request->client()->remoteIP() : 0;
}
// Every session is issued here: login, the first password from the screen code, a password
// change. cookieMode (the page sent "cookie":true): the token goes only into an HttpOnly
// cookie and the reply says {"ok":true,"kept","days"}. Otherwise (pages from before this
// release) the reply carries {"token"} as it always has. extra: more JSON members, or "".
static void authIssue(AsyncWebServerRequest *request, int code, bool remember, bool cookieMode, const char *extra) {
  const String tok = authNewSession(remember, cookieMode, authWho(request));
  String body = "{";
  if (extra && *extra) { body += extra; body += ","; }
  if (cookieMode) body += String("\"ok\":true,\"kept\":") + (remember ? "true" : "false") + ",\"days\":" + String((int)(AUTH_KEPT_MAX_MS / 86400000LL)) + "}";
  else body += "\"token\":\"" + tok + "\"}";
  AsyncWebServerResponse *r = request->beginResponse(code, "application/json", body);
  if (!r) { request->send(503); return; }
  r->addHeader("Cache-Control", "no-store");
  if (cookieMode) {
    String c = "nomad_admin=" + tok + "; Path=/; HttpOnly; SameSite=Strict";
    if (remember) c += "; Max-Age=" + String((long)(AUTH_KEPT_MAX_MS / 1000));
    r->addHeader("Set-Cookie", c);
  }
  request->send(r);
  if (remember) authSaveKept();
}
// A reply that also clears the sign-in cookie (sign-out)
static void authSendClear(AsyncWebServerRequest *request, int code, const String &body) {
  AsyncWebServerResponse *r = request->beginResponse(code, "application/json", body);
  if (!r) { request->send(code); return; }
  r->addHeader("Cache-Control", "no-store");
  r->addHeader("Set-Cookie", "nomad_admin=; Path=/; HttpOnly; SameSite=Strict; Max-Age=0");
  request->send(r);
}

// A challenge answer: a nonce from /auth/challenge (good once, for a minute) and
// HMAC-SHA256(key, nonce), checked against a v2 record. One hardware HMAC.
static bool authProofOk(JsonDocument &d, const AuthRecord &r) {
  if (!d["proof"].is<const char *>() || !d["nonce"].is<const char *>()) return false;
  uint8_t n[16], proof[32], want[32];
  if (!authUnhex(String((const char *)d["nonce"]), n, 16) || !authUnhex(String((const char *)d["proof"]), proof, 32)) return false;
  bool fresh = false;
  portENTER_CRITICAL(&g_authMux);
  for (auto &x : g_authNonces) {
    if (x.used && millis() - x.at <= AUTH_NONCE_MS && authSame(x.n, n, 16)) { x.used = false; fresh = true; break; }   // good once
  }
  portEXIT_CRITICAL(&g_authMux);
  if (!fresh) return false;
  mbedtls_md_hmac(mbedtls_md_info_from_type(MBEDTLS_MD_SHA256), r.key, 32, n, 16, want);
  return authSame(proof, want, 32);
}
static void authSendWait(AsyncWebServerRequest *request, uint32_t waitMs) {
  AsyncWebServerResponse *r = request->beginResponse(429, "application/json",
      "{\"error\":\"Too many wrong passwords\",\"wait\":" + String((waitMs + 999) / 1000) + "}");
  if (!r) { request->send(429); return; }
  r->addHeader("Retry-After", String((waitMs + 999) / 1000));
  r->addHeader("Cache-Control", "no-store");
  request->send(r);
}

void nomadAuthRegister(AsyncWebServer &server) {
  server.on("/auth/challenge", HTTP_GET, [](AsyncWebServerRequest *request) {
    const char *mode = authMode();
    // the name, for the /setup page: it is served from flash as it is, so it asks here
    String body = String("{\"mode\":\"") + mode + "\",\"name\":\"" NOMAD_APP_NAME "\"";
    if (!strcmp(mode, "v2")) {
      AuthRecord r;
      authParse(settings.adminPassword, r);
      uint8_t n[16];
      authRandom(n, sizeof(n));
      portENTER_CRITICAL(&g_authMux);
      int slot = 0;
      for (int i = 0; i < AUTH_NONCES; ++i) {
        if (!g_authNonces[i].used || millis() - g_authNonces[i].at > AUTH_NONCE_MS) { slot = i; break; }
        if (g_authNonces[i].at < g_authNonces[slot].at) slot = i;
      }
      memcpy(g_authNonces[slot].n, n, 16);
      g_authNonces[slot].at = millis();
      g_authNonces[slot].used = true;
      portEXIT_CRITICAL(&g_authMux);
      body += ",\"salt\":\"" + authHex(r.salt, 16) + "\",\"iter\":" + String(r.iter) + ",\"nonce\":\"" + authHex(n, 16) + "\"";
    }
    // first claim and reset: is a code showing on the screen
    if (!nomadAdminPasswordSet()) body += ",\"setup\":true,\"code\":" + String(setupLive() ? "true" : "false");
    else if (setupLive() && g_setupIsReset) body += ",\"reset\":true";
    authSend(request, 200, body + "}");
  });

  // Ask for a code on the screen. Named so /auth/setup doesn't prefix-match it.
  server.on("/auth/setup-code", HTTP_POST, [](AsyncWebServerRequest *request) {
    if (setupLive()) { authSend(request, 200, "{\"status\":\"shown\",\"left\":" + String(setupLeftS()) + "}"); return; }
    if (nomadAdminPasswordSet()) { authSend(request, 409, "{\"error\":\"Already set up\"}"); return; }
    if (g_setupNextAt && (int32_t)(millis() - g_setupNextAt) < 0) {
      authSend(request, 429, "{\"error\":\"Wait\",\"wait\":" + String((g_setupNextAt - millis() + 999) / 1000) + "}");
      return;
    }
    g_setupNextAt = 0;
    setupMake(false);
    const String who = request->client() ? request->client()->remoteIP().toString() : String("?");
    webLogf("info", "Setup code shown on " NOMAD_APP_NAME "'s screen (asked by %s)", who.c_str());
    authSend(request, 200, "{\"status\":\"shown\",\"left\":" + String(SETUP_CODE_MS / 1000) + "}");
  });

  // Set the first admin password (or a reset one) with the code from the screen. The phone
  // sends the PBKDF2 record, never the password itself, as /auth/password does.
  server.on("/auth/setup", HTTP_POST, [](AsyncWebServerRequest *request) {
    const bool reset = setupLive() && g_setupIsReset;
    if (nomadAdminPasswordSet() && !reset) { authSend(request, 409, "{\"error\":\"Already set up\"}"); return; }
    JsonDocument d;
    if (!authBody(request, d)) { authSend(request, 400, "{\"error\":\"Missing body\"}"); return; }
    uint8_t salt[16], key[32];
    const uint32_t iter = d["iter"] | 0u;
    if (!authUnhex(String((const char *)(d["salt"] | "")), salt, 16) || !authUnhex(String((const char *)(d["key"] | "")), key, 32) ||
        iter < 1000 || iter > AUTH_MAX_NEW_ITER) {
      authSend(request, 400, "{\"error\":\"Bad password record\"}");   // not a guess: not counted
      return;
    }
    const uint32_t who = request->client() ? (uint32_t)request->client()->remoteIP() : 0;
    const uint32_t waitMs = nomadLoginWaitMs(who);
    if (waitMs) { authSend(request, 429, "{\"error\":\"Too many tries\",\"wait\":" + String((waitMs + 999) / 1000) + "}"); return; }
    if (!setupLive()) { authSend(request, 410, "{\"error\":\"No code is showing. Ask for a new one.\"}"); return; }
    char want[9];
    portENTER_CRITICAL(&g_authMux);
    memcpy(want, g_setupCode, 9);
    portEXIT_CRITICAL(&g_authMux);
    const bool ok = nomadCodeMatches(want, (const char *)(d["code"] | ""));
    nomadLoginResult(who, ok);
    if (!ok) {
      const uint8_t left = ++g_setupFails >= SETUP_TRIES ? 0 : SETUP_TRIES - g_setupFails;
      if (!left) setupEnd(true);
      authSend(request, 401, "{\"error\":\"Wrong code\",\"left\":" + String(left) + "}");
      return;
    }
    setupEnd(false);
    g_setupBurns = 0;
    if (!authStoreRecord(authRecordString(iter, salt, key))) {   // ends every session, saves
      authSend(request, 500, "{\"error\":\"Couldn't save the password on " NOMAD_APP_NAME "\"}");
      return;
    }
    g_mainPageDirty = true;
    webLogf(reset ? "warning" : "success", reset ? "Admin password reset with the code from the screen: every device signs in again"
                                                 : "Admin password set with the code from the screen");
    authIssue(request, 200, d["remember"] | false, d["cookie"] | false, "\"status\":\"set\"");
  });

  // the page for the two calls above, from flash (plan 6.1 §4.4)
  server.on("/setup", HTTP_GET, [](AsyncWebServerRequest *request) {
    AsyncWebServerResponse *r = request->beginResponse(200, "text/html", (const uint8_t *)kNomadSetupPage, sizeof(kNomadSetupPage) - 1);
    if (!r) { request->send(503); return; }
    r->addHeader("Cache-Control", "no-store");
    request->send(r);
  });

  server.on("/auth/login", HTTP_POST, [](AsyncWebServerRequest *request) {
    JsonDocument d;
    const bool hasBody = authBody(request, d);
    const bool remember = hasBody && (d["remember"] | false);
    if (!nomadAdminPasswordSet()) {   // nothing to sign in with: set one up with the screen code
      authSend(request, 409, "{\"error\":\"Not set up\",\"setup\":true}");
      return;
    }
    if (!hasBody) { authSend(request, 400, "{\"error\":\"Missing body\"}"); return; }
    // checked before the guess is even read, so a locked-out device does no work
    const uint32_t who = request->client() ? (uint32_t)request->client()->remoteIP() : 0;
#if NOMAD_BENCH
    const uint32_t whoKey = request->hasParam("benchip") ? (uint32_t)request->getParam("benchip")->value().toInt() : who;   // a made-up address, to try the cap across addresses
#else
    const uint32_t whoKey = who;
#endif
    const uint32_t waitMs = nomadLoginWaitMs(whoKey);
    if (waitMs) { authSendWait(request, waitMs); return; }
    bool ok = false, upgrade = false;
    String plain;
    AuthRecord r;
    const bool v2 = authParse(settings.adminPassword, r);
    switch (authLoginCheck(v2, d["proof"].is<const char *>() && d["nonce"].is<const char *>())) {
      case AUTH_CHECK_PROOF:
        ok = authProofOk(d, r);
        break;
      case AUTH_CHECK_REFUSE:
        // a typed password against a v2 record (NomadAuthCore.h): nothing is checked, so it
        // isn't counted as a guess either
        // (today's page gets here only if the password was upgraded between its challenge and
        // this request, and its retry asks for a new challenge)
        authSend(request, 400, "{\"error\":\"Sign in with the challenge, not the password itself. If this keeps happening, "
                               "the page is too old: copy the current interface to the card.\",\"challenge\":true}");
        return;
      case AUTH_CHECK_PLAIN:
        // a card still holding the old form, from today's page ("password") or an older one ("hash")
        plain = String((const char *)(d["password"] | (d["hash"] | "")));
        ok = plain.length() && authPlainMatches(plain);
        upgrade = ok;
        break;
    }
    nomadLoginResult(whoKey, ok);
    if (!ok) { authSend(request, 401, "{\"error\":\"Invalid password\"}"); return; }
    if (upgrade) {
      authSetPlain(plain);          // stored the new way from now on (ends other sessions)
      webLogf("info", "Admin password upgraded to the salted form");
    }
    // the phone's time, so the 30 days are close to real days (one phone only moves it forward)
    const double t = d["t"] | 0.0;
    if (t > 0 && nomadClockFromPhone(who, (int64_t)t)) nomadClockSave();
    authIssue(request, 200, remember, d["cookie"] | false, "");
  });

  server.on("/auth/logout", HTTP_POST, [](AsyncWebServerRequest *request) {
    const int me = authFindSession(request);
    if (me < 0) { authSendClear(request, 401, "{\"error\":\"Unauthorized\"}"); return; }
    JsonDocument d;
    const bool all = authBody(request, d) && (d["all"] | false);
    bool keptChanged = false;
    portENTER_CRITICAL(&g_authMux);
    for (int i = 0; i < AUTH_SESSIONS; ++i) {
      if (!g_authSessions[i].used || (!all && i != me)) continue;
      keptChanged |= g_authSessions[i].remember;
      g_authSessions[i].used = false;
    }
    portEXIT_CRITICAL(&g_authMux);
    if (keptChanged) authSaveKept();
    authSendClear(request, 200, "{\"status\":\"ok\"}");
  });

  server.on("/auth/sessions", HTTP_GET, [](AsyncWebServerRequest *request) {
    const int me = authFindSession(request);
    if (me < 0) { authSend(request, 401, "{\"error\":\"Unauthorized\"}"); return; }
    int n = 0, kept = 0;
    bool meKept;
    uint32_t confirmLeft = 0;
    portENTER_CRITICAL(&g_authMux);
    const uint32_t ms = millis();
    for (auto &s : g_authSessions) {
      if (!s.used || (!s.remember && (ms - s.lastMs > AUTH_IDLE_MS || ms - s.bornMs > AUTH_SESSION_MAX_MS))) continue;
      ++n;
      kept += s.remember;
    }
    const AuthSession &m = g_authSessions[me];
    meKept = m.remember;
    if (m.confirmUntil && (int32_t)(m.confirmUntil - ms) > 0) confirmLeft = (m.confirmUntil - ms) / 1000;
    portEXIT_CRITICAL(&g_authMux);
    // cookie: this firmware takes the sign-in as a cookie (pages check before asking for one)
    authSend(request, 200, "{\"mode\":\"" + String(authMode()) + "\",\"signedIn\":" + String(n) + ",\"kept\":" + String(kept) +
                               ",\"cookie\":true,\"me\":{\"kept\":" + (meKept ? "true" : "false") + ",\"confirmed\":" + String(confirmLeft) + "}}");
  });

  // The password again, for checkAdminConfirmed: the same challenge as signing in, on a
  // signed-in session, throttled like a sign-in (a wrong answer counts as a wrong guess).
  server.on("/auth/confirm", HTTP_POST, [](AsyncWebServerRequest *request) {
    const int me = authFindSession(request);
    if (me < 0) { authSend(request, 401, "{\"error\":\"Unauthorized\"}"); return; }
    JsonDocument d;
    if (!authBody(request, d)) { authSend(request, 400, "{\"error\":\"Missing body\"}"); return; }
    const uint32_t who = authWho(request);
    const uint32_t waitMs = nomadLoginWaitMs(who);
    if (waitMs) { authSendWait(request, waitMs); return; }
    AuthRecord r;
    bool ok;
    if (authParse(settings.adminPassword, r)) ok = authProofOk(d, r);
    else {
      const String pw = String((const char *)(d["password"] | ""));
      ok = pw.length() && authPlainMatches(pw);
    }
    nomadLoginResult(who, ok);
    if (!ok) { authSend(request, 401, "{\"error\":\"Wrong password\",\"confirm\":true}"); return; }
    portENTER_CRITICAL(&g_authMux);
    AuthSession &s = g_authSessions[me];
    if (s.used) { s.confirmAt = millis(); s.confirmUntil = (s.confirmAt + AUTH_CONFIRM_MS) | 1; }
    portEXIT_CRITICAL(&g_authMux);
    authSend(request, 200, "{\"ok\":true,\"for\":" + String(AUTH_CONFIRM_MS / 1000) + "}");
  });

  server.on("/auth/password", HTTP_POST, [](AsyncWebServerRequest *request) {
    if (!checkAdminAuth(request)) { authSend(request, 401, "{\"error\":\"Unauthorized\"}"); return; }
    if (!checkAdminConfirmed(request)) { nomadSendConfirm(request); return; }
    JsonDocument d;
    if (!authBody(request, d)) { authSend(request, 400, "{\"error\":\"Missing body\"}"); return; }
    if (d["disable"] | false) {      // a unit without an admin password has no admin at all
      authSend(request, 400, "{\"error\":\"The admin password can't be removed. Set a new one instead.\"}");
      return;
    }
    // worked out on the phone: the password itself never comes over the air
    uint8_t salt[16], key[32];
    const uint32_t iter = d["iter"] | 0u;
    if (authUnhex(String((const char *)(d["salt"] | "")), salt, 16) && authUnhex(String((const char *)(d["key"] | "")), key, 32) &&
        iter >= 1000 && iter <= AUTH_MAX_NEW_ITER) {
      if (!authStoreRecord(authRecordString(iter, salt, key))) { authSend(request, 500, "{\"error\":\"Couldn't save the password on " NOMAD_APP_NAME "\"}"); return; }
    } else {
      const String pw = String((const char *)(d["password"] | ""));
      const char *problem = authPlainProblem(pw);
      if (problem) { authSend(request, 400, String("{\"error\":\"") + problem + "\"}"); return; }
      if (!authSetPlain(pw)) { authSend(request, 500, "{\"error\":\"Couldn't save the password on " NOMAD_APP_NAME "\"}"); return; }
    }
    webLogf("info", "Admin password changed: every device signs in again");
    // this device stays signed in
    authIssue(request, 200, d["remember"] | false, d["cookie"] | false, "\"status\":\"set\"");
  });
}
