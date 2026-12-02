// bionic crtbegin_so.c pieces linked into the library: the dso handle, the dlclose hook and atexit.
#include "rt.h"

extern "C" int __cxa_atexit(void (*func)(void*), void* arg, void* dso);
extern "C" void __cxa_finalize(void* dso);

namespace zamf_rt {

// 003fe000
void* __dso_handle = &__dso_handle;

// _FINI_1 000bd198 (arm mode): runs this library's atexit destructors when it is unloaded.
void __on_dlclose()
{
    __cxa_finalize(__dso_handle);
}

// 000bd1a8: atexit registers against this library's dso handle.
int atexit(void (*func)())
{
    return __cxa_atexit(reinterpret_cast<void (*)(void*)>(func), nullptr, &__dso_handle);
}

// 0036c8e8: libsupc++ atexit_arm.cc, the arm eabi form with the object first.
int __aeabi_atexit(void* object, void (*destructor)(void*), void* dso_handle)
{
    return __cxa_atexit(destructor, object, dso_handle);
}

} // namespace zamf_rt
