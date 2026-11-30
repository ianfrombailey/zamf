#include "Decomp.h"

#include <cstdio>
#include <cstdlib>

void NotDecompiled(u32 address, const char* function)
{
    std::fprintf(stderr, "not decompiled: %08x (%s)\n", address, function);
    std::abort();
}

void NotPorted(u32 address, const char* function)
{
    std::fprintf(stderr, "not ported: %08x (%s)\n", address, function);
    std::abort();
}
