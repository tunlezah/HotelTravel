# Media-only cleanup: the plan

**Status, 2026-11-30: research complete. No code has been changed.** Everything here is a plan
and the evidence behind it. Baseline: commit `ecaa43c` (same tree as `main` on 2026-11-29).
Every line number in this pack refers to that commit.

Travel goes back to being a media device: **Movies, TV Shows, Music and the photo Gallery**.
Everything else comes out. The reason is the new hardware design: Travel plugs into a
standalone travel router (tested with a GL.iNet Beryl), which powers it over USB, joins the
hotel WiFi and provides the internet. Travel joins the router's network and is the media server
on it. Phones in the room have real internet through the router, so offline maps, an offline
encyclopedia, offline translation, a chat room and the rest have no job left.

## 1. How to read this pack

| File | What it is | Read it when |
|---|---|---|
| `README.md` (this file) | The plan in one place | First |
| [`CORRECTIONS.md`](CORRECTIONS.md) | The binding answers: where the guides are wrong or disagree, who owns each shared file, the order of commits, the owner's decisions, the checkable end state | Before touching anything |
| [`reviews/firmware-engineer.md`](reviews/firmware-engineer.md) | The firmware end state, built for both boards and reviewed, with a 13-step on-device script | For anything in `firmware/` |
| `reviews/firmware-trial/` | A reference patch of that end state, its build results, and two new host tests | As a reference, never applied blindly |
| `sections/01` to `16` | Sixteen removal guides (about 15,900 lines): the line-by-line detail | While doing that part of the work |
| `reviews/sceptic-*.md` | Nine reviews of the guides (about 4,600 lines): the evidence behind the corrections | When a correction needs explaining |
| [`KICKOFF-PROMPT.md`](KICKOFF-PROMPT.md) | The prompt to give an implementation agent | To start the work |
| [`TEST-PLAN.md`](TEST-PLAN.md) | What an independent engineering agent checks, first on the implementation plan and then on the result | To review the work |
| `00-research-brief.md`, `reviews/00-*-brief.md` | What the research, sceptic and firmware agents were told to do | To judge the method |

**Order of authority: `reviews/firmware-engineer.md` (on firmware) over `CORRECTIONS.md` over
the guides.** Six of the sixteen guides are marked FAIL by their reviewer. They are still the
detail to work from, but never without the corrections.

## 2. The target

**Kept for visitors:** Movies, Shows, Music (songs, playlists, queue), Gallery; the home screen
and its search; themes; the video player, subtitles, seek previews, resume and bookmarks;
Play on TV (Chromecast); DLNA.

**Kept for the device:** first-run setup, admin sign-in and panel, the admin file browser, WiFi
Mode, the hotspot and captive portal (setup and fallback), the QR code, the screen, the LED, USB
mode, signed firmware and interface updates, card health, Activity, Usage, logs, safe mode, and
all the build, signing and release tooling.

**Removed:**

| Section | What goes | Size |
|---|---|---|
| Maps | `maps.html`, `maps-basic.html`, `assets/maps/` (792 files, 769 of them fonts), `assets/leaflet/`, the `Maps/` samples, `/api/maps-list`, 15 card-tool modules | 991 template files, 10.8 MB |
| Archive (ZIM, "wiki") | `archive.html`, `zim-sw.js`, `NomadZimCore.h`, `NomadZimServe.h`, the vendored `src/xz` and `src/zstd`, `tools/zimtest`, six routes, the ZIM card tools | 111 files, 17.3 MB; frees 4.7 MB of PSRAM claimed at every boot |
| Chat | `chat.html`, `NomadChat.h`, three routes | 32 KB of PSRAM |
| Watch Together | `watch.html`, `NomadParty.h`, nine routes, the button in Movies and Shows | Your decision (D1); assumed removed |
| Games | `games.html`, `Games/`, `EmulatorJS/`, multiplayer rooms, the whiteboard, the Toolkit, seven routes | 80 files, 57 MB |
| Books | `books.html`, `comics.html`, `epub.html`, `pdf.html`, twelve reader libraries, the OPDS catalogue, the Books rules inside the shared indexer | 27 files, 52.5 MB |
| Files (the visitor section) | `files.html`, `docview.html`, `assets/nomad-docs.js` | The admin file browser stays |
| Translate | `translate.html`, `assets/nomad-xlate.js`, the language-pack tool | Packs on cards can be 3.8 GB |
| Cookbook, Workshop | Both pages, the 3D model viewer, the recipe write rules | 11 files |

**What that adds up to**

| | Today | After |
|---|---|---|
| Tracked files in the repository | 1,631 | 354, plus the new tests |
| Card template | 1,269 files, about 150 MB | 78 files, roughly 15 to 20 MB |
| Firmware image, both boards | 2,355,275 bytes (74.9% of the 3 MB slot) | 2,185,627 bytes (69.5%) |
| Firmware static RAM | 142,864 bytes | 137,664 bytes |
| Card tools | 77 files, 16 menu jobs, eleven third-party packages | 31 files, 7 jobs, Pillow only |
| Card-tools zip | 72 entries, 2.53 MB | 26 entries, 0.28 MB |
| Device screen content kinds | 13 | 5 (Movies, Shows, Music, Gallery, Other) |
| Third-party notices | | 20 rows go; Plyr and the firmware libraries stay |

The firmware figures are measured: the complete end state was built in a scratch clone with the
pinned toolchain.

## 3. Why "just delete it" is not safe

The research found that a straightforward removal makes things worse on units already in the
field. These are the rules that prevent that. Each is a settled answer in `CORRECTIONS.md`
section 2 (S1 to S31), and each is built and tested in the firmware engineer's trial.

1. **The firmware refuses the removed pages itself.** Seven of the removed sections are hidden
   by default on every v1.0.x card and answer "turned off" today. Once the firmware forgets
   those pages, the old card's copies are served again to anyone who types the address, and
   Translate, Workshop, Books, Files and Cookbook work again. A short table of retired pages,
   checked before the card is read, redirects them to the home page. It lands in the same
   commit as the page-table edit. (S1)
2. **`/api/menu` stays, answering every old section `false`.** Old home pages on cards keep
   cached tiles if the route disappears. Its lock, its helpers and its periodic tick go in the
   same commit: leaving the tick without the lock makes the unit crash-loop into safe mode. (S2)
3. **The firmware reports the nine removed sections as hidden.** An un-updated home page shows
   Books, Files and Chat from its own built-in list unless told they are hidden. (S9)
4. **Saved Usage counts move to a name-keyed file first.** They are stored by position today,
   so removing a section shifts every count onto the wrong page. The chosen format is safe on
   rollback; one of the three formats the guides proposed was not. (S3)
5. **One edit to the visitor write rules, not four.** Four guides each edit the same security
   header; together they do not compile in any order. Guide 13's whole-file version was built
   and is the edit. A visitor can add to Gallery when uploads are on, and nothing else. (S6)
6. **Old chat logs and whiteboard drawings become admin-only.** Any visitor can read every
   chat message on a card today. An update cannot delete them. (S13)
7. **`/EmulatorJS/` stays listed as an interface path for ever.** It is the only thing that
   lets a signed update delete the old emulator files; without it the new firmware refuses its
   own update list. (S6, S7)
8. **The crash-record step table keeps its numbering**, with placeholders where Chat and the
   menu tick were, so a rolled-back unit names the right step. (S4)
9. **The folder lists shrink together, and `"/"` stays.** Three hand-kept copies in the
   firmware and one in the PC index builder must match, or the unit runs first-time setup on
   every boot. Leftover folders are added to the indexer's skip list. (S5, S10)
10. **Generated things are generated.** The status icons are regenerated from their SVGs; the
    888-line remove list is produced by script from the v1.0.1 file list; the card-tools zip is
    rebuilt. Nothing is typed or hand-edited. (S8, S18, S24)
11. **Some removed names stay on purpose.** The retired-page table, the frozen list of old
    page names, the constant `/api/menu` keys and others name removed sections by design. They
    are listed in `CORRECTIONS.md` section 7 and commented in the code. A check that flags one
    is fixed by adding the exception, never by deleting the entry. (S11)
12. **The v1.0.1 admin page must keep working against the new firmware**, because it is the
    page that installs the new interface. (S15)

## 4. Order of work

Twelve commits, each building both boards and passing every suite. The full table, with the
files and line ranges in each and what breaks if a group is split, is `CORRECTIONS.md`
section 5.

| # | Commit | What a unit sees once released |
|---|---|---|
| 1 | Usage counts keyed by name | A rollback restarts page counts; nothing else |
| 2 | Remove Chat, Watch Together and the archive server | Their routes are gone; 4.7 MB more free PSRAM |
| 3 | Visitor write rules | Visitors can add to Gallery only; old chat data is admin-only |
| 4 | Card tools, the zip, and the indexer's folder lists | Leftover folders are no longer walked |
| 5 | The rest of the firmware, with the three shims | Removed pages redirect home; `/api/menu` constant; unknown `/api/*` gets a JSON 404 |
| 6 | Device screen | Five kinds on the ring; old folders count as Other |
| 7 | Update robustness | A file the updater could not remove is reported, not skipped |
| 8 | The web interface: pages, assets, sample folders, tests | Nothing, until the admin runs the interface update |
| 9 | Guards against the sections coming back | New tests only |
| 10 | The remove limit (512 to 2048) and the generated remove list | The interface update deletes 887 old files |
| 11 | Documents and notices | |
| 12 | Version and release | Firmware first, then the interface from the old admin page |

Fixed constraints: 2 before 3; 4 before 8; 5 in the same firmware that drops the pages;
8 before 10. Commits 1, 6 and 7 can move.

## 5. The release, and units already in the field

**One release, working number 2.0.0.** The cleanup needs 887 files removed from a v1.0.1 card,
and a signed interface list allows 512. The new firmware and the signing tool raise that to
2048, so the firmware must go first. A 1.0.x unit offered the new list refuses it cleanly and
writes nothing.

**A unit is not stuck halfway.** After the firmware update and before the interface update, a
unit runs new firmware against the old card. A reviewer ran the real v1.0.1 admin page in a
browser against a stand-in for the new firmware: it signed in, showed the update, installed it,
and removed all 887 files while leaving the person's own `/Maps` and `/Games` content alone.

**What an update cannot remove.** Only `/assets/`, `/EmulatorJS/` and root files are interface
paths. Everything else stays on the card until the admin deletes it in the file browser:

- `/Games`, `/Maps`, `/Archive`, `/Books`, `/Files`, `/Cookbook`, `/Workshop`, `/Translate`,
  with the samples and the person's own content. They are no longer indexed or shown, but
  **they are still readable by URL by anyone on the network**. The release notes must say so,
  plainly, for `/Files` above all.
- `/.chat` and `/.whiteboard`: admin-only from the new firmware on.
- Phone browser storage from Translate, Maps and the emulators (the new home page clears
  Translate's; the rest is decision D11).

The whole table, with what the release notes must say for each, is `CORRECTIONS.md` section 8.

**Two things for the release notes that are easy to miss:** do not touch the power for two
minutes after a firmware update (a new image is on trial for 60 to 120 seconds and a power cut
rolls it back, which matters more now that the router powers the unit); and a unit used on the
hotspot only cannot take the interface update over the air, so its card is updated by hand.

## 6. Decisions for you

**One blocks the work** (it changes the first firmware commit):

- **D1. Watch Together: remove or keep?** Assumed removed, on your "nothing else is needed".
  If kept, it needs a new way in, because its only entry point is a card on the Games page.

**Thirteen to settle before the release is tagged.** The full options and costs are in
`CORRECTIONS.md` section 9; the recommendation is in the last column.

| # | Question | Recommended |
|---|---|---|
| D2 | Delete old chat history and whiteboard drawings from cards, or leave them admin-only? | Delete once, after the firmware is past its trial |
| D3 | Release number | 2.0.0 |
| D4 | Should `/listfiles` need the admin sign-in? Today anyone can list any folder | Yes, in this release |
| D5 | Should visitor uploads to Gallery be limited to photo and clip types? | Yes |
| D6 | Ship licence texts and a notices file on the card (a gap that predates this work) | Notices file now; full texts as a to-do |
| D7 | Twelve router claims in the new docs to check on your Beryl (model, menu names, 2.4 GHz, `.local` names) | Check each on the unit |
| D8 | Hotspot-only units cannot update the interface over the air | Release notes and the by-hand list now |
| D9 | Delete `jquery.min.js` and `placeholder.jpg`, which nothing loads | Delete both |
| D10 | A friendlier message for a 1.0.x unit that tries the interface first | Release notes only |
| D11 | Clear Maps and emulator storage from phones too | Yes |
| D12 | Usage counts restart on a rollback | Accept; don't save the new format while on trial |
| D13 | `POST /api/clock` is deleted with Chat | Delete |
| D14 | Leave the stable channel empty until 2.0.0 is tried on a unit | Yes |

Seventeen more can wait (home-screen layout with four cards, audiobook advice, screenshots,
the admin card's name and so on): section 9.3.

**A licensing point you should know about.** The v1.0.x releases distribute compiled GPL-2.0
emulator cores with no pointer to their source, and one LGPL file never had a notice. Removing
Games fixes it going forward. The docs guide proposes a "Components in earlier releases"
paragraph; whether the published v1.0.x release notes can still be edited is unverified.

## 7. What has been proven, and what has not

**Proven on a PC:**

- The complete corrected firmware builds for both boards (2,185,627 bytes each) and every host
  suite that touches firmware code passes.
- Crash records survive an upgrade and a rollback: the variables that persist across restarts
  sit at the same addresses in the old and new images.
- Usage counts are right in both directions, tested with the real 1.0.1 and 2.0.0 code.
- The v1.0.1 home page against the new firmware shows exactly four tiles; without the shims the
  same test shows Books, Chat, Cookbook, Files and Workshop.
- The v1.0.1 admin page installs an 888-remove update.
- The card tools' end state runs: seven jobs, zip rebuilt and verified, tests passing.
- The page tests pass with every page and asset deletion applied.
- No deleted asset is loaded by a kept page, from two independently built dependency graphs.
- Every one of the 1,631 tracked files has a verdict from some guide.

**Not proven: needs a real unit** (the script is steps A1 to A13 in
`reviews/firmware-engineer.md`):

- How long 887 removals take on a real card, and whether a film playing at the time stalls.
- Recovery time after a power cut halfway through the interface update.
- Free memory during the update check with a list that long.
- How phones with cached old pages, Safari in particular, take the redirects.

**Not run by anyone:** shellcheck (not installed here); the GitHub-side CI jobs (reproduce,
draft release, publish); the pass counts of the new tests that commit 9 adds.

## 8. Notes for the router design

These are outside the cleanup. They were found along the way and are listed for `todo.md`.

- The screen's "Connected Users", the usage peak and the status count only count phones on
  Travel's own hotspot. On the router they read 0.
- DLNA is off by default in WiFi Mode, so a TV on the router's network won't see Travel until
  it is switched on. Worth making the default.
- A unit in a crash loop falls back to its own hotspot and disappears from the router's network.
- Holding the button during the 90-second wait for the router turns auto-reconnect off for good.
- `admin.html` still advises "a guest network is still the better choice", which keeps Travel
  from the Chromecast.
- The draft router section in the docs guide could not confirm which Beryl model was tested or
  its menu names, and dropped two facts its source had: Travel joins 2.4 GHz only, with WPA2.

## 9. How this was done

| Stage | Who | Output |
|---|---|---|
| Research | 16 agents: one per removed section (8), plus the device screen, the web shell, two line-by-line censuses of the 9,201-line main sketch, firmware modules and build, release and update path, card tools, docs and licensing | `sections/` |
| Sceptic review | The same sceptic brief run as nine reviewers, each redoing the search blind before reading the guide, sampling citations and trying the edits in a private copy | `reviews/sceptic-*.md` |
| Firmware engineer | Built the complete corrected end state for both boards, reviewed its own diff for boot, run time, update and rollback, wrote two new host tests and the on-device script | `reviews/firmware-engineer.md`, `reviews/firmware-trial/` |
| Consolidation | One editor turned the nine reviews and the firmware report into the binding corrections | `CORRECTIONS.md` |

Sceptic verdicts: one PASS (device screen), nine PASS WITH GAPS, six FAIL (Archive, Games,
Translate, Cookbook and Workshop, the first firmware census, card tools). The failures are
about behaviour on cards in the field, test suites and ordering. None was a guide that missed
its own inventory: the citation samples were close to clean, and the docs guide's 133 quoted
lines had none wrong. Firmware engineer's verdict: **safe with the listed changes**.

You asked for one sceptical agent. It ran as nine reviewers under one brief, because sixteen
guides of about a thousand lines each is more than one reviewer can redo from scratch without
skimming. The guides were not rewritten after review; `CORRECTIONS.md` overrides them instead.
