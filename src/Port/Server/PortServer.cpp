#include "PortServer.h"
#include "PortSocial.h"

#include "libjson.h"
#include "Decomp.h"

#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <string>
#include <vector>

// bl_func's md5, for the messenger's body hash
void BlFileMd5(const u8* data, u32 size, u8* md5);
void BlMakeNiceMd5(const u8* md5, char* text);

namespace port::server {

namespace {

const char* const kMethods[] = {"GET", "POST", "DELETE", "PUT"};

std::string L_Reply(int status, const char* reason, const std::string& body, const std::string& headers = "")
{
    std::string reply = "HTTP/1.0 " + std::to_string(status) + " " + reason + "\r\n" + headers;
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

// the friend's summary as the summaries reply carries it: info.acct and the character under chars."0".
JSONNODE* L_FriendEntry(const port::social::Friend& f)
{
    JSONNODE* entry = json_new(JSON_NODE);
    json_set_name(entry, ("gp_" + f.id).c_str());
    JSONNODE* info = json_new(JSON_NODE);
    json_set_name(info, "info");
    json_push_back(info, json_new_a("acct", f.account.c_str()));
    json_push_back(entry, info);
    JSONNODE* chars = json_new(JSON_NODE);
    json_set_name(chars, "chars");
    JSONNODE* character = json_parse(f.summary.c_str());
    if (character == nullptr)
        character = json_new(JSON_NODE);
    json_set_name(character, "0");
    json_push_back(chars, character);
    json_push_back(entry, chars);
    return entry;
}

std::string L_Text(JSONNODE* node)
{
    json_char* text = json_write(node);
    std::string out = text != nullptr ? text : "";
    json_free(text);
    return out;
}

// POST summaries {"ids": [{"friend_id": "gp_..."}]}: the summaries of the asked friends on the roster.
std::string L_Summaries(const std::string& body)
{
    JSONNODE* root = json_new(JSON_NODE);
    JSONNODE* summaries = json_new(JSON_NODE);
    json_set_name(summaries, "summaries");
    JSONNODE* request = json_parse(body.c_str());
    JSONNODE* ids = request != nullptr ? json_get(request, "ids") : nullptr;
    for (int i = 0; ids != nullptr; i++) {
        JSONNODE* item = json_at(ids, i);
        if (item == nullptr)
            break;
        JSONNODE* idNode = json_get(item, "friend_id");
        if (idNode == nullptr)
            idNode = item;
        json_char* text = json_as_string(idNode);
        std::string id = text != nullptr ? text : "";
        json_free(text);
        if (id.rfind("gp_", 0) == 0)
            id = id.substr(3);
        port::social::Friend f;
        if (port::social::FindFriend(id, f))
            json_push_back(summaries, L_FriendEntry(f));
    }
    if (request != nullptr)
        json_delete(request);
    json_push_back(root, summaries);
    std::string out = L_Text(root);
    json_delete(root);
    return out;
}

// GET msg/<uuid>: the player's inbox in the messenger's format, with the body hash it checks (no secret is set).
std::string L_Messages(const std::string& uuid, std::string& headers)
{
    std::vector<port::social::Message> inbox;
    if (uuid == port::social::Self().account)
        inbox = port::social::Inbox();
    JSONNODE* root = json_new(JSON_NODE);
    json_push_back(root, json_new_i("count", static_cast<json_int_t>(inbox.size())));
    json_push_back(root, json_new_a("recip_uuid", uuid.c_str()));
    JSONNODE* list = json_new(JSON_ARRAY);
    json_set_name(list, "msgs");
    for (const port::social::Message& m : inbox) {
        JSONNODE* node = json_new(JSON_NODE);
        json_push_back(node, json_new_i("id", m.id));
        json_push_back(node, json_new_i("msg_type", m.type));
        json_push_back(node, json_new_a("recip_uuid", m.to.c_str()));
        json_push_back(node, json_new_a("from_uuid", m.from.c_str()));
        JSONNODE* data = json_parse(m.data.c_str());
        if (data == nullptr)
            data = json_new(JSON_NODE);
        json_set_name(data, "msg_data");
        json_push_back(node, data);
        json_push_back(list, node);
    }
    json_push_back(root, list);
    std::string body = L_Text(root);
    json_delete(root);
    u8 md5[16];
    char text[36];
    BlFileMd5(reinterpret_cast<const u8*>(body.data()), static_cast<u32>(body.size()), md5);
    BlMakeNiceMd5(md5, text);
    headers = std::string("X-BlammoApp-Hash: ") + text + "\r\n";
    return body;
}

// POST msg/<recipient>: the game's message, kept for the transport to hand over.
void L_SendMessage(const std::string& body)
{
    JSONNODE* root = json_parse(body.c_str());
    if (root == nullptr)
        return;
    port::social::Message m;
    JSONNODE* type = json_get(root, "msg_type");
    JSONNODE* data = json_get(root, "msg_data");
    if (type != nullptr && data != nullptr) {
        m.type = static_cast<int>(json_as_int(type));
        m.data = L_Text(data);
        json_char* text = json_as_string(json_get(root, "from_uuid"));
        m.from = text != nullptr ? text : "";
        json_free(text);
        text = json_as_string(json_get(root, "recip_uuid"));
        m.to = text != nullptr ? text : "";
        json_free(text);
        port::social::QueueOutgoing(m);
    }
    json_delete(root);
}

// DELETE msg/<uuid> {"accepted_ids": [...]}
void L_AcceptMessages(const std::string& body)
{
    JSONNODE* root = json_parse(body.c_str());
    if (root == nullptr)
        return;
    std::vector<int> ids;
    JSONNODE* list = json_get(root, "accepted_ids");
    for (int i = 0; list != nullptr; i++) {
        JSONNODE* node = json_at(list, i);
        if (node == nullptr)
            break;
        ids.push_back(static_cast<int>(json_as_int(node)));
    }
    json_delete(root);
    port::social::AcceptInbox(ids);
}

// GET char_summary/<account>: the character of the player or a roster friend, under their play games id.
std::string L_SummaryForAccount(const std::string& account)
{
    JSONNODE* root = json_new(JSON_NODE);
    JSONNODE* list = json_new(JSON_ARRAY);
    json_set_name(list, "summaries");
    std::vector<port::social::Friend> people = port::social::Friends();
    people.push_back(port::social::Self());
    for (const port::social::Friend& f : people) {
        if (f.account.empty() || f.account != account)
            continue;
        JSONNODE* character = json_parse(f.summary.c_str());
        if (character == nullptr)
            continue;
        JSONNODE* name = json_get(character, "name");
        if (name != nullptr)
            json_set_a(name, ("gp_" + f.id).c_str());
        json_push_back(list, character);
    }
    json_push_back(root, list);
    std::string out = L_Text(root);
    json_delete(root);
    return out;
}

}

void Request(const char* host, int method, const char* resource, const std::string& body, uint32_t rangeStart,
    std::string& reply)
{
    std::string path = L_Path(resource);
    const char* methodName = method >= 0 && method < 4 ? kMethods[method] : "?";
    // dev aid: ZAMF_SERVER_LOG prints every request
    static const bool s_log = getenv("ZAMF_SERVER_LOG") != nullptr;
    if (s_log)
        std::fprintf(stderr, "server: %s %s%s %s\n", methodName, host, resource, body.substr(0, 200).c_str());
    if (path == "/assets") {
        reply = L_Reply(200, "OK", L_Assets());
        return;
    }
    if (path == "/sup") {
        reply = L_Reply(200, "OK", "{}");
        return;
    }
    // telemetry (device info, the app logger): accepted and dropped
    std::string hostName = host != nullptr ? host : "";
    if (hostName == "stardom.blammoservers.com" || hostName == "166.78.242.111") {
        reply = L_Reply(200, "OK", "{}");
        return;
    }
    const std::string summaryPath = "/zamf/char_summary/";
    if (path.rfind(summaryPath, 0) == 0) {
        std::string rest = path.substr(summaryPath.size());
        size_t slash = rest.find('/');
        std::string account = rest.substr(0, slash);
        if (method == 1) {
            port::social::SetOwnSummary(account, body);
            reply = L_Reply(200, "OK", "{}");
        } else {
            reply = L_Reply(200, "OK", L_SummaryForAccount(account));
        }
        return;
    }
    const std::string messagePath = "/zamf/msg/";
    if (path.rfind(messagePath, 0) == 0) {
        std::string uuid = path.substr(messagePath.size());
        if (method == 0) {
            std::string headers;
            std::string reply_body = L_Messages(uuid, headers);
            reply = L_Reply(200, "OK", reply_body, headers);
        } else if (method == 1) {
            L_SendMessage(body);
            reply = L_Reply(200, "OK", "{}");
        } else {
            L_AcceptMessages(body);
            reply = L_Reply(200, "OK", "{}");
        }
        return;
    }
    if (path == "/zamf/summaries") {
        reply = L_Reply(200, "OK", L_Summaries(body));
        return;
    }
    std::fprintf(stderr, "server: no route for %s %s%s (%zu byte body)\n", methodName, host, resource, body.size());
    reply = L_Reply(404, "Not Found", "{}");
}

}
