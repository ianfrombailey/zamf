// libsupc++ small pieces: eh_globals.cc, eh_terminate.cc, new_op.cc, new_opv.cc, del_op*.cc, new_handler.cc,
// pure.cc, eh_catch.cc (__cxa_get_exception_ptr, uncaught_exception), eh_exception.cc (__forced_unwind).
#include "rt_exception.h"
#include "rt_eh.h"

#include <pthread.h>
#include <stdlib.h>
#include <unistd.h>
#include <new>

namespace zamf_rt {

typedef void (*new_handler)();

using namespace __cxxabiv1;

// eh_globals.cc (thread key version)

// the thread key and its flag are __eh_globals_init's members; the flag stays false when the key could not be made.
static pthread_key_t s_globalsKey;       // 00459020
static bool s_useThreadKey;              // 00459024
static __cxa_eh_globals s_ehGlobals;     // 00459028

// 0036d9e0: a thread's caught exceptions are deleted with it.
static void eh_globals_dtor(void* ptr)
{
    if (ptr != nullptr) {
        __cxa_eh_globals* g = static_cast<__cxa_eh_globals*>(ptr);
        __cxa_exception* exn = g->caughtExceptions;
        while (exn != nullptr) {
            __cxa_exception* next = exn->nextException;
            _Unwind_DeleteException(&exn->unwindHeader);
            exn = next;
        }
        ::free(ptr);
    }
}

struct __eh_globals_init {
    // _INIT_89 000bd13c (arm mode), with the destructor registered by __cxa_atexit.
    __eh_globals_init()
    {
        s_useThreadKey = false;
        s_useThreadKey = pthread_key_create(&s_globalsKey, eh_globals_dtor) == 0;
    }

    // 0036da1c
    ~__eh_globals_init()
    {
        if (s_useThreadKey)
            pthread_key_delete(s_globalsKey);
        s_useThreadKey = false;
    }
};

static __eh_globals_init s_ehGlobalsInit;

namespace __cxxabiv1 {

// 0036da50
__cxa_eh_globals* __cxa_get_globals_fast() throw()
{
    if (s_useThreadKey)
        return (__cxa_eh_globals*)pthread_getspecific(s_globalsKey);
    return &s_ehGlobals;
}

// 0036da98
__cxa_eh_globals* __cxa_get_globals() throw()
{
    if (!s_useThreadKey)
        return &s_ehGlobals;
    __cxa_eh_globals* g = (__cxa_eh_globals*)pthread_getspecific(s_globalsKey);
    if (g == nullptr) {
        g = (__cxa_eh_globals*)::malloc(sizeof(__cxa_eh_globals));
        if (g == nullptr || pthread_setspecific(s_globalsKey, g) != 0)
            zamf_rt::terminate();
        g->caughtExceptions = nullptr;
        g->uncaughtExceptions = 0;
        g->propagatingExceptions = nullptr;
    }
    return g;
}

} // namespace __cxxabiv1

// eh_catch.cc

// 0036d714
void* __cxa_get_exception_ptr(void* exceptionObject) throw()
{
    return (void*)((_Unwind_Control_Block*)exceptionObject)->barrier_cache.bitpattern[0];
}

// 0036d8c8
bool uncaught_exception() throw()
{
    __cxa_eh_globals* globals = __cxa_get_globals();
    return globals->uncaughtExceptions != 0;
}

// eh_terminate.cc

namespace __cxxabiv1 {

terminate_handler __terminate_handler = ::abort;
unexpected_handler __unexpected_handler = zamf_rt::terminate;

// 0036e3a8
void __terminate(terminate_handler handler) throw()
{
    try {
        handler();
        ::abort();
    } catch (...) {
        ::abort();
    }
}

// 0036e3fc
void __unexpected(unexpected_handler handler)
{
    handler();
    zamf_rt::terminate();
}

const __class_type_info kForcedUnwindTypeInfo("N10__cxxabiv115__forced_unwindE");
const __class_type_info kForeignExceptionTypeInfo("N10__cxxabiv119__foreign_exceptionE");

// 0036d920 (complete), 0036d98c (deleting)
__forced_unwind::~__forced_unwind() throw()
{
}

// 0036d938 (complete), 0036d970 (deleting)
__foreign_exception::~__foreign_exception() throw()
{
}

} // namespace __cxxabiv1

// 0036e3e0
void terminate() throw()
{
    __terminate(__terminate_handler);
}

// 0036e40c
void unexpected()
{
    __unexpected(__unexpected_handler);
}

// 0036e428
terminate_handler set_terminate(terminate_handler func) throw()
{
    terminate_handler old = __terminate_handler;
    __terminate_handler = func;
    return old;
}

// 0036e454
unexpected_handler set_unexpected(unexpected_handler func) throw()
{
    unexpected_handler old = __unexpected_handler;
    __unexpected_handler = func;
    return old;
}

// new_handler.cc

static new_handler s_newHandler; // 00459848

// 00373b70
new_handler set_new_handler(new_handler handler) throw()
{
    new_handler prev = s_newHandler;
    s_newHandler = handler;
    return prev;
}

// new_op.cc, del_op.cc and friends: the zamf_rt versions of the global operators.

// 0036ebf0
void* operator_new(size_t sz)
{
    void* p;
    // malloc (0) is unpredictable; avoid it
    if (sz == 0)
        sz = 1;
    p = ::malloc(sz);
    while (p == nullptr) {
        new_handler handler = s_newHandler;
        if (!handler)
            __throw_bad_alloc();
        handler();
        p = ::malloc(sz);
    }
    return p;
}

// 0036eca0
void* operator_new_array(size_t sz)
{
    return operator_new(sz);
}

// 0036cb94
void operator_delete(void* ptr) throw()
{
    if (ptr)
        ::free(ptr);
}

// 0036cba0
void operator_delete(void* ptr, const std::nothrow_t&) throw()
{
    if (ptr)
        ::free(ptr);
}

// 0036cbac
void operator_delete_array(void* ptr) throw()
{
    operator_delete(ptr);
}

// pure.cc

// 0036ed88
void __cxa_pure_virtual()
{
    ::write(2, "pure virtual method called\n", sizeof("pure virtual method called\n") - 1);
    zamf_rt::terminate();
}

} // namespace zamf_rt
