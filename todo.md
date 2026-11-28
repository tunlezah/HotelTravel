# To do

What Travel still needs. The [README](README.md) only describes what Travel does today. Anything
it marks "not yet" or "so far" is listed here, along with everything that was taken out of the
README because Travel doesn't do it, or because it described the original project rather than
this one.

Sections are in rough priority order. Each item names the files involved.

---

## 1. Releases

**Where it stands (2026-11-28):** Travel 1.0.0 and 1.0.1 are published, signed, on the
**experimental** channel. The update site and the browser flash page are live at
[tunlezah.github.io/travel](https://tunlezah.github.io/travel/), and the README and
docs/INSTALL.md describe them. The **stable** channel points at nothing, and a new unit follows
stable, so until a release goes there, a unit's admin has to switch it to experimental to get
updates from the admin panel. The process is in
[docs/building-and-verifying.md, "How a release is made"](docs/building-and-verifying.md#how-a-release-is-made),
and in full in
[docs/security-fixes/U-update-hosting-on-your-repo.md](docs/security-fixes/U-update-hosting-on-your-repo.md)
§4.9.

- [x] **Decide on the repository's name first.** Done on 2026-11-27: the repository is now
      `tunlezah/travel`, and the firmware, interface, release tools and docs point at
      `https://tunlezah.github.io/travel/`. `tools/updatecfg/check.sh` fails if the old name comes
      back. Renaming it again after the first release needs a release that points at the new
      address first (U §4.9, "If the repo or Pages goes away").
- [x] **Release blockers found on 2026-11-27, fixed:** every `--release` build failed on the
      placeholder-password check (the build stamp now says `appw=board`, and `--release` needs it);
      the draft release was titled "Nomad"; `publish.sh --channel` published before checking git
      could commit the channel. See [todo-plan.md](todo-plan.md).
- [x] **Make the repository public.** Done by 2026-11-28 (Pages needs it on GitHub Free).
- [x] Make the signing keys: a primary and an offline backup (`python3 -I tools/nomadfw.py keygen`),
      then write `NomadReleaseKeys.h` with `nomadfw.py header --format fw-release` and commit it.
      Steps: [docs/building-and-verifying.md, "With your own signing key"](docs/building-and-verifying.md#with-your-own-signing-key).
      Done on 2026-11-28: `tunlezah-2026a` (primary, id `48d81a27654d0d3d`) and `tunlezah-2026b`
      (offline backup, id `1fdeadf36fe0dab5`). The README lists them.
- [ ] **Repository settings: turn on the tag ruleset.** Actions run, Pages deploys from Actions
      (`publish-channels.yml`), and the releases are immutable. A `v*` tag ruleset exists, but on
      2026-11-28 its enforcement was **disabled**, so it protects nothing: Settings → Rules →
      Rulesets → `v*` → Enforcement status: Active (restrict creations, updates and deletions;
      block force pushes; Repository admin may bypass). Also check Settings → Environments →
      `github-pages` → Deployment branches: `main` only.
- [x] Tag `v1.0.0` (Travel's first release, renumbered from 5.0.1). Done on 2026-11-28, once
      `tools/build/test-plan.sh` passed on a tag build (dc8d985). The release tests then turned
      main red, because they assumed nothing had been released; fixed in 9132f2f.
- [x] Run `tools/release/publish.sh` and set the channel. Done on 2026-11-28: v1.0.0, then
      **v1.0.1** (the first real unit's fix: the first-run join strip covered the QR code), both
      on experimental. `publish-channels.yml` deployed the site and flash page.
- [x] Update the README and docs/INSTALL.md for the release: the key ids, the badge, the browser
      flasher, the Releases page, updating and the update channel (2026-11-28).
- [ ] **Put a release on stable.** Once 1.0.1 (or a later one) has been tested on both boards:
      `python3 -I tools/release/assemble_site.py set-channel release/channels.json stable v1.0.1`,
      commit to main, and `publish-channels.yml` redeploys the site. Then update the README's
      badge and its "Updating" section, and docs/INSTALL.md sections 1, 3, 10.1 and 10.2, which
      tell people to switch their unit to experimental.
- [ ] **Release notes.** CI creates releases with no notes, so 1.0.0 and 1.0.1 have none. Add what
      changed and the key ids with `gh release edit v1.0.1 --notes-file …` (immutable releases still
      allow editing notes), and consider having `publish.sh` write them.
- [ ] Test the flash page in a real browser with a real board, both boards, "Erase device"
      unticked, and check the settings survive (noted in docs/security-fixes/README.md under
      "Found while implementing phases 3–4").
- [ ] USB-flash each existing unit once, so it takes Travel's signed updates. Units on builds from
      before 1.0.0 report 5.0.1 and have no keys, so they can't take 1.0.x over the air.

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
firmware's messages, downloads, the tools' help and errors, and "for Jcorp Nomad" in the card
tools' user agents; four still start with `nomad-card-tools`, an internal name like those in
the last item).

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
      `docs/Nomad Technical Diagram.png` is the original's too (titled "Jcorp Nomad PCB").
      LICENSING.md names all ten; update it if they go.
- [ ] **Sample media with no recorded source.** These came from the original's card template,
      which didn't say where they came from: `Movies/The Phantom of The Opera.mp4` and its
      poster, the placeholder clips in `Movies/`, `Shows/` and `Files/`,
      `Books/All Top Comics 6.cbz` and its cover, `Books/PlaceholderEbook.pdf` and the cat photos
      in `Gallery/`. Confirm each one's source and licence and add it to THIRD-PARTY-NOTICES.md,
      or replace it with something whose source is known (the 1925 *Phantom of the Opera* and
      Golden Age comics are often public domain in the US, but check).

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
      (asserts the old URL) and `tools/card-tools/README.md` (line 182).
- [ ] Rebuild `SD_Card_Template/Travel-Card-Tools.zip` afterwards (`tools/card-tools/build-zip.sh`).
- [ ] **Credit OpenStreetMap in Maps.** Packs built with the card tools are OpenStreetMap data
      (ODbL), but the Maps page (`SD_Card_Template/maps.html`) shows no "© OpenStreetMap
      contributors". THIRD-PARTY-NOTICES.md mentions it now; the page should too, on the map.

## 7. The card tools' README

**Why it matters:** `tools/card-tools/README.md` is linked from the README, and still describes
the original in places.

- [x] Drop the notes about firmware 4.8 and "the experimental branch": every Travel build has
      those features. Done on 2026-11-28, with the other errors found then: the format job names
      the card `Travel`, not `NOMAD`; Korean, Polish and Turkish translate into English only; up
      to 160 map regions, not 64; and how to give a tool the card's path.
- [ ] Point the map packs at section 6's answer (line 182).
- [ ] Decide how to credit the original's Nomad Tools (line 381) in line with the README: one
      line, or a pointer to LICENSING.md.
- [ ] macOS is marked "untested" (lines 7–8): test it, or keep the note.
- [ ] **The screenshots** in `tools/card-tools/docs/screens/` show "Nomad Card Tools" and the
      original's wording; the tools now say "Travel Card Tools". Nothing regenerates them. The
      card picker also still marks a card "★ NOMAD" (`nomad_common.py`).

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
- [ ] **Two emulator cores on every card forbid commercial use** (found 2026-11-28):
      `genesis_plus_gx` (Genesis, Master System: "may not be sold, nor may they be used in a
      commercial product or activity") and `snes9x` (SNES: non-commercial only), in
      `SD_Card_Template/EmulatorJS/data/cores/`. LICENSING.md, THIRD-PARTY-NOTICES.md and the
      README now tell anyone selling units to take them off. Decide whether to keep them in the
      card template, or swap them for freely licensed cores (check each candidate's licence, as
      several of the usual SNES and Sega cores have the same restriction, and that EmulatorJS
      has a build of it).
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
