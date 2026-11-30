#include "bl_msg.h"

#include "bl_func.h"
#include "bl_web.h"
#include "libjson.h"

#include <cstdint>

// one running check, by the uuid it asks for.
struct SMessageCheckSlot {
    char uuid[0x28]; // 0x0
    int used; // 0x28
};
CHECK_SIZE(SMessageCheckSlot, 0x2c);

struct SNetMessenger {
    void* web; // 0x0
    blNetMessageSettings settings; // 0x4
    void* sentContext; // 0x28c
    BlNetMessageSentFunc sent; // 0x290
    SMessageCheckSlot* slots; // 0x294
    BlNetMessageTriageFunc triage; // 0x298
    void* context; // 0x29c
    BlNetMessageReceiveFunc receive; // 0x2a0
    blNetMessageDesc* queue; // 0x2a4
    u32 queueCount; // 0x2a8
    u32* acks; // 0x2ac: message ids to accept
    u32 ackCount; // 0x2b0
    void* mutex; // 0x2b4
};
CHECK_OFFSET(SNetMessenger, sentContext, 0x28c);
CHECK_OFFSET(SNetMessenger, mutex, 0x2b4);
CHECK_SIZE(SNetMessenger, 0x2b8);

// the request user data: values[0] is the check slot, values[8] the messenger.
static blWebRequestUserData L_UserData(SNetMessenger* messenger, u32 slot)
{
    blWebRequestUserData userData;
    BlMemZero(&userData, sizeof(userData));
    userData.values[0] = reinterpret_cast<void*>(static_cast<uintptr_t>(slot));
    userData.values[8] = messenger;
    return userData;
}

// 0011e578
void BlNetMessenger_SetDefaults(blNetMessageSettings* settings)
{
    BlMemZero(settings, sizeof(blNetMessageSettings));
    settings->checkSlots = 8;
    settings->queueSize = 30;
}

// 0011e59c
void* BlNetMessenger_Create(const blNetMessageSettings& settings, void* web, void* mutex)
{
    SNetMessenger* messenger = static_cast<SNetMessenger*>(malloc(sizeof(SNetMessenger)));
    BlMemZero(messenger, sizeof(SNetMessenger));
    memcpy(&messenger->settings, &settings, sizeof(blNetMessageSettings));
    messenger->mutex = mutex;
    messenger->web = web;
    messenger->slots = static_cast<SMessageCheckSlot*>(malloc(messenger->settings.checkSlots * sizeof(SMessageCheckSlot)));
    for (u32 i = 0; i < messenger->settings.checkSlots; i++) {
        messenger->slots[i].used = 0;
        messenger->slots[i].uuid[0] = '\0';
    }
    messenger->queue = static_cast<blNetMessageDesc*>(malloc(messenger->settings.queueSize * sizeof(blNetMessageDesc)));
    messenger->queueCount = 0;
    messenger->acks = static_cast<u32*>(malloc(messenger->settings.queueSize * sizeof(u32)));
    messenger->ackCount = 0;
    return messenger;
}

// 0011e698
void BlNetMessenger_Destroy(void* handle)
{
    SNetMessenger* messenger = static_cast<SNetMessenger*>(handle);
    if (messenger->queue != nullptr)
        free(messenger->queue);
    if (messenger->acks != nullptr)
        free(messenger->acks);
    if (messenger->slots != nullptr)
        free(messenger->slots);
    if (messenger != nullptr)
        free(messenger);
}

// 0011e704
static bool L_IsChecking(SNetMessenger* messenger, const char* uuid)
{
    for (u32 i = 0; i < messenger->settings.checkSlots; i++) {
        bool match = BlStrCmp(uuid, messenger->slots[i].uuid) == 0 && messenger->slots[i].used != 0;
        if (match)
            return true;
    }
    return false;
}

// 0011e774: -1 when every slot is busy.
static u32 L_ReserveSlot(SNetMessenger* messenger, const char* uuid)
{
    u32 i = 0;
    for (;; i++) {
        if (i >= messenger->settings.checkSlots)
            return 0xffffffff;
        if (messenger->slots[i].used == 0)
            break;
    }
    BlStrCpy(messenger->slots[i].uuid, uuid, sizeof(messenger->slots[i].uuid));
    messenger->slots[i].used = 1;
    return i;
}

// 0011e7fc
static void L_ReleaseSlot(SNetMessenger* messenger, u32 slot)
{
    messenger->slots[slot].uuid[0] = '\0';
    messenger->slots[slot].used = 0;
}

// 0011e830: md5 of the body and the secret, as lowercase hex, against the header.
static bool L_CheckHash(SNetMessenger* messenger, const char* body, const char* hash)
{
    if (body == nullptr)
        return false;
    u8 data[0x4000];
    BlMemZero(data, sizeof(data));
    u32 size = BlStrLen(body);
    BlMemCpy(data, body, size);
    u32 secretSize = BlStrLen(messenger->settings.hashSecret);
    if (secretSize != 0) {
        BlMemCpy(data + size, messenger->settings.hashSecret, secretSize);
        size += secretSize;
    }
    u8 md5[16];
    char text[36];
    BlFileMd5(data, size, md5);
    BlMakeNiceMd5(md5, text);
    return BlStrCmp(hash, text) == 0;
}

// 0011e940
static bool L_AddAck(SNetMessenger* messenger, u32 id)
{
    bool fits = messenger->ackCount < messenger->settings.queueSize;
    if (fits) {
        messenger->acks[messenger->ackCount] = id;
        messenger->ackCount++;
    }
    return fits;
}

// 0011e98c: messages without a type or data are acknowledged and dropped; a triage result past 2 queues the
// message without its data.
static void L_ParseMessages(SNetMessenger* messenger, const char* body)
{
    JSONNODE* root = json_parse(body);
    if (root == nullptr)
        return;
    if (json_get(root, "count") == nullptr) {
        json_delete(root);
        return;
    }
    JSONNODE* recipient = json_get(root, "recip_uuid");
    if (recipient != nullptr)
        json_as_string(recipient);
    JSONNODE* messages = json_get(root, "msgs");
    if (json_empty(messages)) {
        json_delete(root);
        return;
    }
    u32 i = 0;
    for (;;) {
        JSONNODE* message = json_at(messages, i);
        if (message == nullptr || messenger->queueCount >= messenger->settings.queueSize)
            break;
        i++;
        blNetMessageDesc* desc = &messenger->queue[messenger->queueCount];
        BlMemZero(desc, sizeof(blNetMessageDesc));
        JSONNODE* node = json_get(message, "id");
        if (node == nullptr)
            continue;
        desc->id = static_cast<int>(json_as_int(node));
        node = json_get(message, "msg_type");
        if (node == nullptr) {
            L_AddAck(messenger, desc->id);
            continue;
        }
        desc->type = static_cast<int>(json_as_int(node));
        node = json_get(message, "recip_uuid");
        if (node == nullptr)
            desc->recipient[0] = '\0';
        else
            BlStrCpy(desc->recipient, json_as_string(node), sizeof(desc->recipient));
        node = json_get(message, "from_uuid");
        if (node == nullptr)
            desc->from[0] = '\0';
        else
            BlStrCpy(desc->from, json_as_string(node), sizeof(desc->from));
        JSONNODE* data = json_get(message, "msg_data");
        if (data == nullptr) {
            L_AddAck(messenger, desc->id);
            continue;
        }
        int result = kBlNetMessageTriageKeep;
        if (messenger->triage != nullptr)
            result = messenger->triage(desc, data, messenger->context);
        if (result == kBlNetMessageTriageKeep) {
            desc->data = json_copy(data);
            L_AddAck(messenger, desc->id);
            messenger->queueCount++;
        } else if (result == kBlNetMessageTriageLeave) {
        } else if (result == kBlNetMessageTriageDrop) {
            L_AddAck(messenger, desc->id);
        } else {
            messenger->queueCount++;
        }
    }
    json_delete(root);
}

// 0011ec50
static void L_DeliverMessages(SNetMessenger* messenger)
{
    if (messenger->receive == nullptr)
        return;
    if (messenger->queueCount == 0) {
        blNetMessageDesc empty;
        BlMemZero(&empty, sizeof(empty));
        messenger->receive(empty, 0, 0, messenger->context);
        return;
    }
    for (u32 i = 0; i < messenger->queueCount; i++) {
        messenger->receive(messenger->queue[i], i, messenger->queueCount, messenger->context);
        json_delete(static_cast<JSONNODE*>(messenger->queue[i].data));
    }
    messenger->queueCount = 0;
}

// 0011ed30: no null check on the receive callback on failure.
static void L_OnAckResponse(blHttpResponseInfo& info, blWebRequestUserData* userData)
{
    SNetMessenger* messenger = static_cast<SNetMessenger*>(userData->values[8]);
    if (info.status == 200) {
        L_DeliverMessages(messenger);
    } else {
        blNetMessageDesc empty;
        BlMemZero(&empty, sizeof(empty));
        messenger->receive(empty, 0, 0, messenger->context);
    }
}

// 0011ed9c: deletes the accepted ids on the server; the messages are delivered when that answers.
static int L_SendAcks(SNetMessenger* messenger, const char* uuid)
{
    if (messenger->ackCount == 0)
        return 0;
    blWebRequestUserData userData = L_UserData(messenger, 0);
    char escaped[0x100];
    char url[0x100];
    BlEscapeForUrl(uuid, escaped, sizeof(escaped));
    BlStrPrintf(__FILE__, __LINE__, url, sizeof(url), "%s/msg/%s", messenger->settings.baseUrl, escaped);
    JSONNODE* root = json_new(JSON_NODE);
    JSONNODE* ids = json_new(JSON_ARRAY);
    json_set_name(ids, "accepted_ids");
    for (u32 i = 0; i < messenger->ackCount; i++)
        json_push_back(ids, json_new_i("", messenger->acks[i]));
    messenger->ackCount = 0;
    json_push_back(root, ids);
    char body[0x800];
    strncpy(body, json_write(root), sizeof(body));
    u32 size = BlStrnLen(body, sizeof(body));
    json_delete(root);
    const char* extra = nullptr;
    if (messenger->settings.ackExtra[0] != '\0')
        extra = messenger->settings.ackExtra;
    return BlWebRESTRequest(messenger->web, nullptr, url, kBlWebRequestDelete, body, size, L_OnAckResponse, userData,
                            extra, nullptr, nullptr);
}

// 0011ef80: with nothing to acknowledge the messages are never delivered (no empty call either).
static void L_OnCheckResponse(blHttpResponseInfo& info, blWebRequestUserData* userData)
{
    SNetMessenger* messenger = static_cast<SNetMessenger*>(userData->values[8]);
    SMessageCheckSlot* slots = messenger->slots;
    u32 slot = static_cast<u32>(reinterpret_cast<uintptr_t>(userData->values[0]));
    blNetMessageDesc empty;
    if (info.status == 200) {
        BlMemZero(&empty, sizeof(empty));
        const char* hash = BlHttpRequest_GetHeaderVal(info, "X-BlammoApp-Hash");
        if (hash == nullptr) {
            if (messenger->receive != nullptr)
                messenger->receive(empty, 0, 0, messenger->context);
        } else if (!L_CheckHash(messenger, reinterpret_cast<const char*>(info.body), hash)) {
            if (messenger->receive != nullptr)
                messenger->receive(empty, 0, 0, messenger->context);
        } else if (messenger->receive != nullptr) {
            L_ParseMessages(messenger, reinterpret_cast<const char*>(info.body));
            if (L_SendAcks(messenger, slots[slot].uuid) == 0)
                messenger->receive(empty, 0, 0, messenger->context);
        }
    } else if (messenger->receive != nullptr) {
        BlMemZero(&empty, sizeof(empty));
        messenger->receive(empty, 0, 0, messenger->context);
    }
    L_ReleaseSlot(messenger, slot);
}

// 0011f100: one check per uuid at a time.
int BlNetMessenger_Check(void* handle, BlNetMessageReceiveFunc receive, BlNetMessageTriageFunc triage,
                         const char* uuid, void* context)
{
    SNetMessenger* messenger = static_cast<SNetMessenger*>(handle);
    if (L_IsChecking(messenger, uuid))
        return 0;
    u32 slot = L_ReserveSlot(messenger, uuid);
    if (slot == 0xffffffff)
        return 0;
    messenger->receive = receive;
    messenger->context = context;
    messenger->triage = triage;
    blWebRequestUserData userData = L_UserData(messenger, slot);
    char escaped[0x100];
    char url[0x100];
    BlEscapeForUrl(uuid, escaped, sizeof(escaped));
    BlStrPrintf(__FILE__, __LINE__, url, sizeof(url), "%s/msg/%s", messenger->settings.baseUrl, escaped);
    const char* extra = nullptr;
    if (messenger->settings.checkExtra[0] != '\0')
        extra = messenger->settings.checkExtra;
    int request = BlWebRESTRequest(messenger->web, messenger->mutex, url, kBlWebRequestGet, nullptr, 0,
                                   L_OnCheckResponse, userData, extra, nullptr, nullptr);
    if (request == 0)
        L_ReleaseSlot(messenger, slot);
    return request;
}

// 0011f270
static void L_OnSendResponse(blHttpResponseInfo& info, blWebRequestUserData* userData)
{
    SNetMessenger* messenger = static_cast<SNetMessenger*>(userData->values[8]);
    const char* body = reinterpret_cast<const char*>(info.body);
    if (info.status == 200) {
        if (messenger->sent != nullptr)
            messenger->sent(kBlNetMessageSentOK, body, messenger->sentContext);
    } else if (static_cast<u32>(info.status) < 5000) {
        if (messenger->sent != nullptr)
            messenger->sent(kBlNetMessageSentRejected, body, messenger->sentContext);
    } else if (messenger->sent != nullptr) {
        messenger->sent(kBlNetMessageSentFailed, body, messenger->sentContext);
    }
}

// 0011f314: takes the data node (it is deleted with the message, or at once on bad arguments).
int BlNetMessenger_Send(void* handle, u32 type, const char* from, const char* recipient, void* data,
                        const char* minRecipientVersion, BlNetMessageSentFunc sent, void* context)
{
    SNetMessenger* messenger = static_cast<SNetMessenger*>(handle);
    messenger->sent = sent;
    messenger->sentContext = context;
    if (from == nullptr || recipient == nullptr) {
        if (data != nullptr)
            json_delete(static_cast<JSONNODE*>(data));
        return 0;
    }
    JSONNODE* root = json_new(JSON_NODE);
    JSONNODE* messageData = json_new(JSON_NODE);
    json_set_name(messageData, "msg_data");
    json_push_back(root, messageData);
    json_push_back(root, json_new_a("recip_uuid", recipient));
    json_push_back(root, json_new_a("from_uuid", from));
    json_push_back(root, json_new_i("msg_type", type));
    if (data != nullptr)
        json_push_back(messageData, static_cast<JSONNODE*>(data));
    if (minRecipientVersion != nullptr)
        json_push_back(root, json_new_a("min_recip_ver", minRecipientVersion));
    char body[0x800];
    strncpy(body, json_write(root), sizeof(body));
    u32 size = BlStrnLen(body, sizeof(body));
    json_delete(root);
    blWebRequestUserData userData = L_UserData(messenger, 0);
    char escaped[0x100];
    char url[0x100];
    BlEscapeForUrl(recipient, escaped, sizeof(escaped));
    BlStrPrintf(__FILE__, __LINE__, url, sizeof(url), "%s/msg/%s", messenger->settings.baseUrl, escaped);
    const char* extra = nullptr;
    if (messenger->settings.sendExtra[0] != '\0')
        extra = messenger->settings.sendExtra;
    return BlWebRESTRequest(messenger->web, messenger->mutex, url, kBlWebRequestPost, body, size, L_OnSendResponse,
                            userData, extra, nullptr, nullptr);
}
