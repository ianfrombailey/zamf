// new memory is zeroed, as android's fresh heap was: the game reads members nothing sets.
#include <cstddef>
#include <cstring>

extern "C" void* __real_malloc(size_t size);
extern "C" void* __wrap_malloc(size_t size)
{
    void* memory = __real_malloc(size);
    if (memory != nullptr)
        memset(memory, 0, size);
    return memory;
}
