# Play on TV (Chromecast)

**Status (2026-11-27): implemented; not yet run against a real Chromecast.** The protocol is
tested on a PC against a scripted receiver and, over real TLS, a fake Chromecast (see
[Tests](#tests)). The on-device checks are at the end.

## What it does

In Movies or Shows, the TV button in the player lists the Chromecasts on the network. Pick one
and the film plays on the TV, from Travel; the phone becomes a remote (play, pause, seek,
volume, subtitles, stop). It works from any browser, an iPhone's included, with no app.

Travel itself is the Cast *sender*. It tells the Chromecast to start Google's Default Media
Receiver and hands it `http://<Travel's address>/media?file=...`; the Chromecast fetches the
film from Travel on its own. The phone only ever talks to Travel. That is why an iPhone can do
it: iOS has no way to cast to a Chromecast from a web page, and the Cast web SDK needs HTTPS,
which Travel doesn't have.

## The setup it is made for

```
 hotel WiFi ── GL.iNet router (internet) ── 5 GHz ── Chromecast on the TV's HDMI
                      │  2.4 GHz
                      ├── Travel (WiFi Mode, powered from the router's USB port)
                      └── iPhones
```

- Travel in **WiFi Mode** on the router, with **Reconnect on every boot** ticked (just plugged in,
  Travel waits up to 90 seconds for the router's WiFi); the Chromecast and the phones on the same network (not
  the guest network, AP isolation off). Play on TV is off in hotspot mode: a Chromecast needs the
  internet (Google hosts the player it runs), which Travel's hotspot doesn't have.
- The Chromecast is set up once, on the router's network name, and follows it to every hotel.
- One film at a time.

## Decisions

| # | Decision | Why |
|---|---|---|
| C1 | Travel is the sender (CASTV2 over TLS to port 8009), not the phone | iOS can't cast from a web page; the Cast web SDK needs HTTPS |
| C2 | Off until the admin turns it on (Admin, Pages, "Play on TV (Chromecast)") | it is the one feature that makes outgoing TLS connections and answers another origin's requests |
| C3 | Only in WiFi Mode, and only to a Chromecast Travel found (mDNS `_googlecast._tcp`) or the admin's saved address | Travel connects to nothing else: no visitor can point it at an arbitrary host |
| C4 | No CLOSE is ever sent; the connection is dropped instead | Google's receiver stops the film only on a CLOSE from its last sender; a dropped connection leaves it playing (read in the receiver's code; catt works this way) |
| C5 | A connection only while it is used: a command, or a remote that has asked for the status in the last 20 s | the design rules' "no always-on work"; the task that holds it ends when it closes |
| C6 | The TLS buffers of the cast task go to PSRAM (an mbedTLS allocator that looks at the calling task; everything else in mbedTLS keeps internal RAM) | a Cast connection holds ~40 KB; the firmware pull pauses media to afford that in internal RAM, and the film the TV is fetching can't be paused |
| C7 | Subtitles: the cast task reads the film's `.srt` (made WebVTT by the pages' own rules) or `.vtt` once, into PSRAM, and `/api/cast/sub` serves that copy; `.ass`, `.ssa` and `.sub` aren't offered (the pages don't show them either). The phone's choice goes with the film: the track it shows, on or off | the receiver reads WebVTT only, and can't use the page's `blob:` copy; the route can't be used to read any other file |
| C8 | `Access-Control-Allow-Origin: https://www.gstatic.com` on `/media` and `/api/cast/sub`, only for the film (and subtitle) being cast, only while Play on TV is on | the receiver must read them with CORS once a subtitle track is loaded; a second, narrow exception to 6.5's "no CORS" (after `/zimview/`) |
| C9 | The URL handed to the TV uses Travel's IP address, never `traveller.local` | Chromecasts don't use mDNS or the network's DNS for media |
| C10 | The film's progress on the TV is saved in the phone's resume list as it plays | stopping on the TV and carrying on with the phone (or the other way) just works |

### Exceptions to the design rules

`docs/security-fixes/README.md` says no TLS on the device except a one-off the admin starts, and no
always-on work. Play on TV is an owner-requested exception to both, kept as small as it can be:
off by default (C2), a connection only while in use (C5), a task only while there is a
connection or a command, and its memory in PSRAM (C6). With Play on TV off, nothing in it runs.

## How it is built

| Part | File | What |
|---|---|---|
| The protocol | `firmware/JcorpNomadProject/NomadCastCore.h` | Pure C++, no Arduino: framing (4-byte length + protobuf CastMessage), a JSON writer and reader, the messages, the receiver's and player's status, `.srt` to WebVTT, and `Session` (requests, replies, heartbeat) over any byte transport |
| The device side | `firmware/JcorpNomadProject/NomadCast.h` | The TLS transport (NetworkClientSecure, no certificate check: a Chromecast's is self-signed), discovery, the cast task and its command queue, the routes, CORS for the receiver, the PSRAM allocator |
| The pages | `SD_Card_Template/assets/nomad-cast.js` | The TV button, the TV list, the remote; Movies and Shows give it the film and a way to save progress |
| Admin | `admin.html`, `admin.js` | The switch and an optional saved address |

### The routes

All answer `{"error": ...}` with 403 while Play on TV is off, and 409 outside WiFi Mode. The
writes are visitor writes: the front handler already refuses them from other sites.

| Route | | |
|---|---|---|
| `GET /api/cast/status` | anyone | `{enabled, state, device, file, title, time, duration, volume, muted, subs, hasSubs, error}`. Keeps the remote's connection for 20 s more. `time` is worked out to now while playing |
| `GET /api/cast/devices` | anyone | the Chromecasts found (`name`, `model`, `ip`), and `scanning` while a search runs (3 s; a new one when the list is over 60 s old or `?fresh=1`) |
| `POST /api/cast/play` | anyone | `body={device, file, title, start, sub, subName, subOn, image}` (a form field holding JSON, at most 2 KB, as `/settings`). `device` must be one Travel found or the saved address |
| `POST /api/cast/control` | anyone | `body={cmd: play\|pause\|seek\|stop\|volume\|mute\|subs, t, level, on}` |
| `GET /api/cast/sub` | anyone | the cast film's subtitle as WebVTT (at most 1 MB of source), or 404 |

### The cast task

Made on the first command (internal 10 KB stack, priority 1, core 1, as the firmware pull), it
takes commands from a short queue: search, play, control. A play connects (TLS, about half a
second), joins or launches the Default Media Receiver, and loads the film. While the remote asks
for the status, it keeps the connection: answers the receiver's PINGs, sends its own every 5 s,
asks the player's status every 5 s, keeps what the receiver sends unasked. With no command and
no remote for 20 s it drops the connection (no CLOSE: the film keeps playing) and ends.

### Memory

- The TLS buffers (2 x 16 KB) and the rest of mbedTLS's allocations for the cast task: PSRAM,
  with no fallback to internal RAM (design rule 5): short of PSRAM, the TV can't be reached.
- The task's stack: 12 KB of internal RAM, while it exists (as the firmware pull's: mbedTLS's
  hardware AES and SHA may DMA from it).
- Always there (measured: globals +2.0 KB): about 0.3 KB is Play on TV's own (the status and the
  queue); about 1.7 KB is mbedTLS's cipher list and lwIP's DNS table, which come with any TLS
  client and so with the firmware pull too once there are release keys (see Flash). The device
  list (up to 8) goes to PSRAM the first time Travel searches.
- What the Chromecast streams is an ordinary `/media` reply: one viewer.
- Flash: about 150 KB ("Sketch uses" 2,142,151 -> about 2,292,600), most of it mbedTLS's TLS client. Today's builds leave the firmware pull's
  TLS out (no release keys yet, so it is dead code); once there are keys, the pull links the
  same client and Play on TV's own share is about 40 KB.

## Tests

- `tools/casttest/run.sh` (CI's host-tests):
  - `casttest`: framing against Google's protobuf library (`vectors.txt`, made by
    `make_vectors.py`), every truncation and wire type, the JSON writer and reader (escapes,
    UTF-8 repair, depth limit), every message, the status rules, `.srt` to WebVTT, and the
    Session against a scripted receiver: launch, join a running film, refusals, timeouts, PINGs,
    statuses sent unasked, a CLOSE from the app, the socket closing, garbage; and never a CLOSE.
  - `casttls`: the Session over real TLS (mbedTLS 3.6 limited to TLS 1.2 like the device) to
    `fake_receiver.py`, a fake Chromecast with its own protobuf code and a self-signed RSA
    certificate: play with subtitles, pause, seek, volume, subtitles off, stop.
- `tools/pagetest/cast_ui_test.mjs` (Playwright, 33 checks): no button when off, the TV list
  while Travel searches, play (what is sent, the phone's player stopped), the remote following
  the TV and sending its buttons, the TV's place saved as the phone's, the remote hidden to a
  small button and back, Next episode on the same TV, Stop, a refused TV, a page opened mid-film.

## On the device (the owner's checks)

1. Admin, WiFi Mode: join the router. Admin, Pages: turn on "Play on TV (Chromecast)".
2. A film in Movies: the TV button lists the Chromecast. Play it: the TV shows the film within
   about 10 s, from the place the phone was at.
3. Pause, seek, volume, subtitles on and off from the phone; lock the phone for a minute and come
   back: the remote shows the TV's place.
4. Stop: the TV goes back to its backdrop; Resume on the phone starts where the TV stopped.
5. Shows: let an episode end on the TV: "Next episode on TV".
6. Admin, Activity: the Chromecast shows as one viewer. `/api/health`'s internal memory while
   casting stays within a few KB of what it is without.
7. Turn Play on TV off: the TV button goes, and `/api/cast/*` answers 403.
