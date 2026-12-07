#include "PortServer.h"
#include "PortApp.h"
#include "PortSocial.h"

#include "libjson.h"
#include "Decomp.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <string>
#include <vector>

#include <dirent.h>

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

std::string L_Text(JSONNODE* node)
{
    json_char* text = json_write(node);
    std::string out = text != nullptr ? text : "";
    json_free(text);
    return out;
}

const char* const kPackUrl = "/port/packs/";

// djb2 over the whole file, as BlFileMgr_GetFileHashIncludingHeader checks a downloaded pack.
u32 L_FileHash(const std::string& data)
{
    u32 hash = 5381;
    for (unsigned char c : data)
        hash = hash * 33 + c;
    return hash;
}

// the server packs and event files: ZAMF_PACKS, else game/packs beside the assets.
std::string L_PacksDir()
{
    const char* env = getenv("ZAMF_PACKS");
    if (env != nullptr && env[0] != '\0')
        return env;
    return port::AssetsDir() + "/../packs";
}

bool L_ReadFile(const std::string& path, std::string& data)
{
    FILE* file = std::fopen(path.c_str(), "rb");
    if (file == nullptr)
        return false;
    data.clear();
    char chunk[0x4000];
    size_t count;
    while ((count = std::fread(chunk, 1, sizeof(chunk), file)) != 0)
        data.append(chunk, count);
    std::fclose(file);
    return true;
}

// sorted names in dir ending in suffix.
std::vector<std::string> L_ListDir(const std::string& dir, const std::string& suffix)
{
    std::vector<std::string> names;
    DIR* d = opendir(dir.c_str());
    if (d == nullptr)
        return names;
    while (dirent* entry = readdir(d)) {
        std::string name = entry->d_name;
        if (name.size() > suffix.size() && name.compare(name.size() - suffix.size(), suffix.size(), suffix) == 0)
            names.push_back(name);
    }
    closedir(d);
    std::sort(names.begin(), names.end());
    return names;
}

std::string L_Date(time_t when)
{
    tm parts;
    gmtime_r(&when, &parts);
    char text[16];
    std::strftime(text, sizeof(text), "%Y-%m-%d", &parts);
    return text;
}

void L_SetString(JSONNODE* parent, const char* name, const std::string& value)
{
    JSONNODE* node = json_get(parent, name);
    if (node != nullptr)
        json_set_a(node, value.c_str());
}

// this week's event (weeks start monday 00:00 utc), rotating through the event files. each week gets its own id so
// a returning event starts fresh.
JSONNODE* L_WeeklyEvent()
{
    std::string dir = L_PacksDir() + "/events";
    std::vector<std::string> files = L_ListDir(dir, ".json");
    if (files.empty())
        return nullptr;
    const time_t day = 86400;
    // 1970-01-01 was a thursday: monday based weeks start 3 days earlier.
    long long week = (static_cast<long long>(std::time(nullptr)) / day + 3) / 7;
    time_t start = static_cast<time_t>(week * 7 - 3) * day;
    std::string text;
    if (!L_ReadFile(dir + "/" + files[week % static_cast<long long>(files.size())], text))
        return nullptr;
    JSONNODE* root = json_parse(text.c_str());
    JSONNODE* event = root != nullptr ? json_get(root, "event") : nullptr;
    if (event == nullptr) {
        if (root != nullptr)
            json_delete(root);
        return nullptr;
    }
    JSONNODE* id = json_get(event, "event_id");
    std::string base = id != nullptr ? json_as_string(id) : "event";
    L_SetString(event, "event_id", base + "_w" + std::to_string(week));
    L_SetString(event, "start_date", L_Date(start));
    L_SetString(event, "end_date", L_Date(start + 7 * day));
    return root;
}

// takes the event's port_packs list (written by tools/port_events.py) out of the event file.
std::vector<std::string> L_TakeEventPacks(JSONNODE* event)
{
    std::vector<std::string> packs;
    if (event == nullptr)
        return packs;
    JSONNODE* list = json_pop_back(event, "port_packs");
    if (list == nullptr)
        return packs;
    for (int i = 0; JSONNODE* item = json_at(list, i); i++)
        packs.push_back(json_as_string(item));
    json_delete(list);
    return packs;
}

// the asset check: this week's event packs (each fetched from kPackUrl once, then kept by its hash), the event as
// app_data, and the server time the game syncs its clock to. every event pack holds files of the same names and the
// game loads every pack in its cache, so the other weeks' packs are taken out of the cache.
std::string L_Assets(const char* host)
{
    JSONNODE* root = json_new(JSON_NODE);
    json_push_back(root, json_new_i("u_ts", static_cast<json_int_t>(std::time(nullptr))));
    JSONNODE* event = L_WeeklyEvent();
    std::vector<std::string> wanted = L_TakeEventPacks(event);
    JSONNODE* list = json_new(JSON_ARRAY);
    json_set_name(list, "asset_list");
    std::string dir = L_PacksDir();
    std::string cache = port::CacheDir() + "/bl/packs/";
    for (const std::string& name : L_ListDir(dir, ".blpk")) {
        if (std::find(wanted.begin(), wanted.end(), name) == wanted.end()) {
            std::remove((cache + name).c_str());
            continue;
        }
        std::string data;
        if (!L_ReadFile(dir + "/" + name, data))
            continue;
        u32 hash = L_FileHash(data);
        u8 md5[16];
        char md5Text[33];
        BlFileMd5(reinterpret_cast<const u8*>(data.data()), static_cast<u32>(data.size()), md5);
        BlMakeNiceMd5(md5, md5Text);
        JSONNODE* item = json_new(JSON_NODE);
        json_push_back(item, json_new_a("local_name", name.c_str()));
        json_push_back(item, json_new_a("url", ("http://" + std::string(host) + kPackUrl + name).c_str()));
        json_push_back(item, json_new_a("md5", md5Text));
        // signed, so a 32 bit json_int_t keeps the bits
        json_push_back(item, json_new_i("hash", static_cast<json_int_t>(static_cast<int32_t>(hash))));
        json_push_back(item, json_new_i("size", static_cast<json_int_t>(data.size())));
        json_push_back(item, json_new_b("pre_init", true));
        json_push_back(list, item);
    }
    json_push_back(root, list);
    JSONNODE* delayed = json_new(JSON_ARRAY);
    json_set_name(delayed, "delayed_packs");
    json_push_back(root, delayed);
    if (event != nullptr) {
        json_set_name(event, "app_data");
        json_push_back(root, event);
    }
    std::string out = L_Text(root);
    json_delete(root);
    return out;
}

// a pack's bytes from rangeStart (a resumed download gets 206).
std::string L_Pack(const std::string& name, uint32_t rangeStart)
{
    std::string data;
    if (name.find('/') != std::string::npos || name.find("..") != std::string::npos ||
        !L_ReadFile(L_PacksDir() + "/" + name, data))
        return "HTTP/1.0 404 Not Found\r\nContent-Length: 0\r\n\r\n";
    if (rangeStart > data.size())
        return "HTTP/1.0 416 Range Not Satisfiable\r\nContent-Length: 0\r\n\r\n";
    std::string body = data.substr(rangeStart);
    std::string reply = rangeStart != 0 ? "HTTP/1.0 206 Partial Content\r\n" : "HTTP/1.0 200 OK\r\n";
    reply += "Content-Type: application/octet-stream\r\n";
    reply += "Content-Length: " + std::to_string(body.size()) + "\r\n\r\n";
    reply += body;
    return reply;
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
        reply = L_Reply(200, "OK", L_Assets(host != nullptr ? host : "zamf.blammoservers.com"));
        return;
    }
    if (path.rfind(kPackUrl, 0) == 0) {
        reply = L_Pack(path.substr(std::string(kPackUrl).size()), rangeStart);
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
    std::fprintf(stderr, "server: no route for %s %s%s (%u byte body)\n", methodName, host, resource,
        static_cast<unsigned>(body.size()));
    reply = L_Reply(404, "Not Found", "{}");
}

}
