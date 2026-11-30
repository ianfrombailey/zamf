#include "bl_socket.h"

#include "bl_debug.h"
#include "bl_func.h"
#include "openssl/ssl.h"

#include <arpa/inet.h>
#include <cerrno>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <fcntl.h>
#include <netdb.h>
#include <netinet/in.h>
#include <poll.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <unistd.h>

struct SSocket {
    int isSSL; // 0x0
    int closed; // 0x4
    int fd; // 0x8
    BIO* bio; // 0xc
    SSL* ssl; // 0x10
    SSL_CTX* ctx; // 0x14
};
CHECK_SIZE(SSocket, 0x18);

// 00134368: bionic's inline signal()
static void (*L_Signal(int signum, void (*handler)(int)))(int)
{
    return signal(signum, handler);
}

// 00134384
void* BlSocket_Create()
{
    SSocket* socket = static_cast<SSocket*>(malloc(sizeof(SSocket)));
    if (socket == nullptr)
        return nullptr;
    BlMemZero(socket, sizeof(SSocket));
    socket->fd = -1;
    socket->closed = 1;
    socket->isSSL = 0;
    return socket;
}

// 001343c4: the error text is made and never shown.
void* BlSocket_CreateSSL()
{
    char text[256];
    SSocket* socket = static_cast<SSocket*>(malloc(sizeof(SSocket)));
    if (socket == nullptr)
        return nullptr;
    BlMemZero(socket, sizeof(SSocket));
    socket->fd = -1;
    socket->closed = 1;
    socket->isSSL = 1;
    SSL_library_init();
    SSL_load_error_strings();
    ERR_load_BIO_strings();
    OPENSSL_add_all_algorithms_noconf();
    socket->ctx = SSL_CTX_new(TLSv1_client_method());
    unsigned long error = ERR_get_error();
    if (socket->ctx == nullptr)
        ERR_error_string(error, text);
    return socket;
}

// 0013446c
void* BlSocket_CreateListen(u32 port)
{
    SSocket* listener = static_cast<SSocket*>(malloc(sizeof(SSocket)));
    if (listener == nullptr)
        return nullptr;
    BlMemZero(listener, sizeof(SSocket));
    listener->fd = -1;
    listener->fd = ::socket(AF_INET, SOCK_STREAM, 0);
    if (listener->fd < 0) {
        if (listener != nullptr)
            free(listener);
        return nullptr;
    }
    sockaddr_in address;
    BlMemZero(&address, sizeof(address));
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = 0;
    address.sin_port = htons(static_cast<u16>(port));
    int reuse = 1;
    if (setsockopt(listener->fd, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse)) == -1) {
        if (listener != nullptr)
            free(listener);
        return nullptr;
    }
    if (bind(listener->fd, reinterpret_cast<sockaddr*>(&address), sizeof(address)) < 0) {
        close(listener->fd);
        if (listener != nullptr)
            free(listener);
        return nullptr;
    }
    if (listen(listener->fd, 0x40) < 0) {
        close(listener->fd);
        if (listener != nullptr)
            free(listener);
        return nullptr;
    }
    return listener;
}

// 001345d8
blErrorCode BlSocket_Destroy(void* handle)
{
    SSocket* socket = static_cast<SSocket*>(handle);
    if (socket == nullptr)
        return BlDebug_PushError(kBlErrorBadHandle, __FILE__, __LINE__, false);
    BlSocket_Close(socket);
    if (socket->isSSL == 1)
        SSL_CTX_free(socket->ctx);
    if (socket != nullptr)
        free(socket);
    return kBlErrorSuccess;
}

// 00134630: accepts into client. a timeout of 0 waits forever; a poll timeout is not pushed.
blErrorCode BlSocket_BlockingWaitForConnection(void* handle, void* clientHandle, u32 timeout)
{
    SSocket* socket = static_cast<SSocket*>(handle);
    SSocket* client = static_cast<SSocket*>(clientHandle);
    if (socket == nullptr)
        return BlDebug_PushError(kBlErrorBadHandle, __FILE__, __LINE__, false);
    if (client == nullptr)
        return BlDebug_PushError(kBlErrorBadHandle, __FILE__, __LINE__, false);
    if (socket->fd < 0)
        return BlDebug_PushError(kBlErrorBadOperation, __FILE__, __LINE__, false);
    client->isSSL = 0;
    client->closed = 1;
    socklen_t length = sizeof(sockaddr_in);
    if (timeout != 0) {
        pollfd fd;
        fd.fd = socket->fd;
        // 0x1ff on android: every event bit
        fd.events = POLLIN | POLLPRI | POLLOUT | POLLERR | POLLHUP | POLLNVAL | POLLRDNORM | POLLRDBAND | POLLWRNORM;
        fd.revents = 0;
        int count = poll(&fd, 1, static_cast<int>(timeout));
        if (count == 0)
            return kBlErrorNetworkTimedOut;
        if (count < 0)
            return BlDebug_PushError(kBlErrorNetworkGeneral, __FILE__, __LINE__, false);
    }
    sockaddr_in address;
    int fd = accept(socket->fd, reinterpret_cast<sockaddr*>(&address), &length);
    if (fd < 0)
        return BlDebug_PushError(kBlErrorBadOperation, __FILE__, __LINE__, false);
    client->fd = fd;
    client->closed = 0;
    return kBlErrorSuccess;
}

// 00134774: returns its fifth argument; no callers found.
[[maybe_unused]] static int L_FifthArg(int a, int b, int c, int d, int e)
{
    return e;
}

// 00134788: plain sockets connect without blocking and wait for writable; ssl always goes to port 443.
blErrorCode BlSocket_BlockingConnect(void* handle, const char* host, u32 port, int timeout)
{
    SSocket* socket = static_cast<SSocket*>(handle);
    char text[256];
    if (socket == nullptr)
        return BlDebug_PushError(kBlErrorBadHandle, __FILE__, __LINE__, false);
    if (socket->isSSL == 0) {
        socket->fd = ::socket(AF_INET, SOCK_STREAM, 0);
        if (socket->fd < 0)
            return kBlErrorBadOperation;
        fcntl(socket->fd, F_SETFL, O_NONBLOCK);
        hostent* entry = gethostbyname(host);
        if (entry == nullptr)
            return BlDebug_PushError(kBlErrorNetworkHostNotFound, __FILE__, __LINE__, false);
        sockaddr_in address;
        BlMemZero(&address, sizeof(address));
        const u8* ip = reinterpret_cast<const u8*>(entry->h_addr_list[0]);
        BlStrPrintf(__FILE__, __LINE__, text, 0x20, "%u.%u.%u.%u", ip[0], ip[1], ip[2], ip[3]);
        address.sin_family = AF_INET;
        address.sin_addr.s_addr = inet_addr(text);
        address.sin_port = htons(static_cast<u16>(port));
        if (connect(socket->fd, reinterpret_cast<sockaddr*>(&address), sizeof(address)) != 0 && errno != EINPROGRESS) {
            if (errno == ETIMEDOUT)
                return BlDebug_PushError(kBlErrorNetworkTimedOut, __FILE__, __LINE__, false);
            printf("errno: %u\n", errno);
            perror("connect");
            return BlDebug_PushError(kBlErrorNetworkGeneral, __FILE__, __LINE__, false);
        }
        pollfd fd;
        fd.fd = socket->fd;
        fd.events = POLLOUT;
        fd.revents = 0;
        int count = poll(&fd, 1, timeout);
        if (count == 0)
            return BlDebug_PushError(kBlErrorNetworkTimedOut, __FILE__, __LINE__, false);
        if (count < 0)
            return BlDebug_PushError(kBlErrorNetworkGeneral, __FILE__, __LINE__, false);
        socket->closed = 0;
    } else {
        socket->bio = BIO_new_ssl_connect(socket->ctx);
        BIO_ctrl(socket->bio, BIO_C_GET_SSL, 0, &socket->ssl);
        L_Signal(SIGPIPE, SIG_IGN);
        SSL_ctrl(socket->ssl, SSL_CTRL_MODE, SSL_MODE_AUTO_RETRY, nullptr);
        BlStrCpy(text, host, sizeof(text));
        BIO_ctrl(socket->bio, BIO_C_SET_CONNECT, 0, text);
        BlStrCpy(text, "443", sizeof(text));
        BIO_ctrl(socket->bio, BIO_C_SET_CONNECT, 1, text);
        if (BIO_ctrl(socket->bio, BIO_C_SET_NBIO, 1, nullptr) <= 0) {
            ERR_print_errors_fp(stderr);
            return BlDebug_PushError(kBlErrorNetworkGeneral, __FILE__, __LINE__, false);
        }
        socket->closed = 0;
    }
    return kBlErrorSuccess;
}

// waits for the ssl socket's fd for reading or writing; 0 when ready.
static blErrorCode L_WaitSSL(SSocket* socket, bool write, timeval* wait)
{
    int fd = 0;
    BIO_ctrl(socket->bio, BIO_C_GET_FD, 0, &fd);
    fd_set set;
    memset(&set, 0, sizeof(set));
    FD_SET(fd, &set);
    int count = write ? select(fd + 1, nullptr, &set, nullptr, wait) : select(fd + 1, &set, nullptr, nullptr, wait);
    if (count == -1) {
        socket->closed = 1;
        perror("select()");
        return BlDebug_PushError(kBlErrorNetworkGeneral, __FILE__, __LINE__, false);
    }
    if (count == 0) {
        socket->closed = 1;
        return BlDebug_PushError(kBlErrorNetworkTimedOut, __FILE__, __LINE__, false);
    }
    if (!FD_ISSET(fd, &set)) {
        socket->closed = 1;
        return BlDebug_PushError(kBlErrorNetworkTimedOut, __FILE__, __LINE__, false);
    }
    return kBlErrorSuccess;
}

// 00134b3c: sends data, then when reader is set receives into its buffer until the peer closes.
blErrorCode BlSocket_Send(void* handle, u32 size, const u8* data, const SSocketReader* reader, int timeout)
{
    SSocket* socket = static_cast<SSocket*>(handle);
    if (socket == nullptr)
        return BlDebug_PushError(kBlErrorBadHandle, __FILE__, __LINE__, false);
    if (socket->closed != 0)
        return BlDebug_PushError(kBlErrorNetworkSocketDied, __FILE__, __LINE__, false);
    if (socket->isSSL == 0) {
        if (socket->fd < 0) {
            socket->closed = 1;
            return BlDebug_PushError(kBlErrorNetworkSocketDied, __FILE__, __LINE__, false);
        }
        pollfd fd;
        fd.fd = socket->fd;
        fd.events = POLLOUT;
        fd.revents = 0;
        u32 sent;
        u32 left = size;
        const u8* p = data;
        do {
            int count = poll(&fd, 1, timeout);
            if (count == 0) {
                socket->closed = 1;
                return BlDebug_PushError(kBlErrorNetworkTimedOut, __FILE__, __LINE__, false);
            }
            if (count < 0) {
                socket->closed = 1;
                return BlDebug_PushError(kBlErrorNetworkGeneral, __FILE__, __LINE__, false);
            }
            ssize_t result = send(socket->fd, p, left, 0);
            if (result == -1) {
                socket->closed = 1;
                return BlDebug_PushError(kBlErrorNetworkGeneral, __FILE__, __LINE__, false);
            }
            sent = static_cast<u32>(result);
            p += sent;
            if (sent >= left)
                break;
            left -= sent;
        } while (sent < size);
        if (reader != nullptr) {
            ssize_t received = 0;
            while (true) {
                BlMemZero(reader->buffer, reader->size);
                fd.fd = socket->fd;
                fd.events = POLLIN;
                fd.revents = 0;
                int count = poll(&fd, 1, timeout);
                if (count == 0) {
                    socket->closed = 1;
                    return BlDebug_PushError(kBlErrorNetworkTimedOut, __FILE__, __LINE__, false);
                }
                if (count < 0) {
                    socket->closed = 1;
                    return BlDebug_PushError(kBlErrorNetworkGeneral, __FILE__, __LINE__, false);
                }
                received = recv(socket->fd, reader->buffer, reader->size, 0);
                if (received < 1)
                    break;
                reader->onRead(static_cast<u32>(received), reader);
            }
            if (received == -1) {
                socket->closed = 1;
                return BlDebug_PushError(kBlErrorNetworkGeneral, __FILE__, __LINE__, false);
            }
        }
    } else {
        timeval wait;
        wait.tv_usec = (timeout * 1000) % 1000000;
        wait.tv_sec = timeout / 1000;
        int written = BIO_write(socket->bio, data, static_cast<int>(size));
        while (written <= 0) {
            if (BIO_test_flags(socket->bio, BIO_FLAGS_SHOULD_RETRY) == 0) {
                socket->closed = 1;
                return BlDebug_PushError(kBlErrorNetworkGeneral, __FILE__, __LINE__, false);
            }
            blErrorCode error = L_WaitSSL(socket, true, &wait);
            if (error != kBlErrorSuccess)
                return error;
            written = BIO_write(socket->bio, data, static_cast<int>(size));
        }
        if (reader != nullptr) {
            int received = 0;
            while (true) {
                BlMemZero(reader->buffer, reader->size);
                received = BIO_read(socket->bio, reader->buffer, static_cast<int>(reader->size));
                while (received < 0) {
                    if (BIO_test_flags(socket->bio, BIO_FLAGS_SHOULD_RETRY) == 0) {
                        socket->closed = 1;
                        return BlDebug_PushError(kBlErrorNetworkGeneral, __FILE__, __LINE__, false);
                    }
                    blErrorCode error = L_WaitSSL(socket, false, &wait);
                    if (error != kBlErrorSuccess)
                        return error;
                    received = BIO_read(socket->bio, reader->buffer, static_cast<int>(reader->size));
                }
                if (received < 1)
                    break;
                reader->onRead(static_cast<u32>(received), reader);
            }
            if (received == -1) {
                socket->closed = 1;
                return BlDebug_PushError(kBlErrorNetworkGeneral, __FILE__, __LINE__, false);
            }
        }
    }
    return kBlErrorSuccess;
}

// 00135174
blErrorCode BlSocket_Close(void* handle)
{
    SSocket* socket = static_cast<SSocket*>(handle);
    if (socket == nullptr)
        return BlDebug_PushError(kBlErrorBadHandle, __FILE__, __LINE__, false);
    if (socket->isSSL == 1) {
        if (socket->bio != nullptr) {
            BIO_ssl_shutdown(socket->bio);
            BIO_free_all(socket->bio);
            socket->bio = nullptr;
        }
    } else if (socket->fd >= 0 && close(socket->fd) == 0) {
        socket->fd = -1;
    }
    socket->fd = -1;
    socket->closed = 1;
    return kBlErrorSuccess;
}

// 0013520c
int BlSocket_Read(void* handle, u8* data, u32 size)
{
    SSocket* socket = static_cast<SSocket*>(handle);
    if (socket == nullptr)
        return 0;
    if (socket->fd < 0)
        return 0;
    return static_cast<int>(read(socket->fd, data, size));
}

// 0013524c
int BlSocket_WriteString(void* socket, const char* text)
{
    return BlSocket_Write(socket, reinterpret_cast<const u8*>(text), static_cast<u32>(strlen(text)));
}

// 00135274: the write result is not checked.
int BlSocket_Write(void* handle, const u8* data, u32 size)
{
    SSocket* socket = static_cast<SSocket*>(handle);
    if (socket == nullptr)
        return BlDebug_PushError(kBlErrorBadHandle, __FILE__, __LINE__, false);
    if (socket->fd < 0)
        return BlDebug_PushError(kBlErrorBadOperation, __FILE__, __LINE__, false);
    write(socket->fd, data, size);
    return kBlErrorSuccess;
}

// 001352ec: empty on android.
void BlSocket_GetLocalIp(char* text, u32 size)
{
}

// 001352f8
int BlSocket_IsSSL(void* handle)
{
    SSocket* socket = static_cast<SSocket*>(handle);
    if (socket == nullptr)
        return BlDebug_PushError(kBlErrorBadHandle, __FILE__, __LINE__, false);
    if (socket->isSSL == 1)
        return 1;
    return 0;
}

// 0013533c
int BlSocket_GetId(void* handle)
{
    SSocket* socket = static_cast<SSocket*>(handle);
    if (socket == nullptr) {
        BlDebug_PushError(kBlErrorBadHandle, __FILE__, __LINE__, false);
        return 0;
    }
    return socket->fd;
}
