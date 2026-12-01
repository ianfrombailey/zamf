// libsupc++ exception handling (gcc 4.6, arm ehabi): eh_alloc.cc, eh_arm.cc, eh_call.cc, eh_aux_runtime.cc,
// eh_catch.cc, eh_throw.cc and guard.cc, with the __gnu_cxx concurrence errors they throw.
#include "rt_eh.h"
#include "rt_exception.h"

#include <pthread.h>
#include <stdlib.h>
#include <string.h>
#include <new>
#include <typeinfo>

namespace zamf_rt {

namespace __gnu_cxx {

// concurrence.h: thrown when a mutex or condition call fails.
class __concurrence_lock_error : public exception {
public:
    virtual const char* what() const throw() { return "__gnu_cxx::__concurrence_lock_error"; }
};

class __concurrence_unlock_error : public exception {
public:
    virtual const char* what() const throw() { return "__gnu_cxx::__concurrence_unlock_error"; }
};

class __concurrence_broadcast_error : public exception {
public:
    // 0036e66c
    virtual const char* what() const throw() { return "__gnu_cxx::__concurrence_broadcast_error"; }
};

class __concurrence_wait_error : public exception {
public:
    virtual const char* what() const throw() { return "__gnu_cxx::__concurrence_wait_error"; }
};

// 0036ccd0 (eh_alloc copy), 0036e72c (guard copy)
static inline void __throw_concurrence_lock_error()
{
    throw __concurrence_lock_error();
}

// 0036e768 (guard copy; eh_alloc's is inline)
static inline void __throw_concurrence_unlock_error()
{
    throw __concurrence_unlock_error();
}

// 0036e7a4
static inline void __throw_concurrence_broadcast_error()
{
    throw __concurrence_broadcast_error();
}

static inline void __throw_concurrence_wait_error()
{
    throw __concurrence_wait_error();
}

} // namespace __gnu_cxx

namespace __cxxabiv1 {

// eh_alloc.cc: when malloc fails, 32 objects of 512 bytes and 32 dependent exceptions come from static pools.

static const size_t EMERGENCY_OBJ_SIZE = 512;
static const unsigned int EMERGENCY_OBJ_COUNT = 32;
typedef unsigned int bitmask_type;

// the header sizes on arm; the host sizes are used for the allocations.
static_assert(sizeof(void*) != 4 || sizeof(__cxa_refcounted_exception) == 0x80, "refcounted exception size");

static char emergency_buffer[EMERGENCY_OBJ_COUNT][EMERGENCY_OBJ_SIZE];          // 00455020
static bitmask_type emergency_used;                                             // 0045501c
static __cxa_dependent_exception dependents_buffer[EMERGENCY_OBJ_COUNT];        // 00454118
static bitmask_type dependents_used;                                            // 00454110
// _INIT_88 000bd124 (arm mode) clears it.
static pthread_mutex_t emergency_mutex = PTHREAD_MUTEX_INITIALIZER;             // 00455018

// __gnu_cxx::__scoped_lock on emergency_mutex.
struct scoped_lock {
    scoped_lock()
    {
        if (pthread_mutex_lock(&emergency_mutex) != 0)
            __gnu_cxx::__throw_concurrence_lock_error();
    }
    ~scoped_lock() noexcept(false)
    {
        if (pthread_mutex_unlock(&emergency_mutex) != 0)
            __gnu_cxx::__throw_concurrence_unlock_error();
    }
};

// 0036cd0c
void* __cxa_allocate_exception(size_t thrown_size) throw()
{
    void* ret;
    thrown_size += sizeof(__cxa_refcounted_exception);
    ret = malloc(thrown_size);
    if (!ret) {
        scoped_lock sentry;
        bitmask_type used = emergency_used;
        unsigned int which = 0;
        if (thrown_size > EMERGENCY_OBJ_SIZE)
            goto failed;
        while (used & 1) {
            used >>= 1;
            if (++which >= EMERGENCY_OBJ_COUNT)
                goto failed;
        }
        emergency_used |= static_cast<bitmask_type>(1) << which;
        ret = &emergency_buffer[which][0];
    failed:;
        if (!ret)
            zamf_rt::terminate();
    }
    // the exception counts as uncaught from here, so uncaught_exception is true while it is copied in.
    __cxa_eh_globals* globals = __cxa_get_globals();
    globals->uncaughtExceptions += 1;
    memset(ret, 0, sizeof(__cxa_refcounted_exception));
    return static_cast<char*>(ret) + sizeof(__cxa_refcounted_exception);
}

// 0036ce30
void __cxa_free_exception(void* vptr) throw()
{
    char* ptr = static_cast<char*>(vptr) - sizeof(__cxa_refcounted_exception);
    if (ptr >= &emergency_buffer[0][0] && ptr < &emergency_buffer[0][0] + sizeof(emergency_buffer)) {
        const unsigned int which = static_cast<unsigned>(ptr - &emergency_buffer[0][0]) / EMERGENCY_OBJ_SIZE;
        scoped_lock sentry;
        emergency_used &= ~(static_cast<bitmask_type>(1) << which);
    } else {
        free(ptr);
    }
}

// 0036cf14
__cxa_dependent_exception* __cxa_allocate_dependent_exception() throw()
{
    __cxa_dependent_exception* ret;
    ret = static_cast<__cxa_dependent_exception*>(malloc(sizeof(__cxa_dependent_exception)));
    if (!ret) {
        scoped_lock sentry;
        bitmask_type used = dependents_used;
        unsigned int which = 0;
        while (used & 1) {
            used >>= 1;
            if (++which >= EMERGENCY_OBJ_COUNT)
                goto failed;
        }
        dependents_used |= static_cast<bitmask_type>(1) << which;
        ret = &dependents_buffer[which];
    failed:;
        if (!ret)
            zamf_rt::terminate();
    }
    __cxa_eh_globals* globals = __cxa_get_globals();
    globals->uncaughtExceptions += 1;
    memset(static_cast<void*>(ret), 0, sizeof(__cxa_dependent_exception));
    return ret;
}

// 0036d038
void __cxa_free_dependent_exception(__cxa_dependent_exception* vptr) throw()
{
    char* base = reinterpret_cast<char*>(dependents_buffer);
    char* ptr = reinterpret_cast<char*>(vptr);
    if (ptr >= base && ptr < base + sizeof(dependents_buffer)) {
        const unsigned int which = static_cast<unsigned>(ptr - base) / sizeof(__cxa_dependent_exception);
        scoped_lock sentry;
        dependents_used &= ~(static_cast<bitmask_type>(1) << which);
    } else {
        free(vptr);
    }
}

// eh_arm.cc

// 0036d138: does the exception match catch_type; the thrown pointer may be adjusted to a base.
__cxa_type_match_result __cxa_type_match(_Unwind_Exception* ue_header, const type_info* catch_type,
    bool is_reference, void** thrown_ptr_p)
{
    (void)is_reference;
    bool forced_unwind = __is_gxx_forced_unwind_class(ue_header->exception_class);
    bool foreign_exception = !forced_unwind && !__is_gxx_exception_class(ue_header->exception_class);
    bool dependent_exception = __is_dependent_exception(ue_header->exception_class);
    __cxa_exception* xh = __get_exception_header_from_ue(ue_header);
    __cxa_dependent_exception* dx = __get_dependent_exception_from_ue(ue_header);
    const type_info* throw_type;

    if (forced_unwind)
        throw_type = &kForcedUnwindTypeInfo;
    else if (foreign_exception)
        throw_type = &kForeignExceptionTypeInfo;
    else if (dependent_exception)
        throw_type = __get_exception_header_from_obj(dx->primaryException)->exceptionType;
    else
        throw_type = xh->exceptionType;

    void* thrown_ptr = *thrown_ptr_p;

    // a pointer is matched by value: the object is the pointer itself.
    if (throw_type->__is_pointer_p())
        thrown_ptr = *static_cast<void**>(thrown_ptr);

    if (catch_type->__do_catch(throw_type, &thrown_ptr, 1)) {
        *thrown_ptr_p = thrown_ptr;

        if (typeid(*catch_type) == typeid(__pointer_type_info)) {
            const __pointer_type_info* catch_pointer_type = static_cast<const __pointer_type_info*>(catch_type);
            const __pointer_type_info* throw_pointer_type = static_cast<const __pointer_type_info*>(throw_type);

            // the original compares the pointee's type_info object type with typeid(void), which never matches.
            if (typeid(*catch_pointer_type->__pointee) != typeid(void) &&
                (*catch_pointer_type->__pointee != *throw_pointer_type->__pointee))
                return ctm_succeeded_with_ptr_to_base;
        }
        return ctm_succeeded;
    }
    return ctm_failed;
}

// 0036d2e4: a cleanup is about to run; the exception goes on the propagating chain.
bool __cxa_begin_cleanup(_Unwind_Exception* ue_header)
{
    __cxa_eh_globals* globals = __cxa_get_globals();
    __cxa_exception* header = __get_exception_header_from_ue(ue_header);
    bool native = __is_gxx_exception_class(header->unwindHeader.exception_class);

    if (native) {
        header->propagationCount++;
        if (header->propagationCount == 1) {
            header->nextPropagatingException = globals->propagatingExceptions;
            globals->propagatingExceptions = header;
        }
    } else {
        // foreign exceptions cannot be stacked.
        if (globals->propagatingExceptions)
            zamf_rt::terminate();
        globals->propagatingExceptions = header;
    }
    return true;
}

// 0036d398
_Unwind_Exception* __gnu_end_cleanup()
{
    __cxa_exception* header;
    __cxa_eh_globals* globals = __cxa_get_globals();

    header = globals->propagatingExceptions;
    if (!header)
        zamf_rt::terminate();

    if (__is_gxx_exception_class(header->unwindHeader.exception_class)) {
        header->propagationCount--;
        if (header->propagationCount == 0) {
            globals->propagatingExceptions = header->nextPropagatingException;
            header->nextPropagatingException = nullptr;
        }
    } else {
        globals->propagatingExceptions = nullptr;
    }
    return &header->unwindHeader;
}

// 0036d128: assembly in the original (saves r1-r4 around the call).
void __cxa_end_cleanup()
{
    _Unwind_Resume(__gnu_end_cleanup());
}

// eh_call.cc

// 0036d4d4: terminate counts as a handler; the terminate handler of the throw is used.
void __cxa_call_terminate(_Unwind_Exception* ue_header) throw()
{
    if (ue_header) {
        __cxa_begin_catch(ue_header);
        if (__is_gxx_exception_class(ue_header->exception_class)) {
            __cxa_exception* xh = __get_exception_header_from_ue(ue_header);
            __terminate(xh->terminateHandler);
        }
    }
    zamf_rt::terminate();
}

// eh_aux_runtime.cc

// 0036d444
void __cxa_bad_cast()
{
    throw bad_cast();
}

// 0036d48c
void __cxa_bad_typeid()
{
    throw bad_typeid();
}

// eh_catch.cc

// 0036d71c
void* __cxa_begin_catch(void* exc_obj_in) throw()
{
    _Unwind_Exception* exceptionObject = static_cast<_Unwind_Exception*>(exc_obj_in);
    __cxa_eh_globals* globals = __cxa_get_globals();
    __cxa_exception* prev = globals->caughtExceptions;
    __cxa_exception* header = __get_exception_header_from_ue(exceptionObject);
    void* objectp;

    // a foreign exception cannot be stacked; only its unwind header is valid.
    if (!__is_gxx_exception_class(header->unwindHeader.exception_class)) {
        if (prev != nullptr)
            zamf_rt::terminate();
        globals->caughtExceptions = header;
        return nullptr;
    }

    int count = header->handlerCount;
    // negative when rethrown from an immediately enclosing region.
    if (count < 0)
        count = -count + 1;
    else
        count += 1;
    header->handlerCount = count;
    globals->uncaughtExceptions -= 1;

    if (header != prev) {
        header->nextException = prev;
        globals->caughtExceptions = header;
    }

    objectp = __gxx_caught_object(exceptionObject);
    _Unwind_Complete(exceptionObject);
    return objectp;
}

// 0036d7f4
void __cxa_end_catch()
{
    __cxa_eh_globals* globals = __cxa_get_globals_fast();
    __cxa_exception* header = globals->caughtExceptions;

    // a rethrown foreign exception is already off the stack.
    if (!header)
        return;

    if (!__is_gxx_exception_class(header->unwindHeader.exception_class)) {
        globals->caughtExceptions = nullptr;
        _Unwind_DeleteException(&header->unwindHeader);
        return;
    }

    int count = header->handlerCount;
    if (count < 0) {
        // rethrown: off the chain when the inverted count reaches zero.
        if (++count == 0)
            globals->caughtExceptions = header->nextException;
    } else if (--count == 0) {
        globals->caughtExceptions = header->nextException;
        _Unwind_DeleteException(&header->unwindHeader);
        return;
    } else if (count < 0) {
        zamf_rt::terminate();
    }
    header->handlerCount = count;
}

// eh_throw.cc

// 0036e480: only reached through _Unwind_DeleteException; the object goes with the last reference.
static void __gxx_exception_cleanup(_Unwind_Reason_Code code, _Unwind_Exception* exc)
{
    __cxa_refcounted_exception* header = __get_refcounted_exception_header_from_ue(exc);
    if (code != _URC_FOREIGN_EXCEPTION_CAUGHT && code != _URC_NO_REASON)
        __terminate(header->exc.terminateHandler);
    if (__sync_sub_and_fetch_4(&header->referenceCount, 1) == 0) {
        if (header->exc.exceptionDestructor)
            header->exc.exceptionDestructor(header + 1);
        __cxa_free_exception(header + 1);
    }
}

// 0036e4d4
void __cxa_throw(void* obj, type_info* tinfo, void (*dest)(void*))
{
    __cxa_refcounted_exception* header = __get_refcounted_exception_header_from_obj(obj);
    header->referenceCount = 1;
    header->exc.exceptionType = tinfo;
    header->exc.exceptionDestructor = dest;
    header->exc.unexpectedHandler = __unexpected_handler;
    header->exc.terminateHandler = __terminate_handler;
    __GXX_INIT_PRIMARY_EXCEPTION_CLASS(header->exc.unwindHeader.exception_class);
    header->exc.unwindHeader.exception_cleanup = __gxx_exception_cleanup;

    _Unwind_RaiseException(&header->exc.unwindHeader);

    // the unwinder came back: an error, handled like a catch.
    __cxa_begin_catch(&header->exc.unwindHeader);
    zamf_rt::terminate();
}

// 0036e574
void __cxa_rethrow()
{
    __cxa_eh_globals* globals = __cxa_get_globals();
    __cxa_exception* header = globals->caughtExceptions;

    globals->uncaughtExceptions += 1;

    if (header) {
        // a negative count tells __cxa_end_catch this is a rethrow.
        if (!__is_gxx_exception_class(header->unwindHeader.exception_class))
            globals->caughtExceptions = nullptr;
        else
            header->handlerCount = -header->handlerCount;

        _Unwind_Resume_or_Rethrow(&header->unwindHeader);

        __cxa_begin_catch(&header->unwindHeader);
    }
    zamf_rt::terminate();
}

// guard.cc: one recursive mutex and one condition for every function static; byte 0 of the guard is the done flag
// (bit 0 of the word on arm), byte 1 the in progress flag.

typedef int __guard;

static pthread_mutex_t s_fakeMutex;          // 0045903c: 0x4000, bionic's recursive initializer
static pthread_mutex_t* s_staticMutex;       // 00459044
static pthread_once_t s_mutexOnce = PTHREAD_ONCE_INIT; // 00459038
static pthread_cond_t s_fakeCond;            // 00459034
static pthread_cond_t* s_staticCond;         // 00459048
static pthread_once_t s_condOnce = PTHREAD_ONCE_INIT;  // 00459040

// 0036e68c
static void init()
{
    pthread_mutexattr_t attr;
    pthread_mutexattr_init(&attr);
    pthread_mutexattr_settype(&attr, PTHREAD_MUTEX_RECURSIVE);
    pthread_mutex_init(&s_fakeMutex, &attr);
    pthread_mutexattr_destroy(&attr);
    s_staticMutex = &s_fakeMutex;
}

static pthread_mutex_t* get_static_mutex()
{
    pthread_once(&s_mutexOnce, init);
    return s_staticMutex;
}

// 0036e6b4
static void init_static_cond()
{
    pthread_cond_init(&s_fakeCond, nullptr);
    s_staticCond = &s_fakeCond;
}

static pthread_cond_t* get_static_cond()
{
    pthread_once(&s_condOnce, init_static_cond);
    return s_staticCond;
}

struct mutex_wrapper {
    bool unlock;

    mutex_wrapper() : unlock(true)
    {
        if (pthread_mutex_lock(get_static_mutex()) != 0)
            __gnu_cxx::__throw_concurrence_lock_error();
    }

    // 0036e840
    ~mutex_wrapper() noexcept(false)
    {
        if (unlock && pthread_mutex_unlock(s_staticMutex) != 0)
            __gnu_cxx::__throw_concurrence_unlock_error();
    }
};

static inline bool guard_test(__guard* g)
{
    return (*g & 1) != 0;
}

static inline int init_in_progress_flag(__guard* g)
{
    return reinterpret_cast<char*>(g)[1];
}

static inline void set_init_in_progress_flag(__guard* g, int v)
{
    reinterpret_cast<char*>(g)[1] = static_cast<char>(v);
}

// 0036e8ac: 1 when the caller must run the initialiser; waits while another thread runs it.
int __cxa_guard_acquire(__guard* g)
{
    if (guard_test(g))
        return 0;
    mutex_wrapper mw;
    while (1) {
        if (guard_test(g))
            return 0;
        if (init_in_progress_flag(g)) {
            pthread_cond_t* cond = get_static_cond();
            if (pthread_cond_wait(cond, get_static_mutex()) != 0)
                __gnu_cxx::__throw_concurrence_wait_error();
        } else {
            set_init_in_progress_flag(g, 1);
            return 1;
        }
    }
}

// 0036ea20
void __cxa_guard_abort(__guard* g) throw()
{
    mutex_wrapper mw;
    set_init_in_progress_flag(g, 0);
    // waiting threads must still wake up.
    if (pthread_cond_broadcast(get_static_cond()) != 0)
        __gnu_cxx::__throw_concurrence_broadcast_error();
}

// 0036eb04
void __cxa_guard_release(__guard* g) throw()
{
    mutex_wrapper mw;
    set_init_in_progress_flag(g, 0);
    *g = 1;
    if (pthread_cond_broadcast(get_static_cond()) != 0)
        __gnu_cxx::__throw_concurrence_broadcast_error();
}

// eh_type.cc

// 0037b4d8: the type of the exception being handled; a dependent exception gives its primary's.
type_info* __cxa_current_exception_type() throw()
{
    __cxa_eh_globals* globals = __cxa_get_globals();
    __cxa_exception* header = globals->caughtExceptions;
    if (header) {
        if (__is_dependent_exception(header->unwindHeader.exception_class)) {
            __cxa_dependent_exception* de = __get_dependent_exception_from_ue(&header->unwindHeader);
            header = __get_exception_header_from_obj(de->primaryException);
        }
        return const_cast<type_info*>(header->exceptionType);
    }
    return nullptr;
}

} // namespace __cxxabiv1

} // namespace zamf_rt
