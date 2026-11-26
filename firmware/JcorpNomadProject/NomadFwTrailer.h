// NomadFwTrailer.h - the check of a .nomadfw file's 512-byte trailer, on its own.
//
// NomadFirmware.h calls this once per update, after the last byte has arrived, on the
// short-lived writer or pull task (never the async network task). It is kept apart, with no
// Arduino types, so tools/fwtest compiles this very file on a PC and runs it against the same
// files tools/nomadfw.py makes and checks: two independent implementations, one byte format.
//
// The trailer (written by tools/nomadfw.py pack, the same bytes as upstream's packer):
//   "NOMADFW1" | image size (u32 LE) | SHA-256 of the image | meta length (u16 LE) | meta JSON
//   | signature length (u16 LE) | ECDSA P-256 signature (DER) | zero padding
// The signature is over SHA-256 of everything before the signature length, so the image hash
// and the meta ({"board","version","channel"}) are both covered.
//
// The checks run in the order the firmware has always run them, and each failure has its own
// result so the caller can keep its plain-English message for it. Whether the board and
// version suit this unit is the caller's business; this only says what the file claims and
// whether a trusted key signed it.
#ifndef NOMAD_FW_TRAILER_H
#define NOMAD_FW_TRAILER_H

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <ArduinoJson.h>
#include <mbedtls/sha256.h>
#include <mbedtls/pk.h>

static const size_t NOMAD_FW_TRAILER_BYTES = 512;

enum FwTrailerResult : uint8_t {
  FWT_OK = 0,
  FWT_NOT_OURS,    // no "NOMADFW1": not a .nomadfw at all
  FWT_SIZE,        // the size in the trailer isn't the file's: cut short or padded
  FWT_IMAGE_SHA,   // the image doesn't hash to what the trailer says: damaged on the way
  FWT_META_LEN,    // no meta, or a meta that runs past the trailer
  FWT_SIG_LEN,     // no signature (a .nomadfw.unsigned), or one that runs past the trailer
  FWT_NO_KEY,      // this build trusts no key, so it can't take anything over the air
  FWT_BAD_SIG,     // no trusted key signed it
  FWT_META_JSON,   // signed, but the meta isn't JSON, or a field is 24 bytes or longer
};

// what the signed meta says. 24 bytes each: a longer value is FWT_META_JSON, and only a key
// holder could have made one
struct FwTrailerMeta { char board[24]; char version[24]; char channel[24]; };

// t: the last 512 bytes; total: the whole file's size; imageSha: SHA-256 of everything before t.
// keys: any struct with .der and .len (U's NomadPubKey, or a one-key stand-in); a key with no
// bytes is skipped. *signer: the index of the key that verified it, or -1. One
// mbedtls_pk_context at a time, freed before the next, so the stack cost is one key's worth.
template <typename K>
static FwTrailerResult fwParseTrailer(const uint8_t *t, uint32_t total, const uint8_t imageSha[32],
                                      const K *keys, size_t keyCount, int *signer, FwTrailerMeta *out) {
  if (signer) *signer = -1;
  if (out) memset(out, 0, sizeof(*out));
  if (memcmp(t, "NOMADFW1", 8) != 0) return FWT_NOT_OURS;
  const uint32_t size = t[8] | (t[9] << 8) | (t[10] << 16) | ((uint32_t)t[11] << 24);
  // total < 512 can't happen on the device (begin refuses small files) but must not wrap here
  if (total < NOMAD_FW_TRAILER_BYTES || size != total - NOMAD_FW_TRAILER_BYTES) return FWT_SIZE;
  if (memcmp(t + 12, imageSha, 32) != 0) return FWT_IMAGE_SHA;
  const size_t metaLen = t[44] | (t[45] << 8);
  if (metaLen == 0 || 46 + metaLen + 2 > NOMAD_FW_TRAILER_BYTES) return FWT_META_LEN;
  const size_t sigAt = 46 + metaLen;
  const size_t sigLen = t[sigAt] | (t[sigAt + 1] << 8);
  if (sigLen == 0 || sigAt + 2 + sigLen > NOMAD_FW_TRAILER_BYTES) return FWT_SIG_LEN;
  if (keyCount == 0) return FWT_NO_KEY;
  uint8_t signedSha[32];
  mbedtls_sha256(t, sigAt, signedSha, 0);
  int who = -1;
  for (size_t k = 0; k < keyCount && who < 0; k++) {
    if (!keys[k].der || keys[k].len == 0) continue;
    mbedtls_pk_context pk;
    mbedtls_pk_init(&pk);
    int rc = mbedtls_pk_parse_public_key(&pk, keys[k].der, keys[k].len);
    // mbedTLS refuses DER with bytes after the signature, so the length must be exact
    if (rc == 0) rc = mbedtls_pk_verify(&pk, MBEDTLS_MD_SHA256, signedSha, 32, t + sigAt + 2, sigLen);
    mbedtls_pk_free(&pk);
    if (rc == 0) who = (int)k;
  }
  if (who < 0) return FWT_BAD_SIG;
  if (signer) *signer = who;
  StaticJsonDocument<384> meta;
  if (deserializeJson(meta, (const char *)(t + 46), metaLen)) return FWT_META_JSON;
  const char *b = meta["board"] | "", *v = meta["version"] | "", *c = meta["channel"] | "";
  if (strlen(b) >= sizeof(FwTrailerMeta::board) || strlen(v) >= sizeof(FwTrailerMeta::version) ||
      strlen(c) >= sizeof(FwTrailerMeta::channel))
    return FWT_META_JSON;
  if (!out) return FWT_OK;
  snprintf(out->board, sizeof(out->board), "%s", b);
  snprintf(out->version, sizeof(out->version), "%s", v);
  snprintf(out->channel, sizeof(out->channel), "%s", c);
  return FWT_OK;
}

#endif  // NOMAD_FW_TRAILER_H
