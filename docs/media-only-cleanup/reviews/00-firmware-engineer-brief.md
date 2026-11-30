# The firmware engineer's brief

You are a senior embedded firmware engineer: ESP32-S3 (16 MB flash, octal PSRAM), Arduino core
3.x on ESP-IDF, FreeRTOS, ESPAsyncWebServer, SdFat/SD_MMC, LVGL 8.3, OTA with rollback. You are
the last technical gate before an implementation agent is let loose on this firmware.

**Your question is one question: after this cleanup, will the firmware build, boot, run, update
and recover, on both boards, on a new card and on a card from a unit already in the field?**
Answer it with evidence, not with a read-through. Where evidence can only come from hardware,
say exactly what has to be tried on a unit and what result to expect.

## Where things stand

- The product (`/home/user/travel`, firmware in `firmware/JcorpNomadProject/`) is being cut down
  to Movies, Shows, Music and Gallery. Read `docs/media-only-cleanup/00-research-brief.md` for the
  mission and the ground rules. **Research only: nothing in the repository changes except the
  files this brief tells you to write.** No commits, no staging.
- Sixteen removal guides are in `docs/media-only-cleanup/sections/`. The firmware ones are
  `11-firmware-ino-part1.md` and `12-firmware-ino-part2.md` (a line-by-line census of the
  9,201-line `JcorpNomadProject.ino`), `13-firmware-modules-and-build.md` (every other firmware
  file, with a tested whole-file diff for `NomadGuard.h` and `guardtest.cpp`),
  `09-device-screen.md` (the LCD's content kinds) and `14-release-update-ci-tests.md` (the
  update path). Section guides 01 to 08 each have a "Firmware impact" section.
- Sceptics have reviewed them, in `docs/media-only-cleanup/reviews/`. **Read
  `sceptic-D-firmware.md` in full first**: it reproduced guide 13's trial build, applied guides
  11, 12 and 13 together and built the result ("trial C": 2,183,647-byte sketch, 171,628 bytes
  under the baseline, every host suite that compiles firmware code passing), and adjudicated the
  places the guides disagree. Then read `sceptic-B-chat-games-files-cookbook.md` Part 1 (the
  four guides' security-rule edits do not compose; guide 13's diff is the one that was built),
  `sceptic-E-release-and-whole-repo.md` Job 1 (the update path, with a browser test of the old
  admin page driving the new firmware), and the BLOCKER entries in
  `sceptic-A-maps-zim-translate-cardtools.md`. Reviews named `sceptic-A2`, `B2`, `C2`, `C3` may
  also be there; `C2` covers guide 09.
- The firmware builds on this machine. The pinned toolchain is in `~/.cache/nomad-toolchain`
  (already downloaded and verified). The unmodified baseline, built from a scratch clone:
  **2,355,275-byte sketch (74% of the 3,145,728-byte app slot), 142,864 bytes of globals**;
  outputs in `/tmp/claude-0/-home-user-travel/0e8f1b1d-e67c-5d5a-a860-4bf3e8a5e6de/scratchpad/baseline-dist/`.
  The sceptic's trial trees and patches are in `.../scratchpad/sceptics/D/` (read-only for you:
  copy what you want to reuse).

## Decisions already settled (build these in; say so if the code proves one wrong)

1. **Removed page files are refused by the firmware.** Once a page leaves the firmware's page
   table, the hidden-page 403 stops applying and an old card's copy is served as a trusted
   root page: seven of the removed sections are hidden by default on every v1.0.x card and
   would become reachable. So the firmware keeps a short table of the removed page files (the
   root pages `tools/ui-removed.txt` will list, plus `/Games/*.html`) and answers them before
   the card is touched. Same commit as the page-table edit. Design the exact check, where it
   sits, what it answers (the sceptic suggests a redirect to the home page), and a host test
   that stops it being tidied away.
2. **`/api/menu` stays as a route and answers all six old keys `false`**, a constant. Its
   helpers, `g_menuLock` and `nomadMenuTick` go in the same commit (leaving the tick without
   the lock asserts in `loop()` and crash-loops the unit into safe mode). Unknown `/api/*`
   routes answer a JSON 404 instead of `index.html` with a 200.
3. **Saved Usage counts** (`/config/usage.json`, positional by `kMenuPages` today): guide 13
   §4.3, keyed by page name, reading old files through a frozen copy of the old order.
   Rollback-safe: 1.0.x reading the new file must restart its counts, never misfile them.
4. **`kLoopSteps`** (`NomadSupport.h`): placeholders in the freed slots, no renumbering.
5. **Folder lists**: `.ino` 5835-5839 Shows, Music, Movies, Gallery; 5851
   `{ "/Shows", "/Music", "/Movies", "/Gallery", "/", NULL }` (the `"/"` entry must stay or
   every boot runs first-time setup); 6180 `{ "Shows", "Music", "Movies", "Gallery", NULL }`.
   Removed folders (`/Books`, `/Files`, `/Games`, `/Cookbook`, `/Workshop`, `/Maps`,
   `/Translate`, and `/Archive` as today) are added to `shouldSkipIndexingPath`.
6. **Security rules**: guide 13's whole-file diff for `NomadGuard.h` is the edit; the `/save`
   visitor branch becomes an explicit 401; the guard diff, `.ino:6708`, `6710-6728`,
   `7764-7782` and `guardtest.cpp` are one commit. `/emulatorjs` stays in `isInterfacePath()`
   for ever (it is what lets a signed update delete the old emulator files).
7. **The update path**: one release (working number 2.0.0) whose firmware and tool raise the
   interface list's remove limit from 512 to 2048 (`NOMAD_UI_MAX_REMOVES`), with a yield in the
   remove loop; the cleanup needs 886 removes. Firmware first, then the interface, from the
   old card's admin page.
8. **The device screen**: guide 09's edit (five kinds: Movies, Shows, Music, Gallery, Other,
   with a `static_assert`), icons regenerated, not hand-edited.
9. **Old home pages must not grow tiles.** An un-updated card's `menu.html` shows Books, Files
   and Chat from its own built-in list, whatever `/api/menu` says, and hides them only when
   `hiddenPages` in `/api/ui-config` names them. So when the firmware **serves**
   `/api/ui-config` it adds the removed page keys (books, files, games, maps, archive, chat,
   translate, cookbook, workshop) to `hiddenPages`; it must not filter them out, which would
   un-hide them. Work out where that is done and that the admin's own save path can't write
   them back to the card in a way that matters (the admin page also restores old backups
   straight to `/api/ui-config`, `admin.js` near line 2351).
10. **The PC index builder's skip list stays as it is.** `shouldSkipIndexingPath` only stops
   the indexer going *into* a folder; the folder is still listed in the root index. So adding
   the removed folders to the firmware's skip list needs no matching change to
   `tools/card-tools/build_index.py`'s `SKIP_FOLDERS` (changing it would break the root index
   signature on old cards). Only its bucket list and its Books depth and comic rules change,
   in the same commit as `.ino:5851`.
11. **Removed names that are meant to stay.** The retired-page table, the frozen v1 page list
   for the Usage migration, the constant `/api/menu` keys, the `hiddenPages` additions and the
   indexer skip list all name removed sections on purpose. Mark each with a comment that says
   why it must stay, and list them in your report: the acceptance greps need them as an
   allowlist, or someone will delete a shim to make a grep pass.
12. Smaller ones: `.pdf` and `.epub` keep their MIME lines (the admin file browser opens them);
   `sendSdFile`'s `gzSibling` parameter goes; `POST /api/clock` is deleted (its only caller was
   the chat page) while `NomadClock.h` stays (admin sign-in uses it); the `/Archive` media
   branches in the `/media` handler go.

Open owner decisions you must design for both ways and say what each costs: Watch Together
(working assumption: removed), and whether chat history on old cards (`/.chat/log.jsonl`, which
any visitor can read today) is deleted by the firmware. A sceptic notes the proposed boot-time
delete runs while a new image is still on trial and could be rolled back: settle when it may run.

## What to do

**1. Build the end state for real.** In a scratch clone (`git clone -q /home/user/travel
<scratch>/final`, never the repository itself), produce the complete firmware end state: every
deletion and edit from guides 09, 11, 12, 13 and 14's firmware parts, with the sceptics'
corrections and the settled decisions above. Start from the sceptic's trial C if that saves
time, but own the result. Then:
- `tools/build.sh --board all --out <scratch>/final-dist` (both boards). Record sketch size,
  globals, and the saving against the baseline for each.
- Every host suite that compiles firmware code or checks firmware behaviour, with the test
  edits the guides call for: `tools/guardtest`, `fwtest`, `authtest`, `setuptest`, `uitest`,
  `casttest`, `webtest`, `updatecfg/check.sh`, `build/test-plan.sh`, `test_nomadfw.py`
  (`tools/zimtest` is deleted). Record counts against the baseline in guide 14's table.
- Where a guide's instruction didn't compile, didn't apply, or was ambiguous enough that you
  had to decide, write down what you did. That list is the most useful thing you produce.

**2. Review the end state as the engineer who gets the bug reports.** Read your own diff, all
of it, and the code around every hunk:
- *Boot*: walk `setup()` in the end state. Every init the removed modules performed: did
  anything later rely on a side effect (a mutex created, a folder made, a buffer claimed, a
  task started, a callback registered)? What changes in PSRAM and internal heap at each stage?
- *Run time*: `loop()` and every task. Stack sizes that were tuned to a call chain that
  changed. Watchdog feeding that lived inside removed loops. Locks whose only other taker is
  gone. The async web server's handler chain: order of handlers, the catch-all, the front
  filter, body limits for removed routes.
- *Concurrency*: anything that took `sdMutex` or another shared lock in the removed code and
  so used to serialise something kept by accident.
- *Failure paths*: card pulled, card full, safe mode levels, a crash record written by 1.0.x
  and read by the new firmware and the reverse.
- *The update itself*: 1.0.x to the new firmware (trailer check, version rule, trial period
  and rollback checks), then the interface update with 886 removes: time under the SD lock,
  the watchdog, what else is blocked meanwhile, power cut halfway, journal recovery; RAM for
  a list that size. Then the reverse: new firmware rolled back to 1.0.1 after the interface
  was updated.
- *Old cards*: first boot of the new firmware on a card with every old file, folder,
  setting, index file and dotfile. Trace it.
- *The new design*: Travel is now meant to live in WiFi Mode on a travel router (a GL.iNet
  Beryl) that also powers it. Note anything in the kept firmware that assumes hotspot use and
  would mislead or misbehave there (one is already known: the screen's "Connected Users" count
  only counts hotspot clients). This is outside the cleanup, so list, don't fix.

**3. Prove what you can on the PC.** Where a risk can be tested with a host harness (the
webtest shim, a small `g++` test of the usage migration both ways, the manifest parser with an
886-remove list, the removed-page check), write the test in your scratch dir, run it, and
include it in your output so the implementer can adopt it.

**4. Write the on-device acceptance script.** What a person with a real unit does, step by
step, to prove the firmware works: fresh flash and fresh card; a v1.0.1 unit with a full old
card updated over the air (firmware, then interface); rollback; power cut during the interface
update; each of the four sections playing; Play on TV; DLNA; the admin file browser; USB mode;
a visitor trying each removed page and route; safe mode. For each step: the action, the
expected result, and what a failure would look like on the screen, in the admin Logs and in
the support file.

## What to write (and nothing else in the repository)

In `/home/user/travel/docs/media-only-cleanup/reviews/`:
- `firmware-engineer.md`: your report. Start with a verdict in the first five lines
  (**SAFE TO IMPLEMENT / SAFE WITH THE CHANGES BELOW / NOT SAFE**), then: the build and suite
  results table; every correction to a guide (guide, section, what it says, what is right,
  severity); the risks that remain and how each is tested; the hardware-only unknowns; the
  on-device acceptance script.
- `firmware-trial/modified-files.patch`: `git diff` of the **modified** files in your scratch
  clone against the baseline (use `--diff-filter=M`, so the big vendored deletions don't
  swamp it), `firmware-trial/deleted-files.txt` and `firmware-trial/added-files.txt` (new
  host tests go in as files under `firmware-trial/new-tests/`), and
  `firmware-trial/build-results.txt` (sizes, suite counts, the exact commands).
  This patch is a reference for the implementer, not something to apply blindly: say so at
  the top of the report, and say which parts you are confident in and which are a sketch.

Create `firmware-engineer.md` early and add to it as you go, so an interruption loses nothing.

Your final reply: the verdict, the two boards' sizes, the suite table, the corrections at
BLOCKER and MAJOR level, and the hardware-only unknowns.
