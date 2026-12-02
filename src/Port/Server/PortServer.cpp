#include "PortServer.h"

#include <cstdio>
#include <ctime>
#include <string>

namespace port::server {

namespace {

const char* const kMethods[] = {"GET", "POST", "DELETE", "PUT"};

std::string L_Reply(int status, const char* reason, const std::string& body)
{
    std::string reply = "HTTP/1.0 " + std::to_string(status) + " " + reason + "\r\n";
    reply += "Content-Type: application/json\r\n";
    reply += "Content-Length: " + std::to_string(body.size()) + "\r\n\r\n";
    reply += body;
    return reply;
}

// the path without the query string
std::string L_Path(const char* resource)
{
    std::string path = resource != nullptr ? resource : "";
    size_t query = path.find('?');
    if (query != std::string::npos)
        path.resize(query);
    return path;
}

// the asset check: nothing to download and no delayed packs, with the server time the game syncs its clock to.
std::string L_Assets()
{
    char time[32];
    std::snprintf(time, sizeof(time), "%lld", static_cast<long long>(std::time(nullptr)));
    return std::string("{\"u_ts\":") + time + ",\"asset_list\":[],\"delayed_packs\":[]}";
}

}

void Request(const char* host, int method, const char* resource, const std::string& body, uint32_t rangeStart,
    std::string& reply)
{
    std::string path = L_Path(resource);
    const char* methodName = method >= 0 && method < 4 ? kMethods[method] : "?";
    if (path == "/assets") {
        reply = L_Reply(200, "OK", L_Assets());
        return;
    }
    if (path == "/sup") {
        reply = L_Reply(200, "OK", "{}");
        return;
    }
    std::fprintf(stderr, "server: no route for %s %s%s (%zu byte body)\n", methodName, host, resource, body.size());
    reply = L_Reply(404, "Not Found", "{}");
}

}
