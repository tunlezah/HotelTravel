// NomadUpdateConfig.h - where this build of Nomad looks for updates, and whose signature it
// accepts. Everything that makes this fork (github.com/tunlezah/travel) different from the
// original Jcorp Nomad (nomadflash.jcorptech.net) in those respects lives here, so merging the
// original's changes rarely touches it.
//
// Nothing here makes Nomad go online by itself: the device fetches only when an admin presses
// Check for updates in WiFi Mode, and the phone fetches the rest.
//
// Included by NomadUpdate.h and NomadFirmware.h, before anything else uses these names.
// NomadUpdate.h still has upstream's #ifndef defaults (version 5.0, channel "experimental",
// nomadflash); they come after this file and never apply. They are left there on purpose so
// upstream's version and URL bumps merge without a conflict (plan decision D4).
#ifndef NOMAD_UPDATE_CONFIG_H
#define NOMAD_UPDATE_CONFIG_H
#include <stddef.h>
#include "NomadBrand.h"   // NOMAD_APP_NAME, the product's name: this fork's too

// The firmware version, the only place it is written. Releases are tagged v<this>, and
// tools/build.sh --release checks the tag against it. Numbers only (1.0.0, 1.0.1, ...):
// fwCompare reads up to four numbers, so "1.1.0-rc1" would count as 1.1.0.
// Travel numbers its own releases from 1.0.0 (2026-11-28). Before that this fork's builds
// said 5.0.1, after upstream's 5.0; a unit still on one of those takes 1.0.0 over USB only
// (over the air it takes only a newer version, and those builds had no keys anyway).
#ifndef NOMAD_FW_VERSION
#define NOMAD_FW_VERSION "1.0.1"
#endif

// named in messages and the admin panel
#define NOMAD_UPDATE_SOURCE "tunlezah/travel on GitHub"

// <base><channel>/firmware.json (the device) and <base><channel>/ui-manifest.txt (the phone).
// A GitHub Pages site built from this repo's releases (plan U §4.2).
#ifndef NOMAD_UPDATE_BASE
#define NOMAD_UPDATE_BASE "https://tunlezah.github.io/travel/update/v1/"
#endif

// The channel a new unit follows. Main builds and release tags say "stable"; CI refuses a
// release whose build stamp says anything else. (Upstream's builds follow "experimental".)
#ifndef NOMAD_UPDATE_CHANNEL
#define NOMAD_UPDATE_CHANNEL "stable"
#endif

#define NOMAD_FLASH_URL "https://tunlezah.github.io/travel/flash/"     // flashing over USB, in a browser
#define NOMAD_RELEASES_URL "https://github.com/tunlezah/travel/releases"

// which board this firmware drives: an image for another one is refused (a USB-C image on a
// USB-A board runs fine with a dark screen, which no self-test can see). Moved here from
// NomadFirmware.h, unchanged, because both updaters need it. BOARD_USB_C comes from
// tools/build.sh (-DBOARD_USB_C=1) or NomadScreen.h.
#ifndef NOMAD_BOARD_ID
#if defined(NOMAD_BOARD_P4_NANO)
#define NOMAD_BOARD_ID "p4-nano"
#elif defined(CONFIG_IDF_TARGET_ESP32P4)
#define NOMAD_BOARD_ID "p4-wifi6"
#elif BOARD_USB_C
#define NOMAD_BOARD_ID "s3-usbc"
#else
#define NOMAD_BOARD_ID "s3-usba"
#endif
#endif

// one public key updates may be signed with: a short name people see, and its DER bytes
// (a 91-byte P-256 SubjectPublicKeyInfo)
struct NomadPubKey { const char *name; const unsigned char *der; size_t len; };

// The keys this build trusts, for firmware now and the interface manifest once 6.6 lands (one
// key set for both, decision D1). Written by tools/nomadfw.py header --format fw-release; until
// the owner makes keys it is a placeholder with NOMAD_FW_KEY_COUNT 0, and every over-the-air
// file is refused before a byte is written. USB flashing always works.
// Bench builds (tools/build.sh --define NOMAD_FW_DEVKEY) trust a throwaway key instead, made by
// tools/nomadfw.py keygen --dev fw and never committed. Upstream's NomadFirmwareKey.h is not
// trusted: an image signed by the original author is refused (plan U, decision O6).
#if NOMAD_FW_DEVKEY
#include "NomadFirmwareKeyDev.h"
#ifndef NOMAD_FW_KEY_COUNT   // a one-key header: make it a list of one
static const NomadPubKey NOMAD_FW_KEYS[] = { { "bench", NOMAD_FW_PUBKEY, NOMAD_FW_PUBKEY_LEN } };
#define NOMAD_FW_KEY_COUNT 1
#endif
#else
#include "NomadReleaseKeys.h"
#endif

#endif  // NOMAD_UPDATE_CONFIG_H
