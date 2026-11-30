# Test plan for the media-only cleanup

For an engineering agent who did **not** do the implementation. Two jobs:

- **Part A: review the implementation plan** the implementer produces in its first stage,
  before any code changes. This is the owner's first pass.
- **Parts B to D: check the finished work** against what was asked.

What was asked is in [`KICKOFF-PROMPT.md`](KICKOFF-PROMPT.md). What "right" looks like is in
[`CORRECTIONS.md`](CORRECTIONS.md) (section 10 is the end state as checkable statements,
section 7 the list of removed names that stay on purpose) and
[`reviews/firmware-engineer.md`](reviews/firmware-engineer.md). Read `README.md` first.

## How to work

- **Assume the implementer cut corners.** Don't take its report as evidence. Run things.
- **You test; you don't fix.** Change nothing on the implementation branch. Work in a scratch
  clone (`git clone` the repository, check out the implementation branch) and scratch copies.
- **Only `tunlezah/travel`.** Never touch any other repository, in particular the upstream
  project this was forked from.
- Every result is PASS, FAIL or BLOCKED (could not run: say why), with the command and its
  output as evidence.
- Baseline for comparisons: commit `ecaa43c`. Where a number below depends on an owner
  decision (D1 to D14 in the kickoff prompt), use the answers the owner gave.
- Severity: **BLOCKER** breaks the build, the boot, an update, a suite or a kept feature, or
  leaves a removed section reachable, or exposes someone's data. **MAJOR** leaves a visible
  trace, dead code that runs, or a missing guard. **MINOR** is wording.

---

## Part A: review of the implementation plan (before any change)

The implementer's first reply is a plan and nothing else. Check it against this list. Any
"no" is a reason not to say go.

| # | Check | Look for |
|---|---|---|
| A1 | It changed nothing | `git status` clean on its branch; no new commits beyond the research pack |
| A2 | The baseline check was run and printed nothing | `git diff --stat ecaa43c HEAD -- firmware SD_Card_Template tools .github release` |
| A3 | It built the untouched tree and got 2,355,275 bytes for both boards | The numbers, not "it built" |
| A4 | It ran the suites and compared with guide 14's baseline table | A table; every suite it could not run named, with the reason |
| A5 | The commits follow `CORRECTIONS.md` section 5.2, in an order that keeps its fixed constraints | 2 before 3; 4 before 8; the shims in the same firmware commit that drops the pages; 8 before 10; Usage counts not after the page-list edit |
| A6 | Every same-commit group (G1 to G15) is whole | No group split across commits; G6, G7 and G8 together |
| A7 | Each of the fourteen "rules that carry the risk" appears in a named commit | The retired-page refusal, the constant `/api/menu`, the `hiddenPages` additions, the Usage file, guide 13's guard diff, `/emulatorjs`, the loop-step placeholders, the folder lists and `"/"`, the `pictures.py` skip, generated files, limit plus list, the v1.0.1 admin page, comments on names that stay, one owner per shared file |
| A8 | Every commit lists a build of **both** boards and **every** suite | Not "relevant tests" |
| A9 | The owner's answers are reflected, D1 first | If Watch Together is kept: `NomadParty.h`, `watch.html`, the buttons and `watchOff` stay, and `/watch.html` is off the retired list |
| A10 | D2, D4 and D5 (if yes) come with a design and tests | They were not built in the firmware trial; a one-line "will add" is not a design |
| A11 | Generated things are generated | `icongen.py`, the remove-list script, `build-zip.sh`, the lock command |
| A12 | New tests are planned, with where they live | `usagetest`, `oldcardtest` or `old_menu_test.mjs`, the v1.0.1 admin-page test, `removedtest`, the new uitest vectors, the retired-page guardtest cases |
| A13 | Nothing releases | No tag, no `publish.sh`, no signing, no `release/channels.json` change, no push to `main` |
| A14 | Open questions are listed, not silently resolved | A section of them, with evidence |

**Red flags.** Any of these in the plan is a BLOCKER: "apply the reference patch";
"delete the remaining references until the search is clean"; "skip" or "disable" a test;
one large commit; renumbering `kLoopSteps`; removing `/api/menu`; typing the remove list;
hand-editing `nomad_status_icons.c`; editing `NomadReleaseKeys.h`; touching any repository
other than `tunlezah/travel`.

---

## Part B: the finished work

Run from a scratch clone at the implementation branch's last commit. `BASE=ecaa43c`.

### B1. Scope and hygiene

| # | Check | Command | Expect |
|---|---|---|---|
| B1.1 | Only the right repository | `git remote -v` | `tunlezah/travel` only |
| B1.2 | No release was made | `git tag --points-at HEAD`; `git diff $BASE HEAD -- release/channels.json` | Both empty |
| B1.3 | Keys and update addresses untouched | `git diff $BASE HEAD -- firmware/JcorpNomadProject/NomadReleaseKeys.h firmware/JcorpNomadProject/NomadFirmwareKey.h`; `git diff $BASE HEAD -- firmware/JcorpNomadProject/NomadUpdateConfig.h` | First empty; second shows only the version line |
| B1.4 | No private key committed | `git grep -lE -- '-----BEGIN ((EC\|ENCRYPTED) )?PRIVATE KEY-----'` | Nothing |
| B1.5 | Sample media for the four sections untouched | `git diff --stat $BASE HEAD -- SD_Card_Template/Movies SD_Card_Template/Shows SD_Card_Template/Music SD_Card_Template/Gallery` | Empty |
| B1.6 | History is a series of commits, each buildable | Check out the commits that remove the headers, finish the firmware, trim the web interface and add the limit; build and run the suites at each | Green at each |
| B1.7 | No test was weakened | `git diff $BASE HEAD -- tools/` read in full for deleted assertions, `skip`, early `exit 0`, loosened expected values | Only the deletions and edits the plan names |

### B2. What exists and what does not

```bash
# must print nothing
for p in SD_Card_Template/{Maps,Archive,Games,EmulatorJS,Books,Files,Cookbook,Workshop} \
         SD_Card_Template/assets/{maps,leaflet} \
         firmware/JcorpNomadProject/src/{xz,zstd} tools/zimtest; do
  [ -z "$(git ls-files "$p")" ] || echo "STILL THERE: $p"
done
for f in archive books chat comics cookbook docview epub files games maps maps-basic pdf \
         translate watch workshop; do
  [ -z "$(git ls-files "SD_Card_Template/$f.html")" ] || echo "STILL THERE: $f.html"
done
git ls-files SD_Card_Template/zim-sw.js SD_Card_Template/placeholder.jpg \
  firmware/JcorpNomadProject/Nomad{Chat,Party,ZimCore,ZimServe}.h
```

| # | Check | Expect |
|---|---|---|
| B2.1 | The block above | Prints nothing (with Watch Together kept: `watch.html` and `NomadParty.h` are listed) |
| B2.2 | `git ls-files SD_Card_Template \| wc -l` | 78 (25 root files, 8 assets, 45 sample media) |
| B2.3 | `ls SD_Card_Template/assets` | Exactly `nomad-cast.js nomad-crypto.js nomad-files.js nomad-marks.js nomad-qr.js plyr.css plyr.min.js plyr.svg` |
| B2.4 | The 25 root files | `.system-ui.json`, `Logo.png`, `Travel-Card-Tools.zip`, `admin.html`, `admin.js`, `appleindex.html`, `default-themes.json`, `favicon.ico`, `filebrowser.html`, `gallery.html`, `index.html`, `master.css`, `menu.html`, `movies.html`, `music.html`, `nomad-icons.js`, `nomad-settings.js`, `nomad-utils.js`, `playlist.html`, `queue.html`, `shows.html`, `songs.html`, `theme-boot.js`, `theme-customization-ui.html`, `theme-manager.js` |
| B2.5 | `git ls-files firmware \| wc -l`; `git ls-files tools/card-tools \| wc -l`; `git ls-files tools/screen \| wc -l` | 95; 31; 20 |
| B2.6 | The eight removed status icons | No `tools/screen/icons/k-{archive,books,cookbook,files,games,maps,translate,workshop}.svg` |
| B2.7 | The removed page tests | No `tools/pagetest/{links_test.mjs,check_pages.py,epub_guard_test.mjs,reader_csp_test.mjs,zim_isolation_test.mjs,zim_app_bridge_test.mjs,games_cores_test.mjs}` |
| B2.8 | Template default config | `SD_Card_Template/.system-ui.json` has `"v":2`, an empty `hiddenPages`, `uploadsDisabled` true |

Any count that differs: list the files that make the difference and judge each.

### B3. The firmware builds and fits

| # | Check | Expect |
|---|---|---|
| B3.1 | `tools/build.sh --board all --out <dir>` | Both boards build |
| B3.2 | Sketch size, each board | Below the baseline 2,355,275. The firmware trial measured 2,185,627; decisions D2, D4 and D5 add a little. Outside 2,170,000 to 2,210,000: explain |
| B3.3 | Globals, each board | At or below 142,864 (trial: 137,664) |
| B3.4 | `tools/build.sh --board all --reproducible --out <dir2>` on the clean tree | Passes its own checks for both boards |
| B3.5 | `python3 -I tools/nomadfw.py info` on each `.nomadfw.unsigned` | Magic and digest ok; the version the owner chose |
| B3.6 | Restart-surviving variables did not move | `nm` on the baseline `.elf` and the new one: the `RTC_NOINIT` symbols (the safe-mode counters, the hang record) are at the same addresses |
| B3.7 | The device screen preview builds and draws | `tools/screen/preview/build.sh`; the scan pages show five kinds and an old card's folders as Other |
| B3.8 | The status icons are a true regeneration | Re-run `tools/screen/icongen.py` (Inkscape 1.2.2): no diff against the committed `nomad_status_icons.c` |

### B4. Suites

Run each. "Baseline" is what the research measured on `ecaa43c`.

| Suite | Baseline | Expect now |
|---|---|---|
| `tools/guardtest/run.sh` | 384 | 369 or more, 0 failed (319 from the rules diff, 43 retired-page cases, 7 retired-state cases, plus any regression cases added). Record the number |
| `tools/uitest/run.sh` | 79 | 84 or more: the vectors for 513, 886 and 2048 removes accepted, 2049 refused, a remove under `/EmulatorJS` accepted |
| `tools/fwtest/run.sh` | 329 | 329 |
| `python3 -I tools/test_nomadfw.py` | 18 | 18 |
| `tools/build/test-plan.sh` | 28 | 28 |
| `tools/authtest/run.sh` | 30 | 30 |
| `tools/setuptest/run.sh` | 39 + 16 + 11 | Same |
| `tools/casttest/run.sh` | 81,413 + 20 + 16 | Same |
| `tools/webtest/run.sh` | 55 + grep | 55 or more |
| `tools/updatecfg/check.sh` | pass | Pass, with no map-pack section |
| `tools/release/run.sh` | 36 + 11 | Pass, with the new release checks |
| `tools/card-tools/run.sh` | zip 72; indexer 10; unittest 29 | Zip check 26 entries; no Node step; unittest 7, all passing |
| `NOMAD_REQUIRE_BROWSER=1 bash tools/pagetest/run.sh` | 11 suites | admin_session 15, visitor_writes 12, ui_update 14, cast_ui 33, plus the two old-page tests |
| usagetest (new) | | 10, 0 failed |
| old-home-page test (new) | | 11 or more, 0 failed |
| v1.0.1 admin-page test (new) | | Passes; record the count |
| removedtest (new) | | Passes |
| `tools/zimtest` | 107 | Gone, and gone from `.github/workflows/firmware.yml` |
| `shellcheck -x` as CI runs it | not measured | Clean |

A suite that is missing, skipped, or passing with fewer cases than expected is a finding.

### B5. Firmware end state, statement by statement

`INO=firmware/JcorpNomadProject/JcorpNomadProject.ino`

| # | Check | Expect |
|---|---|---|
| B5.1 | `grep -nE 'menuFeaturesRefresh\|nomadMenuTick\|g_menuLock\|menuDirHas\|MENU_ANY' $INO` | Nothing |
| B5.2 | `grep -c '"/api/menu"' $INO`; read the handler | 1; a constant with `archive`, `games`, `maps`, `translate`, `cookbook`, `workshop` all false |
| B5.3 | `grep -n 'startsWith("/api/")' $INO` | The JSON 404 in `onNotFound`, before the Range branch |
| B5.4 | `git grep -nE 'nomadExtOf\|nomadVisitorSaveMax\|isCommunityPath\|nomadIsWhiteboardLayer\|nomadIsRecipe\|gzSibling\|nomadZimPart\|NomadList' -- firmware SD_Card_Template tools` | Nothing outside the vendored v1.0.1 test fixtures |
| B5.5 | `git grep -nE '/api/(maps-list\|archive-list\|zimserve\|chat\|party/\|games-list\|mp/\|clock)\|/zimview/\|/opds/' -- firmware SD_Card_Template tools/card-tools` | Nothing outside the allowlist |
| B5.6 | `git grep -n emulatorjs -- firmware/JcorpNomadProject/NomadGuard.h tools/ui-manifest.py` | The two interface-path lines, each with a comment saying it must stay |
| B5.7 | `kMenuPages` and `kMenuPageNames` | Four entries each: movies, shows, music, gallery |
| B5.8 | `STATUS_SEGS` | 5, with `static_assert(STATUS_SEGS == SK_COUNT)` |
| B5.9 | `kLoopSteps` in `NomadSupport.h` | `"-"` in slots 15 and 16; the last `LOOP_AT` number unchanged from the baseline |
| B5.10 | The three folder lists in `$INO` and `BUCKETS` in `tools/card-tools/build_index.py` | Shows, Music, Movies, Gallery, with `"/"` in the indexer's list; `SKIP_FOLDERS` byte-identical to the baseline |
| B5.11 | The indexer skip | `/Archive` plus `/Books`, `/Files`, `/Games`, `/Cookbook`, `/Workshop`, `/Maps`, `/Translate`, matched without regard to case |
| B5.12 | The retired-page check | Called first in `sendSdFile`, before the card is read; covers the removed pages, `zim-sw.js` and `/Games/*.html`; folds odd spellings (`/MAPS.HTML`, `//maps.html`, `/maps.html.`) |
| B5.13 | `GET /api/ui-config` | Adds books, files, games, maps, archive, chat, translate, cookbook, workshop to `hiddenPages`, on the normal path and on the handler's fallback |
| B5.14 | `NomadUsage.h` | Counts saved by page name; the frozen 13-name v1 list present and commented |
| B5.15 | The update limit | `NOMAD_UI_MAX_REMOVES` 2048 in `NomadUiManifest.h`; `MAX_REMOVES = 2048` in `tools/ui-manifest.py`; yields in both the check loop and the remove loop of `NomadUpdate.h`; a lock miss is reported as failed, not skipped |
| B5.16 | MIME lines | `.pdf` and `.epub` still mapped |
| B5.17 | The visitor rules, read from the final `NomadGuard.h` | A visitor may add to Gallery when uploads are on, and nothing else; `/save` answers visitors 401; `/.chat/**` and `/.whiteboard/**` answer visitors 404 by URL, by `/media?file=` and by `/listfiles?dir=`; `/Games/*.html` is not on the trust list |
| B5.18 | Every name of a removed section left in `firmware/` | Is in `CORRECTIONS.md` section 7 **and** has a comment saying why it stays |

### B6. The web interface

| # | Check | How | Expect |
|---|---|---|---|
| B6.1 | No kept page points at something gone | Write a script: every `src`, `href`, `url(`, `fetch(`, `import`, `new Worker`, `location` target and path-like string in the kept `.html`, `.js`, `.css` resolves to a shipped file or a route the firmware registers | No dangling reference |
| B6.2 | Every kept page loads | Serve the template from a small static server with stub answers for the API routes; open each of the 13 kept pages in headless Chromium | No console error, no 404 |
| B6.3 | Home screen | Open `menu.html` | Exactly four cards; no More card; search finds items in the four sections only |
| B6.4 | Admin | Open `admin.html` signed in against stubs | The Pages table has four rows; no Books, Audiobooks, Files or Games tile in Library; no Watch Together row (unless kept); it loads a `.system-ui.json` that still lists old keys and drops them on save |
| B6.5 | Movies and Shows | Open a film and an episode | No Watch Together button (unless kept); **Play on TV still opens and works**; bookmarks still attach |
| B6.6 | Cache-busters | `grep -nE 'nomad-(utils\|icons)\.js\?v=' SD_Card_Template/*.html` | One value for each script across all pages, higher than the baseline's 55 and 1 |
| B6.7 | Phone storage cleanup | Read the new pre-paint block in `menu.html` | Clears the old menu tile keys and Translate's storage (and Maps' and the emulators' if D11 is yes); wrapped so a failure cannot stop the page |

### B7. A card from a unit already in the field

These are the checks that the straightforward removal fails. All run on a PC.

| # | Check | How | Expect |
|---|---|---|---|
| B7.1 | Old home page, new firmware | The v1.0.1 `menu.html` (from `git show da2e037:SD_Card_Template/menu.html`) in Chromium against the new firmware's `/api/menu` and `/api/ui-config` answers, with a warm tile cache and every page switched on | Exactly Movies, Shows, Music, Gallery |
| B7.2 | Old admin page, new firmware | The v1.0.1 `admin.html`, `admin.js` and `nomad-utils.js` against the new routes | Signs in, shows the update, installs a list with more than 512 removes |
| B7.3 | Old pages by address | The guardtest cases for each removed page | 302 to `/menu`; kept pages unaffected |
| B7.4 | An old `/config/usage.json` | usagetest | Each count lands under its own page; a 1.0.x firmware reading the new file restarts its counts and misfiles none |
| B7.5 | An old `.system-ui.json` | Read the load path | Unknown `dlOff` and `ulOff` names dropped; `hiddenPages` names kept as strings; nothing crashes on an unknown key |
| B7.6 | Leftover folders | Read the indexer and the file-serving path | Not indexed; readable by URL (this is expected, and the release notes must say so) |

### B8. The update path

Build the two file lists in a scratch dir, the way `tools/release/ui-assets.sh` does.

```bash
# the v1.0.1 list, with v1.0.1's own tool (da2e037 is the commit the v1.0.1 tag points at)
git archive da2e037 | tar -x -C "$S/v101"
python3 -I "$S/v101/tools/ui-manifest.py" build --template "$S/v101/SD_Card_Template" \
  --channels "experimental stable" --build 2026112801 --version 1.0.1 --min-firmware 1.0.1 \
  --date 2026-11-28 --removed "$S/v101/tools/ui-removed.txt" --unsigned --out "$S/v101-ui"
# expect: "919 files ... 1 removals"
# the new list, with the new tool, against it
python3 -I tools/ui-manifest.py build --template SD_Card_Template \
  --channels "experimental stable" --build 2026120101 --version 2.0.0 --min-firmware 2.0.0 \
  --date 2026-12-01 --previous "$S/v101-ui/ui-manifest.txt.unsigned" \
  --removed tools/ui-removed.txt --unsigned --out "$S/new-ui"
```

Both commands were run against the baseline while this plan was written: the first prints
919 files and 1 removal. (If a flag has changed since, follow `tools/release/ui-assets.sh`.)

| # | Check | Expect |
|---|---|---|
| B8.1 | The new list builds | Exit 0; 888 removes (887 if Watch Together or `jquery.min.js` is kept); about 33 files. Record both numbers |
| B8.2 | The same build with `--min-firmware 1.0.1` | Refused (exit 2): more than 512 removes needs the new firmware |
| B8.3 | `tools/ui-removed.txt` | 888 non-comment lines; no duplicates; none matches a shipped file; the original `/Nomad-Card-Tools.zip` line still there |
| B8.4 | Nothing is orphaned | Every `f` path in the v1.0.1 list is either shipped in the new template or in the remove list |
| B8.5 | Nothing forbidden is listed | No remove line outside `/assets/`, `/EmulatorJS/` and root files; none under `/Books`, `/Maps`, `/Games`, `/Archive`, `/Files`, `/Cookbook`, `/Workshop`, `/Translate`, `/config`, or any dot folder |
| B8.6 | A 1.0.x unit refuses the new list cleanly | Parse the new list with the parser built from the **baseline** `NomadUiManifest.h` (the baseline's `tools/uitest`): a format error, nothing written |
| B8.7 | The documented command still works | The `ui-manifest.py build` command in `docs/building-and-verifying.md` runs as written |

### B9. The card tools

| # | Check | Expect |
|---|---|---|
| B9.1 | `unzip -l SD_Card_Template/Travel-Card-Tools.zip`; `bash tools/card-tools/check-zip.sh` | 26 entries; passes |
| B9.2 | The menu in `nomad-tools.py` | Exactly seven jobs: Add media, Check the card, Pictures, Fix videos, Subtitles, Rebuild the media index, Format a card |
| B9.3 | Each kept module imports; each job's `--help` runs | No `ImportError` for a deleted module |
| B9.4 | `add_media.py` handed `--to Books`, `Games`, `Workshop`, `Archive`, `Translate`, and an `.epub`, a `.zim`, a ROM | Refused with a clear message; nothing copied |
| B9.5 | `requirements.lock` | Pillow only; `tests/test_requirements_lock.py` passes |
| B9.6 | **"Shrink covers" did not change** | Make a fake card: a `Movies/Film/Extras` folder with a video and three large photos. Run the covers job in check mode on the baseline and on the new tree | The same answer on both: the photos are not offered for shrinking |
| B9.7 | PC index matches the device | The new `test_index_buckets_match_the_firmware` passes; a PC-built index for Movies, Shows, Music and Gallery is byte-identical before and after |
| B9.8 | No network, no Node | `grep -rnE 'urllib\|requests\|http.client\|urlopen' tools/card-tools/*.py`; `tools/card-tools/run.sh` | No network call in the kept tools (the launchers' first-run Pillow install aside); no Node step |

### B10. Documents and notices

| # | Check | Expect |
|---|---|---|
| B10.1 | The forbidden-word search from guide 16 section 11, as corrected in `CORRECTIONS.md` | Nothing outside the section 7 allowlist |
| B10.2 | `README.md` and `docs/INSTALL.md`, read top to bottom | Describe four sections and the router setup; promise no removed feature; no "hides when empty" claim for the four sections; every router-specific claim marked for the owner |
| B10.3 | Relative links in `README.md`, `docs/*.md`, `tools/card-tools/README.md` | Every target exists |
| B10.4 | `THIRD-PARTY-NOTICES.md` | Every row names something still in the tree; nothing still shipped lost its row (Plyr stays); the "Components in earlier releases" paragraph is there with the emulator-core source line |
| B10.5 | Historical records | `docs/security-fixes/*` and `todo-plan.md` carry dated notes; `R-ui-redesign-spec.md` has "superseded" markers at its "do not remove features" lines |
| B10.6 | `todo.md` | The moot items are closed; a new section lists the loose ends: leftover folders readable by anyone, hotspot-only units, the Connected Users count and DLNA default in WiFi Mode, screenshots to retake |
| B10.7 | Draft release notes | Say: firmware first, then the interface; what stays on the card and how to delete it; `/Files` is readable by anyone on the network; don't touch the power for two minutes after a firmware update; hotspot-only units update the card by hand; where audiobooks go |

### B11. CI

| # | Check | Expect |
|---|---|---|
| B11.1 | `git diff $BASE HEAD -- .github/workflows` | `tools/zimtest/run.sh` gone from the suites loop; each new suite added; nothing else loosened; no new secret, no new write permission |
| B11.2 | Every step of the `host-tests` job, run locally in order | All pass |

### B12. Your own search for what was missed

Don't use the implementer's lists. Over every tracked file except `docs/media-only-cleanup/`:

```bash
git grep -n -i -E 'maps?\b|pmtiles|leaflet|maplibre|openstreetmap|archive|\bzim|wiki|kiwix|\bchat|party|watch.?together|\bgames?\b|emulator|\broms?\b|doom|multiplayer|whiteboard|\bbooks?\b|comic|epub|\bpdf|opds|audiobook|read.?aloud|docview|translat|xlate|cookbook|recipe|workshop|\bstl\b|3mf' \
  -- . ':!docs/media-only-cleanup'
```

On the baseline this prints 7,168 lines, so script the sorting: group by file, drop the files
and line patterns the allowlist names, and read what is left. Classify every remaining hit: on
the `CORRECTIONS.md` section 7 allowlist (say which row), noise the allowlist names (`.map(`,
`git archive`, "ROM download mode", "THIRD-PARTY", `case/*.stl`), or **a finding**. A hit that
is neither is something the removal left behind.

---

## Part C: prove the guards guard

A removed section can come back by accident. For each row, make the change in a **scratch
copy**, run the suites, and confirm something fails. A mutation that leaves everything green
is a finding: that behaviour has no test.

| # | Break this | Which suite should go red |
|---|---|---|
| C1 | Remove the retired-page check from `sendSdFile` | guardtest or the old-card tests |
| C2 | Stop adding the removed keys to `hiddenPages` | The old-home-page test |
| C3 | Drop one key from the constant `/api/menu` answer | The old-home-page test |
| C4 | Set `NOMAD_UI_MAX_REMOVES` back to 512 | uitest and `tools/release/run.sh` |
| C5 | Take `/emulatorjs` out of `isInterfacePath()` | uitest (the `/EmulatorJS` remove vector) |
| C6 | Copy `maps.html` from the baseline back into the template | removedtest and a release check |
| C7 | Swap two names in the frozen v1 page list in `NomadUsage.h` | usagetest |
| C8 | Add `"/Books"` to the firmware's indexer folder list | The card tools' bucket-parity test |
| C9 | Let a visitor write under `/Files` again in `NomadGuard.h` | guardtest |
| C10 | Let a visitor read `/.chat/log.jsonl` | guardtest |
| C11 | Put a real name back in `kLoopSteps` slot 15, shifting the rest | Something should; if nothing does, report it |
| C12 | Delete the three-or-more-images skip from `pictures.py` | Something should; if nothing does, report it |
| C13 | Rename a route the v1.0.1 admin page uses (for example `/api/update/env`) | The v1.0.1 admin-page test |

---

## Part D: on a real unit (the owner, or an agent with hardware)

Nothing above can show these. Use the thirteen steps A1 to A13 in
`reviews/firmware-engineer.md` section 6, which give the action, the expected result and what
a failure looks like for each. In short:

1. Fresh flash on a fresh card: boots, first-run setup, four sections.
2. A v1.0.1 unit with a full old card takes the firmware over the air. **Don't touch the
   power for two minutes.** It is kept after its trial.
3. In between (new firmware, old card): the home page shows four tiles; every removed page
   typed by address goes back to the menu; a visitor cannot read the old chat log.
4. The interface update from the old admin page: about 887 files removed, none failed. **Time
   it, and play a film on another phone throughout.**
5. The same again with the power pulled halfway: it recovers on the next boot.
6. Roll back to 1.0.1: it boots and serves the new pages; Usage counts start again.
7. Movies, Shows, Music and Gallery each play, with resume, subtitles and seek previews.
8. Play on TV to a Chromecast; DLNA from a TV.
9. A visitor tries each removed route and page.
10. The admin file browser opens and deletes files in a leftover folder.
11. USB mode: copy a film in; the screen never shows "Indexing / Books".
12. Safe mode still works.
13. The old admin page's Pages table and backup restore do not bring tiles back.

And for the router design, on the Beryl itself: Travel joins in WiFi Mode and rejoins after
the router is power-cycled with Travel plugged into it; the QR code opens Travel's address;
Play on TV works with the Chromecast on the same network; a TV sees Travel over DLNA once that
is switched on; the names `traveller.local` and `traveller.lan` open it.

---

## The report

1. **Verdict:** ACCEPT, ACCEPT WITH FIXES, or REJECT, in the first line.
2. A table of every check above: id, PASS / FAIL / BLOCKED, one line of evidence.
3. Findings, most serious first: what, where (`path:line`), how to reproduce, severity.
4. The numbers: both boards' sketch size and globals; every suite's count beside the expected
   one; the remove count and file count of the new list.
5. Part C: which mutations were caught and by what; which were not.
6. What you could not check, and what only a real unit can show.
