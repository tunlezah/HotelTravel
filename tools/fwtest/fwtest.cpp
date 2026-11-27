// fwtest: run the firmware's own .nomadfw trailer check (firmware/JcorpNomadProject/
// NomadFwTrailer.h) on a PC, against vectors tools/fwtest/make_vectors.py writes with
// tools/nomadfw.py. Both implementations must give the same answer for every vector: the
// same result code, the same signing key, the same meta.
//
//   tools/fwtest/run.sh
//
// The header is compiled unchanged, with the real mbedTLS (the 3.6 line ESP-IDF 5.5 ships)
// and the real ArduinoJson 7.3.0, under AddressSanitizer, so an over-read shows up here too.

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "../../firmware/JcorpNomadProject/NomadFwTrailer.h"

static const char *const CODES[] = {"ok", "not_ours", "size", "image_sha", "meta_len",
                                    "sig_len", "no_key", "bad_sig", "meta_json", "padding"};

struct HostKey { const unsigned char *der; size_t len; };

static std::vector<unsigned char> slurp(const std::string &path) {
  std::ifstream f(path, std::ios::binary);
  if (!f) { fprintf(stderr, "fwtest: can't read %s\n", path.c_str()); exit(2); }
  return std::vector<unsigned char>((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
}

static bool unhex(const std::string &h, uint8_t out[32]) {
  if (h.size() != 64) return false;
  for (int i = 0; i < 32; i++) out[i] = (uint8_t)strtoul(h.substr(i * 2, 2).c_str(), nullptr, 16);
  return true;
}

static const char *orDash(const char *s) { return *s ? s : "-"; }

int main(int argc, char **argv) {
  if (argc != 2) { fprintf(stderr, "usage: fwtest VECTOR_DIR\n"); return 2; }
  const std::string dir = argv[1];
  std::ifstream list(dir + "/vectors.txt");
  if (!list) { fprintf(stderr, "fwtest: no %s/vectors.txt\n", dir.c_str()); return 2; }
  int pass = 0, fail = 0;
  std::string line;
  while (std::getline(list, line)) {
    if (line.empty()) continue;
    std::istringstream in(line);
    std::string name, sha, keyList, code, board, version, channel;
    unsigned long total = 0;
    int signer = -2;
    in >> name >> total >> sha >> keyList >> code >> signer >> board >> version >> channel;
    uint8_t imageSha[32];
    if (!in || !unhex(sha, imageSha)) { fprintf(stderr, "fwtest: bad line: %s\n", line.c_str()); return 2; }
    std::vector<unsigned char> t = slurp(dir + "/" + name + ".trailer");
    if (t.size() != NOMAD_FW_TRAILER_BYTES) { fprintf(stderr, "fwtest: %s is not 512 bytes\n", name.c_str()); return 2; }
    // the trailer in a buffer of exactly 512 bytes, so ASan sees any read past it
    unsigned char *exact = (unsigned char *)malloc(NOMAD_FW_TRAILER_BYTES);
    memcpy(exact, t.data(), NOMAD_FW_TRAILER_BYTES);
    std::vector<std::vector<unsigned char>> ders;
    std::vector<HostKey> keys;
    if (keyList != "-") {
      std::stringstream ks(keyList);
      std::string k;
      while (std::getline(ks, k, ',')) ders.push_back(slurp(dir + "/" + k));
      for (auto &d : ders) keys.push_back({d.data(), d.size()});
    }
    FwTrailerMeta meta;
    int who = -9;
    FwTrailerResult r = fwParseTrailer(exact, (uint32_t)total, imageSha, keys.data(), keys.size(), &who, &meta);
    // the same call without an out-pointer must give the same verdict
    FwTrailerResult r2 = fwParseTrailer(exact, (uint32_t)total, imageSha, keys.data(), keys.size(), nullptr, nullptr);
    free(exact);
    const bool metaWanted = r == FWT_OK;
    bool ok = r == r2 && code == CODES[r] && who == signer &&
              (!metaWanted || (board == orDash(meta.board) && version == orDash(meta.version) &&
                               channel == orDash(meta.channel)));
    if (ok) { pass++; continue; }
    fail++;
    printf("FAIL  %-24s C++: %s signer %d meta %s/%s/%s   nomadfw.py: %s signer %d meta %s/%s/%s\n",
           name.c_str(), CODES[r], who, orDash(meta.board), orDash(meta.version), orDash(meta.channel),
           code.c_str(), signer, board.c_str(), version.c_str(), channel.c_str());
  }
  printf("%d passed, %d failed\n", pass, fail);
  return fail ? 1 : 0;
}
