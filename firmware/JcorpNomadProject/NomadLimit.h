// NomadLimit.h - the size limit every request is held to before its body is read. On its own,
// with nothing from the sketch, so tools/webtest runs it with the carried web server on a PC.
#pragma once
#include <Arduino.h>
#include <strings.h>   // strncasecmp
#include "src/AsyncWebServer/ESPAsyncWebServer.h"   // carried here, with Nomad's limits (src/AsyncWebServer/README.md)

// The first handler asked about every request: one that is too big is taken here and answered
// 413 before its body is read. Upstream's server has no limit on body size, and each parameter
// is an allocation in internal RAM, so one request could take the memory films need (the
// carried copy also caps parameters and multipart parts, see src/AsyncWebServer/README.md).
// Bodies that are streamed to the card pass: the interface and firmware stages (raw bytes,
// sized by their own handlers) and /upload's multipart files. Only /upload is sent multipart
// (nomad-utils.js); anywhere else a multipart body is held to the same limits as a form.
class NomadLimitHandler : public AsyncWebHandler {
public:
  bool canHandle(AsyncWebServerRequest *r) const override {
    if (r->params() > 64) return true;                           // the address line alone
    const size_t len = r->contentLength();
    if (!len) return false;
    const String &u = r->url();
    // only as raw bytes, as admin.js sends them: as a form (or text/plain "a=...") the server
    // would collect the whole body into one String before the handler sees any of it
    if ((u == "/api/update/stage" || u == "/api/firmware/stage") &&
        r->contentType().equalsIgnoreCase("application/octet-stream")) return false;
    // the server takes the type in any case (strncasecmp), so this does too
    if (u == "/upload" && !strncasecmp(r->contentType().c_str(), "multipart/", 10)) return false;
    if (u == "/api/update/manifest") return len > 384u * 1024u;   // NOMAD_UI_MANIFEST_MAX, in PSRAM
    return len > (u == "/save" ? 256u * 1024u : 16u * 1024u);
  }
  void handleRequest(AsyncWebServerRequest *r) override {
    r->send(413, "application/json", "{\"error\":\"Too large\"}");
  }
};
