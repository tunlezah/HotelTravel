# Third-party notices

[LICENSING.md](LICENSING.md) covers Travel's own files and content, including what it keeps from Jcorp Nomad: the firmware,
the web interface, the case and the documentation. The components below are other people's work.
They ship with Travel under their own licences, which Travel's licence does not change.

## Firmware

Compiled into the firmware image.

| Component | Version | Licence |
|---|---|---|
| [Arduino core for ESP32](https://github.com/espressif/arduino-esp32) | 3.3.3 | LGPL-2.1 |
| [ESP-IDF](https://github.com/espressif/esp-idf) (via the Arduino core) | as bundled | Apache-2.0 |
| [ESP Async WebServer](https://github.com/ESP32Async/ESPAsyncWebServer) (`firmware/JcorpNomadProject/src/AsyncWebServer/`, with Jcorp Nomad's request limits, licence text and changes beside it) | 3.12.1 | LGPL-3.0 |
| SHA-1 backport inside it (`src/AsyncWebServer/BackPort_SHA1Builder.*`), from mbed TLS / Espressif | | Apache-2.0 |
| [Async TCP](https://github.com/ESP32Async/AsyncTCP) | 3.6.0 | LGPL-3.0 |
| [ArduinoJson](https://github.com/bblanchon/ArduinoJson) | 7.3.0 | MIT |
| [SdFat](https://github.com/greiman/SdFat) | 2.3.0 | MIT |
| [LVGL](https://github.com/lvgl/lvgl) | 8.3 | MIT |
| Montserrat and Font Awesome symbols, LVGL's built-in fonts | | OFL-1.1 |
| [Roboto](https://github.com/googlefonts/roboto) Bold, the boot screen's text (`ui_font_Font1.c`, `ui_font_Font2.c`) | 2011 | Apache-2.0 |
| [Roboto](https://fonts.google.com/specimen/Roboto) Bold and Medium, the status pages' text (`nomad_status_fonts.c`, from `tools/screen/fontgen.py`) | 2011 The Roboto Project Authors | OFL-1.1 |
| [Material Symbols](https://github.com/google/material-design-icons), the status pages' icons (`nomad_status_icons.c`; sources and list in `tools/screen/icons/`) | Google | Apache-2.0 |
| [Material Design Icons](https://pictogrammers.com/library/mdi/) micro-sd and usb, the status pages' card and USB icons (same files) | Pictogrammers | Apache-2.0 |
| [XZ Embedded](https://github.com/tukaani-project/xz-embedded) (`firmware/JcorpNomadProject/src/xz/`, for archives made before 2021, licence text beside it) | v2024-12-30 | 0BSD |
| [Zstandard](https://github.com/facebook/zstd) decoder (`firmware/JcorpNomadProject/src/zstd/`, the release's lib/ decoder sources in one file, licence text beside it) | 1.5.7 | BSD-3-Clause (chosen from its BSD/GPLv2 dual licence) |

The firmware's complete source is this repository, so anyone can rebuild it against
modified versions of the LGPL libraries. Espressif's WiFi and radio libraries come with the
Arduino core as compiled binaries, under Espressif's own licence; LICENSING.md covers how they
sit with Travel's GPL.

## Web interface (`SD_Card_Template/assets/`, unless the row says otherwise)

| File | Project | Licence |
|---|---|---|
| `jquery.min.js` | jQuery 3.6.0 | MIT |
| `epub.min.js` | [epub.js](https://github.com/futurepress/epub.js) 0.3.x (pre-0.3.89); Travel's own `nomad-epub-guard.js` cleans each chapter it shows | BSD-2-Clause |
| `jszip.min.js` | JSZip 3.10.1 | MIT (dual MIT / GPL-3.0; used under MIT) |
| `pdf.min.js`, `pdf.worker.min.js` | [PDF.js](https://github.com/mozilla/pdf.js) 3.11.174 (build/, modern), Mozilla Foundation; run with `isEvalSupported: false` | Apache-2.0 |
| `plyr.min.js`, `plyr.css`, `plyr.svg` | [Plyr](https://github.com/sampotts/plyr) 3.7.8 | MIT |
| `leaflet/` | Leaflet 1.9.4 | BSD-2-Clause |
| `leaflet/protomaps-leaflet.js` | [protomaps-leaflet](https://github.com/protomaps/protomaps-leaflet) 5.1.0 | BSD-3-Clause |
| `maps/maplibre-gl*` | [MapLibre GL JS](https://github.com/maplibre/maplibre-gl-js) 6.11.2 | BSD-3-Clause |
| `maps/pmtiles.js` | [PMTiles](https://github.com/protomaps/PMTiles) 4.5.0 | BSD-3-Clause |
| `maps/basemaps.js` | [@protomaps/basemaps](https://github.com/protomaps/basemaps) 5.7.2 | BSD-3-Clause; the style is CC0-1.0, the Mapzen/Tilezen parts MIT |
| `maps/sprites/` | Protomaps basemaps assets, icons from Mapzen | MIT |
| `maps/fonts/` | Noto Sans glyphs | OFL-1.1 |
| `pako.min.js` | [pako](https://github.com/nodeca/pako) 2.1.0 | MIT and Zlib |
| `fzstd.min.js` | [fzstd](https://github.com/101arrowz/fzstd) | MIT |
| `xzwasm.min.js` | [xzwasm](https://github.com/SteveSanderson/xzwasm), with xz-embedded (public domain) | MIT |
| `unzipit.min.js` | unzipit 1.4.3 | MIT |
| `uncompress.js` | [uncompress.js](https://github.com/workhorsy/uncompress.js), Matthew Brennan Jones | MIT |
| `libunrar.js`, `libunrar.js.mem` | [libunrar-js](https://github.com/wcchoi/libunrar-js), built from RARLAB's UnRAR source | UnRAR licence: free to use and redistribute for extracting RAR archives; may not be used to create a RAR-compatible archiver |
| `chess.min.js` | chess.js 0.12.1, Jeff Hlywa | BSD-2-Clause |
| `tenuki.min.js` | tenuki 0.3.1, Adam Prescott | MIT |
| `nomad-qr.js` | Jcorp Nomad's own, following [Project Nayuki's QR Code generator](https://www.nayuki.io/page/qr-code-generator-library) | MIT |
| `nomad-icons.js` (in the card's root) | Jcorp Nomad's own line icons; some follow [Feather](https://feathericons.com) | MIT |

Bundled inside the files above, under their own licences: core-js (MIT) and localForage
(Apache-2.0) in `epub.min.js`, rangetouch and loadjs (MIT) in `plyr.min.js`.

## Emulators (`SD_Card_Template/EmulatorJS/`)

[EmulatorJS](https://github.com/EmulatorJS/EmulatorJS) 4.2.3 (`data/version.json`) runs ROMs in
the browser, under GPL-3.0 (its `LICENSE` is beside it). The emulator cores on the card are each
under their own licence, whose text is beside them in `data/cores/LICENSE-<core>`:

| Core (`data/cores/`) | Systems | Licence |
|---|---|---|
| fceumm | NES | GPL-2.0 |
| snes9x | SNES | **Snes9x licence: non-commercial use only** |
| gambatte | Game Boy, Game Boy Color | GPL-2.0 |
| mgba | Game Boy Advance | MPL-2.0 |
| genesis_plus_gx | Genesis (Mega Drive), Master System | **Genesis Plus GX licence: may not be sold or used commercially** |
| prboom | DOOM | GPL-2.0 |

Two of them, snes9x and genesis_plus_gx, forbid commercial use. Leave their files
(`snes9x-*`, `genesis_plus_gx-*`) off any card you sell or ship with a product you sell; SNES,
Genesis and Master System games then won't start. [LICENSING.md](LICENSING.md) says the same.

EmulatorJS's archive readers in `data/compression/` include libunrar (the UnRAR licence above).

## Sample content included in the card template

| Content | Source | Licence |
|---|---|---|
| `Archive/wikipedia_en_100_nopic_2026-07.zim` | Wikipedia, packaged by [Kiwix](https://kiwix.org) | CC BY-SA 4.0 (text) |
| `Maps/dc/` | USGS The National Map | Public domain (US Government work) |
| `Books/MobyDick.epub` | Herman Melville, [Project Gutenberg](https://www.gutenberg.org/ebooks/2701) #2701 | Public domain text; Project Gutenberg's licence for its name |
| `Books/TheIliad.pdf` | Homer, Simcox translation (1865), [Internet Archive](https://archive.org/details/homersiliad00home) | Public domain |
| The Bach Aria recordings in `Music/` | [Musopen](https://musopen.org) | Public domain |
| `Games/Freedoom.wad` | [Freedoom](https://freedoom.github.io), © 2001–2024 contributors to the Freedoom project; licence text beside it in `Games/Freedoom-COPYING.txt` | BSD-3-Clause |
| `Games/Toolkit.png` photo | Jonas Bergsten, [Wikimedia Commons](https://commons.wikimedia.org/wiki/File:Swiss_army_knife_open_20050612_(cropped).jpg) | Public domain |
| `Games/Watch Together.png` photo | Sven Scheuermeier ([Unsplash](https://unsplash.com/@sveninho)), [Wikimedia Commons](https://commons.wikimedia.org/wiki/File:Vintage_television_(Unsplash).jpg) | CC0 |

The rest of the sample content came over from Jcorp Nomad's card template, which didn't record
where it came from: `Movies/The Phantom of The Opera.mp4` and its poster, the placeholder clips
in `Movies/`, `Shows/` and `Files/`, `Books/All Top Comics 6.cbz` and its cover,
`Books/PlaceholderEbook.pdf` (and its copy in `Files/`) and the cat photos in `Gallery/`.
Confirming their sources, or replacing them, is on [todo.md](todo.md). Travel's own posters
(`placeholder.jpg` and its copies) are made from `brand/`.

## Map packs you build

Travel Card Tools builds map packs from [OpenStreetMap](https://www.openstreetmap.org/copyright)
data (© OpenStreetMap contributors, under the Open Database License 1.0), fetched when you run
them; none is in this repository. A card you share with such a pack on it carries that data, and
the ODbL's attribution and share-alike terms come with it.

## Release site

The flash page at <https://tunlezah.github.io/travel/flash/> uses
[esp-web-tools](https://github.com/esphome/esp-web-tools) 10.4.0 (Apache-2.0), downloaded from
npm and checked against its published SHA-512 when the site is built
(`tools/release/assemble_site.py`). It isn't in this repository.
