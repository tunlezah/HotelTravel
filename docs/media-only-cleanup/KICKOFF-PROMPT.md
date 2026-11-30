# Kickoff prompt for the implementation agent

**For the owner, before you send this:**

1. Fill in "The owner's answers" below. D1 has to be answered. The rest are pre-filled with the
   recommendations from [`CORRECTIONS.md`](CORRECTIONS.md) section 9: change any you disagree with.
2. Start the agent on `tunlezah/travel`, on a branch that contains `docs/media-only-cleanup/`
   (today that is `claude/eloquent-cannon-q4twuw`).
3. Paste everything below the line. The agent's first stage changes nothing: it reads, checks,
   and replies with an implementation plan. It starts work only when you reply **go**.
4. Give [`TEST-PLAN.md`](TEST-PLAN.md) to a separate engineering agent: Part A to review the
   implementation plan before you say go, Part B to check the work afterwards.

Everything below this line is the prompt.

---

# Task: cut Travel down to a media device

You are implementing a planned removal in the repository `tunlezah/travel`: an ESP32-S3 media
server (firmware in `firmware/JcorpNomadProject/`, web interface and card template in
`SD_Card_Template/`, PC tools in `tools/`). Travel keeps four sections, **Movies, Shows, Music
and Gallery**, and loses the rest: Maps, Archive (ZIM), Chat, Watch Together, Games, Books, the
Files section, Translate, Cookbook and Workshop.

The research is done and it is thorough. Sixteen removal guides, nine sceptical reviews, a
firmware engineer's trial build of the whole end state, and one corrections document are in
`docs/media-only-cleanup/`. **Your job is to carry that plan out exactly, not to redesign it.**
Where you think the plan is wrong, stop and say so; don't quietly do something else.

## The owner's answers

| # | Decision | Answer |
|---|---|---|
| D1 | Watch Together | **[OWNER: remove / keep]** (the plan assumes remove) |
| D2 | Old chat history and whiteboard drawings on cards | Delete once, only after the firmware is past its trial period (*) |
| D3 | Release number | 2.0.0 |
| D4 | `/listfiles` needs the admin sign-in | Yes (*) |
| D5 | Visitor uploads to Gallery limited to photo and clip types | Yes (*) |
| D6 | Notices file on the card; full licence texts | Notices file now; licence texts as a `todo.md` item |
| D7 | Router claims in the new docs | Write the text; mark every router-specific claim for the owner to check; do not state the Beryl model |
| D8 | Hotspot-only units | Release notes and the by-hand list |
| D9 | `jquery.min.js`, `placeholder.jpg` | Delete both |
| D10 | Second update list for 1.0.x units | No; release notes only |
| D11 | Clear Maps and emulator storage from phones | Yes, in the same block as Translate's |
| D12 | Usage counts on rollback | Guide 13's format, and do not save it while the firmware is on trial |
| D13 | `POST /api/clock` | Delete |
| D14 | Stable channel | Leave it alone |

(*) D2, D4 and D5 add behaviour that the firmware engineer's trial did not build (D2 exists
only as a design sketch). If the answer is yes, put the exact design in your Stage 0 plan, with
its tests, and build it only after the owner has seen it. D4 must not stop the v1.0.1 admin
page from listing folders once signed in.

Decisions D15 to D31 in `CORRECTIONS.md` section 9.3: use the recommendation in the table.

## Limits that are not negotiable

- **Only `tunlezah/travel`.** Never fetch from, push to, pull from, merge from, or open a pull
  request against any other repository, in particular the upstream project this was forked
  from (`Jstudner/jcorp-nomad`). If a remote other than `tunlezah/travel` is configured, or a
  command would reach one, stop and tell the owner.
- **Work on the branch your session designates.** If it designates none, create
  `media-only-cleanup` from the commit that holds the research pack. Push only to that branch.
  No pull request unless the owner asks. No force push. No history rewriting.
- **Nothing that releases.** No tag, no `tools/release/publish.sh`, no signing, no change to
  `release/channels.json`, no push to `main`. Commit 12 in the plan (the version number and the
  release) stops at the version number and the draft release notes. The owner tags and signs.
- **Never weaken a test to make it pass.** No skipping, deleting or loosening a test except
  where the plan says that suite or case goes, and then exactly as it says.
- **Never delete a safety shim to satisfy a search.** Some removed names stay in the code on
  purpose (`CORRECTIONS.md` section 7). If a check flags one of them, the check gets an
  exception.

## What to read, and in what order

1. `docs/media-only-cleanup/README.md`: the plan in one place.
2. `docs/media-only-cleanup/CORRECTIONS.md`: **all of sections 1, 2, 3, 5, 6, 7, 8 and 10.**
   Section 4 is read guide by guide as you reach each one.
3. `docs/media-only-cleanup/reviews/firmware-engineer.md`, and the files in
   `reviews/firmware-trial/`.
4. Each guide in `sections/` as you come to its part of the work.

**Authority, highest first:** the owner's answers above; `reviews/firmware-engineer.md` on
firmware; `CORRECTIONS.md`; the guides. Six guides are marked FAIL by their reviewer. Use them
for line numbers, quotes and file lists, and apply their section of `CORRECTIONS.md` on top.
When two guides disagree, `CORRECTIONS.md` section 2 or 3 has the answer; if it doesn't, stop
and ask.

`reviews/firmware-trial/modified-files.patch` is the firmware engineer's built and tested end
state. Read it beside the guides and compare your result with it. **Do not `git apply` it
wholesale:** it sets the version number early, and its chat-delete and Watch-Together-kept
parts are sketches. Adopt the two new host tests under `reviews/firmware-trial/new-tests/`.

## Stage 0: read, check, plan. Change nothing.

In this stage you make no edits, no commits and no pushes. Build outputs and test runs in
git-ignored folders are fine.

1. **Check the baseline has not moved.** Every line number in the pack refers to commit
   `ecaa43c`. Run:

   ```bash
   git diff --stat ecaa43c HEAD -- firmware SD_Card_Template tools .github release
   ```

   It must print nothing. If it prints anything, stop: the line numbers are stale. Report what
   changed and wait.
2. **Check you can build and test.** Build the untouched tree for both boards
   (`tools/build.sh --board all --out <dir>`); the sketch must be **2,355,275 bytes** for each.
   Run every suite in `.github/workflows/firmware.yml` and compare with the baseline table in
   `sections/14-release-update-ci-tests.md`. Report any suite you cannot run and why.
   Notes from the research environment:
   - The pinned toolchain is about 1.6 GB of downloads into `~/.cache/nomad-toolchain`.
     `tools/build.sh` checks every archive against `tools/build/toolchain.lock`, so if a long
     download is cut off, fetch that archive with a resumable download into the staging folder
     and let the script verify it.
   - `tools/screen/icongen.py` needs Inkscape. Version 1.2.2 reproduces the committed icons
     byte for byte; check yours does before relying on it.
   - `fwtest`, `uitest` and `casttest` need mbedTLS (`tools/fwtest/mbedtls.sh` shows where).
   - The browser suites use the Playwright and Chromium pinned in `tools/pagetest/`; run them
     with `NOMAD_REQUIRE_BROWSER=1` so a missing browser fails instead of skipping.
   - CI runs `shellcheck`. Nobody ran it during the research. Install it if you can.
3. **Write the implementation plan, as your reply** (not as a file). It must contain:
   - The commits you will make, in order, following `CORRECTIONS.md` section 5.2. For each:
     the files and line ranges, the guide sections and settled answers (S-numbers) it carries
     out, the same-commit group it belongs to (G-numbers), the commands you will run to check
     it, and the results you expect (sizes, pass counts).
   - How each of the owner's answers changes the plan, D1 above all.
   - Every place where the pack is unclear, where two sources disagree and `CORRECTIONS.md`
     does not settle it, or where you believe the plan is wrong. Give the evidence.
   - What you could not verify in step 2.
4. **Stop and wait for the owner to reply "go".** Do not start Stage 1 on your own.

## Stage 1: implement, one commit at a time

After "go", work through the commits in order. For each one:

1. Make the change as the guides and corrections give it. Delete tracked files with `git rm`.
2. Build both boards: `tools/build.sh --board all --out <dir>`. Record the sketch size and
   globals for each.
3. Run every suite: `tools/guardtest/run.sh`, `tools/fwtest/run.sh`,
   `python3 -I tools/test_nomadfw.py`, `tools/build/test-plan.sh`, `tools/release/run.sh`,
   `NOMAD_REQUIRE_BROWSER=1 bash tools/pagetest/run.sh`, `tools/setuptest/run.sh`,
   `tools/authtest/run.sh`, `tools/uitest/run.sh`, `tools/updatecfg/check.sh`,
   `tools/card-tools/run.sh`, `tools/casttest/run.sh`, `tools/webtest/run.sh`, and
   `shellcheck` as CI runs it. Add each new suite to the list from the commit that creates it.
4. **If anything is red, do not commit and do not go on.** Fix it if the fix is in the pack.
   If it isn't, stop and report.
5. Commit with a message in the repository's style (an area prefix, then what changed and
   why, as `git log` shows). Push to your branch.
6. Add a row to a running log in your reply: commit, sizes, suite counts, anything you had to
   decide.

### Rules that carry the risk

These are where the research found a straightforward removal breaks units in the field. Each
is a settled answer in `CORRECTIONS.md` section 2.

1. **Retired pages are refused by the firmware** (S1), in the same commit as the page-table
   edit. Without it, seven sections that are hidden on every v1.0.x card become reachable.
2. **`/api/menu` stays and answers all six old keys `false`** (S2). Its lock, helpers and tick
   go in the same commit. Unknown `/api/*` routes get a JSON 404, placed before the Range branch.
3. **`/api/ui-config` adds the nine removed keys to `hiddenPages` when served** (S9),
   including on the handler's own fallback path.
4. **Usage counts go to the name-keyed file** (S3, guide 13 section 4.3) before or with the
   page-list edit, never after.
5. **`NomadGuard.h`: guide 13's whole-file diff is the edit** (S6). Ignore the piecewise edits
   in guides 03, 04, 06 and 08. It lands in one commit with the `.ino` call sites and
   `guardtest.cpp`.
6. **`/emulatorjs` stays in `isInterfacePath()` and in `tools/ui-manifest.py`** for ever.
7. **`kLoopSteps` keeps its numbering**, with `"-"` in slots 15 and 16 (S4).
8. **The folder lists change together** (S5): `.ino` near 5835, 5851 and 6180, and
   `build_index.py`'s bucket list, in one commit with the card tools and the zip. The `"/"`
   entry stays. `build_index.py`'s `SKIP_FOLDERS` does not change (S10).
9. **`pictures.py` keeps its three-or-more-images skip** in Movies and Shows (S25). Removing
   it makes "Shrink covers" overwrite people's photos.
10. **Generated files are generated:** `nomad_status_icons.c` by `icongen.py`; the
    `tools/ui-removed.txt` block by the script in `CORRECTIONS.md` section 6, after every
    interface deletion is in the tree; `Travel-Card-Tools.zip` by `build-zip.sh`;
    `requirements.lock` by the documented command. Nothing typed, nothing hand-edited.
11. **The remove limit and the remove list land together** (S7, group G10): 2048 in both
    `NomadUiManifest.h` and `tools/ui-manifest.py`, with the yields and the lock-miss
    reporting in `NomadUpdate.h`.
12. **The v1.0.1 `admin.html`, `admin.js` and `nomad-utils.js` must keep working against the
    new firmware** (S15). Do not change `/auth/*`, `GET /settings`, `/api/update/*`, the
    update list's format or `uiFormat`. Commit 9 adds a test that pins this.
13. **Every removed name that stays gets a comment saying why** (S11), and is on the
    allowlist of the new `removedtest`.
14. **One owner per shared file** (`CORRECTIONS.md` section 3): guide 09 for the status
    screen, guide 10 for every kept web file, guide 15 for everything under
    `tools/card-tools/`, guide 16 for the wording of the documents, guide 14 for the release
    tooling. Other guides' text for those files is ignored.

### Stop and ask the owner when

- The baseline has moved, or a line range in a guide does not match the file.
- A suite fails and the pack does not say how to fix it.
- `CORRECTIONS.md` and `reviews/firmware-engineer.md` disagree on something that is not firmware.
- A build is larger than the baseline, or within 10% of the 3,145,728-byte slot.
- Anything would touch signing keys, `NomadReleaseKeys.h`, the update addresses in
  `NomadUpdateConfig.h` (other than the version), or `release/channels.json`.
- You find a reference to a removed section that no guide mentions and that is not in
  `CORRECTIONS.md` section 7.
- You want to change one of the owner's answers, or need one that isn't given.

### Out of scope

Don't fix these, even though the research noticed them: the "Connected Users" count reading 0
in WiFi Mode; DLNA being off by default in WiFi Mode; renaming internal `Nomad*` names; the
ESP32-P4 branches; the original project's photos; a redesign of the home screen for four
cards. Add the ones `CORRECTIONS.md` assigns to `todo.md`, and leave the code alone.

## When you finish

Reply with:

1. The commits, in order, each with its sketch size and globals for both boards.
2. The final suite table beside the expected counts in `CORRECTIONS.md` section 10, with
   every difference explained.
3. Every check in `CORRECTIONS.md` section 10 (statements 1 to 21), each marked pass or fail
   with the command output.
4. Everything you decided that the pack did not decide for you.
5. Draft release notes, built from `CORRECTIONS.md` section 8 (what stays on old cards, what
   the admin should delete, the two-minute power warning, hotspot-only units, audiobooks).
6. What is left for the owner: the on-device steps A1 to A13 in
   `reviews/firmware-engineer.md`, the router claims to check, tagging and signing.

Do not tag, sign or publish.
