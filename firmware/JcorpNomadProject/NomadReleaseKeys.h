// NomadReleaseKeys.h - the public keys this build takes updates from: firmware over the air
// and (once 6.6 lands) the interface manifest. The private halves are kept offline by the
// owner and never touch this repository or CI. Written by tools/nomadfw.py header
// --format fw-release; regenerate it rather than editing it. NomadPubKey comes from
// NomadUpdateConfig.h, which includes this file.
#ifndef NOMAD_RELEASE_KEYS_H
#define NOMAD_RELEASE_KEYS_H
// PLACEHOLDER: no keys yet. With a count of 0 the firmware refuses every over-the-air
// file before it writes a byte, which is safe; USB flashing still works. Make keys with
// tools/nomadfw.py keygen (a primary and an offline backup), then
// tools/nomadfw.py header --format fw-release --pub NAME=FILE --pub NAME=FILE --out <this file>
#warning "NomadReleaseKeys.h is the placeholder: this build refuses over-the-air updates"
// a zero-length array is ill-formed C++, so one dummy entry stands in, never used
static const unsigned char NOMAD_FW_KEY0[1] = { 0 };
static const NomadPubKey NOMAD_FW_KEYS[1] = { { "none", NOMAD_FW_KEY0, 0 } };
#define NOMAD_FW_KEY_COUNT 0
#endif
