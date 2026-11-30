// tcp sockets from bl_socket.cpp, plain or through an openssl bio.
#pragma once

#include "bl.h"

struct SSocketReader;

// called with the bytes just received into buffer.
typedef int (*BlSocketReadFunc)(u32 size, const SSocketReader* reader);

// receives the reply to a send until the peer closes.
struct SSocketReader {
    BlSocketReadFunc onRead; // 0x0
    void (*onDone)(void* context); // 0x4: never called by bl_socket
    u8* buffer; // 0x8
    u32 size; // 0xc
    void* context; // 0x10
};

void* BlSocket_Create();
void* BlSocket_CreateSSL();
void* BlSocket_CreateListen(u32 port);
blErrorCode BlSocket_Destroy(void* socket);
blErrorCode BlSocket_BlockingWaitForConnection(void* socket, void* client, u32 timeout);
blErrorCode BlSocket_BlockingConnect(void* socket, const char* host, u32 port, int timeout);
blErrorCode BlSocket_Send(void* socket, u32 size, const u8* data, const SSocketReader* reader, int timeout);
blErrorCode BlSocket_Close(void* socket);
int BlSocket_Read(void* socket, u8* data, u32 size);
int BlSocket_WriteString(void* socket, const char* text);
int BlSocket_Write(void* socket, const u8* data, u32 size);
void BlSocket_GetLocalIp(char* text, u32 size);
int BlSocket_IsSSL(void* socket);
int BlSocket_GetId(void* socket);
