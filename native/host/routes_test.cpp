// Tests for the socket layer's subnet-route check (make routes-test).
#include <arpa/inet.h>
#include <cassert>
#include <cstdio>
#include <cstring>

#include "vsock.hpp"

using tsnx::VSock;

static bool Routed(const char *ip) {
    sockaddr_in a{};
    a.sin_family = AF_INET;
    inet_pton(AF_INET, ip, &a.sin_addr);
    return VSock::IsTailnetAddr(reinterpret_cast<sockaddr *>(&a));
}

static bool Dst(const char *ip) {
    sockaddr_in a{};
    a.sin_family = AF_INET;
    inet_pton(AF_INET, ip, &a.sin_addr);
    return VSock::IsRoutedDst(reinterpret_cast<sockaddr *>(&a));
}

static bool Dst6(const char *ip) {
    sockaddr_in6 a{};
    a.sin6_family = AF_INET6;
    inet_pton(AF_INET6, ip, &a.sin6_addr);
    return VSock::IsRoutedDst(reinterpret_cast<sockaddr *>(&a));
}

static TsnxPrefix V6(const char *ip, uint8_t len) {
    TsnxPrefix p{};
    p.family = 6;
    p.len = len;
    inet_pton(AF_INET6, ip, p.ip);
    return p;
}

static TsnxPrefix V4(const char *ip, uint8_t len) {
    TsnxPrefix p{};
    p.family = 4;
    p.len = len;
    inet_pton(AF_INET, ip, p.ip);
    return p;
}

int main() {
    assert(Routed("100.100.1.2") && !Routed("192.168.1.10"));
    const TsnxPrefix routes[] = {V4("192.168.1.0", 24), V4("10.0.0.0", 8), V4("172.16.5.0", 24)};
    VSock::SetRoutes(routes, 3);
    assert(Routed("192.168.1.10") && Routed("10.200.0.1") && Routed("172.16.5.9"));
    assert(!Routed("192.168.2.1") && !Routed("172.16.6.1"));
    // At home on 192.168.1.0/24: that route stays local, the others don't.
    VSock::SetLocalNet(ntohl(inet_addr("192.168.1.50")), 24);
    assert(!Routed("192.168.1.10") && Routed("10.200.0.1"));
    // On 10.5.0.0/16 (inside the 10/8 route): the whole overlapping route stays local.
    VSock::SetLocalNet(ntohl(inet_addr("10.5.3.3")), 16);
    assert(Routed("192.168.1.10") && !Routed("10.200.0.1"));
    // On 172.16.0.0/16 (containing the 172.16.5/24 route).
    VSock::SetLocalNet(ntohl(inet_addr("172.16.9.9")), 16);
    assert(!Routed("172.16.5.9"));
    // Offline: every route is used.
    VSock::SetLocalNet(0, 32);
    assert(Routed("192.168.1.10") && Routed("172.16.5.9"));
    VSock::SetRoutes(nullptr, 0);
    assert(!Routed("192.168.1.10") && Routed("100.64.0.1"));

    // Exit node: a default route captures internet destinations...
    const TsnxPrefix exit_routes[] = {V4("0.0.0.0", 0), V6("::", 0)};
    VSock::SetRoutes(exit_routes, 2);
    VSock::SetLocalNet(ntohl(inet_addr("192.168.1.50")), 24);
    VSock::SetExitCapture(true, true);
    assert(Dst("203.0.113.7") && Dst("8.8.8.8") && Dst("100.64.0.1"));
    assert(Dst6("2001:db8::1") && Dst6("fd7a:115c:a1e0::1"));
    // ...but never the LAN (allow-lan), loopback, link-local, multicast,
    // broadcast or unspecified; and a public bind address is not tailnet.
    assert(!Dst("192.168.1.10") && !Dst("192.168.1.1"));
    assert(Dst("192.168.2.10"));  // other private nets go via the exit node
    assert(!Dst("127.0.0.1") && !Dst("0.0.0.0") && !Dst("169.254.1.1"));
    assert(!Dst("224.0.0.251") && !Dst("255.255.255.255"));
    assert(!Dst6("::1") && !Dst6("fe80::1") && !Dst6("ff02::1") && !Dst6("::"));
    assert(!Routed("203.0.113.7") && Routed("100.64.0.1"));
    // allow-lan off: the LAN goes via the exit node too.
    VSock::SetExitCapture(true, false);
    assert(Dst("192.168.1.10"));
    // Paused: capture off, internet direct, tailnet still routed.
    VSock::SetExitCapture(false, true);
    assert(!Dst("203.0.113.7") && Dst("100.64.0.1"));
    // No default route: no capture at all.
    VSock::SetExitCapture(true, true);
    VSock::SetRoutes(nullptr, 0);
    assert(!Dst("203.0.113.7") && Dst("100.64.0.1"));
    std::puts("routes-test: ok");
}
