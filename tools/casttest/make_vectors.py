#!/usr/bin/env python3
"""make_vectors.py - golden CastMessage frames from Google's protobuf library, for casttest.

    python3 -m venv /tmp/v && /tmp/v/bin/pip install protobuf
    /tmp/v/bin/python tools/casttest/make_vectors.py > tools/casttest/vectors.txt

The C++ encoder and decoder in NomadCastCore.h are written by hand; these frames are made by the
reference implementation from the message's definition (cast_channel.proto in Chromium, the same
fields pychromecast's generated module has), so the two are checked against each other, not
against themselves. The output is committed: casttest needs nothing installed. Each line:
    <src>\t<dst>\t<namespace>\t<payload: UTF-8 JSON, hex>\t<frame hex: 4-byte length + message>
"""
import json
import struct
import sys

from google.protobuf import descriptor_pb2, descriptor_pool, message_factory

f = descriptor_pb2.FileDescriptorProto(name="cast_channel.proto", package="cast_channel", syntax="proto2")
m = f.message_type.add(name="CastMessage")
pv = m.enum_type.add(name="ProtocolVersion"); pv.value.add(name="CASTV2_1_0", number=0)
pt = m.enum_type.add(name="PayloadType"); pt.value.add(name="STRING", number=0); pt.value.add(name="BINARY", number=1)
F = descriptor_pb2.FieldDescriptorProto
for name, num, typ, label, tname in [
    ("protocol_version", 1, F.TYPE_ENUM, F.LABEL_REQUIRED, ".cast_channel.CastMessage.ProtocolVersion"),
    ("source_id", 2, F.TYPE_STRING, F.LABEL_REQUIRED, None),
    ("destination_id", 3, F.TYPE_STRING, F.LABEL_REQUIRED, None),
    ("namespace", 4, F.TYPE_STRING, F.LABEL_REQUIRED, None),
    ("payload_type", 5, F.TYPE_ENUM, F.LABEL_REQUIRED, ".cast_channel.CastMessage.PayloadType"),
    ("payload_utf8", 6, F.TYPE_STRING, F.LABEL_OPTIONAL, None),
    ("payload_binary", 7, F.TYPE_BYTES, F.LABEL_OPTIONAL, None),
]:
    fd = m.field.add(name=name, number=num, type=typ, label=label)
    if tname:
        fd.type_name = tname
pool = descriptor_pool.DescriptorPool()
pool.Add(f)
CastMessage = message_factory.GetMessageClass(pool.FindMessageTypeByName("cast_channel.CastMessage"))

CONN, HB = "urn:x-cast:com.google.cast.tp.connection", "urn:x-cast:com.google.cast.tp.heartbeat"
RECV, MEDIA = "urn:x-cast:com.google.cast.receiver", "urn:x-cast:com.google.cast.media"
long_title = "A film with a long title, é 中文 and \U0001f3ac " + "x" * 300
cases = [
    ("sender-0", "receiver-0", CONN, {"type": "CONNECT"}),
    ("sender-0", "receiver-0", HB, {"type": "PING"}),
    ("receiver-0", "sender-0", HB, {"type": "PONG"}),
    ("sender-0", "receiver-0", RECV, {"type": "LAUNCH", "appId": "CC1AD845", "requestId": 1}),
    ("sender-0", "web-5", MEDIA, {"type": "LOAD", "requestId": 7, "sessionId": "abc-123",
                                   "media": {"contentId": "http://192.168.8.20/media?file=%2FMovies%2FFilm.mp4",
                                             "streamType": "BUFFERED", "contentType": "video/mp4",
                                             "metadata": {"metadataType": 0, "title": long_title}},
                                   "currentTime": 12.5, "autoplay": True}),
    ("web-5", "*", MEDIA, {"type": "MEDIA_STATUS", "requestId": 0, "status": [{"mediaSessionId": 1, "playerState": "PLAYING",
                                                                              "currentTime": 42.25, "media": {"duration": 5400.5}}]}),
    ("sender-0", "receiver-0", RECV, {"type": "GET_STATUS", "requestId": 20000}),
]
for i in range(len(cases)):
    src, dst, ns, payload = cases[i]
    text = json.dumps(payload, ensure_ascii=False, separators=(",", ":"))
    msg = CastMessage(protocol_version=0, source_id=src, destination_id=dst, namespace=ns, payload_type=0, payload_utf8=text)
    body = msg.SerializeToString()
    frame = struct.pack(">I", len(body)) + body
    sys.stdout.write("\t".join([src, dst, ns, text.encode("utf-8").hex(), frame.hex()]) + "\n")
