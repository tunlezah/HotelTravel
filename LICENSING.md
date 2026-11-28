# Licensing

Travel is a fork of Jcorp Nomad under its own name. Jcorp Nomad, and so Travel, is free software under the **GNU General Public License, version 3 or later**
(GPL-3.0-or-later). The full text is in [LICENSE](LICENSE).

| What | License |
|---|---|
| Firmware, web interface, card tools, scripts, documentation | GPL-3.0-or-later |
| Case models (`*.stl`) | CC BY-SA 4.0 |
| The Jcorp and Jcorp Nomad names, logos and product photos | Not licensed, see [Name and logo](#name-and-logo) |
| The Travel name and logo (`brand/` and the images made from it) | Not licensed, see [Travel's name and logo](#travels-name-and-logo) |
| Other people's code and media that ship with Travel | Their own licenses, see [THIRD-PARTY-NOTICES.md](THIRD-PARTY-NOTICES.md) |

---

## What you can do

- Use Travel for anything, at home, in a classroom, at work.
- Build your own, change it, and share your changes.
- Sell Travel units you built, with or without changes. Take two emulator cores off the cards you
  sell first: Genesis Plus GX and Snes9x forbid commercial use (see
  [THIRD-PARTY-NOTICES.md](THIRD-PARTY-NOTICES.md#emulators-sd_card_templateemulatorjs)).

## What you have to do

The GPL has one main rule: whoever gets Travel from you gets the same freedoms you got.

- **Keep the notices.** Leave the copyright and license notices in place, and say what you changed.
- **Share the source when you share the firmware.** If you pass on a Travel unit, a card or a firmware
  file, the person getting it also gets the source for exactly that version, under GPL-3.0. If
  you didn't change anything, a link to the matching release here is enough. If you did, it's
  your changed source.
- **Don't lock it down.** Anyone who owns a Travel unit has to be able to put their own build of the
  firmware on it. Flashing over USB already allows that, so leave it open.
- **Your changes stay GPL.** Anything built from Travel's code is GPL-3.0 too. You can't make a
  closed version of it.

There's no warranty. See sections 15 and 16 of the license.

---

## Name and logo

The GPL covers the code, not the names. Under section 7(e) of the license, it gives no rights to
use "Jcorp", "Jcorp Nomad" or "Jcorp Tech" as names, or the Jcorp and Nomad logos. These are
trademarks of Jcorp Tech.

**Fine without asking:**

- Running and sharing unchanged copies of the firmware and card files, logos and all.
- Saying what your project is based on: "built on Jcorp Nomad", "a Jcorp Nomad fork", "works
  with Nomad cards".
- Talking about Nomad, reviewing it, making videos about it.

**Not without asking:**

- Calling your own build, fork or product "Jcorp Nomad", or a name that could be mistaken for
  it (like "Nomad Media Server").
- Selling devices, changed or not, with the Jcorp or Nomad logo on the device, the box, the
  listing or the boot screen.
- Saying or implying your product is made, sold or supported by Jcorp Tech.

If you sell units or share a changed version, give it your own name and swap out the logo
files. In this fork that is the name in `firmware/JcorpNomadProject/NomadBrand.h` and
`SD_Card_Template/theme-boot.js`, and the logo: its sources in `brand/`, and the files made from
them, `SD_Card_Template/Logo.png`, `SD_Card_Template/favicon.ico`, the placeholder poster
(`SD_Card_Template/placeholder.jpg` and its copies, listed in `brand/README.md`) and the
screen's images in `firmware/JcorpNomadProject/nomad_status_icons.c` (`tools/screen/icongen.py`
makes those). The product photos and renders in the repository's root (`NomadCoverMK4v2.png`,
`NomadCoverMk5.jpg`, `NomadMk4Explode.png`, `NomadMk5Explode.jpg`, `NomadMk5Printed.jpg`,
`NomadMk5Scan.gif`, `NomadMk5Spin.gif`, `NomadMk5Update.gif`, `NomadNewScreen.png`) and
`docs/Nomad Technical Diagram.png` are Jcorp Nomad's and show its name and logo. They aren't
licensed for other uses, and Travel's README doesn't use them.

## Travel's name and logo

This fork is called Travel, and its logo (a carry-on case with a play button) was made for it:
the sources are in `brand/`. The same rules as for Jcorp's apply to them: the GPL doesn't cover
them, so use your own name and logo for a changed version you share or sell. Saying your project
is based on Travel, or talking about it, is fine.

Not sure if something's OK? Just ask.

---

## Additional permission for the ESP32 SDK

The firmware is built with Espressif's ESP-IDF and Arduino-ESP32, which include some
libraries (WiFi, Bluetooth, the radio) that Espressif only ships as compiled binaries. This
permission, under section 7 of the license, makes it clear a Travel firmware can always be shared:

> If you modify this Program, or any covered work, by linking or combining it with Espressif's
> ESP-IDF or Arduino-ESP32 (or a modified version of those), including their binary-only
> libraries, the licensors of this Program grant you additional permission to convey the
> resulting work. Corresponding Source for a non-source form of such a combination shall include
> the source code for the parts of those libraries that is publicly available, as well as that
> of the covered work.

---

## Contributions

Pull requests are welcome. By sending one you agree it's released under the same license as the
files it changes: GPL-3.0-or-later for code and docs, CC BY-SA 4.0 for case models.

## Older versions

Releases before this file was added were published under CC BY-NC-SA 4.0, and copies of them
stay under that license. Everything from this release on is under the terms above.
