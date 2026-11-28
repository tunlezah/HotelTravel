# How to do todo.md

Nine agents, one per area, investigated every open item in [todo.md](todo.md) on 2026-11-27.
They read the code, ran the tests, and tried changes in scratch copies, without touching this
repository. The main findings were checked again by hand. This file sets out what needs doing, how,
who can do it, and in what order.

**Key:**
- **Agent:** a coding agent can do it in this repository.
- **Owner:** it needs you: a decision, a GitHub settings page, a signing key or hardware.
- **Effort:** S is hours, M is about a day, L is several days or more.

> **Status, 2026-11-27 (later the same day):** step 1 of the recommended order is done and on
> the `claude/intelligent-cori-nd1uul` branch: the rename; release blockers B1, B8 and B10; §3
> items 1–4 and the other visible "Nomad" strings; B3 (browser tests in CI, Chromium only);
> B4, B5 and the Play on TV diagnostics and doc fixes; B6; B7; and future fixes 1, 4, 5, 11, 14,
> 27 and 39. Every host suite passes, including the new `tools/webtest`, and both boards build.
> Still yours: B2 (make the repository public), the keys and settings, and everything that needs
> hardware. todo.md is up to date.

> **Status, 2026-11-28:** steps 3 and 4 of the recommended order are done. The repository is
> public (B2), the keys are in `NomadReleaseKeys.h`, and Travel **1.0.0 and 1.0.1** are published
> on the experimental channel, with the update site and flash page live. 1.0.1 fixes what the
> first real unit showed: the first-run join strip covered the QR code. §1 step 9 (the docs) is
> done too. Still open in §1: the tag ruleset exists but isn't enforced (step 3), the stable
> channel (step 6), the flash page on hardware (step 8), release notes (step 9; both releases have
> none) and USB-flashing the remaining units (step 10). todo.md has the current list.

---

## The rename: is everything still good?

**Yes. Nothing is broken, but the old name has to come out before the first release.**

What already works:
- Every CI host test passes, both on the current tree and on a copy with the rename applied: guardtest, fwtest, test_nomadfw, the build plan, the release tests, zimtest, pagetest, authtest, uitest, the update-config check, card-tools, casttest, and the private-key check. The counts were identical before and after.
- The git remote already points at `tunlezah/travel`.
- The workflows use `${{ github.repository }}`, and the Actions cache keys don't include the repository name.
- Signed files don't depend on the address. Trust comes only from signatures; the site uses relative links and `'self'` CSPs, and the manifest `base` is relative.
- Nothing has been deployed, so no unit in the field depends on `tunlezah.github.io/nomad/`. GitHub doesn't redirect Pages sites after a rename, and that doesn't matter yet.

What still says `nomad`:
- **50 references to `tunlezah/nomad` or `tunlezah.github.io/nomad`:**
  - compiled into the firmware: `NomadUpdateConfig.h:26,31,40,41`
  - the interface: `admin.js:1879,2515`
  - the release tools: `assemble_site.py`, `check-site.sh`, `publish.sh`, `site/*.html`
  - `tools/updatecfg/check.sh`
  - two tests
  - README, INSTALL
- **Checkout folder paths in docs/INSTALL.md:** `cd nomad`, `~/nomad/dist`, `\nomad\dist`. A clone now lands in `travel/`.
- **`admin.html:1401` loads `admin.js?v=68`.** It needs bumping to `v=69` when admin.js changes.

**How:** a ready patch, `rename.patch` (see [Files the agents left](#files-the-agents-left)), applies cleanly to `abca5b4` and covers all of the above.
- Two design docs, `docs/security-fixes/U-update-hosting-on-your-repo.md` and `docs/security-fixes/README.md`, are decision records. Add a dated note to each rather than rewriting them.
- todo.md is fixed by hand.

| | |
|---|---|
| Who | Agent |
| Effort | S |
| Order | **Must be in the commit you tag v1.0.0.** Renaming after a release needs a bridging release (U §4.9). |

**Gap:** CI only checks that `NomadUpdateConfig.h` and `admin.js` agree. A partial rename of the release tools or the docs would still pass. You could make `check.sh` fail on the old name anywhere outside `docs/security-fixes/`.

**Your own machine:** if you have a local clone, run
`git remote set-url origin https://github.com/tunlezah/travel.git` before using `publish.sh`, which pushes to `origin`.

---

## Found along the way: not in todo.md

These were each checked against the code.

| # | Issue | Where | Fix | Who | Effort | Before v1.0.0? |
|---|---|---|---|---|---|---|
| B1 | **Every `--release` build fails.** `build.sh` refuses any image containing `CHANGEBEFORECOMPILE`, but that string is always in the image as the constant the firmware compares against. A `v*` tag would never get a draft release. | `tools/build.sh:399-401`, `JcorpNomadProject.ino:898,929` | Replace it with a positive check, for example a `pwgen=1` field in the build stamp showing that the per-board password code is in. Add a case to `tools/build/test-plan.sh`. | Agent | S | **Yes, a blocker** |
| B2 | **The repository is private on GitHub Free.** Pages, tag rulesets and environment branch rules all need it public (or Pro). A history scan found no committed private keys or `NomadLocal.h`. | GitHub settings | Settings → General → Danger zone → Change visibility → Public. | Owner | S | **Yes, a blocker** |
| B3 | **CI never runs the browser tests.** `firmware.yml` doesn't install Playwright, so the eight browser suites (cast UI, admin session, ZIM isolation, reader CSP, UI update, and others) print SKIP and CI passes. They all pass locally with Playwright. | `.github/workflows/firmware.yml:65`, `tools/pagetest/run.sh:9-16` | Install a pinned Playwright with Chromium and WebKit (WebKit is what iPhones use) in host-tests, and have CI treat SKIP as a failure (`NOMAD_REQUIRE_BROWSER=1`). | Agent | S | Yes |
| B4 | **Play on TV trusts any mDNS answer.** Anything on the network can advertise `_googlecast._tcp`, and Travel will open TLS to whatever IP and port it gives: itself, loopback, the router, the internet. The error text then tells an attacker whether something answered. | `NomadCast.h:323-336` | A pure rule `nomadCastDeviceOk(ip, port, self, mask)`: same subnet, not Travel's own address, port 8009 only. Apply it in discovery and `castDeviceFor`, and unit-test it in casttest. | Agent | S | Yes |
| B5 | **The Cast JSON reader has no node limit, and its memory comes from internal RAM.** One 64 KB frame of nested arrays means about 16k small allocations, around 1.2 MB on the S3. Even a normal status message takes about 14 KB at peak, every 5 s, which contradicts play-on-tv.md's "Memory" section. | `NomadCastCore.h` JSON reader, `ino:8804` | A node budget (about 1024), a smaller `MAX_FRAME`, the reader's memory in PSRAM, and casttest vectors that must be refused. | Agent | S | Yes |
| B6 | **A boot race in the hotel setup.** WiFi Mode tries once at boot (20 s), then stays on the hotspot for that power cycle. Powered from the router's USB port, Travel starts with the router, and probably gives up before the router's WiFi is up. "Reconnect on every boot" also starts unticked. | `ino:5597-5705`, `admin.html:974` | On a power-on reset with the box ticked, keep trying for up to about 90 s (BOOT skips the wait). The guide must say to tick the box. | Agent, then confirm on hardware | S | Recommended |
| B7 | **Every new card ships Jcorp's poster.** A "JCORP MEDIA" pine-tree poster is `placeholder.jpg`, plus five copies (`Movies/MoviePlaceholder*.jpg`, `Shows/Placeholder Show.jpg`, `Books/` and `Files/PlaceholderEbook.jpg`). `Files/Logo.png` is the Jcorp tree too. The code loads `placeholder.jpg` by name. | `SD_Card_Template/`, `games.html:316`, `ino:3153,3206` | Replace them, don't delete them: make Travel posters from `brand/travel-mark.svg`. | Agent | S | Recommended |
| B8 | **Releases would be titled "Nomad 5.0.1".** | `.github/workflows/firmware.yml:195` | Change the title to `Travel …`. | Agent | S | Yes |
| B9 | **The WiFi Mode popup gives the wrong advice for this setup.** It says "A guest network is still the better choice", but a guest network isolates Travel from the Chromecast. | `admin.html:994` | "Use a network you control, like your travel router, not a shared one." | Agent | S | With the hotel guide |
| B10 | **`publish.sh` with no git identity half-finishes.** It publishes the release, then fails to commit `channels.json` and leaves it staged. | `tools/release/publish.sh` | Check `git config user.email` before publishing. | Agent | S | Yes |

---

## Recommended order

1. **Agent work you can approve now** (about 2–4 days, no hardware):
   - the rename patch ([The rename](#the-rename-is-everything-still-good)) and the B1, B8 and B10 release blockers
   - §3 items 1–4 (patch ready) and the extra user-visible "Nomad" strings
   - the firmware security batch: B4, B5, and future-fixes items 1, 4, 5, 14, 27 and 39 (§8)
   - CI browser tests (B3) and future-fixes item 11 (§8)
   - Play on TV diagnostics before hardware testing (§2)
   - the boot race (B6) and the placeholder posters (B7)
   - fixing the wrong statements in `docs/play-on-tv.md` (§2)
2. **Your decisions** ([Decisions for you](#decisions-for-you)). Most have a clear recommendation.
3. **Your GitHub and keys steps:** make the repository public (B2), generate the keys, change the settings. Then the agent commits `NomadReleaseKeys.h`.
4. **Tag v1.0.0 → `publish.sh` → the experimental channel.** Test on hardware: flashing (§8), Play on TV (§2), the flash page (§1).
5. **Set the stable channel**, then update the README and INSTALL for the release (§1, step 9).
6. **After the release:** the hotel guide (§10), screenshots and photos (§4), the case (§5), streaming numbers and macOS (§8), and the rest of the security backlog.

---

## §1 The first release: runbook

The dry run went as far as it could without real keys or hardware, in scratch:
- Real `--release` builds of both boards, with the B1 check bypassed.
- `publish.sh` end to end against `fake_gh.py`: rebuilt byte-identical, signed, verified.
- The site assembled with the real esp-web-tools: 49.8 MB.
- `check-site.sh` against a local server with Pages-like headers.
- The flash page in headless Chrome: it loads under its CSP and gets as far as the port chooser.

The guard works: pushing a tag before real keys exist fails host-tests ("a release needs real keys"), and nothing gets built.

**Step 0. Prerequisites.**
- Land the rename ([The rename](#the-rename-is-everything-still-good)) and fix B1, B8 and B10 (Agent).
- Make the repository public (B2, Owner).

> **2026-11-28:** steps 0–5 and 9 are done (v1.0.0 and v1.0.1 on experimental). Steps 6, 8 and
> 10 are still to do, and so is the tag ruleset's enforcement in step 3.

**Step 1. Keys** (Owner).
```bash
python3 -m venv ~/.venvs/travel && . ~/.venvs/travel/bin/activate && pip install --require-hashes -r tools/requirements-release.txt
```
```bash
python3 -I tools/nomadfw.py keygen --name tunlezah-2026a
```
```bash
python3 -I tools/nomadfw.py keygen --name tunlezah-2026b --dir /media/<usb>/nomad-keys
```
- The backup key goes straight onto the USB stick and never touches the everyday disk.
- Use a different passphrase for each key.
- **Don't export `NOMAD_KEY_PASSPHRASE`.** keygen would then use it for both keys without asking.
- Keep copies:
  - primary: on two USB sticks
  - backup: on one stick plus paper, at a second location
  - passphrases: in a password manager
- Write down the key ids keygen prints.

**Step 2. Header** (Agent, given the two `.pub.der` files).
```bash
python3 -I tools/nomadfw.py header --format fw-release --pub tunlezah-2026a=$HOME/.nomad-keys/tunlezah-2026a.pub.der --pub tunlezah-2026b=/media/<usb>/nomad-keys/tunlezah-2026b.pub.der --out firmware/JcorpNomadProject/NomadReleaseKeys.h
```
Commit it to main. All host suites still pass with real keys.

**Step 3. Repository settings** (Owner).
- **Actions:** already on, and CI is green on main.
- **Pages:** Settings → Pages → Source: **GitHub Actions**. HTTPS is automatic on `*.github.io`.
- **Immutable releases:** Settings → General → Releases → Enable release immutability. It only applies once a release is published, so `publish.sh` can still upload to the draft.
- **Tag ruleset:** Settings → Rules → Rulesets → New tag ruleset.
  - Target pattern: `v*`.
  - Rules: restrict creations, updates and deletions; block force pushes.
  - Bypass: Repository admin, so you can delete and re-push a tag after a failed build.
- **Environment:** Settings → Environments → `github-pages` → Deployment branches: Selected, `main` only.
- Don't require pull requests on main: `publish.sh` pushes `channels.json` to it directly.

**Step 4. Tag.**
```bash
git tag -a v1.0.0 -m "Travel 1.0.0" && git push origin v1.0.0
```
CI then runs, in order: host-tests (including the real-keys check), a `--release` build of both boards, the interface zip (`--no-previous`), a Docker rebuild that must match byte for byte, and a **draft** release.

The version is 1.0.0, Travel's first (renumbered from 5.0.1 on 2026-11-28): CI requires the tag to match `NomadUpdateConfig.h`. If a tag build fails, delete the tag and re-tag after the fix; don't bump the version.

**Step 5. Publish** (Owner: it needs your key, `gh auth login` and Docker).
```bash
tools/release/publish.sh v1.0.0 --channel experimental
```
It:
1. checks the draft's hashes and commit
2. rebuilds and compares
3. signs both `.nomadfw` files and the interface list
4. verifies, then publishes the release
5. commits `channels.json`

Set a git identity first (B10).

**Step 6. Stable channel.** New units follow **stable** (`NomadUpdateConfig.h:54`), so until it's set they get a 404 for the interface list. After testing on experimental:
```bash
python3 -I tools/release/assemble_site.py set-channel release/channels.json stable v1.0.0
```
Commit and push to main. `publish-channels.yml` then deploys the site and smoke-tests it.

**Step 7. Check the live site** (Agent).
```bash
bash tools/release/check-site.sh --site https://tunlezah.github.io/travel/
```

**Step 8. Flash page on hardware** (Owner).
- Open `tunlezah.github.io/travel/flash/` in desktop Chrome and on Chrome for Android.
- Install on both boards with "Erase device" unticked.
- Confirm your settings survived, and that Firmware shows both key ids.

**Step 9. Docs** (Agent, after step 1, with the key ids).
- **README:**
  - badge (:13), status (:36)
  - :51, :96, :97
  - :135, :137, :143
  - :145: also add the key ids to the release notes with `gh release edit v1.0.0 --notes-file`; CI writes none
  - :147 (key ids), :171 (Quick Start 1)
- **docs/INSTALL.md:** :44, :52-57, :97, :101, §10.1 (:778-783), and §10.2 (:801), which todo.md doesn't list.
- **docs/building-and-verifying.md:67**, also not listed in todo.md.

**Step 10. USB-flash each existing unit once** (Owner). Dev units report 5.0.1, higher than 1.0.0, and have no keys, so a USB flash is the only way they move to the signed release.

---

## §2 Play on TV on real hardware

**Before testing** (Agent, S–M). Today only success is logged.
1. **Log failures:** the TLS error text, how long the handshake took, heap and PSRAM at the failure, and the receiver's raw reply. Also keep the media channel's `ERROR` messages with their `detailedErrorCode`; they're dropped today (`NomadCastCore.h:845-871`).
2. **An admin-only `/api/cast/debug`:** devices discovery found or filtered out, the Chromecast's last `/media` and `/sub` requests (Range, Origin, user agent, status code), and the task's stack high-water mark.
3. **`/api/health`:** add the largest free internal and DMA blocks. Today only bench builds report them.
4. **A LAN rehearsal kit:** turn `tools/casttest/fake_receiver.py` (localhost only today) into a fake Chromecast on port 8009 that fetches the film like the real receiver does. Add a curl script that runs checks 2–4 and 7 and collects the diagnostics.
5. **Fix B4 and B5 first.**
6. **Correct `docs/play-on-tv.md`:**
   - Check 7: `/api/cast/status` answers **200** `{"enabled":false}` when off, not 403.
   - :67: `/api/cast/sub` never answers 409.
   - :80: the task's stack is 12 KB, not 10 KB.
   - Check 6: `/api/health` has no "internal" field. Use `heapFree`, `dmaFree` and `memLow`, or the serial line `[Cast] connected … internal free`.

**Kit** (Owner):
- Travel, with a USB cable to a laptop for the serial log at 115200. Don't power it from the router for the first runs.
- A GL.iNet router repeating a network with internet. Use one network, not the guest one, with AP isolation off, 2.4 GHz on, and fixed addresses for Travel and the Chromecast.
- Two receivers: a Chromecast with Google TV, and a 3rd-gen, Ultra or Google TV Streamer.
- An iPhone with Safari and an Android phone with Chrome.
- A laptop with curl, `avahi-browse`/`dns-sd`, `nc` and `catt`.

**Run:**
- The seven checks in play-on-tv.md.
- Extra checks:
  - the saved-address fallback
  - a codec matrix: HEVC `.mov`, AC3 or DTS audio, `.mkv`, moov at the end, a file over 4 GB, names with `+ & #` and accents
  - casting while 7 phones stream
  - 15 minutes paused
  - 20 cast/stop cycles
  - the router losing internet

Allow about half a day per receiver.

**Most likely to fail:**
- TLS memory and fragmentation: the cast task is made and dropped every 20 s idle, and DMA memory runs short while other films stream.
- mDNS between the router's two bands.
- The Chromecast needs internet for its player.
- CORS: it allows only `https://www.gstatic.com`, and newer receivers may need `Access-Control-Allow-Private-Network`.
- Codecs.

**When it fails, collect:**
- the serial log
- `/api/cast/status`, `/api/cast/devices?fresh=1` and `/api/health` before, during and after
- `avahi-browse -rt _googlecast._tcp`
- `curl -sD- -o/dev/null -H 'Origin: https://www.gstatic.com' -r 0-1 'http://<travel>/media?file=…'`
- `catt -d <tv> cast <same URL>`: if catt fails too, the problem is the file or the network, not Travel's sender
- `tcpdump` on the router

**Then:** drop "hasn't been tried on a real Chromecast yet" from README:36 and update the status line in play-on-tv.md:3.

---

## §3 Small fixes left by the rename

**Items 1–4: a patch is ready** (`rename-leftovers-items1-4.patch`, see [Files the agents left](#files-the-agents-left)). Agent, S.

- **`tools/flash-nomad.sh`.** The bug is worse than todo.md says: after waiting, it **exits 1**, so every flash reports failure.
  - The patch takes the hotspot name from `$NOMAD_AP_SSID`, then `NOMAD_DEFAULT_AP_SSID` in `NomadLocal.h`, then `NOMAD_APP_NAME` in `NomadBrand.h`. Hard-coding "Travel" would break with a `NomadLocal.h` override.
  - It skips the wait without nmcli, and fixes INSTALL §7.3, the troubleshooting row and the "MyNomad" example. shellcheck is clean, and six fake-nmcli cases passed.
  - **One tweak before applying:** a unit in WiFi Mode, or with its own hotspot name set on the card, never shows the hotspot. A timeout should warn and exit 0, not exit 1. Better still: wait for the serial port and look for `=== Booting`.
- **`tools/card-tools/README.md:382`:** "Jcorp, Nomad and Travel". The README ships inside `Travel-Card-Tools.zip`, so the zip must be rebuilt, or CI's `check-zip.sh` fails. Do this with §6 and §7 and rebuild the zip once.
- **LICENSING.md:** 8 places, not 4: lines 12, 18, 20, 24, 27, 31, 33 and 84. Keep the lines about Jcorp's trademarks and the original's releases. Read over the wording yourself.
- **THIRD-PARTY-NOTICES.md:** lines 3-5, 32 and 39. Lines 15, 58 and 59 credit the original's work, so they become "Jcorp Nomad's".

**More user-visible "Nomad" strings todo.md misses** (Agent, S):
- the release title (B8)
- the firmware: `ino:21` (the `#error` text) and `ino:6763` (the serial boot banner)
- download file names: `admin.js:2328,2436` and `assets/nomad-marks.js:47`. Keep the JSON keys.
- `docs/building-and-verifying.md`: lines 1, 3, 95, 97, 107, 112, 117
- tool help and errors:
  - `build.sh:2`
  - `nomadfw.py:2,150,442`
  - `ui-manifest.py:291,384`
  - `assemble_site.py:304,416,469,583`, and `test_assemble.py:297`, which asserts one of them
  - `check-site.sh:112`
  - `decode-crash.py:2`
  - `lock.py:2,163`
- in the card tools: `zim_indexer.js:110,125`
- the "for Jcorp Nomad" user agents (§6)

Page titles, firmware HTTP replies and the device screen already use `NOMAD_APP_NAME`.

**Item 5, internal names.** Recommendation: **keep them, and rename only what people see.**
- The fork is 98 commits and 48k lines ahead of upstream, with no merges since the fork. Upstream's big releases touch the same files, so taking its changes would mean porting by hand anyway.
- Some names are contracts with devices, cards and browsers already in use, whatever you decide about upstream:
  - the NVS namespaces `nomadfw`, `nomadsec` and `nomadui`: renaming them would lose admin and hotspot passwords on update
  - the format markers `NOMADFW1`, `NOMADBUILD1` and `NOMADUI 2`
  - the `.nomadfw` extension: `admin.js:2582` refuses other extensions
  - the `nomad-*.js` names on cards
  - the `X-Nomad-Admin` header, the `nomad_admin` cookie and the storage keys: renaming them breaks sign-in when card and firmware versions differ, and loses guests' progress
- **Optional, free now and costly later:** before the v1.0.0 tag, rename the release files from `nomad-<v>-<board>` and `nomad-ui-<v>.zip` to `travel-…`, and `~/.nomad-keys` to `~/.travel-keys`. People see the release file names on the Releases page. After the first tag, the site would have to support both names.
- Record a "never rename" list in `NomadBrand.h`.
- If you drop upstream completely, rename in this order: the folder, `.ino` and flash script in one commit with CI; then the Nomad* files and `NOMAD_*` macros. Never the contract list above.

---

## §4 Photos and screenshots

**The original's images: delete them** (Agent, S).

| File | Shows |
|---|---|
| `NomadCoverMK4v2.png` | Two cases with the pine tree on top |
| `NomadCoverMk5.jpg` | Tree, and "Jcorp_Nomad" on the screen |
| `NomadMk4Explode.png` | Exploded Mk4, tree on the cap |
| `NomadMk5Explode.jpg` | Exploded Mk5, "Jcorp_Nomad" |
| `NomadMk5Printed.jpg` | Printed case, "Jcorp_Nomad" |
| `NomadMk5Scan.gif` | Scan screens, "Jcorp_Nomad" and the tree |
| `NomadMk5Spin.gif` | Spinning unit, tree on the back |
| `NomadMk5Update.gif` | Update screens, "Jcorp_Nomad" |
| `NomadNewScreen.png` | Device screen, "Jcorp_Nomad" |
| `docs/Nomad Technical Diagram.png` | Drawing titled "Jcorp Nomad PCB", signed by the original author |

- They were all added upstream by the original author. None is referenced except by LICENSING.md:66 (three of them).
- Deleting them removes 6.2 MiB from the checkout. They stay in git history; rewriting history isn't worth breaking forks.
- **LICENSING.md:** delete the sentence at :66-67, and in the :10 row change "names, logos and product photos" to "names and logos".
- **Keep:** `docs/assets/*` (Travel's mark, and the screen icons the `.spj` uses) and `SD_Card_Template/Logo.png` (Travel's mark).
- **Replace** the Jcorp posters on the card (B7).

**Screenshots** (Agent, M). An agent can produce them without hardware; this was tested.
- A Node mock serves `SD_Card_Template` with stubbed `/api/*`, and Playwright shoots it at phone size. Samples: the home screen and Movies (see [Files the agents left](#files-the-agents-left)).
- Movies currently shows the JCORP posters, so do B7 first.
- The Play on TV remote and the admin panel need the stubs that `tools/pagetest/cast_ui_test.mjs` and `admin_session_test.mjs` already have.
- **The device screen** renders on a PC through LVGL: `tools/screen/preview/build.sh` drew all 20 status cards. The main screen ("Connect to: Travel" and the QR code) isn't in `preview.cpp` yet; adding it is S, and a sample is in [Files the agents left](#files-the-agents-left).

**Photos** (Owner):
1. A unit in hand, screen lit, "Travel" readable.
2. Both boards in their cases, from the side, showing the USB-A and USB-C ends.
3. The microSD going into the extender.
4. The hotel setup in one frame: router, Travel in its USB port, Chromecast, TV showing a film.
5. A phone showing the remote, with the TV behind it.
6. A close-up of the QR code on the device screen.
7. No hotel logos or room numbers in shot.

---

## §5 The case

**todo.md is probably wrong here.**
- The "slides together front to back" case **is** the RevG parts. Their geometry matches the original's Mk5 renders.
- "Mk4" in the file names is the hardware generation.
- The commit that added RevG (377b3a3) deleted the older case files.

**What's in the STL files:** all three are binary, one shell each, with no open edges.

| File | Triangles | Size (mm) | Defects |
|---|---|---|---|
| Bottom | 48,546 | 26.8×35.3×11.2 | 145 non-manifold edges, 280 zero-area triangles |
| USB-A top | 17,200 | 26.8×42.7×12.2 | 20 non-manifold edges |
| USB-C top | 17,488 | 26.8×42.7×12.2 | 20 non-manifold edges |

Slicers usually repair defects like these.

**Fit against Waveshare's drawings:**
- About 0.24 mm clearance per side.
- The screen window clears the active area.
- The USB-A hole is exactly as wide as the plug, with no clearance.
- The USB-C hole is 9.0×3.5 against an 8.94×3.26 socket, so thick plugs may not seat.
- **The case's SD slot is at the far end, but both boards' card slots are at the connector end.** So the case needs the microSD extender, which the README calls optional.

**What to do:**
- Print the bottom and both tops, and fit both boards with an extender (Owner, S). Photograph them.
- Then rename the files with `git mv`; only todo.md names them (Agent, S).
- Add `case/README.md` crediting Jcorp Tech. The models are CC BY-SA, and the file names were the only credit.
- A new dock that sits next to a router is optional (L). It would need:
  - a short USB lead
  - an angled screen window
  - SD access without opening it
  - exposed BOOT and RST buttons
  - antenna clearance
  - vents
  - a base or clip to fit the router

---

## §6 and §7 Map packs and the card tools' README

**§6 Recommendation: option (b).** The download job needs `NOMAD_PACKS_INDEX` and has no default; without it, it says so and downloads nothing (Agent, S). A patch is ready (`map-packs-option-b.patch`, see [Files the agents left](#files-the-agents-left)), and the card-tools tests pass with it.
- **This reverses U §O3**, which chose to keep upstream's server, so **confirm it first**.

Why not host Travel's own packs:

| | |
|---|---|
| Planet | About 67 GB |
| Contiguous US | About 12 GB |
| Pages limit | 1 GB; Travel's site caps itself at 900 MB, shared with firmware |
| Release assets | Fit in size, but there's a limit of 1,000 per release, so the US alone would need 4 or more releases |
| Code | Flat asset names would need a change in the download code |
| Licence | Hosting means taking on ODbL share-alike and attribution duties |

Only the pack list itself could live on Pages.

**Also fix:**
- **`THIRD-PARTY-NOTICES.md` never mentions OpenStreetMap or ODbL.** Fix this whatever you choose.
- The user-agent strings say "for Jcorp Nomad": `map_catalog.py:74`, `pmtiles_extract.py:35`, `build_map_pack.py:37`.
- The menu blurb at `nomad-tools.py:61`.

**The zip:** `SD_Card_Template/Travel-Card-Tools.zip` is in sync with its sources today, and the build is deterministic.
- Rebuild it **once, last**, after the §3, §6, §7 and §10 edits: `tools/card-tools/build-zip.sh`.
- Each rebuild adds 2.5 MB to git history, so batch the edits.

**§7 Changes to the card tools' README** (Agent, S).
- Delete :41-42.
- :157-158 → "`python3 games_prepare.py --undo` puts every game back as it was." The same note about firmware 4.8 is also in `games_prepare.py:15-16` and the menu (`nomad-tools.py:55`).
- :261 → "Turn them on in the admin panel under **Pages**."
- :186 → §6's text.
- :381-383 → credit the tools as "Travel's fork of Nomad Tools, the card tools of Jcorp Nomad by Jcorp Tech", with an **absolute** link to LICENSING.md, because a relative link breaks inside the zip.

**Also stale in the card tools:**
- All 20 screenshots in `docs/screens/` show "Nomad Card Tools" (M; nothing regenerates them).
- :247 says the card is named `NOMAD`, but `format_card.py:30` names it `Travel`.
- `/media/you/NOMAD` appears at :26, :332 and :343, and in `nomad_common.py:331,360`.
- :79 and :81 are the original author speaking.
- :172-175 call prebuilt packs "the easy option" and list the original's coverage.

**macOS** (Owner: test it or keep "untested"). The card tools have no GUI toolkit.
- Platform-specific parts:
  - discovery of cards in `/Volumes`
  - parsing `mount` output to tell FAT32 from exFAT
  - ffmpeg, pdftoppm and node, found through `shutil.which`
  - formatting, which is refused on macOS
  - `start-linux.sh`; there's no `.command` launcher
- Test on an Intel Mac and an Apple-silicon Mac:
  1. Unzipping keeps the executable bit.
  2. Start with the system Python and with Homebrew's.
  3. The hash-locked pip install works on arm64 and x86_64.
  4. A card is detected, and FAT32 and exFAT are told apart.
  5. Fix videos, Subtitles, Pictures, ZIM, map builds and translations work.
  6. Format refuses cleanly.
  7. `._*` and `.DS_Store` files are ignored.
  8. Accented file names are indexed.

---

## §8 Claims to measure, and future security fixes

**Streaming capacity** (Agent prepares it, S; Owner runs it, about 2 h).
- **todo.md is partly wrong:**
  - `MAX_CLIENTS 8` only limits devices on the hotspot.
  - Through a router, the limit is `MEDIA_SLOTS` (8, `ino:585`): a 9th stream gets 503, and a Chromecast takes one of the 8.
- A load generator (`streambench.py`, standard library only; see [Files the agents left](#files-the-agents-left)) exists:
  - It runs N viewers making range requests with a browser user agent, either flat out or paced at a set rate (it counts stall seconds).
  - It records `/api/health` before and after, and writes a CSV.
- Runs:
  - an H.264 file over 1 GB
  - on the hotspot and through the router
  - N = 1, 2, 4, 6, 8 and 9, flat out and paced at 700 and 2,000 kbit/s
  - 60 s each, three times
  - one run while casting
- If the numbers are low, a bench build (`--define NOMAD_BENCH=1`, which compiles) separates the card from the radio with `/bench/sd` and `/bench/blast`.
- **Where the result goes:** README:27, and the comments at `ino:879-882` and `:584`.

**Flashing** (Owner, about 1 h with both boards). The expected output for every method was checked against esptool 5.1.0's source.
- **esptool by hand:** `Connected to ESP32-S3`, four `Wrote … Hash of data verified.` lines, then `Hard resetting with a watchdog...`. Settings are kept.
- **`flash-nomad.sh`:** fix it first (§5).
- **`-merged.bin`:** **wipes NVS**: the admin password and the WiFi Mode network go, and you get first-time setup. The card is untouched. Confirm that `-merged.hex` keeps the settings.
- **esptool-js:** it ends in the boot loader; unplug and replug.
- **Trap:** `--after watchdog-reset` starts with a watchdog reset reason, which counts as a crash. Three of those in 5 minutes puts the unit in **safe mode**. Unplug between methods, and write down `reset_reason` each time.

**macOS build** (Agent fixes the scripts, S; Owner tests on Macs, M). Only `build.sh:1-242` runs on the Mac; the rest runs in the container. These would break even with Homebrew:
- **`declare -A` at :175:** fails under macOS's bash 3.2. Add a version check with a clear message.
- **`realpath -m` at :98-104:** GNU only. Use a portable helper.
- **:227 and :237:** no `--platform linux/amd64`, so Apple silicon gets an arm64 container and the toolchain fails. Pass it explicitly instead of relying on `DOCKER_DEFAULT_PLATFORM`.
- **`compare-dists.sh`:** uses `sha256sum`.

A macOS-14 CI job can run `test-plan.sh` and `--print-plan`. GitHub's Mac runners have no Docker, so the real build stays with you. Test checklist, on Intel and Apple silicon:
1. bash is 4 or later.
2. Rosetta is on in Docker Desktop.
3. `--print-plan` runs.
4. `test-plan.sh` passes 28 of 28.
5. Both boards build.
6. `compare-dists.sh` against a CI build of the same commit exits 0.
7. Flash from the Mac with esptool by hand.

**Future security fixes** (`docs/security-fixes/README.md`, "Future fixes"). Each item was checked against the code.
- **Before release** (firmware, about 2–3 days, Agent):

  | # | Fix |
  |---|---|
  | 1 | Multipart bodies grow without limit: one POST from any phone can stall or reboot Travel. |
  | 4 | Refuse plain-password login once proofs are in use: each PBKDF2 guess freezes streams for 0.5–1 s. |
  | 5 | POSTs with no body never get an answer. |
  | 14 | `nomadReadBlocked` passes `/Files/../config/...`. Only SdFat saves it today. |
  | 27 | Read-ahead copies after releasing its lock (one line). |
  | 39 | The signed-file trailer padding isn't checked. Fix before the first signed file exists. |
  | B4, B5 | See [Found along the way](#found-along-the-way-not-in-todomd) |
  | N5 | The Cast code ignores lock timeouts. |

- **Before release** (CI and pages):
  - B3 (Playwright in CI)
  - item 11: N64 and PS1 emulator cores load unpinned JavaScript from a CDN onto Travel's origin. Hide those systems unless the core is on the card, and add `connect-src 'self'`.
  - items 52 and 54: already in §1
- **First signed interface update:**
  - a strict CSP on every page (item 8; `admin.html` has 16 inline handlers)
  - remove the old `X-Admin-Token` (item 9)
  - sandbox `/Games` (item 7)
  - JSON escaping (item 13)
- **Later:**
  - verify the Chromecast's identity with Cast's device-auth challenge; Travel uses `setInsecure()` today (N3, M)
  - an owner for a cast, so not every visitor on the network can control it (N4)
  - WPA2/WPA3 transition mode on the hotspot
  - DLNA scan off the network task
  - lockout abuse, chat compaction, thermal throttling
  - the supply-chain roadmap
- **Close:** item 6 (map names are now escaped) and item 26 (largely fixed).

These parts of Play on TV checked out: no token or cookie goes to the receiver, device names can't inject markup, the cross-site check covers the cast routes, the saved TV address is admin-only and validated, and CORS is narrow.

---

## §9 Buying, support and other boards

**ESP32-P4: remove it** (Agent, S).
- What to delete:
  - the board IDs at `NomadUpdateConfig.h:48-51`
  - the 48 KB memory floor at `ino:561-565`, and its comment at :556-560
  - comment mentions in `NomadGuard.h:4`, `NomadZimServe.h:814`, `maps.html:297` and `nomad-epub-reader.js:276`
- Nothing depends on them, and the tests pass without them. Removing them also closes a trap: `--define NOMAD_BOARD_P4_NANO` would label an S3 image `p4-nano`.
- Supporting P4 properly would be L, plus hardware:
  - Upstream's P4 port is **CC BY-NC-SA**, so Travel can't merge it.
  - The pinned core 3.3.3 only runs on P4 chip revisions below v3, and v1.3 chips are reaching end of life.
  - Neither Waveshare P4 board has a screen, and Travel's first-run security depends on one.
  - The WiFi goes through an ESP32-C6 co-processor.
  - The SD slot, bootloader offset and partition table all differ.
- Add to todo.md: "reconsider when there's a GPL port, a v3 board with a screen, and a newer core."

**Buying links** (Owner decides, Agent edits). Plain links, with "Travel earns nothing from them":
- Boards: Waveshare's [ESP32-S3-LCD-1.47](https://www.waveshare.com/esp32-s3-lcd-1.47.htm) (USB-A) and [ESP32-S3-LCD-1.47B](https://www.waveshare.com/esp32-s3-lcd-1.47b.htm) (USB-C; not the "-M" version). The README links only the 1.47's wiki.
- Router: GL.iNet [Beryl 7](https://www.gl-inet.com/products/gl-mt3600be/) or the cheaper [Beryl AX](https://www.gl-inet.com/products/gl-mt3000/). Both run firmware 4.x, which handles hotel sign-in pages, has AP isolation per network, and has a USB-A port.
- Cast device: the Google TV Streamer, Google's only current device. It should support the Default Media Receiver; untested. A Chromecast with Google TV is discontinued but still supported. A Google TV stick also works.
- **README:121 is inaccurate:** the 1.47B also has an IMU and a battery header.

**Support and prebuilt units** (Owner).
- Recommendation: GitHub Sponsors or nothing for now; an agent adds `.github/FUNDING.yml` once you have an account.
- **Don't sell units yet.** Selling makes you the manufacturer:
  - GPL source obligations
  - consumer warranty law
  - in the EU: the radio equipment rules with a CE mark and their cybersecurity standard, RoHS, WEEE, and a responsible person in the EU
  - in the UK: PSTI
  - Only the 1.47 has an FCC grant.

---

## §10 The hotel setup

**The guide** (Agent writes it, S–M; Owner confirms on hardware).
- Put it in a new page, `docs/hotel-setup.md`. Link it from:
  - README:32
  - the README's nav bar
  - README:129
  - INSTALL.md:752-756
  - play-on-tv.md
- Outline (GL.iNet firmware 4.x terms, checked against GL.iNet's docs):
  1. **What you need.**
  2. **The router, once:**
     - Its own network name; same name on both bands, or join Travel to the 2.4 GHz one.
     - WPA2 or WPA2/WPA3.
     - AP isolation off on the main network (NETWORK → Subnet), and not the guest network.
     - Fixed addresses for Travel and the Chromecast.
  3. **Travel, once:**
     - Set the admin password.
     - WiFi Mode → join the router, and **tick "Reconnect on every boot"**.
     - Pages → Play on TV on.
  4. **The Chromecast, once:** join it to the router's network in Google Home.
  5. **On arrival:**
     1. Router: Repeater → the hotel's WiFi.
     2. Sign-in page: open any `http://` page on a phone joined to the router. If that fails, use login mode, MAC clone or "Camouflage". Use the room's Ethernet port if there is one.
     3. Plug Travel into the router.
     4. Chromecast on the TV's HDMI, with its own power adapter.
     5. On the phone: the QR code or `traveller.local` → a film → the TV button.
  6. **Troubleshooting:**
     - The unit is back on its own hotspot.
     - The TV list is empty: the guest network or isolation.
     - The TV shows an error: the sign-in page hasn't been passed.
     - Android won't open `.local`: use the QR code or `traveller.lan`.
     - The TV's HDMI input is locked.
- Date the page: GL.iNet's menu names change between firmware versions.

**Without a router.** Recommendation: **Travel should never join hotel WiFi directly.**
- It can't get past a sign-in page:
  - Routing a phone's sign-in through Travel would take an L-sized NAT design that the design rules forbid.
  - Copying a phone's MAC is brittle.
  - Showing the sign-in page's URL doesn't work, because the page approves whichever device opens it.
- Hotel networks usually keep devices apart anyway, so phones couldn't reach Travel and it couldn't find the Chromecast.
- On a shared network, any guest could browse the whole card, and the admin sign-in goes over plain HTTP.
- Proposed README text for Quick Start 10: "WiFi Mode is for a network you control: your travel router or your home. Don't join hotel WiFi directly…"
- Optionally (S), warn in the WiFi Mode popup when the chosen network is open.

**Defaults** (Owner decides, Agent changes them, S). Proposed `SD_Card_Template/.system-ui.json`:
```json
{"v":2,"hiddenPages":["cookbook","workshop","chat"],"downloadsDisabled":false,"uploadsDisabled":true,"motd":""}
```
- **Show** Translate, Maps and Archive: they matter abroad, and they only appear once the card has content for them. Show Games, for evenings in the room.
- **Keep hidden:** Cookbook (no kitchen), Workshop (3D printing) and Chat (everyone is in one room).
- **Play on TV:** keep it off until §2 passes. Later, offer a ticked box in the WiFi Mode popup instead.
- No test checks these defaults, and every suite passes with the change.
- Existing cards are unaffected: the file is only copied when a card is set up, and interface updates skip it.
- Text to update with it:
  - README:179
  - INSTALL.md:685-686 and 738-739
  - todo.md
  - `nomad_common.py:379-380` (in the card tools, so the zip needs rebuilding)

---

## Decisions for you

Each comes with a recommendation.

| Decision | Recommendation |
|---|---|
| Make the repository public | Yes; required for Pages and rulesets (B2) |
| Internal `Nomad*`/`NOMAD_*` names | Keep. Rename only user-visible strings. Optionally rename release files to `travel-…` before the tag |
| `SITE_NAME` on the release site | Plain "Travel" rather than "Travel (tunlezah/travel)" |
| Map packs | Option (b): no default server (reverses U §O3) |
| The original's images | Delete; replace the card posters |
| Rewrite git history to drop them | No |
| Case | Print and check RevG before designing anything |
| ESP32-P4 | Remove |
| Buying links | Plain links to Waveshare, GL.iNet and Google |
| Support or selling | Sponsors or nothing; no selling yet |
| Joining hotel WiFi directly | Never; say so in the README |
| Default pages | Show Translate, Maps, Archive and Games |
| card-tools macOS | Keep "untested" until someone with a Mac runs the checklist |

---

## Files the agents left

> **2026-11-28: these files are gone.** They were left in a cloud session's scratch folder, which
> didn't outlive the session, and none of them was committed. The rename patch and the §3 items
> 1–4 patch were applied (see the status at the top); the map-packs patch wasn't, and the
> scripts and screenshots would have to be made again.

These were in the session's scratch folder, which isn't durable:
`/tmp/claude-0/-home-user-travel/ab58f99d-d762-5ae9-b6dc-1a572b18b7a2/scratchpad/handoff/`

| File | What it is |
|---|---|
| `patches/rename.patch`, `rename.sh` | The repository rename: URLs, clone paths, `admin.js?v=69` |
| `patches/rename-leftovers-items1-4.patch` | §3 items 1–4. Rebuild the zip after applying |
| `patches/map-packs-option-b.patch` | §6 option (b) |
| `scripts/streambench.py`, `rangeserver.py` | The streaming-capacity load generator, and a mock server to try it on |
| `scripts/shoot.mjs` | Playwright screenshots of the card UI against a mock API |
| `scripts/make_draft.py`, `serve.py`, `cdp-flash.mjs` | The release dry run: a fake CI draft, a Pages-like server, and a headless flash-page check |
| `scripts/zipcase.py` | A check for file names that clash by letter case on macOS |
| `screens/travel-menu.png`, `travel-movies.png` | Sample card-UI screenshots |
| `screens/device-status-cards.png`, `device-main-screen.png` | Sample device-screen renders |

The three patches each apply cleanly to `abca5b4`. They overlap on `docs/INSTALL.md` and the card-tools zip, so apply them in order and rebuild the zip once at the end.
