// NomadSetup.h - first-run and reset rules that need neither the radio nor the screen,
// so tools/setuptest can run them on a PC. No Arduino here.
//
// What it decides: the hotspot password a board makes for itself (used whenever this build
// still has the CHANGEBEFORECOMPILE placeholder), the 8-digit code Nomad shows on its screen
// to let someone set the first admin password (or reset a forgotten one), which hotspot
// passwords count as published, and what a press of the BOOT button means.
#pragma once
#include <stdint.h>
#include <string.h>
#include <ctype.h>
// The hotspot password Nomad makes: 12 letters in three groups of four, "kmpx-rtqe-wnab".
// No i, l or o (they read as 1, 1 and 0 on a small screen). 23^12 = 2^54.
static const char kNomadPwLetters[] = "abcdefghjkmnpqrstuvwxyz";
#define NOMAD_GEN_PW_LEN 14
static void nomadMakeHotspotPassword(char out[NOMAD_GEN_PW_LEN + 1], uint32_t (*rnd)(void)) {
  const uint32_t n = sizeof(kNomadPwLetters) - 1, limit = 256 - (256 % n);   // 23, 253
  int o = 0, letters = 0, left = 0; uint32_t pool = 0;
  while (letters < 12) {
    if (!left) { pool = rnd(); left = 4; }
    const uint32_t b = pool & 0xff; pool >>= 8; --left;
    if (b >= limit) continue;                          // no letter more likely than another
    if (letters && letters % 4 == 0) out[o++] = '-';
    out[o++] = kNomadPwLetters[b % n]; ++letters;
  }
  out[o] = '\0';
}
// The setup code: 8 digits, leading zeros kept.
static void nomadMakeSetupCode(char out[9], uint32_t (*rnd)(void)) {
  uint32_t v;
  do { v = rnd(); } while (v >= 4200000000u);          // 42 * 10^8: every code equally likely
  v %= 100000000u;
  for (int i = 7; i >= 0; --i) { out[i] = (char)('0' + v % 10); v /= 10; }
  out[8] = '\0';
}
// The code as typed: spaces and dashes ignored, then exactly 8 digits, compared in constant time.
static bool nomadCodeMatches(const char *want, const char *typed) {
  if (!want || strlen(want) != 8 || !typed) return false;
  char t[9]; int n = 0;
  for (const char *p = typed; *p; ++p) {
    if (*p == ' ' || *p == '-') continue;
    if (*p < '0' || *p > '9' || n >= 8) return false;
    t[n++] = *p;
  }
  if (n != 8) return false;
  uint8_t d = 0;
  for (int i = 0; i < 8; ++i) d |= (uint8_t)(want[i] ^ t[i]);
  return d == 0;
}
// New hotspot passwords that are published or guessed first. Whole value, any case.
static const char *const kNomadPublishedPw[] = {
  "password", "password1", "12345678", "123456789", "1234567890", "00000000", "11111111",
  "88888888", "87654321", "qwertyui", "qwerty123", "iloveyou", "jcorp_nomad", "jcorpnomad",
  "nomad123", "nomadnomad",
};
static bool nomadSameNoCase(const char *a, const char *b) {
  for (; *a && *b; ++a, ++b) if (tolower((unsigned char)*a) != tolower((unsigned char)*b)) return false;
  return *a == *b;
}
static bool nomadHotspotPasswordPublished(const char *pw, const char *ssid) {
  if (!pw) return false;
  for (const char *k : kNomadPublishedPw) if (nomadSameNoCase(pw, k)) return true;
  return ssid && *ssid && nomadSameNoCase(pw, ssid);
}
// The BOOT button, read in loop() every pass (see the table above). The reset window is the
// first 2 minutes after Nomad is plugged in.
enum NomadBtnEvent : uint8_t { NB_NONE, NB_USB, NB_HOTSPOT, NB_RESET, NB_HINT, NB_CANCEL };
static const uint32_t NB_PRESS_MS = 40, NB_LONG_MS = 3000, NB_RESET_MS = 10000;
struct NomadBtn { uint32_t downAt; bool done; uint8_t hintLeft; };
// with NB_HINT, *hintLeft = whole seconds still to hold for the reset (0: no reset on offer)
static NomadBtnEvent nomadBtnStep(NomadBtn &b, bool low, uint32_t now, bool staMode, bool resetWindow,
                                  uint8_t *hintLeft) {
  if (low) {
    if (!b.downAt) { b.downAt = now | 1; b.done = false; b.hintLeft = 0xff; return NB_NONE; }
    if (b.done) return NB_NONE;
    const uint32_t held = now - b.downAt;
    if (resetWindow && held >= NB_RESET_MS) { b.done = true; return NB_RESET; }
    if (held >= NB_LONG_MS && (resetWindow || staMode)) {
      const uint8_t left = resetWindow ? (uint8_t)((NB_RESET_MS - held + 999) / 1000) : 0;
      if (left != b.hintLeft) { b.hintLeft = left; if (hintLeft) *hintLeft = left; return NB_HINT; }
    }
    return NB_NONE;
  }
  if (!b.downAt) return NB_NONE;
  const uint32_t held = now - b.downAt;
  const bool done = b.done, hinted = b.hintLeft != 0xff;
  b = NomadBtn{};
  if (done || held < NB_PRESS_MS) return NB_NONE;
  if (held < NB_LONG_MS) return NB_USB;
  if (staMode) return NB_HOTSPOT;
  if (resetWindow) return hinted ? NB_CANCEL : NB_NONE;
  return NB_USB;
}

// ---- WiFi Mode at boot: how long startStationMode() waits to join (todo-plan.md, B6)
// 20 s. Just after power-on with "Reconnect on every boot" ticked, up to 90 s while the
// network is missing: Travel powered from a travel router's USB port starts with the router,
// and the router's WiFi can take longer than 20 s to appear. A network that refused the
// password still gives up at 20 s. (BOOT ends the wait either way; the caller checks it.)
static const uint32_t NOMAD_STA_JOIN_MS = 20000;
static const uint32_t NOMAD_STA_ROUTER_WAIT_MS = 90000;
static bool nomadStaKeepWaiting(uint32_t waitedMs, bool justPluggedIn, bool refused) {
  if (waitedMs < NOMAD_STA_JOIN_MS) return true;
  return justPluggedIn && !refused && waitedMs < NOMAD_STA_ROUTER_WAIT_MS;
}
