# Play on TV (Chromecast)

**Status (2026-11-27): implemented; not yet run against a real Chromecast.** The protocol is
tested on a PC against a scripted receiver and, over real TLS, a fake Chromecast (see
[Tests](#tests)). The on-device checks are at the end, with a way to rehearse them on the
network without a Chromecast and what to collect when one fails.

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
| C3 | Only in WiFi Mode, and only to a Chromecast Travel found (mDNS `_googlecast._tcp`) or the admin's saved address; either one only on Travel's own subnet, port 8009, never Travel itself or the router (`nomadcast::deviceCheck`, asked again just before each connection) | Travel connects to nothing else: no visitor can point it at an arbitrary host, and nor can anything on the network that answers mDNS with a made-up address |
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
| The protocol | `firmware/JcorpNomadProject/NomadCastCore.h` | Pure C++, no Arduino: the device rule (`deviceCheck`), framing (4-byte length + protobuf CastMessage), a JSON writer and a bounded reader, the messages, the receiver's and player's status, the TV's errors, `.srt` to WebVTT, and `Session` (requests, replies, heartbeat) over any byte transport |
| The device side | `firmware/JcorpNomadProject/NomadCast.h` | The TLS transport (NetworkClientSecure, no certificate check: a Chromecast's is self-signed), discovery, the cast task and its command queue, the routes, CORS for the receiver, the PSRAM allocators, the failure log and `/api/cast/debug` |
| The pages | `SD_Card_Template/assets/nomad-cast.js` | The TV button, the TV list, the remote; Movies and Shows give it the film and a way to save progress |
| Admin | `admin.html`, `admin.js` | The switch and an optional saved address |

### The routes

`devices`, `play` and `control` answer `{"error": ...}` with 403 while Play on TV is off, and
409 outside WiFi Mode. Two routes differ:
- `status` always answers 200: `{"enabled":false,"reason":"off"}` while Play on TV is off,
  `{"enabled":false,"reason":"wifi"}` outside WiFi Mode, so the pages know to hide the button.
- `sub` answers 403 while Play on TV is off, but never 409: it only has something to serve
  while a film is being cast, and says 404 otherwise.

Any of them answers 503 `{"busy":true}` in the rare case its lock on the cast state isn't free
within 500 ms; the pages ask again. The writes are visitor writes: the front handler already
refuses them from other sites. `debug` is the admin's, as `/api/support`: 401 without a
signed-in admin, and it answers whether Play on TV is on or not.

| Route | | |
|---|---|---|
| `GET /api/cast/status` | anyone | `{enabled, state, busy, error, device, file, title, sub, time, duration, volume, volKnown, muted, hasSubs, subs, tvError}`. Keeps the remote's connection for 20 s more. `time` is worked out to now while playing. `tvError` (`{type, code, reason}`), once the TV has sent an error for this film: Google's `detailedErrorCode` is the thing to look up |
| `GET /api/cast/devices` | anyone | the Chromecasts found (`name`, `model`, `ip`), and `scanning` while a search runs (3 s; a new one when the list is over 60 s old or `?fresh=1`). The saved address is listed while it is on Travel's network |
| `POST /api/cast/play` | anyone | `body={device, file, title, start, sub, subName, subOn, image}` (a form field holding JSON, at most 2 KB, as `/settings`). `device` must be one Travel found or the saved address (404), and pass the device rule on the network Travel is on now (409) |
| `POST /api/cast/control` | anyone | `body={cmd: play\|pause\|seek\|stop\|volume\|mute\|subs, t, level, on}` |
| `GET /api/cast/sub` | anyone | the cast film's subtitle as WebVTT (at most 1 MB of source), or 404 |
| `GET /api/cast/debug` | admin | what to read when something fails: see [Diagnosing](#diagnosing) |

### Which devices

Anything on the network can answer mDNS for `_googlecast._tcp`, with any address and port. So
an answer, or the saved address, is used only when `nomadcast::deviceCheck` allows it:
- on Travel's WiFi Mode subnet, by the address and mask the router gave Travel (a mask of /8 to
  /30; with a wider one, or none, nothing is allowed), so never the internet, loopback,
  multicast or "this network"
- not Travel itself, not the router (the gateway), not the network's own or broadcast address
- port 8009

Discovery keeps what passes and notes what it left out and why (`/api/cast/debug`); the play
route asks again; and the cast task asks once more just before each TLS connection, against
the network as it is then. A TV's name is cut to 64 bytes, and a search looks at 32 answers at
most. Every failure before the device has said anything in Cast (refused, no TLS, no answer)
reads the same in the status, "Couldn't reach ...": the status mustn't tell a visitor which
addresses answer. The reason is in the serial log and `/api/cast/debug`.

### The cast task

Made on the first command (internal 12 KB stack, priority 1, core 1, as the firmware pull), it
takes commands from a short queue: search, play, control. A play connects (TLS, about half a
second), joins or launches the Default Media Receiver, and loads the film. While the remote asks
for the status, it keeps the connection: answers the receiver's PINGs, sends its own every 5 s,
asks the player's status every 5 s, keeps what the receiver sends unasked (its statuses, and its
errors with their `detailedErrorCode`). With no command and no remote for 20 s it drops the
connection (no CLOSE: the film keeps playing) and ends.

What the routes and the task share (the status, the queue, the device list, the subtitle) is
read and written only under one lock. A route waits for it at most 500 ms (the network task
must never wait long) and answers 503 if it didn't get it; the task waits 2 s and, on a miss,
leaves that update out. Each miss is logged and counted (`/api/cast/debug`, `lockMisses`).

### What a receiver can send

Whatever answers on port 8009 is read as hostile:
- a message is at most 16 KB (`MAX_FRAME`). The receiver's statuses, as Google's receiver
  reference describes them, are well below it: a MEDIA_STATUS for the longest path and title
  Travel sends, with the media repeated in `items` and `extendedStatus` as the CAF receiver may,
  is 10.3 KB, 136 values and 9 levels deep; an ordinary one 1.1 KB; a RECEIVER_STATUS under 1 KB
  (casttest builds them; there is no capture from a real Chromecast yet: the first hardware run
  should look at `/api/cast/debug`'s `refused`). A longer message, up to the Cast channel's own
  64 KB, is dropped as it arrives and never held; past 64 KB, Travel hangs up. A reply lost that
  way says so in the error ("the TV's reply was too long to read (N bytes)"), and is counted.
- the JSON reader takes at most 1024 values and 16 levels, and says why it refused a message
  (not JSON, too deep, too many values, no memory)
- what Travel keeps of it is cut short: ids over 128 bytes aren't taken, names to 64 bytes,
  states to 32, the film's URL to 2 KB, reasons to plain words; numbers that become integers
  are held within 32 bits

### Memory

- The TLS buffers (2 x 16 KB) and the rest of mbedTLS's allocations for the cast task: PSRAM,
  with no fallback to internal RAM (design rule 5): short of PSRAM, the TV can't be reached.
- What the receiver sends: PSRAM too, through `nomadcast::memAlloc` (no fallback either). The
  channel's buffer holds one message and part of the next; the Session reads each message where
  it lies in that buffer, and every JSON string and list goes to PSRAM. This build keeps
  allocations under 4 KB in internal RAM first (`CONFIG_SPIRAM_MALLOC_ALWAYSINTERNAL`), so
  before this each status was paid for there: an ordinary 1 KB MEDIA_STATUS took 51 allocations
  and 12 KB at peak from the ordinary heap, every 5 s (measured on a PC with the old code;
  bigger statuses more). Now it takes 41 PSRAM allocations (about 10 KB at peak, on a PC; less
  with the device's 32-bit sizes) and 1 from the ordinary heap (the film's URL, which Travel
  keeps). A hostile 16 KB frame of small values is refused after at most
  about 20 PSRAM allocations and takes at most about 170 KB of PSRAM for a moment (213 KB
  measured on a 64-bit PC), none of it internal RAM. Short of PSRAM, the message is dropped (or
  the channel given up), never the task.
- The task's stack: 12 KB of internal RAM, while it exists (as the firmware pull's: mbedTLS's
  hardware AES and SHA may DMA from it). The least it has had spare is in `/api/cast/debug`.
- The failure log and the TV's last requests for `/api/cast/debug`: about 7 KB of PSRAM, made
  the first time Play on TV connects or something fails, and kept. Its own lock: recording one
  of the TV's requests never waits.
- Always there (measured: globals +2.1 KB): about 0.4 KB is Play on TV's own (the status, the
  queue, the locks and counters); about 1.7 KB is mbedTLS's cipher list and lwIP's DNS table,
  which come with any TLS client and so with the firmware pull too, now that builds carry the
  release keys (see Flash). The device list (up to 8, and what the search left out) goes to PSRAM the first
  time Travel searches; the TVs' names in it are small Strings, in internal RAM.
- What the Chromecast streams is an ordinary `/media` reply: one viewer.
- Flash: about 173 KB ("Sketch uses" 2,142,151 -> 2,315,539), most of it mbedTLS's TLS client;
  the device rule, the bounded reader, the failure log and `/api/cast/debug` are about 23 KB of
  it (2,292,567 before them). Those figures were measured before the release keys were added
  (2026-11-28), when builds left the firmware pull's TLS out as dead code. Builds with the keys,
  every release among them, link the same client for the pull, so Play on TV's own share is
  about 63 KB.

## Tests

- `tools/casttest/run.sh` (CI's host-tests):
  - `casttest`: framing against Google's protobuf library (`vectors.txt`, made by
    `make_vectors.py`), every truncation and wire type, messages at, over and far over the
    16 KB limit in every split, the JSON writer and reader (escapes, UTF-8 repair, the depth and
    value limits and why each refusal), every message, the status rules, the device rule (39
    addresses, masks and ports), `.srt` to WebVTT, and the Session against a scripted receiver:
    launch, join a running film, refusals (with and without a `detailedErrorCode`), the player's
    ERROR sent unasked, timeouts, PINGs, statuses sent unasked, a CLOSE from the app, the socket
    closing, garbage; and never a CLOSE. Then what a receiver can cost: the CAF receiver's
    statuses at their largest, eight hostile 16 KB frames through the Session (each refused with
    its reason, none ends the connection, none takes the ordinary heap, at most 22 PSRAM
    allocations each), a 1e300 where an integer goes, strings cut short, a reply too long or
    unreadable, out of PSRAM in the reader and in the channel's buffer. It counts every
    allocation (PSRAM through the core's hook, the ordinary heap through `operator new`) and
    prints what each message cost.
  - `casttls`: the Session over real TLS (mbedTLS 3.6 limited to TLS 1.2 like the device) to
    `fake_receiver.py`, a fake Chromecast with its own protobuf code and a self-signed RSA
    certificate: play with subtitles, pause, seek, volume, subtitles off, stop.
- `tools/pagetest/cast_ui_test.mjs` (Playwright, 33 checks): no button when off, the TV list
  while Travel searches, play (what is sent, the phone's player stopped), the remote following
  the TV and sending its buttons, the TV's place saved as the phone's, the remote hidden to a
  small button and back, Next episode on the same TV, Stop, a refused TV, a page opened mid-film.
- The rehearsal kit (below) is for a real Travel on a real network; it is not in CI. It was
  tried on a PC: the fake Chromecast's LAN mode driven by `NomadCastCore.h`'s Session over TLS
  against a stand-in for `/media` (play with subtitles, controls, a new connection joining the
  film, a refused LOAD, a missing CORS header), its mDNS answers, and `rehearse.sh` against a
  stub of Travel's routes and sign-in.

## On the device (the owner's checks)

1. Admin, WiFi Mode: join the router. Admin, Pages: turn on "Play on TV (Chromecast)".
2. A film in Movies: the TV button lists the Chromecast. Play it: the TV shows the film within
   about 10 s, from the place the phone was at.
3. Pause, seek, volume, subtitles on and off from the phone; lock the phone for a minute and come
   back: the remote shows the TV's place.
4. Stop: the TV goes back to its backdrop; Resume on the phone starts where the TV stopped.
5. Shows: let an episode end on the TV: "Next episode on TV".
6. Admin, Activity: the Chromecast shows as one viewer. `/api/health` while casting stays within
   a few KB of what it is without: `heapFree` (internal RAM free), `internalLargest` (its
   largest block), `dmaFree`, `dmaLargest` and `memLow` (the least DMA-capable internal RAM
   free since boot). `/api/cast/debug`'s `mem` has the same, and PSRAM's.
7. Turn Play on TV off: the TV button goes; `/api/cast/devices`, `play`, `control` and `sub`
   answer 403, and `/api/cast/status` answers 200 `{"enabled":false,"reason":"off"}`.

Checks 2, 3, 4 and 7 can be run with curl (`rehearse.sh`, below); what a person must see (the
picture, the backdrop, the phone's buttons, the resume list, Next episode) still needs a person.

### Rehearsing without a Chromecast

`tools/casttest/fake_receiver.py --lan` makes a PC on the router's network a Chromecast, so the
sender can be tried before the hotel:

```
python3 -I tools/casttest/fake_receiver.py --lan --log rx.log        # on a PC on the router's network
tools/casttest/rehearse.sh 192.168.8.20 --film /Movies/Film.mp4 --sub /Movies/Film.en.srt \
    --toggle --receiver-log rx.log                                    # Travel's address
```

- The fake listens with TLS on the PC's LAN address, port 8009 (it must stay 8009: Travel
  refuses any other port), with a fresh self-signed certificate (`openssl` is needed), and
  announces itself over mDNS as "Travel rehearsal TV" (`--name`). If mDNS doesn't get through
  (port 5353 taken by another responder, `--no-mdns`, a network that drops multicast), save the
  PC's address as the TV in Admin, Pages, Play on TV: Travel lists it as "TV at ...".
- It answers as the Default Media Receiver, one player for every connection. Before it answers
  a LOAD it fetches the film from Travel as a receiver does (GET with Range from the start and
  near the end, `Origin: https://www.gstatic.com`, a Chromecast's user agent; the preflight an
  MSE player sends; the cover; the subtitle with CORS) and prints each check. A failed fetch is
  answered as a real receiver answers it: LOAD_FAILED and ERROR with a `detailedErrorCode`
  (103 no answer, 104 refused by CORS). `--load-error 104` refuses every LOAD, to see how Travel
  shows it; `--duration 30` makes a short film, to see an episode end.
- It fetches only from the address that connected to it, port 80, plain HTTP. Stop it (Ctrl-C)
  when done: it listens on the LAN.
- `rehearse.sh` runs checks 2 (a fresh search; the first TV found, or `--tv`), 3 (pause, seek,
  play, volume, subtitles with `--sub`, then a minute with no remote and back; `--quick` leaves
  the minute out), 4 and, with `--toggle`, 7 (Play on TV off and on again). The admin's parts
  (`/api/cast/debug`, `--toggle`) sign in the way the admin page does, with the challenge: the
  password ($TRAVEL_PASSWORD, or a prompt) is never sent. It writes everything Travel answered
  into one file (`--out`, default `travel-cast-<date>.txt`) and exits 1 if a check failed.
  Against a real Chromecast it works the same: leave the fake out.

### Diagnosing

`GET /api/cast/debug` (signed in as the admin) has, in one JSON:
- `network`, `savedAddress`, `savedAddressOk`: Travel's address, mask and router, and whether
  the saved TV passes the device rule on this network
- `task`: running, `stackSize` (12288), `stackFree` now and `stackLeastFree` since boot (a few
  hundred bytes or less means the 12 KB stack is too small), `lockMisses`, `queued`
- `discovery`: the last search's age, the mDNS `answers`, the devices `found`, and those
  `leftOut` with `why` (not on Travel's network, the router, not port 8009, a speaker group,
  no video out ...)
- `status`: as `/api/cast/status`, with the TV's own `tvError`
- `tls`: the last connection's handshake time and mbedTLS error (-1: the socket itself; then
  about 0 ms is refused, about 5000 no answer, about 10000 a handshake that stalled)
- `refused`: messages the reader turned down (and why, the last time), messages over 16 KB
  dropped (and the last one's length)
- `errors`: the last 8 failures, newest first, each with `tvSaid`, the start of what the TV last
  said
- `requests`: the last 12 requests the Chromecast made of `/media` and `/api/cast/sub`,
  preflights included: method, file, Range, Origin, user agent, and the code Travel answered
  (206 is right for a film; 503 means Travel was short of memory or slots; 403 and no
  `Access-Control-Allow-Origin` means the CORS rule didn't match the film)
- `mem`: internal, DMA and PSRAM free and largest blocks now

The serial log (115200 baud) has a `[Cast]` line for each connection (how long the handshake
took, internal and PSRAM free) and for each failure, with the reason and the TV's last words.

### When a check fails: what to collect

1. The file `rehearse.sh` wrote, or by hand right after the failure, signed in as the admin:
   `/api/cast/debug`, `/api/cast/status`, `/api/cast/devices` and `/api/health`.
2. The serial log from before the cast to after the failure (`[Cast]` lines, and any crash).
3. The Chromecast's model and firmware (Google Home app, the device, Settings, Device
   information), and the film: its container, video codec and size (a TV error in the 100s is
   usually the codec).
4. What the TV and the phone showed, and when (`agoMs` in the debug JSON counts back from the
   moment it was read).
5. With the fake receiver: its log (`--log`), which says what it fetched and what Travel
   answered.
