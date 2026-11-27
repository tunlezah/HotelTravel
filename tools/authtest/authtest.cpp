// authtest: the admin session's pure rules (firmware/JcorpNomadProject/NomadAuthCore.h) on a
// PC: the sign-in cookie parser, the kept sign-in lifetimes and which check a sign-in gets.
// Cases follow plan 6.3 §7.
//
//   tools/authtest/run.sh        (built with AddressSanitizer: a read past a NUL fails)

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

#include "../../firmware/JcorpNomadProject/NomadAuthCore.h"

static int g_pass = 0, g_fail = 0;
static void check(bool ok, const char *what, int line) {
  if (ok) { g_pass++; return; }
  g_fail++;
  printf("FAIL  line %d: %s\n", line, what);
}
#define T(expr) check((expr), #expr, __LINE__)

static const std::string HEX = "00112233445566778899aabbccddeeff0123456789abcdef0123456789ABCDEF";

// parse a header held in an exactly-sized heap block, so ASan catches any read past its NUL
static bool parse(const std::string &h, uint8_t out[32]) {
  char *b = (char *)malloc(h.size() + 1);
  memcpy(b, h.c_str(), h.size() + 1);
  const bool ok = authCookieToken(b, out);
  free(b);
  return ok;
}
static bool tokIs(const uint8_t t[32], const std::string &hex) {
  for (int i = 0; i < 32; i++) {
    const int v = authNibble(hex[2 * i]) * 16 + authNibble(hex[2 * i + 1]);
    if (t[i] != v) return false;
  }
  return true;
}

int main() {
  uint8_t t[32];
  // --- where the cookie sits
  T(parse("nomad_admin=" + HEX, t) && tokIs(t, HEX));                       // alone
  T(parse("nomad_admin=" + HEX + "; theme=dark", t) && tokIs(t, HEX));      // first
  T(parse("a=1; nomad_admin=" + HEX + "; b=2", t) && tokIs(t, HEX));        // middle
  T(parse("a=1;nomad_admin=" + HEX, t) && tokIs(t, HEX));                   // last, no space
  T(t[31] == 0xEF && t[0] == 0x00);                                         // upper-case hex taken
  // --- what is refused
  T(!parse("xnomad_admin=" + HEX, t));                                      // another name's tail
  T(!parse("nomad_admin=" + HEX.substr(0, 63), t));                         // 63 hex
  T(!parse("nomad_admin=" + HEX + "0", t));                                 // 65 hex
  T(!parse("nomad_admin=" + HEX.substr(0, 62) + "zz", t));                  // not hex
  T(!parse("nomad_admin=", t));                                             // empty
  T(!parse("", t));
  T(!authCookieToken(nullptr, t));
  T(!parse("nomad_admin " + HEX, t));                                       // no '='
  T(!parse("NOMAD_ADMIN=" + HEX, t));                                       // names are exact
  // --- a bad duplicate is skipped, the next good one taken
  {
    const std::string good = std::string(64, 'a');
    T(parse("nomad_admin=xyz; nomad_admin=" + good, t) && tokIs(t, good));
    T(parse("nomad_admin=" + HEX.substr(0, 40) + "; nomad_admin=" + good, t) && tokIs(t, good));
  }
  // --- never past the NUL: every prefix of a good header, each in its own block
  {
    const std::string h = "a=1; nomad_admin=" + HEX;
    int accepted = 0;
    for (size_t n = 0; n <= h.size(); n++) accepted += parse(h.substr(0, n), t);
    T(accepted == 1);                                                       // only the whole one
  }

  // --- kept sign-in lifetimes: 30 days at most, 14 unused, the clock going back
  const int64_t D = 86400000LL, MAX = 30 * D, IDLE = 14 * D, now = 1800000000000LL;
  T(!authKeptExpired(now, now, now, MAX, IDLE));                            // fresh
  T(!authKeptExpired(now, now - 29 * D, now, MAX, IDLE));
  T(authKeptExpired(now, now - 31 * D, now, MAX, IDLE));
  T(!authKeptExpired(now, now - 20 * D, now - 13 * D, MAX, IDLE));          // idle 13 days
  T(authKeptExpired(now, now - 20 * D, now - 15 * D, MAX, IDLE));           // idle 15 days
  T(authKeptExpired(now, now + 2 * D, now, MAX, IDLE));                     // issued "in the future"
  T(!authKeptExpired(now, now + D / 2, 0, MAX, IDLE));                      // a little ahead: clock wobble
  T(!authKeptExpired(now, now - 20 * D, 0, MAX, IDLE));                     // used 0: no idle rule
  T(authKeptExpired(now, now - 31 * D, 0, MAX, IDLE));                      // but the 30 days still

  // --- which check a sign-in gets: a v2 record takes only a challenge proof, never a typed
  //     password (PBKDF2 on the network task); a record kept the old way takes the password
  //     (the upgrade to v2), and a proof means nothing to it
  T(authLoginCheck(true, true) == AUTH_CHECK_PROOF);                        // today's page (and any since Mk4.8)
  T(authLoginCheck(true, false) == AUTH_CHECK_REFUSE);                      // {"password"} or {"hash"}: refused
  T(authLoginCheck(false, false) == AUTH_CHECK_PLAIN);                      // legacy record: the upgrade
  T(authLoginCheck(false, true) == AUTH_CHECK_PLAIN);                       // legacy record: no key to prove with

  printf("%d passed, %d failed\n", g_pass, g_fail);
  return g_fail ? 1 : 0;
}
