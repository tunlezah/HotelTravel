// NomadSign.h - the one signature check, for firmware (NomadFwTrailer.h) and interface updates
// (NomadUiManifest.h): SHA-256, and ECDSA P-256 over it against the keys this build trusts
// (NomadReleaseKeys.h, one key set for both, decision D1). Plan 6.6 §4.4, decision D5.
//
// mbedTLS on the device (the S3's SHA hardware does the hashing) and on a PC (tools/fwtest and
// tools/uitest build the same mbedTLS version and run this file unchanged).
#ifndef NOMAD_SIGN_H
#define NOMAD_SIGN_H
#include <stddef.h>
#include <stdint.h>
#include <mbedtls/sha256.h>
#include <mbedtls/pk.h>

static inline void nomadSha256(const uint8_t *p, size_t n, uint8_t out[32]) { mbedtls_sha256(p, n, out, 0); }

// 0: the DER signature over hash is good for this key. Only an EC P-256 key is accepted (belt
// and braces: the keys are compiled in). One mbedtls_pk_context, freed before returning, so
// the stack cost is one key's worth. mbedTLS refuses DER with bytes after the signature, so
// derLen must be exact.
static inline int nomadP256Verify(const unsigned char *key, size_t keyLen, const uint8_t hash[32],
                                  const uint8_t *der, size_t derLen) {
  mbedtls_pk_context pk;
  mbedtls_pk_init(&pk);
  int rc = mbedtls_pk_parse_public_key(&pk, key, keyLen);
  if (rc == 0 && (mbedtls_pk_get_type(&pk) != MBEDTLS_PK_ECKEY || mbedtls_pk_get_bitlen(&pk) != 256)) rc = -1;
  if (rc == 0) rc = mbedtls_pk_verify(&pk, MBEDTLS_MD_SHA256, hash, 32, der, derLen);
  mbedtls_pk_free(&pk);
  return rc;
}

// The index of the first key the signature is good for, or -1, so a page can say which key
// signed (the primary or the offline backup). keys: anything with .der and .len (NomadPubKey,
// or a one-key stand-in in a test); a key with no bytes is skipped (the placeholder's dummy).
template <typename K>
static inline int nomadVerifyAnyKey(const K *keys, size_t n, const uint8_t hash[32], const uint8_t *der, size_t derLen) {
  for (size_t i = 0; i < n; i++) {
    if (!keys[i].der || keys[i].len == 0) continue;
    if (nomadP256Verify(keys[i].der, keys[i].len, hash, der, derLen) == 0) return (int)i;
  }
  return -1;
}

#endif  // NOMAD_SIGN_H
