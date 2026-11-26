// uitest: the device's interface-manifest path (firmware/JcorpNomadProject/NomadUiManifest.h and
// NomadSign.h) on a PC, against manifests make_vectors.py signed at run time (plan 6.6 §7).
//
//   tools/uitest/run.sh
//
// For each case: split -> SHA-256 -> verify against the trusted key -> header -> body -> policy,
// exactly as NomadUpdate.h runs it, and the result must be the one expected. Built with the same
// mbedTLS version as the device (tools/fwtest/mbedtls.sh), under ASan and UBSan.

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "../guardtest/host_string.h"
#define NOMAD_GUARD_HOST_TEST 1
#include "../../firmware/JcorpNomadProject/NomadGuard.h"
#include "../../firmware/JcorpNomadProject/NomadSign.h"
#include "../../firmware/JcorpNomadProject/NomadUiManifest.h"

static int g_pass = 0, g_fail = 0;
static void check(bool ok, const std::string &what) {
  if (ok) { g_pass++; return; }
  g_fail++;
  printf("FAIL  %s\n", what.c_str());
}

static std::vector<uint8_t> readFile(const std::string &p) {
  std::ifstream f(p, std::ios::binary);
  return std::vector<uint8_t>((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
}

struct Key { const unsigned char *der; size_t len; };

// the device's order, and the name the result has in cases.txt
static std::string run(std::vector<uint8_t> &m, const Key &k, const char *chan, const char *fw, const char *board,
                       uint32_t installed, bool older, NomadUiHeader *hOut, std::vector<NomadUiFile> *fOut) {
  // in its own exact-size block, so ASan sees any read past the end
  uint8_t *b = (uint8_t *)malloc(m.size() ? m.size() : 1);
  memcpy(b, m.data(), m.size());
  size_t signedLen = 0, derLen = 0;
  uint8_t der[72];
  std::string res;
  NomadUiErr e = nomadUiSplit(b, m.size(), &signedLen, der, &derLen);
  if (e == UI_E_NOSIG || e == UI_E_SIZE) res = e == UI_E_NOSIG ? "nosig" : "size";
  if (res.empty()) {
    uint8_t h[32];
    nomadSha256(b, signedLen, h);
    if (nomadVerifyAnyKey(&k, 1, h, der, derLen) != 0) res = "sig";
  }
  NomadUiHeader hdr;
  std::vector<NomadUiFile> f;
  std::vector<NomadUiDel> d;
  if (res.empty() && (e = nomadUiParseHeader(b, signedLen, &hdr)) != UI_OK) res = "format";
  if (res.empty()) {
    f.resize(hdr.nFiles);
    d.resize(hdr.nRemoves);
    e = nomadUiParseBody(b, signedLen, &hdr, f.data(), d.empty() ? nullptr : d.data());
    if (e != UI_OK) res = e == UI_E_PATH ? "path" : e == UI_E_ORDER ? "order" : "format";
  }
  if (res.empty()) {
    e = nomadUiPolicy(&hdr, chan, fw, board, installed, older);
    res = e == UI_OK ? "ok" : nomadUiErrCode(e);
  }
  if (res == "ok" && hOut) *hOut = hdr;
  if (res == "ok" && fOut) { *fOut = f; m.assign(b, b + m.size()); }   // the paths, NUL-ended in place
  free(b);
  return res;
}

// fwCompare from NomadFirmware.h, as written there, on std::string (toInt reads leading digits)
static int fwCompare(const std::string &a, const std::string &b) {
  size_t ia = 0, ib = 0;
  for (int k = 0; k < 4; k++) {
    const int va = ia < a.size() ? atoi(a.c_str() + ia) : 0;
    const int vb = ib < b.size() ? atoi(b.c_str() + ib) : 0;
    if (va != vb) return va > vb ? 1 : -1;
    size_t na = a.find('.', ia), nb = b.find('.', ib);
    ia = na == std::string::npos ? a.size() : na + 1;
    ib = nb == std::string::npos ? b.size() : nb + 1;
  }
  return 0;
}

int main(int argc, char **argv) {
  if (argc < 2) { fprintf(stderr, "usage: uitest VECTOR_DIR [golden.txt key.der count]\n"); return 2; }
  const std::string dir = argv[1];
  std::vector<uint8_t> keyDer = readFile(dir + "/key.der");
  const Key k = { keyDer.data(), keyDer.size() };
  std::ifstream cases(dir + "/cases.txt");
  std::string line;
  while (std::getline(cases, line)) {
    if (line.empty()) continue;
    std::istringstream in(line);
    std::string file, expect, chan, fw, board, name;
    uint32_t installed;
    int older;
    in >> file >> expect >> chan >> fw >> board >> installed >> older;
    std::getline(in, name);
    std::vector<uint8_t> m = readFile(dir + "/" + file);
    const std::string got = run(m, k, chan.c_str(), fw.c_str(), board.c_str(), installed, older != 0, nullptr, nullptr);
    check(got == expect, name + ": expected " + expect + ", got " + got);
  }

  // the parsed fields of the good one
  {
    std::vector<uint8_t> m = readFile(dir + "/000.txt");
    NomadUiHeader h;
    std::vector<NomadUiFile> f;
    check(run(m, k, "stable", "5.1", "s3-usba", 0, false, &h, &f) == "ok", "good parses");
    check(h.build == 2026112601u && !strcmp(h.version, "5.1") && !strcmp(h.date, "2026-11-26") && h.allBoards &&
          h.nChannels == 2 && !strcmp(h.base, "../ui/5.1/") && h.nFiles == 4, "the header's fields");
    check(f.size() == 4 && !strcmp((const char *)m.data() + f[1].path, "/assets/maps/fonts/Noto Sans Medium/0-255.pbf") &&
          f[1].size == 0 && f[0].size == 5, "paths with spaces, NUL-ended in place");
  }

  // H4: nomadUiVerCmp agrees with fwCompare
  const char *vers[] = { "5", "5.0", "5.0.0", "5.0.1", "5.1", "5.1.0", "5.10", "5.9", "6", "10.0", "4.99.99", "5.0.1.1",
                         "5.0.1.2", "", "0", "1.2.3.4.5", "05.1", "5.01" };
  int agree = 0, n = 0;
  for (const char *a : vers)
    for (const char *b : vers) {
      n++;
      const int x = nomadUiVerCmp(a, b), y = fwCompare(a, b);
      if ((x > 0) == (y > 0) && (x < 0) == (y < 0)) agree++;
      else printf("      nomadUiVerCmp(%s, %s) = %d, fwCompare = %d\n", a, b, x, y);
    }
  check(agree == n, "nomadUiVerCmp agrees with fwCompare on every pair");

  // H1 golden (run.sh passes the generator's output on the real template)
  if (argc >= 5) {
    std::vector<uint8_t> m = readFile(argv[2]);
    std::vector<uint8_t> gk = readFile(argv[3]);
    const Key g = { gk.data(), gk.size() };
    NomadUiHeader h;
    std::vector<NomadUiFile> f;
    const std::string got = run(m, g, "stable", "5.1", "s3-usba", 0, false, &h, &f);
    check(got == "ok", "golden: the template's manifest from tools/ui-manifest.py, got " + got);
    const int want = atoi(argv[4]);
    check((int)h.nFiles == want, "golden: " + std::to_string(h.nFiles) + " files, the tree has " + std::to_string(want));
    static const uint8_t EMPTY[32] = { 0xe3, 0xb0, 0xc4, 0x42, 0x98, 0xfc, 0x1c, 0x14, 0x9a, 0xfb, 0xf4, 0xc8, 0x99, 0x6f, 0xb9, 0x24,
                                       0x27, 0xae, 0x41, 0xe4, 0x64, 0x9b, 0x93, 0x4c, 0xa4, 0x95, 0x99, 0x1b, 0x78, 0x52, 0xb8, 0x55 };
    bool emptyOk = true;
    for (auto &e : f) if (e.size == 0 && memcmp(e.sha, EMPTY, 32)) emptyOk = false;
    check(emptyOk, "golden: every empty file carries the empty sha");
  }

  printf("%d passed, %d failed\n", g_pass, g_fail);
  return g_fail ? 1 : 0;
}
