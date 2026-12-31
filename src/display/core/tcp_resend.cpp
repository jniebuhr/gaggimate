#include <lwip/priv/tcp_priv.h>

extern "C" struct tcp_pcb *__real_tcp_alloc(u8_t prio);

// Arduino's prebuilt lwIP waits 3 s before it resends the first lost packet of a connection, so a weak Wi-Fi link stalls the web
// UI for seconds at a time. Start at the 1 s that RFC 6298 recommends; lwIP adapts to the measured round trip from there. The
// linker routes only incoming connections (web UI and WebSocket) through here.
extern "C" struct tcp_pcb *__wrap_tcp_alloc(u8_t prio) {
    struct tcp_pcb *pcb = __real_tcp_alloc(prio);
    if (pcb != nullptr)
        pcb->rto = pcb->sv = 1000 / TCP_SLOW_INTERVAL;
    return pcb;
}
