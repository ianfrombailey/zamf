// the stand-in for blammo's dead servers. bl_http hands every request here instead of opening a socket.
#pragma once

#include <cstdint>
#include <string>

namespace port::server {

// method is bl_http's (0 get, 1 post, 2 delete, 3 put). reply gets a whole http/1.0 response: status line, headers,
// an empty line and the body.
void Request(const char* host, int method, const char* resource, const std::string& body, uint32_t rangeStart,
    std::string& reply);

}
