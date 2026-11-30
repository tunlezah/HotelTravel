// The saved Usage counts across the 2.0.0 upgrade and a rollback to 1.0.x, run on the
// firmware's own lines (extract.py pulls them out of both NomadUsage.h files).
#include <ArduinoJson.h>
#include <cstdio>
#include <cstring>
#include <string>
static const char *const kMenuPages[] = { "movies", "shows", "music", "gallery" };   // .ino, 2.0.0
static const char *const kOldPages[] = { "movies", "shows", "music", "books", "gallery", "files", "games",
                                         "maps", "archive", "translate", "cookbook", "workshop", "chat" };  // 1.0.1
static const int USAGE_PAGES = 4, OLD_PAGES = 13;
struct UsageCounts { uint32_t pages[USAGE_PAGES]; };
struct OldCounts { uint32_t pages[OLD_PAGES]; };
static UsageCounts g_useBefore;
static OldCounts g_oldBefore;
#include "extracted.h"
static int g_pass = 0, g_fail = 0;
#define T(c) do { if (c) g_pass++; else { g_fail++; printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #c); } } while (0)
static std::string ser(JsonDocument &d) { std::string s; serializeJson(d, s); return s; }
static void loadNew(const std::string &js) { g_useBefore = {}; JsonDocument d; deserializeJson(d, js); newLoad(d); }
static void loadOld(const std::string &js) { g_oldBefore = {}; JsonDocument d; deserializeJson(d, js); oldLoad(d); }
static std::string saveNew() { JsonDocument d; UsageCounts z = {}; newSave(d, g_useBefore, z); return ser(d); }
static std::string saveOld() { JsonDocument d; OldCounts z = {}; oldSave(d, g_oldBefore, z); return ser(d); }
int main() {
  // a 1.0.1 unit: every page counted, Books 40 and Gallery 500 the ones a positional fix mixes up
  g_oldBefore = { { 100, 200, 300, 40, 500, 60, 70, 8, 9, 10, 11, 12, 13 } };
  const std::string v1 = saveOld();
  // 1. upgrade: each kept count lands on its own page, the removed ones are dropped
  loadNew(v1);
  T(g_useBefore.pages[0] == 100 && g_useBefore.pages[1] == 200 && g_useBefore.pages[2] == 300 && g_useBefore.pages[3] == 500);
  const std::string v2 = saveNew();
  T(v2.find("\"pages\":{\"movies\":100,\"shows\":200,\"music\":300,\"gallery\":500}") != std::string::npos);
  T(v2.find("books") == std::string::npos);
  // 2. the new file read by the new firmware again
  loadNew(v2);
  T(g_useBefore.pages[3] == 500);
  // 3. rollback: 1.0.x reads the v2 file. Every page count restarts at 0; none is misfiled
  loadOld(v2);
  bool allZero = true;
  for (int i = 0; i < OLD_PAGES; i++) allZero = allZero && g_oldBefore.pages[i] == 0;
  T(allZero);
  // 4. 1.0.x then saves a v1 file, and a re-upgrade reads it by name
  g_oldBefore.pages[4] = 7;   // seven Gallery visits on the old firmware
  g_oldBefore.pages[3] = 3;   // and three on Books
  loadNew(saveOld());
  T(g_useBefore.pages[3] == 7 && g_useBefore.pages[0] == 0);
  // 5. odd files: a short v1 array, junk, an object with unknown keys, a missing "pages"
  loadNew("{\"v\":1,\"pages\":[1,2]}");
  T(g_useBefore.pages[0] == 1 && g_useBefore.pages[1] == 2 && g_useBefore.pages[3] == 0);
  loadNew("{\"v\":2,\"pages\":{\"books\":9,\"Gallery\":4,\"gallery\":5}}");
  T(g_useBefore.pages[3] == 5);
  loadNew("{\"v\":2}");
  T(g_useBefore.pages[0] == 0);
  loadNew("{\"pages\":\"x\"}");
  T(g_useBefore.pages[0] == 0);
  printf("usagetest: %d passed, %d failed\n", g_pass, g_fail);
  printf("  1.0.1 file   %s\n  2.0.0 file   %s\n", v1.c_str(), v2.c_str());
  return g_fail ? 1 : 0;
}
