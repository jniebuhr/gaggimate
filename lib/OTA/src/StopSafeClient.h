#ifndef STOP_SAFE_CLIENT_H
#define STOP_SAFE_CLIENT_H

// arduino-esp32 2.0.x WiFiClientSecure::stop() leaves the socket at 0, so the next stop()
// calls close(0) and closes whatever file holds fd 0. lwIP sockets never use fd 0, so reset it.
// 3.x is not affected; GitHubOTA.h uses this only on 2.x.
template <class Base> class StopSafeClient : public Base {
  public:
    using Base::Base;

    void stop() override {
        Base::stop();
        if (this->sslclient != nullptr && this->sslclient->socket == 0) {
            this->sslclient->socket = -1;
        }
    }
};

#endif // STOP_SAFE_CLIENT_H
