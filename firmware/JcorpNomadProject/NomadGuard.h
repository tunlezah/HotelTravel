#pragma once
// NomadGuard: which paths a web client may read, and which it may change.
//
// Every firmware line (S3 main, S3 experimental, P4) has an identical copy of this file.
// It's pure functions over String with no board, card or server dependency, so
// tools/guardtest can compile it on a PC against a small String stand-in and run the cases.
//
// The threat is a guest on the hotspot, or in WiFi Mode anyone on the home network or
// any web page one of them has open. The card root is the web root, so every rule here
// is about stopping a file request from reaching something it should not.

#ifndef NOMAD_GUARD_HOST_TEST
#include <Arduino.h>
#endif

// ---------------------------------------------------------------------------------
// Folding: decide on the path SdFat will open, not the one the client typed.
//
// SdFat matches names case-insensitively, skips repeated separators, skips leading
// spaces in a component and trims trailing dots and spaces off it. So
// "/CONFIG/settings.json", "//config/settings.json", "/config./settings.json" and
// "/config /settings.json" all open /config/settings.json. Its upcase table maps no
// non-ASCII letter onto an ASCII one, so folding ASCII case is enough.
//
// This is a comparison form only. The original string is what gets opened.
static inline String canonicalPath(const String &in) {
  String out;
  out.reserve(in.length() + 1);
  const int n = in.length();
  int i = 0;
  while (i < n) {
    while (i < n && in.charAt(i) == '/') i++;          // "//" is one separator
    if (i >= n) break;
    int j = i;
    while (j < n && in.charAt(j) != '/') j++;
    int b = i, e = j;
    while (b < e && in.charAt(b) == ' ') b++;                                    // leading spaces
    while (e > b && (in.charAt(e - 1) == '.' || in.charAt(e - 1) == ' ')) e--;    // trailing dots/spaces
    if (e > b) {
      out += '/';
      for (int k = b; k < e; ++k) {
        const char c = in.charAt(k);
        out += (c >= 'A' && c <= 'Z') ? (char)(c - 'A' + 'a') : c;
      }
    }
    i = j;
  }
  if (out.length() == 0) out = "/";
  return out;
}

// The server hands handlers an already-decoded URL and some handlers decode it again,
// so the guard has to look at every form a value can take by the time it reaches
// SD_MMC.open().
static inline int nomadHexVal(char c) {
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'a' && c <= 'f') return c - 'a' + 10;
  if (c >= 'A' && c <= 'F') return c - 'A' + 10;
  return -1;
}

// Strict %XX and '+' decoding: only well-formed escapes.
static inline String nomadPctDecode(const String &in, bool plusIsSpace) {
  String out;
  out.reserve(in.length());
  const int n = in.length();
  for (int i = 0; i < n; ++i) {
    const char c = in.charAt(i);
    if (c == '%' && i + 2 < n) {
      const int hi = nomadHexVal(in.charAt(i + 1)), lo = nomadHexVal(in.charAt(i + 2));
      if (hi >= 0 && lo >= 0) { out += (char)(hi * 16 + lo); i += 2; continue; }
    }
    out += (plusIsSpace && c == '+') ? ' ' : c;
  }
  return out;
}

// The sketch's own urlDecode(), byte for byte: a '%' with two characters after it is
// decoded by strtol, which takes "%6z" as 6 and "%zz" as 0, and a '%' too close to the
// end is dropped. So "/config%" reaches open() as "/config".
static inline String nomadSketchDecode(const String &in) {
  String out;
  out.reserve(in.length());
  const int n = in.length();
  for (int i = 0; i < n; ++i) {
    const char c = in.charAt(i);
    if (c == '%') {
      if (i + 2 < n) {
        const int hi = nomadHexVal(in.charAt(i + 1)), lo = nomadHexVal(in.charAt(i + 2));
        out += (char)(hi < 0 ? 0 : (lo < 0 ? hi : hi * 16 + lo));
        i += 2;
      }
    } else {
      out += c == '+' ? ' ' : c;
    }
  }
  return out;
}

// open() takes a C string, so whatever follows a NUL is never seen: "/config.<NUL>x"
// opens /config.
static inline String nomadUntilNul(const String &in) {
  const int n = in.length();
  for (int i = 0; i < n; ++i)
    if (in.charAt(i) == 0) return in.substring(0, i);
  return in;
}

// ---------------------------------------------------------------------------------
// Path classes. All take any form of the path and fold it first.

// /config holds settings.json: the hotspot password, the admin password hash (which
// /auth/login accepts as the credential) and, in WiFi Mode, the home network password.
// GET /settings withholds all three, so the raw file must never be reachable by a file
// route, and nothing writes it except the firmware itself.
static inline bool isConfigPath(const String &p) {
  const String c = canonicalPath(p);
  return c == "/config" || c.startsWith("/config/");
}

// Root dotfiles the firmware owns: the theme and UI config every page reads, and the
// index. Anyone may read them, only an admin may change them.
static inline bool isSystemPath(const String &p) {
  return canonicalPath(p).startsWith("/.system-");
}

// On a FAT32 card every long name also has an 8.3 alias, and SdFat opens a file by its
// alias as readily as by its name: /SYSTEM~1.JSO can be /.system-theme.json and
// /EMULAT~1 is /EmulatorJS. No rule above can see through that, so any component that
// looks like an alias is treated as protected. exFAT has no aliases.
static inline bool componentLooksLikeShortAlias(const String &c, int b, int e) {
  int t = -1;
  for (int k = b; k < e; ++k) if (c.charAt(k) == '~') { t = k; break; }
  if (t <= b) return false;                       // no '~', or nothing before it
  int k = t + 1;
  if (k >= e || c.charAt(k) < '0' || c.charAt(k) > '9') return false;
  while (k < e && c.charAt(k) >= '0' && c.charAt(k) <= '9') k++;
  if (k - b > 8) return false;                    // NAME~N is at most eight characters
  if (k == e) return true;
  if (c.charAt(k) != '.') return false;
  const int ext = e - (k + 1);
  if (ext > 3) return false;
  for (int m = k + 1; m < e; ++m) if (c.charAt(m) == '.') return false;
  return true;
}
static inline bool hasShortNameAlias(const String &p) {
  const String c = canonicalPath(p);
  const int n = c.length();
  int i = 1;
  while (i < n) {
    int j = i;
    while (j < n && c.charAt(j) != '/') j++;
    if (componentLooksLikeShortAlias(c, i, j)) return true;
    i = j + 1;
  }
  return false;
}

// The web interface itself: the pages and scripts at the card root, and the folders
// the pages load code from. Replacing admin.js or index.html would hand whoever did it
// every later visitor's browser, the admin's included.
static inline bool isInterfacePath(const String &p) {
  const String c = canonicalPath(p);
  if (c == "/assets" || c.startsWith("/assets/")) return true;
  if (c == "/emulatorjs" || c.startsWith("/emulatorjs/")) return true;
  if (c.length() < 2 || c.indexOf('/', 1) >= 0) return false;   // not at the root
  // a root entry with an extension is a file the interface ships. Root folders
  // (Movies, Files, ...) have none. Dotfiles are the community caches below.
  return c.charAt(1) != '.' && c.indexOf('.', 1) > 0;
}

// The one root folder a visitor's page makes for itself: the live whiteboard on the Games
// page keeps its layers there. Chat is written by the firmware (/api/chat), and the
// menu's old search cache is the interface's, so neither is a visitor's any more.
static inline bool isCommunityPath(const String &p) {
  const String c = canonicalPath(p);
  return c == "/.whiteboard" || c.startsWith("/.whiteboard/");
}

// File types a browser will run when this device serves them. The card is the web
// origin, so a guest who could leave one here could run script as every later visitor,
// including an admin whose session token sits in sessionStorage on that origin.
//
// A compressed sibling counts as what it unpacks to: serveStatic answers a request for
// page.html with page.html.gz if one exists, as text/html with Content-Encoding: gzip.
static inline bool isActiveContent(const String &p) {
  String c = canonicalPath(p);
  for (int peel = 0; peel < 3; ++peel) {
    const int slash = c.lastIndexOf('/');
    const int dot = c.lastIndexOf('.');
    if (dot <= slash + 1) return false;           // no extension, or a dotfile with none
    const String ext = c.substring(dot + 1);
    if (ext == "gz" || ext == "br" || ext == "gzip" || ext == "zst") {
      c = c.substring(0, dot);
      continue;
    }
    static const char *const kActive[] = {
      "html", "htm", "xhtml", "xht", "shtml", "svg", "svgz", "js", "mjs", "cjs",
      "css", "xml", "xsl", "xslt",
    };
    for (const char *a : kActive) if (ext == a) return true;
    return false;
  }
  return true;                                    // page.html.gz.gz.gz: not worth deciding
}

// Something directly under the card root: a bucket folder, an interface file, a dotfile.
// Visitors can work inside the root folders but can't change the root itself.
static inline bool isRootEntry(const String &p) {
  const String c = canonicalPath(p);
  return c.length() > 1 && c.indexOf('/', 1) < 0;
}

// A component made only of dots or spaces ("..", ".", ". ."). SdFat folds one to an empty
// name and refuses the whole path, but canonicalPath() just drops it, so the rules above
// would judge "/Files/../config" as "/files/config". A path holding one is never asked
// about: whatever opens it next (another file system, a future SdFat) may take ".." as
// "up a folder".
static inline bool nomadDotsOnlyComponent(const String &p) {
  const int n = p.length();
  int compStart = 0;
  bool onlyDots = true;
  for (int i = 0; i <= n; ++i) {
    const char c = (i < n) ? p.charAt(i) : '/';
    if (c == '/') {
      if (i > compStart && onlyDots) return true;
      compStart = i + 1;
      onlyDots = true;
    } else if (c != '.' && c != ' ') {
      onlyDots = false;
    }
  }
  return false;
}

// A path a writer may even attempt: no control characters, no backslashes, and no
// component made only of dots or spaces ("..", ". ."), which SdFat would fold away or
// treat as navigation.
static inline bool isCleanWritePath(const String &raw) {
  const int n = raw.length();
  if (n == 0) return false;
  for (int i = 0; i < n; ++i) {
    const char c = raw.charAt(i);
    if ((unsigned char)c < 0x20 || c == 0x7f || c == '\\') return false;
  }
  return !nomadDotsOnlyComponent(raw);
}

// Coarse check for older callers: config, the system dotfiles, and anything that might
// be an alias for one of them.
static inline bool isProtectedWritePath(const String &p) {
  return isConfigPath(p) || isSystemPath(p) || hasShortNameAlias(p);
}

// ---------------------------------------------------------------------------------
// Decisions.

// One form a read path can take: under /config, or holding a dots-only component that
// would make canonicalPath() answer for a different path than the one opened.
static inline bool nomadReadFormBlocked(const String &form) {
  return isConfigPath(form) || nomadDotsOnlyComponent(form);
}

// A read is refused if any form the value can take on the way to SD_MMC.open() is
// under /config or has a component made only of dots or spaces: as given, decoded again
// by the sketch's urlDecode() (twice, to be safe), or decoded strictly. Each is cut at
// the first NUL the way open() will cut it. A value that already holds a control
// character is refused outright: no file name a page links to has one.
static inline bool nomadReadBlocked(const String &raw) {
  const int n = raw.length();
  for (int i = 0; i < n; ++i)
    if ((unsigned char)raw.charAt(i) < 0x20 || raw.charAt(i) == 0x7f) return true;
  if (nomadReadFormBlocked(raw)) return true;
  String sketch = raw, strict = raw;
  for (int round = 0; round < 2; ++round) {
    sketch = nomadSketchDecode(sketch);
    strict = nomadPctDecode(strict, true);
    if (nomadReadFormBlocked(nomadUntilNul(sketch)) || nomadReadFormBlocked(nomadUntilNul(strict))) return true;
  }
  return nomadReadFormBlocked(nomadUntilNul(nomadPctDecode(raw, false)));
}

enum NomadWriteVerdict : uint8_t {
  NW_OK = 0,
  NW_BAD_PATH,      // malformed: control characters, "..", backslashes
  NW_NEVER,         // the card root or /config: nobody, through a file route
  NW_ADMIN,         // allowed, but only for a signed-in admin
  NW_GUESTS_OFF,    // a page visitors may add to, but the admin has turned that off
  NW_TYPE,          // a page visitors may add to, but not a name or kind they may add
  NW_SET_PASSWORD,  // no admin password: nobody can be told apart from a visitor
};

// What a write route does to the path it names. Visitors are offered some verbs on some
// pages; everything else on the card is a signed-in admin's.
enum NomadWriteVerb : uint8_t { NV_CREATE = 0, NV_SAVE, NV_DELETE, NV_RENAME, NV_MKDIR };

// The visitor caps on /save: a whiteboard layer, a recipe, and how many layers a board holds.
static const int NOMAD_WB_LAYER_MAX = 32 * 1024, NOMAD_WB_MAX_LAYERS = 32, NOMAD_RECIPE_MAX = 64 * 1024;

// The page a visitor write belongs to, from canonicalPath() output, so every spelling SdFat
// would open (//Files, /FILES, "/Files.", "/ Files") lands on one page and one switch.
// nullptr: not a page visitors are offered anything on.
static inline const char *nomadVisitorPage(const String &c) {
  if (c.startsWith("/gallery/")) return "gallery";
  if (c.startsWith("/files/")) return "files";
  if (c.startsWith("/cookbook/")) return "cookbook";
  if (c == "/.whiteboard" || c.startsWith("/.whiteboard/")) return "games";
  return nullptr;
}

// "/." anywhere: a dot folder or dotfile (/Gallery/.previews, /Files/.DS_Store), which pages
// and tools keep their own data in.
static inline bool nomadHasDotComponent(const String &c) {
  const int n = c.length();
  for (int i = 0; i + 1 < n; ++i) if (c.charAt(i) == '/' && c.charAt(i + 1) == '.') return true;
  return false;
}

// A name a visitor may give a file: none of the characters FAT can't store or a page might
// mistake for markup or a wildcard, and no dot component.
static inline bool nomadVisitorNameOk(const String &c) {
  if (nomadHasDotComponent(c)) return false;
  const int n = c.length();
  for (int i = 0; i < n; ++i) {
    const char ch = c.charAt(i);
    if (ch == '"' || ch == '*' || ch == ':' || ch == '<' || ch == '>' || ch == '?' || ch == '|') return false;
  }
  return true;
}

// The extension of the last component, lower case already (canonical), "" if none.
static inline String nomadExtOf(const String &c) {
  const int slash = c.lastIndexOf('/'), dot = c.lastIndexOf('.');
  if (dot <= slash + 1) return String("");
  return c.substring(dot + 1);
}

// A recipe file the Cookbook page reads and writes (cookbook.html RECIPE_RE).
static inline bool nomadIsRecipe(const String &c) {
  const String e = nomadExtOf(c);
  return e == "md" || e == "markdown" || e == "txt" || e == "json" || e == "cook";
}

// One live-whiteboard layer: /.whiteboard/wb_<id>.json, <id> 1 to 16 of a-z 0-9 _ -.
static inline bool nomadIsWhiteboardLayer(const String &c) {
  if (!c.startsWith("/.whiteboard/wb_")) return false;
  const int n = c.length(), start = 16;   // strlen("/.whiteboard/wb_")
  if (n < start + 6) return false;
  if (!(c.substring(n - 5) == ".json")) return false;
  const int idLen = n - 5 - start;
  if (idLen < 1 || idLen > 16) return false;
  for (int i = start; i < n - 5; ++i) {
    const char ch = c.charAt(i);
    if (!((ch >= 'a' && ch <= 'z') || (ch >= '0' && ch <= '9') || ch == '_' || ch == '-')) return false;
  }
  return true;
}

// The most a visitor's /save may hold at this path (0: visitors can't /save it).
static inline int nomadVisitorSaveMax(const String &c) {
  if (nomadIsWhiteboardLayer(c)) return NOMAD_WB_LAYER_MAX;
  if (c.startsWith("/cookbook/") && nomadIsRecipe(c)) return NOMAD_RECIPE_MAX;
  return 0;
}

// The write rule (plan 6.2 §4.1), in four classes:
//   never            the card root and /config, for anyone, through any file route.
//   interface        system dotfiles, 8.3 look-alikes, the interface's own files, anything a
//                    browser would run, and root entries: an admin only (unchanged).
//   visitor-offered  Gallery and Files (add only), Cookbook recipes (add, save, delete), the
//                    live whiteboard's layers: anyone, while the admin's switch for that page
//                    is on, if the verb and the name are ones visitors are offered.
//   everything else  media folders, Archive (and its .nomad-zim index), Translate, Maps,
//                    Workshop, every dot folder: a signed-in admin only.
// admin is checkAdminAuth(). signedIn is "an admin password is set and this request carries
// its session"; with the 6.1 rule (no password, nobody is admin) the two are the same, and
// NW_SET_PASSWORD stays for a caller that ever passes admin without signedIn. visitorOn is
// the admin's switch for the page nomadVisitorPage() names.
static inline NomadWriteVerdict nomadWriteVerdict(const String &raw, NomadWriteVerb verb, bool admin, bool signedIn,
                                                  bool visitorOn) {
  if (!isCleanWritePath(raw)) return NW_BAD_PATH;
  const String c = canonicalPath(raw);
  if (c == "/") return NW_NEVER;
  if (nomadReadBlocked(raw)) return NW_NEVER;
  const bool adminOnly = isSystemPath(raw) || hasShortNameAlias(raw) || isInterfacePath(raw) || isActiveContent(raw) ||
                         (isRootEntry(raw) && !(c == "/.whiteboard"));   // /Games, /Movies, new root folders
  if (adminOnly) return admin ? NW_OK : NW_ADMIN;
  if (signedIn) return NW_OK;
  const NomadWriteVerdict refuse = admin ? NW_SET_PASSWORD : NW_ADMIN;
  const char *page = nomadVisitorPage(c);
  if (!page) return refuse;
  bool verbOk, nameOk;
  if (!strcmp(page, "games")) {                    // the folder is made once, layers saved and cleared
    verbOk = (c == "/.whiteboard") ? verb == NV_MKDIR : (verb == NV_SAVE || verb == NV_DELETE);
    nameOk = verb == NV_MKDIR || nomadIsWhiteboardLayer(c);
  } else if (!strcmp(page, "cookbook")) {          // recipes: write, edit and remove
    verbOk = verb == NV_CREATE || verb == NV_SAVE || verb == NV_DELETE;
    nameOk = nomadVisitorNameOk(c) && nomadIsRecipe(c);
  } else {                                         // gallery, files: add only
    verbOk = verb == NV_CREATE;
    nameOk = nomadVisitorNameOk(c);
  }
  if (!verbOk) return refuse;
  if (!visitorOn) return NW_GUESTS_OFF;
  return nameOk ? NW_OK : NW_TYPE;
}

// A page or picture that can carry script, served from where people keep files rather than
// from the interface or the games shelf (plan 6.3 §4.4): the browser shows it on an origin of
// its own with no script (CSP sandbox), so it can't read Nomad's storage or act as the admin.
// Only the exact spellings the interface links to count as trusted; an odd spelling ("//Games",
// "/games") is sandboxed, never trusted. markup: the reply's type is HTML, XHTML, SVG or XML.
// No allocation.
static inline bool nomadDocNeedsSandbox(const String &path, bool markup) {
  if (!markup) return false;
  if (path.length() > 1 && path.indexOf('/', 1) < 0) return false;            // a root file: the interface
  return !(path.startsWith("/assets/") || path.startsWith("/EmulatorJS/") || path.startsWith("/Games/"));
}

// A write a signed-in admin may make, but only with the password typed in the last few minutes
// (plan 6.3 §4.5): what the pages load code from or a browser would run (the interface,
// .html/.js/.svg anywhere, /Games included), anything that might be an 8.3 alias of one, and
// the card's root layout. The theme and the UI config (/.system-*) stay prompt-free, as do
// media and documents.
static inline bool nomadWriteNeedsConfirm(const String &raw) {
  if (!isCleanWritePath(raw) || isSystemPath(raw) || nomadReadBlocked(raw)) return false;
  const String c = canonicalPath(raw);
  if (c == "/") return false;
  return hasShortNameAlias(raw) || isInterfacePath(raw) || isActiveContent(raw) || (isRootEntry(raw) && !(c == "/.whiteboard"));
}

static inline int nomadWriteStatus(NomadWriteVerdict v) {
  switch (v) {
    case NW_OK:         return 200;
    case NW_BAD_PATH:   return 400;
    case NW_TYPE:       return 400;   // the uploader skips that one file and carries on
    case NW_ADMIN:      return 401;
    default:            return 403;
  }
}

static inline const char *nomadWriteMessage(NomadWriteVerdict v) {
  switch (v) {
    case NW_OK:           return "OK";
    case NW_BAD_PATH:     return "Invalid path";
    case NW_NEVER:        return "That location cannot be changed";
    case NW_ADMIN:        return "Admin login required to change that";
    case NW_GUESTS_OFF:   return "Uploads are turned off here";
    case NW_TYPE:         return "Visitors can't add that kind of file here";
    case NW_SET_PASSWORD: return "Set an admin password in the admin panel to change that from the web";
  }
  return "Refused";
}

// Visitor uploads in the admin's UI config (/.system-ui.json), default off (plan 6.2 §4.4).
// fromFile: read at start-up. Anything before v2 is read as off, because the old template
// shipped uploads on and older firmware saved whatever the switch showed, so an "on" there
// almost never was a choice; *reset says it had said on, for a one-time admin notice.
// From the admin's own POST, a missing key is off.
static inline bool nomadUiUploadsOff(bool fromFile, int version, bool hasKey, bool saysOff, bool *reset) {
  if (reset) *reset = false;
  if (fromFile && version < 2) {
    if (reset) *reset = hasKey && !saysOff;
    return true;
  }
  return hasKey ? saysOff : true;
}

// ESPAsyncWebServer's AsyncCallbackWebHandler::canHandle accepts a route itself or
// anything under it (url.startsWith(route + "/")), so a guard keyed on a route has to
// match the same set: POST /delete/x reaches the /delete handler.
// ---------------------------------------------------------------------------------
// ZIM archive parts.
//
// /Archive/.nomad-zim/manifest.json names the files that make up each archive, and the
// archive server opens them on its own task, where no request URL names them and the rules
// above never see them. The manifest is just a file on the card (edited on a PC, in USB
// mode, or through a write route), so without this a manifest listing
// "/config/settings.json" as a "part" would have the hotspot password, the home WiFi
// password and the admin key served out under /zimview/. The card tools only ever write
// "/Archive/<name>.zim" or the split parts "/Archive/<name>.zimaa" ... ".zimzz", so that is
// all a manifest may name: one archive's files directly under /Archive, nothing else.
static const int NOMAD_ZIM_MAX_PARTS = 64;   // 26*26 are possible; real split archives use a handful

// One part's name: the stem, and the suffix -1 for name.zim or 0..675 for name.zimaa..zimzz.
// Decided on the folded path SdFat would open, so "/ARCHIVE/X.ZIMAA" and "/Archive//x.zimaa"
// count, while "/Archive/sub/x.zim", "X~1.ZIM" and anything under /config don't.
static inline bool nomadZimPartName(const String &raw, String &stem, int &suffix) {
  if (raw.length() == 0 || raw.charAt(0) != '/') return false;
  if (!isCleanWritePath(raw) || nomadReadBlocked(raw) || hasShortNameAlias(raw)) return false;
  const String c = canonicalPath(raw);
  if (!c.startsWith("/archive/")) return false;
  const String name = c.substring(9);
  const int n = name.length();
  if (n < 5 || name.indexOf('/') >= 0 || name.charAt(0) == '.') return false;
  if (name.substring(n - 4) == ".zim") {
    stem = name.substring(0, n - 4);
    suffix = -1;
  } else if (n > 6 && name.substring(n - 6, n - 2) == ".zim") {
    const char a = name.charAt(n - 2), b = name.charAt(n - 1);
    if (a < 'a' || a > 'z' || b < 'a' || b > 'z') return false;
    stem = name.substring(0, n - 6);
    suffix = (a - 'a') * 26 + (b - 'a');
  } else {
    return false;
  }
  return stem.length() > 0;
}

// The whole list: one .zim on its own, or one archive's split parts (same stem) in strictly
// rising order, 1..NOMAD_ZIM_MAX_PARTS of them. Feed every path to nomadZimPartAdd, then ask
// nomadZimPartsOk. Any bad name, a second stem, a repeat, a step backwards, or a .zim mixed
// with split parts spoils the whole list: the archive is then treated as damaged.
struct NomadZimPartCheck {
  String stem;
  int first = -2, last = -2, n = 0;
  bool ok = true;
};
static inline void nomadZimPartAdd(NomadZimPartCheck &k, const String &raw) {
  if (!k.ok) return;
  if (++k.n > NOMAD_ZIM_MAX_PARTS) { k.ok = false; return; }
  String stem;
  int suffix = -2;
  if (!nomadZimPartName(raw, stem, suffix)) { k.ok = false; return; }
  if (k.n == 1) { k.stem = stem; k.first = k.last = suffix; return; }
  if (suffix < 0 || k.first < 0 || !(stem == k.stem) || suffix <= k.last) { k.ok = false; return; }
  k.last = suffix;
}
static inline bool nomadZimPartsOk(const NomadZimPartCheck &k) { return k.ok && k.n >= 1; }

static inline bool nomadRouteMatches(const String &url, const char *route) {
  if (url == route) return true;
  const int n = (int)strlen(route);
  return url.length() > n && url.startsWith(route) && url.charAt(n) == '/';
}

// For text that lands inside HTML the firmware builds itself.
static inline String nomadHtmlEscape(const String &in) {
  String out;
  out.reserve(in.length() + 8);
  const int n = in.length();
  for (int i = 0; i < n; ++i) {
    const char c = in.charAt(i);
    switch (c) {
      case '&':  out += "&amp;";  break;
      case '<':  out += "&lt;";   break;
      case '>':  out += "&gt;";   break;
      case '"':  out += "&quot;"; break;
      case '\'': out += "&#39;";  break;
      default:   out += c;
    }
  }
  return out;
}

// Same work whatever the inputs, so a wrong guess at a secret takes as long whether it
// failed on the first character or the last.
static inline bool nomadSecretEquals(const String &a, const String &b) {
  const int la = a.length(), lb = b.length();
  const int n = la > lb ? la : lb;
  unsigned char diff = (unsigned char)(la != lb);
  for (int i = 0; i < n; ++i) {
    const unsigned char x = i < la ? (unsigned char)a.charAt(i) : 0;
    const unsigned char y = i < lb ? (unsigned char)b.charAt(i) : 0;
    diff |= (unsigned char)(x ^ y);
  }
  return diff == 0;
}
