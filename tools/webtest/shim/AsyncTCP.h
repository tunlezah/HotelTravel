// AsyncTCP.h for tools/webtest: a connection the test drives by hand. Data goes in through
// feed(), which calls the web server's onData handler exactly as AsyncTCP's receive callback
// does; whatever the server writes back is kept in `out`, and close()/abort() are recorded.
// As in AsyncTCP, closing doesn't call the disconnect handler there and then: the test calls
// disconnect() when it is done, and the request deletes this client in that callback.
#pragma once
#include <Arduino.h>
#include <functional>
#include <string>

#define ASYNC_WRITE_FLAG_COPY 0x01
#define ASYNC_WRITE_FLAG_MORE 0x02
#define CONFIG_ASYNC_TCP_RUNNING_CORE -1

struct tcp_pcb;
enum tcp_state { CLOSED = 0, LISTEN = 1, SYN_SENT = 2, SYN_RCVD = 3, ESTABLISHED = 4, FIN_WAIT_1 = 5, FIN_WAIT_2 = 6, CLOSE_WAIT = 7, CLOSING = 8, LAST_ACK = 9, TIME_WAIT = 10 };
struct pbuf;
class AsyncClient;
typedef std::function<void(void *, AsyncClient *)> AcConnectHandler;
typedef std::function<void(void *, AsyncClient *, size_t len, uint32_t time)> AcAckHandler;
typedef std::function<void(void *, AsyncClient *, int8_t error)> AcErrorHandler;
typedef std::function<void(void *, AsyncClient *, void *data, size_t len)> AcDataHandler;
typedef std::function<void(void *, AsyncClient *, struct pbuf *pb)> AcPacketHandler;
typedef std::function<void(void *, AsyncClient *, uint32_t time)> AcTimeoutHandler;

class AsyncClient {
 public:
  std::string out;             // every byte the server sent
  bool closed = false, aborted = false;
  size_t room = 64 * 1024;     // what space() reports

  AsyncClient(tcp_pcb * = nullptr) {}
  // AsyncTCP: data arrives (a pbuf's worth); the server parses it in place, so it gets its own
  // copy, kept outside operator new so a test that counts the server's memory doesn't see it
  void feed(const char *d, size_t n) {
    if (closed || !data_) return;
    static char *buf = nullptr;
    static size_t cap = 0;
    if (n > cap) { free(buf); cap = n; buf = (char *)malloc(cap); }
    memcpy(buf, d, n);
    data_(dataArg_, this, buf, n);
  }
  // the phone acknowledges everything sent so far
  void ackAll() {
    if (!ack_ || closed) return;
    const size_t n = out.size() - acked_;
    acked_ = out.size();
    ack_(ackArg_, this, n, 0);
  }
  void disconnect() { if (!dropped_) { dropped_ = true; if (disc_) disc_(discArg_, this); } }

  void close(bool) { close(); }
  void close() { closed = true; }
  int8_t abort() { aborted = closed = true; return -13; }
  bool canSend() const { return !closed; }
  size_t space() const { return closed ? 0 : room; }
  size_t add(const char *d, size_t n, uint8_t = ASYNC_WRITE_FLAG_COPY) { if (closed) return 0; out.append(d, n); return n; }
  bool send() { return !closed; }
  size_t write(const char *d, size_t n, uint8_t f = ASYNC_WRITE_FLAG_COPY) { return add(d, n, f); }
  size_t write(const char *d) { return write(d, strlen(d)); }
  bool connected() const { return !closed; }
  bool disconnecting() const { return closed; }
  bool freeable() const { return closed; }
  uint32_t getRxTimeout() const { return 0; }
  void setRxTimeout(uint32_t) {}
  uint32_t getAckTimeout() const { return 0; }
  void setAckTimeout(uint32_t) {}
  void setNoDelay(bool) const {}
  bool getNoDelay() { return false; }
  void setKeepAlive(uint32_t, uint8_t) {}
  uint16_t getMss() const { return 1436; }
  uint16_t remotePort() const { return 50000; }
  uint16_t localPort() const { return 80; }
  IPAddress remoteIP() const { return IPAddress(192, 168, 4, 2); }
  IPAddress localIP() const { return IPAddress(192, 168, 4, 1); }
  uint32_t getRemoteAddress() const { return remoteIP(); }
  uint32_t getLocalAddress() const { return localIP(); }
  const char *stateToString() const { return closed ? "Closed" : "Established"; }
  tcp_pcb *pcb() { return nullptr; }

  void onConnect(AcConnectHandler, void * = 0) {}
  void onDisconnect(AcConnectHandler cb, void *a = 0) { disc_ = cb; discArg_ = a; }
  void onAck(AcAckHandler cb, void *a = 0) { ack_ = cb; ackArg_ = a; }
  void onError(AcErrorHandler, void * = 0) {}
  void onData(AcDataHandler cb, void *a = 0) { data_ = cb; dataArg_ = a; }
  void onPacket(AcPacketHandler, void * = 0) {}
  void onTimeout(AcTimeoutHandler, void * = 0) {}
  void onPoll(AcConnectHandler, void * = 0) {}

 private:
  AcDataHandler data_;
  AcAckHandler ack_;
  AcConnectHandler disc_;
  void *dataArg_ = nullptr, *ackArg_ = nullptr, *discArg_ = nullptr;
  bool dropped_ = false;
  size_t acked_ = 0;
};

class AsyncServer {
 public:
  AsyncServer(uint16_t) {}
  AsyncServer(IPAddress, uint16_t) {}
  void onClient(AcConnectHandler cb, void *arg) { client_ = cb; arg_ = arg; last() = this; }
  static AsyncServer *&last() { static AsyncServer *s = nullptr; return s; }
  void begin() {}
  void end() {}
  void setNoDelay(bool) {}
  bool getNoDelay() { return false; }
  uint8_t status() const { return 1; }
  // a new connection, as AsyncTCP's accept hands it to the web server
  void accept(AsyncClient *c) { if (client_) client_(arg_, c); }
 private:
  AcConnectHandler client_;
  void *arg_ = nullptr;
};
