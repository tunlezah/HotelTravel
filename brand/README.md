# Travel's logo

A carry-on case with a play button, in one colour: `#0878f9`, the interface's default blue
(Travel Blue in `SD_Card_Template/theme-boot.js`). It is 3:4, like the Jcorp mark it replaced,
so it sits in the same places. The name and logo are this fork's, not the GPL's: see
[LICENSING.md](../LICENSING.md#travels-name-and-logo).

| File | What it is | Where it goes |
|---|---|---|
| `travel-mark.svg` | The mark | README, `SD_Card_Template/Logo.png` (540 x 720, the page header) and its copy `Files/Logo.png`, the device's status pages (116 x 154) |
| `travel-mark-solid.svg` | The mark without the play button | The device's main screen (83 x 110), where the connected-users count is drawn in the case |
| `travel-favicon.svg` | Simplified for 16 to 48 px: no wheels, a heavier handle, a bigger play button | `SD_Card_Template/favicon.ico` (16, 32, 48) |
| `travel-poster.svg` | The mark in white on Travel Blue under the name, 2:3 | `SD_Card_Template/placeholder.jpg` (1327 x 2000, the cover for a game or a book without its own) and its copies `Movies/MoviePlaceholder.jpg`, `Movies/MoviePlaceholder2.jpg`, `Shows/Placeholder Show.jpg`, `Books/PlaceholderEbook.jpg` and `Files/PlaceholderEbook.jpg` |

The files made from these are committed. To make them again after changing an SVG (needs
Inkscape and Pillow; the poster needs `npm ci` in `tools/pagetest`, the Inter font and
ImageMagick):

```bash
# the device's images, into the generated nomad_status_icons.c (the icons there come out the same)
python3 tools/screen/icongen.py firmware/JcorpNomadProject/nomad_status_icons.c

# the card's
inkscape brand/travel-mark.svg --export-type=png --export-filename=SD_Card_Template/Logo.png -w 540 -h 720
cp SD_Card_Template/Logo.png SD_Card_Template/Files/Logo.png
node -e "require('./tools/pagetest/node_modules/playwright').chromium.launch().then(async (b) => { const p = await b.newPage({ viewport: { width: 1327, height: 2000 } }); await p.goto('file://' + process.cwd() + '/brand/travel-poster.svg'); await p.screenshot({ path: '/tmp/poster.png' }); await b.close(); })"
convert /tmp/poster.png -strip -sampling-factor 4:2:0 -quality 85 SD_Card_Template/placeholder.jpg
for f in Movies/MoviePlaceholder.jpg Movies/MoviePlaceholder2.jpg "Shows/Placeholder Show.jpg" Books/PlaceholderEbook.jpg Files/PlaceholderEbook.jpg; do cp SD_Card_Template/placeholder.jpg "SD_Card_Template/$f"; done
for n in 16 32 48; do inkscape brand/travel-favicon.svg --export-type=png --export-filename=/tmp/fav-$n.png -w $n -h $n; done
python3 -c "from PIL import Image; i=[Image.open('/tmp/fav-%d.png' % n) for n in (16,32,48)]; i[2].save('SD_Card_Template/favicon.ico', sizes=[(16,16),(32,32),(48,48)], append_images=i[:2])"
```

`docs/assets/Logo (2).png` is the solid mark at 83 x 110 for the SquareLine project
(`docs/waveshare.spj`); the firmware doesn't use it. `tools/screen/preview/build.sh` draws the
status pages on a PC, logo included.
