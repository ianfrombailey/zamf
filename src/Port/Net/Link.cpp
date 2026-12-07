// the link protocol, the same on every platform so mac and vita copies talk to each other:
//  - every 3 s a udp broadcast "ZAMF1|<player id>|<tcp port>" on port 47420;
//  - on a hello from someone not met in the last 15 s, a tcp exchange of frames (a little endian u32 length and
//    json text): each side sends its snapshot, reads the other's, sends the messages waiting for the other's
//    account, reads the other's, and acknowledges what it got so the sender can drop it.
// anyone met is kept on the roster as a real friend.
#include "PortNet.h"
#include "PortSocial.h"

#include <cstdio>
#include <chrono>
#include <cstdlib>
#include <map>
#include <string>
#include <thread>
#include <vector>

namespace port::net {

namespace {

const uint16_t kHelloPort = 47420;
const char* const kHelloPrefix = "ZAMF1|";
const uint64_t kHelloIntervalMs = 3000;
const uint64_t kRepeatMs = 15000;
const int kTimeoutMs = 3000;
const uint32_t kMaxFrame = 1u << 20;

int s_udp = -1;
int s_listen = -1;
uint16_t s_tcpPort;
std::map<std::string, uint64_t> s_lastExchange;

bool L_SendFrame(int socket, const std::string& text)
{
    uint8_t header[4];
    uint32_t size = static_cast<uint32_t>(text.size());
    for (int i = 0; i < 4; i++)
        header[i] = static_cast<uint8_t>(size >> (i * 8));
    return TcpSendAll(socket, header, 4, kTimeoutMs) && TcpSendAll(socket, text.data(), text.size(), kTimeoutMs);
}

bool L_ReceiveFrame(int socket, std::string& text)
{
    uint8_t header[4];
    if (!TcpReceiveAll(socket, header, 4, kTimeoutMs))
        return false;
    uint32_t size = 0;
    for (int i = 0; i < 4; i++)
        size |= static_cast<uint32_t>(header[i]) << (i * 8);
    if (size > kMaxFrame)
        return false;
    text.assign(size, '\0');
    return size == 0 || TcpReceiveAll(socket, &text[0], size, kTimeoutMs);
}

std::string L_Acks(const std::vector<int>& ids)
{
    std::string text = "{\"ids\":[";
    for (size_t i = 0; i < ids.size(); i++)
        text += (i != 0 ? "," : "") + std::to_string(ids[i]);
    return text + "]}";
}

std::vector<int> L_ParseAcks(const std::string& text)
{
    std::vector<int> ids;
    size_t at = text.find('[');
    while (at != std::string::npos && at + 1 < text.size()) {
        char* end = nullptr;
        long value = std::strtol(text.c_str() + at + 1, &end, 10);
        if (end == text.c_str() + at + 1)
            break;
        ids.push_back(static_cast<int>(value));
        at = static_cast<size_t>(end - text.c_str());
        if (text[at] != ',')
            break;
    }
    return ids;
}

// one exchange on a connected socket, the same for both sides.
void L_Exchange(int socket)
{
    social::Friend self = social::Self();
    std::string text;
    social::Friend peer;
    if (self.account.empty() || !L_SendFrame(socket, social::FriendToJson(self)) || !L_ReceiveFrame(socket, text) ||
        !social::FriendFromJson(text, peer) || peer.id == self.id) {
        Close(socket);
        return;
    }
    social::AddFriend(peer);
    s_lastExchange[peer.id] = NowMs();
    std::vector<social::Message> outgoing = social::Outbox(peer.account);
    for (social::Message& m : outgoing)
        m.origin = m.id;
    if (!L_SendFrame(socket, social::MessagesToJson(outgoing)) || !L_ReceiveFrame(socket, text)) {
        Close(socket);
        return;
    }
    std::vector<int> received;
    for (const social::Message& m : social::MessagesFromJson(text)) {
        social::AddIncoming(m);
        received.push_back(m.origin);
    }
    if (L_SendFrame(socket, L_Acks(received)) && L_ReceiveFrame(socket, text))
        social::Delivered(peer.account, L_ParseAcks(text));
    std::fprintf(stderr, "link: exchanged with %s (%u sent, %u received)\n", peer.name.c_str(),
        static_cast<unsigned>(outgoing.size()), static_cast<unsigned>(received.size()));
    Close(socket);
}

void L_OnHello(const std::string& hello, const Address& from)
{
    if (hello.rfind(kHelloPrefix, 0) != 0)
        return;
    std::string rest = hello.substr(std::string(kHelloPrefix).size());
    size_t bar = rest.find('|');
    if (bar == std::string::npos)
        return;
    std::string id = rest.substr(0, bar);
    int port = std::atoi(rest.c_str() + bar + 1);
    if (id.empty() || id == social::PlayerId() || port <= 0 || port > 65535)
        return;
    auto last = s_lastExchange.find(id);
    if (last != s_lastExchange.end() && NowMs() - last->second < kRepeatMs)
        return;
    s_lastExchange[id] = NowMs();
    Address to = from;
    to.port = static_cast<uint16_t>(port);
    int socket = TcpConnect(to, kTimeoutMs);
    if (socket >= 0)
        L_Exchange(socket);
}

bool L_Open()
{
    s_udp = UdpOpen(kHelloPort);
    s_listen = TcpListen(s_tcpPort);
    return s_udp >= 0 && s_listen >= 0;
}

void L_Run()
{
    uint64_t lastHello = 0;
    bool open = L_Open();
    if (!open)
        std::fprintf(stderr, "link: no local network\n");
    for (;;) {
        // the network was not there yet, or the sockets were lost to the vita's sleep
        if (!open) {
            Close(s_udp);
            Close(s_listen);
            std::this_thread::sleep_for(std::chrono::seconds(3));
            open = L_Open();
            if (open)
                std::fprintf(stderr, "link: open again\n");
            continue;
        }
        uint64_t now = NowMs();
        if (now - lastHello >= kHelloIntervalMs) {
            lastHello = now;
            if (!social::Self().account.empty()) {
                std::string hello = kHelloPrefix + social::PlayerId() + "|" + std::to_string(s_tcpPort);
                UdpBroadcast(s_udp, kHelloPort, hello.data(), hello.size());
            }
        }
        char buffer[256];
        Address from;
        int got = UdpReceive(s_udp, buffer, sizeof(buffer) - 1, from, 100);
        open = got >= 0;
        if (!open)
            std::fprintf(stderr, "link: the sockets are gone\n");
        if (got > 0)
            L_OnHello(std::string(buffer, static_cast<size_t>(got)), from);
        int socket = TcpAccept(s_listen, 100, from);
        if (socket >= 0)
            L_Exchange(socket);
    }
}

}

void Start()
{
    static bool s_started;
    if (s_started || std::getenv("ZAMF_NO_LAN") != nullptr)
        return;
    s_started = true;
    StartThread(L_Run);
}

}
