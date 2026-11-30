// messages between players through the blammo server (<base url>/msg/<uuid>), from bl_msg.cpp.
#pragma once

#include "bl.h"

struct blNetMessageSettings {
    u32 checkSlots; // 0x0: checks that can run at once
    u32 queueSize; // 0x4: messages kept per check, also the ack list size
    char sendExtra[0x80]; // 0x8: extra request data for sends
    char checkExtra[0x80]; // 0x88
    char ackExtra[0x80]; // 0x108
    char hashSecret[0x80]; // 0x188: appended to the body for the X-BlammoApp-Hash check
    char baseUrl[0x80]; // 0x208
};
CHECK_SIZE(blNetMessageSettings, 0x288);

struct blNetMessageDesc {
    int type; // 0x0
    char from[0x28]; // 0x4
    int id; // 0x2c
    char recipient[0x28]; // 0x30
    void* data; // 0x58: a json node copy, deleted after the receive callback
};
CHECK_SIZE(blNetMessageDesc, 0x5c);

// what the triage callback wants done with a message.
enum blNetMessageTriageResult {
    kBlNetMessageTriageKeep = 0, // queued with its data and acknowledged
    kBlNetMessageTriageLeave = 1, // left on the server
    kBlNetMessageTriageDrop = 2, // acknowledged only
};

enum blNetMessageSentResult {
    kBlNetMessageSentOK = 0,
    kBlNetMessageSentFailed = 1, // no response (status 5000 and up)
    kBlNetMessageSentRejected = 2,
};

// (message, index, count, context); called once with an empty message and count 0 when there is nothing.
typedef void (*BlNetMessageReceiveFunc)(const blNetMessageDesc& message, u32 index, u32 count, void* context);
typedef blNetMessageTriageResult (*BlNetMessageTriageFunc)(const blNetMessageDesc* message, const void* data,
                                                           void* context);
typedef void (*BlNetMessageSentFunc)(blNetMessageSentResult result, const char* body, void* context);

void BlNetMessenger_SetDefaults(blNetMessageSettings* settings);
void* BlNetMessenger_Create(const blNetMessageSettings& settings, void* web, void* mutex);
void BlNetMessenger_Destroy(void* messenger);
int BlNetMessenger_Check(void* messenger, BlNetMessageReceiveFunc receive, BlNetMessageTriageFunc triage,
                         const char* uuid, void* context);
int BlNetMessenger_Send(void* messenger, u32 type, const char* from, const char* recipient, void* data,
                        const char* minRecipientVersion, BlNetMessageSentFunc sent, void* context);
