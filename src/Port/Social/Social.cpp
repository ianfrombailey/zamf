#include "PortSocial.h"
#include "PortApp.h"

#include "libjson.h"

#include <cstdio>
#include <cstring>
#include <mutex>
#include <random>
#include <sys/stat.h>
#include <zlib.h>

namespace port::social {

namespace {

const char* const kCodePrefix = "ZAMF1-";

std::recursive_mutex s_mutex;
bool s_loaded;
std::string s_playerId;
std::string s_playerName = "Survivor";
std::string s_ownAccount;
std::string s_ownSummary;
std::vector<Friend> s_friends;
std::vector<Message> s_inbox;
std::vector<Message> s_outbox;
int s_nextId = 1;

std::string L_Dir()
{
    return FilesDir() + "/social";
}

std::string L_ReadFile(const std::string& path)
{
    std::string text;
    if (FILE* file = std::fopen(path.c_str(), "rb")) {
        char buffer[4096];
        size_t read;
        while ((read = std::fread(buffer, 1, sizeof(buffer), file)) > 0)
            text.append(buffer, read);
        std::fclose(file);
    }
    return text;
}

void L_WriteFile(const std::string& path, const std::string& text)
{
    std::string temp = path + ".tmp";
    if (FILE* file = std::fopen(temp.c_str(), "wb")) {
        std::fwrite(text.data(), 1, text.size(), file);
        std::fclose(file);
        std::rename(temp.c_str(), path.c_str());
    }
}

std::string L_String(JSONNODE* node, const char* name)
{
    JSONNODE* child = node != nullptr ? json_get(node, name) : nullptr;
    if (child == nullptr)
        return std::string();
    json_char* text = json_as_string(child);
    std::string value = text != nullptr ? text : "";
    json_free(text);
    return value;
}

// the summary object as json text.
std::string L_Write(JSONNODE* node)
{
    json_char* text = json_write(node);
    std::string value = text != nullptr ? text : "";
    json_free(text);
    return value;
}

JSONNODE* L_FriendNode(const Friend& f)
{
    JSONNODE* node = json_new(JSON_NODE);
    json_push_back(node, json_new_a("id", f.id.c_str()));
    json_push_back(node, json_new_a("name", f.name.c_str()));
    json_push_back(node, json_new_a("acct", f.account.c_str()));
    JSONNODE* summary = json_parse(f.summary.c_str());
    if (summary == nullptr)
        summary = json_new(JSON_NODE);
    json_set_name(summary, "summary");
    json_push_back(node, summary);
    return node;
}

bool L_ReadFriendNode(JSONNODE* node, Friend& f)
{
    f.id = L_String(node, "id");
    f.name = L_String(node, "name");
    f.account = L_String(node, "acct");
    JSONNODE* summary = json_get(node, "summary");
    f.summary = summary != nullptr ? L_Write(summary) : "{}";
    return !f.id.empty();
}

JSONNODE* L_MessageNode(const Message& m)
{
    JSONNODE* node = json_new(JSON_NODE);
    json_push_back(node, json_new_i("id", m.id));
    json_push_back(node, json_new_i("msg_type", m.type));
    json_push_back(node, json_new_a("from_uuid", m.from.c_str()));
    json_push_back(node, json_new_a("recip_uuid", m.to.c_str()));
    json_push_back(node, json_new_i("origin", m.origin));
    JSONNODE* data = json_parse(m.data.c_str());
    if (data == nullptr)
        data = json_new(JSON_NODE);
    json_set_name(data, "msg_data");
    json_push_back(node, data);
    return node;
}

bool L_ReadMessageNode(JSONNODE* node, Message& m)
{
    JSONNODE* id = json_get(node, "id");
    JSONNODE* type = json_get(node, "msg_type");
    JSONNODE* data = json_get(node, "msg_data");
    if (type == nullptr || data == nullptr)
        return false;
    m.id = id != nullptr ? static_cast<int>(json_as_int(id)) : 0;
    m.type = static_cast<int>(json_as_int(type));
    m.from = L_String(node, "from_uuid");
    m.to = L_String(node, "recip_uuid");
    JSONNODE* origin = json_get(node, "origin");
    m.origin = origin != nullptr ? static_cast<int>(json_as_int(origin)) : 0;
    m.data = L_Write(data);
    return true;
}

void L_PushMessages(JSONNODE* root, const char* name, const std::vector<Message>& messages)
{
    JSONNODE* list = json_new(JSON_ARRAY);
    json_set_name(list, name);
    for (const Message& m : messages)
        json_push_back(list, L_MessageNode(m));
    json_push_back(root, list);
}

void L_ReadMessages(JSONNODE* root, const char* name, std::vector<Message>& messages)
{
    JSONNODE* list = json_get(root, name);
    for (int i = 0; list != nullptr; i++) {
        JSONNODE* node = json_at(list, i);
        if (node == nullptr)
            break;
        Message m;
        if (L_ReadMessageNode(node, m)) {
            messages.push_back(m);
            if (m.id >= s_nextId)
                s_nextId = m.id + 1;
        }
    }
}

void L_Save()
{
    mkdir(L_Dir().c_str(), 0755);
    JSONNODE* root = json_new(JSON_NODE);
    json_push_back(root, json_new_a("player_id", s_playerId.c_str()));
    json_push_back(root, json_new_a("player_name", s_playerName.c_str()));
    json_push_back(root, json_new_a("account", s_ownAccount.c_str()));
    JSONNODE* own = json_parse(s_ownSummary.empty() ? "{}" : s_ownSummary.c_str());
    if (own == nullptr)
        own = json_new(JSON_NODE);
    json_set_name(own, "summary");
    json_push_back(root, own);
    JSONNODE* list = json_new(JSON_ARRAY);
    json_set_name(list, "friends");
    for (const Friend& f : s_friends)
        json_push_back(list, L_FriendNode(f));
    json_push_back(root, list);
    L_PushMessages(root, "inbox", s_inbox);
    L_PushMessages(root, "outbox", s_outbox);
    L_WriteFile(L_Dir() + "/roster.json", L_Write(root));
    json_delete(root);
}

const char* const kBase64 = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";

std::string L_Base64(const std::string& data)
{
    std::string out;
    u_int32_t bits = 0;
    int count = 0;
    for (unsigned char c : data) {
        bits = (bits << 8) | c;
        count += 8;
        while (count >= 6) {
            count -= 6;
            out += kBase64[(bits >> count) & 0x3f];
        }
    }
    if (count > 0)
        out += kBase64[(bits << (6 - count)) & 0x3f];
    return out;
}

bool L_Unbase64(const std::string& text, std::string& data)
{
    u_int32_t bits = 0;
    int count = 0;
    for (char c : text) {
        if (c == ' ' || c == '\n' || c == '\r' || c == '\t')
            continue;
        const char* at = std::strchr(kBase64, c);
        if (at == nullptr || c == 0)
            return false;
        bits = (bits << 6) | static_cast<u_int32_t>(at - kBase64);
        count += 6;
        if (count >= 8) {
            count -= 8;
            data += static_cast<char>((bits >> count) & 0xff);
        }
    }
    return true;
}

}

void Load()
{
    std::lock_guard<std::recursive_mutex> lock(s_mutex);
    if (s_loaded)
        return;
    s_loaded = true;
    std::string text = L_ReadFile(L_Dir() + "/roster.json");
    JSONNODE* root = text.empty() ? nullptr : json_parse(text.c_str());
    if (root != nullptr) {
        s_playerId = L_String(root, "player_id");
        std::string name = L_String(root, "player_name");
        if (!name.empty())
            s_playerName = name;
        s_ownAccount = L_String(root, "account");
        JSONNODE* own = json_get(root, "summary");
        if (own != nullptr)
            s_ownSummary = L_Write(own);
        JSONNODE* list = json_get(root, "friends");
        for (int i = 0; list != nullptr; i++) {
            JSONNODE* node = json_at(list, i);
            if (node == nullptr)
                break;
            Friend f;
            if (L_ReadFriendNode(node, f))
                s_friends.push_back(f);
        }
        L_ReadMessages(root, "inbox", s_inbox);
        L_ReadMessages(root, "outbox", s_outbox);
        json_delete(root);
    }
    if (s_playerId.empty()) {
        std::random_device random;
        char id[32];
        std::snprintf(id, sizeof(id), "%08x%08x", random(), random());
        s_playerId = id;
        L_Save();
    }
}

std::string PlayerId()
{
    std::lock_guard<std::recursive_mutex> lock(s_mutex);
    Load();
    return s_playerId;
}

std::string PlayerName()
{
    std::lock_guard<std::recursive_mutex> lock(s_mutex);
    Load();
    return s_playerName;
}

void SetOwnSummary(const std::string& account, const std::string& body)
{
    std::lock_guard<std::recursive_mutex> lock(s_mutex);
    Load();
    JSONNODE* root = json_parse(body.c_str());
    if (root == nullptr)
        return;
    JSONNODE* summary = json_get(root, "summary");
    if (summary != nullptr) {
        s_ownSummary = L_Write(summary);
        std::string name = L_String(summary, "name");
        if (!name.empty())
            s_playerName = name;
    }
    if (!account.empty())
        s_ownAccount = account;
    json_delete(root);
    L_Save();
}

Friend Self()
{
    std::lock_guard<std::recursive_mutex> lock(s_mutex);
    Load();
    return {s_playerId, s_playerName, s_ownAccount, s_ownSummary};
}

std::vector<Friend> Friends()
{
    std::lock_guard<std::recursive_mutex> lock(s_mutex);
    Load();
    return s_friends;
}

bool FindFriend(const std::string& id, Friend& out)
{
    std::lock_guard<std::recursive_mutex> lock(s_mutex);
    Load();
    for (const Friend& f : s_friends) {
        if (f.id == id) {
            out = f;
            return true;
        }
    }
    return false;
}

std::string MakeFriendCode()
{
    std::lock_guard<std::recursive_mutex> lock(s_mutex);
    Load();
    if (s_ownSummary.empty() || s_ownAccount.empty())
        return std::string();
    Friend self = {s_playerId, s_playerName, s_ownAccount, s_ownSummary};
    JSONNODE* node = L_FriendNode(self);
    json_push_back(node, json_new_i("v", 1));
    std::string json = L_Write(node);
    json_delete(node);
    uLongf size = compressBound(static_cast<uLong>(json.size()));
    std::string packed(size, '\0');
    if (compress2(reinterpret_cast<Bytef*>(&packed[0]), &size, reinterpret_cast<const Bytef*>(json.data()),
            static_cast<uLong>(json.size()), Z_BEST_COMPRESSION) != Z_OK)
        return std::string();
    packed.resize(size);
    // the unpacked size first, as four bytes
    std::string data;
    u_int32_t length = static_cast<u_int32_t>(json.size());
    for (int i = 0; i < 4; i++)
        data += static_cast<char>((length >> (i * 8)) & 0xff);
    data += packed;
    return kCodePrefix + L_Base64(data);
}

bool AddFriendFromCode(const std::string& code, std::string* name)
{
    std::string text = code;
    size_t start = text.find(kCodePrefix);
    if (start == std::string::npos)
        return false;
    text = text.substr(start + std::strlen(kCodePrefix));
    std::string data;
    if (!L_Unbase64(text, data) || data.size() < 5)
        return false;
    u_int32_t length = 0;
    for (int i = 0; i < 4; i++)
        length |= static_cast<u_int32_t>(static_cast<unsigned char>(data[i])) << (i * 8);
    if (length == 0 || length > 64 * 1024)
        return false;
    std::string json(length, '\0');
    uLongf size = length;
    if (uncompress(reinterpret_cast<Bytef*>(&json[0]), &size, reinterpret_cast<const Bytef*>(data.data() + 4),
            static_cast<uLong>(data.size() - 4)) != Z_OK || size != length)
        return false;
    JSONNODE* node = json_parse(json.c_str());
    if (node == nullptr)
        return false;
    Friend f;
    bool ok = L_ReadFriendNode(node, f);
    json_delete(node);
    if (!ok || !AddFriend(f))
        return false;
    if (name != nullptr)
        *name = f.name;
    return true;
}

bool AddFriend(const Friend& f)
{
    std::lock_guard<std::recursive_mutex> lock(s_mutex);
    Load();
    if (f.id.empty() || f.id == s_playerId || f.account.empty())
        return false;
    bool found = false;
    for (Friend& old : s_friends) {
        if (old.id == f.id) {
            old = f;
            found = true;
        }
    }
    if (!found)
        s_friends.push_back(f);
    L_Save();
    return true;
}

bool QueueOutgoing(const Message& message)
{
    std::lock_guard<std::recursive_mutex> lock(s_mutex);
    Load();
    bool known = false;
    for (const Friend& f : s_friends)
        known = known || f.account == message.to;
    if (!known)
        return false;
    Message m = message;
    m.id = s_nextId++;
    s_outbox.push_back(m);
    L_Save();
    return true;
}

std::vector<Message> Inbox()
{
    std::lock_guard<std::recursive_mutex> lock(s_mutex);
    Load();
    return s_inbox;
}

void AcceptInbox(const std::vector<int>& ids)
{
    std::lock_guard<std::recursive_mutex> lock(s_mutex);
    Load();
    for (int id : ids)
        for (size_t i = 0; i < s_inbox.size(); i++)
            if (s_inbox[i].id == id) {
                s_inbox.erase(s_inbox.begin() + static_cast<long>(i));
                break;
            }
    L_Save();
}

std::vector<Message> Outbox(const std::string& account)
{
    std::lock_guard<std::recursive_mutex> lock(s_mutex);
    Load();
    std::vector<Message> out;
    for (const Message& m : s_outbox)
        if (m.to == account)
            out.push_back(m);
    return out;
}

void Delivered(const std::string& account, const std::vector<int>& ids)
{
    std::lock_guard<std::recursive_mutex> lock(s_mutex);
    Load();
    for (int id : ids)
        for (size_t i = 0; i < s_outbox.size(); i++)
            if (s_outbox[i].id == id && s_outbox[i].to == account) {
                s_outbox.erase(s_outbox.begin() + static_cast<long>(i));
                break;
            }
    L_Save();
}

void AddIncoming(const Message& message)
{
    std::lock_guard<std::recursive_mutex> lock(s_mutex);
    Load();
    // only messages for this player from someone on the roster
    if (message.to != s_ownAccount)
        return;
    bool known = false;
    for (const Friend& f : s_friends)
        known = known || f.account == message.from;
    if (!known)
        return;
    for (const Message& old : s_inbox)
        if (old.from == message.from && old.origin == message.origin && message.origin != 0)
            return;
    Message m = message;
    m.id = s_nextId++;
    s_inbox.push_back(m);
    L_Save();
}

std::string FriendToJson(const Friend& f)
{
    JSONNODE* node = L_FriendNode(f);
    std::string text = L_Write(node);
    json_delete(node);
    return text;
}

bool FriendFromJson(const std::string& text, Friend& f)
{
    JSONNODE* node = json_parse(text.c_str());
    if (node == nullptr)
        return false;
    bool ok = L_ReadFriendNode(node, f);
    json_delete(node);
    return ok;
}

std::string MessagesToJson(const std::vector<Message>& messages)
{
    JSONNODE* root = json_new(JSON_NODE);
    L_PushMessages(root, "msgs", messages);
    std::string text = L_Write(root);
    json_delete(root);
    return text;
}

std::vector<Message> MessagesFromJson(const std::string& text)
{
    std::vector<Message> messages;
    JSONNODE* root = json_parse(text.c_str());
    if (root == nullptr)
        return messages;
    JSONNODE* list = json_get(root, "msgs");
    for (int i = 0; list != nullptr; i++) {
        JSONNODE* node = json_at(list, i);
        if (node == nullptr)
            break;
        Message m;
        if (L_ReadMessageNode(node, m))
            messages.push_back(m);
    }
    json_delete(root);
    return messages;
}

}
