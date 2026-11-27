#!/usr/bin/env python3
"""fake_receiver.py - a Chromecast's Cast channel, for casttls (docs/play-on-tv.md).

    fake_receiver.py CERT KEY PORTFILE

Listens on 127.0.0.1 (a port of its own; written to PORTFILE), takes one TLS connection and plays
the Default Media Receiver: CONNECT, PING/PONG, GET_STATUS, LAUNCH, LOAD, PLAY/PAUSE/SEEK,
EDIT_TRACKS_INFO, SET_VOLUME, STOP. It has its own protobuf code (stdlib only), written from
cast_channel.proto, not from NomadCastCore.h. When the sender hangs up it checks what it was sent
and exits 0, or prints FAIL lines and exits 1.
"""
import json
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


def main():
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
