// NomadUpdate.h - updating the web interface over the internet, from the admin panel (plan 6.6).
//
// The phone does the downloading: on home WiFi it already has the internet, and TLS on the
// device would cost ~40 KB of the internal heap the streaming path is short of. What it can't
// do is decide what to trust (crypto.subtle needs https, and Nomad is plain http), so Nomad
// does that: the phone hands over the signed list of interface files exactly as it fetched it,
// Nomad checks the signature against the keys compiled into this build (NomadReleaseKeys.h,
// the same keys as firmware) and the list's rules (NomadUiManifest.h), and from then on takes a
// file only if its bytes hash to what the signed list says for that path.
//
//   GET  /api/update/env                 mode, firmware, channel, manifest URL, keys, installed (admin)
//   POST /api/update/channel?name=stable|experimental   which channel this Nomad follows (admin)
//   POST /api/update/manifest[?older=1]  body: the signed list as fetched (admin); checked on a task
//   GET  /api/update/check               verifying | hashing | ready (what's changed) | committing |
//                                        done | failed (admin)
//   POST /api/update/stage?i=I&path=P    body: file I of the list (admin). Written beside the
//                                        original as P.nomad-new, kept only if it hashes to the
//                                        signed sha. P must be the list's own spelling.
//   POST /api/update/commit              swap every staged file in, delete the removed ones (admin,
//                                        password typed again recently)
//   POST /api/update/abort               delete every staged file (admin)
//
// Only interface files can be written: what NomadGuard's isInterfacePath() calls the web
// interface (root files with an extension, /assets, /EmulatorJS). Media, /config and the
// dotfiles are out of reach whatever the list says, since the parser refuses any other path.

#ifndef NOMAD_UPDATE_H
#define NOMAD_UPDATE_H

#include <Arduino.h>
#include "src/AsyncWebServer/ESPAsyncWebServer.h"   // carried here, with Nomad's limits (src/AsyncWebServer/README.md)
#include <esp_heap_caps.h>
#include <mbedtls/sha256.h>
#include <esp_task_wdt.h>
#include <map>
#include <vector>
#include "NomadSD.h"
#include "NomadGuard.h"
#include "NomadSign.h"         // the one signature check (D5)
#include "NomadUiManifest.h"   // the signed list of interface files: parser and policy
#include "NomadUpdateConfig.h"   // this fork's version, update site, channel and keys: wins over the defaults below
#include <Preferences.h>

// Upstream's defaults, kept so its version and URL bumps merge cleanly. NomadUpdateConfig.h
// above defines all three first, so none of these apply (plan decision D4).
#ifndef NOMAD_FW_VERSION
#define NOMAD_FW_VERSION "5.0"
#endif
#ifndef NOMAD_UPDATE_CHANNEL
#define NOMAD_UPDATE_CHANNEL "experimental"
#endif
#ifndef NOMAD_UPDATE_BASE
#define NOMAD_UPDATE_BASE "https://nomadflash.jcorptech.net/update/v1/"
#endif

// The update channel (plan U §4.4, decision D2). One build serves both channels, so moving a
// release from experimental to stable is just moving a pointer on the site. Read from NVS once
// (primed in nomadUpdateRegister, during setup) and kept as a byte; written only when the
// admin changes it (POST /api/update/channel).
static const char *const NOMAD_CHANNELS[] = { "stable", "experimental" };
static volatile uint8_t g_updChan = 0xFF;          // index into NOMAD_CHANNELS; 0xFF: not read yet
static uint8_t nomadChannelIndex(const String &c) {
  for (uint8_t i = 0; i < 2; i++) if (c == NOMAD_CHANNELS[i]) return i;
  return 0xFF;
}
static const char *nomadUpdateChannel() {
  if (g_updChan == 0xFF) {
    uint8_t i = 0xFF;
    Preferences p;
    if (p.begin("nomadfw", true)) { i = nomadChannelIndex(p.getString("chan", "")); p.end(); }
    if (i == 0xFF) i = nomadChannelIndex(NOMAD_UPDATE_CHANNEL);
    g_updChan = (i == 0xFF) ? 0 : i;               // an unknown default ("main") means stable
  }
  return NOMAD_CHANNELS[g_updChan];
}

// NOMAD_STAGE_SUFFIX, NOMAD_OLD_SUFFIX, NOMAD_UPDATE_MAX_FILES and nomadUpdatablePath() are
// in NomadUiManifest.h, with the signed list's parser (plan 6.6 §4.5)


// ---------------------------------------------------------------------------------
// State. One update at a time. The big tables live in PSRAM (never an internal fallback) and
// are freed when it is done, aborted or failed, or dropped lazily after an hour unused. The
// phase is set under g_updMux; handlers read files[] only in UPD_READY, which the task sets
// last, so the tables are never freed under a request.

enum UpdPhase : uint8_t { UPD_IDLE, UPD_VERIFYING, UPD_HASHING, UPD_READY, UPD_COMMITTING, UPD_DONE, UPD_FAILED };
enum UpdJob : uint8_t { JOB_CHECK, JOB_COMMIT, JOB_ABORT };
struct UpdState {
  volatile UpdPhase phase = UPD_IDLE;
  uint8_t *text = nullptr; size_t textLen = 0;           // PSRAM: the verified list, paths point into it
  void *textBlock = nullptr;                             // the allocation text lives in (freed as one)
  uint8_t *incoming = nullptr; size_t incomingLen = 0;   // PSRAM: a posted list waiting for the task
  void *incomingBlock = nullptr;
  NomadUiHeader hdr;
  NomadUiFile *files = nullptr;
  NomadUiDel *dels = nullptr;
  volatile uint16_t done = 0, total = 0;
  bool older = false;
  String result;           // the JSON GET /api/update/check sends in ready, done and failed
  uint32_t lastUse = 0;    // millis(): the lazy drop after NOMAD_UPD_IDLE_MS
  int inFlight = 0;        // stage requests receiving right now (network task only)
};
static UpdState g_upd;
static portMUX_TYPE g_updMux = portMUX_INITIALIZER_UNLOCKED;
static const uint32_t NOMAD_UPD_IDLE_MS = 60UL * 60 * 1000;
// the build this Nomad last installed (NVS nomadui/build and ver), read once at start-up
static uint32_t g_updInstalled = 0;
static String g_updInstalledVer;

static void nomadUpdSetPhase(UpdPhase p) {
  portENTER_CRITICAL(&g_updMux);
  g_upd.phase = p;
  portEXIT_CRITICAL(&g_updMux);
}
static void nomadUpdFreeTables() {
  if (g_upd.files) heap_caps_free(g_upd.files);
  if (g_upd.dels) heap_caps_free(g_upd.dels);
  if (g_upd.textBlock) heap_caps_free(g_upd.textBlock);
  g_upd.files = nullptr;
  g_upd.dels = nullptr;
  g_upd.text = nullptr;
  g_upd.textBlock = nullptr;
  g_upd.textLen = 0;
}
static const char *nomadUpdPath(uint16_t i) { return (const char *)g_upd.text + g_upd.files[i].path; }
static const char *nomadUpdDelPath(uint16_t j) { return (const char *)g_upd.text + g_upd.dels[j].path; }
static int nomadUpdCount(uint8_t state) {
  int n = 0;
  if (g_upd.files) for (uint16_t i = 0; i < g_upd.hdr.nFiles; i++) n += g_upd.files[i].state == state;
  return n;
}

// The card lock for a handler on the network task: a short wait, never for ever (waiting out
// a scan or a delete trips the watchdog). false: not taken.
static bool nomadUpdLock() {
  return !sdMutex || xSemaphoreTake(sdMutex, pdMS_TO_TICKS(NOMAD_NET_CARD_WAIT_MS)) == pdTRUE;
}
// the same for the worker task, which may wait longer: nothing else is waiting on it
static bool nomadUpdLockLong() {
  return !sdMutex || xSemaphoreTake(sdMutex, pdMS_TO_TICKS(5000)) == pdTRUE;
}
static void nomadUpdUnlock() { if (sdMutex) xSemaphoreGive(sdMutex); }

// Swap one staged file in. The original is renamed aside first and restored if the new one
// will not go into place, so a failure never leaves the path empty. The caller holds the lock.
static bool nomadSwapIn(const String &path) {
  const String neu = path + NOMAD_STAGE_SUFFIX, old = path + NOMAD_OLD_SUFFIX;
  if (!SD_MMC.exists(neu)) return false;
  SD_MMC.remove(old);
  const bool had = SD_MMC.exists(path);
  if (had && !SD_MMC.rename(path, old)) return false;
#if NOMAD_BENCH
  if (g_benchUpdGapMs) {
    Serial.printf("[Bench] %s moved aside, swapping in %u ms\n", path.c_str(), (unsigned)g_benchUpdGapMs);
    delay(g_benchUpdGapMs);
  }
#endif
  if (!SD_MMC.rename(neu, path)) {
    if (had) SD_MMC.rename(old, path);
    return false;
  }
  if (had) SD_MMC.remove(old);
  return true;
}

// The list of swaps and deletes is only in memory, so before the first one the paths are
// written here, and the file goes once they are all done. Power lost in between leaves it, and
// the next start finishes the job: each file still waiting as .nomad-new is swapped in, a path
// left with nothing at it gets its .nomad-old back, and a "-/path" line is deleted. Firmware
// from before deletes skips those lines (they fail nomadUpdatablePath), so going back a
// firmware in the middle of a recovery is harmless.
static const char *const NOMAD_UPDATE_JOURNAL = "/.system-index/update-swap.txt";

// setup(), once the card is mounted and before the server takes requests
static void nomadUpdateRecover() {
  if (!SD_MMC.exists(NOMAD_UPDATE_JOURNAL)) return;
  File j = SD_MMC.open(NOMAD_UPDATE_JOURNAL, FILE_READ);
  int put = 0, n = 0, gone = 0;
  while (j && j.available() && n < NOMAD_UPDATE_MAX_FILES + NOMAD_UI_MAX_REMOVES) {
    String p = j.readStringUntil('\n');
    p.trim();
    const bool del = p.startsWith("-");
    if (del) p = p.substring(1);
    if (!nomadUpdatablePath(p)) continue;
    n++;
    const String neu = p + NOMAD_STAGE_SUFFIX, old = p + NOMAD_OLD_SUFFIX;
    if (del) {
      if (SD_MMC.exists(p) && SD_MMC.remove(p)) gone++;
      SD_MMC.remove(old);
      continue;
    }
    // every staged file was checked against its signed hash before the swap began, so the
    // update is finished, not undone: a card left half old and half new is the worse outcome
    if (SD_MMC.exists(neu)) { if (nomadSwapIn(p)) put++; }
    else if (!SD_MMC.exists(p) && SD_MMC.exists(old) && SD_MMC.rename(old, p)) put++;
    if (SD_MMC.exists(p)) SD_MMC.remove(old);
  }
  if (j) j.close();
  SD_MMC.remove(NOMAD_UPDATE_JOURNAL);
  Serial.printf("[Update] an interface update was cut short: %d line(s), %d finished, %d deleted\n", n, put, gone);
}

// Where the phone fetches the signed interface manifest: <base><channel>/ui-manifest.txt (plan
// decision D3). A function rather than a macro because the channel is an admin setting (U),
// read at the time of asking.
static String nomadUiManifestUrl() {
  return String(NOMAD_UPDATE_BASE) + nomadUpdateChannel() + "/ui-manifest.txt";
}

// ---------------------------------------------------------------------------------
// The worker: one short-lived task per job, priority 1 on core 1, below the streaming task,
// so the CPU-bound signature check never competes with a film. An internal-RAM stack, because
// a commit ends with an NVS write (flash cache off). The work is in nomadUpdWork so every local
// is destroyed before vTaskDelete(NULL), which doesn't unwind the stack.

static void nomadUpdFail(const char *code, const String &why) {
  String j = "{\"state\":\"failed\",\"code\":\"";
  j += code;
  j += "\",\"error\":\"" + escapeJsonString(why) + "\"}";
  g_upd.result = j;
  nomadUpdFreeTables();
  nomadUpdSetPhase(UPD_FAILED);
  webLogf("warning", "Interface update check: %s", why.c_str());
}

// remove every staged .nomad-new (an earlier check's, or an abort)
static void nomadUpdUnstage() {
  if (!g_upd.files) return;
  for (uint16_t i = 0; i < g_upd.hdr.nFiles; i++) {
    if (g_upd.files[i].state != UI_F_STAGED) continue;
    if (nomadUpdLockLong()) { SD_MMC.remove(String(nomadUpdPath(i)) + NOMAD_STAGE_SUFFIX); nomadUpdUnlock(); }
    g_upd.files[i].state = UI_F_NEED;
    if ((i & 15) == 15) vTaskDelay(1);
  }
}

static const char *nomadUiErrText(NomadUiErr e) {
  switch (e) {
    case UI_E_SIZE: return "The update list is empty or too big.";
    case UI_E_NOSIG:
    case UI_E_SIG: return "The update list's signature doesn't check out. " NOMAD_APP_NAME " only takes interface updates signed by " NOMAD_UPDATE_SOURCE ".";
    case UI_E_PATH: return "The update list names a file " NOMAD_APP_NAME " won't let an update write.";
    case UI_E_ORDER:
    case UI_E_FORMAT: return "The update list is malformed.";
    case UI_E_CHANNEL: return "That update isn't for this " NOMAD_APP_NAME "'s update channel.";
    case UI_E_OLDER: return "That interface is older than the one installed. Tick Allow older builds to go back.";
    case UI_E_FIRMWARE: return "That interface needs newer firmware. Update the firmware first (Firmware card).";
    case UI_E_BOARD: return "That interface isn't for this " NOMAD_APP_NAME "'s board.";
    case UI_E_NOKEY: return "This firmware build has no update key, so it can't check interface updates.";
    default: return "The update list was refused.";
  }
}

// SHA-256 of one card file, read in 4 KB pieces with the card lock per piece. false: unreadable.
static bool nomadUpdHashFile(const char *path, uint8_t *buf, uint32_t size, uint8_t out[32]) {
  NomadFile64 f;
  bool opened = false;
  if (nomadUpdLockLong()) { opened = f.open(path); nomadUpdUnlock(); }
  if (!opened) return false;
  mbedtls_sha256_context ctx;
  mbedtls_sha256_init(&ctx);
  mbedtls_sha256_starts(&ctx, 0);
  uint64_t pos = 0;
  bool ok = true;
  while (pos < size) {
    if (!nomadUpdLockLong()) { ok = false; break; }
    const size_t n = f.readAt(pos, buf, 4096);
    nomadUpdUnlock();
    if (n == 0) { ok = false; break; }
    mbedtls_sha256_update(&ctx, buf, n);
    pos += n;
    if ((pos & 0x3FFFF) == 0) vTaskDelay(1);   // let streaming have the card every 256 KB
  }
  mbedtls_sha256_finish(&ctx, out);
  mbedtls_sha256_free(&ctx);
  if (nomadUpdLockLong()) { f.close(); nomadUpdUnlock(); } else f.close();
  return ok;
}

static void nomadUpdCheck() {
  // 1. what an earlier check left staged goes, then its tables
  nomadUpdUnstage();
  nomadUpdFreeTables();
  // 2. the posted list is ours now
  portENTER_CRITICAL(&g_updMux);
  g_upd.text = g_upd.incoming; g_upd.textLen = g_upd.incomingLen; g_upd.textBlock = g_upd.incomingBlock;
  g_upd.incoming = nullptr; g_upd.incomingLen = 0; g_upd.incomingBlock = nullptr;
  portEXIT_CRITICAL(&g_updMux);
  // 3. the signature over the exact bytes, before anything else is read
  size_t signedLen = 0, derLen = 0;
  uint8_t der[72];
  NomadUiErr e = nomadUiSplit(g_upd.text, g_upd.textLen, &signedLen, der, &derLen);
  if (e != UI_OK) { nomadUpdFail(nomadUiErrCode(e), nomadUiErrText(e)); return; }
  if (NOMAD_FW_KEY_COUNT == 0) { nomadUpdFail("nokey", nomadUiErrText(UI_E_NOKEY)); return; }
  const int64_t t0 = esp_timer_get_time();
  uint8_t h[32];
  nomadSha256(g_upd.text, signedLen, h);
  const int signer = nomadVerifyAnyKey(NOMAD_FW_KEYS, NOMAD_FW_KEY_COUNT, h, der, derLen);
  Serial.printf("[Update] signature checked in %d ms, stack left %u\n", (int)((esp_timer_get_time() - t0) / 1000),
                (unsigned)uxTaskGetStackHighWaterMark(NULL));
  if (signer < 0) { nomadUpdFail("sig", nomadUiErrText(UI_E_SIG)); return; }
  // 4. the header, then the tables (PSRAM only), then the body
  if ((e = nomadUiParseHeader(g_upd.text, signedLen, &g_upd.hdr)) != UI_OK) { nomadUpdFail(nomadUiErrCode(e), nomadUiErrText(e)); return; }
  g_upd.files = (NomadUiFile *)heap_caps_calloc(g_upd.hdr.nFiles, sizeof(NomadUiFile), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
  g_upd.dels = (NomadUiDel *)heap_caps_calloc(g_upd.hdr.nRemoves ? g_upd.hdr.nRemoves : 1, sizeof(NomadUiDel), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
  if (!g_upd.files || !g_upd.dels) { nomadUpdFail("memory", NOMAD_APP_NAME " is short of memory for the update list."); return; }
  if ((e = nomadUiParseBody(g_upd.text, signedLen, &g_upd.hdr, g_upd.files, g_upd.dels)) != UI_OK) { nomadUpdFail(nomadUiErrCode(e), nomadUiErrText(e)); return; }
  // 5. this Nomad's channel, firmware, board and installed build
  if ((e = nomadUiPolicy(&g_upd.hdr, nomadUpdateChannel(), NOMAD_FW_VERSION, NOMAD_BOARD_ID, g_updInstalled, g_upd.older)) != UI_OK) {
    nomadUpdFail(nomadUiErrCode(e), nomadUiErrText(e));
    return;
  }
  // 6. what the card has: a missing file or another size needs no read; the rest are hashed
  nomadUpdSetPhase(UPD_HASHING);
  g_upd.total = g_upd.hdr.nFiles;
  g_upd.done = 0;
  uint8_t *buf = (uint8_t *)heap_caps_aligned_alloc(64, 4096, MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL);
  if (!buf) { nomadUpdFail("memory", NOMAD_APP_NAME " is short of memory to check the card's files."); return; }
  uint64_t bytes = 0;
  for (uint16_t i = 0; i < g_upd.hdr.nFiles; i++) {
    NomadUiFile &f = g_upd.files[i];
    const char *p = nomadUpdPath(i);
    bool exists = false;
    uint64_t have = 0;
    if (nomadUpdLockLong()) {
      File x = SD_MMC.open(p, FILE_READ);
      if (x && !x.isDirectory()) { exists = true; have = x.size(); }
      if (x) x.close();
      nomadUpdUnlock();
    }
    f.isNew = !exists;
    if (!exists || have != f.size) f.state = UI_F_NEED;
    else if (f.size == 0) f.state = UI_F_SAME;
    else {
      uint8_t got[32];
      f.state = (nomadUpdHashFile(p, buf, f.size, got) && memcmp(got, f.sha, 32) == 0) ? UI_F_SAME : UI_F_NEED;
    }
    if (f.state == UI_F_NEED) bytes += f.size;
    g_upd.done = i + 1;
  }
  heap_caps_free(buf);
  for (uint16_t j = 0; j < g_upd.hdr.nRemoves; j++) {
    if (nomadUpdLockLong()) { g_upd.dels[j].present = SD_MMC.exists(nomadUpdDelPath(j)) ? 1 : 0; nomadUpdUnlock(); }
  }
  // 7. what's changed, as indexes into the list the phone parsed too
  String r = "{\"state\":\"ready\",\"build\":" + String(g_upd.hdr.build) + ",\"version\":\"" + escapeJsonString(g_upd.hdr.version) +
             "\",\"date\":\"" + String(g_upd.hdr.date) + "\",\"channel\":\"" + String(nomadUpdateChannel()) +
             "\",\"files\":" + String(g_upd.hdr.nFiles) + ",\"signer\":\"" + escapeJsonString(NOMAD_FW_KEYS[signer].name) + "\"";
  r.reserve(r.length() + 6 * g_upd.hdr.nFiles + 64);
  for (int pass = 0; pass < 2; pass++) {
    r += pass ? ",\"added\":[" : ",\"changed\":[";
    bool first = true;
    for (uint16_t i = 0; i < g_upd.hdr.nFiles; i++) {
      const NomadUiFile &f = g_upd.files[i];
      if (f.state != UI_F_NEED || (bool)f.isNew != (bool)pass) continue;
      if (!first) r += ',';
      first = false;
      r += String(i);
    }
    r += ']';
  }
  r += ",\"remove\":[";
  bool first = true;
  for (uint16_t j = 0; j < g_upd.hdr.nRemoves; j++) {
    if (!g_upd.dels[j].present) continue;
    if (!first) r += ',';
    first = false;
    r += String(j);
  }
  r += "],\"bytes\":" + String((unsigned long long)bytes) + ",\"installed\":" + String(g_updInstalled) + "}";
  g_upd.result = r;
  g_upd.lastUse = millis();
  nomadUpdSetPhase(UPD_READY);
  webLogf("info", "Interface build %u checked: signed by %s, %d file(s) to fetch", (unsigned)g_upd.hdr.build,
          NOMAD_FW_KEYS[signer].name, nomadUpdCount(UI_F_NEED));
}

static void nomadUpdCommit() {
  const uint32_t t0 = millis();
  // 1. empty files: made here, so the phone needn't send hundreds of empty requests
  for (uint16_t i = 0; i < g_upd.hdr.nFiles; i++) {
    NomadUiFile &f = g_upd.files[i];
    if (f.state != UI_F_NEED || f.size != 0) continue;
    if (!nomadUpdLockLong()) continue;
    const String p = nomadUpdPath(i);
    const int slash = p.lastIndexOf('/');
    if (slash > 0 && !SD_MMC.exists(p.substring(0, slash))) SD_MMC.mkdir(p.substring(0, slash));
    File x = SD_MMC.open(p + NOMAD_STAGE_SUFFIX, FILE_WRITE);
    if (x) { x.close(); f.state = UI_F_STAGED; }
    nomadUpdUnlock();
  }
  // 2. the journal: every swap and delete, before the first one
  if (nomadUpdLockLong()) {
    File j = SD_MMC.open(NOMAD_UPDATE_JOURNAL, FILE_WRITE);
    if (j) {
      for (uint16_t i = 0; i < g_upd.hdr.nFiles; i++) if (g_upd.files[i].state == UI_F_STAGED) { j.print(nomadUpdPath(i)); j.print('\n'); }
      for (uint16_t k = 0; k < g_upd.hdr.nRemoves; k++) if (g_upd.dels[k].present) { j.print('-'); j.print(nomadUpdDelPath(k)); j.print('\n'); }
      j.close();
    }
    nomadUpdUnlock();
  }
  // 3. swap each staged file in, the lock per file so films keep their reads
  int replaced = 0, removed = 0, n = 0;
  String failed;
  g_upd.total = nomadUpdCount(UI_F_STAGED) + g_upd.hdr.nRemoves;
  g_upd.done = 0;
  for (uint16_t i = 0; i < g_upd.hdr.nFiles; i++) {
    if (g_upd.files[i].state != UI_F_STAGED) continue;
    const String p = nomadUpdPath(i);
    bool ok = false;
    if (nomadUpdLockLong()) { ok = nomadSwapIn(p); nomadUpdUnlock(); }
    if (ok) { replaced++; g_upd.files[i].state = UI_F_SAME; }
    else failed += (failed.length() ? "\",\"" : "") + escapeJsonString(p);
    g_upd.done++;
    if ((++n & 15) == 0) vTaskDelay(1);
  }
  // 4. the files the release no longer has
  for (uint16_t k = 0; k < g_upd.hdr.nRemoves; k++) {
    if (!g_upd.dels[k].present) { g_upd.done++; continue; }
    if (nomadUpdLockLong()) {
      const String p = nomadUpdDelPath(k);
      if (SD_MMC.remove(p) || !SD_MMC.exists(p)) removed++;
      else failed += (failed.length() ? "\",\"" : "") + escapeJsonString(p);
      SD_MMC.remove(p + NOMAD_OLD_SUFFIX);
      nomadUpdUnlock();
    }
    g_upd.done++;
  }
  // 5. done: the journal goes
  if (nomadUpdLockLong()) { SD_MMC.remove(NOMAD_UPDATE_JOURNAL); nomadUpdUnlock(); }
  // 6. the installed build, one NVS write, only if nothing failed
  if (!failed.length()) {
    Preferences p;
    if (p.begin("nomadui", false)) { p.putUInt("build", g_upd.hdr.build); p.putString("ver", g_upd.hdr.version); p.end(); }
    g_updInstalled = g_upd.hdr.build;
    g_updInstalledVer = g_upd.hdr.version;
  }
  Serial.printf("[Update] %d swapped, %d removed in %lu ms\n", replaced, removed, (unsigned long)(millis() - t0));
  webLogf(failed.length() ? "warning" : "success", "Interface build %u installed: %d replaced, %d removed%s",
          (unsigned)g_upd.hdr.build, replaced, removed, failed.length() ? ", some failed" : "");
  g_upd.result = "{\"state\":\"done\",\"replaced\":" + String(replaced) + ",\"removed\":" + String(removed) +
                 ",\"failed\":[" + (failed.length() ? "\"" + failed + "\"" : "") + "]}";
  nomadUpdFreeTables();
  g_upd.lastUse = millis();
  nomadUpdSetPhase(UPD_DONE);
}

static void nomadUpdWork(UpdJob job) {
  if (job == JOB_CHECK) nomadUpdCheck();
  else if (job == JOB_COMMIT) nomadUpdCommit();
  else {
    nomadUpdUnstage();
    nomadUpdFreeTables();
    g_upd.result = "{\"state\":\"idle\"}";
    nomadUpdSetPhase(UPD_IDLE);
  }
}
static void nomadUpdTask(void *arg) {
  nomadUpdWork((UpdJob)(intptr_t)arg);
  vTaskDelete(NULL);
}

// Internal RAM for the task's stack and the work, checked before a job starts, so an update
// never takes what playing films need (plan 6.6 §4.6).
static bool nomadUpdMemoryOk() {
  return heap_caps_get_free_size(MALLOC_CAP_INTERNAL) >= 56 * 1024 && heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL) >= 9 * 1024;
}
static bool nomadUpdStart(UpdJob job) {
  return xTaskCreatePinnedToCore(nomadUpdTask, "updWork", 8192, (void *)(intptr_t)job, 1, NULL, 1) == pdPASS;
}

// No timer: a list left ready, done or failed for an hour is dropped on the next update
// request (about 155 KB of PSRAM is otherwise held until then, which is harmless).
static void nomadUpdTouch() {
  const UpdPhase ph = g_upd.phase;
  if ((ph != UPD_READY && ph != UPD_DONE && ph != UPD_FAILED) || g_upd.inFlight > 0) return;
  if (millis() - g_upd.lastUse <= NOMAD_UPD_IDLE_MS) return;
  if (ph == UPD_READY && nomadUpdCount(UI_F_STAGED) > 0) {
    nomadUpdSetPhase(UPD_COMMITTING);   // busy while the abort job runs
    if (!nomadUpdStart(JOB_ABORT)) nomadUpdSetPhase(UPD_READY);
    return;
  }
  nomadUpdFreeTables();
  g_upd.result = "{\"state\":\"idle\"}";
  nomadUpdSetPhase(UPD_IDLE);
}

// ---------------------------------------------------------------------------------
// staging: one file of the verified list, by its index

struct NomadStage {
  uint16_t idx = 0;
  File file;
  size_t got = 0;
  mbedtls_sha256_context ctx;
  bool failed = false;
  bool busy = false;     // the card was busy: answered 503 so the page sends it again
};
static std::map<AsyncWebServerRequest *, NomadStage *> g_updStaging;

static void nomadStageDrop(AsyncWebServerRequest *r, bool removeFile) {
  auto it = g_updStaging.find(r);
  if (it == g_updStaging.end()) return;
  NomadStage *s = it->second;
  // the file has to be closed whatever the card is doing, so a wait that runs out goes ahead
  const bool locked = nomadUpdLock();
  if (s->file) s->file.close();
  if (removeFile && g_upd.files) SD_MMC.remove(String(nomadUpdPath(s->idx)) + NOMAD_STAGE_SUFFIX);
  if (locked) nomadUpdUnlock();
  mbedtls_sha256_free(&s->ctx);
  delete s;
  g_updStaging.erase(it);
  if (g_upd.inFlight > 0) g_upd.inFlight--;
}

// the list entry a stage request names, or -1: in READY, i in range, and path the list's own
// spelling byte for byte (a page that parsed the list differently is caught here)
static int nomadStageEntry(AsyncWebServerRequest *r) {
  if (g_upd.phase != UPD_READY || !g_upd.files || !r->hasParam("i") || !r->hasParam("path")) return -1;
  const long i = r->getParam("i")->value().toInt();
  if (i < 0 || i >= g_upd.hdr.nFiles || r->getParam("i")->value() != String(i)) return -1;
  if (strcmp(r->getParam("path")->value().c_str(), nomadUpdPath((uint16_t)i)) != 0) return -1;
  return (int)i;
}

static void nomadStageBody(AsyncWebServerRequest *request, uint8_t *data, size_t len, size_t index, size_t total) {
  if (index == 0) {
    if (!checkAdminAuth(request)) return;                           // answered in the request handler
    const int i = nomadStageEntry(request);
    if (i < 0 || total != g_upd.files[i].size) return;              // the signed size, exactly
    NomadStage *s = new NomadStage();
    s->idx = (uint16_t)i;
    mbedtls_sha256_init(&s->ctx);
    mbedtls_sha256_starts(&s->ctx, 0);
    const String path = nomadUpdPath(s->idx);
    if (nomadUpdLock()) {
      const int slash = path.lastIndexOf('/');
      if (slash > 0) {                                                // new folder under /assets
        const String dir = path.substring(0, slash);
        if (!SD_MMC.exists(dir)) SD_MMC.mkdir(dir);
      }
      SD_MMC.remove(path + NOMAD_STAGE_SUFFIX);
      s->file = SD_MMC.open(path + NOMAD_STAGE_SUFFIX, FILE_WRITE);
      nomadUpdUnlock();
    } else {
      s->busy = true;
    }
    if (!s->file) s->failed = true;
    g_updStaging[request] = s;
    g_upd.inFlight++;
    request->onDisconnect([request]() { nomadStageDrop(request, true); });
  }
  auto it = g_updStaging.find(request);
  if (it == g_updStaging.end()) return;
  NomadStage *s = it->second;
  if (s->failed) return;
  mbedtls_sha256_update(&s->ctx, data, len);
  if (!nomadUpdLock()) { s->failed = s->busy = true; return; }
  if (s->file.write(data, len) != len) s->failed = true;
  nomadUpdUnlock();
  s->got += len;
}

static void nomadStageDone(AsyncWebServerRequest *request) {
  if (!checkAdminAuth(request)) { nomadStageDrop(request, true); request->send(401, "application/json", "{\"error\":\"admin\"}"); return; }
  nomadUpdTouch();
  g_upd.lastUse = millis();
  auto it = g_updStaging.find(request);
  if (it == g_updStaging.end()) {
    const int i = nomadStageEntry(request);
    if (i < 0) { request->send(409, "application/json", "{\"error\":\"not ready, or not that file\"}"); return; }
    // an empty file is made at commit; anything else arrived without its body
    if (g_upd.files[i].size != 0) { request->send(400, "application/json", "{\"error\":\"the size isn't the signed one\"}"); return; }
    request->send(200, "application/json", "{\"staged\":" + String(nomadUpdCount(UI_F_STAGED)) + ",\"need\":" + String(nomadUpdCount(UI_F_NEED)) + "}");
    return;
  }
  NomadStage *s = it->second;
  uint8_t digest[32];
  mbedtls_sha256_finish(&s->ctx, digest);
  const uint16_t idx = s->idx;
  const bool ok = !s->failed && g_upd.files && s->got == g_upd.files[idx].size && memcmp(digest, g_upd.files[idx].sha, 32) == 0;
  const bool wasBusy = s->busy;
  {
    const bool locked = nomadUpdLock();
    if (s->file) s->file.close();
    if (locked) nomadUpdUnlock();
  }
  if (!ok) {
    nomadStageDrop(request, true);
    if (wasBusy) nomadSendBusy(request, "application/json", "{\"error\":\"busy\"}");
    else request->send(422, "application/json", "{\"error\":\"That file doesn't match the signed list\"}");
    return;
  }
  nomadStageDrop(request, false);
  g_upd.files[idx].state = UI_F_STAGED;
  request->send(200, "application/json", "{\"staged\":" + String(nomadUpdCount(UI_F_STAGED)) + ",\"need\":" + String(nomadUpdCount(UI_F_NEED)) + "}");
}

// the posted list, collected in PSRAM as it arrives (no internal fallback)
struct UpdBody { size_t len, got; uint8_t data[]; };

// ---------------------------------------------------------------------------------
// routes

// Needs escapeJsonString, webLogf, g_staMode and checkAdminAuth from the sketch, so it is
// included after them.
static void nomadUpdateRegister(AsyncWebServer &server) {
  nomadUpdateChannel();   // read the channel from NVS now, in setup, not on the network task
  {
    Preferences p;
    if (p.begin("nomadui", true)) { g_updInstalled = p.getUInt("build", 0); g_updInstalledVer = p.getString("ver", ""); p.end(); }
  }
  // what the admin page needs to draw the card; nothing fetched from outside before Check
  server.on("/api/update/env", HTTP_GET, [](AsyncWebServerRequest *r) {
    if (!checkAdminAuth(r)) { r->send(401, "application/json", "{\"error\":\"admin\"}"); return; }
    nomadUpdTouch();
    static const char *const PH[] = { "idle", "verifying", "hashing", "ready", "committing", "done", "failed" };
    String j = "{\"mode\":\"" + String(g_staMode ? "station" : "hotspot") + "\"";
    j += ",\"firmware\":\"" NOMAD_FW_VERSION "\",\"channel\":\"" + String(nomadUpdateChannel()) + "\"";
    j += ",\"manifest\":\"" + nomadUiManifestUrl() + "\"";
    j += ",\"source\":\"" NOMAD_UPDATE_SOURCE "\",\"flash\":\"" NOMAD_FLASH_URL "\",\"channels\":[\"stable\",\"experimental\"]";
    j += ",\"uiFormat\":2,\"keys\":" + String((int)NOMAD_FW_KEY_COUNT);
    if (g_updInstalled) j += ",\"installed\":{\"build\":" + String(g_updInstalled) + ",\"version\":\"" + escapeJsonString(g_updInstalledVer) + "\"}";
    else j += ",\"installed\":null";
    j += ",\"phase\":\"" + String(PH[g_upd.phase]) + "\"";
#if NOMAD_BENCH
    j += ",\"testMode\":true";
#endif
    j += "}";
    AsyncWebServerResponse *res = r->beginResponse(200, "application/json", j);
    res->addHeader("Cache-Control", "no-store");
    r->send(res);
  });

  // Which channel this Nomad follows (admin). Stored in NVS only when it changes.
  server.on("/api/update/channel", HTTP_POST, [](AsyncWebServerRequest *r) {
    if (!checkAdminAuth(r)) { r->send(401, "application/json", "{\"error\":\"admin\"}"); return; }
    const String name = r->hasParam("name") ? r->getParam("name")->value() : (r->hasParam("name", true) ? r->getParam("name", true)->value() : String());
    const uint8_t i = nomadChannelIndex(name);
    if (i == 0xFF) { r->send(400, "application/json", "{\"error\":\"The channel is stable or experimental\"}"); return; }
    if (i != g_updChan) {
      Preferences p;
      if (!p.begin("nomadfw", false)) { r->send(500, "application/json", "{\"error\":\"Couldn't save the channel\"}"); return; }
      p.putString("chan", NOMAD_CHANNELS[i]);
      p.end();
      g_updChan = i;
      webLogf("info", "Update channel: %s", NOMAD_CHANNELS[i]);
    }
    r->send(200, "application/json", String("{\"channel\":\"") + NOMAD_CHANNELS[i] + "\"}");
  });

  // the signed list, exactly as the phone fetched it
  server.on("/api/update/manifest", HTTP_POST,
    [](AsyncWebServerRequest *r) {
      UpdBody *b = (UpdBody *)r->_tempObject;
      r->_tempObject = nullptr;
      auto refuse = [&](int code, const char *json) { if (b) heap_caps_free(b); r->send(code, "application/json", json); };
      if (!checkAdminAuth(r)) { refuse(401, "{\"error\":\"admin\"}"); return; }
      nomadUpdTouch();
      const UpdPhase ph = g_upd.phase;
      if (ph == UPD_VERIFYING || ph == UPD_HASHING || ph == UPD_COMMITTING || g_upd.inFlight > 0) { refuse(409, "{\"error\":\"An update is already going\"}"); return; }
      if (!b || b->got != b->len || !b->len) { refuse(400, "{\"error\":\"The list didn't arrive whole\"}"); return; }
      if (!nomadUpdMemoryOk()) { refuse(503, "{\"error\":\"" NOMAD_APP_NAME " is short of memory right now; try again when fewer films are playing\"}"); return; }
      g_upd.incoming = b->data;
      g_upd.incomingLen = b->len;
      g_upd.incomingBlock = b;
      g_upd.older = r->hasParam("older") && r->getParam("older")->value() == "1";
      g_upd.result = "";
      nomadUpdSetPhase(UPD_VERIFYING);
      if (!nomadUpdStart(JOB_CHECK)) {
        heap_caps_free(g_upd.incomingBlock);
        g_upd.incoming = nullptr;
        g_upd.incomingBlock = nullptr;
        nomadUpdSetPhase(UPD_IDLE);
        r->send(503, "application/json", "{\"error\":\"" NOMAD_APP_NAME " couldn't start the check\"}");
        return;
      }
      r->send(202, "application/json", "{\"state\":\"verifying\"}");
    },
    nullptr,
    [](AsyncWebServerRequest *r, uint8_t *data, size_t len, size_t index, size_t total) {
      // before the guard's middleware, so the sign-in is checked here; never past total
      if (index == 0 && !r->_tempObject) {
        if (total == 0 || total > NOMAD_UI_MANIFEST_MAX || !checkAdminAuth(r)) return;
        UpdBody *b = (UpdBody *)heap_caps_malloc(sizeof(UpdBody) + total, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
        if (!b) return;
        b->len = total;
        b->got = 0;
        r->_tempObject = b;   // the server free()s it if the handler never runs
      }
      UpdBody *b = (UpdBody *)r->_tempObject;
      if (!b || index != b->got || index + len > b->len) return;
      memcpy(b->data + index, data, len);
      b->got += len;
    });

  server.on("/api/update/check", HTTP_GET, [](AsyncWebServerRequest *r) {
    if (!checkAdminAuth(r)) { r->send(401, "application/json", "{\"error\":\"admin\"}"); return; }
    nomadUpdTouch();
    String j;
    switch (g_upd.phase) {
      case UPD_VERIFYING: j = "{\"state\":\"verifying\"}"; break;
      case UPD_HASHING: j = "{\"state\":\"hashing\",\"done\":" + String(g_upd.done) + ",\"total\":" + String(g_upd.total) + "}"; break;
      case UPD_COMMITTING: j = "{\"state\":\"committing\",\"done\":" + String(g_upd.done) + ",\"total\":" + String(g_upd.total) + "}"; break;
      case UPD_IDLE: j = "{\"state\":\"idle\"}"; break;
      default: j = g_upd.result; break;
    }
    AsyncWebServerResponse *res = r->beginResponse(200, "application/json", j);
    res->addHeader("Cache-Control", "no-store");
    r->send(res);
  });

  server.on("/api/update/stage", HTTP_POST, nomadStageDone, nullptr, nomadStageBody);

  server.on("/api/update/commit", HTTP_POST, [](AsyncWebServerRequest *r) {
    if (!checkAdminAuth(r)) { r->send(401, "application/json", "{\"error\":\"admin\"}"); return; }
    if (!checkAdminConfirmed(r)) { nomadSendConfirm(r); return; }
    if (g_upd.phase != UPD_READY || g_upd.inFlight > 0) { r->send(409, "application/json", "{\"error\":\"Nothing checked and ready\"}"); return; }
    int missing = 0;
    for (uint16_t i = 0; i < g_upd.hdr.nFiles; i++) missing += g_upd.files[i].state == UI_F_NEED && g_upd.files[i].size > 0;
    if (missing) { r->send(409, "application/json", "{\"error\":\"not all staged\",\"missing\":" + String(missing) + "}"); return; }
    if (!nomadUpdMemoryOk()) { r->send(503, "application/json", "{\"error\":\"" NOMAD_APP_NAME " is short of memory right now; try again when fewer films are playing\"}"); return; }
    nomadUpdSetPhase(UPD_COMMITTING);
    g_upd.done = 0;
    if (!nomadUpdStart(JOB_COMMIT)) { nomadUpdSetPhase(UPD_READY); r->send(503, "application/json", "{\"error\":\"" NOMAD_APP_NAME " couldn't start the update\"}"); return; }
    r->send(202, "application/json", "{\"state\":\"committing\"}");
  });

  server.on("/api/update/abort", HTTP_POST, [](AsyncWebServerRequest *r) {
    if (!checkAdminAuth(r)) { r->send(401, "application/json", "{\"error\":\"admin\"}"); return; }
    const UpdPhase ph = g_upd.phase;
    if (ph == UPD_VERIFYING || ph == UPD_HASHING || ph == UPD_COMMITTING || g_upd.inFlight > 0) {
      r->send(409, "application/json", "{\"error\":\"Wait for the check or update to finish\"}");
      return;
    }
    if (ph == UPD_READY && nomadUpdCount(UI_F_STAGED) > 0) {
      nomadUpdSetPhase(UPD_COMMITTING);   // busy while the files go
      if (!nomadUpdStart(JOB_ABORT)) { nomadUpdSetPhase(UPD_READY); r->send(503, "application/json", "{\"error\":\"busy\"}"); return; }
    } else {
      nomadUpdFreeTables();
      g_upd.result = "{\"state\":\"idle\"}";
      nomadUpdSetPhase(UPD_IDLE);
    }
    r->send(200, "application/json", "{\"state\":\"idle\"}");
  });
}

#endif  // NOMAD_UPDATE_H
