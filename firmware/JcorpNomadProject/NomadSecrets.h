// NomadSecrets.h - what must not travel with the card (plan 6.5 §4.4).
//
// The home network Nomad joins in WiFi Mode lives in the chip's own NVS (namespace "nomadsec"),
// never on the card: a card is lent, cloned, read by the PC tools, and a BOOT tap shows all of
// it to any computer. Written only when the admin changes WiFi Mode.
//
//   v         u8      1 = this chip has done the one-time card -> chip move
//   sta_ssid  string  the home network's name (absent: none)
//   sta_pass  string  its password (absent: an open network)
//   sta_auto  u8      join on every start (settings.staPersist)
//
// This keeps the secret off the card. It does not resist someone holding the device with a
// computer: the S3's USB port reads the flash without a button. Flash encryption would need
// Secure Boot to mean anything, and that is what this project's licence asks not to do.
#pragma once
#include <Preferences.h>

static const char *const NOMAD_SEC_NS = "nomadsec";

// What the card's settings.json held for WiFi Mode at start-up (loadSettings), handed to
// nomadStaBoot once. g_staScrubCard: the file still holds them, rewrite it without.
static String g_cardStaSsid, g_cardStaPass;
static bool g_cardStaAuto = false, g_cardHadSta = false, g_staScrubCard = false;

// NVS -> settings. False when nothing could be read (no network stored is still true).
bool nomadStaLoad() {
  Preferences p;
  settings.staSSID = "";
  settings.staPassword = "";
  settings.staPersist = false;
  if (!p.begin(NOMAD_SEC_NS, true)) return true;   // never written: nothing stored
  settings.staSSID = p.getString("sta_ssid", "");
  settings.staPassword = p.getString("sta_pass", "");
  settings.staPersist = p.getUChar("sta_auto", 0) != 0;
  p.end();
  return true;
}

// settings -> NVS. The password first, then auto, then the name: a cut part way leaves a set
// that fails to join, and Nomad falls back to its hotspot. Each is read back and compared.
bool nomadStaSave() {
  Preferences p;
  if (!p.begin(NOMAD_SEC_NS, false)) return false;
  bool ok = true;
  auto putStr = [&](const char *key, const String &v) {
    if (v.length()) { p.putString(key, v); ok = ok && p.getString(key, "") == v; }
    else { if (p.isKey(key)) p.remove(key); ok = ok && !p.isKey(key); }
  };
  putStr("sta_pass", settings.staPassword);
  p.putUChar("sta_auto", settings.staPersist ? 1 : 0);
  ok = ok && p.getUChar("sta_auto", 2) == (settings.staPersist ? 1 : 0);
  putStr("sta_ssid", settings.staSSID);
  p.end();
  return ok;
}

// "Forget this network": the three keys go.
bool nomadStaForget() {
  settings.staSSID = "";
  settings.staPassword = "";
  settings.staPersist = false;
  Preferences p;
  if (!p.begin(NOMAD_SEC_NS, false)) return false;
  for (const char *k : { "sta_ssid", "sta_pass", "sta_auto" }) if (p.isKey(k)) p.remove(k);
  const bool ok = !p.isKey("sta_ssid") && !p.isKey("sta_pass");
  p.end();
  return ok;
}

// At start-up, right after loadSettings() (and also when the card has no settings file, so a
// fresh card in a configured Nomad still joins). Once per chip, a network an older version
// kept on the card moves into NVS; after that the card's copy is ignored, which also closes
// "edit the card to make Nomad join my network". Either way the card is scrubbed of it.
void nomadStaBoot() {
  Preferences p;
  uint8_t v = 0;
  if (p.begin(NOMAD_SEC_NS, true)) { v = p.getUChar("v", 0); p.end(); }
  bool moved = true;
  if (v == 0 && g_cardStaSsid.length()) {
    settings.staSSID = g_cardStaSsid;
    settings.staPassword = g_cardStaPass;
    settings.staPersist = g_cardStaAuto;
    moved = nomadStaSave();
    if (moved) webLogf("info", "WiFi Mode network moved from the card to Nomad");
    else webLogf("error", "Couldn't save the WiFi Mode network on Nomad: kept on the card for now");
  }
  if (v == 0 && moved && p.begin(NOMAD_SEC_NS, false)) { p.putUChar("v", 1); p.end(); }
  if (moved) nomadStaLoad();                         // what NVS holds is what runs
  g_staScrubCard = moved && g_cardHadSta;
  g_cardStaPass = "";                                // not kept in RAM longer than needed
  // a settings file that couldn't be read is kept beside it as .bad: it may hold the password
  if (sdMutex && xSemaphoreTake(sdMutex, pdMS_TO_TICKS(2000)) == pdTRUE) {
    if (SD_MMC.exists("/config/settings.json.bad")) SD_MMC.remove("/config/settings.json.bad");
    xSemaphoreGive(sdMutex);
  }
}
