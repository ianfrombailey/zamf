// base for objects that build json with libjson: a stack of open nodes and the last written text.
#pragma once

#include "bl.h"
#include "bl_stack.h"

class blJSONProcessor {
public:
    blStack<void*, 16> m_nodes; // 0x0: open nodes, the root at the bottom
    char m_output[0x4000]; // 0xc

    blJSONProcessor();
    ~blJSONProcessor();

    void PushJArray(void* array);
    void* CreateJArray(const char* name);
    void PushJArrayEntry(void* array, const char* value);
    void OpenJNode(const char* name);
    void OpenJArray(const char* name);
    void CloseJArray();
    void CloseJNode();
    void PushJNode(const char* name, char* value);
    void PushJNode(const char* name, const char* value);
    void PushJNode(const char* name, u32 value);
    void PushJNode(const char* name, int value);
    void PushJNode(const char* name, f64 value);
    void PushJNode(const char* name, const u8* data, u32 size);
    bool HasPendingNodes();
    u32 BuildJSON();
    const char* GetJSONOutput();
    void DumpAllJSONNodes();
};
CHECK_OFFSET(blJSONProcessor, m_output, 0xc);
CHECK_SIZE(blJSONProcessor, 0x400c);
