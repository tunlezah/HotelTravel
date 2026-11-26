// NomadAuthCore.h - the pure parts of the admin session (plan 6.3 §4.5): reading the sign-in
// cookie out of a Cookie header, and when a kept sign-in has run out. No Arduino here, so
// tools/authtest runs this file unchanged on a PC, as guardtest does NomadGuard.h.
#pragma once
#include <stdint.h>
#include <string.h>

// One hex digit, or -1 (a NUL is -1 too, so a parse stops at the end of the string).
static inline int authNibble(char c) {
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'a' && c <= 'f') return c - 'a' + 10;
  if (c >= 'A' && c <= 'F') return c - 'A' + 10;
  return -1;
}

// The 32-byte token in a Cookie header ("a=1; nomad_admin=<64 hex>; b=2"), read in place, no
// copies. A malformed nomad_admin is skipped and a later good one taken; a name that only
// ends in nomad_admin (xnomad_admin=) never matches. Never reads past the header's NUL.
static inline bool authCookieToken(const char *h, uint8_t out[32]) {
  static const char K[] = "nomad_admin=";
  for (const char *p = h; p && *p; p = strchr(p, ';')) {
    while (*p == ';' || *p == ' ') p++;
    if (strncmp(p, K, sizeof(K) - 1)) continue;
    const char *v = p + sizeof(K) - 1;
    bool ok = true;
    for (int i = 0; i < 32 && ok; i++) {
      const int a = authNibble(v[2 * i]), b = a < 0 ? -1 : authNibble(v[2 * i + 1]);   // stops at a NUL
      if (b < 0) ok = false; else out[i] = (uint8_t)(a * 16 + b);
    }
    if (ok && (v[64] == 0 || v[64] == ';' || v[64] == ' ')) return true;
  }
  return false;
}

// A kept sign-in past its time, on Nomad's wall clock (nomadNowMs). Issued more than a day
// "in the future" means the clock went back: it ends rather than counting as young. used 0
// means not used since it was issued (no idle rule yet).
static inline bool authKeptExpired(int64_t now, int64_t issued, int64_t used, int64_t maxMs, int64_t idleMs) {
  return issued > now + 86400000LL || now - issued > maxMs || (used > 0 && now - used > idleMs);
}
