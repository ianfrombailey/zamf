#include "bl_commandbuffer.h"

#include "bl_debug.h"
#include "bl_filemgr.h"
#include "bl_func.h"
#include "bl_guardedarray.h"
#include "bl_mutablebuffer.h"

#include <cstdlib>

// a command as stored in the file. the param lists are 32-bit addresses in the file that are used as pointers
// without a fix up (and the accessors read past the 16 byte record), so this only works on the arm build.
struct SCommand {
    u32 name; // 0x0: hash
    u32 unknown4; // 0x4
    u32 paramCount; // 0x8
    u32 paramTypes; // 0xc: u32* on arm
};
CHECK_SIZE(SCommand, 0x10);

struct blCommandBufferCommandDef {
    u32 values[2];
};
CHECK_SIZE(blCommandBufferCommandDef, 0x8);

struct SCommandBuffer {
    void* data; // 0x0: the loaded file
    u32 commandCount; // 0x4
    blDynamicGuardedArray<SCommand> commands; // 0x8
    u32 endIndex; // 0x10
    u32 depth; // 0x14: -1 when not running
    blGuardedArray<u32, 64> pcs; // 0x18: the command index at each depth
    u32 defCount; // 0x118
    blDynamicGuardedArray<blCommandBufferCommandDef> defs; // 0x11c
    u32 unknown124[5]; // 0x124
};
CHECK_OFFSET(SCommandBuffer, defCount, 0x118);
CHECK_SIZE(SCommandBuffer, 0x138);

static u32* L_Words(u32 address)
{
    return reinterpret_cast<u32*>(static_cast<uintptr_t>(address));
}

// 001039ac
u32 BlColour_FromHexString(const char* text)
{
    if (text == nullptr || *text == '\0')
        return 0xffffffff;
    u32 value = BlHexStringToInt(text, 0xff000000);
    return BlColour_FromRGBA(value & 0xff, (value & 0xff00) >> 8, (value & 0xff0000) >> 16, value >> 24);
}

// 00103a14: the file holds the command count, the def count, the defs and then the commands.
void* BlCommandBuffer_Create(const char* name)
{
    SCommandBuffer* buffer = static_cast<SCommandBuffer*>(malloc(sizeof(SCommandBuffer)));
    if (buffer == nullptr)
        return nullptr;
    BlMemZero(buffer, sizeof(SCommandBuffer));
    buffer->depth = 0xffffffff;
    buffer->endIndex = 0xffffffff;
    char path[0x204];
    // the block leaks on the error returns.
    blErrorCode error = BlFileMgr_FindFilePath(path, sizeof(path), name);
    if (error != kBlErrorSuccess) {
        BlDebug_PushError(error, __FILE__, __LINE__, false);
        return nullptr;
    }
    buffer->data = BlMutableBuffer_CreateInt(0, __FILE__, __LINE__, nullptr);
    error = BlFileMgr_LoadBlFile(path, 0x42434c42, 1, buffer->data, nullptr);
    if (error != kBlErrorSuccess) {
        BlDebug_PushError(error, __FILE__, __LINE__, false);
        return nullptr;
    }
    u32* data = reinterpret_cast<u32*>(BlMutableBuffer_GetData(buffer->data));
    buffer->defCount = data[1];
    buffer->defs = blDynamicGuardedArray<blCommandBufferCommandDef>(data + 2, buffer->defCount);
    buffer->commandCount = data[0];
    buffer->commands = blDynamicGuardedArray<SCommand>(data + 2 + buffer->defCount * 2, buffer->commandCount);
    return buffer;
}

// 00103bbc
void BlCommandBuffer_Destroy(void* handle)
{
    SCommandBuffer* buffer = static_cast<SCommandBuffer*>(handle);
    BlMutableBuffer_Destroy(buffer->data);
    if (buffer != nullptr)
        free(buffer);
}

// 00103be4: empty, so nothing ever runs.
int BlCommandBuffer_Run(void* buffer, u32 index)
{
    return 0;
}

// 00103bf4: unknown commands do not advance.
static void L_BlCommandBuffer_ProcessCommand(SCommandBuffer* buffer)
{
    if (buffer->depth >= 64)
        return;
    u32 pc = buffer->pcs[buffer->depth];
    if (buffer->endIndex == pc)
        return;
    SCommand& command = buffer->commands[pc];
    if (command.name == BlHash("end"))
        buffer->depth--;
    else if (command.name == BlHash("print"))
        buffer->pcs[buffer->depth]++;
    else if (command.name == BlHash("reset_var"))
        buffer->pcs[buffer->depth]++;
    else if (command.name == BlHash("adjust_var"))
        buffer->pcs[buffer->depth]++;
    else if (command.name == BlHash("if"))
        buffer->pcs[buffer->depth]++;
    else if (command.name == BlHash("while"))
        buffer->pcs[buffer->depth]++;
}

// 00103da0
void BlCommandBuffer_Update(void* handle)
{
    SCommandBuffer* buffer = static_cast<SCommandBuffer*>(handle);
    while (buffer->depth < 64 && buffer->endIndex != buffer->pcs[buffer->depth])
        L_BlCommandBuffer_ProcessCommand(buffer);
}

// 00103de8
void* BlCommandBuffer_GetPendingCommand(void* handle)
{
    SCommandBuffer* buffer = static_cast<SCommandBuffer*>(handle);
    if (buffer->depth >= 64)
        return nullptr;
    return &buffer->commands[buffer->pcs[buffer->depth]];
}

// 00103e34
void BlCommandBuffer_ProcessNextCommand(void* handle)
{
    SCommandBuffer* buffer = static_cast<SCommandBuffer*>(handle);
    if (buffer->depth >= 64)
        return;
    SCommand& command = buffer->commands[buffer->pcs[buffer->depth]];
    if (command.name != BlHash("end"))
        buffer->pcs[buffer->depth]++;
}

// 00103eb8
u32 BlCommandBufferCommand_GetCommandName(void* command)
{
    return static_cast<u32*>(command)[0];
}

// 00103ecc
u32 BlCommandBufferCommand_GetNumParams(void* command)
{
    return static_cast<u32*>(command)[2];
}

// 00103ee0
u32 BlCommandBufferCommand_GetParamType(void* command, u32 index)
{
    u32* words = static_cast<u32*>(command);
    if (index < words[2])
        return L_Words(words[3])[index];
    return kBlCommandParamNone;
}

// 00103f0c: the params are at the address in word 5.
const char* BlCommandBufferCommand_GetParamAsString(void* command, u32 index)
{
    return reinterpret_cast<const char*>(static_cast<uintptr_t>(L_Words(static_cast<u32*>(command)[5])[index]));
}

// 00103f28
u32 BlCommandBufferCommand_GetParamAsStringHash(void* command, u32 index)
{
    return L_Words(static_cast<u32*>(command)[5])[index];
}

// 00103f44
int BlCommandBufferCommand_GetParamAsInt(void* command, u32 index)
{
    return static_cast<int>(L_Words(static_cast<u32*>(command)[5])[index]);
}

// 00103f60
f32 BlCommandBufferCommand_GetParamAsFloat(void* command, u32 index)
{
    f32 value;
    memcpy(&value, &L_Words(static_cast<u32*>(command)[5])[index], sizeof(value));
    return value;
}

// 00103f7c
bool BlCommandBufferCommand_GetParamAsBool(void* command, u32 index)
{
    return L_Words(static_cast<u32*>(command)[5])[index] != 0;
}
