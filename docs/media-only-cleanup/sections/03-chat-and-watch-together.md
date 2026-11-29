# 03 Chat, and Watch Together: removal guide

Baseline: commit `ecaa43cd209c3cfedd163482529b4a0f952d3acd` (later commits on the branch add only files
under `docs/media-only-cleanup/`: `git diff --stat ecaa43c HEAD -- . ':!docs/media-only-cleanup'` is empty).
Researched 2026-11-29. Every line number below is from that commit. Nothing in the repository was
changed except this file.

This guide has two modules. Each one can be done, or skipped, without the other. Nothing in either
module calls into the other (checked: `watch.html` and `NomadParty.h` never use chat, the clock or
`/.chat`; `chat.html` and `NomadChat.h` never use party code).

- **Module A, Chat (certain).** Goes: `chat.html`, `NomadChat.h` (3 routes, a PSRAM ring of 500
  messages, a once-a-second loop tick that appends to `/.chat/log.jsonl`), the menu tile, the admin
  "Clear chat" button, the `chat` page key. 2 files deleted, about 20 edited.
- **Module B, Watch Together (open owner decision, assumed removed).** Goes: `watch.html`,
  `NomadParty.h` (9 routes, a mutex, about 21.6 KB of PSRAM), the "Watch together" buttons in
  Movies and Shows, the `watchOff` UI setting and its admin switch. 2 files deleted (plus 2 under
  `/Games` that guide 04 also deletes), 9 edited.
- **Biggest risk, Module A:** chat history on cards in the field. `/.chat/log.jsonl` holds every
  visitor name and message, any visitor can read it today (`GET /.chat/log.jsonl`, and
  `/listfiles?dir=/.chat`), and a signed interface update cannot delete it because it isn't an
  interface path. Removing the route doesn't remove the file. Section A7 gives the fix.
- **Biggest risk, Module B:** the Movies and Shows "Watch together" button and its click handler
  must go **together**. Remove the button and leave the handler and
  `document.getElementById('togetherButton').onclick` throws, which stops the rest of the popup's
  setup: Play on TV gets no handler and the popup never opens.
- **Correction to the brief:** the clock (`NomadClock.h`, `/api/clock`) is **not** chat-only, even
  though its own header says so. Admin sign-in uses it (kept sign-ins' 30-day and 14-day limits), so
  it stays. Only the `POST /api/clock` route loses its last caller.

---

# Module A: Chat

## A1. What this feature is

**Visitor:** a "Chat" tile in the home screen's **More** card (`menu.html:251`), hidden by default
(the template's `.system-ui.json` lists `chat` in `hiddenPages`). It opens `/chat` (short alias,
`JcorpNomadProject.ino:7351`) or `/chat.html`: one room for everyone. The visitor picks a display
name (kept in `localStorage`), types, and messages appear for everyone. Times come from the phones,
corrected by the device clock. An unread count shows in the tab title while the tab is hidden
(`chat.html:255`). There is no other badge or notification anywhere (searched: `unread`, `badge`,
`notif` in every kept page).

**Admin:** the Pages table row "Chat" (`admin.js:1635`, show/hide only), the "Clear chat" button in
the "Community & sharing" card (`admin.html:1202`, `admin.js:1776-1785`), and a "Chat" row in
Activity's page counts (`admin.js:2693`, from `/api/usage`).

**End to end:**
1. `chat.html` polls `GET /api/chat?after=N&epoch=E` every 2.5 s (`chat.html:229-267`), and sends
   from a per-phone outbox with `POST /api/chat` (`n`, `x`, `c`, `m`, `t`) (`chat.html:197-227`).
   Once a visit it also sends the phone's time to `POST /api/clock?t=` (`chat.html:96-101`).
2. If `/api/chat` answers 404 (firmware older than `NomadChat.h`), the page falls back to
   `ChatFiles` (`chat.html:334-504`): each tab writes `/.chat/chat_<id>.json` with `/mkdir` and
   `/save` and polls `/listfiles?dir=/.chat`.
3. `NomadChat.h` (`nomadChatRegister`, called at `JcorpNomadProject.ino:8796`) allocates the ring
   in PSRAM, reads `/.chat/log.jsonl` back (or imports old `chat_*.json` files once), and
   registers the three routes. Each message's phone time is offered to the clock
   (`NomadChat.h:364-373`).
4. `nomadChatTick()` from `loop()` (`JcorpNomadProject.ino:9184`, step 15) appends new messages to
   `/.chat/log.jsonl` once a second, compacts it at 1,000 lines, and empties `/.chat` after an admin
   clear.

**What chat is not:** the **menu message** (`motd`) is a separate feature. It is a UI-config key
(`JcorpNomadProject.ino:2586-2588`), set in the admin's "Menu message" field
(`admin.html:1166-1170`, `admin.js:1671`, `1732-1735`) and shown as a pill on the home screen
(`menu.html:42`, `1399-1407`). It has nothing to do with chat and is **kept**.

## A2. Inventory

| Path | Action | What | Evidence |
|---|---|---|---|
| `SD_Card_Template/chat.html` | DELETE | the Chat page (515 lines, 25,220 B) | read in full |
| `firmware/JcorpNomadProject/NomadChat.h` | DELETE | routes, ring, card log (390 lines, 15,544 B) | read in full |
| `firmware/JcorpNomadProject/JcorpNomadProject.ino` | EDIT | include `:6563`, register `:8796`, loop tick `:9184`, `POST /api/clock` `:8798-8807`, page key `:2471`/`:2479`, page file `:2531`, short route `:7351`, comment `:3954`, `/.chat` cleanup at boot (new, after `:6849`) | read at each line |
| `firmware/JcorpNomadProject/NomadClock.h` | EDIT (comments only) | `:1-3`, `:13` say chat is its only user; false | read in full |
| `firmware/JcorpNomadProject/NomadGuard.h` | EDIT (comment) | `:172-174` | read `:100-330` |
| `firmware/JcorpNomadProject/NomadSupport.h` | EDIT | comment `:36-37`; `kLoopSteps` slot 15 `:78-79` | read `:30-160` |
| `SD_Card_Template/admin.js` | EDIT | `UI_PAGES` `:1635`; comment `:1754`; `clearChatHistory` `:1774-1785`; `Usage.NAMES` `:2693` | read `:1620-1790`, `:2675-2710` |
| `SD_Card_Template/admin.html` | EDIT | "Clear chat" button `:1202` | read `:1150-1215` |
| `SD_Card_Template/menu.html` | EDIT | tile `:251`, `.ic-chat` `:124`, comments `:92`, `:1382`, `:1392`, `:1435`, `:1538-1539` | read each region |
| `SD_Card_Template/master.css` | EDIT | orphans `.nx-ic-chat` `:639`, `.nx-chip` `:762-779` | read `:636-782` |
| `SD_Card_Template/.system-ui.json` | EDIT | `"chat"` in `hiddenPages` | read (1 line) |
| `SD_Card_Template/nomad-utils.js` | EDIT (recommended) | forget chat's `localStorage` keys, next to the precedent at `:477-478` | read `:470-575` |
| `tools/ui-removed.txt` | EDIT | add `/chat.html` | read in full |
| `tools/guardtest/guardtest.cpp` | EDIT (comment only) | `:194` | read `:185-225`, `:335-345` |
| `README.md` | EDIT | `:85`, `:110`, `:190` | read `:60-115`, `:185-192` |
| `docs/INSTALL.md` | EDIT | `:694-695`, `:748` | read |
| `tools/card-tools/README.md` | EDIT | `:257` | read `:252-262` |
| `tools/card-tools/nomad_common.py` | EDIT (docstring) | `:379` | read `:372-385` |
| `SD_Card_Template/Travel-Card-Tools.zip` | REGENERATE | from `tools/card-tools/` after the two edits above (`build-zip.sh`) | `unzip -p` shows the same two mentions |
| `todo.md` | EDIT | `:246` | read `:240-250` |
| `todo-plan.md` | EDIT | `:515`, `:603`, `:606` | read |
| `docs/security-fixes/README.md` | EDIT | open items `:353`, `:385` | read |
| `firmware/JcorpNomadProject/NomadClock.h` and `GET /api/clock` | KEEP-SHARED | `nomadNowMs` is used by `NomadAuth.h:253`, `:280`, `:321`; `nomadClockFromPhone` by `NomadAuth.h:637`; `nomadClockSave` by `.ino:8899`, `:9125`, `:9157`, `NomadSupport.h:234` | read each |
| `SD_Card_Template/admin.js` `clearCommunityDir` `:1755-1773` | KEEP-SHARED | still used by `clearWhiteboard` `:1786` (whiteboard is guide 04) | read |
| `motd` (menu message) everywhere | KEEP-SHARED | separate feature (A1) | read |
| `master.css`, `theme-boot.js`, `theme-manager.js`, `Logo.png`, `favicon.ico` | KEEP-SHARED | what `chat.html` loads (`chat.html:10-13`, `:64`); every kept page loads them | `git grep` |
| `tools/screen/icons/x-people.svg` | KEEP (unrelated) | the main screen's connected-users icon: `icongen.py:23` makes `nomad_icon_people_22`, used at `NomadMain.cpp:14`, `:80` | read |
| `SD_Card_Template/translate.html:190`, `:866` | KEEP (false positive) | "the chat" means Translate's conversation view (guide 07) | read |
| `docs/security-fixes/*.md` other than README | KEEP (history) | dated design records; see A9 | read each hit |

## A3. Whole files and folders to delete

| File | Lines | Bytes | Pass D proof (whole repository, `git grep`) |
|---|---|---|---|
| `SD_Card_Template/chat.html` | 515 | 25,220 | Basename hits outside the file: `menu.html:1538` (comment), `.ino:2531` and `:7351` (page tables, edited), `docs/security-fixes/6.2*.md`, `6.3*.md` (history). Linked as `/chat` from `menu.html:251` (edited). Nothing else links `/chat` (searched `"/chat\b"`). |
| `firmware/JcorpNomadProject/NomadChat.h` | 390 | 15,544 | Included only at `.ino:6563`. Its two outside entry points `nomadChatRegister` (`.ino:8796`) and `nomadChatTick` (`.ino:9184`) have no other caller. No test suite includes it (searched `tools/` for `NomadChat`). |

No folder is owned by Chat in the template. `/.chat` exists only on cards (A7).

## A4. Edits, file by file

Order: pages first, then firmware, then field cleanup, then words. The tree builds after each step.

### A4.1 `SD_Card_Template/menu.html`

1. **`:251`** delete the whole line (the tile):
   `<a class="tile" href="/chat" data-bucket="Chat" style="display:none;">...<b>Chat</b>...</a>`.
   It is inside `<div class="home-more" id="moreList">` (`:247-252`). `updateMore()` (`:1440-1445`)
   counts the remaining tiles itself, and `pageShortcuts()` (search's "Open Chat" row) reads tiles
   from the DOM, so neither needs a change.
2. **`:124`** delete the line `.ic-chat { --nx-ic: url("data:image/svg+xml,...") }`. Its only
   user is the tile above (searched `ic-chat`).
3. **`:92`** comment `/* More: Archive, Translate, Cookbook and Chat, under one card, opened in place */`:
   drop "and Chat" ("Archive, Translate and Cookbook"). Guides 02, 07 and 08 remove the rest of More;
   see A5.
4. **`:1382`** comment `admin-controlled UI config: hidden pages, chat visibility, message of the day.`
   becomes `admin-controlled UI config: hidden pages and the message of the day.`
5. **`:1392`** comment `// the six always-there sections and Chat: shown unless the admin hid them`
   becomes `// the always-there sections: shown unless the admin hid them`.
6. **`:1435`** comment `More: Archive, Translate, Cookbook and Chat under one card` drops "and Chat".
7. **`:1538-1539`** delete the two-line comment `/* Chat lives on its own page (chat.html), ... plain link there */`.

### A4.2 `SD_Card_Template/admin.html`

**`:1202`** delete `<button onclick="clearChatHistory()" class="btn btn-secondary">Clear chat</button>`.
The row `:1201-1204` then holds only "Clear whiteboard" (guide 04 removes that one; when both are
gone, delete the empty `<div class="adm-btn-row">` too). **Keep** `<div id="ui-community-msg">`
(`:1205`): the menu message and the bookmarks switch report into it (`admin.js:1734`, `:1679`).
The card's title "Community &amp; sharing" (`:1164`) is left for the owner (A12, Q4).

### A4.3 `SD_Card_Template/admin.js`

1. **`:1635`** `['chat',    'Chat'],    ['translate','Translate'],` becomes
   `['translate','Translate'],` (keep the array's layout; guide 07 removes Translate).
2. **`:1754`** comment `/* delete every file in a community dotfolder (chat / whiteboard state) */`
   becomes `(whiteboard state)`. Keep the function.
3. **`:1774-1785`** delete the comment and the whole `clearChatHistory` function (from
   `// Nomad keeps chat in memory too` to its closing `}` before `const clearWhiteboard`).
4. **`:2693`** in `Usage.NAMES`, delete `, chat: 'Chat'` (the line ends
   `workshop: 'Workshop', chat: 'Chat' },` and becomes `workshop: 'Workshop' },`).

### A4.4 `SD_Card_Template/.system-ui.json`

Remove `"chat"` from `hiddenPages`:
`{"v":2,"hiddenPages":["games","maps","archive","translate","cookbook","workshop"],...}`. Other
guides remove the other names; the end state for a media-only card is `"hiddenPages":[]`. This file
only seeds new cards (it is a dotfile, so `tools/ui-manifest.py` `interface_path()` never ships it).

### A4.5 `SD_Card_Template/master.css` (orphans)

1. **`:639`** delete `.nx-ic-chat { --nx-ic: url(...) }`. No page uses the class (searched
   `nx-ic-chat` in every tracked file: only this definition).
2. **`:762-779`** delete the comment `/* a page's own text button on the header (chat's Name, for one) */`,
   the `.nx-chip { ... }` rule and the `.nx-chip:hover { ... }` rule. The only user is
   `chat.html:67` (searched `nx-chip`: `chat.html:67`, `master.css:763`, `:777`). Checked kept pages:
   `menu.html`, `movies.html`, `shows.html`, `music.html`, `songs.html`, `playlist.html`,
   `queue.html`, `gallery.html`, `admin.html`, `nomad-utils.js`, `nomad-settings.js`. If the owner
   wants to keep the header chip for later, skip this step; it costs nothing at run time.

### A4.6 `SD_Card_Template/nomad-utils.js` (recommended)

After `:478` (`try { localStorage.removeItem('nomad_admin_token'); } catch (e) {}`, the existing
precedent for forgetting old keys) add:

```js
// Chat was removed: its name, phone id and unsent messages (text people typed) go too
try { ['nomad_chat_name', 'nomad_chat_cid', 'nomad_chat_outbox'].forEach(k => localStorage.removeItem(k)); } catch (e) {}
```

Root scripts are served `no-cache` (`nomadCacheFor`, `.ino` just above `serveProtectedFile`), so no
`?v=` bump is needed. Module B adds two keys to the same line.

### A4.7 Firmware: `JcorpNomadProject.ino`

1. **`:9184`** delete `    LOOP_AT(15); nomadChatTick();   // new chat messages onto the card, once a second`.
   Leave `LOOP_AT(16)` and `LOOP_AT(17)` numbered as they are (see A4.9).
2. **`:8796`** delete `  nomadChatRegister(server);`.
3. **`:6563`** delete `#include "NomadChat.h"      // the chat page's messages: ...`. Nothing after it
   relies on its includes: `<map>` is at `.ino:38`, `<vector>`/`<algorithm>` at `:240-241`,
   `esp_random()` comes from `NomadAuth.h:41`, `esp_heap_caps.h` from `.ino:16`.
4. **`:8798-8807` (`POST /api/clock`), recommended delete.** Its only caller is `chat.html:99`
   (searched `api/clock` across the repo: `chat.html`, the `.ino` and docs only). The clock still
   gets phone time from admin sign-in (`admin.js:388` sends `t`, `NomadAuth.h:636-637` takes it).
   Delete the comment line `:8798` and the `server.on("/api/clock", HTTP_POST, ...)` block
   `:8799-8807`. **Keep** `GET /api/clock` (`:8808-8814`): read-only, used as a check in
   `docs/security-fixes/6.7-reproducible-builds-and-signing-tools.md:367`. If the owner prefers to
   keep the POST (A12, Q1), change only the comment at `:8798` to
   `// a page's own time; anyone may send it, NomadClock.h decides (admin sign-in sends it too)`.
5. **`:2470-2471`** `kMenuPages`: delete `, "chat"` from the end of the array. **`:2478-2479`**
   `kMenuPageNames`: delete `, "Chat"` from the end. These two arrays are parallel and must stay in
   step. `chat` is the **last** entry (bit 12), so removing it shifts no other page's bit, and
   `NomadUsage.h` (`USAGE_PAGES` at `:25`, saved by position at `:105`, read back at `:148`) only
   loses its last slot. See A5 for the cross-guide trap.
6. **`:2531`** `{ "/workshop.html", "workshop" }, { "/chat.html", "chat" } };` becomes
   `{ "/workshop.html", "workshop" } };` (guide 08 removes workshop).
7. **`:7351`** delete `        { "chat",        "/chat.html" },` from `kPageRoutes`. After this
   `/chat` (no dot) falls through `onNotFound` to the home page (`:7449-7451`), and `/chat.html`
   gets the plain `404 File not found` (`:7411-7419` then `sendSdFile` `:6475-6478`), unless an old
   `chat.html` is still on the card (A7).
8. **`:3954-3955`** comment `// chat and the live whiteboard poll this every couple of seconds, so it has`
   becomes `// the live whiteboard polls this every couple of seconds, so it has` (guide 04 will
   reword again).
9. **New: forget the chat history once (recommended, A7).** In `setup()`, right after the clock block
   that ends at `:6850` (`}` after `Serial.printf("[Clock] ...")`), before the web server exists, add:

   ```cpp
       {
         // Chat was removed: its history (visitor names and messages, readable by anyone through
         // /.chat/log.jsonl) is deleted once. Drop this block in a later release.
         File d = SD_MMC.open("/.chat");
         if (d && d.isDirectory()) {
           std::vector<String> gone;
           for (File f = d.openNextFile(); f; f = d.openNextFile()) {
             const String n = String(f.name());
             if (!f.isDirectory()) gone.push_back("/.chat/" + n.substring(n.lastIndexOf('/') + 1));
             f.close();
           }
           d.close();
           for (const String &p : gone) SD_MMC.remove(p);
           SD_MMC.rmdir("/.chat");
           webLogf("info", "Chat was removed: its history (%u files) deleted", (unsigned)gone.size());
         } else if (d) d.close();
       }
   ```
   The file walk is the one `NomadChat.h:228-236` already used. The precedent for a one-off legacy
   delete at start-up is `/media.json` at `.ino:6341-6351`. The server is not running yet, so no
   lock is needed (the clock file read just above, `:6840-6847`, takes none either). A `.chat`
   folder holding sub-folders is left in place (`rmdir` fails); chat never made any.

### A4.8 `firmware/JcorpNomadProject/NomadClock.h` (comments only; the file stays)

- **`:1-3`** replace
  `// NomadClock.h - the time of day for the chat page, ... Only chat uses it; file dates and the rest keep the fixed date.`
  with: `// NomadClock.h - the time of day, with no clock chip and no internet. Phones know the time: admin sign-in sends its phone's. The kept admin sign-ins' 30-day and 14-day limits use it (NomadAuth.h); file dates and the rest keep the fixed date.`
- **`:13`** if the POST route is removed (A4.7 step 4), delete
  `//   POST /api/clock?t=<ms since 1970>   a page's own time (anyone; answered 204)`.
- **`:16`** `#ifndef ARDUINO_STUB   // tools/clocktest builds this on a PC`: there is no
  `tools/clocktest` in the tree (pre-existing; `ls tools`). Drop the comment, keep the `#ifndef`.

### A4.9 `firmware/JcorpNomadProject/NomadSupport.h`

- **`:36-37`** `no TV support, no archives, no chat history, no storage breakdown, no index work.`:
  delete "no chat history, " (already untrue: `nomadChatRegister` ran in safe mode too, `.ino:8796`
  is unconditional).
- **`:78-79`** `kLoopSteps[]`: keep the slot so a crash record written by the previous firmware
  (`g_runLoopAt` lives in RTC memory, `:74`, read back at `:149`) still names the right step. Change
  `"chat"` to `"chat (removed)"`, or leave the string and add the comment
  `// 15 is no longer used (Chat was removed); kept so a record from before the update reads right`.
  Do **not** renumber `LOOP_AT(16)`/`(17)`.

### A4.10 `firmware/JcorpNomadProject/NomadGuard.h` (comment)

`:172-174`:
```
// The one root folder a visitor's page makes for itself: the live whiteboard on the Games
// page keeps its layers there. Chat is written by the firmware (/api/chat), and the
// menu's old search cache is the interface's, so neither is a visitor's any more.
```
becomes `... keeps its layers there. The menu's old search cache is the interface's, not a visitor's.`
(no code change: `/.chat` is not a community path and stays admin-only through the generic rules,
proved by `guardtest.cpp:194`, `:201`, `:222`).

### A4.11 `tools/ui-removed.txt`

Append the line `/chat.html`. 1 remove of the 512 (A7).

### A4.12 `tools/guardtest/guardtest.cpp` (comment only)

`:194` `T(guest("/.chat/room.json", NV_SAVE) == NW_ADMIN);       // chat goes through /api/chat`:
change the comment to `// a leftover chat folder stays the admin's`. Keep the four `/.chat`
assertions (`:194`, `:201`, `:222`, `:341`): they prove that a visitor still can't write into an old
card's `/.chat`.

### A4.13 Words: see A9.

## A5. Shared touchpoints

| Registry | Entry | Line | Notes |
|---|---|---|---|
| `kMenuPages` (firmware page keys = bit positions) | `"chat"` | `.ino:2471` | Chat is last. **Trap for whoever edits this array for several sections at once:** `/config/usage.json` stores page counts by position (`NomadUsage.h:105`, `:148`), and `ulOff`/`dlOff`/`hiddenPages` are matched by name, so names are safe but all-time Activity counts shift onto the wrong page if a middle entry goes. Remove from the end, or accept that all-time page counts are misattributed once (or reset Usage). Guides 01, 02, 04, 05, 06, 07, 08 all sit here. |
| `kMenuPageNames` | `"Chat"` | `.ino:2479` | parallel to the above |
| `pageIndexForFile` `files[][2]` | `{ "/chat.html", "chat" }` | `.ino:2531` | shared with every section |
| `kPageRoutes` | `{ "chat", "/chat.html" }` | `.ino:7351` | shared |
| `admin.js` `UI_PAGES` | `['chat', 'Chat']` | `admin.js:1635` | shared (`DL_PAGES`, `UL_PAGES` have no chat) |
| `admin.js` `Usage.NAMES` | `chat: 'Chat'` | `admin.js:2693` | shared |
| `.system-ui.json` `hiddenPages` | `"chat"` | template line 1 | shared |
| Home **More** card | Chat tile | `menu.html:251` | More holds Archive (02), Translate (07), Cookbook (08) and Chat. When all four are gone, `#moreTile` (`:246`), `#moreList` (`:247-252`), `.home-more` CSS (`:92-98`), `updateMore`/`MORE_KEY` (`:1435-1451`) and the `nomadMenuMore.v1` key (`:262`, `:1439`) are dead. Whoever lands last removes them. |
| `kLoopSteps` | `"chat"` slot 15 | `NomadSupport.h:79` | |
| Admin "Community & sharing" card | Clear chat | `admin.html:1202` | Clear whiteboard (04) and the Watch Together switch (Module B) share it |
| `clearCommunityDir` | chat use | `admin.js:1784` | whiteboard (04) keeps it alive |
| Hidden-pages lists in docs | "Chat" | `README.md:190`, `docs/INSTALL.md:695`, `:748`, `tools/card-tools/README.md:257`, `nomad_common.py:379`, `todo.md:246`, `todo-plan.md:603`, `:606` | every guide edits the same sentences; land them once |
| Card-tools zip | `nomad_common.py`, `README.md` | | any card-tools edit means `build-zip.sh` (`check-zip.sh` fails CI otherwise); every section guide touches it |
| `tools/ui-removed.txt` | `/chat.html` | | every guide adds lines; count against 512 |
| `nomad-utils.js:477-478` | old-key cleanup line | | Module B and maybe other guides add keys |
| `NomadGuard.h:172-174`, `.ino:3954` comments | "chat and the live whiteboard" | | whiteboard is guide 04 |

## A6. Firmware impact

**Routes removed**

| Method | Path | Handler | Line |
|---|---|---|---|
| GET | `/api/chat` | lambda in `nomadChatRegister` | `NomadChat.h:322` |
| POST | `/api/chat/clear` (admin) | lambda | `NomadChat.h:344` |
| POST | `/api/chat` | lambda | `NomadChat.h:357` |
| POST | `/api/clock` (recommended, A4.7 step 4) | lambda | `.ino:8799` |
| GET | `/chat`, `/chat.html` (page routes) | `serveProtectedFile` | `.ino:7351` via the loop `:7360-7372` |

**Tasks, timers, queues:** none of its own. One `loop()` step, `nomadChatTick()` every 1 s
(`NomadChat.h:222-225`, `.ino:9184`).

**Mutex:** `g_chatLock` (`NomadChat.h:52`, created `:316`).

**Memory:**
- `g_chat`: `heap_caps_calloc(CHAT_KEEP=500, sizeof(ChatMsg), MALLOC_CAP_SPIRAM)` (`:317`). `ChatMsg`
  is 4+4 pad+8+4+4+17+17 = 64 B on the 32-bit ESP32 (72 B on a 64-bit PC; computed in the scratch
  dir), so 32,000 B of PSRAM.
- Each message's name and text are separate exact-size PSRAM allocations (`chatDup`, `:59-63`): up
  to 24 and 500 UTF-8 characters, so up to about 2.1 KB a message and about 1 MB for a full ring in
  the worst case.
- `g_chatRate`: `std::map<uint32_t, pair<uint32_t,uint8_t>>` on the internal heap, pruned past 64
  entries (`:293-305`).
- Small statics `g_chatCount`, `g_chatHead`, `g_chatSeq`, `g_chatSaved`, `g_chatEpoch`,
  `g_chatLogLines`, `g_chatClearCard` (`:46-51`).

**Card files:** writes `/.chat/log.jsonl` (append, `:258`), `/.chat/log.jsonl.tmp` (compaction,
`:272-281`), creates `/.chat` (`:257`); reads `/.chat/chat_*.json` once (`:174-201`); deletes all
files in `/.chat` on clear (`:226-241`).

**Boot-time work:** `chatLoad()` in `nomadChatRegister` (before `server.begin()`) reads the whole log
holding `sdMutex` for up to 5 s (`:203-218`). Gone after removal: a faster start on cards with a big
log.

**NVS keys:** none. **Settings keys:** none (`settings.json` untouched). **UI config:** only the
`chat` page key. **Log prefixes:** `[Chat]` (`:200`, `:217`, `:318`).

**What it calls in kept code** (all stay used elsewhere, nothing becomes dead): `sdMutex`, `SD_MMC`,
`checkAdminAuth`, `nomadClockFromPhone` (also `NomadAuth.h:637`), `nomadClockSave` (also
`.ino:8804`, `:8899`, `:9125`, `:9157`, `NomadSupport.h:234`, `NomadAuth.h:637`), `nomadNowMs`
(also `NomadAuth.h:253`, `:280`, `:321`), `g_clockQ`, `CLOCK_PHONE`, `CLOCK_AGREE_MS` (also inside
`NomadClock.h`), `Serial`, `esp_random`, `heap_caps_*`, ArduinoJson, AsyncWebServer.

**What kept code calls in it:** only `.ino:8796` and `.ino:9184`.

**Symbols defined by `NomadChat.h`** (all gone; `git grep` finds no other use of any): macros
`CHAT_KEEP`, `CHAT_PAGE`, `CHAT_NAME_MAX`, `CHAT_TEXT_MAX`, `CHAT_ID_MAX`, `CHAT_BURST`,
`CHAT_WINDOW_MS`; constants `CHAT_DIR`, `CHAT_LOG`; types `ChatMsg`, `ChatLockGuard`; globals above;
functions `chatDup`, `chatAt`, `chatFree`, `chatClean`, `chatId`, `chatPush`, `chatJsonString`,
`chatJsonMsg`, `chatTakeSd`, `chatGiveSd`, `chatLoadLine`, `chatImportOld`, `chatLoad`,
`nomadChatTick`, `chatRateOk`, `chatSend`, `nomadChatRegister`.

**The clock (README "Chat times come from the active users").** Mechanism: `NomadClock.h` ranks
sources (build date < saved `/config/clock.json` < one phone < two phones agreeing). Chat fed it
twice: `POST /api/clock` once a visit (`chat.html:96-101`) and every message's `t`
(`NomadChat.h:367-368`). **It must stay:** `NomadAuth.h` uses `nomadNowMs()` for kept sign-ins
(`:78`, `:253`, `:280`, `:321`; expiry rule `NomadAuthCore.h:39-41`) and feeds it at sign-in
(`:636-637`); `setup()` restores it (`.ino:6838-6849`); `loop()` and every restart save it
(`.ino:8899`, `:9125`, `:9157`; `NomadSupport.h:234`). After Chat goes, only admin sign-in sets it.
See A12, risk 3.

**Compile:** removing the include and the two calls leaves no dangling reference (checked every
symbol). I could not build the firmware here (no ESP32 toolchain): run `tools/build.sh` for both
boards (`s3-usba`, `s3-usbc`). UNVERIFIED.

## A7. Units and cards already in the field

| What an updated unit meets | What happens | What to do |
|---|---|---|
| `/chat.html` on the card | A signed interface update removes it if the previous release listed it (`--previous`, `.github/workflows/firmware.yml:176`) | Add `/chat.html` to `tools/ui-removed.txt` anyway: `--previous` covers only the release just before, so a card that skips one keeps the file otherwise. **1 remove** of 512. Could not check the published v1.0.0/v1.0.1 lists (no tags in this clone): UNVERIFIED that they list it, but they ship the template's root pages. |
| `/chat.html` left on a card that only took the firmware update | Still served (onNotFound `.ino:7411-7440`), no longer hideable (its `pageIndexForFile` entry is gone). It gets 404 from `/api/chat`, switches to `ChatFiles` (`chat.html:236`, `:280-286`) and tries `/mkdir` + `/save` into `/.chat`, which the guard refuses for visitors (`guardtest.cpp:194`, `:201`); polls `/listfiles` every 2.5 s. Broken but harmless. | The interface update fixes it. Nothing more. |
| `/.chat/log.jsonl` (and possibly `log.jsonl.tmp`, old `chat_*.json`) | **Personal data, publicly readable now and after removal:** `GET /.chat/log.jsonl` is served by `onNotFound` → `sendSdFile` (only `/config` is blocked, `.ino:7417`), and `/listfiles` (`handleListFiles`, `.ino:3947`) checks no sign-in. Not an interface path (`tools/ui-manifest.py` `interface_path()` takes only root files with an extension and `/assets`), so `ui-removed.txt` **cannot** name it: the build would stop with "not an interface file". | Recommended: the one-time boot delete in A4.7 step 9. Alternatives (owner, A12 Q2): tell owners in the release notes to delete `/.chat` in the admin file browser; or leave it. |
| `/.system-ui.json` with `"chat"` in `hiddenPages` | Kept as a string (`uiConfigBuild` keeps any name under 24 chars, `.ino:2569-2573`) but `pageBit("chat")` is 0, so it does nothing. The admin's next Pages save rebuilds the list from the table rows (`admin.js:1716`) and drops it. | Nothing. |
| `/config/usage.json` page counts | 13 numbers by position; the new firmware reads the first 12 (`NomadUsage.h:148`) and writes 12. Chat is last, so nothing shifts. | Nothing (but see the A5 trap). |
| `/config/clock.json` | Kept: the clock stays. | Nothing. |
| An older `admin.js` on the card | "Clear chat" gets 404 from `/api/chat/clear`, then falls back to deleting `/.chat` file by file through `/delete` (`admin.js:1782-1784`). Works. | Nothing. |
| Browsers: `localStorage` `nomad_chat_name`, `nomad_chat_cid`, `nomad_chat_outbox` (unsent text); `sessionStorage` `nomad_chat_id`, `nomadClockSent`, `nomadLoadGuard:/chat.html` | Orphaned. | A4.6 removes the `localStorage` ones on the next visit to any page. `sessionStorage` dies with the tab. |
| Menu caches `nomadMenuTiles.v1`, `nomadMenuHidden.v1` (`menu.html:261`, `:1391`, `:1412`) | May list `chat`; harmless, rewritten on the next visit. | Nothing. |
| Bookmarks `/chat`, `/chat.html` | `/chat` → home page; `/chat.html` → plain 404 once the file is gone. | Nothing (optional redirect not worth code). |
| Service workers, Cache Storage | Chat registered none. | Nothing. |

## A8. Tests

- **No suite compiles `NomadChat.h` or `NomadClock.h`** (searched `tools/` for `NomadChat`, `NomadClock`,
  `#include` lists in `tools/*/run.sh`). Nothing to delete.
- **`tools/guardtest/guardtest.cpp`** `:194`, `:201`, `:222`, `:341` use `/.chat` paths as fixtures of
  the generic guard rules. Keep them (comment change only, A4.12). Baseline run in a private copy:
  `384 passed, 0 failed`.
- **`tools/pagetest`**: `links_test.mjs` and `check_pages.py` walk the template and don't name chat.
  Ran both in a private copy with `chat.html` and `watch.html` deleted: `40 passed, 0 failed` and
  `57 passed, 0 failed`. `visitor_writes_test.mjs:55`, `:71` stub a UI config with `motd` (kept): no
  change. `admin_session_test.mjs` doesn't touch chat.
- **`tools/webtest/run.sh`** greps every header for empty route handlers: fewer headers, still passes.
- **CI** (`.github/workflows/*.yml`): no step, glob or cache names chat (searched).
- **New check worth adding** (in `tools/pagetest/check_pages.py`, which already walks every `.html`
  and `.js`): fail if any template file contains `/api/chat`, `href="/chat"` or `chat.html`. And in
  `tools/webtest/run.sh` next to the empty-handler grep: fail if any firmware source registers
  `"/api/chat`.

## A9. Documentation and strings

| Where | Now | Do |
|---|---|---|
| `README.md:85` | `- **Chat:** a simple local chat room for everyone connected.` | delete the line |
| `README.md:110` | `- **Chat times** come from the active users, ...` | delete the line |
| `README.md:190` | `(Games, Maps, Archive, Translate, Cookbook, Workshop and Chat start hidden, and so does Play on TV)` | drop "and Chat" (the other names are other guides'; end state "(Play on TV starts off)") |
| `docs/INSTALL.md:694-695` | `Games, Maps, Archive, Translate, Cookbook, Workshop and Chat start hidden` | drop Chat |
| `docs/INSTALL.md:748` | `Cookbook, Workshop and Chat start hidden on a new card` | drop Chat |
| `tools/card-tools/README.md:257` | `Games, Maps, Archive, Chat, Translate, Cookbook and Workshop` | drop Chat (zip rebuild) |
| `tools/card-tools/nomad_common.py:379` | docstring `ships Games, Maps, Archive, Chat, Translate, Cookbook and Workshop hidden` | drop Chat (zip rebuild) |
| `todo.md:246` | `Archive, Translate, Cookbook, Workshop and Chat start hidden` | drop Chat |
| `todo-plan.md:515` | `- lockout abuse, chat compaction, thermal throttling` | drop "chat compaction, " |
| `todo-plan.md:603` | `{"v":2,"hiddenPages":["cookbook","workshop","chat"],...}` | drop `"chat"` |
| `todo-plan.md:606` | `- **Keep hidden:** Cookbook (no kitchen), Workshop (3D printing) and Chat (everyone is in one room).` | drop the Chat clause |
| `docs/security-fixes/README.md:353` | `Size caps for /Translate/manifest.json and /.chat/log.jsonl. [6.2]` | drop the `/.chat/log.jsonl` half |
| `docs/security-fixes/README.md:385` | `Chat log compaction can lose history on power loss ...` | delete the item, or mark "obsolete: Chat removed" |
| `docs/security-fixes/6.2-*.md` (`:13`, `:57`, `:81-83`, `:107-108`, `:366`, `:452`, `:455`, `:466`, `:522`, `:541`, `:577`, `:601`, `:612`), `6.3-*.md` (`:77`, `:82`, `:232`, `:281`, `:516`, `:558`), `6.6-*.md:432`, `R-ui-redesign-spec.md:105`, `:307`, `README.md:65`, `:281`, `:312` | dated plans and decision logs | leave: they record what was true then. (Owner may prefer a one-line note at the top of `docs/security-fixes/README.md`: "Chat and Watch Together were removed later; references to them are historical.") |
| `docs/security-fixes/assets/nomad-ui-mockup.png` | design mockup; one panel shows a chat page (a "Send" field) | leave (history). Its "ChatGPT" string is image metadata, not the feature. |
| Code comments | `NomadClock.h:1-3`, `:13`, `:16`; `NomadGuard.h:172-174`; `NomadSupport.h:36-37`; `.ino:3954`, `:8798`; `menu.html:92`, `:1382`, `:1392`, `:1435`, `:1538-1539`; `admin.js:1754` | as in A4 |
| UI strings | "Chat" tile, "Clear chat", "Chat history cleared.", the confirm text, Activity's "Chat" | go with the code in A4 |
| `LICENSING.md`, `THIRD-PARTY-NOTICES.md`, `docs/play-on-tv.md`, `docs/building-and-verifying.md`, `brand/README.md`, `tools/release/site/*.html` | no mention (searched) | nothing |

## A10. Proof of removal

Run from the repository root. Each must print nothing, or only the listed exceptions.

```sh
# 1. no chat code, route, page, key or style left
git grep -n -E 'NomadChat|nomadChat|/api/chat|chat\.html|g_chat|CHAT_(KEEP|LOG|DIR|PAGE)|nomad_chat_|clearChatHistory|nx-ic-chat|ic-chat|nx-chip|data-bucket="Chat"' \
  -- . ':!docs/security-fixes' ':!docs/media-only-cleanup'
#    allowed: tools/ui-removed.txt:/chat.html, and nomad-utils.js (the nomad_chat_ cleanup line, A4.6)

# 2. every word "chat" left is a justified one
git grep -n -i -w -E 'chat|chats' -- . ':!docs/security-fixes' ':!docs/media-only-cleanup' ':!*.zim' ':!*.pdf' ':!*.wad'
#    allowed: translate.html:190 and :866 (guide 07's own "chat"), NomadSupport.h kLoopSteps slot 15,
#    guardtest.cpp /.chat lines and their new comment, the .ino /.chat boot cleanup (A4.7 step 9),
#    nomad-utils.js cleanup comment, tools/ui-removed.txt

# 3. the files are gone
git ls-files SD_Card_Template/chat.html firmware/JcorpNomadProject/NomadChat.h

# 4. POST /api/clock gone, GET kept (if A4.7 step 4 was done): prints exactly one line, the HTTP_GET one
git grep -n '"/api/clock"' -- firmware

# 5. the clock still has its users (must print lines in NomadAuth.h)
git grep -n -E 'nomadNowMs|nomadClockFromPhone' -- firmware/JcorpNomadProject/NomadAuth.h

# 6. the zip matches the folder
bash tools/card-tools/check-zip.sh

# 7. suites
bash tools/guardtest/run.sh && bash tools/pagetest/run.sh && bash tools/webtest/run.sh
# 8. firmware builds for both boards (tools/build.sh), then on a unit: /chat opens the home page,
#    GET /api/chat is 404, a card that had /.chat has none after the first start, the admin
#    Pages table has no Chat row, Activity has no Chat row.
```

## A11. Order of work, and what depends on other guides

1. Pages: `menu.html`, `admin.html`, `admin.js`, `master.css`, `.system-ui.json`, `nomad-utils.js`
   (A4.1 to A4.6). Then delete `chat.html`.
2. Firmware: loop tick, register, include (A4.7 steps 1-3), then step 4 (`POST /api/clock`), steps
   5-8 (page tables, comments), step 9 (boot cleanup). Then `NomadClock.h`, `NomadSupport.h`,
   `NomadGuard.h` comments. Delete `NomadChat.h`. Build both boards.
3. `tools/ui-removed.txt`, `guardtest.cpp` comment.
4. Words (A9). The hidden-pages sentences and the card-tools zip are best landed once for all
   sections (`build-zip.sh` once, after every guide's card-tools edits).

Depends on other guides only through the shared rows in A5: `kMenuPages` (coordinate the order of
removals), the More card (whoever removes the last of Archive/Translate/Cookbook/Chat removes the
More machinery), the admin "Community & sharing" card (04 removes Clear whiteboard), the zip.
Module B can be done before, after or without this module.

## A12. Risks, unknowns and questions for the owner

1. **Chat history on cards is public and stays unless something deletes it** (A7). The boot delete
   is ten lines of firmware for a removed feature; the alternative is a release note.
2. **The clock loses its frequent feed.** Visitors rarely reached chat (hidden by default), so in
   practice admin sign-in already did most of the work. With chat gone, between sign-ins the clock
   runs from the last saved time plus uptime, so it falls behind by however long the unit was off,
   and kept sign-ins' 30-day/14-day limits stretch in real time by that much. Small. If the owner
   wants it tighter, keep `POST /api/clock` and move the once-a-visit sender (`chat.html:96-101`)
   into `menu.html`.
3. **`POST /api/clock` is an unauthenticated write today.** Removing it (recommended) shrinks the
   surface: a visitor can no longer push the clock forward (which could end kept admin sign-ins
   early).
4. **`kMenuPages` is positional for Usage** (A5): coordinate with the other guides.
5. Firmware build not run here (no ESP32 toolchain): UNVERIFIED compile.
6. Whether v1.0.0/v1.0.1's signed lists include `chat.html` is UNVERIFIED (no release tags or
   manifests in this clone); `ui-removed.txt` makes it not matter.

Questions:
- **Q1.** Remove `POST /api/clock` (recommended) or keep it and move the sender to the home page?
- **Q2.** Delete `/.chat` on first start after the update (recommended), release-note it, or leave it?
- **Q3.** Delete the unused `.nx-chip` header-button style, or keep it for later?
- **Q4.** Once Chat, Watch Together and the whiteboard are gone, the admin card "Community &amp; sharing"
  holds the menu message, DLNA, Play on TV and video bookmarks. Rename it (for example "Sharing and
  TV")?

## A13. Search log (Module A)

Read in full: `NomadChat.h`, `NomadClock.h`, `chat.html`, `tools/ui-removed.txt`,
`tools/pagetest/links_test.mjs`, `tools/pagetest/run.sh`, `tools/webtest/run.sh` (head), the brief.
Read in part (the regions cited): `.ino` `:215-245`, `:850-870`, `:2450-2640`, `:3940-4010`,
`:6336-6352`, `:6460-6500`, `:6550-6570`, `:6705-6730`, `:6830-6860`, `:7330-7460`, `:7800-7840`,
`:8780-8830`, `:8885-8905`, `:9115-9200`; `NomadAuth.h` `:235-260`, `:625-645`; `NomadAuthCore.h`
`:34-42`; `NomadGuard.h` `:100-330`; `NomadSupport.h` `:30-160`; `NomadUsage.h` `:1-175`;
`admin.js` `:380-400`, `:1620-1790`, `:2310-2440`, `:2675-2710`; `admin.html` `:1150-1215`;
`menu.html` `:86-130`, `:235-262`, `:1085-1140`, `:1370-1460`, `:1525-1560`; `master.css` `:636-782`;
`nomad-utils.js` `:470-575`; `guardtest.cpp` `:185-225`, `:335-345`; `check_pages.py` `:1-80`;
`visitor_writes_test.mjs` `:40-80`; `icongen.py` `:1-60`; `NomadMain.cpp` `:70-90`; README, INSTALL,
todo, todo-plan, card-tools README, `nomad_common.py` at the cited lines; every `docs/security-fixes`
hit line.

| Pattern (case-insensitive, whole repo less this folder) | Hits | Notes |
|---|---|---|
| `chat` | 367 in 29 files | all accounted for above; `Archive/*.zim`, `Books/TheIliad.pdf`, `Games/Freedoom.wad` are binary matches (content) |
| `-w chat` (whole word) | listed in full in A10 command 2's baseline run | |
| `\.chat` | 46 in 8 files | `chat.html`, `NomadChat.h`, `admin.js`, guardtest, docs |
| `nomad_chat` | 10 in 1 file | `chat.html` only |
| `/api/chat` | | `chat.html`, `NomadChat.h`, `admin.js:1780`, `NomadGuard.h:173`, guardtest `:194`, docs |
| `/api/clock` | 6 in 4 files | `chat.html`, `.ino`, `NomadClock.h`, docs 6.7 |
| `nomadClock` | 39 in 9 files | firmware + docs; users listed in A6 |
| `nomadNowMs` | 17 in 6 files | `NomadAuth.h` users found here |
| `clocktest` | 0 tracked dirs | dead reference in `NomadClock.h:16` |
| `motd` | 26 in 9 files | separate feature, kept |
| `kMenuPages` | 7 in 3 files | `.ino`, `NomadUsage.h`, docs |
| `LOOP_AT`, `kLoopSteps` | 12 in 2 files | |
| `nx-chip`, `nx-ic-chat`, `ic-chat` | 3, 1, 3 | orphans after removal |
| `clearCommunityDir` | 3 in 1 file | shared with whiteboard |
| `unread`, `badge`, `notif`, `message`, `msg`, `room`, `social`, `people` | many | checked in kept pages: only media-session "notification" comments, Play Together rooms (04), Translate's conversation (07), the screen's people icon (unrelated) |
| `x-people`, `people_22` | 1, 5 | screen user count, unrelated |
| `Gallion`, `Voyager`, `Meshtastic`, `fake-hwclock` | | attribution comments only, no licence entries |
| `Travel-Card-Tools.zip` (`unzip -p` + grep `chat`) | 2 | README and `nomad_common.py` copies |
| `strings` on `docs/security-fixes/assets/nomad-ui-mockup.png` | 1 | "ChatGPT" metadata (dead end) |
| `.github/workflows/*` for chat / party / header names | 0 | |
| tests: `tools/**` for `chat|NomadChat|NomadClock` | guardtest only | |

---

# Module B: Watch Together (owner decision; working assumption: remove)

The code calls it "party". Everything in this module is independent of Module A.

## B1. What this feature is

**Visitor:** in Movies and Shows, the film or episode popup has a **"Watch together"** button
(`movies.html:223`, `shows.html:206`). It opens `/watch.html?host=1&path=...&title=...&cover=...`,
which starts a party at once and shows a 4-letter code. Others join at `/watch.html` with the code
(or the copied link `/watch.html?c=CODE`). The host's player drives everyone's; the host can pick a
different film or episode, or open a vote (most votes, a random draw, or two rounds). There is also
a card "Watch Together" on the Games page (`SD_Card_Template/Games/Watch Together.html`, a redirect to
`/watch.html`, pinned first by `games.html:209`). There is **no** home-screen tile or "join with a
code" entry, and nothing in the shared header (searched `menu.html`, `nomad-utils.js`, header markup
in every kept page).

**Admin:** the "Watch Together" switch in "Community & sharing" (`admin.html:1193-1196`), saved as
`watchOff` in the UI config. Off hides every `[data-watch]` element (the two buttons) and the Games
card. `watch.html` itself is not a menu page and can't be hidden (`.ino:2520-2522`).

**End to end:** `watch.html` → `POST /api/party/{create,join,sync,item,vote,pick,leave,end}` (JSON
bodies) and `GET /api/party/state` (poll every 1-2 s) → `NomadParty.h` keeps up to 4 parties of up to
10 members in PSRAM behind one mutex → nothing on the card. Video comes from the ordinary
`/media?file=` route like any film. The library comes from `NomadIndex.fetch('/Movies' | '/Shows')`.

**Player:** `watch.html` has **no player of its own**. It calls the shared `NomadPlyr.create`
(`watch.html:506-511`, from `nomad-utils.js`) on its own `<video>`, with `assets/plyr.min.js` and
`assets/plyr.css`, the same as Movies and Shows. All of those stay.

## B2. Inventory

| Path | Action | What | Evidence |
|---|---|---|---|
| `SD_Card_Template/watch.html` | DELETE | the page (766 lines, 43,191 B) | read in full |
| `firmware/JcorpNomadProject/NomadParty.h` | DELETE | 9 routes, store, mutex (508 lines, 21,317 B) | read in full |
| `SD_Card_Template/Games/Watch Together.html` | DELETE (also guide 04) | Games card redirect (434 B) | read in full |
| `SD_Card_Template/Games/Watch Together.png` | DELETE (also guide 04) | its cover (36,117 B) | `ls -la` |
| `firmware/JcorpNomadProject/JcorpNomadProject.ino` | EDIT | include `:6561`, register `:8791`, UI-config comment `:2455`, default `:2462`, `uiConfigBuild` `:2578-2579`, comment `:2521-2522`, Games exception `:2533` | read |
| `SD_Card_Template/movies.html` | EDIT | button `:223`, handler `:652-657` | read `:205-235`, `:635-670`, `:1044-1047` |
| `SD_Card_Template/shows.html` | EDIT | button `:206`, handler `:1008-1012` | read `:195-215`, `:990-1025`, `:1469-1472` |
| `SD_Card_Template/nomad-utils.js` | EDIT | `applyFeaturePolicy` `:542-555` (keep the function: bookmarks use it); optional key cleanup after `:478` | read |
| `SD_Card_Template/admin.html` | EDIT | the switch `:1193-1196` | read |
| `SD_Card_Template/admin.js` | EDIT | `uiCfg` default `:1639`, switch wiring `:1672-1680`, save payload `:1743` | read |
| `SD_Card_Template/games.html` | EDIT (only if Games stays; guide 04 deletes the file) | `BUILTIN_ORDER` `:209`, filter `:375-376` | read |
| `tools/ui-removed.txt` | EDIT | add `/watch.html` | read |
| `README.md` | EDIT | `:82` | read |
| `assets/plyr.min.js`, `assets/plyr.css`, `nomad-utils.js` (`NomadPlyr`, `NomadIndex`, `NomadImages`, `NomadRetry`), `nomad-icons.js`, `master.css`, `theme-boot.js`, `theme-manager.js`, `Logo.png`, `favicon.ico` | KEEP-SHARED | what `watch.html` loads (`:8-15`, `:133`); Movies/Shows load the same | `git grep` |
| `nomad-icons.js` `'users'` icon `:32` | KEEP-SHARED | only `watch.html` uses it (searched), but it is one entry in the shared icon set (about 150 bytes); removing it is optional | read |
| `NomadCast.h`, `NomadCastCore.h`, `assets/nomad-cast.js`, `NomadActivity.h`, `NomadUsage.h`, resume (`nomad:watch:v1`), Up next, `menu.html` | KEEP (independent) | no reference to party code (searched `party`, `together`, `watch.html`, `/api/party` in each). `nomad:watch:v1` is the **resume store**, not Watch Together: do not touch it (`movies.html:249`, `shows.html:235`, `nomad-utils.js:567`, `:654`) | read |
| `docs/security-fixes/*` hits | KEEP (history) | see B9 | read |

## B3. Whole files and folders to delete

| File | Lines / bytes | Pass D proof |
|---|---|---|
| `SD_Card_Template/watch.html` | 766 / 43,191 | Linked from `movies.html:656`, `shows.html:1011` (edited) and `Games/Watch Together.html:5-7` (deleted). Named in `.ino`? No: it is served by `onNotFound` like any file. No test names it. |
| `firmware/JcorpNomadProject/NomadParty.h` | 508 / 21,317 | Included only at `.ino:6561`; `nomadPartyRegister` called only at `.ino:8791`. No suite includes it. No other file uses any of its symbols (`VOTE_*`, `MODE_*`, `VOTE_MODES`, `Party*`, `g_party*`, `party*`: searched with `-w`). |
| `SD_Card_Template/Games/Watch Together.html` (+ `.png`) | 434 / 36,117 | Only `games.html` lists it, by file name (`:209`, `:376`), and the firmware's Games exception `.ino:2533`. Guide 04 deletes the whole `Games/` folder; do it here only if Module B lands first or Games stays. |

## B4. Edits, file by file

### B4.1 `SD_Card_Template/movies.html` (kept page: keep it working)

Current markup, `:216-228`:
```html
  <div id="modal" class="modal" onclick="if(event.target===this) closeModal();">
    <div class="modal-content" onclick="event.stopPropagation()">
      <h2 id="modalTitle"></h2>
      <div id="modalSub"></div>

      <button id="resumeButton" style="display:none">Resume</button>
      <button id="playButton">Play</button>
      <button id="togetherButton" class="secondary" data-watch>Watch together</button>
      <button id="tvButton" class="secondary" data-cast style="display:none">Play on TV</button>
      <button id="downloadButton" class="cancel" data-dl>Download</button>
      <button onclick="closeModal()" class="cancel">Cancel</button>
```
Current handler, `:652-657` (inside the function that opens the film popup, between the download
handler and the Play on TV handler):
```js
  // host a watch party of this film: the code to share comes up straight away
  document.getElementById('togetherButton').onclick = () => {
    let cover = '';
    try { cover = movie.cover ? new URL(movie.cover, location.href).searchParams.get('file') || '' : ''; } catch (e) {}
    location.href = '/watch.html?' + new URLSearchParams({ host: '1', path: movie.path, title: movie.name || '', cover });
  };
```
Do, **in one change**:
1. Delete `:652-657` (the comment and the six-line handler, through its `};`). Line `:658`
   (`// Play on TV ...`) must follow `:651` (`  };` of the download handler) directly.
2. Delete `:223` (the `togetherButton` line).

Why together: if the markup goes first, `document.getElementById('togetherButton')` is `null` and
`.onclick =` throws, so the Play on TV handler (`:659-662`), `modal.style.display = 'flex'` and
`NomadBack.open` (`:664-665`) never run and the popup never opens.

CSS: none to remove. The button has only `class="secondary"`, styled by the generic
`.modal button.secondary` (`movies.html:122`, `master.css:1361`, `:2404`, `:2416`), which Play on TV
and "Start over" also use. No rule targets `#togetherButton` or `[data-watch]` in CSS files; the only
`[data-watch]` rule is the one `nomad-utils.js:553` injects (B4.3). No `nth-child` rule counts the
popup's buttons (searched).

`NomadUI.applyFeaturePolicy();` at `:1046` **stays** (it also hides `[data-marks]`, the player's
Bookmarks button at `:237`).

### B4.2 `SD_Card_Template/shows.html` (kept page)

Markup `:200-210`:
```html
  <div id="actionModal" class="modal" role="dialog" aria-modal="true">
    <div class="modal-content" role="document">
      <h2 id="actionTitle">Play / Download</h2>
      <div id="actionSub"></div>
      <button id="resumeEpButton" style="display:none">Resume</button>
      <button id="playButton">Play</button>
      <button id="togetherButton" class="secondary" data-watch>Watch together</button>
      <button id="tvButton" class="secondary" data-cast style="display:none">Play on TV</button>
```
Handler `:1008-1012`:
```js
  // host a watch party of this episode
  document.getElementById('togetherButton').onclick = ()=>{
    const title = `${currentShow ? currentShow.name + ' · ' : ''}${ep.name || ''}`.slice(0, 70);
    location.href = '/watch.html?' + new URLSearchParams({ host: '1', path: ep.path, title, cover: (currentShow && currentShow.cover) || '' });
  };
```
Do, in one change: delete `:1008-1012`, then delete `:206`. Same reason as Movies: a leftover
handler would stop the Play on TV handler (`:1014-1017`) and `actionModal.style.display = 'flex'`
(`:1019`). CSS: generic `.modal button.secondary` (`shows.html:96`), shared. Keep
`NomadUI.applyFeaturePolicy();` at `:1471`.

### B4.3 `SD_Card_Template/nomad-utils.js`

`:542-555` now:
```js
  /* Watch Together and the video player's bookmarks can be turned off in admin (watchOff,
     marksOff). Anything marked data-watch or data-marks hides with them. */
  async applyFeaturePolicy(){
    const cfg = await this.config();
    const paint = () => {
      if (!document.body) return;
      document.body.classList.toggle('nomad-no-watch', !!cfg.watchOff);
      document.body.classList.toggle('nomad-no-marks', !!cfg.marksOff);
      if (!document.getElementById('nomad-feat-style')) {
        ...
        st.textContent = 'body.nomad-no-watch [data-watch],body.nomad-no-marks [data-marks]{display:none !important}';
```
Change to: comment `/* The video player's bookmarks can be turned off in admin (marksOff). Anything marked data-marks hides with them. */`;
delete the `nomad-no-watch` toggle line (`:548`); the style text becomes
`'body.nomad-no-marks [data-marks]{display:none !important}'`. Keep the function and its name
(called at `movies.html:1046`, `shows.html:1471`).

Optional, with A4.6 (or alone if Module A is not done), after `:478`:
`try { ['nomad_party', 'nomad_party_name'].forEach(k => localStorage.removeItem(k)); } catch (e) {}`
(keys from `watch.html:240`, `:416-417`).

### B4.4 `SD_Card_Template/admin.html`

Delete `:1193-1196`:
```html
        <div class="adm-row">
          <span title="Movies, Shows and the Games page">Watch Together</span>
          <label class="toggle-switch"><input type="checkbox" id="ui-watch" checked><span class="slider"></span></label>
        </div>
```

### B4.5 `SD_Card_Template/admin.js`

1. `:1639` `let uiCfg = { ..., motd: '', watchOff: false, marksOff: false };` → drop `watchOff: false, `.
2. `:1672-1673` comment `// Watch Together and video bookmarks: the switch shows it's on` →
   `// video bookmarks: the switch shows it's on`; the array
   `[['ui-watch', 'watchOff'], ['ui-marks', 'marksOff']]` → `[['ui-marks', 'marksOff']]` (keep the loop,
   it guards a missing element with `if (!t) return;`).
3. `:1743` `watchOff: !!uiCfg.watchOff, marksOff: !!uiCfg.marksOff });` → `marksOff: !!uiCfg.marksOff });`.

Backups (`admin.js:2321`, `:2351`) and the support file (`:2425`) carry the whole UI config as
returned by the firmware; an old backup holding `watchOff` restores fine because the firmware drops
unknown keys (B4.6).

### B4.6 Firmware: `JcorpNomadProject.ino`

1. **`:8791`** delete `  nomadPartyRegister(server);`.
2. **`:6561`** delete `#include "NomadParty.h"      // watch together: ...`. Nothing after it uses
   its includes (`ArduinoJson.h` and the web server are included by every later module; `esp_random`
   from `NomadAuth.h:41`).
3. **`:2455`** comment `// UI config (menu pages, downloads, uploads, motd, Watch Together and video bookmarks).`
   → `(menu pages, downloads, uploads, motd and video bookmarks).`
4. **`:2462`** in `UI_CONFIG_DEFAULT`, delete `\"watchOff\":false,` so the line reads
   `"{\"v\":2,\"hiddenPages\":[],\"downloadsDisabled\":false,\"uploadsDisabled\":true,"`.
5. **`:2578-2579`** comment `// Movies and Shows: hide Watch Together and the player's bookmarks` →
   `// Movies and Shows: hide the player's bookmarks`; delete `  out["watchOff"] = in["watchOff"] | false;`.
   Effect on field cards: `uiConfigBuild` keeps known keys only, so `watchOff` disappears from the RAM
   copy at the next start and from the file at the admin's next save.
6. **`:2521-2522`** comment `Readers (epub, pdf, comics) and Watch together are not pages of their own`
   → `Readers (epub, pdf, comics) are not pages of their own`.
7. **`:2533`** `if (f.startsWith("/games/") && f.endsWith(".html") && f != "/games/watch together.html") key = "games";`
   → drop `&& f != "/games/watch together.html"`. (Guide 04 removes the whole Games branch; if both
   land, theirs wins.)

### B4.7 `SD_Card_Template/games.html` (only if Games is still in the tree)

- `:209` `const BUILTIN_ORDER = ['watch together', 'toolkit', ...` → drop `'watch together', `.
- `:375-376` delete the comment and
  `if ((await NomadUI.config()).watchOff) builtins = builtins.filter(b => b.name.toLowerCase() !== 'watch together');`.
  If Games stays for a while, replace it with an unconditional filter so an old card's leftover
  `/Games/Watch Together.html` doesn't show a card that leads to a 404:
  `builtins = builtins.filter(b => b.name.toLowerCase() !== 'watch together');   // removed, old cards still have the file`.

### B4.8 `tools/ui-removed.txt`

Append `/watch.html`. 1 remove.

### B4.9 Words: see B9.

## B5. Shared touchpoints

| Registry | Entry | Line | Notes |
|---|---|---|---|
| UI config keys (firmware) | `watchOff` | `.ino:2462`, `:2579` | shared with `marksOff`, `motd`, `dlOff`, `ulOff`, `hiddenPages` |
| `NomadUI.applyFeaturePolicy` | `nomad-no-watch` / `[data-watch]` | `nomad-utils.js:542-555` | shared with bookmarks |
| Admin "Community & sharing" card | Watch Together switch | `admin.html:1193-1196` | shared with Clear chat (A), Clear whiteboard (04), DLNA, Play on TV, bookmarks, menu message |
| Movies / Shows popups | `togetherButton` | `movies.html:223`, `shows.html:206` | sits between Play and Play on TV |
| Games built-ins | `'watch together'`, `watchOff` filter, the card files | `games.html:209`, `:375-376`, `Games/Watch Together.*` | guide 04 |
| `pageIndexForFile` Games exception | `/games/watch together.html` | `.ino:2533` | guide 04 |
| `tools/ui-removed.txt` | `/watch.html` | | all guides |
| README "Together" heading | Watch Together bullet | `README.md:80-85` | the heading's other bullets (Games, Local Multiplayer, Chat) are guide 04 and Module A; when all go, delete the heading `:80` too |
| `nomad-utils.js:477-478` cleanup line | `nomad_party*` | | shared with A |

## B6. Firmware impact

**Routes removed** (all registered in `nomadPartyRegister`, `NomadParty.h:490-506`; POSTs take a
JSON body through `partyBody` `:294-300`, an empty body is answered by `nomadAnswerUnanswered`):

| Method | Path | Handler | Line |
|---|---|---|---|
| POST | `/api/party/create` | `partyCreate` | `:497` (fn `:307`) |
| POST | `/api/party/join` | `partyJoin` | `:498` (fn `:349`) |
| POST | `/api/party/sync` | `partySync` | `:499` (fn `:391`) |
| POST | `/api/party/item` | `partyItem` | `:500` (fn `:405`) |
| POST | `/api/party/vote` | `partyVote` | `:501` (fn `:419`) |
| POST | `/api/party/pick` | `partyPick` | `:502` (fn `:440`) |
| POST | `/api/party/leave` | `partyLeave` | `:503` (fn `:470`) |
| POST | `/api/party/end` | `partyEnd` | `:504` (fn `:481`) |
| GET | `/api/party/state` | `partyStateRoute` | `:505` (fn `:371`) |

**Tasks, timers, queues:** none (members and parties are reaped lazily inside requests, `partyReap`
`:146-156`).

**Mutex:** `g_partyMx` (`:78`, created `:492`), taken with a 300 ms timeout (`PartyLock`, `:80-84`).

**Memory:** `g_party = heap_caps_calloc(PARTY_MAX=4, sizeof(Party), MALLOC_CAP_SPIRAM)` (`:491`).
`sizeof(Party)` is 5,400 B (computed on a PC; the struct has no pointers and `double` is 8-aligned on
both), so about 21.6 KB of PSRAM (the header's own comment says ~18 KB). No internal-heap globals.

**Card files, NVS, settings:** none. The only persistent trace is the `watchOff` UI-config key.

**Boot-time work:** one PSRAM allocation and one mutex at route registration.

**Log lines:** `webLogf("info", "Watch together: ...")` at `:321`, `:346`, `:487`.

**Calls into kept code:** `webLogf`, `nomadAnswerUnanswered` (still used 4 times in the `.ino` and
defined in `NomadGuardWeb.h`), `millis`, `esp_random`, ArduinoJson. `NOMAD_BENCH` `benchip` test hook
(`:314-318`): the same hook stays in `.ino:4418` and `NomadAuth.h:600`. Nothing becomes dead.

**Kept code calling into it:** only `.ino:8791`.

**Symbols defined** (all gone, no other use anywhere): `NOMAD_PARTY_H`, `PARTY_MAX`, `PARTY_MEMBERS`,
`PARTY_PATH`, `PARTY_TITLE`, `PARTY_NAME`, `PARTY_RUNOFF`, `PARTY_MEMBER_TTL`, `PARTY_HOST_AWAY`,
`PARTY_IDLE`, `VOTE_NONE/OPEN/RUNOFF/DONE`, `MODE_MOST/RANDOM/RUNOFF`, `VOTE_MODES`, `PartyThing`,
`PartyMember`, `Party`, `PartyLock`, `g_party`, `g_partyMx`, `PartyBodyFn`, `PARTY_HOST_OR_FAIL`,
`partyCopy`, `partyMediaPath`, `partyThing`, `partyFind`, `partyMember`, `partyReap`, `partyId`,
`partyResetVote`, `partyTally`, `partyDecide`, `partyThingJson`, `partyStateJson`, `partySend`,
`partyErr`, `partyBody`, `partyCreate`, `partyJoin`, `partyStateRoute`, `partySync`, `partyItem`,
`partyVote`, `partyPick`, `partyLeave`, `partyEnd`, `nomadPartyRegister`.

**Independence proved:** `NomadCast*.h` (its "castWatch" middleware is about the Chromecast's
requests, not Watch Together), `NomadActivity.h`, `NomadUsage.h`, `NomadHealth.h`, the menu code and
`assets/nomad-cast.js` have no reference to `party`, `/api/party` or `watch.html` (searched). Party
viewers stream through `/media` like any phone, so Activity and Usage simply see fewer streams.

**Compile:** UNVERIFIED (no ESP32 toolchain here); run `tools/build.sh` for both boards.

## B7. Units and cards already in the field

| What | What happens | Do |
|---|---|---|
| `/watch.html` on the card | removed by the interface update | add `/watch.html` to `tools/ui-removed.txt`: **1 remove** |
| `/Games/Watch Together.html` and `.png` | content, not interface (`/Games` isn't an interface path), so updates don't touch them | guide 04's job. If Games stays: B4.7's unconditional filter |
| `watchOff` in `/.system-ui.json` | dropped from RAM at the next start (`uiConfigBuild`), from the file at the next admin save | nothing |
| Party state | PSRAM only; gone at the update's restart | nothing |
| Browsers: `localStorage` `nomad_party` (code, member id, host token), `nomad_party_name` | orphaned | optional cleanup line (B4.3) |
| Shared join links `/watch.html?c=CODE` | plain `404 File not found` | nothing |
| An older `movies.html`/`shows.html` on a card that only took the firmware | the button still shows; tapping it opens `watch.html` (if still there), whose `POST /api/party/create` gets a 404 HTML/JSON error and shows a toast | the interface update fixes it |

## B8. Tests

- No suite compiles `NomadParty.h` or loads `watch.html` (searched `tools/` and `.github/`).
- `tools/pagetest/cast_ui_test.mjs` builds its own stub popup (`:24`, `:46`) with only `tvButton`: no
  change. `games_cores_test.mjs:63` stubs `/api/ui-config` as `{}`: no change.
- `links_test.mjs`, `check_pages.py` pass with `watch.html` deleted (ran: 40 and 57 passed).
- `tools/webtest/run.sh` empty-handler grep: passes with one fewer header.
- **New checks worth adding:** in `check_pages.py`, fail if any template file contains `/api/party`,
  `watch.html` or `togetherButton`; a browser test (pagetest has Playwright) that opens the Movies and
  Shows popups and asserts that Play on TV gets its handler would have caught the ordering trap in
  B4.1/B4.2.

## B9. Documentation and strings

| Where | Now | Do |
|---|---|---|
| `README.md:82` | `- **Watch Together:** pick something as a group and everyone watches it at the same moment.` | delete the line (and the "Together" heading `:80` once 04 and A are done) |
| `docs/security-fixes/6.2-*.md:44`, `:276`, `:526`; `6.5-*.md:42`, `:117`, `:502`, `:532`; `README.md:329` | historical plans and closed items | leave (or the one-line note suggested in A9) |
| `docs/security-fixes/assets/nomad-ui-mockup.png` | a panel shows "Nothing picked yet" (the Watch Together stage) | leave (history) |
| Code comments | `.ino:2455`, `:2521-2522`, `:2578`; `nomad-utils.js:542-543`; `admin.js:1672`; `movies.html:652`, `shows.html:1008` | as in B4 |
| UI strings | "Watch together" buttons, the admin switch and its title "Movies, Shows and the Games page" | go with B4 |
| `docs/INSTALL.md`, `todo.md`, `todo-plan.md`, card-tools docs, release site | no mention (searched `watch together`, `party`, `watch.html`) | nothing |

## B10. Proof of removal

```sh
# 1. nothing left of the party code, page, buttons or setting
git grep -n -i -E 'NomadParty|nomadParty|/api/party|watch\.html|togetherButton|data-watch|nomad-no-watch|watchOff|nomad_party|watch together|watch party' \
  -- . ':!docs/security-fixes' ':!docs/media-only-cleanup'
#    allowed: tools/ui-removed.txt:/watch.html; nomad-utils.js nomad_party cleanup line;
#    games.html's unconditional filter only if Games is still there (B4.7)

# 2. the resume store is untouched (must still print movies.html, shows.html, nomad-utils.js lines)
git grep -n 'nomad:watch:v1' -- SD_Card_Template

# 3. bookmarks switch survives (must print admin.html, admin.js, nomad-utils.js, .ino lines)
git grep -n -E 'marksOff|ui-marks|data-marks' -- SD_Card_Template firmware

# 4. files gone
git ls-files SD_Card_Template/watch.html firmware/JcorpNomadProject/NomadParty.h 'SD_Card_Template/Games/Watch Together.*'

# 5. suites and builds: tools/pagetest/run.sh, tools/webtest/run.sh, tools/build.sh (both boards).
# 6. on a unit or in a browser: open a film and an episode popup: Play, Resume/Start over, Play on TV
#    (when on), Download and Cancel all work, no console error, no "Watch together" button;
#    admin card has no Watch Together switch; Video bookmarks switch still hides the Bookmarks button.
```

## B11. Order of work, what depends on other guides, and what changes if Watch Together is kept

**Order:** (1) `movies.html` and `shows.html` (handler and button in the same edit); (2)
`nomad-utils.js`, `admin.html`, `admin.js`; (3) `games.html` and the two `Games/` files if guide 04
hasn't removed them; (4) delete `watch.html`; (5) firmware edits B4.6, delete `NomadParty.h`, build;
(6) `tools/ui-removed.txt`; (7) README.

**Depends on:** guide 04 for the Games pieces (whichever lands first does them; the other skips).
Module A not at all.

**If the owner keeps Watch Together:** do none of B4 except these, which follow from other removals:
- **Games removed (guide 04):** the Games card and `games.html` go, so the only ways in are the
  Movies/Shows buttons and shared links. Change `watch.html:132`, the back link
  `<a class="nx-back" href="/games.html" aria-label="Back to Games" ...><span class="nx-back-text">Games</span></a>`,
  to `href="/menu"`, "Back to the menu", text "Menu" (as `chat.html:63` does). Consider whether joiners
  need a way in other than the link (there is no home-screen entry; owner question).
- `admin.html:1194` title "Movies, Shows and the Games page" → "Movies and Shows".
- `.ino:2533`: guide 04 removes the Games branch, so the `watch together` exception goes with it.
- README: move the Watch Together bullet out of "Together" (which empties) into **Media**.
- Keep `watchOff`, `applyFeaturePolicy`'s `data-watch` rule, `NomadParty.h`, the routes, and the
  `nomad_party` keys. Nothing in Module A touches any of these.
- Watch Together doesn't use the clock, so Module A's clock changes don't affect it.

## B12. Risks, unknowns and questions for the owner

1. **Button/handler ordering** in Movies and Shows (B4.1, B4.2): a half-done edit breaks the film and
   episode popups, including Play on TV. Highest-impact mistake in this guide.
2. The resume store is called `nomad:watch:v1`: a careless `watch` search-and-delete would break
   resume and the home screen's Continue row. Don't touch it.
3. Old cards keep `/Games/Watch Together.html` (content). Harmless once Games is gone; a dead card if
   Games stays without B4.7.
4. Compile UNVERIFIED. PSRAM figure computed on a PC (5,400 B per party), not measured on device.
- **Q5.** Keep or remove Watch Together? (The working assumption here is remove.)
- **Q6.** If kept and Games goes, should the home screen get a way to join with a code?

## B13. Search log (Module B)

Read in full: `NomadParty.h`, `watch.html`, `Games/Watch Together.html`. Read in part: `movies.html`
`:205-235`, `:635-670`, `:1044-1047`; `shows.html` `:195-215`, `:990-1025`, `:1469-1472`;
`nomad-utils.js` `:470-575`; `games.html` `:205-213`, `:360-382`; `admin.html` `:1150-1215`;
`admin.js` `:1620-1790`, `:2310-2440`; `.ino` `:2450-2640`, `:6550-6570`, `:7376-7460`, `:8780-8830`;
`tools/pagetest/cast_ui_test.mjs` (grep hits), `visitor_writes_test.mjs` `:40-80`.

| Pattern (case-insensitive) | Hits | Notes |
|---|---|---|
| `party` | 320 in 41 files | mostly "third party" in licences and vendor code; real hits: `NomadParty.h`, `watch.html`, `.ino:6561`, `:8791`, `docs/security-fixes` |
| `watch together` | 29 in 14 files | all listed |
| `watchOff` | 10 in 5 files | `.ino`, `admin.js`, `nomad-utils.js`, `games.html`, docs 6.2 |
| `watch\.html` | 12 in 4 files | `watch.html`, `movies.html`, `shows.html`, `Games/Watch Together.html` |
| `togetherButton`, `data-watch`, `nomad-no-watch` | 4, 4, 1 | |
| `nomad_party` | 6 in 2 files | `watch.html` (and its comment) |
| `/api/party` | | `NomadParty.h`, `watch.html`, docs |
| `together` | 85 in 48 files | rest are unrelated prose ("stitched together", "go together") |
| `nomad:watch` | resume store | false positive, kept |
| `vote` (`-w`) | 3 files | `watch.html`, `NomadParty.h`, a `.zim` (content) |
| `join`, `room`, `host`, `sync`, `pick`, `member` | many | checked in kept pages and headers: no party entry; "room" in `menu.html:396` is Play Together (04) |
| `benchip` | 3 files | the party copy goes, the others stay |
| `users` icon | `nomad-icons.js:32` | only `watch.html` uses it |
| `castWatch` | `NomadCast.h` | Chromecast request tracing, unrelated |
| `Gallion`, `party.js` | `NomadParty.h:2` only | attribution, no licence entry |
| tests and CI for `party`, `NomadParty`, `watch.html` | 0 | |
