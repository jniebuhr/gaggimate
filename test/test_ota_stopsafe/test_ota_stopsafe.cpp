// Unit tests: StopSafeClient never lets WiFiClientSecure::stop() close fd 0.
// Host-side, no ESP32/Arduino runtime -- pio test -e native -f test_ota_stopsafe.

#include <unity.h>

#include <cstring>
#include <vector>

#include "StopSafeClient.h"

// Stand-in for arduino-esp32 2.0.17 WiFiClientSecure: stop() closes the socket if >= 0, then
// stop_ssl_socket() memsets the context, leaving socket at 0. A failed connect() calls stop().
static std::vector<int> g_closed;

struct FakeSslContext {
    int socket;
    int handshake_timeout;
    int socket_timeout;
};

class FakeSecureClient {
  public:
    FakeSecureClient() {
        sslclient = new FakeSslContext;
        std::memset(sslclient, 0, sizeof(*sslclient));
        sslclient->socket = -1;
        sslclient->handshake_timeout = 120000;
    }
    virtual ~FakeSecureClient() {
        stop();
        delete sslclient;
    }
    virtual void stop() {
        if (sslclient->socket >= 0) {
            g_closed.push_back(sslclient->socket);
            sslclient->socket = -1;
        }
        stopSslSocket();
    }
    int connectOk(int fd) {
        sslclient->socket = fd;
        return 1;
    }
    int connectTlsFails(int fd) {
        sslclient->socket = fd;
        stop();
        return 0;
    }
    int fd() const { return sslclient->socket; }

  protected:
    FakeSslContext *sslclient;

  private:
    void stopSslSocket() {
        if (sslclient->socket >= 0) {
            g_closed.push_back(sslclient->socket);
            sslclient->socket = -1;
        }
        int handshake = sslclient->handshake_timeout;
        int socketTimeout = sslclient->socket_timeout;
        std::memset(sslclient, 0, sizeof(*sslclient));
        sslclient->handshake_timeout = handshake;
        sslclient->socket_timeout = socketTimeout;
    }
};

using SafeClient = StopSafeClient<FakeSecureClient>;

static void assertClosed(const std::vector<int> &want) {
    TEST_ASSERT_EQUAL_UINT32(want.size(), g_closed.size());
    for (size_t i = 0; i < want.size(); i++) {
        TEST_ASSERT_EQUAL_INT(want[i], g_closed[i]);
    }
}

void setUp() { g_closed.clear(); }
void tearDown() {}

// Control: without the wrapper, a failed connect followed by another stop() closes fd 0.
void test_unwrapped_client_closes_fd0() {
    {
        FakeSecureClient c;
        c.connectTlsFails(49);
        c.stop();
    }
    assertClosed({49, 0, 0});
}

// HTTPClient calls stop() through a base pointer after connect() has already stopped.
void test_failed_connect_then_stop_closes_only_the_socket() {
    SafeClient c;
    FakeSecureClient *base = &c;
    c.connectTlsFails(49);
    base->stop();
    assertClosed({49});
    TEST_ASSERT_EQUAL_INT(-1, c.fd());
}

void test_destructor_after_failed_connect_never_closes_fd0() {
    {
        SafeClient c;
        c.connectTlsFails(49);
    }
    assertClosed({49});
}

void test_live_socket_is_still_closed() {
    SafeClient c;
    c.connectOk(48);
    c.stop();
    assertClosed({48});
}

int main(int, char **) {
    UNITY_BEGIN();
    RUN_TEST(test_unwrapped_client_closes_fd0);
    RUN_TEST(test_failed_connect_then_stop_closes_only_the_socket);
    RUN_TEST(test_destructor_after_failed_connect_never_closes_fd0);
    RUN_TEST(test_live_socket_is_still_closed);
    return UNITY_END();
}
