// NomadNetGuard.h - who Nomad answers to on a network (plan 6.5 §4.1).
//
// Pure rules, no Arduino and no server code, so tools/guardtest runs this file unchanged on a
// PC. Identical on every firmware line, like NomadGuard.h.
//   - the Host a request names: Nomad's own address, or one of its own names, nothing else.
//     A page anywhere on the internet can point a name it owns at Nomad's address (DNS
//     rebinding) and then read Nomad as that name; refusing foreign names closes that.
//   - a write some other page made the browser send (Sec-Fetch-Site, Origin)
//   - SSDP: answer only Nomad's own network, and no faster than TVs need
#pragma once
#include <stdint.h>
#include <string.h>
#include <strings.h>
#include "NomadBrand.h"   // NOMAD_HOST_NAME

// Names Nomad answers to besides its own address. None of them can be registered on the
// internet ("local", "lan", "home", "home.arpa" (RFC 8375) and the bare NOMAD_HOST_NAME are
// not delegated: NomadBrand.h says how the host name is chosen), so no web page anywhere can
// point one of them at Nomad and come back as us. The captive DNS answers these too
// (NomadDNS.cpp), so DNS and HTTP agree.
static const char *const kNomadOwnNames[] = {
  NOMAD_HOST_NAME, NOMAD_HOST_NAME ".local", NOMAD_HOST_NAME ".lan", NOMAD_HOST_NAME ".home",
  NOMAD_HOST_NAME ".home.arpa", "www." NOMAD_HOST_NAME,
};

static inline bool nomadIsOwnName(const char *name, size_t n) {
  for (const char *own : kNomadOwnNames)
    if (strlen(own) == n && strncasecmp(name, own, n) == 0) return true;
  return false;
}

// Strict dotted decimal: four parts of 1 to 3 digits, no leading zero, each 0-255. Browsers
// send IPv4 hosts in this form already (the URL parser rewrites 0xC0.168.4.1 and 3232236545),
// so anything else is not a browser.
static inline bool nomadParseIPv4(const char *s, size_t n, uint8_t out[4]) {
  size_t i = 0;
  for (int part = 0; part < 4; ++part) {
    if (part) { if (i >= n || s[i] != '.') return false; ++i; }
    const size_t start = i;
    unsigned v = 0;
    while (i < n && s[i] >= '0' && s[i] <= '9' && i - start < 3) v = v * 10 + (unsigned)(s[i++] - '0');
    const size_t len = i - start;
    if (len == 0 || v > 255 || (len > 1 && s[start] == '0')) return false;
    out[part] = (uint8_t)v;
  }
  return i == n;
}

// ":80" (or no port) is fine; anything else is not us. Returns the length without the port
// and sets *badPort. "[v6]" literals have colons inside: they end up refused by the caller.
static inline size_t nomadStripPort80(const char *h, size_t n, bool *badPort) {
  *badPort = false;
  if (n && h[0] == '[') return n;                     // an IPv6 literal: no IPv6 on this firmware
  size_t colon = n;
  for (size_t i = 0; i < n; ++i) if (h[i] == ':') { colon = i; break; }
  if (colon == n) return n;
  if (!(n - colon == 3 && h[colon + 1] == '8' && h[colon + 2] == '0')) *badPort = true;
  return colon;
}

// host: the Host header. self: the address this connection arrived on (the AP or STA IP).
static inline bool nomadHostIsOurs(const char *host, size_t n, const uint8_t self[4]) {
  if (n == 0) return true;        // HTTP/1.0 clients (old TVs) send none; a browser always does
  bool badPort;
  n = nomadStripPort80(host, n, &badPort);
  if (badPort) return false;      // Nomad listens on 80 only (a router's port-forward is refused)
  if (n && host[n - 1] == '.') n--;                         // "traveller.local." is the same name
  if (n == 0) return false;
  uint8_t ip[4];
  if (nomadParseIPv4(host, n, ip)) return memcmp(ip, self, 4) == 0;
  return nomadIsOwnName(host, n);  // "[v6]" literals end up here and are refused
}

// A write some other page made the browser send. fetchSite/origin are nullptr when absent.
static inline bool nomadWriteFromElsewhere(const char *fetchSite, const char *origin, const char *host, size_t hostLen) {
  // Nomad's pages only ever write to themselves: anything but same-origin (or "none", a typed
  // address) came from somewhere else, same-site included
  if (fetchSite && strcasecmp(fetchSite, "same-origin") && strcasecmp(fetchSite, "none")) return true;
  if (!origin) return false;                                // old browsers, TVs, curl
  if (strncasecmp(origin, "http://", 7)) return true;       // "null", https://, file://
  bool b1, b2;
  const size_t on = nomadStripPort80(origin + 7, strlen(origin + 7), &b1);
  const size_t hn = nomadStripPort80(host, hostLen, &b2);
  return b1 || b2 || on != hn || strncasecmp(origin + 7, host, hn) != 0;
}

// SSDP: answer only Nomad's own network, and no faster than TVs need. One bucket for every
// asker: 12 answers at once (a few TVs opening their source lists), then 4 a second, so a
// flood of spoofed searches gets at most about 1.2 KB/s out of Nomad whatever comes in.
struct NomadSsdpGate {
  static const uint16_t kBurst = 12;
  static const uint32_t kRefillMs = 250;
  uint32_t net = 0, mask = 0, lastMs = 0;   // lwIP byte order; bitwise tests don't care
  uint16_t tokens = kBurst;
  bool started = false;
  // remote is on Nomad's own subnet, and is neither the network nor the broadcast address
  bool onOurNetwork(uint32_t remote) const {
    return mask && remote && ((remote ^ net) & mask) == 0 && (remote | mask) != 0xFFFFFFFFu && (remote & ~mask) != 0;
  }
  // refill by the time gone since the last answer, then spend cost if there is enough
  bool take(uint32_t nowMs, uint16_t cost) {
    if (!started) { started = true; lastMs = nowMs; }
    const uint32_t gone = nowMs - lastMs;
    if (gone >= kRefillMs) {
      const uint32_t add = gone / kRefillMs;
      tokens = (uint16_t)((tokens + add >= kBurst) ? kBurst : tokens + add);
      lastMs += add * kRefillMs;
      if (tokens == kBurst) lastMs = nowMs;
    }
    if (tokens < cost) return false;
    tokens -= cost;
    return true;
  }
};
