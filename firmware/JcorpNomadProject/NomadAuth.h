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
// Up to AUTH_SESSIONS devices stay signed in at once. A session not kept ("Keep me signed
// in" off) ends after AUTH_IDLE_MS without use. A kept one lasts until it is signed out or
// the password changes, and is remembered across restarts in /config/sessions.json (only
// SHA-256 hashes of the tokens, so the file can't be used to sign in).
//   POST /auth/logout     body={"all":true} signs every device out
//   GET  /auth/sessions   {"signedIn":n,"kept":n}               (admin)
//   POST /auth/password   body={"salt","iter","key"} | {"password"}  (admin; it can't be removed)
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

#define AUTH_ITER 10000
#define AUTH_SESSIONS 8
#define AUTH_IDLE_MS (60UL * 60UL * 1000UL)
#define AUTH_NONCES 8
#define AUTH_NONCE_MS 60000UL
static const char *const AUTH_SESSIONS_PATH = "/config/sessions.json";

struct AuthSession { uint8_t hash[32]; uint32_t lastMs; bool remember; bool used; };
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
// The most rounds a new password may be stored with (the page uses 10,000). A typed password
// is checked on the network task at the stored count, and a big count stalls every phone.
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
  webLogf("warning", "Admin reset code shown on Nomad's screen (BOOT button held)");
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

// remembered sessions on the card
static void authSaveKept() {
  JsonDocument d;
  d["v"] = 1;
  JsonArray a = d["s"].to<JsonArray>();
  // copied under the lock, turned into text after it (no allocating inside a critical section)
  uint8_t hashes[AUTH_SESSIONS][32];
  int n = 0;
  portENTER_CRITICAL(&g_authMux);
  for (auto &s : g_authSessions) if (s.used && s.remember) memcpy(hashes[n++], s.hash, 32);
  portEXIT_CRITICAL(&g_authMux);
  for (int i = 0; i < n; ++i) a.add(authHex(hashes[i], 32));
  String json;
  serializeJson(d, json);
  queueConfigWrite(AUTH_SESSIONS_PATH, json);
}
void nomadAuthLoad() {
  File f = SD_MMC.open(AUTH_SESSIONS_PATH, FILE_READ);
  if (!f) return;
  JsonDocument d;
  const bool ok = !deserializeJson(d, f);
  f.close();
  if (!ok || !isAdminAuthRequired()) return;
  int i = 0;
  for (JsonVariant v : d["s"].as<JsonArray>()) {
    if (i >= AUTH_SESSIONS) break;
    AuthSession &s = g_authSessions[i];
    if (authUnhex(String((const char *)(v | "")), s.hash, 32)) { s.used = true; s.remember = true; s.lastMs = millis(); ++i; }
  }
  if (i) Serial.printf("[Auth] %d kept sign-in(s) restored\n", i);
}

// a new signed-in device, returns its token
static String authNewSession(bool remember) {
  uint8_t tok[32], h[32];
  authRandom(tok, sizeof(tok));
  authSha(tok, sizeof(tok), h);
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
  s.lastMs = millis();
  s.remember = remember;
  s.used = true;
  portEXIT_CRITICAL(&g_authMux);
  return authHex(tok, sizeof(tok));
}
static int authFindSession(AsyncWebServerRequest *request) {
  if (!request->hasHeader("X-Admin-Token")) return -1;
  uint8_t tok[32], h[32];
  if (!authUnhex(request->getHeader("X-Admin-Token")->value(), tok, 32)) return -1;
  authSha(tok, 32, h);
  int found = -1;
  portENTER_CRITICAL(&g_authMux);
  for (int i = 0; i < AUTH_SESSIONS; ++i) {
    AuthSession &s = g_authSessions[i];
    if (!s.used || !authSame(s.hash, h, 32)) continue;
    if (!s.remember && millis() - s.lastMs > AUTH_IDLE_MS) { s.used = false; break; }   // idle too long
    s.lastMs = millis();
    found = i;
    break;
  }
  portEXIT_CRITICAL(&g_authMux);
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

// a password typed on an older page (the plain path): the page's rules can't be trusted to
// have run there, so the basic ones are checked here (string compares only)
static const char *authPlainProblem(const String &pw) {
  if (pw.length() < 10) return "Use at least 10 characters.";
  if (pw.equalsIgnoreCase(settings.wifiPassword) || pw.equalsIgnoreCase(settings.wifiSSID))
    return "Guests know the WiFi name and password: choose a different admin password.";
  if (nomadHotspotPasswordPublished(pw.c_str(), nullptr)) return "That password is published. Choose another.";
  return nullptr;
}

// the password as typed, against whatever the card holds (v2, or the two old forms)
static bool authPlainMatches(const String &pw) {
  AuthRecord r;
  if (authParse(settings.adminPassword, r)) {
    // runs on the network task: a record with more rounds than the page sets signs in by
    // challenge only
    if (r.iter > AUTH_MAX_NEW_ITER) return false;
    uint8_t k[32];
    authDerive(pw, r.salt, r.iter, k);
    return authSame(k, r.key, 32);
  }
  uint8_t h[32];
  authSha((const uint8_t *)pw.c_str(), pw.length(), h);
  return nomadSecretEquals(pw, settings.adminPassword) || nomadSecretEquals(authHex(h, 32), settings.adminPassword);
}
static void authStoreRecord(const String &rec) {
  settings.adminPassword = rec;
  authEndAll();
  saveSettings();
  authSaveKept();
}
static void authSetPlain(const String &pw) {
  uint8_t salt[16], k[32];
  authRandom(salt, sizeof(salt));
  authDerive(pw, salt, AUTH_ITER, k);
  authStoreRecord(authRecordString(AUTH_ITER, salt, k));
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

void nomadAuthRegister(AsyncWebServer &server) {
  server.on("/auth/challenge", HTTP_GET, [](AsyncWebServerRequest *request) {
    const char *mode = authMode();
    String body = String("{\"mode\":\"") + mode + "\"";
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
    webLogf("info", "Setup code shown on Nomad's screen (asked by %s)", who.c_str());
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
    authStoreRecord(authRecordString(iter, salt, key));   // ends every session, saves
    g_mainPageDirty = true;
    webLogf(reset ? "warning" : "success", reset ? "Admin password reset with the code from the screen: every device signs in again"
                                                 : "Admin password set with the code from the screen");
    const bool remember = d["remember"] | false;
    authSend(request, 200, "{\"status\":\"set\",\"token\":\"" + authNewSession(remember) + "\"}");
    if (remember) authSaveKept();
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
    if (waitMs) {
      AsyncWebServerResponse *r = request->beginResponse(429, "application/json",
          "{\"error\":\"Too many wrong passwords\",\"wait\":" + String((waitMs + 999) / 1000) + "}");
      if (r) { r->addHeader("Retry-After", String((waitMs + 999) / 1000)); request->send(r); }
      else request->send(429);
      return;
    }
    bool ok = false, upgrade = false;
    String plain;
    AuthRecord r;
    const bool v2 = authParse(settings.adminPassword, r);
    if (d["proof"].is<const char *>() && d["nonce"].is<const char *>() && v2) {
      uint8_t n[16], proof[32], want[32];
      if (authUnhex(String((const char *)d["nonce"]), n, 16) && authUnhex(String((const char *)d["proof"]), proof, 32)) {
        bool fresh = false;
        portENTER_CRITICAL(&g_authMux);
        for (auto &x : g_authNonces) {
          if (x.used && millis() - x.at <= AUTH_NONCE_MS && authSame(x.n, n, 16)) { x.used = false; fresh = true; break; }   // good once
        }
        portEXIT_CRITICAL(&g_authMux);
        if (fresh) {
          mbedtls_md_hmac(mbedtls_md_info_from_type(MBEDTLS_MD_SHA256), r.key, 32, n, 16, want);
          ok = authSame(proof, want, 32);
        }
      }
    } else {
      // the password as typed: a card still holding the old form, or an older page ("hash")
      plain = String((const char *)(d["password"] | (d["hash"] | "")));
      ok = plain.length() && authPlainMatches(plain);
      upgrade = ok && !v2;
    }
    nomadLoginResult(whoKey, ok);
    if (!ok) { authSend(request, 401, "{\"error\":\"Invalid password\"}"); return; }
    if (upgrade) {
      authSetPlain(plain);          // stored the new way from now on (ends other sessions)
      webLogf("info", "Admin password upgraded to the salted form");
    }
    authSend(request, 200, "{\"token\":\"" + authNewSession(remember) + "\"}");
    if (remember) authSaveKept();
  });

  server.on("/auth/logout", HTTP_POST, [](AsyncWebServerRequest *request) {
    const int me = authFindSession(request);
    if (me < 0) { authSend(request, 401, "{\"error\":\"Unauthorized\"}"); return; }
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
    authSend(request, 200, "{\"status\":\"ok\"}");
  });

  server.on("/auth/sessions", HTTP_GET, [](AsyncWebServerRequest *request) {
    if (!checkAdminAuth(request)) { authSend(request, 401, "{\"error\":\"Unauthorized\"}"); return; }
    int n = 0, kept = 0;
    portENTER_CRITICAL(&g_authMux);
    for (auto &s : g_authSessions) {
      if (!s.used || (!s.remember && millis() - s.lastMs > AUTH_IDLE_MS)) continue;
      ++n;
      kept += s.remember;
    }
    portEXIT_CRITICAL(&g_authMux);
    authSend(request, 200, "{\"mode\":\"" + String(authMode()) + "\",\"signedIn\":" + String(n) + ",\"kept\":" + String(kept) + "}");
  });

  server.on("/auth/password", HTTP_POST, [](AsyncWebServerRequest *request) {
    if (!checkAdminAuth(request)) { authSend(request, 401, "{\"error\":\"Unauthorized\"}"); return; }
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
      authStoreRecord(authRecordString(iter, salt, key));
    } else {
      const String pw = String((const char *)(d["password"] | ""));
      const char *problem = authPlainProblem(pw);
      if (problem) { authSend(request, 400, String("{\"error\":\"") + problem + "\"}"); return; }
      authSetPlain(pw);
    }
    webLogf("info", "Admin password changed: every device signs in again");
    // this device stays signed in
    const bool remember = d["remember"] | false;
    authSend(request, 200, "{\"status\":\"set\",\"token\":\"" + authNewSession(remember) + "\"}");
    if (remember) authSaveKept();
  });
}
