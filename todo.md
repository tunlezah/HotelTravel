# To do

What this fork still needs. The [README](README.md) only describes what the fork does today.
Anything it marks "from the first release" or "not yet" is listed here, along with everything
that was taken out of the README because this fork doesn't do it, or because it described the
original project rather than this one.

Sections are in rough priority order. Each item names the files involved.

---

## 1. The first release

**Why it matters:** until this is done, several things the README describes don't work:

- over-the-air firmware updates are refused, because `firmware/JcorpNomadProject/NomadReleaseKeys.h`
  is a placeholder with no keys (`NOMAD_FW_KEY_COUNT 0`)
- interface updates from the admin panel have nothing to install
- the browser flash page, [tunlezah.github.io/nomad/flash](https://tunlezah.github.io/nomad/flash/), isn't live
- the README's "Moving a Nomad to this fork's updates" has no key ids to compare against
- the README's status badge says pre-release

No `v*` tag or release exists yet. The full process is in
[docs/security-fixes/U-update-hosting-on-your-repo.md](docs/security-fixes/U-update-hosting-on-your-repo.md)
§4.9, and the owner steps in [docs/security-fixes/README.md](docs/security-fixes/README.md).

- [ ] Make the signing keys: a primary and an offline backup (`python3 -I tools/nomadfw.py keygen`),
      then write `NomadReleaseKeys.h` with `nomadfw.py header --format fw-release` and commit it.
      Steps: [docs/building-and-verifying.md, "With your own signing key"](docs/building-and-verifying.md#with-your-own-signing-key).
- [ ] Repository settings: Actions enabled; Pages → Source: GitHub Actions, Enforce HTTPS;
      immutable releases; a ruleset protecting `v*` tags.
- [ ] Tag `v5.0.1` (the version in `firmware/JcorpNomadProject/NomadUpdateConfig.h`). CI builds
      both boards, checks reproducibility and makes a **draft** release.
- [ ] Run `tools/release/publish.sh v5.0.1` on your own machine. It rebuilds, signs and publishes
      the release. Then set the channel in `release/channels.json` so
      `.github/workflows/publish-channels.yml` deploys the update site and flash page.
- [ ] Test the flash page in a real browser with a real board (noted in docs/security-fixes/README.md
      under "Found while implementing phases 3–4").
- [ ] Update the README: the key ids in "Moving a Nomad to this fork's updates", the status
      badge, and the "from the first release" notes in the intro, Features, "Getting the
      firmware" and Quick Start step 1. Update [docs/INSTALL.md](docs/INSTALL.md) sections 1, 3 and
      10.1 the same way.
- [ ] USB-flash each existing unit once, so it takes this fork's signed updates.

## 2. This fork's own name and logo

**Why it matters:** [LICENSING.md](LICENSING.md) says a changed version needs its own name and
logo, and "Nomad" plus the pine-tree logo belong to the original author. The README uses
"Nomad" as a working name.

- [ ] Choose the name. Change it in both places together: `NOMAD_APP_NAME` in
      `firmware/JcorpNomadProject/NomadBrand.h` and `NOMAD_BRAND` in
      `SD_Card_Template/theme-boot.js`. This also changes the hotspot's default name, the name
      TVs list and the OPDS catalogue's title.
- [ ] Replace the original's logo, which is still on every card and on the boot screen:
      `SD_Card_Template/Logo.png` (the pine tree, which also says "camping"),
      `SD_Card_Template/favicon.ico` and the boot screen image
      `firmware/JcorpNomadProject/ui_img_1859342711.c`. The QR-code option on the main screen
      replaces the same logo.
- [ ] Update the README's title and first paragraph with the new name.
- [ ] Decide whether the device's own names change too (`nomad.local`, `nomad.lan`,
      `nomad.home`, `nomad.home.arpa`; listed in the README under "What this fork changes").
- [ ] `LICENSING.md` and `THIRD-PARTY-NOTICES.md` are still the original's text (written as
      "Jcorp Nomad", "Just ask", "Jcorp Nomad's/My own files"). Add this fork's copyright
      line and how to contact you, and keep the original's notices.
- [ ] Decide on internal names: the `firmware/JcorpNomadProject/` folder, the `Nomad*` files
      and `NOMAD_*` macros. `NomadBrand.h` keeps them on purpose so changes from the original
      merge easily. If this fork won't take the original's changes any more, they can be
      renamed. That breaks build paths, CI and the docs, so do it in one change.

## 3. Photos and screenshots

**Why it matters:** the README has no pictures now. The images in the repository are the
original's product photos and renders (the cover shows "Jcorp_Nomad" on the screen and the pine
tree on the case), and LICENSING.md doesn't license them to other projects.

- [ ] Take photos of this fork's unit, and screenshots of the home screen, a section and the
      admin panel (the redesign, R stages 1–6). Add them to the README.
- [ ] Decide whether to delete the original's images from the repository: `NomadCoverMK4v2.png`,
      `NomadCoverMk5.jpg`, `NomadMk4Explode.png`, `NomadMk5Explode.jpg`, `NomadMk5Printed.jpg`,
      `NomadMk5Scan.gif`, `NomadMk5Spin.gif`, `NomadMk5Update.gif`, `NomadNewScreen.png`.
      LICENSING.md names three of them; update it if they go. `docs/Nomad Technical Diagram.png`
      may be the original's too: check it.

## 4. The case

**Why it matters:** the README used to describe, with photos, a case that slides together front
to back. Its files aren't in this repository. `case/` only has the older Mk4 RevG parts.

- [ ] Check that `case/NomadMk4_RevG_Bottom.stl`, `NomadMk4_RevG_USB-A_Top.stl` and
      `NomadMk4_RevG_USB-C_Top.stl` print and fit both boards, and photograph them. Or design a
      case of this fork's own, perhaps one suited to a travel bag.
- [ ] Rename the files to drop "Nomad" once the name is chosen (section 2).

## 5. Map packs download from the original's server

**Why it matters:** the card tools' **Download map packs** job fetches its pack list from the
original author's server by default. The README now only mentions building packs yourself.

- [ ] Host this fork's own pack catalogue (`tools/card-tools/map_catalog.py` builds one, for
      example on this repository's Pages site), or make the download job require
      `NOMAD_PACKS_INDEX` and say so.
- [ ] Files involved: `tools/card-tools/map_packs.py` (the default `INDEX`),
      `tools/card-tools/map_catalog.py` (its docstring), `tools/card-tools/tests/test_map_packs.py`
      (asserts the old URL) and `tools/card-tools/README.md` (says where packs come from).
- [ ] Rebuild `SD_Card_Template/Nomad-Card-Tools.zip` afterwards (`tools/card-tools/build-zip.sh`).
      It matches `tools/card-tools/` today.

## 6. The card tools' README

**Why it matters:** `tools/card-tools/README.md` is linked from the README, and still describes
the original: "need Nomad 4.8 (the experimental branch for now)", "Menu Pages before 4.8", the
original's map server, and a license note about "the Jcorp and Nomad names".

- [ ] Rewrite it for this fork: drop the 4.8/experimental notes, point the map packs at
      section 5's answer, and match the license wording to the README's.
- [ ] macOS is marked "untested": test it, or keep the note.

## 7. Claims to measure or test on this fork

**Why it matters:** these were in the README, or are in docs/INSTALL.md, but haven't been checked
on this fork's build or on real hardware.

- [ ] **Streaming capacity.** The README used to quote the original's measurement: about 8 to 9
      Mbit/s in total, 4 films at full quality or 8 at 480p. It wasn't measured on this fork,
      which adds work to every request (sign-in checks, host checks, sandbox headers). Measure
      it and put the figure back. The README now says only "up to eight" devices: the
      firmware's limit (`MAX_CLIENTS 8`).
- [ ] **Flashing.** docs/INSTALL.md section 7 (esptool by hand, `tools/flash-nomad.sh`, the
      fresh install with `-merged.bin`, esptool-js in the browser) follows the scripts and
      esptool's documentation, but none of it was run against a board. Flash a real board with
      each method.
- [ ] **macOS build.** docs/INSTALL.md section 5.3 (Docker, Homebrew bash and coreutils,
      `DOCKER_DEFAULT_PLATFORM` on Apple silicon) is untested. Try it on an Intel Mac and an
      Apple-silicon Mac.
- [ ] The remaining items in docs/security-fixes/README.md, "Future fixes".

## 8. Buying, support and other boards

**Why it matters:** the README used to send people to the original's store for prebuilt units,
its donation page, and its affiliate links for the parts. It also sent people to other projects
for other boards. All of that was removed.

- [ ] Decide whether this fork links to places to buy the boards (plain links, not someone
      else's affiliate links). The README lists the board names and Waveshare's wiki only.
- [ ] Decide whether this fork offers prebuilt units or a way to support it.
- [ ] Other boards: the firmware still has ESP32-P4 branches (`NOMAD_BOARD_P4_NANO` and
      `CONFIG_IDF_TARGET_ESP32P4` in `firmware/JcorpNomadProject/NomadUpdateConfig.h`) but no
      build target in `tools/build.sh`. Remove them, or support a P4 board properly.

## 9. The hotel direction

**Why it matters:** the README says this fork is built for travel and hotel rooms, not camping.
These are gaps found while checking the code, plus questions to settle. They are suggestions,
not decisions.

- [ ] **Hotel WiFi sign-in pages.** WiFi Mode joins a network with a name and password only.
      It has no way past a hotel network's sign-in (captive portal) page, so in most hotels
      only the hotspot works. Decide whether to support signing in (for example through a phone
      on Nomad's hotspot), or say in the README that hotels mean hotspot mode.
- [ ] **Hotel networks keep devices apart.** Many isolate clients, so even after joining,
      phones on the hotel network may not reach Nomad and TVs won't find it over DLNA. Test
      WiFi Mode on a network with client isolation on.
- [ ] **The hotel TV.** Hotel TVs rarely join outside networks or play DLNA. Decide how (or
      whether) a hotel TV should play Nomad's media, or say "phones, tablets and laptops".
- [ ] **Defaults.** Decide which pages a new card shows first for travel. Today Games, Maps,
      Archive, Translate, Cookbook, Workshop and Chat start hidden
      (`SD_Card_Template/.system-ui.json`). Translate, for one, may matter more abroad than at a
      campsite.
