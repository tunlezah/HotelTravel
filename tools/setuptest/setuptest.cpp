// setuptest: the first-run and recovery rules (firmware/JcorpNomadProject/NomadSetup.h) on a PC.
//
//   tools/setuptest/run.sh
//
// The header is pure C++ with no Arduino, compiled unchanged. Cases follow plan 6.1 §7.

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <map>
#include <vector>

#include "../../firmware/JcorpNomadProject/NomadSetup.h"

static int g_pass = 0, g_fail = 0;
static void check(bool ok, const char *what, int line) {
  if (ok) { g_pass++; return; }
  g_fail++;
  printf("FAIL  line %d: %s\n", line, what);
}
#define T(expr) check((expr), #expr, __LINE__)

// a fixed sequence of "random" words, then a real generator
static std::vector<uint32_t> g_seq;
static size_t g_at = 0;
static uint64_t g_state = 88172645463325252ull;
static uint32_t seqRnd() {
  if (g_at < g_seq.size()) return g_seq[g_at++];
  g_state ^= g_state << 13; g_state ^= g_state >> 7; g_state ^= g_state << 17;
  return (uint32_t)(g_state >> 16);
}

// press: hold for holdMs in 10 ms steps, then release. Returns every event, in order
struct Run { std::vector<NomadBtnEvent> ev; std::vector<uint8_t> hints; };
static Run press(uint32_t holdMs, bool staMode, bool window) {
  Run r;
  NomadBtn b{};
  uint32_t t = 1000;
  for (uint32_t held = 0; held <= holdMs; held += 10, t += 10) {
    uint8_t left = 0xEE;
    NomadBtnEvent e = nomadBtnStep(b, true, t, staMode, window, &left);
    if (e != NB_NONE) { r.ev.push_back(e); if (e == NB_HINT) r.hints.push_back(left); }
  }
  NomadBtnEvent e = nomadBtnStep(b, false, t, staMode, window, nullptr);
  if (e != NB_NONE) r.ev.push_back(e);
  return r;
}
static bool only(const Run &r, NomadBtnEvent want) {
  for (auto e : r.ev) if (e != NB_HINT && e != want) return false;
  return !r.ev.empty() && r.ev.back() == want;
}
static int count(const Run &r, NomadBtnEvent e) { int n = 0; for (auto x : r.ev) n += x == e; return n; }

int main() {
  // --- the hotspot password: 14 characters, dashes at 4 and 9, only the 23 letters, even
  {
    std::map<char, long> seen;
    bool shapeOk = true;
    const int N = 200000;
    for (int i = 0; i < N; i++) {
      char pw[NOMAD_GEN_PW_LEN + 1];
      nomadMakeHotspotPassword(pw, seqRnd);
      if (strlen(pw) != 14 || pw[4] != '-' || pw[9] != '-') shapeOk = false;
      for (int k = 0; k < 14; k++) {
        if (k == 4 || k == 9) continue;
        if (!strchr(kNomadPwLetters, pw[k]) || pw[k] == 0) shapeOk = false;
        seen[pw[k]]++;
      }
    }
    T(shapeOk);
    T(seen.size() == 23);
    const double want = N * 12.0 / 23.0;
    bool even = true;
    for (auto &kv : seen) if (kv.second < want * 0.975 || kv.second > want * 1.025) even = false;
    T(even);
    T(!seen.count('i') && !seen.count('l') && !seen.count('o'));
    // bytes 253..255 are thrown away: they would make some letters likelier
    g_seq = {0xFDFEFF00u}; g_at = 0;                    // bytes 00, FF, FE, FD (low first)
    char pw[NOMAD_GEN_PW_LEN + 1];
    nomadMakeHotspotPassword(pw, seqRnd);
    T(pw[0] == 'a');                                    // the 00 byte; the next three are skipped
    T(g_at == 1);
  }
  // --- the setup code
  {
    g_seq = {4200000000u, 4294967295u, 7u}; g_at = 0;
    char c[9];
    nomadMakeSetupCode(c, seqRnd);
    T(!strcmp(c, "00000007") && g_at == 3);
    T(nomadCodeMatches("48291375", "4829 1375"));
    T(nomadCodeMatches("48291375", "4829-1375"));
    T(nomadCodeMatches("48291375", "48291375"));
    T(!nomadCodeMatches("48291375", "4829137"));
    T(!nomadCodeMatches("48291375", "482913755"));
    T(!nomadCodeMatches("48291375", "4829137a"));
    T(!nomadCodeMatches("48291375", "48291376"));
    T(!nomadCodeMatches("48291375", ""));
    T(!nomadCodeMatches("48291375", nullptr));
    T(!nomadCodeMatches("", "00000000"));
    T(!nomadCodeMatches(nullptr, "00000000"));
  }
  // --- published hotspot passwords
  T(nomadHotspotPasswordPublished("PassWord", "Nomad"));
  T(nomadHotspotPasswordPublished("12345678", nullptr));
  T(nomadHotspotPasswordPublished("Nomad-7A3F", "nomad-7a3f"));     // the SSID itself
  T(!nomadHotspotPasswordPublished("kmpx-rtqe-wnab", "Nomad"));
  T(!nomadHotspotPasswordPublished("password!", "Nomad"));
  T(!nomadHotspotPasswordPublished(nullptr, "Nomad"));
  // --- the BOOT button (plan 6.1 §7)
  T(press(30, false, false).ev.empty());                            // noise
  T(only(press(200, false, false), NB_USB));
  {
    Run r = press(5000, false, false);                              // hotspot, window closed
    T(only(r, NB_USB) && count(r, NB_HINT) == 0);
  }
  {
    Run r = press(3500, true, false);                               // WiFi Mode
    T(only(r, NB_HOTSPOT) && count(r, NB_HINT) == 1 && r.hints[0] == 0);
  }
  {
    Run r = press(5000, false, true);                               // hotspot, window open, let go
    T(only(r, NB_CANCEL) && !r.hints.empty() && r.hints[0] == 7);
  }
  {
    Run r = press(12000, false, true);                              // held for the reset
    T(count(r, NB_RESET) == 1 && count(r, NB_HINT) == 7 && r.ev.back() == NB_RESET);
  }
  T(only(press(6000, true, true), NB_HOTSPOT));                     // WiFi Mode, window open
  T(only(press(2000, false, true), NB_USB));
  // --- WiFi Mode at boot: how long the join waits (todo-plan.md, B6)
  T(nomadStaKeepWaiting(0, false, false) && nomadStaKeepWaiting(19999, false, false));
  T(!nomadStaKeepWaiting(20000, false, false));                     // a restart: 20 s, as before
  T(nomadStaKeepWaiting(19999, false, true));                       // refused: still the first 20 s
  T(nomadStaKeepWaiting(20000, true, false) && nomadStaKeepWaiting(89999, true, false));   // plugged in
  T(!nomadStaKeepWaiting(90000, true, false));                      // the router never came
  T(!nomadStaKeepWaiting(20000, true, true));                       // wrong password: no long wait
  T(!nomadStaKeepWaiting(0xFFFFFFFFu, true, false));
  printf("%d passed, %d failed\n", g_pass, g_fail);
  return g_fail ? 1 : 0;
}
