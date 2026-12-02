// the port's local network link: copies of the game on the same network find each other and swap their player
// snapshots and the messages waiting for each other (text, help, gifts). the protocol is neutral (Link.cpp); each
// platform gives the small socket backend below (Posix.cpp on the mac; the vita gets its own, plus ad-hoc).
#pragma once

#include <cstddef>
#include <cstdint>

namespace port::net {

// starts the link thread; does nothing when ZAMF_NO_LAN is set.
void Start();

// the platform backend. handles are small ints, -1 on failure; addresses are ipv4 in host order.
struct Address {
    uint32_t ip = 0;
    uint16_t port = 0;
};

int UdpOpen(uint16_t port);
bool UdpBroadcast(int handle, uint16_t port, const void* data, size_t size);
// bytes received, 0 on timeout, -1 on error.
int UdpReceive(int handle, void* buffer, size_t size, Address& from, int timeoutMs);
// listens on any free port, which it returns in port.
int TcpListen(uint16_t& port);
int TcpAccept(int handle, int timeoutMs, Address& from);
int TcpConnect(const Address& to, int timeoutMs);
bool TcpSendAll(int handle, const void* data, size_t size, int timeoutMs);
bool TcpReceiveAll(int handle, void* data, size_t size, int timeoutMs);
void Close(int handle);
bool StartThread(void (*function)());
uint64_t NowMs();

}
