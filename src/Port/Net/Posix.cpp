// the link's socket backend over posix sockets (mac, and the vita through newlib).
#include "PortNet.h"

#include <arpa/inet.h>
#include <cerrno>
#include <cstdio>
#include <chrono>
#include <cstring>
#include <fcntl.h>
#include <netinet/in.h>
#include <poll.h>
#include <sys/socket.h>
#include <thread>
#include <unistd.h>

#ifdef __vita__
#include <psp2/net/netctl.h>
#endif

namespace port::net {

namespace {

bool L_Wait(int handle, short events, int timeoutMs)
{
    pollfd fd = {handle, events, 0};
    return poll(&fd, 1, timeoutMs) > 0 && (fd.revents & events) != 0;
}

void L_NoSigPipe(int handle)
{
#ifdef SO_NOSIGPIPE // the vita has no signals to stop
    int on = 1;
    setsockopt(handle, SOL_SOCKET, SO_NOSIGPIPE, &on, sizeof(on));
#endif
}

}

int UdpOpen(uint16_t port)
{
    int handle = socket(AF_INET, SOCK_DGRAM, 0);
    if (handle < 0)
        return -1;
    int on = 1;
    setsockopt(handle, SOL_SOCKET, SO_REUSEADDR, &on, sizeof(on));
    setsockopt(handle, SOL_SOCKET, SO_REUSEPORT, &on, sizeof(on));
    setsockopt(handle, SOL_SOCKET, SO_BROADCAST, &on, sizeof(on));
    sockaddr_in address = {};
    address.sin_family = AF_INET;
    address.sin_port = htons(port);
    address.sin_addr.s_addr = htonl(INADDR_ANY);
    if (bind(handle, reinterpret_cast<sockaddr*>(&address), sizeof(address)) != 0) {
        close(handle);
        return -1;
    }
    return handle;
}

bool UdpBroadcast(int handle, uint16_t port, const void* data, size_t size)
{
    uint32_t target = INADDR_BROADCAST;
#ifdef __vita__
    // the vita sends to its network's own broadcast address only, and a send without a network breaks the socket
    SceNetCtlInfo ip, mask;
    int state = 0;
    int result = sceNetCtlInetGetState(&state);
    bool connected = result >= 0 && state == SCE_NETCTL_STATE_CONNECTED &&
        sceNetCtlInetGetInfo(SCE_NETCTL_INFO_GET_IP_ADDRESS, &ip) >= 0 &&
        sceNetCtlInetGetInfo(SCE_NETCTL_INFO_GET_NETMASK, &mask) >= 0;
    static int s_logged = -1;
    if (s_logged != (connected ? 1 : 0)) {
        s_logged = connected ? 1 : 0;
        std::fprintf(stderr, "link: wi-fi %s (0x%08x, state %d)\n", connected ? "connected" : "not connected",
            static_cast<unsigned>(result), state);
    }
    if (!connected)
        return false;
    target = ntohl(inet_addr(ip.ip_address)) | ~ntohl(inet_addr(mask.netmask));
#endif
    sockaddr_in address = {};
    address.sin_family = AF_INET;
    address.sin_port = htons(port);
    address.sin_addr.s_addr = htonl(target);
    ssize_t sent = sendto(handle, data, size, 0, reinterpret_cast<sockaddr*>(&address), sizeof(address));
    if (sent < 0) {
        static int s_error;
        if (s_error != errno)
            std::fprintf(stderr, "link: hello not sent, error %d\n", errno);
        s_error = errno;
    }
    return sent == static_cast<ssize_t>(size);
}

int UdpReceive(int handle, void* buffer, size_t size, Address& from, int timeoutMs)
{
    pollfd fd = {handle, POLLIN, 0};
    int ready = poll(&fd, 1, timeoutMs);
    if (ready < 0 || (fd.revents & (POLLERR | POLLNVAL)) != 0) {
        // an error left by a send goes once it is read; a lost socket cannot even say
        int error = 0;
        socklen_t length = sizeof(error);
        bool alive = (fd.revents & POLLNVAL) == 0 && getsockopt(handle, SOL_SOCKET, SO_ERROR, &error, &length) == 0;
        static int s_error = -1;
        if (s_error != error)
            std::fprintf(stderr, "link: poll %d, events 0x%x, error %d\n", ready, static_cast<unsigned>(fd.revents), error);
        s_error = error;
        std::this_thread::sleep_for(std::chrono::milliseconds(timeoutMs));
        return alive ? 0 : -1;
    }
    if (ready == 0 || (fd.revents & POLLIN) == 0)
        return 0;
    sockaddr_in address = {};
    socklen_t length = sizeof(address);
    ssize_t got = recvfrom(handle, buffer, size, 0, reinterpret_cast<sockaddr*>(&address), &length);
    if (got < 0)
        return -1;
    from.ip = ntohl(address.sin_addr.s_addr);
    from.port = ntohs(address.sin_port);
    return static_cast<int>(got);
}

int TcpListen(uint16_t& port)
{
    int handle = socket(AF_INET, SOCK_STREAM, 0);
    if (handle < 0)
        return -1;
    sockaddr_in address = {};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_ANY);
    socklen_t length = sizeof(address);
    if (bind(handle, reinterpret_cast<sockaddr*>(&address), sizeof(address)) != 0 || listen(handle, 4) != 0 ||
        getsockname(handle, reinterpret_cast<sockaddr*>(&address), &length) != 0) {
        close(handle);
        return -1;
    }
    port = ntohs(address.sin_port);
    return handle;
}

int TcpAccept(int handle, int timeoutMs, Address& from)
{
    if (!L_Wait(handle, POLLIN, timeoutMs))
        return -1;
    sockaddr_in address = {};
    socklen_t length = sizeof(address);
    int client = accept(handle, reinterpret_cast<sockaddr*>(&address), &length);
    if (client < 0)
        return -1;
    L_NoSigPipe(client);
    from.ip = ntohl(address.sin_addr.s_addr);
    from.port = ntohs(address.sin_port);
    return client;
}

int TcpConnect(const Address& to, int timeoutMs)
{
    int handle = socket(AF_INET, SOCK_STREAM, 0);
    if (handle < 0)
        return -1;
    L_NoSigPipe(handle);
    int flags = fcntl(handle, F_GETFL, 0);
    fcntl(handle, F_SETFL, flags | O_NONBLOCK);
    sockaddr_in address = {};
    address.sin_family = AF_INET;
    address.sin_port = htons(to.port);
    address.sin_addr.s_addr = htonl(to.ip);
    int result = connect(handle, reinterpret_cast<sockaddr*>(&address), sizeof(address));
    if (result != 0 && errno == EINPROGRESS && L_Wait(handle, POLLOUT, timeoutMs)) {
        int error = 0;
        socklen_t length = sizeof(error);
        getsockopt(handle, SOL_SOCKET, SO_ERROR, &error, &length);
        result = error == 0 ? 0 : -1;
    }
    if (result != 0) {
        close(handle);
        return -1;
    }
    fcntl(handle, F_SETFL, flags);
    return handle;
}

bool TcpSendAll(int handle, const void* data, size_t size, int timeoutMs)
{
    const char* at = static_cast<const char*>(data);
    while (size > 0) {
        if (!L_Wait(handle, POLLOUT, timeoutMs))
            return false;
        ssize_t sent = send(handle, at, size, 0);
        if (sent <= 0)
            return false;
        at += sent;
        size -= static_cast<size_t>(sent);
    }
    return true;
}

bool TcpReceiveAll(int handle, void* data, size_t size, int timeoutMs)
{
    char* at = static_cast<char*>(data);
    while (size > 0) {
        if (!L_Wait(handle, POLLIN, timeoutMs))
            return false;
        ssize_t got = recv(handle, at, size, 0);
        if (got <= 0)
            return false;
        at += got;
        size -= static_cast<size_t>(got);
    }
    return true;
}

void Close(int handle)
{
    if (handle >= 0)
        close(handle);
}

bool StartThread(void (*function)())
{
    std::thread(function).detach();
    return true;
}

uint64_t NowMs()
{
    return static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count());
}

}
