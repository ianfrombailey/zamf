// random numbers from bl_random.cpp, on lrand48.
#pragma once

#include "bl.h"

void BlRandom_SeedRandomly();
void BlRandom_Seed(u32 seed);
u32 BlRandom_NextUInt(u32 min, u32 max);
int BlRandom_NextInt(int min, int max);
f32 BlRandom_NextFloat(f32 min, f32 max);
bool BlRandom_NextBool();
void BlRandom_ShuffleArray(void* array, u32 count, u32 elementSize, u32 swaps);
