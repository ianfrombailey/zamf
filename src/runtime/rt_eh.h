// libsupc++ exception handling internals (unwind-cxx.h of gcc 4.6, arm ehabi build) and the arm unwinder interface
// (unwind-arm.h), inside zamf_rt.
#pragma once

#include "rt_tinfo.h"

namespace zamf_rt {

typedef void (*terminate_handler)();
typedef void (*unexpected_handler)();

void terminate() throw();
void unexpected();

// unwind-arm.h

typedef uintptr_t _uw;
typedef uint64_t _uw64;
typedef char _Unwind_Exception_Class[8];

typedef enum {
    _URC_OK = 0,
    _URC_FOREIGN_EXCEPTION_CAUGHT = 1,
    _URC_END_OF_STACK = 5,
    _URC_HANDLER_FOUND = 6,
    _URC_INSTALL_CONTEXT = 7,
    _URC_CONTINUE_UNWIND = 8,
    _URC_FAILURE = 9
} _Unwind_Reason_Code;

static const _Unwind_Reason_Code _URC_NO_REASON = _URC_OK;
static const _Unwind_Reason_Code _URC_FATAL_PHASE2_ERROR = _URC_FAILURE;
static const _Unwind_Reason_Code _URC_FATAL_PHASE1_ERROR = _URC_FAILURE;

typedef int _Unwind_State;
static const _Unwind_State _US_VIRTUAL_UNWIND_FRAME = 0;
static const _Unwind_State _US_UNWIND_FRAME_STARTING = 1;
static const _Unwind_State _US_UNWIND_FRAME_RESUME = 2;
static const _Unwind_State _US_ACTION_MASK = 3;
static const _Unwind_State _US_FORCE_UNWIND = 8;

typedef struct _Unwind_Control_Block _Unwind_Control_Block;
typedef struct _Unwind_Context _Unwind_Context;
typedef _uw _Unwind_EHT_Header;

// ARM size 0x58.
struct _Unwind_Control_Block {
    char exception_class[8];                                                // 0x00
    void (*exception_cleanup)(_Unwind_Reason_Code, _Unwind_Control_Block*); // 0x08
    struct {
        _uw reserved1; // 0x0c: the stop function of a forced unwind, 0 otherwise
        _uw reserved2; // 0x10: the return address of the handler (phase 2)
        _uw reserved3; // 0x14
        _uw reserved4; // 0x18: the stop argument
        _uw reserved5; // 0x1c
    } unwinder_cache;
    struct {
        _uw sp;            // 0x20
        _uw bitpattern[5]; // 0x24: [0] the caught object, [1] the switch value, [2] the lsda, [3] the landing pad
    } barrier_cache;
    struct {
        _uw bitpattern[4]; // 0x38
    } cleanup_cache;
    struct {
        _uw fnstart;               // 0x48
        _Unwind_EHT_Header* ehtp;  // 0x4c
        _uw additional;            // 0x50
        _uw reserved1;             // 0x54
    } pr_cache;
};

typedef _Unwind_Control_Block _Unwind_Exception;

typedef enum { _UVRSC_CORE = 0, _UVRSC_VFP = 1, _UVRSC_FPA = 2, _UVRSC_WMMXD = 3, _UVRSC_WMMXC = 4 } _Unwind_VRS_RegClass;
typedef enum {
    _UVRSD_UINT32 = 0,
    _UVRSD_VFPX = 1,
    _UVRSD_FPAX = 2,
    _UVRSD_UINT64 = 3,
    _UVRSD_FLOAT = 4,
    _UVRSD_DOUBLE = 5
} _Unwind_VRS_DataRepresentation;
typedef enum { _UVRSR_OK = 0, _UVRSR_NOT_IMPLEMENTED = 1, _UVRSR_FAILED = 2 } _Unwind_VRS_Result;

typedef uintptr_t _Unwind_Ptr;
typedef uintptr_t _Unwind_Word;
typedef intptr_t _Unwind_Sword;

// c names in the original; c++ linkage here so nothing clashes with the host runtime.
_Unwind_VRS_Result _Unwind_VRS_Get(_Unwind_Context* context, _Unwind_VRS_RegClass regclass, _uw regno,
    _Unwind_VRS_DataRepresentation representation, void* valuep);
_Unwind_VRS_Result _Unwind_VRS_Set(_Unwind_Context* context, _Unwind_VRS_RegClass regclass, _uw regno,
    _Unwind_VRS_DataRepresentation representation, void* valuep);
_Unwind_Reason_Code _Unwind_RaiseException(_Unwind_Control_Block* ucbp);
_Unwind_Reason_Code _Unwind_Resume_or_Rethrow(_Unwind_Control_Block* ucbp);
void _Unwind_Resume(_Unwind_Control_Block* ucbp);
void _Unwind_Complete(_Unwind_Control_Block* ucbp);
void _Unwind_DeleteException(_Unwind_Exception* exc);
_Unwind_Ptr _Unwind_GetRegionStart(_Unwind_Context* context);
void* _Unwind_GetLanguageSpecificData(_Unwind_Context* context);
_Unwind_Ptr _Unwind_GetDataRelBase(_Unwind_Context* context);
_Unwind_Ptr _Unwind_GetTextRelBase(_Unwind_Context* context);
_Unwind_Reason_Code __gnu_unwind_frame(_Unwind_Control_Block* ucbp, _Unwind_Context* context);

// r12 holds the control block address across a landing pad; r15 is the pc.
static const int UNWIND_POINTER_REG = 12;
static const int UNWIND_STACK_REG = 13;

static inline _Unwind_Word _Unwind_GetGR(_Unwind_Context* context, int regno)
{
    _uw val;
    _Unwind_VRS_Get(context, _UVRSC_CORE, regno, _UVRSD_UINT32, &val);
    return val;
}

static inline void _Unwind_SetGR(_Unwind_Context* context, int regno, _Unwind_Word val)
{
    _uw value = val;
    _Unwind_VRS_Set(context, _UVRSC_CORE, regno, _UVRSD_UINT32, &value);
}

// the thumb bit is masked off.
static inline _Unwind_Ptr _Unwind_GetIP(_Unwind_Context* context)
{
    return _Unwind_GetGR(context, 15) & ~static_cast<_Unwind_Word>(1);
}

static inline _Unwind_Ptr _Unwind_GetIPInfo(_Unwind_Context* context, int* ip_before_insn)
{
    *ip_before_insn = 0;
    return _Unwind_GetIP(context);
}

static inline void _Unwind_SetIP(_Unwind_Context* context, _Unwind_Ptr val)
{
    _Unwind_SetGR(context, 15, val | (_Unwind_GetGR(context, 15) & 1));
}

namespace __cxxabiv1 {

// eh_globals.cc. ARM size 0xc.
struct __cxa_eh_globals {
    struct __cxa_exception* caughtExceptions;        // 0x00
    unsigned int uncaughtExceptions;                 // 0x04
    struct __cxa_exception* propagatingExceptions;   // 0x08
};

// ARM size 0x78.
struct __cxa_exception {
    const type_info* exceptionType;           // 0x00
    void (*exceptionDestructor)(void*);       // 0x04
    unexpected_handler unexpectedHandler;     // 0x08
    terminate_handler terminateHandler;       // 0x0c
    __cxa_exception* nextException;           // 0x10
    int handlerCount;                         // 0x14: negative while rethrown
    __cxa_exception* nextPropagatingException; // 0x18
    int propagationCount;                     // 0x1c
    _Unwind_Exception unwindHeader;           // 0x20
};

// ARM size 0x80: the reference count sits 8 bytes ahead of the header.
struct __cxa_refcounted_exception {
    _Atomic_word referenceCount; // 0x00
    __cxa_exception exc;         // 0x08
};

// ARM size 0x78.
struct __cxa_dependent_exception {
    void* primaryException;                    // 0x00
    void (*__padding)(void*);                  // 0x04
    unexpected_handler unexpectedHandler;      // 0x08
    terminate_handler terminateHandler;        // 0x0c
    __cxa_exception* nextException;            // 0x10
    int handlerCount;                          // 0x14
    __cxa_exception* nextPropagatingException; // 0x18
    int propagationCount;                      // 0x1c
    _Unwind_Exception unwindHeader;            // 0x20
};

enum __cxa_type_match_result { ctm_failed = 0, ctm_succeeded = 1, ctm_succeeded_with_ptr_to_base = 2 };

class __forced_unwind {
public:
    virtual ~__forced_unwind() throw();
    virtual void __pure_dummy() = 0;
};

class __foreign_exception {
public:
    virtual ~__foreign_exception() throw();
    virtual void __pure_dummy() = 0;
};

// typeid(__forced_unwind) and typeid(__foreign_exception).
extern const __class_type_info kForcedUnwindTypeInfo;
extern const __class_type_info kForeignExceptionTypeInfo;

extern terminate_handler __terminate_handler;
extern unexpected_handler __unexpected_handler;

void __terminate(terminate_handler handler) throw();
void __unexpected(unexpected_handler handler);

// c names in the original; c++ linkage here so nothing clashes with the host runtime.
__cxa_eh_globals* __cxa_get_globals() throw();
__cxa_eh_globals* __cxa_get_globals_fast() throw();
void* __cxa_allocate_exception(size_t thrown_size) throw();
void __cxa_free_exception(void* thrown_exception) throw();
__cxa_dependent_exception* __cxa_allocate_dependent_exception() throw();
void __cxa_free_dependent_exception(__cxa_dependent_exception* exception) throw();
void __cxa_throw(void* obj, type_info* tinfo, void (*dest)(void*));
void __cxa_rethrow();
void* __cxa_begin_catch(void* exc_obj_in) throw();
void __cxa_end_catch();
void __cxa_call_unexpected(void* exc_obj_in);
void __cxa_call_terminate(_Unwind_Exception* ue_header) throw();
bool __cxa_begin_cleanup(_Unwind_Exception* ue_header);
_Unwind_Exception* __gnu_end_cleanup();
void __cxa_end_cleanup();
__cxa_type_match_result __cxa_type_match(_Unwind_Exception* ue_header, const type_info* catch_type,
    bool is_reference, void** thrown_ptr_p);
void __cxa_bad_cast();
void __cxa_bad_typeid();
type_info* __cxa_current_exception_type() throw();

static inline __cxa_exception* __get_exception_header_from_obj(void* ptr)
{
    return reinterpret_cast<__cxa_exception*>(ptr) - 1;
}

static inline __cxa_exception* __get_exception_header_from_ue(_Unwind_Exception* exc)
{
    return reinterpret_cast<__cxa_exception*>(exc + 1) - 1;
}

static inline __cxa_refcounted_exception* __get_refcounted_exception_header_from_obj(void* ptr)
{
    return reinterpret_cast<__cxa_refcounted_exception*>(ptr) - 1;
}

static inline __cxa_refcounted_exception* __get_refcounted_exception_header_from_ue(_Unwind_Exception* exc)
{
    return reinterpret_cast<__cxa_refcounted_exception*>(exc + 1) - 1;
}

static inline __cxa_dependent_exception* __get_dependent_exception_from_ue(_Unwind_Exception* exc)
{
    return reinterpret_cast<__cxa_dependent_exception*>(exc + 1) - 1;
}

// "GNUCC++\0" for a primary exception, "GNUCC++\x01" for a dependent one.
static inline bool __is_gxx_exception_class(const char* c)
{
    return c[0] == 'G' && c[1] == 'N' && c[2] == 'U' && c[3] == 'C' && c[4] == 'C' && c[5] == '+' && c[6] == '+' &&
        (c[7] == '\0' || c[7] == '\x01');
}

static inline bool __is_dependent_exception(const char* c)
{
    return c[7] == '\x01';
}

static inline void __GXX_INIT_PRIMARY_EXCEPTION_CLASS(char* c)
{
    c[0] = 'G';
    c[1] = 'N';
    c[2] = 'U';
    c[3] = 'C';
    c[4] = 'C';
    c[5] = '+';
    c[6] = '+';
    c[7] = '\0';
}

static inline bool __is_gxx_forced_unwind_class(const char* c)
{
    return c[0] == 'G' && c[1] == 'N' && c[2] == 'U' && c[3] == 'C' && c[4] == 'F' && c[5] == 'O' && c[6] == 'R' &&
        c[7] == '\0';
}

static inline void* __gxx_caught_object(_Unwind_Exception* eo)
{
    return reinterpret_cast<void*>(eo->barrier_cache.bitpattern[0]);
}

static inline void* __get_object_from_ue(_Unwind_Exception* eo) throw()
{
    return __is_dependent_exception(eo->exception_class) ?
        __get_dependent_exception_from_ue(eo)->primaryException :
        eo + 1;
}

static inline void* __get_object_from_ambiguous_exception(__cxa_exception* p_or_d) throw()
{
    return __get_object_from_ue(&p_or_d->unwindHeader);
}

} // namespace __cxxabiv1

} // namespace zamf_rt
