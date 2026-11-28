# To do

What Travel still needs. The [README](README.md) only describes what Travel does today. Anything
it marks "from the first release" or "not yet" is listed here, along with everything that was
taken out of the README because Travel doesn't do it, or because it described the original
project rather than this one.

Sections are in rough priority order. Each item names the files involved.

---

## 1. The first release

**Status (2026-11-28):** Travel 1.0.0 and 1.0.1 are published, both on the **experimental**
channel, and the update site and flash page are live. What's left is trying a release on real
hardware and then pointing **stable**, the channel new units follow, at it. The full process is in
[docs/security-fixes/U-update-hosting-on-your-repo.md](docs/security-fixes/U-update-hosting-on-your-repo.md)
§4.9, and the owner steps in [docs/security-fixes/README.md](docs/security-fixes/README.md).

- [x] **Decide on the repository's name first.** Done on 2026-11-27: the repository is now
      `tunlezah/travel`, and the firmware, interface, release tools and docs point at
      `https://tunlezah.github.io/travel/`. `tools/updatecfg/check.sh` fails if the old name comes
      back. Renaming it again after the first release needs a release that points at the new
      address first (U §4.9, "If the repo or Pages goes away").
- [x] **Release blockers found on 2026-11-27, fixed:** every `--release` build failed on the
      placeholder-password check (the build stamp now says `appw=board`, and `--release` needs it);
      the draft release was titled "Nomad"; `publish.sh --channel` published before checking git
      could commit the channel. See [todo-plan.md](todo-plan.md).
- [x] **Make the repository public.** Done on 2026-11-28 (Pages, tag rulesets and environment
      branch rules need it on GitHub Free).
- [x] Make the signing keys: a primary and an offline backup (`python3 -I tools/nomadfw.py keygen`),
      then write `NomadReleaseKeys.h` with `nomadfw.py header --format fw-release` and commit it.
      Steps: [docs/building-and-verifying.md, "With your own signing key"](docs/building-and-verifying.md#with-your-own-signing-key).
      Done on 2026-11-28: `tunlezah-2026a` (primary, id `48d81a27654d0d3d`) and `tunlezah-2026b`
      (offline backup, id `1fdeadf36fe0dab5`), listed in the README.
- [x] Repository settings: Actions enabled; Pages → Source: GitHub Actions (HTTPS is automatic);
      immutable releases.
- [ ] Optional: a tag ruleset for `v*` (restrict creating, moving and deleting release tags to
      the admin). Immutable releases already lock a published release's tag.
- [x] Tag `v1.0.0` (Travel's first release, renumbered from 5.0.1 on 2026-11-28). CI builds both
      boards, checks reproducibility and makes a **draft** release. Then `v1.0.1`, with the QR code
      clear of the first-run strip (found on the first real unit).
- [x] Run `tools/release/publish.sh <tag> --channel experimental` on your own machine: it signs and
      publishes the release and moves the channel, and `.github/workflows/publish-channels.yml`
      deploys the update site and flash page. Done for v1.0.0 and v1.0.1 (with `--rebuild none`:
      CI's reproduce job rebuilt them identically).
- [ ] Try v1.0.1 on a real unit (flash page, first run, admin panel's Firmware shows key id
      `48d81a27654d0d3d`), then point **stable** at it:
      `python3 -I tools/release/assemble_site.py set-channel release/channels.json stable v1.0.1`,
      commit and push to main.
- [ ] Add the key ids to the release pages' notes (the admin panel says to compare them with
      the release page): `gh release edit <tag> --notes-file …`, and have CI's draft-release job
      write them.
- [ ] Test the flash page in a real browser with a real board (noted in docs/security-fixes/README.md
      under "Found while implementing phases 3–4").
- [x] Update the README (key ids, status badge, the "from the first release" notes) and
      [docs/INSTALL.md](docs/INSTALL.md) sections 1, 3, 10.1 and 10.2 for the release (2026-11-28).
- [ ] USB-flash each existing unit once, so it takes Travel's signed updates.

## 2. Play on TV on real hardware

**Why it matters:** Play on TV is the heart of the hotel setup the README describes, and it has
only run on a PC, against a scripted receiver and a fake Chromecast over real TLS
([docs/play-on-tv.md](docs/play-on-tv.md), "Status").

- [x] Before the hardware: discovery held to Travel's subnet and port 8009, the receiver's
      messages bounded and kept in PSRAM, failures logged, an admin-only `/api/cast/debug`, and a
      LAN rehearsal kit (`tools/casttest/fake_receiver.py --lan`, `tools/casttest/rehearse.sh`).
- [ ] Run the seven checks in [docs/play-on-tv.md, "On the device"](docs/play-on-tv.md#on-the-device-the-owners-checks):
      on a travel router with a real Chromecast, from an iPhone and an Android phone.
- [ ] Once it works, drop "hasn't been tried on a real Chromecast yet" from the README's status
      paragraph, and update the status line in docs/play-on-tv.md.

## 3. Small fixes left by the rename to Travel

Items 1 to 4 were done on 2026-11-27, along with the other places people saw "Nomad" (the
firmware's messages, downloads, the tools' help and errors, the card tools' user agent).

- [x] **`tools/flash-nomad.sh` waits for the wrong hotspot.** Line 79 greps `nmcli` for
      `^Nomad$`, but the default hotspot name is now `Travel` (`NOMAD_APP_NAME` in
      `firmware/JcorpNomadProject/NomadBrand.h`). After every successful flash it waits 100
      seconds and reports `AP did not return in 100s`. Match `Travel` (or read the name from
      `NomadBrand.h`), then remove the warning from docs/INSTALL.md section 7.3 and its
      troubleshooting row.
- [x] **`tools/card-tools/README.md`, line 382** reads "The Jcorp, Travel and Travel names": a
      search-and-replace slip. It should name Jcorp, Nomad and Travel.
- [x] **`LICENSING.md`** still talks about "Nomad" in its general sections ("Use Nomad for
      anything", "Sell Nomads you built", "whoever gets Nomad from you", "ship with Nomad").
      Its new "Travel's name and logo" section is right; the rest should say Travel where it
      means this project.
- [x] **`THIRD-PARTY-NOTICES.md`** opens with "covers Jcorp Nomad's/My own files" and "ship
      with Nomad". Say Travel, and drop the "My".
- [ ] Decide on internal names: the `firmware/JcorpNomadProject/` folder, `tools/flash-nomad.sh`,
      `~/.cache/nomad-toolchain`, the `nomad-<version>-<board>` build outputs, the `Nomad*` files
      and `NOMAD_*` macros. `NomadBrand.h` keeps them on purpose so changes from the original
      merge easily. If Travel won't take the original's changes any more, they can be renamed.
      That breaks build paths, CI, the docs and the release site, so do it in one change.

## 4. Photos and screenshots

**Why it matters:** the README shows only Travel's mark now. The photos and renders in the
repository are the original's (the cover shows "Jcorp_Nomad" on the screen and the original's
pine tree on the case), and LICENSING.md doesn't license them to other projects.

- [x] Every new card showed Jcorp's "JCORP MEDIA" poster (`placeholder.jpg` and five copies) and
      its tree (`Files/Logo.png`): replaced with Travel's (`brand/travel-poster.svg`) on 2026-11-27.
- [x] **A commercial recording on every card:** Rick Astley's "Never Gonna Give You Up" (by its ID3
      tags) was `Files/PlaceholderSong.mp3`, `Music/PlaceholderSong.mp3` and `Music/Demo Song.mp3`.
      Removed on 2026-11-27. The other sample music is Musopen's public-domain Bach Aria. The files
      are still in git history, which came from the original project's public repository.
- [ ] Photograph a Travel unit, ideally in the hotel setup (router, Travel, Chromecast and TV),
      and take screenshots of the home screen, a section, Play on TV's remote and the admin
      panel. Add them to the README.
- [ ] Decide whether to delete the original's images from the repository: `NomadCoverMK4v2.png`,
      `NomadCoverMk5.jpg`, `NomadMk4Explode.png`, `NomadMk5Explode.jpg`, `NomadMk5Printed.jpg`,
      `NomadMk5Scan.gif`, `NomadMk5Spin.gif`, `NomadMk5Update.gif`, `NomadNewScreen.png`.
      LICENSING.md names three of them; update it if they go. `docs/Nomad Technical Diagram.png`
      may be the original's too: check it.

## 5. The case

**Why it matters:** the README used to describe, with photos, a case that slides together front
to back. Its files aren't in this repository. `case/` only has the older Mk4 RevG parts.

- [ ] Check that `case/NomadMk4_RevG_Bottom.stl`, `NomadMk4_RevG_USB-A_Top.stl` and
      `NomadMk4_RevG_USB-C_Top.stl` print and fit both boards, and photograph them. Or design
      Travel's own case, perhaps one that sits next to a travel router.
- [ ] Rename the files to drop "Nomad".

## 6. Map packs download from the original's server

**Why it matters:** the card tools' **Download map packs** job fetches its pack list from the
original author's server by default. The README now only mentions building packs yourself.

- [ ] Host Travel's own pack catalogue (`tools/card-tools/map_catalog.py` builds one, for
      example on this repository's Pages site), or make the download job require
      `NOMAD_PACKS_INDEX` and say so.
- [ ] Files involved: `tools/card-tools/map_packs.py` (the default `INDEX`, line 53),
      `tools/card-tools/map_catalog.py` (its docstring), `tools/card-tools/tests/test_map_packs.py`
      (asserts the old URL) and `tools/card-tools/README.md` (line 186).
- [ ] Rebuild `SD_Card_Template/Travel-Card-Tools.zip` afterwards (`tools/card-tools/build-zip.sh`).

## 7. The card tools' README

**Why it matters:** `tools/card-tools/README.md` is linked from the README, and still describes
the original in places.

- [ ] Drop the notes about firmware 4.8 and "the experimental branch" (lines 41, 157 and 261):
      every Travel build has those features.
- [ ] Point the map packs at section 6's answer (line 186).
- [ ] Decide how to credit the original's Nomad Tools (line 383) in line with the README: one
      line, or a pointer to LICENSING.md.
- [ ] macOS is marked "untested" (line 8): test it, or keep the note.

## 8. Claims to measure or test on this build

**Why it matters:** these were in the README, or are in docs/INSTALL.md, but haven't been checked
on Travel's build or on real hardware.

- [ ] **Streaming capacity.** The README used to quote the original's measurement: about 8 to 9
      Mbit/s in total, 4 films at full quality or 8 at 480p. It wasn't measured on Travel,
      which adds work to every request (sign-in checks, host checks, sandbox headers) and now
      Play on TV. Measure it, on the hotspot and through a travel router, and put the figure
      back. The README now says only "up to eight" devices: the firmware's limit
      (`MAX_CLIENTS 8`).
- [ ] **Flashing.** docs/INSTALL.md section 7 (esptool by hand, `tools/flash-nomad.sh`, the
      fresh install with `-merged.bin`, esptool-js in the browser) follows the scripts and
      esptool's documentation, but none of it was run against a board. Flash a real board with
      each method.
- [ ] **macOS build.** docs/INSTALL.md section 5.3 (Docker, Homebrew bash and coreutils,
      `DOCKER_DEFAULT_PLATFORM` on Apple silicon) is untested. Try it on an Intel Mac and an
      Apple-silicon Mac.
- [ ] The remaining items in docs/security-fixes/README.md, "Future fixes". On 2026-11-27 the
      ones to do before the first release were fixed (multipart caps, plain-password login,
      empty-body routes, `..` reads, the read-ahead copy, trailer padding, the emulator CDN, the
      browser tests in CI), and the list gained what was found along the way.
- [ ] **WebKit in CI.** The browser tests run in a pinned Chromium; iPhones use WebKit.

## 9. Buying, support and other boards

**Why it matters:** the README used to send people to the original's store for prebuilt units,
its donation page, and its affiliate links for the parts. It also sent people to other projects
for other boards. All of that was removed.

- [ ] Decide whether Travel links to places to buy the boards, a travel router and a Chromecast
      (plain links, not someone else's affiliate links). The README lists the board names,
      Waveshare's wiki, and "a GL.iNet" as the router docs/play-on-tv.md was designed with.
- [ ] Decide whether Travel offers prebuilt units or a way to support it.
- [ ] Other boards: the firmware still has ESP32-P4 branches (`NOMAD_BOARD_P4_NANO` and
      `CONFIG_IDF_TARGET_ESP32P4` in `firmware/JcorpNomadProject/NomadUpdateConfig.h`) but no
      build target in `tools/build.sh`. Remove them, or support a P4 board properly.

## 10. The hotel setup

**Why it matters:** the README now says Travel is built for hotel rooms and describes two ways
to use it. These are the gaps in that story. They're suggestions to confirm, not decisions.

- [ ] **A step-by-step hotel setup guide.** docs/play-on-tv.md sketches the setup (hotel WiFi →
      travel router → Travel and a Chromecast) but doesn't walk through it: setting up the
      router once (its own network name, AP isolation off, Travel on the main network, not the
      guest one), getting the router past a hotel's sign-in page, putting Travel in WiFi Mode on
      it, setting up the Chromecast once, and what to do on arrival. Write it (a section in
      docs/INSTALL.md, or its own page) and link it from the README's "Made for hotel rooms".
- [x] **Plugged in with the router.** WiFi Mode tried for 20 s and then ran the hotspot until
      unplugged, likely before a router switched on at the same moment had its WiFi up. Just
      plugged in, with "Reconnect on every boot" ticked, it now waits up to 90 s (2026-11-27).
      Confirm it with a real router.
- [ ] **The WiFi Mode popup says "A guest network is still the better choice"** (`admin.html`),
      but a guest network keeps Travel from the Chromecast. Reword it with the guide.
- [ ] **Without a router.** Play on TV is off in hotspot mode, because a Chromecast needs the
      internet. WiFi Mode joins a network with a name and password only, so it can't get past a
      hotel network's sign-in page, and hotel networks often keep devices apart. So without a
      router, the hotel TV is out and Travel is for phones, tablets and laptops. The README says
      so. Decide whether that's enough, or whether Travel should ever join hotel WiFi directly.
- [ ] **Defaults.** Decide which pages a new card shows first for travel. Today Games, Maps,
      Archive, Translate, Cookbook, Workshop and Chat start hidden
      (`SD_Card_Template/.system-ui.json`), and Play on TV is off. Translate and Maps, for
      example, may matter more abroad than at a campsite.
