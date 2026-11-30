#include "bl_random.h"

#include <cstdlib>
#include <ctime>

// 0012693c: the ndk's inline random(), 31 bits.
static s32 L_Random()
{
    return static_cast<s32>(lrand48());
}

// 00126948: the ndk's inline srandom().
static void L_SeedRandom(long seed)
{
    srand48(seed);
}

// 0012695c
void BlRandom_SeedRandomly()
{
    // time_t is 32 bits on the original
    L_SeedRandom(static_cast<s32>(time(nullptr)));
}

// 00126970
void BlRandom_Seed(u32 seed)
{
    L_SeedRandom(static_cast<s32>(seed));
}

// 00126984: min to max inclusive.
u32 BlRandom_NextUInt(u32 min, u32 max)
{
    return static_cast<u32>(L_Random()) % (max - min + 1) + min;
}

// 001269b4: min to max inclusive.
int BlRandom_NextInt(int min, int max)
{
    return L_Random() % (max - min + 1) + min;
}

// 001269e4
f32 BlRandom_NextFloat(f32 min, f32 max)
{
    return static_cast<f32>(L_Random()) / 2147483648.0f * (max - min) + min;
}

// 00126a30
bool BlRandom_NextBool()
{
    return (L_Random() & 1) != 0;
}

// 00126a48: swaps random pairs; elements up to 256 bytes.
void BlRandom_ShuffleArray(void* array, u32 count, u32 elementSize, u32 swaps)
{
    u8 temp[256];
    u8* base = static_cast<u8*>(array);
    for (u32 i = 0; i < swaps; i++) {
        int a = BlRandom_NextInt(0, count - 1);
        int b = BlRandom_NextInt(0, count - 1);
        BlMemCpy(temp, base + elementSize * a, elementSize);
        BlMemCpy(base + elementSize * a, base + elementSize * b, elementSize);
        BlMemCpy(base + elementSize * b, temp, elementSize);
    }
}
