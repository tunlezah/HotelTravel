// guardtest: run the firmware's path rules (firmware/JcorpNomadProject/NomadGuard.h)
// on a PC. The header is compiled unchanged against the small String in host_string.h, which
// implements only the Arduino String calls the header makes.
//
//   tools/guardtest/run.sh
//
// Every case here is a request someone could send, the comment says why it matters.

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include <string>

#include "host_string.h"

#define NOMAD_GUARD_HOST_TEST 1
#include "../../firmware/JcorpNomadProject/NomadGuard.h"
#include "../../firmware/JcorpNomadProject/NomadNetGuard.h"

static int g_fail = 0, g_pass = 0;
static void check(bool ok, const char *what) {
  if (ok) { g_pass++; return; }
  g_fail++;
  printf("FAIL  %s\n", what);
}
#define T(expr) check((expr), #expr)

// Who is asking (plan 6.2 §7): a visitor with the page's switch on or off, a signed-in admin,
// and open_: an owner whose Nomad has no password (admin but not signed in), kept for the
// rule's own sake now that 6.1 makes nobody admin without one.
static NomadWriteVerdict guest(const char *p, NomadWriteVerb v = NV_CREATE) { return nomadWriteVerdict(p, v, false, false, true); }
static NomadWriteVerdict guestOff(const char *p, NomadWriteVerb v = NV_CREATE) { return nomadWriteVerdict(p, v, false, false, false); }
static NomadWriteVerdict admin(const char *p, NomadWriteVerb v = NV_SAVE) { return nomadWriteVerdict(p, v, true, true, false); }
static NomadWriteVerdict open_(const char *p, NomadWriteVerb v, bool on = true) { return nomadWriteVerdict(p, v, true, false, on); }
static bool pageIs(const char *raw, const char *want) {
  const char *got = nomadVisitorPage(canonicalPath(raw));
  return want ? (got && !strcmp(got, want)) : got == nullptr;
}

// the whole manifest list for one archive, as getArc() checks it
static bool zimParts(std::initializer_list<String> paths) {
  NomadZimPartCheck k;
  for (const String &p : paths) nomadZimPartAdd(k, p);
  return nomadZimPartsOk(k);
}
static bool zimPart(const String &p) { return zimParts({p}); }


int main() {
  // --- folding matches what SdFat opens
  T(canonicalPath("/CONFIG/settings.json") == "/config/settings.json");
  T(canonicalPath("//config//settings.json") == "/config/settings.json");
  T(canonicalPath("/config./settings.json") == "/config/settings.json");
  T(canonicalPath("/config /settings.json") == "/config/settings.json");
  T(canonicalPath("/ config/settings.json") == "/config/settings.json");
  T(canonicalPath("config/settings.json") == "/config/settings.json");
  T(canonicalPath("") == "/");
  T(canonicalPath("///") == "/");

  // --- /config is never readable, in any spelling a handler might open
  T(nomadReadBlocked("/config/settings.json"));
  T(nomadReadBlocked("/Config/Settings.json"));
  T(nomadReadBlocked("//config/settings.json"));
  T(nomadReadBlocked("/config./settings.json"));
  T(nomadReadBlocked("/config"));
  T(nomadReadBlocked("/config/"));
  T(nomadReadBlocked("config/settings.json"));             // handlers prepend the '/'
  T(nomadReadBlocked("/%63onfig/settings.json"));          // decoded again by urlDecode()
  T(nomadReadBlocked("/%2563onfig/settings.json"));        // and again
  T(nomadReadBlocked("/config+/settings.json"));           // '+' becomes a trailing space
  T(nomadReadBlocked("/config%20/settings.json"));
  T(nomadReadBlocked("/CONFIG/SETTIN~1.JSO"));             // FAT32 alias, still under /config
  T(!nomadReadBlocked("/Movies/Config Wars.mkv"));
  T(!nomadReadBlocked("/configs/readme.txt"));
  T(!nomadReadBlocked("/Files/config"));
  T(!nomadReadBlocked("/.system-theme.json"));             // pages read these
  T(!nomadReadBlocked("/index.html"));
  T(!nomadReadBlocked("/"));
  T(nomadReadBlocked("/config%"));                         // urlDecode() drops a trailing '%'
  T(nomadReadBlocked("/config%/settings.json"));           // urlDecode() reads "%/s" as a NUL
  T(nomadReadBlocked("/c%6Fnfig/settings.json"));
  T(nomadReadBlocked("/config.%00x"));                     // NUL ends the name open() sees
  T(nomadReadBlocked("/config.%zzx"));                     // strtol turns %zz into NUL
  T(nomadReadBlocked(String("/config.\0/settings.json", 24)));  // a NUL already in the value
  T(nomadReadBlocked("/Files/a\tb"));                      // control characters, any
  T(!nomadReadBlocked("/Music/50%off.mp3"));               // a real name with a '%' in it
  T(!nomadReadBlocked("/Files/100%25 sure.txt"));
  // --- a dots-only component: canonicalPath() drops it, so "/Files/../config" would be judged
  //     as /files/config. Only SdFat refusing empty names stood between these and settings.json.
  T(canonicalPath("/Files/../config/settings.json") == "/files/config/settings.json");   // why
  T(nomadReadBlocked("/Files/../config/settings.json"));
  T(nomadReadBlocked("/Movies/x/../../config"));
  T(nomadReadBlocked("/Movies/x/../../config/settings.json"));
  T(nomadReadBlocked("/Files/.."));
  T(nomadReadBlocked("/Files/../"));
  T(nomadReadBlocked("/../config/settings.json"));
  T(nomadReadBlocked("../config/settings.json"));            // handlers prepend the '/'
  T(nomadReadBlocked("/Files/./x.txt"));                     // "." too, as writes refuse it
  T(nomadReadBlocked("/Files/.../config"));
  T(nomadReadBlocked("/Files/. ./config"));                  // dots and spaces only
  T(nomadReadBlocked("/Files/ ../config"));                  // SdFat skips the leading space
  T(nomadReadBlocked("/Files/.. /config"));                  // and trims the trailing one
  // the server decodes the URL and parameters once; a handler may decode again, so every
  // decoded form is checked too
  T(nomadReadBlocked("/Files/%2e%2e/config/settings.json"));
  T(nomadReadBlocked("/Files/%2E%2E/config/settings.json"));
  T(nomadReadBlocked("/Files/.%2e/config/settings.json"));
  T(nomadReadBlocked("/Files/%252e%252e/config/settings.json"));   // and again
  T(nomadReadBlocked("/Movies/x/%2e%2e/%2e%2e/config"));
  T(nomadReadBlocked("/Files/..%00/x"));                     // NUL ends the name: "/Files/.."
  T(nomadReadBlocked("/Files/%2e%2e%2fconfig/settings.json"));   // "/" decoded into place
  // dots inside or around a real name are fine
  T(!nomadReadBlocked("/Files/notes..txt"));
  T(!nomadReadBlocked("/Files/.hidden"));
  T(!nomadReadBlocked("/Files/..hidden"));
  T(!nomadReadBlocked("/Movies/Up.2009/film.mp4"));
  T(!nomadReadBlocked("/Files/a.b/c"));
  T(!nomadReadBlocked("/Files/x/"));                         // a trailing '/' is no component
  T(!nomadReadBlocked("//Files//x.txt"));
  T(!nomadReadBlocked("/Movies/My+Film.mp4"));
  T(nomadReadBlocked("/Movies/+/film.mp4"));                 // the price: '+' decodes to a space, so a
                                                             // folder named only "+" can't be read
  T(guest("/Files/%2e%2e/x.txt") == NW_NEVER);               // writes are asked the read rule too
  T(!nomadDotsOnlyComponent("/"));
  T(!nomadDotsOnlyComponent(""));
  T(nomadDotsOnlyComponent("."));
  T(nomadDotsOnlyComponent("a/ /b"));

  // --- the card root and /config are never changed through a file route
  T(guest("/") == NW_NEVER);
  T(admin("/") == NW_NEVER);                               // POST /delete filename=/
  T(admin("//") == NW_NEVER);
  T(admin("/.") == NW_BAD_PATH);
  T(admin("/config/settings.json") == NW_NEVER);
  T(admin("/CONFIG") == NW_NEVER);
  T(admin("/%63onfig/settings.json") == NW_NEVER);

  // --- malformed paths
  T(guest("") == NW_BAD_PATH);
  T(guest("/Files/../config/settings.json") == NW_BAD_PATH);
  T(guest("/Files/..") == NW_BAD_PATH);
  T(guest("/Files/. . /x") == NW_BAD_PATH);
  T(guest("/Files\\x.txt") == NW_BAD_PATH);
  T(guest("/Files/a\nb.txt") == NW_BAD_PATH);
  T(guest("/Files/notes..txt") == NW_OK);                  // dots inside a name are fine
  T(guest("/Files/.hidden") == NW_TYPE);                   // dotfiles are where pages keep their own data

  // --- what only an admin may change
  T(guest("/.system-theme.json") == NW_ADMIN);
  T(guest("/.SYSTEM-ui.json") == NW_ADMIN);
  T(guest("//.system-ui.json") == NW_ADMIN);
  T(guest("/.system-index/Movies.json") == NW_ADMIN);
  T(guest("/SYSTEM~1.JSO") == NW_ADMIN);                   // alias of a system dotfile
  T(guest("/EMULAT~1/data/loader.js") == NW_ADMIN);        // alias of /EmulatorJS
  T(guest("/Files/REPORT~1.PDF") == NW_ADMIN);             // looks like an alias, admin only
  T(guest("/index.html") == NW_ADMIN);
  T(guest("/admin.js") == NW_ADMIN);
  T(guest("/master.css") == NW_ADMIN);
  T(guest("/Logo.png") == NW_ADMIN);                       // root files are the interface
  T(guest("/assets/epub.min.js") == NW_ADMIN);
  T(guest("/assets") == NW_ADMIN);
  T(guest("/EmulatorJS/data/loader.js") == NW_ADMIN);
  T(guest("/Files/page.html") == NW_ADMIN);                // stored script, any folder
  T(guest("/Files/page.HTM") == NW_ADMIN);
  T(guest("/Gallery/pic.svg") == NW_ADMIN);
  T(guest("/Games/evil.js") == NW_ADMIN);
  T(guest("/Games/Whiteboard.html") == NW_ADMIN);          // deleting a shipped game too
  T(guest("/Files/x.xhtml") == NW_ADMIN);
  T(guest("/Gallery/x.html.gz") == NW_ADMIN);              // served as text/html, gzip-encoded
  T(guest("/Files/x.svg.br") == NW_ADMIN);
  T(guest("/Files/x.js.gz.gz") == NW_ADMIN);
  T(guest("/Files/backup.tar.gz") == NW_OK);
  T(guest("/Files/notes.txt.gz") == NW_OK);
  T(admin("/index.html") == NW_OK);
  T(admin("/.system-theme.json") == NW_OK);
  T(admin("/Files/page.html") == NW_OK);

  // --- what a visitor may add while the page's switch is on (plan 6.2 §4.1)
  T(guest("/Files/notes.txt") == NW_OK);
  T(guest("/Gallery/IMG_0001.jpg") == NW_OK);
  T(guest("/Gallery/Some Album/x.jpg") == NW_OK);          // inside a visitor page is fine
  T(guest("/Movies/Film (2001).mp4") == NW_ADMIN);         // media folders are the admin's
  T(guest("/Movies") == NW_ADMIN);                         // the root's layout is the admin's
  T(guest("/Games") == NW_ADMIN);                          // recursive delete of shipped games
  T(guest("/Workshop") == NW_ADMIN);
  T(guest("/New Folder") == NW_ADMIN);
  T(guest("/notes.txt") == NW_ADMIN);
  T(guest("/Files/My~Notes.txt") == NW_OK);                // '~' alone is not an alias
  T(guest("/Files/~1.txt") == NW_OK);                      // nothing before the '~'
  T(guest("/Files/LONGNAME~1.TXT") == NW_OK);              // nine characters: not 8.3
  T(guest("/Cookbook/Soup.md") == NW_OK);
  T(guest("/.search-index.json", NV_SAVE) == NW_ADMIN);    // the interface's, not a visitor's
  T(guest("/.chat/room.json", NV_SAVE) == NW_ADMIN);       // chat goes through /api/chat
  T(guest("/.whiteboard/layer-1.json", NV_SAVE) == NW_TYPE);   // not a layer name the board uses

  // --- and with the admin's switch for that page off
  T(guestOff("/Files/notes.txt") == NW_GUESTS_OFF);
  T(guestOff("/Movies/Some Show") == NW_ADMIN);
  T(guestOff("/Cookbook/Soup.md") == NW_GUESTS_OFF);
  T(guestOff("/.chat/room.json", NV_SAVE) == NW_ADMIN);
  T(guestOff("/.whiteboard/layer-1.json", NV_SAVE) == NW_GUESTS_OFF);
  T(guestOff("/.whiteboard/wb_ab12.json", NV_SAVE) == NW_GUESTS_OFF);   // Games hidden
  T(guestOff("/.search-index.json", NV_SAVE) == NW_ADMIN);

  // --- trusted metadata: files the firmware, pages or card tools act on are never a visitor's
  T(guest("/Archive/.nomad-zim/manifest.json", NV_SAVE) == NW_ADMIN);
  T(guest("/ARCHIVE/.NOMAD-ZIM/MANIFEST.JSON", NV_SAVE) == NW_ADMIN);
  T(guest("/Archive/ .nomad-zim/manifest.json", NV_SAVE) == NW_ADMIN);
  T(guest("/Archive/NOMAD-~1/manifest.json", NV_SAVE) == NW_ADMIN);
  T(guest("/Archive/.nomad-zim/manifest.json", NV_RENAME) == NW_ADMIN);
  T(guest("/Archive/wikipedia.zim") == NW_ADMIN);
  T(guest("/Archive/wikipedia.zim", NV_DELETE) == NW_ADMIN);
  T(guest("/Gallery/.previews/IMG.jpg.jpg") == NW_TYPE);   // a dot folder, even in a visitor page
  T(guest("/Translate/runtime/ort-wasm-simd.wasm") == NW_ADMIN);
  T(guest("/Translate/manifest.json", NV_SAVE) == NW_ADMIN);
  T(guest("/Maps/x/manifest.json", NV_SAVE) == NW_ADMIN);
  T(guest("/Workshop/x.md", NV_SAVE) == NW_ADMIN);
  T(guest("/Movies/x.vtt") == NW_ADMIN);
  T(guest("/Books/x.epub") == NW_ADMIN);
  T(guest("/Games/rom.nes") == NW_ADMIN);
  T(guest("/.chat/log.jsonl", NV_SAVE) == NW_ADMIN);
  T(guest("/generate_once.flag", NV_SAVE) == NW_ADMIN);

  // --- Gallery and Files: add only
  for (NomadWriteVerb v : { NV_SAVE, NV_DELETE, NV_RENAME, NV_MKDIR }) {
    T(guest("/Gallery/IMG_0001.jpg", v) == NW_ADMIN);
    T(guest("/Files/notes.txt", v) == NW_ADMIN);
  }
  T(guest("/Files/a<b>.txt") == NW_TYPE);
  T(guest("/Files/what?.txt") == NW_TYPE);
  T(guest("/Files/a:b.txt") == NW_TYPE);
  T(guest("/Files/50% off.pdf") == NW_OK);
  T(guest("/Files/Bob's notes.txt") == NW_OK);

  // --- every spelling SdFat opens is one page and one switch
  T(pageIs("//Files/x", "files"));
  T(pageIs("/FILES/x", "files"));
  T(pageIs("/Files./x", "files"));
  T(pageIs("/ Gallery/x", "gallery"));
  T(pageIs("/Cookbook/Soups/x.md", "cookbook"));
  T(pageIs("/.WhiteBoard/wb_a.json", "games"));
  T(pageIs("/Filesx/y", nullptr));
  T(pageIs("/Files", nullptr));                            // the folder itself is the root's layout
  T(pageIs("/Movies/x", nullptr));

  // --- Cookbook: recipes may be written, edited and removed
  T(guest("/Cookbook/Soup.md", NV_DELETE) == NW_OK);
  T(guest("/Cookbook/Soups/Leek.cook", NV_SAVE) == NW_OK);
  T(guest("/Cookbook/Pie.json", NV_SAVE) == NW_OK);
  T(guest("/Cookbook/Pie.MARKDOWN", NV_SAVE) == NW_OK);
  T(guest("/Cookbook/Pie.txt") == NW_OK);
  T(guest("/Cookbook/pie.jpg") == NW_TYPE);
  T(guest("/Cookbook/pie", NV_SAVE) == NW_TYPE);          // no extension
  T(guest("/Cookbook/pie.html", NV_SAVE) == NW_ADMIN);    // active content, anywhere
  T(guest("/Cookbook/Soup.md", NV_RENAME) == NW_ADMIN);
  T(guest("/Cookbook/Soups", NV_MKDIR) == NW_ADMIN);
  T(guestOff("/Cookbook/Soup.md", NV_SAVE) == NW_GUESTS_OFF);

  // --- the live whiteboard: its folder once, then layers saved and cleared
  T(guest("/.whiteboard", NV_MKDIR) == NW_OK);
  T(guest("/.whiteboard/wb_ab12cd.json", NV_SAVE) == NW_OK);
  T(guest("/.whiteboard/WB_AB12CD.JSON", NV_DELETE) == NW_OK);   // any case
  T(guest("/.whiteboard/wb_a-b_c.json", NV_SAVE) == NW_OK);
  T(guest("/.whiteboard/wb_ab12cd.json") == NW_ADMIN);            // CREATE: not an upload target
  T(guest("/.whiteboard/wb_ab12cd.json", NV_RENAME) == NW_ADMIN);
  T(guest("/.whiteboard/sub", NV_MKDIR) == NW_ADMIN);
  T(guest("/.whiteboard", NV_DELETE) == NW_ADMIN);
  T(guest("/.whiteboard", NV_SAVE) == NW_ADMIN);
  T(guest("/.whiteboard/wb_.json", NV_SAVE) == NW_TYPE);
  T(guest("/.whiteboard/wb_abcdefghijklmnopq.json", NV_SAVE) == NW_TYPE);   // 17 characters
  T(guest("/.whiteboard/wb_abcdefghijklmnop.json", NV_SAVE) == NW_OK);      // 16
  T(guest("/.whiteboard/wb_a.b.json", NV_SAVE) == NW_TYPE);
  T(guest("/.whiteboard/x/wb_a.json", NV_SAVE) == NW_TYPE);
  T(guest("/.whiteboard/wb_a.txt", NV_SAVE) == NW_TYPE);
  T(guest("/.whiteboard/wb_x.json.html", NV_SAVE) == NW_ADMIN);
  T(guestOff("/.whiteboard", NV_MKDIR) == NW_GUESTS_OFF);
  T(nomadVisitorSaveMax("/.whiteboard/wb_a.json") == 32768);
  T(nomadVisitorSaveMax("/cookbook/soup.md") == 65536);
  T(nomadVisitorSaveMax("/files/notes.txt") == 0);
  T(nomadVisitorSaveMax("/cookbook/soup.jpg") == 0);

  // --- a signed-in admin may change everything but the root and /config
  T(admin("/Movies/Film (2001).mp4", NV_DELETE) == NW_OK);
  T(admin("/Movies/Film (2001).mp4", NV_RENAME) == NW_OK);
  T(admin("/Archive/.nomad-zim/manifest.json") == NW_OK);
  T(admin("/Gallery/.previews/IMG.jpg.jpg") == NW_OK);
  T(admin("/Files/notes.txt", NV_DELETE) == NW_OK);        // the page switches don't bind the admin
  T(admin("/config/settings.json", NV_DELETE) == NW_NEVER);

  // --- an owner with no password set (admin, not signed in)
  T(open_("/.system-theme.json", NV_SAVE) == NW_OK);       // the interface class keeps its rule
  T(open_("/index.html", NV_SAVE) == NW_OK);
  T(open_("/Files/notes.txt", NV_CREATE) == NW_OK);
  T(open_("/Files/notes.txt", NV_CREATE, false) == NW_GUESTS_OFF);
  T(open_("/Movies/x.mp4", NV_DELETE) == NW_SET_PASSWORD);
  T(open_("/Archive/.nomad-zim/manifest.json", NV_SAVE) == NW_SET_PASSWORD);
  T(open_("/Files/notes.txt", NV_DELETE) == NW_SET_PASSWORD);

  // --- visitor uploads in the UI config: off unless a v2 config, or the admin, says on
  {
    bool reset = true;
    T(nomadUiUploadsOff(true, 0, true, false, &reset) && reset);     // the old template: on -> off, tell the admin
    T(nomadUiUploadsOff(true, 1, true, false, &reset) && reset);     // saved by older firmware
    T(nomadUiUploadsOff(true, 1, true, true, &reset) && !reset);     // was off: stays off, nothing to say
    T(nomadUiUploadsOff(true, 0, false, true, &reset) && !reset);    // no key at all
    T(!nomadUiUploadsOff(true, 2, true, false, &reset) && !reset);   // v2 on means on
    T(nomadUiUploadsOff(true, 2, false, true, &reset) && !reset);    // v2 with the key missing
    T(nomadUiUploadsOff(false, 0, false, true, &reset) && !reset);   // the admin's POST, key missing
    T(!nomadUiUploadsOff(false, 0, true, false, &reset) && !reset);  // the admin's POST: on
    T(nomadUiUploadsOff(true, 0, true, false, nullptr));             // no reset pointer
  }

  // --- HTML and SVG from people's folders open sandboxed (plan 6.3 §4.4)
  T(nomadDocNeedsSandbox("/Files/a.html", true));
  T(nomadDocNeedsSandbox("/Gallery/x.svg", true));
  T(nomadDocNeedsSandbox("/files/a.html", true));
  T(nomadDocNeedsSandbox("//Games/x.html", true));          // an odd spelling is never trusted
  T(nomadDocNeedsSandbox("/games/x.html", true));
  T(nomadDocNeedsSandbox("/Workshop/Readme.html", true));
  T(!nomadDocNeedsSandbox("/Games/2048.html", true));       // the games shelf runs as the interface
  T(!nomadDocNeedsSandbox("/maps-basic.html", true));       // a root file: the interface
  T(!nomadDocNeedsSandbox("/assets/x.html", true));
  T(!nomadDocNeedsSandbox("/EmulatorJS/index.html", true));
  T(!nomadDocNeedsSandbox("/Files/a.html", false));         // not markup: nothing to sandbox
  T(!nomadDocNeedsSandbox("/Gallery/x.jpg", false));

  // --- what needs the password typed again (plan 6.3 §4.5): the pages' code, the root's layout
  T(nomadWriteNeedsConfirm("/admin.js"));
  T(nomadWriteNeedsConfirm("/assets/x.css"));
  T(nomadWriteNeedsConfirm("/Games/new.html"));
  T(nomadWriteNeedsConfirm("/Files/x.svg"));
  T(nomadWriteNeedsConfirm("/ADMIN~1.JS"));
  T(nomadWriteNeedsConfirm("/Movies"));
  T(nomadWriteNeedsConfirm("/menu.html"));
  T(nomadWriteNeedsConfirm("/EmulatorJS/data/loader.js"));
  T(!nomadWriteNeedsConfirm("/.system-theme.json"));      // themes and the UI config: no prompt
  T(!nomadWriteNeedsConfirm("/.system-ui.json"));
  T(!nomadWriteNeedsConfirm("/Files/a.pdf"));
  T(!nomadWriteNeedsConfirm("/Movies/Film.mp4"));
  T(!nomadWriteNeedsConfirm("/.chat/x"));
  T(!nomadWriteNeedsConfirm("/.whiteboard"));
  T(!nomadWriteNeedsConfirm("/config/settings.json"));    // never writable at all: nothing to confirm
  T(!nomadWriteNeedsConfirm("/"));
  T(!nomadWriteNeedsConfirm("/Files/../admin.js"));       // refused as malformed first

  // --- the Host a request names (plan 6.5 §7): Nomad's address or its own names only
  {
    const uint8_t ap[4] = {192, 168, 4, 1}, sta[4] = {192, 168, 1, 50};
    auto ours = [](const char *h, const uint8_t *self) { return nomadHostIsOurs(h, strlen(h), self); };
    for (const char *h : { "192.168.4.1", "192.168.4.1:80", "traveller", "TRAVELLER.LOCAL.", "traveller.local:80",
                           "traveller.home.arpa", "traveller.lan", "traveller.home", "www.traveller", "" })
      check(ours(h, ap), h);
    T(ours("192.168.1.50", sta));
    T(!ours("192.168.4.1", sta));                          // the other mode's address
    // the names before the rename, and the product's own name: "travel" is an internet TLD, so
    // www.travel and the like can belong to anyone (NomadBrand.h)
    for (const char *h : { "nomad", "nomad.local", "nomad.lan", "www.nomad", "travel", "travel.local", "www.travel",
                           "traveller.travel", "traveller.example" }) {
      std::string what = std::string("refused: ") + h;
      check(!ours(h, ap), what.c_str());
    }
    for (const char *h : { ":8080", "192.168.4.1:8080", "attacker.example", "traveller.attacker.example", "traveller.local.attacker.example",
                           "captive.apple.com", "connectivitycheck.gstatic.com", "[fe80::1]:80", "[fe80::1]", "0300.0250.4.1",
                           "3232236545", "192.168.004.001", "256.1.1.1", "192.168.4", "192.168.4.1.", "traveller.local:", "traveller.local:80:80",
                           "traveller..local", ".", ":80", "192.168.4.1:0080" }) {
      std::string what = std::string("refused: ") + h;
      check(!ours(h, ap) || !strcmp(h, "192.168.4.1."), what.c_str());
    }
    T(ours("192.168.4.1.", ap));                           // a trailing dot is the same address
    uint8_t ip[4];
    T(nomadParseIPv4("10.0.0.255", 10, ip) && ip[3] == 255);
    T(!nomadParseIPv4("1.2.3.4.5", 9, ip));
    T(!nomadParseIPv4("1.2.3.", 6, ip));
  }
  // --- writes some other page made the browser send
  {
    auto elsewhere = [](const char *fs, const char *o, const char *h) { return nomadWriteFromElsewhere(fs, o, h, strlen(h)); };
    T(elsewhere("cross-site", nullptr, "192.168.4.1"));
    T(elsewhere("same-site", nullptr, "192.168.4.1"));
    T(elsewhere(nullptr, "null", "192.168.4.1"));          // a sandboxed frame or a file:// page
    T(elsewhere(nullptr, "https://traveller.local", "traveller.local"));
    T(elsewhere(nullptr, "http://attacker.example", "192.168.1.50"));
    T(elsewhere(nullptr, "http://192.168.4.1:8080", "192.168.4.1"));
    T(elsewhere(nullptr, "http://192.168.4.10", "192.168.4.1"));   // a prefix is not the same host
    T(!elsewhere(nullptr, nullptr, "192.168.4.1"));        // curl, TVs, old browsers
    T(!elsewhere("same-origin", "http://192.168.4.1", "192.168.4.1"));
    T(!elsewhere(nullptr, "http://TRAVELLER.local", "traveller.local:80"));
    T(!elsewhere("none", nullptr, "traveller.local"));     // a typed address
    T(!elsewhere("Same-Origin", "http://192.168.4.1:80", "192.168.4.1"));
  }
  // --- SSDP: our network only, 12 at once, then 4 a second
  {
    NomadSsdpGate g;
    int got = 0;
    for (int i = 0; i < 100; i++) got += g.take(1000, 1);
    T(got == 12);
    T(g.take(1250, 1));                                    // one more after 250 ms
    T(!g.take(1260, 1));
    T(g.take(100000, 12));                                 // full again after a long idle
    NomadSsdpGate f;
    int answered = 0;
    for (uint32_t t = 0; t < 10000; t += 10) answered += f.take(5000 + t, 1);
    T(answered <= 53 && answered >= 40);
    NomadSsdpGate n;
    n.net = 0x0104A8C0u; n.mask = 0x00FFFFFFu;             // 192.168.4.0/24 in lwIP (little-endian) order
    T(n.onOurNetwork(0x2004A8C0u));                        // 192.168.4.32
    T(!n.onOurNetwork(0x2001A8C0u));                       // 192.168.1.32
    T(!n.onOurNetwork(0xFF04A8C0u));                       // 192.168.4.255: broadcast
    T(!n.onOurNetwork(0x0004A8C0u));                       // 192.168.4.0: the network itself
    T(!n.onOurNetwork(0));
    NomadSsdpGate none;
    T(!none.onOurNetwork(0x2004A8C0u));                    // no network yet: nothing answered
  }
  // --- DNS answers the same own names the Host check takes
  T(nomadIsOwnName("traveller.home.arpa", 19));
  T(nomadIsOwnName("Traveller.Local", 15));
  T(!nomadIsOwnName("traveller.example", 17));
  T(!nomadIsOwnName("nomad.local", 11));                 // the old names are gone
  T(!nomadIsOwnName("www.travel", 10));                  // a real internet name (.travel)

  // --- routes are matched the way the library matches them
  T(nomadRouteMatches("/delete", "/delete"));
  T(nomadRouteMatches("/delete/", "/delete"));
  T(nomadRouteMatches("/delete/anything", "/delete"));     // reaches the /delete handler
  T(!nomadRouteMatches("/deletex", "/delete"));
  T(!nomadRouteMatches("/Delete", "/delete"));             // the library compares exactly too

  // --- status codes the pages see
  T(nomadWriteStatus(NW_ADMIN) == 401);
  T(nomadWriteStatus(NW_NEVER) == 403);
  T(nomadWriteStatus(NW_GUESTS_OFF) == 403);
  T(nomadWriteStatus(NW_BAD_PATH) == 400);
  T(nomadWriteStatus(NW_TYPE) == 400);                     // the uploader skips that file, not the batch
  T(nomadWriteStatus(NW_SET_PASSWORD) == 403);

  // --- helpers
  T(nomadHtmlEscape("a<b>&\"'") == "a&lt;b&gt;&amp;&quot;&#39;");
  T(nomadSecretEquals("abc", "abc"));
  T(!nomadSecretEquals("abc", "abd"));
  T(!nomadSecretEquals("abc", "abcd"));
  T(!nomadSecretEquals("", "a"));
  T(nomadSecretEquals("", ""));

  // --- ZIM manifest parts: one archive's files directly under /Archive, nothing else.
  // The chain this closes: a manifest naming /config/settings.json as a "part" had
  // /zimview/ serve the hotspot, WiFi and admin secrets.
  T(zimPart("/Archive/wikipedia_en_all.zim"));
  T(zimParts({"/Archive/big.zimaa", "/Archive/big.ZIMAB", "/ARCHIVE/BIG.ZimAc"}));   // case folds
  T(zimPart("/Archive/big.zimaa"));                       // a lone first part
  T(zimPart("/Archive//x.zim"));                          // SdFat opens /Archive/x.zim
  T(zimParts({"/Archive/x.zimaa", "/Archive/x.zimac"}));  // a gap is the file's problem, not a risk
  T(!zimParts({"/Archive/crafted.zim", "/config/settings.json"}));   // the chain
  T(!zimPart("/config/settings.json"));
  T(!zimPart("/CONFIG/settings.zim"));
  T(!zimPart("/Archive/../config/settings.zim"));
  T(!zimPart("/Archive/sub/x.zim"));                      // a subfolder
  T(!zimPart("/Archive/.nomad-zim/x.zim"));
  T(!zimPart("/Archive/.zim"));
  T(!zimPart("/Archive/x.json"));
  T(!zimPart("/Archive/x.zimbabwe"));
  T(!zimPart("/Archive/x.zim1"));
  T(!zimPart("/Archive/ab.zim1"));
  T(!zimPart("/Archive/X~1.ZIM"));                        // an 8.3 alias could be anything
  T(!zimPart("Archive/x.zim"));                           // no leading slash
  T(!zimPart("/Files/x.zim"));
  T(!zimPart("/.system-index/x.zim"));
  T(!zimPart("/Archive"));
  T(!zimPart(""));
  T(!zimPart(String("/Archive/x.zim\0/../config/settings.json", 39)));   // an embedded NUL
  T(!zimPart("/Archive/x.zim\\..\\config"));         // backslashes
  T(!zimPart("/Archive/%2e%2e/config/settings.zim"));     // decoded forms are checked too
  T(!zimParts({"/Archive/x.zimab", "/Archive/x.zimaa"}));   // out of order
  T(!zimParts({"/Archive/x.zimaa", "/Archive/x.zimaa"}));   // the same part twice
  T(!zimParts({"/Archive/x.zimaa", "/Archive/y.zimab"}));   // two stems
  T(!zimParts({"/Archive/x.zim", "/Archive/x.zimaa"}));     // .zim mixed with parts
  T(!zimParts({"/Archive/x.zimaa", "/Archive/x.zim"}));
  T(!zimParts({"/Archive/x.zim", "/Archive/y.zim"}));       // two archives
  T(!zimParts({}));                                         // empty
  {
    NomadZimPartCheck k;
    char name[32];
    for (int i = 0; i < 64; i++) {
      snprintf(name, sizeof(name), "/Archive/x.zim%c%c", 'a' + i / 26, 'a' + i % 26);
      nomadZimPartAdd(k, name);
    }
    T(nomadZimPartsOk(k));                                  // 64 parts: the limit
    nomadZimPartAdd(k, "/Archive/x.zimcm");
    T(!nomadZimPartsOk(k));                                 // 65: too many
  }
  {
    String stem;
    int suffix = 0;
    T(nomadZimPartName("/Archive/W.zimzz", stem, suffix) && stem == "w" && suffix == 675);
    T(nomadZimPartName("/Archive/W.zim", stem, suffix) && stem == "w" && suffix == -1);
  }

  printf("%d passed, %d failed\n", g_pass, g_fail);
  return g_fail ? 1 : 0;
}
