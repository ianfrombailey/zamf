#include "bl_memcheck.h"

#include <cassert>
#include <cstdio>

static const u32 kFenceValue = 0xaaaaaaaa;
static const u32 kNewFill = 0xbbbbbbbb;
static const u32 kFreedFill = 0xcccccccc;
static const u32 kRegisteredFenceValue = 0xabababab;

// sits before each checked block; a second fence follows the data.
struct SMemBlock {
    u32 index; // 0x0
    u32 size; // 0x4
    char file[0x104]; // 0x8
    u32 line; // 0x10c
    u32 fence; // 0x110
};
CHECK_SIZE(SMemBlock, 0x114);

struct SMemBlockLink {
    SMemBlock* block; // 0x0
    SMemBlockLink* pNext; // 0x4
};

struct SMemFence {
    u32* fence; // 0x0
    u32 line; // 0x4
    const char* file; // 0x8
};

struct SMemFences {
    u32 count; // 0x0
    SMemFence fences[0x800]; // 0x4
};
CHECK_SIZE(SMemFences, 0x6004);

// 00403e00
int s_hasInitialized;
// 00403e04: newest first
static SMemBlockLink* s_allocations;
// 00403e08
static u32 s_allocCount;
// 00403e0c
static SMemFences* s_fences;
// 003fe828
static u32 s_breakOnAllocCount = 0xffffffff;

// 0011df40
static SMemFences* L_BlMemCheck_GetMemFences()
{
    if (s_fences == nullptr) {
        s_fences = static_cast<SMemFences*>(malloc(sizeof(SMemFences)));
        if (s_fences != nullptr)
            s_fences->count = 0;
    }
    return s_fences;
}

// 0011dfa0
void BlMemCheck_Finish()
{
    if (s_allocations == nullptr)
        puts("No memory leaks");
    if (s_allocations != nullptr)
        puts("Memory leaks:");
    u32 leaks = 0;
    u32 bytes = 0;
    for (SMemBlockLink* link = s_allocations; link != nullptr; link = link->pNext) {
        printf("  ##&&## [%d] %u bytes %s:%d\n", link->block->index, link->block->size, link->block->file,
               link->block->line);
        leaks++;
        bytes += link->block->size;
    }
    printf("\n%u leaks total; %u bytes\n", leaks, bytes);
}

// 0011e064: strcpy of the file name, as in the original.
void* BlMemCheck_Alloc(u32 size, const char* file, u32 line)
{
    assert(s_breakOnAllocCount != s_allocCount);
    SMemBlock* block = static_cast<SMemBlock*>(malloc(size + sizeof(SMemBlock) + 4));
    block->fence = kFenceValue;
    u8* data = reinterpret_cast<u8*>(block + 1);
    memcpy(data + size, &block->fence, 4);
    block->size = size;
    strcpy(block->file, file);
    block->line = line;
    block->index = s_allocCount;
    s_allocCount++;
    SMemBlockLink* link = static_cast<SMemBlockLink*>(malloc(sizeof(SMemBlockLink)));
    link->block = block;
    link->pNext = s_allocations;
    if (s_hasInitialized == 0)
        s_hasInitialized = 1;
    s_allocations = link;
    memset(data, kNewFill & 0xff, size);
    return data;
}

// 0011e190: a damaged block is reported and not freed.
void BlMemCheck_Free(void* data, const char* file, u32 line)
{
    if (data == nullptr)
        return;
    SMemBlock* block = static_cast<SMemBlock*>(data) - 1;
    SMemBlockLink* prev = nullptr;
    bool found = false;
    for (SMemBlockLink* link = s_allocations; link != nullptr; link = link->pNext) {
        if (link->block == block) {
            if (prev == nullptr)
                s_allocations = link->pNext;
            else
                prev->pNext = link->pNext;
            free(link);
            found = true;
            break;
        }
        prev = link;
    }
    assert(found);
    if (block->fence != kFenceValue) {
        printf("##&&##[%d] Memory underrun problem on memory block allocated at %s:%d while trying to free at "
               "%s:%d\n",
               block->index, block->file, block->line, file, line);
        return;
    }
    u32 backFence;
    memcpy(&backFence, static_cast<u8*>(data) + block->size, 4);
    if (backFence != kFenceValue) {
        printf("##&&##[%d] Memory overrun problem on memory block allocated at %s:%d while trying to free at "
               "%s:%d\n",
               block->index, block->file, block->line, file, line);
        return;
    }
    memset(data, kFreedFill & 0xff, block->size);
    free(block);
}

// 0011e2e8
void BlMemCheck_BreakOnAlloc(u32 index)
{
    s_breakOnAllocCount = index;
}

// 0011e2fc: the fences are only checked when some block is live; a bad fence is printed but not returned.
int BlMemCheck_CheckForProblems()
{
    if (s_allocations == nullptr)
        return 0;
    for (SMemBlockLink* link = s_allocations; link != nullptr; link = link->pNext) {
        SMemBlock* block = link->block;
        if (block->fence != kFenceValue) {
            printf("##&&##[%d] Memory underrun problem on memory block allocated at %s:%d\n", block->index,
                   block->file, block->line);
            return 1;
        }
        u32 backFence;
        memcpy(&backFence, reinterpret_cast<u8*>(block + 1) + block->size, 4);
        if (backFence != kFenceValue) {
            printf("##&&##[%d] Memory overrun problem on memory block allocated at %s:%d\n", block->index,
                   block->file, block->line);
            return 1;
        }
    }
    SMemFences* fences = L_BlMemCheck_GetMemFences();
    if (fences != nullptr) {
        for (u32 i = 0; i < fences->count; i++) {
            SMemFence* fence = &fences->fences[i];
            if (*fence->fence != kRegisteredFenceValue)
                printf("##&&##Memory fence integrity mismatch: %s:%u (got 0x%08x but expected 0x%08x)\n",
                       fence->file, fence->line, *fence->fence, kRegisteredFenceValue);
        }
    }
    return 0;
}

// 0011e428
void BlMemCheck_Memcpy(void* dst, const void* src, u32 size, const char* file, u32 line)
{
    memcpy(dst, src, size);
}

// 0011e44c: no bound on the fence count.
void BlMemCheck_RegisterFence(u32* fence, const char* file, u32 line)
{
    SMemFences* fences = L_BlMemCheck_GetMemFences();
    if (fences == nullptr)
        return;
    *fence = kRegisteredFenceValue;
    SMemFence* entry = &fences->fences[fences->count];
    entry->fence = fence;
    entry->file = file;
    entry->line = line;
    fences->count++;
}
