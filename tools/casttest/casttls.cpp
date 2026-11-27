// casttls - NomadCastCore.h's Session over real TLS, to fake_receiver.py (docs/play-on-tv.md).
//
//   casttls PORT
//
// mbedTLS 3.6 as a client limited to TLS 1.2 with no certificate check, the way the device's
// NetworkClientSecure connects to a Chromecast (setInsecure; TLS 1.3 is off in its build). Plays
// a film with subtitles, pauses, seeks, sets the volume, turns the subtitles off, reads the
// status, stops the player, and hangs up without a CLOSE. fake_receiver.py checks the other side.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <string>

#include <mbedtls/ctr_drbg.h>
#include <mbedtls/entropy.h>
#include <mbedtls/error.h>
#include <mbedtls/net_sockets.h>
#include <mbedtls/ssl.h>
#include <psa/crypto.h>

#include "../../firmware/JcorpNomadProject/NomadCastCore.h"

using namespace nomadcast;

static int g_pass = 0, g_fail = 0;
static void check(bool ok, const char *what, int line) {
  if (ok) { g_pass++; return; }
  g_fail++;
  printf("FAIL  casttls line %d: %s\n", line, what);
}
#define T(expr) check((expr), #expr, __LINE__)

class TlsTransport : public Transport {
 public:
  mbedtls_net_context net;
  mbedtls_ssl_context ssl;
  mbedtls_ssl_config conf;
  mbedtls_entropy_context entropy;
  mbedtls_ctr_drbg_context drbg;
  bool up = false;

  TlsTransport() {
    mbedtls_net_init(&net);
    mbedtls_ssl_init(&ssl);
    mbedtls_ssl_config_init(&conf);
    mbedtls_entropy_init(&entropy);
    mbedtls_ctr_drbg_init(&drbg);
  }
  ~TlsTransport() override {
    mbedtls_net_free(&net);
    mbedtls_ssl_free(&ssl);
    mbedtls_ssl_config_free(&conf);
    mbedtls_ctr_drbg_free(&drbg);
    mbedtls_entropy_free(&entropy);
  }
  bool connect(const char *port) {
    const char *pers = "casttls";
    if (mbedtls_ctr_drbg_seed(&drbg, mbedtls_entropy_func, &entropy, (const unsigned char *)pers, strlen(pers))) return false;
    if (mbedtls_net_connect(&net, "127.0.0.1", port, MBEDTLS_NET_PROTO_TCP)) return false;
    if (mbedtls_ssl_config_defaults(&conf, MBEDTLS_SSL_IS_CLIENT, MBEDTLS_SSL_TRANSPORT_STREAM, MBEDTLS_SSL_PRESET_DEFAULT)) return false;
    mbedtls_ssl_conf_authmode(&conf, MBEDTLS_SSL_VERIFY_NONE);   // a Chromecast's certificate is self-signed
    mbedtls_ssl_conf_max_tls_version(&conf, MBEDTLS_SSL_VERSION_TLS1_2);
    mbedtls_ssl_conf_rng(&conf, mbedtls_ctr_drbg_random, &drbg);
    if (mbedtls_ssl_setup(&ssl, &conf)) return false;
    mbedtls_ssl_set_bio(&ssl, &net, mbedtls_net_send, nullptr, mbedtls_net_recv_timeout);
    int r;
    while ((r = mbedtls_ssl_handshake(&ssl)) != 0) {
      if (r != MBEDTLS_ERR_SSL_WANT_READ && r != MBEDTLS_ERR_SSL_WANT_WRITE) {
        char e[120];
        mbedtls_strerror(r, e, sizeof(e));
        printf("casttls: handshake failed: %s\n", e);
        return false;
      }
    }
    up = true;
    return true;
  }
  bool write(const uint8_t *p, size_t n) override {
    while (n) {
      const int r = mbedtls_ssl_write(&ssl, p, n);
      if (r == MBEDTLS_ERR_SSL_WANT_READ || r == MBEDTLS_ERR_SSL_WANT_WRITE) continue;
      if (r <= 0) return false;
      p += r;
      n -= (size_t)r;
    }
    return true;
  }
  int read(uint8_t *p, size_t n, uint32_t waitMs) override {
    mbedtls_ssl_conf_read_timeout(&conf, waitMs ? waitMs : 1);
    const int r = mbedtls_ssl_read(&ssl, p, n);
    if (r > 0) return r;
    if (r == MBEDTLS_ERR_SSL_TIMEOUT || r == MBEDTLS_ERR_SSL_WANT_READ) return 0;
    return -1;
  }
  uint32_t millis() override {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint32_t)(ts.tv_sec * 1000 + ts.tv_nsec / 1000000);
  }
};

int main(int argc, char **argv) {
  if (argc < 2) { fprintf(stderr, "usage: casttls PORT\n"); return 2; }
  if (psa_crypto_init() != PSA_SUCCESS) { printf("casttls: psa_crypto_init failed\n"); return 2; }
  TlsTransport t;
  T(t.connect(argv[1]));
  if (!t.up) { printf("%d passed, %d failed\n", g_pass, g_fail); return 1; }
  T(strcmp(mbedtls_ssl_get_version(&t.ssl), "TLSv1.2") == 0);

  Session s(t);
  T(s.open());
  LoadRequest r;
  r.url = "http://192.168.8.20/media?file=/Movies/F%C3%A9lix%20%26%20Co.mp4";
  r.title = "F\xc3\xa9lix & \"Co\"";
  r.subUrl = "http://192.168.8.20/api/cast/sub?file=/Movies/F%C3%A9lix%20%26%20Co.en.srt";
  r.subLang = "en";
  r.subName = "EN";
  r.start = 30;
  T(s.load(r));
  T(s.ms.playerState == "PLAYING" && s.ms.mediaSessionId == 1 && s.ms.duration == 5400 && s.ms.subsOn);
  for (int i = 0; i < 5; i++) T(s.pump(100));   // the receiver's PING comes after the load
  T(s.command("PAUSE") && s.ms.playerState == "PAUSED");
  T(s.seek(600) && s.ms.currentTime == 600);
  T(s.volume(0.3) && s.rs.volume == 0.3);
  T(s.subtitles(false) && !s.ms.subsOn);
  T(s.mediaStatus() && s.ms.have && s.ms.currentTime == 600 && s.ms.playerState == "PAUSED");
  T(s.stopApp() && !s.rs.appRunning);
  if (!s.error().empty()) printf("casttls: last error: %s\n", s.error().c_str());
  // hang up: the TLS close, never a Cast CLOSE
  mbedtls_ssl_close_notify(&t.ssl);
  printf("%d passed, %d failed\n", g_pass, g_fail);
  return g_fail ? 1 : 0;
}
