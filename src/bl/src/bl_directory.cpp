#include "bl_directory.h"

#include <sys/stat.h>

// 0010809c: true on failure, as in the original (callers treat it as an error code).
bool BlDirectory_MakeDirectory(const char* path)
{
    return mkdir(path, 0755) != 0;
}
