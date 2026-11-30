# Sceptic B: guides 03 (Chat, Watch Together), 04 (Games), 06 (Files and uploads), 08 (Cookbook, Workshop)

Reviewer baseline: commit `ecaa43cd209c3cfedd163482529b4a0f952d3acd` (`git diff --stat ecaa43c HEAD -- firmware SD_Card_Template tools` is empty).
Method: `reviews/00-sceptic-brief.md`, all eight steps for each guide, plus the nine batch checks the coordinator asked for.
Private copy and every script, log and result named below: `/tmp/claude-0/-home-user-travel/0e8f1b1d-e67c-5d5a-a860-4bf3e8a5e6de/scratchpad/sceptics/B` (`blind/` = the blind searches made before any guide was opened, `tree/` = the baseline, `work/` = experiments). Nothing in the repository was changed except this file.

**STATUS: IN PROGRESS. Part 1 (the batch checks) is written first; each guide's section is appended as it is finished.**

---

# Part 1. The batch checks

## Check 1. The four guides' `NomadGuard.h` and `guardtest.cpp` edits, applied together

**Result in one line: the edits do not compose. Applied as written, in any of the 24 possible orders, `tools/guardtest/run.sh` does not compile. After four hand merges that no guide spells out it compiles and gives `368 passed, 0 failed`, and the resulting visitor policy is the intended one: add-only to Gallery, nothing else.**

How it was done: `work/combine/edits.py` holds every `NomadGuard.h` and `guardtest.cpp` edit of guides 03 (A4.10, A4.12), 04 (§4.2 items 1 to 11, §8), 06 (§4.4 items 1 to 6, §8.2 table) and 08 (A4.5 diff, B4.5, A8) as exact before/after text taken from the baseline. An edit whose "before" text is no longer in the file is reported as a miss. `work/combine/mk.sh` makes a minimal copy; `tools/guardtest/run.sh` is run unchanged (`c++ -std=c++17 -Wall -Wextra -Werror`, `run.sh:7`).

### 1a. Each guide alone

| Guide | Its claim | Measured | |
|---|---|---|---|
| baseline | 384 | `384 passed, 0 failed` | |
| 03 (comments only) | 384 | 384 | agrees |
| 04 | "366 passed" (§4.2, §8, §13) | **367** | **the guide's count is not what its listed edits give** (23 cases deleted: `:195`, `:202`, `:203`, `:242`, `:261-278`, `:342`; 6 added; 384 − 23 + 6 = 367). MINOR, but it means the tested copy was not the text in the guide. |
| 06 | 385 | 385 | agrees |
| 08 | 384 | 384 | agrees |

### 1b. All four together, as written

`work/combine/perms.txt` has all 24 orders. Every one ends in a compile error. The collisions, by baseline line:

| # | Lines in `NomadGuard.h` | Who | What happens | Severity |
|---|---|---|---|---|
| C1 | `:393-398`, the `if (games) … else if (cookbook) … else` chain in `nomadWriteVerdict` | 04 §4.2 item 9 against 08 A4.5 | 04 deletes the games arm and says "the next line becomes `if (!strcmp(page, "cookbook")) {`". 08 deletes the three lines beginning `} else if (!strcmp(page, "cookbook"))` and prints a "resulting tail" that still has the games arm. Each assumes the other arm is still there. Whichever lands second finds its before-text gone; left alone the file calls a deleted function (`'nomadIsRecipe' was not declared` or `'nomadIsWhiteboardLayer' was not declared`); deleted by eye it leaves a dangling `} else {`. | **BLOCKER** (guardtest and uitest do not build) |
| C2 | `:360-364` `nomadVisitorSaveMax` | 04 item 6 and 08 A4.5 | 04 deletes `:361`, 08 deletes `:362`. What is left is `static inline int nomadVisitorSaveMax(const String &c) { return 0; }`: `error: unused parameter 'c' [-Werror=unused-parameter]`. This stops **both** `tools/guardtest/run.sh` and `tools/uitest/run.sh` (`uitest/run.sh:17` uses the same flags and includes `NomadGuard.h` through `NomadUiManifest.h`); measured in `work/tree-ui`. Nobody owns the function: 04 says "guide 08's call" (§4.1 step 14), 08 changes only a comment at `.ino:7764-7765` (A4.6), 06 says it "goes when both have landed" (§4.4) but does not delete it, and 04 §8 and 08 A8 both **add or keep** guardtest cases that call it. | **BLOCKER** |
| C3 | `:297-298`, the caps constants | 04 item 3 against 08 A4.5 | 04's "after" is `NOMAD_RECIPE_MAX` alone, 08's is `NOMAD_WB_LAYER_MAX, NOMAD_WB_MAX_LAYERS` alone. The end state is neither: the line and its comment go. Not stated by either. | MAJOR (a wrong "after" an implementer would paste) |
| C4 | `:370-372`, the class comment | 04 item 7, 06 item 4, 08 A4.5 | Three different rewrites of the same two lines. Only 06 gives the end-state wording (§4.4, second listing). | MINOR |
| C5 | `:172-174`, the comment above `isCommunityPath` | 03 A4.10 against 04 item 2 | 03 rewords the comment, 04 deletes it with the function. If 03 lands first, 04's block no longer matches. | MINOR |
| C6 | `:168` "Dotfiles are the community caches below." | nobody | Left pointing at a function 04 deleted. | MINOR |

The `guardtest.cpp` edits themselves do compose in every order (no miss): the four guides touch disjoint lines there.

### 1c. The combined state after the hand merges

`work/combine/resolve.py` makes exactly four changes after `edits.py t-final 04 03 06 08`: delete the caps line (C3); replace the branch chain with `if (verb != NV_CREATE) return refuse;` / `if (!visitorOn) return NW_GUESTS_OFF;` / `return nomadVisitorNameOk(c) ? NW_OK : NW_TYPE;` (C1, the same code guide 06 prints as its end state); the class comment (C4); and an unnamed parameter on `nomadVisitorSaveMax` (C2). Result: **`368 passed, 0 failed`** (guardtest), **`79 passed, 0 failed`** (uitest). The diff against the baseline is `work/combine/final-NomadGuard.diff`.

So the count an implementer should expect after 03 + 04 + 06 + 08 is **368**, not any of the three numbers in the guides. (Guides 01, 02 and 07 change it again.)

### 1d. The visitor write policy in the combined code

The code that decides (combined file, `work/combine/t-final/firmware/JcorpNomadProject/NomadGuard.h`):

```cpp
static inline const char *nomadVisitorPage(const String &c) {
  if (c.startsWith("/gallery/")) return "gallery";
  return nullptr;
}
...
  const bool adminOnly = isSystemPath(raw) || hasShortNameAlias(raw) || isInterfacePath(raw) || isActiveContent(raw) ||
                         isRootEntry(raw);   // /Movies, new root folders
  if (adminOnly) return admin ? NW_OK : NW_ADMIN;
  if (signedIn) return NW_OK;
  const NomadWriteVerdict refuse = admin ? NW_SET_PASSWORD : NW_ADMIN;
  const char *page = nomadVisitorPage(c);
  if (!page) return refuse;
  if (verb != NV_CREATE) return refuse;            // gallery: add only
  if (!visitorOn) return NW_GUESTS_OFF;
  return nomadVisitorNameOk(c) ? NW_OK : NW_TYPE;
```

**Proved, two ways.**
1. By reading: a non-admin reaches `NW_OK` on one line only, the last, and only after `nomadVisitorPage(c)` was non-null (canonical path under `/gallery/`), `verb == NV_CREATE`, and `visitorOn`.
2. By brute force (`work/combine/policy.cpp`, output `policy-final.txt`): 31 root names (Gallery in five spellings, Files, Cookbook, `.whiteboard`, `.chat`, every media and removed folder, `config`, `assets`, `EmulatorJS`, an 8.3 look-alike) × 29 sub-paths × 2 prefixes × 5 verbs × switch on/off = 17,980 combinations. A visitor gets `NW_OK` in 150 of them, **every one a `CREATE` under `/gallery/` with the switch on. Violations: 0.**

What "add to Gallery" means exactly, because it is wider than "photos":
- **Any file type that a browser does not run.** `/Gallery/x.zip`, `x.exe`, `x.pdf`, `Soup.md` are all `NW_OK`. Only active content (`html htm xhtml xht shtml svg svgz js mjs cjs css xml xsl xslt`, and their `.gz/.br/.zst` forms, `NomadGuard.h:186-205`), dot components, 8.3 look-alikes and the characters `" * : < > ? |` are refused. Guide 06 says so itself (§12 risk 3) and leaves a type rule as an optional module. With Files gone, Gallery is the one open folder, so this is now the whole of the visitor's reach. **MAJOR for the set as a whole: "visitor uploads: Gallery only" was decided, "any file" was not.**
- **Add-only is real.** `/upload` answers 409 if the name exists (`.ino:7554-7558`), and when a name is taken while the upload runs it takes the next free "name (2).ext" (`.ino:7651-7658`). `SAVE`, `DELETE`, `RENAME`, `MKDIR` on Gallery are `NW_ADMIN`.
- A visitor's upload may make **one missing folder level inside Gallery** (`.ino:7569-7570`), never a new root folder (`nomadMakesRootFolder`, `.ino:6751`).
- The switch is `visitorPageOn("gallery")` = uploads master on and `gallery` not in `ulOff` (`.ino:2498-2503`). It needs `"gallery"` to stay in `kMenuPages`, which every guide keeps. If a guide's `kMenuPages` edit lands before its `NomadGuard.h` edit, `pageBit()` returns 0 for the removed page and `visitorPageOn` answers false: the order fails closed.

### 1e. What the firmware does when a visitor writes to `/Files`, `/Cookbook`, `/.whiteboard`, `/.chat` on an old card

Measured on the combined header (the table at the end of `policy-final.txt`): for `/Files/notes.txt`, `/Files/sub/a.jpg`, `/Cookbook/Soup.md`, `/Cookbook/New.md`, `/.whiteboard`, `/.whiteboard/wb_ab12cd.json`, `/.chat`, `/.chat/log.jsonl`, `/.chat/chat_ab12.json`, **every verb, with the uploads switch on or off, is `NW_ADMIN`: HTTP 401, body `{"error":"Admin login required to change that"}`** (`nomadWriteStatus`, `nomadWriteMessage`, `NomadGuard.h:432-453`).

Where the refusal is made, route by route:
- `POST /save`, `/delete`, `/rename`, `/mkdir`, `/upload-cancel`: the middleware, before the handler (`NomadGuardWeb.h:206-225`, verbs from the table at `:80-86`).
- `POST /upload` and `GET /upload-status`: `nomadUploadAllowed()` on the first chunk (`NomadGuardWeb.h:233-246`, called from `.ino:6750`, `:7464`, `:7488`). No byte is written and no part file is made.
- `/.whiteboard` and `/.chat` themselves are root entries, so they are in the admin-only class before the page is even asked (`isRootEntry`).
- An old `Whiteboard.html`, `cookbook.html`, `files.html` or `chat.html` still on the card therefore fails on its first write with a 401 and changes nothing.

**Reads are a different matter and are not closed by any of this:** `GET /Files/...`, `/Cookbook/...`, `/.whiteboard/wb_*.json`, `/.chat/log.jsonl` and `/listfiles?dir=` any of them still answer for anyone (checks 4 and 6).

### 1f. There is a fifth version of the same edit, in guide 13, and it does not fit the other four

Guide 13 (§4.1, §4.1.1, §8) prints one whole diff of `NomadGuard.h` and one of `guardtest.cpp` for the end state. Applied to the baseline (`work/combine/t-13`): `319 passed, 0 failed`, as it claims (it also removes the ZIM part rules, guide 02's area), and the brute-force harness gives the **same policy** as the merged four-guide header (150 visitor `NW_OK`, all Gallery `CREATE`, 0 violations). So the policy is agreed. The files are not:

| | Guide 13 | Guides 04 + 06 + 08 |
|---|---|---|
| `nomadVisitorSaveMax` | **deleted** (and its proof command `13:1045` requires no hit in `firmware tools`) | kept, and **called by guardtest lines the guides add or keep**: 04 §8 `T(nomadVisitorSaveMax("/.whiteboard/wb_a.json") == 0)`, 08 A8 `:279` "`== 0`" and "`:281` stays", 06 §8.2 `:280` renamed |
| `/Files` fixtures in `guardtest.cpp` | kept as a generic folder with the verdicts flipped (52 lines still say `/Files`) | renamed to `/Gallery`; 06 §10's proof command allows only its six new `/Files` lines |
| `nomadExtOf` | kept (now unused) | 08 deletes it; 06 §4.4 says keep |
| `/save` visitor block, `.ino:7764-7782` | replaced (§4.1.1) | 04 trims it, 08 edits a comment, nobody removes it |

Measured: the `guardtest.cpp` that 03 + 04 + 06 + 08 produce does **not compile** against guide 13's header (`'nomadVisitorSaveMax' was not declared`), and guide 13's `guardtest.cpp` fails guide 06's proof-of-removal grep. **BLOCKER for the set: the implementer must be told which one is the edit.** Recommendation: guide 13's diff is the only one that was built as a whole, so make it the edit for `NomadGuard.h`, `guardtest.cpp` and the `/save` block; keep from 04, 06 and 08 only their old-card regression cases (the `NW_ADMIN` and `pageIs(…, nullptr)` lines), minus every line that calls `nomadVisitorSaveMax`; and decide once whether `/Files` stays as a fixture name (then 06 §10 needs the exception) or is renamed.

One loose end in the `.ino`: after 04 and 08 the visitor branch of `/save` (`.ino:7764-7782`) cannot be reached by a visitor (the middleware refuses `NV_SAVE` first), but it is still there, still calls `nomadVisitorSaveMax`, and its comment is rewritten two different ways (04 §4.1 step 14: "…is a recipe"; 08 A4.6: "…is a whiteboard layer"). Nobody collapses it. MAJOR (dead security code with a false comment, and the reason C2 has no owner).

## Check 2. `/emulatorjs` must stay an interface path

**Confirmed, and reproduced.**
- `firmware/JcorpNomadProject/NomadGuard.h:165`: `if (c == "/emulatorjs" || c.startsWith("/emulatorjs/")) return true;` inside `isInterfacePath()`.
- `tools/ui-manifest.py:75-82` `interface_path()`: line 78 is `if c == "/assets" or c.startswith("/assets/") or c == "/emulatorjs" or c.startswith("/emulatorjs/"):`. `path_problem()` (`:85-104`) ends with `if not interface_path(p): return "not an interface file"`, and it is applied to removals too.
- Device side: `nomadUpdatablePath()` requires `isInterfacePath(p)` (`NomadUiManifest.h:74-78`), `nomadUiPathOk()` calls it for every path in a list (`:145-155`), and the recovery journal skips any line that fails it (`NomadUpdate.h:185`).
- `tools/uitest/golden.py:37` counts `("assets", "emulatorjs")` the same way.
- Experiment (`work/tree-emu`, outputs in `work/emu-out`): previous list from the baseline template = `919 files, 0 removals`; with the Games interface files deleted and `--previous` = `870 files, 50 removals`; with `/emulatorjs` taken out of `interface_path()` = `ui-manifest: /EmulatorJS/data/compression/extract7z.js: not an interface file`; and a bare `ui-removed.txt` line = `removal /EmulatorJS/data/loader.js: not an interface file`. Guide 04's three numbers are exact.

**Does any other guide tell the implementer to remove it?** Guides 13 (`:10`, `:47`, `:147`, `:1076`) and 14 (`:23`, `:430-431`, `:504-505`, `:580-582`) say keep. **Guide 16 does not say remove, but it expects it:** `16-docs-and-licensing.md:324` rewrites `docs/building-and-verifying.md:95-96` to drop `EmulatorJS/` "only once the Games guide removes `EmulatorJS/` from `tools/ui-manifest.py`'s updatable set and from `NomadUpdate.h`'s `nomadUpdatablePath`", and its dependency lists (`:613`, `:998`) name "the Games guide (`ui-manifest.py` set, EmulatorJS)". Guide 04 says the opposite (§9: reword to "`EmulatorJS/` is still accepted so updates can remove it from older cards"). **MAJOR contradiction (16 against 04, 13, 14): an implementer reading 16 is told a step is coming that must never happen.** Guide 04's wording for the docs sentence is the right one.

## Check 3. Old `/Games/*.html` is sandboxed after guide 04's trust-list edit

**Confirmed for a first load. Not true for a browser that already has the page cached. And the guide misses the page that matters more, `/games.html`.**

The request path for `GET /Games/Chess.html` after guide 04:
1. No registered route matches (the `/games` routes go with `kPageRoutes`, `.ino:7341`); the middleware lets it through (`NomadGuardWeb.h:190`).
2. `onNotFound` (`.ino:7376`): the `.gz` sibling branch (`:7394-7399`) is deleted by 04; the range branch (`:7403-7408`) is taken only for `/Books/`, `/Archive/`, timed media or a `Range` header.
3. The file branch (`:7411`, `url.indexOf('.') > 0`): `getMimeType()` gives `text/html` (`:6437`), `markup` is true (`:7436-7437`), and `nomadDocNeedsSandbox("/Games/Chess.html", true)` is now `!path.startsWith("/assets/")` = true, so `sendSdFile` is called with `csp = "sandbox"` (`:7438-7439`) and adds `Content-Security-Policy: sandbox` to the 200 (`:6510`).
4. In `sendSdFile`, `pageIndexForFile()` no longer matches `/games/` (04 §4.1 step 13), so there is no "turned off" page and `usageNotePage(-1)` is a no-op (`NomadUsage.h:57`).

The same holds for `/Games/Toolkit.html` and `/Games/Watch Together.html` (both are plain files in `/Games`; brute-force output: `sandbox: /Games/Chess.html=1 /Games/Toolkit.html=1 '/Games/Watch Together.html'=1 /EmulatorJS/index.html=1 /assets/x.html=0 /games.html=0`). `Watch Together.html` is a `<meta http-equiv="refresh">` plus `location.replace` (`Games/Watch Together.html:5-6`); under `sandbox` neither fires, so it shows its one link, which leads to a 404 once `watch.html` is gone. For `/EmulatorJS/` the claim is true but empty: the folder ships **no** HTML, SVG or XML (`git ls-files SD_Card_Template/EmulatorJS | grep -iE '\.(html?|svg|xml)$'` prints nothing), and script files are not documents, so nothing there is ever sandboxed. What makes EmulatorJS harmless is that the signed update deletes it.

The two other ways to fetch the same file do not get round the sandbox: `/media?file=/Games/Chess.html` and a request with a `Range` header both go to `handleRangeRequest`, whose type table has no HTML (`nomadMediaMime`, `.ino:3303-3324`): the reply is `application/octet-stream` with the global `X-Content-Type-Options: nosniff` (`NomadGuardWeb.h:313`), which no browser renders.

**What the guide gets wrong or misses:**

- **E-304 (MAJOR, guide 04 §4.2 item 10 and §7).** The sandbox header is added to the **200 only** (`.ino:6459` says so; the 304 at `:6483-6488` carries `ETag` and `Cache-Control` and nothing else). HTML is served `no-cache` (`:6531`), so a browser that opened `/Games/2048.html` **before** the update revalidates, the file on the card is unchanged, the ETag (`nomadEtag(mtime, size)`) matches, the firmware answers 304, and the browser reuses its stored response **with the stored headers, which have no CSP**. For that visitor the game still runs as before, on Travel's origin. "No script runs" is true only for a browser with no cached copy. Fix: make the ETag differ when a CSP is sent (for example `etag + "s"`), or send the CSP on the 304 as well.
- **M-hidden (MAJOR, guide 04 §7; the same gap in 08 A7/B7).** Guide 04 never says what `/games.html` does on a card that has the new firmware and the old interface, which is the state **every** unit passes through (the interface list needs `min-firmware` = the new version, `tools/release/ui-assets.sh` header, so firmware goes first) and the permanent state of a hand-updated card. `games.html` is a root file, so it is trusted and unsandboxed; `pageIndexForFile` no longer knows it (04 §4.1 step 13), so the **"turned off" answer is gone** (`sendSdFile`, `.ino:6462-6464`) even though the template ships Games hidden (`.system-ui.json`); it lists ROMs from `/api/index?path=/Games` (`games.html:320`), which still answers because 04 §6 leaves an old card's `/Games` indexed; and EmulatorJS is still on the card. So the removed, hidden-by-default Games page comes back reachable and working for ROMs at `/games.html` until the interface update lands. The same is true of `/cookbook.html` and `/workshop.html` under guide 08 (neither page checks `hiddenPages` itself; searched `isPageHidden|hiddenPages` in all five removed pages: 0). Guides 01 (`:365`, `:574`), 03 (A7 row 2) and 06 (§7 row 2, §12 risk 2) each notice this for their own page; 04 and 08 do not. The fix is the "retired pages" list 06 suggests: the firmware answers the removed root pages itself (404 or a redirect to `/menu`) whatever is on the card.

## Check 4. `/.chat/log.jsonl`: the exposure, and the proposed boot-time delete

**Exposure: confirmed by the request path.**
- `GET /.chat/log.jsonl`: no route; the middleware blocks only `/config` and dots-only components (`nomadReadBlocked`, `NomadGuard.h:269-281`; `NomadGuardWeb.h:190`); `onNotFound` takes the file branch because `"/.chat/log.jsonl".indexOf('.')` is 1 (`.ino:7411`); the only refusal there is `isConfigPath` (`:7418`); `getMimeType` gives `application/octet-stream` (`.jsonl` is not `.json`), `sendSdFile` sends the file with `public, max-age=600`. No sign-in is asked anywhere on that path.
- `GET /media?file=/.chat/log.jsonl` works the same way (`handleRangeRequest`, `.ino:3346` blocks only `/config`).
- `GET /listfiles?dir=/.chat` (and `dir=/`): `handleListFiles` (`.ino:3947-4019`) has no `checkAdminAuth`, lists dot names, and the middleware checks the `dir` parameter only against `/config`.
- A signed update cannot remove it: `isInterfacePath("/.chat/log.jsonl")` is false (not at the root, not `/assets`, not `/emulatorjs`; brute-force output `interface: … /.chat/log.jsonl=0`), and the tool refuses a non-interface removal (check 2). Guide 03 is right on all three points. Guides 12 (`:943`) and 13 (`:739`) describe `/.chat` as "dead data" that "stays" and do not mention that it is readable; guide 03 is the only one that does.

**The proposed delete (guide 03 A4.7 step 9), checked against the boot code:**

| Question | Answer | Evidence |
|---|---|---|
| Where does it run? | In `setup()`, after the block that restores the clock (`.ino:6839-6850`) and before `statusNow(…, 25)` at `:6851`. | read `:6822-6960` |
| Is the card mounted? | Yes. `mountSDCard()` is at `:6833`, and a failure never returns (`sdBootHalt`, `:6835`). USB mode returns earlier (`:6788-6805`) and never reaches it. | |
| Is anything else using the card? | No. `sdMutex` does not exist yet (`:6893`), the config writer (`:6938`), the index worker and the server start later. The existing clock read just above takes no lock either. `webLogf` is already used before its mutex exists (`:6853` against `:6886`). `<vector>` is included (`.ino:240`). | |
| Could it delete something else? | No. It builds `"/.chat/" + basename` for the non-directory entries of that one folder, then `rmdir("/.chat")`, which fails on a non-empty folder. A file (not a folder) called `/.chat` is left alone. | the block; same walk as `NomadChat.h:226-236` |
| What if a remove fails (card error, write-protected)? | The file stays, `rmdir` fails, and the block runs again at the next start, which is right. But the log line says "`(%u files) deleted`" with the number **tried**, not removed: it reports success when nothing was deleted. | MINOR |
| What if power is cut part way? | Some files gone, the rest go next start. Fine. | |
| **What if the new firmware does not stay?** | **Not considered, and it loses data.** A new image runs `setup()` while it is still "proving itself" (`g_fwProving`, set at the top of `setup()` by `nomadFirmwareBoot()`, `NomadFirmware.h:412-415`); it is kept only after 60 s of passing checks (`nomadFirmwareTick`, `:464-478`) and otherwise the unit **goes back to the old firmware** (`:408`, `:476`), which still has Chat. The delete has already happened by then: the owner is back on the version with a chat room and its history is gone for good. | **MAJOR**: gate the block on `!g_fwProving` (it then runs at the first start after the firmware was kept), or run it once from `loop()` after `fwKeep()`, under `sdMutex`. |
| Does it conflict with another guide? | Guide 12's proposed CI grep (`:953`) bans `.whiteboard` and `EmulatorJS` in the `.ino` but not `.chat`, so no. Guide 04's optional module G-2 (a sweep of `/.whiteboard` and `/Games`) would trip that grep. | |

Two more things the guide should say:
- **The same exposure exists for `/.whiteboard/wb_*.json`** (visitors' drawings; readable and listable the same way, also not an interface path). Guide 04 leaves them (§7 row 4) and offers a sweep only as optional G-2. Guides 03 and 04 give opposite defaults for the same class of leftover: 03 "delete at start-up (recommended)", 04 "skip, mention in the release notes". MINOR contradiction, one owner decision.
- An older firmware's `chat_<id>.json` files (one per browser tab, `chat.html:334-504`) are covered by the walk; good.

## Check 8. The saved Usage counts and the loop-step table: do the four guides propose the same fix?

**No. And only one of the four mentions the loop-step table at all.**

`/config/usage.json` `pages` (written by position `NomadUsage.h:104-105`, read by position `:148-149`):

| Guide | Proposal | Code given? |
|---|---|---|
| 03 (A4.7 step 5, A5, A7) | **No migration.** "Chat is last, so nothing shifts"; for the others "remove from the end, or accept that all-time page counts are misattributed once (or reset Usage)". | none |
| 04 (§4.5) | `"v":2`, `pages` written as an object keyed by name; on load, object by name, else array mapped through an inline `kV1[]` with a literal `13`. | yes |
| 06 (§4.6) | The same idea with different code: a file-scope `kUsageV1Pages[]`, a helper `usagePageIndex()`, array branch first, then object. Mentions the roll-back case. | yes, different text for the same lines |
| 08 (§6.4) | Three options "(owner decides)": the v2 object (recommended), drop v1 page counts, or leave it. | none |

Findings:
- 04 and 06 are the same fix in behaviour but **two different replacements for `NomadUsage.h:104-105` and `:148-149`**; the second to land will not find its before-text. 08 treats as an open owner decision what 04 and 06 treat as required. 03 offers "accept misattribution" as acceptable. **MAJOR contradiction across the four; none of them owns the edit** (04: "do it once for all guides"; 06: "someone must own the `NomadUsage.h` migration before the first `kMenuPages` edit ships"; 08: "needs a shared decision"). Guides 13 and 11 add two more, and they are **not compatible with each other**: guide 13 §4.3 (`:426-500`) makes v2 an object keyed by name with `d["v"] = forFile ? 2 : 1`; guide 11 E-U1 (`:420-448`) keeps v2 a **positional array** in the new four-page order (`kFromV1[] = { 0, 1, 2, 4 }`) with `d["v"] = 2` for both views. Both call the result "v2". A unit that ran one and then the other reads garbage or zeros. The coordinator should name one owner and one format (13's keyed object matches 04, 06 and 08's recommendation, and guide 13 owns the header).
- **Missed by all four: the v2 file is written inside the roll-back window.** A start that is not a plain power-on saves usage 20 s in (`NomadUsage.h:171-177`), and the restart after a firmware update is such a start, while the new image is still proving itself for 60 s (check 4). If it then goes back, the old firmware reads an object where it expects an array (`pg.size()` is 0), starts every page count at zero and saves that. Guide 06 notes that a roll-back zeroes the page counts but not that the new format is written before the firmware is kept. MINOR (page counts only), fixed by not saving v2 while `g_fwProving`.
- `d["v"]` at `:94` is shared by the file and the `/api/usage` reply; 04 and 06 both set 2 for both. Nothing reads `v` (searched `admin.js`), so that is safe.

`kLoopSteps` (`NomadSupport.h:78-79`, indexed by the number `LOOP_AT(n)` leaves in RTC memory, read back at `:149`):

| Guide | Says |
|---|---|
| 03 (A4.9) | Keep slot 15; change `"chat"` to `"chat (removed)"`, or leave it and add a comment; do not renumber `LOOP_AT(16)`/`(17)`. |
| 04 | "`NomadSupport.h` KEEP (no change): no game hooks" (§2). Correct for Games, but see below. |
| 06, 08 | Not mentioned (searched `kLoopSteps|LOOP_AT|loop step` in both: 0). |
| 12 (F3, `:1031`) | Keep the slot; text `""` or keep `"chat"`. |
| 13 (§4.4, `:506`) | Keep the slot; text `"-"`. |

Findings:
- All who mention it agree on the part that matters (keep the slot, do not renumber). **Three different strings for the same array element** (`"chat (removed)"`, `""`, `"-"`): MINOR, pick one. Guide 03's proof command 2 lists "NomadSupport.h kLoopSteps slot 15" as an allowed `chat` hit, which is only right for its own choice.
- **Missed by 04 and 08: slot 16, `"menu"`.** `LOOP_AT(16); nomadMenuTick();` (`.ino:9185`) refreshes `/api/menu`, whose keys are `archive, games, maps, translate, cookbook, workshop` (`.ino:4310-4315`). Guide 04 deletes `games`, guide 08 deletes `cookbook` and `workshop`, and neither says what is left when 01, 02 and 07 have taken the rest: an endpoint that answers `{}` every 30 s from `loop()`, with `menuDirHas`, `MENU_ANY`, `g_menuLock` and step 16 all dead. Guide 11 (`:189`, `:530`, `:798`) and 12 (`:222`) own that removal and say to keep the table aligned. MINOR for 04 and 08 (they should point at it under "Shared touchpoints").

---

## Check 5. Movies and Shows: the Watch Together button and its handler

**Confirmed, by reading and in a real browser.**

Lines (baseline):
- `movies.html:223` `<button id="togetherButton" class="secondary" data-watch>Watch together</button>`; handler `movies.html:652-657` (comment at `:652`, `document.getElementById('togetherButton').onclick = () => {` at `:653`, `};` at `:657`); the line before is the `};` of the Download handler (`:651`), the line after is the Play on TV comment (`:658`) and its handler (`:659-662`); `modal.style.display = 'flex'` is `:664`.
- `shows.html:206` (button); handler `shows.html:1008-1012`; Play on TV handler `:1013-1017`; `actionModal.style.display = 'flex'` at `:1019`.
- Every line number in guide 03 B4.1 and B4.2 is right. (It calls the handler "six-line"; it is the comment plus five lines. No consequence.)

Test (`work/popup/popup_test.mjs`, Chromium through the repository's own Playwright, each page served from a private copy; it calls `showMovieOptions(...)` and `openActionModalForEpisode(...)` and reads the result):

| Template | Movies | Shows |
|---|---|---|
| baseline | no error, Play on TV has its handler, popup opens | same |
| **guide 03's edit** (handler and button both removed) | **no error, Play on TV has its handler, popup opens** | **same** |
| only the button removed, handler left | throws `Cannot set properties of null (setting 'onclick')`, **Play on TV has no handler, popup does not open** | same |

After the edit both pages' inline scripts still parse (`node --check`), `togetherButton` and `data-watch` occur nowhere in either page, and `NomadUI.applyFeaturePolicy()` (`movies.html:1046`, `shows.html:1471`) is rightly kept for `[data-marks]`. Guide 03's warning is exact, and the new test it proposes (B8) would be worth having.

## Check 6. The Files section against the admin file browser, and `/listfiles`

**The line is drawn in the right place.**
- `filebrowser.html` (44 lines) loads `/theme-boot.js`, `/nomad-icons.js`, `master.css`, `theme-manager.js`, `/nomad-utils.js`, `/assets/nomad-files.js` (`:8-13`) and calls `NomadFiles.mount()` (`:38-41`). Its only way in is the route `{ "filebrowser", "/filebrowser.html" }` (`.ino:7347`); nothing links to it.
- The admin page embeds the same code: tab `admin.html:1025`, host `:1361-1363`, script `:1399`, mounted at `admin.js:1601-1604`.
- `assets/nomad-files.js` (352 lines) calls only `/listfiles` (`:140`), `/.system-index/video-check.ndjson` (`:88`), `POST /api/reindex` (`:220`), `/media?file=` to open, download and load for editing (`:241-242`, `:288`), `/rename` (`:267`), `/delete` (`:274`), `/mkdir` (`:282`), `/save` (`:304`) and `NomadUpload.run()` (`:342`).
- `git grep -i -E 'docview|nomad-docs|NomadDocs|unzipit'` over `filebrowser.html`, `assets/nomad-files.js`, `admin.html`, `admin.js`: **no hit.** The admin browser never uses the document viewer. Deleting `docview.html` and `nomad-docs.js` costs the admin nothing.
- **But guide 06's line numbers for `nomad-files.js` are wrong in eleven places** (§1.3): it gives `/listfiles` `:142` (really `:140`), video-check `:93` (`:88`), reindex `:241` (`:220`), rename `:286` (`:267`), delete `:293` (`:274`), mkdir `:301` (`:282`), open `:271-272` (`:241-242`), load `:307` (`:288`), save `:327` (`:304`), `TEXT` `:58,258` (`:59`, `:227`). Only `:342` is right. Guide 08 cites the same file correctly (`:274`, `:304`). The facts are right; the numbers were not taken from the baseline file. MINOR, but see the citation check for guide 06.

**`/listfiles` needs no sign-in: confirmed** (`handleListFiles`, `.ino:3947-4019`: no `checkAdminAuth`; route at `:7331`; the middleware refuses only a `dir` under `/config`). Any visitor can list any folder, dot folders and the root included.

**Does it matter more or less after the cleanup? More, and it becomes fixable.**
- More: today a listing mostly shows what a page would show anyway. After the cleanup the card holds folders that **no page shows** and that the owner may think are gone: `/Files` (people's documents, phone backups), `/Cookbook`, `/Workshop`, `/Books`, `/.chat` (names and messages), `/.whiteboard`. Every one is still listable by anyone, and every file in them still downloadable by URL (`onNotFound`, `.ino:7411`; `/media`). "Removed" will read as "private" to an owner; it is not.
- Fixable: the unauthenticated callers go away. Today they are `chat.html` (fallback), `Games/Whiteboard.html`, `cookbook.html` and `workshop.html` (through `NomadList`), and `menu.html:441` (`probeDirBucket`, removed by guide 08). After the cleanup the only callers are `admin.js:216`, `:1760`, `:1807` and `nomad-files.js:140`, all on the admin page. `nomad-files.js` already sends the sign-in (`headers()`, `:140`); the three `admin.js` calls use a bare `fetch` and would need `adminFetch`. `NomadList` (`nomad-utils.js:71`) has no kept user at all (guide 10 deletes it).
- Guide 06 says this (§12 risk 4) and stops at "not part of this removal". **MAJOR for the set: nobody owns it.** It is the cheapest privacy fix in the whole cleanup: one `checkAdminAuth` in `handleListFiles` and three `adminFetch` calls, once guides 03, 04 and 08 have landed. It does not close direct file URLs; for that the leftover folders would need the same treatment or the owner must be told plainly.

## Check 7. `assets/unzipit.min.js` and `placeholder.jpg`

**`unzipit.min.js`: both guides are right.** Users in the whole repository: `assets/nomad-docs.js:109-122` (deleted by 06) and `assets/nomad-model.js:267-270` (deleted by 08); otherwise only `THIRD-PARTY-NOTICES.md:53` and one history document. No kept page or script names it (searched `index.html`, `appleindex.html`, `menu.html`, `movies.html`, `shows.html`, `music.html`, `songs.html`, `playlist.html`, `queue.html`, `gallery.html`, `admin.html`, `admin.js`, `filebrowser.html`, `theme-customization-ui.html`, `nomad-utils.js`, `nomad-settings.js`, `theme-manager.js`, `theme-boot.js`, `nomad-icons.js`, `assets/nomad-files.js`, `nomad-cast.js`, `nomad-marks.js`). Both say "whoever lands second deletes it, its notice row and adds `/assets/unzipit.min.js` to `ui-removed.txt`". Since both land, it goes; the only risk is each waiting for the other, so name an owner.

**`placeholder.jpg`: guide 04 is wrong about it.**
- Users: `games.html:368` (`cover: … || 'placeholder.jpg'`) and the firmware's OPDS feed, `.ino:3167` and `:3220` (guide 05 removes it). **No kept page refers to any placeholder image** (same file list as above; 0 hits).
- Guide 04 never lists it. Its Pass E for `games.html` (§3.1) names `master.css`, `theme-boot.js`, `theme-manager.js`, `nomad-icons.js`, `Logo.png`, `favicon.ico` and stops; and §9 says, of `brand/README.md:13`, "`placeholder.jpg` is still the shared fallback" and rewords the row to "the cover for a film or a book without its own". Neither is true after the cleanup: no film page uses it and Books is gone. **MAJOR (a wrong statement that leaves an orphan root file and writes a false sentence into `brand/README.md`).**
- Guide 05 (`:92`) marks it "KEEP-SHARED (decide in guide 04/brand)"; guide 10 (`:79`, `:108`, `:687`) deletes it "(needs 04 and 05 done)" and rewrites the brand text; guide 14 (`:180`) lists `/placeholder.jpg` among the removes. So 05 defers to 04, 04 says keep, 10 deletes. Guide 10 is right; 04 must drop its sentence and point at 10. `/placeholder.jpg` is an interface path, so it also costs one remove.

## Check 9. Guides 12 and 14 (both now final)

Read: 12 (`.ino`, second half) at every line my four guides touch; 14 (release, update, CI, tests) at every shared file. Where they disagree with 03, 04, 06 or 08:

| Subject | 03 / 04 / 06 / 08 | 12 / 14 (and 10, 11, 13 where they join in) | |
|---|---|---|---|
| `tools/pagetest/check_pages.py` | 04 edits it (§8); 03 A8/B8 and 04 §8 **add new checks to it**; 08 A10 runs it as a proof | 14 `:749` and 10 `:574` **delete it** | **MAJOR**: new checks proposed for a file two other guides delete |
| `tools/pagetest/links_test.mjs` | 08 B8 edits it and runs it in A10 and B10 | 10 `:659` lists it as deleted | **MAJOR**: 08's proof commands fail if 10 lands (`node tools/pagetest/links_test.mjs`: no such file) |
| `visitor_writes_test.mjs`, Files block `:79-103` | 06 §8.3 re-points it at `gallery.html` | 14 `:751` the same; 10 `:476` **deletes the block** | MINOR. 06 and 14 are right (it is the only page test of the upload button). Measured below. |
| `POST /api/clock` | 03 A4.7 step 4: delete (recommended) | 12 E16: delete; **13 `:527`: "should stay"** | MAJOR: three guides, two answers; it is 03's owner question Q1 |
| `kLoopSteps[15]` text | 03: `"chat (removed)"` | 12: `""`; 13: `"-"` | MINOR (check 8) |
| `/config/usage.json` | 04, 06: keyed object, v2 | 13: keyed object, v2 for the file only; **11: positional array, v2** | MAJOR (check 8) |
| `NomadGuard.h`, `guardtest.cpp`, `/save` | piecewise, with `nomadVisitorSaveMax` kept | 13: one diff, function deleted; 14 `:724-738` a third description of the guardtest changes | BLOCKER (check 1f) |
| leftover folders in the index | 06 §4.5 item 9 **adds `/Files` to `shouldSkipIndexingPath`**; 08 A12 recommends **not** skipping `/Cookbook`; 04 §6 leaves `/Games` indexed | 12 `:941`, `:1078`: "optional, owner decision", default index them; 05 adds `/Books` | MAJOR: the same question answered three ways for three folders. One decision for all leftover folders. |
| `/emulatorjs` interface rule | 04: keep, for ever | 13, 14: keep; 16 expects the Games guide to remove it | MAJOR (check 2) |
| removes limit | 03, 04, 06, 08 count against 512 | 14 `:431` raises `MAX_REMOVES` to 2048 with a firmware guard | no conflict; 04's 49 removes are the largest share after Maps |
| CI grep proposed by 12 (`:953`) | 04's optional G-2 would put `.whiteboard` in the `.ino` | bans `.whiteboard` and `EmulatorJS` in the `.ino` | MINOR |

**Things 06 and 08 marked UNVERIFIED that can be run here.** Playwright is installed in this environment (`/opt/node-tools/node_modules/playwright`; baseline `node tools/pagetest/visitor_writes_test.mjs` gives `22 passed, 0 failed`), and guide 14 ran the whole of pagetest. So "needs Playwright, not run" (06 §8.3, §12; 08 A8) was not a real obstacle. Run now, in `work/tree-pt`:
- guide 06's re-pointed Files block alone, `files.html` and `docview.html` deleted: **`22 passed, 0 failed`**. The claim "Gallery handles a 404 from `/api/index` like an empty card" holds.
- 04 + 06 + 08's edits to `visitor_writes_test.mjs` together, their pages deleted: **`11 passed, 0 failed`**.
- guide 04's `check_pages.py` edit (`:15-17`, `:119-134`): `24 passed, 0 failed` (57 before). Without the edit the suite stops with `FileNotFoundError … games.html`, so the edit and the deletion must be one commit; 04 does not say so.
- guide 08's `links_test.mjs` edit (`:22-30`): `18 passed, 0 failed`, as claimed.
- the whole of `NOMAD_REQUIRE_BROWSER=1 bash tools/pagetest/run.sh` with all four guides' pages deleted and their test edits applied (`games_cores_test.mjs` and its `run.sh:24` line removed): every suite passes (links 18, check_pages 24, epub_guard 9, visitor_writes 11, admin_session 15, zim_isolation 15, zim_app_bridge 8, reader_csp 7, ui_update 14, cast_ui 33).

---

# Part 2. The four guides

How each step of the brief was done, once, so it is not repeated four times:
- **Step 1, blind search.** Before any guide was opened: `blind/search.sh` over the baseline copy (case-insensitive `rg`, hidden files included, binaries excluded), one wide term list per section. Hits: chat 568 in 58 files, games 1,063 in 88, files 2,516 in 167, cookbook/workshop 447 in 35 (`blind/*.hits`, `*.files`). A second round with the identifiers harvested from the first (`chat2`, `games2`).
- **Step 2, diff.** `work/diff/cites.py` extracts every path and `path:line` a guide cites (bare `:N` is attributed to the file named before it); `work/diff/diff.py` lists blind hits in files that survive the cleanup and are more than 6 lines from any citation. Each leftover was then read and judged; only real misses are reported.
- **Step 3, citations.** `work/diff/sample.py`, seed **20261129**, drawn from the guide's explicit `file:line` citations; each opened and compared with the sentence that cites it.
- **Step 4, deletions.** `work/del/refs.py`: for every file a guide deletes, every reference from a file that stays. Plus the orphan checks in checks 6 and 7.
- **Step 5, edits.** `work/ranges/balance.py` checks every "delete lines a to b" in a kept file for being a whole piece of code, and the suspicious ones were applied literally and parsed (`node --check`, `py_compile`). The guard, guardtest, uitest, pagetest and the Movies/Shows popups were run with the edits applied (Part 1).
- **Step 6, proofs.** Every proof-of-removal command was run on today's tree. None is empty today (all 29 print between 2 and 464 lines), so none is vacuous. What each would wrongly print, or miss, after a perfect removal is listed per guide.
- **Steps 7 and 8** are in each guide's section and in Part 1.

---

## 03-chat-and-watch-together.md

**Verdict: PASS WITH GAPS.** The best of the four. Every line that says "chat" in a file that stays is accounted for (checked: all 52 whole-word hits outside the deleted files map to an edit or a stated exception), the Movies/Shows edit is exact and was confirmed in a browser, and it is the only guide in the whole set that notices the chat log is readable by anyone. Two things it proposes need changing before they are built.

### Misses
- **MINOR. `THIRD-PARTY-NOTICES.md:96`** (the `Games/Watch Together.png` photo credit). Module B deletes the picture (B2, B3) but B9 says the notices have "no mention". Guide 04 §9 removes the row and says "guide 03 notes it too"; it does not. If Module B lands while Games stays, the credit is left for a deleted file. (B10 command 1 would catch it: `watch together` matches the row and it is not in the allowed list.)
- **MINOR. `JcorpNomadProject.ino:45`** `#include "NomadClock.h"    // the time of day, taken from the phones that visit`. After Chat only the admin's sign-in feeds the clock; the comment is one more that becomes false and is not in A4.7 or A9.
- **MINOR. `/.whiteboard/wb_*.json`** is the same kind of leftover as `/.chat` (visitors' content, readable and listable by anyone, not removable by a signed update). It is guide 04's, but 03 is the guide that set the rule ("delete at start-up") and 04 chose the opposite default. Say in A12 that the decision should cover both.

### Errors
- **MAJOR (BLOCKER if chat history on a unit that went back is counted as data worth keeping). The boot-time delete (A4.7 step 9) runs while the new firmware may still be rejected.** It sits in `setup()` after `.ino:6850`. A new image is on trial for its first 60 s (`g_fwProving`, `NomadFirmware.h:412-415`, kept at `:464-470`) and the unit returns to the old firmware if it fails or hangs (`:408`, `:476`). The old firmware has Chat; its history is already deleted. Gate the block on `!g_fwProving`, or run it once from `loop()` after the firmware is kept (then under `sdMutex`). Everything else about the block checks out (Part 1, check 4): card mounted, nothing else on the card yet, cannot touch anything outside `/.chat`, repeats safely after a failure.
- **MINOR.** The block logs "`(%u files) deleted`" with the number it tried, not the number removed.
- **MINOR.** A6 says the header "says ~18 KB" against a computed 21.6 KB for the party store, and gives `sizeof(ChatMsg)` as 64 B: both computed on a PC and marked as such; not re-derived here.

### Unsafe edits
None. The ten riskiest were checked: `movies.html:223` + `:652-657` and `shows.html:206` + `:1008-1012` (applied, parsed, run in Chromium: Play on TV keeps its handler and the popup opens); `admin.js:1774-1785` (whole function, balanced); `master.css:762-779` (two whole rules); `.ino:8798-8807` (whole route, `GET` at `:8808` untouched); `.ino:9184`, `:8796`, `:6563`, `:8791`, `:6561` (single lines; `<vector>` is at `.ino:240`, `esp_random` at `NomadAuth.h:41`, as claimed); `kMenuPages` last entry; `nomad-utils.js:542-555` (function kept for `data-marks`); the `NomadGuard.h` and `guardtest.cpp` comment edits (384 passed).

### Weak proofs
- All nine commands print today (A1 113 lines, A2 123, A3 2, A4 2, A5 6, B1 80, B2 6, B3 11, B4 4).
- A2's list of allowed leftovers is complete for this guide's own choices. It names "NomadSupport.h kLoopSteps slot 15", which is only left if the string still says `chat`; guides 12 and 13 replace it with `""` or `"-"`.
- Nothing in A10 checks that `/.chat` is gone from a card; it cannot (not in the repository). Step 8's manual check covers it. Add: "and `GET /.chat/log.jsonl` is 404".

### Contradictions with other guides
- **MAJOR. `POST /api/clock`:** delete here (A4.7 step 4) and in guide 12 (E16); **keep** in guide 13 (`:527`).
- **MAJOR. Usage counts:** no migration here ("Chat is last"), with "accept that all-time page counts are misattributed once" offered for the rest; guides 04, 06, 11 and 13 migrate, in four different ways (Part 1, check 8).
- MINOR. `kLoopSteps[15]`: `"chat (removed)"` here, `""` in 12, `"-"` in 13.
- MINOR. `NomadGuard.h:172-174`: reworded here, deleted by guide 04 with `isCommunityPath`.
- MINOR. `clearCommunityDir` (`admin.js:1755-1773`): "keep the function" here because the whiteboard uses it; guide 04 says "guide 03 removes both if Chat goes". After both it has no caller and nobody deletes it.
- MINOR. A8 and B8 propose new checks inside `tools/pagetest/check_pages.py`; guides 10 and 14 delete that file.
- MINOR. `admin.js:1754` comment: "(whiteboard state)" here, "(chat state)" in guide 04.

### Citation check
26 sampled of 178 explicit citations, seed 20261129. **Wrong: 0.** (One, `README.md:65` in the A9 history row, is `docs/security-fixes/README.md:65`; correct in context.)

### Brief compliance
Thirteen headings present for each module (A1 to A13, B1 to B13). Search log credible (it found the clock dependency the brief got wrong, and the `nomad:watch:v1` false friend). UNVERIFIED items are listed (firmware build; whether v1.0.x lists `chat.html`). Field-upgrade section answers the old-page, own-content, settings, bookmarks and browser-storage cases. Firmware impact lists routes, mutexes, memory, card files and every symbol.

### What the author must fix
1. Gate the `/.chat` delete on the firmware having been kept (`!g_fwProving`), and make its log line count what was removed.
2. Take one position with guides 12 and 13 on `POST /api/clock`.
3. Replace "accept misattribution" with a pointer to the one Usage migration the coordinator picks.
4. Add `THIRD-PARTY-NOTICES.md:96` to Module B and `.ino:45` to the comment list.
5. Say who deletes `clearCommunityDir` when both Chat and the whiteboard are gone.
6. Agree the `kLoopSteps[15]` text with 12 and 13.

---

## 04-games.md

**Verdict: FAIL.** Not for carelessness: the inventory is thorough (the 49-line removal list matches the tree file for file, the `/emulatorjs` proof reproduces exactly, 27 of 27 sampled citations are right). It fails on three things that would break something if followed as written: its `NomadGuard.h` edit does not combine with guide 08's (two test suites stop compiling), the Games page stays reachable and can no longer be hidden on any card that has the new firmware and the old page, and one delete range in the home page takes more than the code it names.

### Misses
- **BLOCKER. `/games.html` on a card with the new firmware and the old interface (§7).** Every unit is in this state between the firmware update and the interface update, and a card updated by hand stays in it: the by-hand list (`docs/INSTALL.md:806-810`) copies files and deletes none, and the line this guide adds to it mentions `Games/` and `EmulatorJS/` but not `games.html`. In that state the page is served (root file, `onNotFound`, `.ino:7411`), is trusted (root files are never sandboxed, `NomadGuard.h:416`), **can no longer be turned off** because step 13 removes its `pageIndexForFile` entry (`.ino:2529`; the check is `sendSdFile`, `.ino:6462-6464`) although the template ships Games hidden, still gets its list (`games.html:320` asks `/api/index?path=/Games`, and §6 leaves an old `/Games` indexed), and still finds EmulatorJS on the card. The removed section works for ROMs. Guides 01, 03 and 06 each see this for their own page; this guide does not mention it. Fix once for all sections: the firmware keeps a short list of retired root pages and answers them itself (404 or a redirect to `/menu`), whatever the card holds; and the by-hand instructions name the pages to delete.
- **MAJOR. `placeholder.jpg`.** `games.html:368` uses it as the default cover; §3.1's Pass E does not list it; §9 says "`placeholder.jpg` is still the shared fallback" and rewrites `brand/README.md:13` to "the cover for a film or a book". No kept page uses it (Part 1, check 7). Guide 10 deletes it.
- **MINOR. `tools/card-tools/pictures.py:760` and `:806`**: two user-visible strings, "covers in Movies, Shows, Books and Games" and the `--dirs` help "out of Movies,Shows,Books,Games". The guide lists `:19`, `:70`, `:73` only.
- **MINOR. `JcorpNomadProject.ino:7434-7435`**: comment "(not the interface, the assets or the games shelf)" above the sandbox call; not in §4.1 step 17. (Guide 12 `:446` has it.)
- **MINOR. `NomadGuard.h:168`** "Dotfiles are the community caches below": left pointing at the function item 2 deletes.
- **MINOR. `/api/menu` when its last keys go.** Step 4 removes `games`; nothing says that with guides 01, 02, 07 and 08 the answer is `{}` and `nomadMenuTick`, `menuDirHas`, `g_menuLock` and loop step 16 (`"menu"`, `NomadSupport.h:79`) are dead. §2 says `NomadSupport.h` needs "no change"; point at guide 11 instead.
- **MINOR. After 04 and 08 together `menu.html:826-828` and `:848` are an empty `(function(){ })();`** under a comment about Games, Cookbook and Workshop. Neither guide removes the shell.

### Errors
- **MAJOR. "No script runs" in an old `/Games/*.html` (§4.2 item 10, §7) is true only for a first load.** The sandbox header goes on the 200 (`.ino:6510`), not on the 304 (`.ino:6483-6488`). HTML is `no-cache`, so a returning browser revalidates, the file and its ETag are unchanged, and it reuses its stored copy with the stored headers: no CSP, the game runs on Travel's origin as before. Fix: change the ETag when a CSP is sent, or send the CSP on the 304 too. (Part 1, check 3.)
- MINOR. "Same for any HTML left under `/EmulatorJS/`": the folder ships none (no `.html`, `.svg` or `.xml`), and its scripts are never sandboxed. What deals with EmulatorJS is the signed update, not the sandbox.
- MINOR. Guardtest count: "366 passed"; the edits as listed give **367**.
- MINOR. §9 says of `THIRD-PARTY-NOTICES.md:96` "guide 03 notes it too". It does not.
- MINOR. §4.4 says of `clearCommunityDir` "guide 03 removes both if Chat goes". Guide 03 says keep it. After both it is dead and unowned.
- MINOR. §10's `emulatorjs` exceptions give guardtest lines `:307`, `:319`; those are neither baseline numbers (`:324`, `:336`) nor the numbers after the guide's own edit (`:301`, `:313`).

### Unsafe edits
- **BLOCKER (with guide 08). `NomadGuard.h` item 9 and item 6.** Item 9 leaves `if (!strcmp(page, "cookbook")) {`, which guide 08's edit no longer matches; item 6 and guide 08's twin leave `nomadVisitorSaveMax(const String &c) { return 0; }`, an unused parameter under `-Werror`. `tools/guardtest/run.sh` and `tools/uitest/run.sh` stop compiling in all 24 orders (Part 1, check 1). The guide defers the end state to guide 08 ("guide 08's call", §4.1 step 14); guide 08 does not take it; and §8 adds a new test line that calls the function.
- **MAJOR. `menu.html` "`:826-836` delete the Games loop".** The loop is `:831-836`. `:826-830` are the comment, the opening `(function(){` and the two regular expressions the Cookbook and Workshop loops use. Deleted by number: `SyntaxError: Missing catch or finally after try`, and the home screen's whole script stops. Deleting `:831-836` parses.
- **MAJOR. `NomadGuard.h` item 3**, the caps line: the "after" keeps `NOMAD_RECIPE_MAX`; guide 08's keeps the two whiteboard constants. Pasted second, either one brings back what the other removed.
- **MINOR. `media_types.py` "`:178-190`"** for the Games `Bucket(...)`: it ends at `:191`. As written a `),` is left and the module does not compile (`IndentationError`). `tools/card-tools/run.sh` would catch it.
- MINOR. `check_pages.py`: without the §8 edit the suite stops with `FileNotFoundError … games.html` the moment the page is deleted. Say the two go in one commit. With the edit: 24 passed.
- Checked and sound: `.ino:768-790`, `:4161-4214`, `:4354-4622`, `:6515-6523`, `:6711-6728`, `:6923-6930`, `:7274-7280`, `:7394-7399` (each a whole piece of code); the `/api/menu` string after `:4311` goes (`{"archive":…` is still valid JSON); the `gzSibling` parameter removal (all three callers accounted for: `:6546`, `:7295`, `:7438`); `menu.html:394-409`, `:1342-1347`; `TILE_KEYS` with `runSix` (`:1413`, `:1486`, positional, as warned); the `visitor_writes_test.mjs` and `check_pages.py` ranges; `sendPageOff` alignment of the two page arrays.

### Weak proofs
- All six commands print today (80, 126, 122, 66, 70 and 464 lines).
- Command 2 includes `gzSibling`, but §4.1 step 8 says leaving that parameter "is also safe". An implementer who took the safe option gets output the proof says must not be there.
- Command 6's exception list is short by six lines that survive a perfect removal: `JcorpNomadProject.ino:58`, `:8754`, `:8760`, `:9063`, `:9082` ("ROM download mode", "the ROM") and `tools/card-tools/LICENSE:327`.
- Nothing checks the home page still parses after the edits. Given the range error above, add `node --check` on each kept page's inline scripts.
- Nothing checks the "turned off" behaviour of a leftover `games.html` (the BLOCKER above).

### Contradictions with other guides
- **BLOCKER. `NomadGuard.h`, `guardtest.cpp`, `/save`:** with guide 08 (collisions C1 to C3) and with guide 13's whole-file diff, which deletes `nomadVisitorSaveMax` (Part 1, 1f).
- **MAJOR. `docs/building-and-verifying.md:96`:** "still accepted so updates can remove it" here; guide 16 `:324` drops `EmulatorJS/` from the sentence "once the Games guide removes it from the updatable set", which this guide rightly forbids.
- **MAJOR. `placeholder.jpg`:** kept here, deleted by guide 10, deferred to this guide by guide 05.
- **MAJOR. Usage counts:** this guide's §4.5 and guide 06's §4.6 give two different texts for the same lines; 11 and 13 give two more (Part 1, check 8).
- MAJOR. Leftover folders: `/Games` stays indexed here (§6); guide 06 stops indexing `/Files`; guide 08 recommends indexing `/Cookbook`; guide 12 calls it an open owner decision.
- MINOR. `/.whiteboard` leftovers: "skip, release notes" here; guide 03 deletes the equivalent `/.chat` at start-up by default.
- MINOR. `check_pages.py`: edited here and given new checks (§8); deleted by guides 10 and 14.
- MINOR. Optional module G-2 would put `.whiteboard` into the `.ino`, which guide 12's proposed CI grep (`:953`) forbids.

### Citation check
27 sampled of 158 explicit citations, seed 20261129. **Wrong: 0.** Outside the sample, found while checking edits: `menu.html:826-836` and `media_types.py:178-190` (ranges, above) and the two guardtest line numbers in §10.

### Brief compliance
All thirteen headings present (a section 4.6 for the card tools sits after section 9, which an implementer following "4. Edits" in order could miss). Search log is long and specific. UNVERIFIED items are listed. The field-upgrade section is the most detailed of the four for browser storage and IndexedDB, and is right that `/Games` cannot be removed by a signed update; it is missing the firmware-only state of `games.html`. Firmware impact lists routes, memory, card files and dead code.

### What the author must fix
1. Agree one end state for `nomadWriteVerdict`, the caps line and `nomadVisitorSaveMax` with guide 08 (guide 13's diff is a tested one), and drop the new test line that calls the function if it goes.
2. Add the retired-page answer for `/games.html` (shared with every page guide), and name the page in the by-hand update text.
3. Correct `menu.html:826-836` to `:831-836` (and say who removes the empty shell at `:826-828`, `:848`), and `media_types.py:178-190` to `:178-191`.
4. Make the sandbox survive a 304.
5. Remove "still the shared fallback"; hand `placeholder.jpg` to guide 10.
6. Correct the guardtest count (367) and the §10 exception lists; make command 2 agree with the optional `gzSibling` step.
7. Add `pictures.py:760`, `:806`, `.ino:7434-7435`, `NomadGuard.h:168`.
8. Resolve `docs/building-and-verifying.md:96` with guide 16 in this guide's favour.

---

## 06-files-and-uploads.md

**Verdict: PASS WITH GAPS.** The boundary between the Files section and the admin file browser is drawn correctly and proved (Part 1, check 6). Its `NomadGuard.h` edit is the cleanest of the three and it is the only guide that prints the end state of `nomadWriteVerdict` for all sections removed; that listing is the code the hand merge in Part 1 arrives at. Its guardtest table reproduces (365 passed and 19 failed without the test edit, 385 with it). The gaps are a proof command that flags code it says to keep, one wrong delete range, careless line numbers for one file, and three real problems it names and then leaves as optional.

### Misses
- **MAJOR. The leftover `/Files` is still public, and the guide knows.** §12 risk 4 says `/listfiles` is open to anyone and "not part of this removal"; §7 says `/Files` stays "reachable by direct URL". After the cleanup `/Files` is a folder no page shows, holding what the guide itself calls "people's own files, phone backups", listable and downloadable by any visitor. Closing `/listfiles` to visitors becomes possible exactly when guides 03, 04 and 08 land (Part 1, check 6). Nobody owns it. At the least the release notes must say that `/Files` is not private.
- **MAJOR. A leftover `files.html` (§7 row 2, §12 risk 2) is left as "optional".** New firmware with the old page is every unit's state between the two updates and a hand-updated card's state for good. The page loads, is no longer hideable (its `pageIndexForFile` entry goes in §4.5 item 4), and still lists `/Files`: `GET /api/index?path=/Files` serves the **existing** `Files.index.ndjson` (`.ino:8318`, `haveIndex`) even with the new skip rule, so "not indexed, not searchable" (§7 row 3) is not what a visitor with the old page sees. The guide's own suggestion, a retired-pages answer in the firmware, should be required, and is the same fix guides 04 and 08 need.
- **MAJOR. Gallery takes any file type (§12 risk 3, "optional module").** With Files gone, Gallery add-only is the whole visitor policy, and it accepts `.zip`, `.exe`, `.pdf` (Part 1, 1d). The owner decided "Gallery only", not "any file into Gallery". This guide owns the policy; it should put the type rule in or get an explicit no.
- MINOR. `nomadVisitorSaveMax`: §4.4 says it "goes when both have landed" and its caller at `.ino:7768` is unreachable, but no guide deletes it and this guide's own §8.2 keeps a test line that calls it (`:280`, renamed). See Part 1, C2.
- MINOR. `NomadUI.authHeaders` (`nomad-utils.js:517`) loses its last page with `files.html` and `cookbook.html`; and the `authHeaders` check in `visitor_writes_test.mjs:95` only survives because the re-pointed block still loads a page. Guide 10 `:306` notes the first; say it here.
- MINOR. The usage file in its new format is first written 20 s into the restart that follows a firmware update (`NomadUsage.h:171-177`), while the new firmware can still be rejected. §4.6 mentions a roll-back but not that the write happens inside that window.

### Errors
- **MINOR (eleven of them). `assets/nomad-files.js` line numbers in §1.3** are all wrong except `:342`: `/listfiles` is `:140` not `:142`; video-check `:88` not `:93`; reindex `:220` not `:241`; open and download `:241-242` not `:271-272`; rename `:267` not `:286`; delete `:274` not `:293`; mkdir `:282` not `:301`; load `:288` not `:307`; save `:304` not `:327`; `TEXT` `:59` and `:227`, not `:58` and `:258`. The statements are right. The file is said to be "read in full".
- MINOR. §7 row 3 "not indexed, not searchable": true for the firmware's own work, false for what `/api/index?path=/Files` still returns from the old index file (above).
- MINOR. §8.3 and §12 mark the page test UNVERIFIED for want of a browser. Playwright is installed here and the baseline suite runs (22 passed). With the guide's edit and `files.html` deleted: **22 passed, 0 failed**. The claim was right; it could have been checked.

### Unsafe edits
- **MAJOR. `media_types.py` "`:220-227` delete the `Bucket(folder="Files", …)` entry".** The entry is `:222-229`. Deleted by number it removes the two lines that close the Workshop entry and leaves the last two of the Files entry: `SyntaxError: '(' was never closed`. `:222-229` compiles. (`tools/card-tools/run.sh` would catch it, and the zip check after it.)
- MINOR. §4.5 item 9, the new line in `shouldSkipIndexingPath`, compares with `"/Files"` exactly; SdFat matches names without regard to case, so a card whose folder is `/files` is still walked. Use `equalsIgnoreCase` as the neighbouring lines do (`.ino:869`, `:871`).
- Checked and sound: `NomadGuard.h:305` (applied; 385 passed with §8.2); the §8.2 table line by line (65 renamed lines, the `:180` replacement, the `:228` deletion inside the verb loop, the `:237-239` and `:244` rewrites: all found, no `/Files` left except the six new lines); `menu.html:813-824` (a whole function call); the rewritten `onResultClick` branch (parses; Books part unchanged); `menu.html:885`, `:1173`, `:1246`, `:1321`; `.ino:7411` and `:7432` (a `/Files/x.html` is still sandboxed and anything `getMimeType` does not know is sent as a download); `kPageRoutes` `:7346` with `filebrowser` at `:7347` kept; the `static_assert` on the two page arrays; `visitor_writes_test.mjs` lines `:83`, `:86`, `:91`, `:94`, `:99`, `:100`.

### Weak proofs
- All six commands print today (8, 23, 12, 3, 111 and 9 lines).
- **MAJOR. Command 3** (`'files'|"files"` in `admin.js`, `menu.html`, the `.ino`, `NomadGuard.h`) prints **`admin.js:1602`**, `if (sec === 'files' && window.NomadFiles …`, the admin Files tab that §4.3 item 7 says must not be touched. It is not among the allowed lines. An implementer told to make the command print nothing would break the admin file browser.
- MINOR. Command 5's pattern `k_files` also matches `has_book_files` (`build_index.py:85`, `:92`, `:97`), `test_pack_files` and `test_block_files…` in the card-tools tests: five false alarms not in the allowed list. It also prints `.ino:1227` unless the comment edit that §4.5 item 15 calls optional is made.
- MINOR. Nothing in §10 checks the thing this guide exists for: that a visitor write to `/Files` is refused. Its new guardtest lines do; name `tools/guardtest/run.sh` output as the proof ("the four `/Files … NW_ADMIN` cases pass") rather than a bare count that every other guide also changes.

### Contradictions with other guides
- **BLOCKER (set level). `guardtest.cpp`:** this guide renames every `/Files` fixture to `/Gallery`; guide 13's diff keeps 52 of them with flipped verdicts and deletes `nomadVisitorSaveMax`, which this guide's `:280` still calls. One of the two has to give (Part 1, 1f).
- **MAJOR. Leftover folders in the index:** skip `/Files` here (§4.5 item 9); guide 08 recommends not skipping `/Cookbook`; guide 04 leaves `/Games` indexed; guide 12 `:941` and `:1078` call it an open owner decision with "index them" as the default. This guide does raise it as a shared question (§12 Q2); it needs one answer.
- **MAJOR. Usage counts:** §4.6 against guide 04 §4.5 (same behaviour, different text for the same lines), 08 (options), 03 (none), 11 (a positional v2) and 13 (Part 1, check 8).
- MINOR. `visitor_writes_test.mjs` `:79-103`: re-pointed at Gallery here and in guide 14; deleted in guide 10.
- MINOR. `nomadExtOf`: "cheap to keep" here; deleted by guide 08; kept by guide 13.
- MINOR. `NomadGuard.h:370-372`: third rewrite of the same comment (04, 08).

### Citation check
54 sampled of 296 explicit citations (27 with seed 20261129; doubled with 27 more, seed 20261130, because of the errors found by hand). **Wrong in the samples: 1** (`media_types.py:220-227`). Wrong outside the samples: the eleven `nomad-files.js` numbers. Everything else sampled, including all the `.ino`, `NomadGuard.h`, `menu.html` and `admin.js` lines, is exact.

### Brief compliance
All thirteen headings, in order. The search log is the most checkable of the four (a table of patterns with counts, and the dead ends). UNVERIFIED items are listed. The field-upgrade section covers the old pages, the person's own files, settings, the usage file, bookmarks and browser storage. Firmware impact lists routes, globals, settings keys and card files. It also corrects the brief (`nomadVisitorPage`, the third bucket array).

### What the author must fix
1. Fix proof command 3 so the admin tab is an allowed line (or search for the page-registry forms only), and command 5's `k_files`.
2. Correct `media_types.py:220-227` to `:222-229` and the eleven `nomad-files.js` numbers.
3. Make the retired-page answer for `files.html` and `docview.html` a required step, shared with 04 and 08.
4. Either add the Gallery type rule or record the owner's refusal; say in the release notes text that a leftover `/Files` is readable by anyone, and propose the `/listfiles` sign-in as a follow-up with an owner.
5. Settle `guardtest.cpp` with guide 13 (rename or keep `/Files` as a fixture) and remove the `nomadVisitorSaveMax` line if the function goes.
6. One answer, with 04, 05, 08 and 12, on indexing leftover folders; use a case-blind compare if the skip stays.
