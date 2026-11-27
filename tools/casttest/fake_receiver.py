#!/usr/bin/env python3
"""fake_receiver.py - a Chromecast's Cast channel, for casttls and for rehearsing on a LAN
(docs/play-on-tv.md).

    fake_receiver.py CERT KEY PORTFILE
    fake_receiver.py --lan [--bind ADDR] [--port 8009] [--name NAME] [--no-mdns]
                     [--cert CERT --key KEY] [--duration SECONDS] [--load-error CODE] [--log FILE]

Scripted (casttls, CI): listens on 127.0.0.1 (a port of its own; written to PORTFILE), takes one
TLS connection and plays the Default Media Receiver: CONNECT, PING/PONG, GET_STATUS, LAUNCH,
LOAD, PLAY/PAUSE/SEEK, EDIT_TRACKS_INFO, SET_VOLUME, STOP. It has its own protobuf code (stdlib
only), written from cast_channel.proto, not from NomadCastCore.h. When the sender hangs up it
checks what it was sent and exits 0, or prints FAIL lines and exits 1.

--lan: a Chromecast on the network, for rehearsing Play on TV against a real Travel without a
TV. TLS on ADDR:8009 (a fresh self-signed certificate, made with openssl, unless --cert/--key),
_googlecast._tcp announced over mDNS from ADDR (stdlib only; --no-mdns: save ADDR as the TV's
address in Admin instead), one player shared by every connection as on a real one. A LOAD is
answered once the media has been fetched the way a receiver fetches it: GET with Range and
Origin: https://www.gstatic.com and a Chromecast's user agent, the start and the end of the
file, the subtitle track with CORS, the cover without; what Travel answered is printed, and a
failed fetch becomes LOAD_FAILED with a detailedErrorCode, as on a real receiver. It fetches
only from the address that connected to it (Travel), port 80, plain HTTP. It drops a sender it
hasn't heard from for 15 s, as a Chromecast does. Ctrl-C ends it. --duration: the film's length
(a short one rehearses the end of an episode); --load-error: refuse every LOAD with that code.
"""
import json
import os
import socket
import ssl
import struct
import sys

NS_CONN = "urn:x-cast:com.google.cast.tp.connection"
NS_HB = "urn:x-cast:com.google.cast.tp.heartbeat"
NS_RECV = "urn:x-cast:com.google.cast.receiver"
NS_MEDIA = "urn:x-cast:com.google.cast.media"
TRANSPORT = "web-42"
SESSION = "8c3f-session"


def varint(v):
    out = bytearray()
    while v >= 0x80:
        out.append((v & 0x7F) | 0x80)
        v >>= 7
    out.append(v)
    return bytes(out)


def encode(src, dst, ns, payload):
    def s(field, val):
        b = val.encode("utf-8")
        return varint((field << 3) | 2) + varint(len(b)) + b
    body = varint((1 << 3) | 0) + varint(0) + s(2, src) + s(3, dst) + s(4, ns) + varint((5 << 3) | 0) + varint(0) + s(6, payload)
    return struct.pack(">I", len(body)) + body


def decode(body):
    fields, i = {}, 0
    while i < len(body):
        key, shift = 0, 0
        while True:
            b = body[i]; i += 1
            key |= (b & 0x7F) << shift
            shift += 7
            if not b & 0x80:
                break
        field, wire = key >> 3, key & 7
        if wire == 0:
            v, shift = 0, 0
            while True:
                b = body[i]; i += 1
                v |= (b & 0x7F) << shift
                shift += 7
                if not b & 0x80:
                    break
            fields[field] = v
        elif wire == 2:
            n, shift = 0, 0
            while True:
                b = body[i]; i += 1
                n |= (b & 0x7F) << shift
                shift += 7
                if not b & 0x80:
                    break
            fields[field] = body[i:i + n]
            i += n
        else:
            raise ValueError("unexpected wire type %d" % wire)
    return fields


class Receiver:
    def __init__(self, conn):
        self.conn = conn
        self.log = []          # (src, dst, ns, payload dict, raw fields)
        self.app = False
        self.msid = 0
        self.state = "IDLE"
        self.t = 0.0
        self.subs = False
        self.vol = 1.0
        self.muted = False
        self.sent_ping = False
        self.got_pong = False

    def send(self, dst, src, ns, obj):
        self.conn.sendall(encode(src, dst, ns, json.dumps(obj)))

    def rstatus(self, req):
        apps = ([{"appId": "CC1AD845", "displayName": "Default Media Receiver", "sessionId": SESSION, "transportId": TRANSPORT,
                  "namespaces": [{"name": NS_MEDIA}]}] if self.app else
                [{"appId": "E8C28D3C", "displayName": "Backdrop", "isIdleScreen": True, "sessionId": "b", "transportId": "b"}])
        return {"type": "RECEIVER_STATUS", "requestId": req, "status": {"applications": apps, "volume": {"level": self.vol, "muted": self.muted}}}

    def mstatus(self, req, media=False):
        if not self.msid:
            return {"type": "MEDIA_STATUS", "requestId": req, "status": []}
        st = {"mediaSessionId": self.msid, "playerState": self.state, "currentTime": self.t, "activeTrackIds": [1] if self.subs else []}
        if media:
            st["media"] = {"contentId": "c", "duration": 5400.0, "tracks": [{"trackId": 1}]}
        return {"type": "MEDIA_STATUS", "requestId": req, "status": [st]}

    def handle(self, f):
        src, dst, ns = f[2].decode(), f[3].decode(), f[4].decode()
        msg = json.loads(f[6].decode("utf-8"))
        self.log.append((src, dst, ns, msg, f))
        t, req = msg.get("type"), msg.get("requestId", 0)
        if ns == NS_CONN:
            return
        if ns == NS_HB:
            if t == "PING":
                self.send(src, dst, NS_HB, {"type": "PONG"})
            elif t == "PONG":
                self.got_pong = True
            return
        if ns == NS_RECV:
            if t == "GET_STATUS":
                self.send(src, "receiver-0", NS_RECV, self.rstatus(req))
            elif t == "LAUNCH":
                self.app = True
                self.send("*", "receiver-0", NS_RECV, self.rstatus(0))
                self.send(src, "receiver-0", NS_RECV, self.rstatus(req))
            elif t == "SET_VOLUME":
                v = msg.get("volume", {})
                self.vol = v.get("level", self.vol)
                self.muted = v.get("muted", self.muted)
                self.send(src, "receiver-0", NS_RECV, self.rstatus(req))
            elif t == "STOP":
                self.app, self.msid = False, 0
                self.send(src, TRANSPORT, NS_CONN, {"type": "CLOSE"})
                self.send(src, "receiver-0", NS_RECV, self.rstatus(req))
            return
        if ns == NS_MEDIA and dst == TRANSPORT:
            if t == "LOAD":
                self.msid += 1
                self.state, self.t = "PLAYING", float(msg.get("currentTime", 0))
                self.subs = bool(msg.get("activeTrackIds"))
                self.send(src, TRANSPORT, NS_MEDIA, self.mstatus(req, media=True))
                # a PING from the receiver, which the sender must answer
                self.send(src, "receiver-0", NS_HB, {"type": "PING"})
                self.sent_ping = True
                return
            if t == "GET_STATUS":
                self.send(src, TRANSPORT, NS_MEDIA, self.mstatus(req, media=True))
                return
            if msg.get("mediaSessionId") != self.msid:
                self.send(src, TRANSPORT, NS_MEDIA, {"type": "INVALID_REQUEST", "requestId": req, "reason": "INVALID_MEDIA_SESSION_ID"})
                return
            if t == "PAUSE":
                self.state = "PAUSED"
            elif t == "PLAY":
                self.state = "PLAYING"
            elif t == "SEEK":
                self.t = float(msg["currentTime"])
            elif t == "EDIT_TRACKS_INFO":
                self.subs = bool(msg.get("activeTrackIds"))
            self.send(src, TRANSPORT, NS_MEDIA, self.mstatus(req))

    def run(self):
        buf = b""
        while True:
            try:
                data = self.conn.recv(65536)
            except (ssl.SSLError, ConnectionResetError):
                break
            if not data:
                break
            buf += data
            while len(buf) >= 4:
                n = struct.unpack(">I", buf[:4])[0]
                if len(buf) < 4 + n:
                    break
                self.handle(decode(buf[4:4 + n]))
                buf = buf[4 + n:]


def check(rx):
    fails = []

    def T(ok, what):
        if not ok:
            fails.append(what)

    log = rx.log
    T(len(log) > 0, "something was sent")
    if not log:
        return fails
    T(log[0][1] == "receiver-0" and log[0][2] == NS_CONN and log[0][3].get("type") == "CONNECT", "CONNECT to receiver-0 first")
    for src, dst, ns, msg, f in log:
        T(src == "sender-travel", "every message from sender-travel: %r" % src)
        T(f.get(1) == 0 and f.get(5) == 0, "protocol_version and payload_type written as 0")
        T(msg.get("type") != "CLOSE", "never CLOSE")
    types = [(dst, ns, msg.get("type")) for _, dst, ns, msg, _ in log]
    T(("receiver-0", NS_RECV, "LAUNCH") in types, "LAUNCH sent")
    launch = [m for _, d, n, m, _ in log if m.get("type") == "LAUNCH"]
    T(launch and launch[0].get("appId") == "CC1AD845", "LAUNCH asks for the Default Media Receiver")
    i_conn = types.index((TRANSPORT, NS_CONN, "CONNECT")) if (TRANSPORT, NS_CONN, "CONNECT") in types else -1
    i_load = types.index((TRANSPORT, NS_MEDIA, "LOAD")) if (TRANSPORT, NS_MEDIA, "LOAD") in types else -1
    T(0 <= i_conn < i_load, "CONNECT to the app before LOAD")
    loads = [m for _, d, n, m, _ in log if m.get("type") == "LOAD"]
    if loads:
        L = loads[0]
        media = L.get("media", {})
        T(media.get("contentId") == "http://192.168.8.20/media?file=/Movies/F%C3%A9lix%20%26%20Co.mp4", "LOAD contentId: %r" % media.get("contentId"))
        T(media.get("contentType") == "video/mp4" and media.get("streamType") == "BUFFERED", "LOAD contentType and streamType")
        T(media.get("metadata", {}).get("title") == "Félix & \"Co\"", "LOAD title: %r" % media.get("metadata", {}).get("title"))
        tr = media.get("tracks", [{}])[0]
        T(tr.get("trackContentType") == "text/vtt" and tr.get("type") == "TEXT" and tr.get("trackId") == 1, "LOAD text track")
        T(L.get("activeTrackIds") == [1] and L.get("currentTime") == 30 and L.get("autoplay") is True, "LOAD activeTrackIds, currentTime, autoplay")
        T(L.get("sessionId") == SESSION, "LOAD names the app's session")
    else:
        T(False, "LOAD sent")
    by = lambda t: [m for _, d, n, m, _ in log if m.get("type") == t]
    T(by("PAUSE") and by("PAUSE")[0].get("mediaSessionId") == 1, "PAUSE with the mediaSessionId")
    T(by("SEEK") and by("SEEK")[0].get("currentTime") == 600, "SEEK to 600")
    T(any(m.get("volume", {}).get("level") == 0.3 for m in by("SET_VOLUME")), "SET_VOLUME 0.3")
    T(by("EDIT_TRACKS_INFO") and by("EDIT_TRACKS_INFO")[0].get("activeTrackIds") == [], "subtitles off")
    T(any(m.get("sessionId") == SESSION for m in by("STOP")), "receiver STOP with the session")
    T(rx.sent_ping and rx.got_pong, "the receiver's PING answered")
    reqs = [m.get("requestId") for _, d, n, m, _ in log if "requestId" in m]
    T(len(reqs) == len(set(reqs)), "requestIds unique")
    return fails


# ---------------------------------------------------------------- --lan: a Chromecast on the network

import http.client
import random
import subprocess
import tempfile
import threading
import time
import urllib.parse

ORIGIN = "https://www.gstatic.com"
# a Chromecast with Google TV's user agent, as its receiver sends it
CRKEY_UA = ("Mozilla/5.0 (X11; Linux aarch64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/114.0.0.0 "
            "Safari/537.36 CrKey/1.56.500000 DeviceType/AndroidTV")
MAX_MSG = 64 * 1024       # the Cast channel's limit
SENDER_QUIET_S = 15       # a sender not heard from for this long is dropped
_log_lock = threading.Lock()
_log_file = None


def log(*parts):
    line = time.strftime("%H:%M:%S") + "  " + " ".join(str(p) for p in parts)
    with _log_lock:
        print(line, flush=True)
        if _log_file:
            _log_file.write(line + "\n")
            _log_file.flush()


class Device:
    """The fake Chromecast's one player, shared by every sender connected to it."""

    def __init__(self, opts):
        self.lock = threading.RLock()
        self.opts = opts
        self.conns = set()
        self.app = False
        self.msid = 0
        self.state = "IDLE"
        self.idle_reason = ""
        self.t, self.t_at = 0.0, time.monotonic()
        self.duration = float(opts["duration"])
        self.subs = False
        self.media = None          # the LOAD's media, echoed in statuses
        self.vol, self.muted = 1.0, False
        self.session = "%08x-fake-session" % random.getrandbits(32)

    def now_t(self):
        if self.state == "PLAYING":
            return min(self.t + (time.monotonic() - self.t_at), self.duration)
        return self.t

    def set_t(self, t):
        self.t, self.t_at = max(0.0, min(float(t), self.duration)), time.monotonic()

    def rstatus(self, req):
        apps = ([{"appId": "CC1AD845", "displayName": "Default Media Receiver", "isIdleScreen": False,
                  "sessionId": self.session, "transportId": TRANSPORT, "statusText": "Default Media Receiver",
                  "namespaces": [{"name": NS_MEDIA}]}] if self.app else
                [{"appId": "E8C28D3C", "displayName": "Backdrop", "isIdleScreen": True, "sessionId": "b", "transportId": "b"}])
        return {"type": "RECEIVER_STATUS", "requestId": req,
                "status": {"applications": apps, "volume": {"controlType": "attenuation", "level": self.vol, "muted": self.muted, "stepInterval": 0.05}}}

    def mstatus(self, req):
        if not self.msid:
            return {"type": "MEDIA_STATUS", "requestId": req, "status": []}
        if self.state == "PLAYING" and self.now_t() >= self.duration:
            self.t, self.state, self.idle_reason = self.duration, "IDLE", "FINISHED"
        st = {"mediaSessionId": self.msid, "playbackRate": 1, "playerState": self.state, "currentTime": round(self.now_t(), 3),
              "supportedMediaCommands": 274447, "volume": {"level": self.vol, "muted": self.muted},
              "activeTrackIds": [1] if self.subs else [], "currentItemId": 1}
        if self.idle_reason and self.state == "IDLE":
            st["idleReason"] = self.idle_reason
        if self.media is not None:
            st["media"] = dict(self.media, duration=self.duration)
        return {"type": "MEDIA_STATUS", "requestId": req, "status": [st]}

    def broadcast(self, src, ns, obj, but=None):
        for c in list(self.conns):
            if c is not but:
                c.send("*", src, ns, obj)


def fetch(host, url, headers, limit=64 * 1024, method="GET"):
    """One HTTP request to Travel, as the receiver makes it: status, headers, the first bytes."""
    u = urllib.parse.urlsplit(url)
    if u.scheme != "http" or u.hostname != host or (u.port or 80) != 80:
        return None, {}, b"", "not fetched: %s isn't http://%s/ (this fake fetches only from the Travel that connected)" % (url, host)
    path = u.path + ("?" + u.query if u.query else "")
    try:
        c = http.client.HTTPConnection(host, 80, timeout=10)
        c.request(method, path, headers=headers)
        r = c.getresponse()
        body = r.read(limit) if method == "GET" else b""
        c.close()
        return r.status, {k.lower(): v for k, v in r.getheaders()}, body, ""
    except (OSError, http.client.HTTPException) as e:
        return None, {}, b"", "%s: %s" % (type(e).__name__, e)


class Checks:
    def __init__(self):
        self.fails = []

    def __call__(self, ok, what):
        log("    %s  %s" % ("ok  " if ok else "FAIL", what))
        if not ok:
            self.fails.append(what)
        return ok


def check_media(host, load):
    """Fetch what a LOAD names the way the Default Media Receiver does. Returns (detailedErrorCode or 0, what failed)."""
    media = load.get("media") or {}
    url = media.get("contentId") or media.get("contentUrl") or ""
    ctype = media.get("contentType", "")
    tracks = media.get("tracks") or []
    T = Checks()
    base = {"User-Agent": CRKEY_UA, "Accept": "*/*", "Accept-Encoding": "identity;q=1, *;q=0", "Origin": ORIGIN}
    log("  fetching the film as a receiver would:", url)
    st, h, body, err = fetch(host, url, dict(base, Range="bytes=0-"))
    if st is None:
        T(False, "GET %s: %s" % (url, err))
        return 103, T.fails   # the media element's network error
    T(st == 206, "GET Range: bytes=0- answered 206 (got %s)" % st)
    T(h.get("accept-ranges") == "bytes", "Accept-Ranges: bytes (got %r)" % h.get("accept-ranges"))
    total = None
    cr = h.get("content-range", "")
    if cr.startswith("bytes ") and "/" in cr:
        try:
            total = int(cr.rsplit("/", 1)[1])
        except ValueError:
            pass
    T(total is not None, "Content-Range with the file's length (got %r)" % cr)
    T(h.get("content-type", "").startswith("video/"), "Content-Type a video type (got %r, LOAD said %r)" % (h.get("content-type"), ctype))
    cors_ok = T(h.get("access-control-allow-origin") == ORIGIN, "Access-Control-Allow-Origin: %s (got %r)" % (ORIGIN, h.get("access-control-allow-origin")))
    T(len(body) > 0, "bytes came (%d read)" % len(body))
    if st not in (200, 206):
        return 103, T.fails
    if not cors_ok:
        return 104, T.fails   # a media element with crossorigin reports a CORS refusal as "not supported"
    if total and total > 65536:   # an MP4's index is often at the end: players read it there
        st2, h2, _, err2 = fetch(host, url, dict(base, Range="bytes=%d-" % (total - 65536)))
        T(st2 == 206 and h2.get("content-range", "").startswith("bytes %d-" % (total - 65536)),
          "GET near the end answered 206 with its Content-Range (got %s %r %s)" % (st2, h2.get("content-range"), err2))
    # the preflight an MSE player sends for a ranged fetch: Travel should answer it for this film
    st3, h3, _, err3 = fetch(host, url, {"Origin": ORIGIN, "Access-Control-Request-Method": "GET",
                                         "Access-Control-Request-Headers": "range", "User-Agent": CRKEY_UA}, method="OPTIONS")
    T(st3 in (200, 204) and h3.get("access-control-allow-origin") == ORIGIN and "range" in h3.get("access-control-allow-headers", "").lower(),
      "OPTIONS preflight allowed for %s with Range (got %s %r %r %s)" % (ORIGIN, st3, h3.get("access-control-allow-origin"),
                                                                       h3.get("access-control-allow-headers"), err3))
    imgs = (media.get("metadata") or {}).get("images") or []
    if imgs and imgs[0].get("url"):
        st4, h4, _, err4 = fetch(host, imgs[0]["url"], {"User-Agent": CRKEY_UA, "Accept": "image/*"})
        T(st4 == 200 and h4.get("content-type", "").startswith("image/"), "the cover (got %s %r %s)" % (st4, h4.get("content-type"), err4))
    for tr in tracks:
        if tr.get("type") != "TEXT" or not tr.get("trackContentId"):
            continue
        st5, h5, body5, err5 = fetch(host, tr["trackContentId"], dict(base, Accept="text/vtt,*/*"), limit=1024 * 1024 + 64)
        T(st5 == 200 and h5.get("content-type", "").startswith("text/vtt") and body5.startswith(b"WEBVTT"),
          "the subtitle track as WebVTT (got %s %r %r %s)" % (st5, h5.get("content-type"), body5[:12], err5))
        T(h5.get("access-control-allow-origin") == ORIGIN, "the subtitle's Access-Control-Allow-Origin (got %r)" % h5.get("access-control-allow-origin"))
    return 0, T.fails


class LanConn:
    """One sender's TLS connection to the fake Chromecast."""

    def __init__(self, dev, conn, peer):
        self.dev, self.conn, self.peer = dev, conn, peer
        self.wlock = threading.Lock()
        self.heard = time.monotonic()
        self.open = True
        self.closes = 0

    def send(self, dst, src, ns, obj):
        try:
            with self.wlock:
                self.conn.sendall(encode(src, dst, ns, json.dumps(obj, separators=(",", ":"))))
        except (OSError, ValueError):
            self.open = False

    def heartbeat(self):
        while self.open:
            time.sleep(5)
            if not self.open:
                break
            if time.monotonic() - self.heard > SENDER_QUIET_S:
                log("%s: nothing heard for %d s: dropped, as a Chromecast would" % (self.peer, SENDER_QUIET_S))
                self.open = False
                try:
                    self.conn.shutdown(socket.SHUT_RDWR)
                except OSError:
                    pass
                break
            self.send("sender-0", "receiver-0", NS_HB, {"type": "PING"})

    def load(self, src, req, msg):
        dev = self.dev
        code, fails = (int(dev.opts["load_error"]), ["--load-error"]) if dev.opts["load_error"] else check_media(self.peer, msg)
        with dev.lock:
            if code:
                log("  LOAD refused: detailedErrorCode %d (%s)" % (code, "; ".join(fails)))
                dev.state, dev.idle_reason = "IDLE", "ERROR"
                self.send(src, TRANSPORT, NS_MEDIA, {"type": "LOAD_FAILED", "requestId": req, "detailedErrorCode": code, "itemId": 1})
                err = {"type": "ERROR", "requestId": 0, "detailedErrorCode": code, "reason": "LOAD_FAILED" if code == 905 else "MEDIA_ERROR", "itemId": 1}
                dev.broadcast(TRANSPORT, NS_MEDIA, err)
                dev.broadcast(TRANSPORT, NS_MEDIA, dev.mstatus(0))
                return
            dev.media = {k: v for k, v in (msg.get("media") or {}).items() if k in ("contentId", "contentUrl", "streamType", "contentType", "metadata", "tracks")}
            dev.state, dev.idle_reason = ("PLAYING" if msg.get("autoplay", True) else "PAUSED"), ""
            dev.set_t(msg.get("currentTime", 0) or 0)
            dev.subs = bool(msg.get("activeTrackIds"))
            log("  playing from %.1f s%s%s" % (dev.t, ", subtitles on" if dev.subs else "", "; with %d problem(s) above" % len(fails) if fails else ""))
            self.send(src, TRANSPORT, NS_MEDIA, dev.mstatus(req))
            dev.broadcast(TRANSPORT, NS_MEDIA, dev.mstatus(0), but=self)

    def handle(self, f):
        dev = self.dev
        src, dst, ns = f[2].decode(errors="replace"), f[3].decode(errors="replace"), f[4].decode(errors="replace")
        msg = json.loads(f[6].decode("utf-8"))
        t, req = msg.get("type"), msg.get("requestId", 0)
        if ns != NS_HB:
            log("%s -> %s  %s %s" % (self.peer, dst, ns.rsplit(".", 1)[-1], t))
        if ns == NS_CONN:
            if t == "CLOSE":
                self.closes += 1
                log("  a CLOSE from the sender: Travel should never send one (it would stop the film)")
            return
        if ns == NS_HB:
            if t == "PING":
                self.send(src, dst, NS_HB, {"type": "PONG"})
            return
        with dev.lock:
            if ns == NS_RECV:
                if t == "GET_STATUS":
                    self.send(src, "receiver-0", NS_RECV, dev.rstatus(req))
                elif t == "LAUNCH":
                    if msg.get("appId") != "CC1AD845":
                        self.send(src, "receiver-0", NS_RECV, {"type": "LAUNCH_ERROR", "requestId": req, "reason": "NOT_FOUND"})
                        return
                    if not dev.app:
                        dev.app, dev.msid, dev.media = True, 0, None
                        dev.session = "%08x-fake-session" % random.getrandbits(32)
                    dev.broadcast("receiver-0", NS_RECV, dev.rstatus(0))
                    self.send(src, "receiver-0", NS_RECV, dev.rstatus(req))
                elif t == "SET_VOLUME":
                    v = msg.get("volume", {})
                    dev.vol = v.get("level", dev.vol)
                    dev.muted = v.get("muted", dev.muted)
                    self.send(src, "receiver-0", NS_RECV, dev.rstatus(req))
                    dev.broadcast("receiver-0", NS_RECV, dev.rstatus(0), but=self)
                elif t == "STOP":
                    dev.app, dev.msid, dev.media, dev.state = False, 0, None, "IDLE"
                    dev.broadcast(TRANSPORT, NS_CONN, {"type": "CLOSE"})
                    self.send(src, "receiver-0", NS_RECV, dev.rstatus(req))
                return
            if ns != NS_MEDIA:
                return
            if dst != TRANSPORT or not dev.app:
                self.send(src, dst, NS_MEDIA, {"type": "INVALID_REQUEST", "requestId": req, "reason": "INVALID_COMMAND"})
                return
            if t == "LOAD":
                dev.msid += 1
                dev.state, dev.media = "BUFFERING", None
                dev.broadcast(TRANSPORT, NS_MEDIA, dev.mstatus(0))
                # answered once the media has been fetched, as a receiver answers after it loads
                threading.Thread(target=self.load, args=(src, req, msg), daemon=True).start()
                return
            if t == "GET_STATUS":
                self.send(src, TRANSPORT, NS_MEDIA, dev.mstatus(req))
                return
            if msg.get("mediaSessionId") != dev.msid or not dev.msid:
                self.send(src, TRANSPORT, NS_MEDIA, {"type": "INVALID_REQUEST", "requestId": req, "reason": "INVALID_MEDIA_SESSION_ID"})
                return
            if t == "PAUSE":
                dev.set_t(dev.now_t())
                dev.state = "PAUSED"
            elif t == "PLAY":
                dev.set_t(dev.now_t())
                dev.state = "PLAYING"
            elif t == "SEEK":
                dev.set_t(msg.get("currentTime", dev.now_t()))
            elif t == "STOP":
                dev.set_t(dev.now_t())
                dev.state, dev.idle_reason = "IDLE", "CANCELLED"
            elif t == "EDIT_TRACKS_INFO":
                dev.subs = bool(msg.get("activeTrackIds"))
            else:
                self.send(src, TRANSPORT, NS_MEDIA, {"type": "INVALID_REQUEST", "requestId": req, "reason": "INVALID_COMMAND"})
                return
            log("  %s: %s at %.1f s%s" % (t, dev.state, dev.now_t(), ", subtitles on" if dev.subs else ""))
            self.send(src, TRANSPORT, NS_MEDIA, dev.mstatus(req))
            dev.broadcast(TRANSPORT, NS_MEDIA, dev.mstatus(0), but=self)

    def run(self):
        with self.dev.lock:
            self.dev.conns.add(self)
        threading.Thread(target=self.heartbeat, daemon=True).start()
        buf = b""
        try:
            while self.open:
                try:
                    data = self.conn.recv(65536)
                except socket.timeout:
                    continue
                if not data:
                    break
                self.heard = time.monotonic()
                buf += data
                while len(buf) >= 4:
                    n = struct.unpack(">I", buf[:4])[0]
                    if n == 0 or n > MAX_MSG:
                        log("%s: a frame of %d bytes: not a Cast channel, dropped" % (self.peer, n))
                        return
                    if len(buf) < 4 + n:
                        break
                    try:
                        self.handle(decode(buf[4:4 + n]))
                    except (ValueError, KeyError, IndexError, UnicodeDecodeError) as e:
                        log("%s: unreadable message (%s)" % (self.peer, e))
                    buf = buf[4 + n:]
        except (ssl.SSLError, OSError) as e:
            log("%s: %s" % (self.peer, e))
        finally:
            self.open = False
            with self.dev.lock:
                self.dev.conns.discard(self)
            try:
                self.conn.close()
            except OSError:
                pass
            log("%s: hung up%s" % (self.peer, "" if not self.closes else " (after %d CLOSE)" % self.closes))


# mDNS (RFC 6762) and DNS-SD (RFC 6763), the least a Cast sender needs: answers to PTR
# _googlecast._tcp.local, and SRV, TXT and A for the instance, as one response.
MDNS_GROUP, MDNS_PORT = "224.0.0.251", 5353


def dns_name(name):
    out = b""
    for label in name.rstrip(".").split("."):
        b = label.encode()
        out += bytes([len(b)]) + b
    return out + b"\0"


def dns_read_name(pkt, i, depth=0):
    labels = []
    while True:
        if i >= len(pkt) or depth > 10:
            raise ValueError("bad name")
        n = pkt[i]
        if n == 0:
            return ".".join(labels), i + 1
        if n & 0xC0 == 0xC0:
            ptr = ((n & 0x3F) << 8) | pkt[i + 1]
            rest, _ = dns_read_name(pkt, ptr, depth + 1)
            return ".".join(labels + ([rest] if rest else [])), i + 2
        labels.append(pkt[i + 1:i + 1 + n].decode(errors="replace"))
        i += 1 + n


def dns_rr(name, rtype, rclass, ttl, rdata):
    return dns_name(name) + struct.pack(">HHIH", rtype, rclass, ttl, len(rdata)) + rdata


class Mdns:
    def __init__(self, addr, name, port, instance_id):
        self.addr, self.port = addr, port
        self.service = "_googlecast._tcp.local"
        self.instance = "Chromecast-%s.%s" % (instance_id, self.service)
        self.host = "travel-rehearsal-%s.local" % instance_id[:8]
        self.txt = {"id": instance_id, "cd": instance_id[:32].upper(), "rm": "", "ve": "05", "md": "Chromecast",
                    "ic": "/setup/icon.png", "fn": name, "ca": "4101", "st": "0", "bs": "FA8FCA000000", "nf": "1", "rs": ""}
        self.sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM, socket.IPPROTO_UDP)
        self.sock.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
        if hasattr(socket, "SO_REUSEPORT"):
            self.sock.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEPORT, 1)
        self.sock.bind(("", MDNS_PORT))
        self.sock.setsockopt(socket.IPPROTO_IP, socket.IP_ADD_MEMBERSHIP, socket.inet_aton(MDNS_GROUP) + socket.inet_aton(addr))
        self.sock.setsockopt(socket.IPPROTO_IP, socket.IP_MULTICAST_IF, socket.inet_aton(addr))
        self.sock.setsockopt(socket.IPPROTO_IP, socket.IP_MULTICAST_TTL, 255)
        self.sock.setsockopt(socket.IPPROTO_IP, socket.IP_MULTICAST_LOOP, 1)

    def records(self, ttl, flush):
        cf = 0x8001 if flush else 0x0001   # the cache-flush bit, only on multicast answers
        txt = b"".join(bytes([len(e)]) + e for e in (("%s=%s" % kv).encode()[:255] for kv in self.txt.items()))
        ptr = dns_rr(self.service, 12, 0x0001, ttl, dns_name(self.instance))
        srv = dns_rr(self.instance, 33, cf, ttl, struct.pack(">HHH", 0, 0, self.port) + dns_name(self.host))
        return ptr, [srv, dns_rr(self.instance, 16, cf, ttl, txt), dns_rr(self.host, 1, cf, ttl, socket.inet_aton(self.addr))]

    def response(self, qid=0, question=b"", ttl=120, flush=True):
        ptr, extra = self.records(ttl, flush)
        return struct.pack(">HHHHHH", qid, 0x8400, 1 if question else 0, 1, 0, len(extra)) + question + ptr + b"".join(extra)

    def announce(self, ttl=120):
        self.sock.sendto(self.response(ttl=ttl), (MDNS_GROUP, MDNS_PORT))

    def serve(self):
        while True:
            try:
                pkt, (src, sport) = self.sock.recvfrom(9000)
            except OSError:
                return
            try:
                qid, flags, qd = struct.unpack(">HHH", pkt[:6])
                if flags & 0x8000:
                    continue   # a response, not a query
                i, ours, question = 12, False, b""
                for _ in range(qd):
                    start = i
                    name, i = dns_read_name(pkt, i)
                    qtype, _qclass = struct.unpack(">HH", pkt[i:i + 4])
                    i += 4
                    n = name.lower().rstrip(".")
                    if (n == self.service.lower() and qtype in (12, 255)) or \
                       (n == self.instance.lower() and qtype in (33, 16, 255)) or (n == self.host.lower() and qtype in (1, 255)):
                        ours, question = True, pkt[start:i]
                if not ours:
                    continue
                if sport != MDNS_PORT:   # a "legacy" one-shot query: answer it alone, as unicast
                    self.sock.sendto(self.response(qid, question, ttl=10, flush=False), (src, sport))
                    log("mDNS: answered a one-shot query from %s:%d" % (src, sport))
                else:
                    self.sock.sendto(self.response(), (MDNS_GROUP, MDNS_PORT))
                    log("mDNS: answered %s's search for Chromecasts" % src)
            except (ValueError, struct.error, IndexError):
                continue


def lan_address():
    """The address this PC has on the LAN: the one a route to the internet would leave from (no packet is sent)."""
    s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    try:
        s.connect(("192.0.2.1", 9))   # TEST-NET-1: only the routing table is asked
        return s.getsockname()[0]
    except OSError:
        return "127.0.0.1"
    finally:
        s.close()


def lan_main(argv):
    opts = {"bind": None, "port": 8009, "name": "Travel rehearsal TV", "mdns": True, "cert": None, "key": None,
            "duration": 5400, "load_error": 0, "log": None}
    i = 0
    while i < len(argv):
        a = argv[i]
        if a == "--no-mdns":
            opts["mdns"] = False
        elif a in ("--bind", "--port", "--name", "--cert", "--key", "--duration", "--load-error", "--log") and i + 1 < len(argv):
            i += 1
            opts[a[2:].replace("-", "_")] = argv[i]
        else:
            sys.exit("fake_receiver.py --lan: unknown option %s (see the top of this file)" % a)
        i += 1
    opts["port"], opts["duration"] = int(opts["port"]), float(opts["duration"])
    opts["load_error"] = int(opts["load_error"] or 0)
    addr = opts["bind"] or lan_address()
    global _log_file
    if opts["log"]:
        _log_file = open(opts["log"], "a", encoding="utf-8")
    tmp = None
    cert, key = opts["cert"], opts["key"]
    if not (cert and key):
        tmp = tempfile.TemporaryDirectory(prefix="fake-chromecast-")
        cert, key = os.path.join(tmp.name, "cert.pem"), os.path.join(tmp.name, "key.pem")
        subprocess.run(["openssl", "req", "-x509", "-newkey", "rsa:2048", "-nodes", "-keyout", key, "-out", cert, "-days", "1",
                        "-subj", "/CN=fake-chromecast"], check=True, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    ctx = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
    ctx.minimum_version = ssl.TLSVersion.TLSv1_2
    ctx.load_cert_chain(cert, key)
    srv = socket.socket()
    srv.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
    srv.bind((addr, opts["port"]))
    srv.listen(4)
    dev = Device(opts)
    instance_id = "%032x" % random.getrandbits(128)
    log("fake Chromecast %r: TLS on %s:%d, film %d s long%s" % (opts["name"], addr, opts["port"], opts["duration"],
                                                                ", every LOAD refused with %d" % opts["load_error"] if opts["load_error"] else ""))
    md = None
    if opts["mdns"]:
        try:
            md = Mdns(addr, opts["name"], opts["port"], instance_id)
            threading.Thread(target=md.serve, daemon=True).start()
            md.announce()
            log("mDNS: _googlecast._tcp announced from %s as %s" % (addr, md.instance))
        except OSError as e:
            md = None
            log("mDNS: couldn't listen on port 5353 (%s); save %s as the TV's address in Admin instead" % (e, addr))
    else:
        log("no mDNS: save %s as the TV's address in Admin, Pages, Play on TV" % addr)
    def ticker():   # the end of the film, said to every sender as the receiver says it
        while True:
            time.sleep(1)
            with dev.lock:
                if dev.state == "PLAYING" and dev.now_t() >= dev.duration:
                    log("  the film ended")
                    dev.broadcast(TRANSPORT, NS_MEDIA, dev.mstatus(0))
    threading.Thread(target=ticker, daemon=True).start()
    try:
        while True:
            raw, peer = srv.accept()
            raw.settimeout(15)
            try:
                conn = ctx.wrap_socket(raw, server_side=True)
            except (ssl.SSLError, OSError) as e:
                log("%s: TLS handshake failed: %s" % (peer[0], e))
                raw.close()
                continue
            conn.settimeout(1)
            log("%s: connected, %s %s" % (peer[0], conn.version(), conn.cipher()[0]))
            threading.Thread(target=LanConn(dev, conn, peer[0]).run, daemon=True).start()
    except KeyboardInterrupt:
        log("stopping")
    finally:
        if md:
            try:
                md.announce(ttl=0)   # goodbye: senders forget it at once
            except OSError:
                pass
        srv.close()
        if tmp:
            tmp.cleanup()


def main():
    if len(sys.argv) > 1 and sys.argv[1] == "--lan":
        lan_main(sys.argv[2:])
        return
    cert, key, portfile = sys.argv[1:4]
    ctx = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
    ctx.load_cert_chain(cert, key)
    srv = socket.socket()
    srv.bind(("127.0.0.1", 0))
    srv.listen(1)
    srv.settimeout(60)
    with open(portfile + ".tmp", "w") as f:
        f.write(str(srv.getsockname()[1]))
    import os
    os.replace(portfile + ".tmp", portfile)
    raw, _ = srv.accept()
    raw.settimeout(60)
    conn = ctx.wrap_socket(raw, server_side=True)
    rx = Receiver(conn)
    rx.run()
    fails = check(rx)
    for f in fails:
        print("FAIL  fake_receiver: " + f)
    print("fake_receiver: %d messages, %s, %d failed" % (len(rx.log), conn.version(), len(fails)))
    sys.exit(1 if fails else 0)


if __name__ == "__main__":
    main()
