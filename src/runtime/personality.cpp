// libsupc++ eh_personality.cc (gcc 4.6, arm ehabi) with the unwind-pe.h readers it uses, and eh_call.cc's arm
// __cxa_call_unexpected.
#include "rt_eh.h"
#include "rt_exception.h"

#include <stdlib.h>
#include <string.h>

namespace zamf_rt {

namespace __cxxabiv1 {

// dwarf pointer encodings.
static const unsigned char DW_EH_PE_absptr = 0x00;
static const unsigned char DW_EH_PE_omit = 0xff;
static const unsigned char DW_EH_PE_uleb128 = 0x01;
static const unsigned char DW_EH_PE_udata2 = 0x02;
static const unsigned char DW_EH_PE_udata4 = 0x03;
static const unsigned char DW_EH_PE_udata8 = 0x04;
static const unsigned char DW_EH_PE_sleb128 = 0x09;
static const unsigned char DW_EH_PE_sdata2 = 0x0a;
static const unsigned char DW_EH_PE_sdata4 = 0x0b;
static const unsigned char DW_EH_PE_sdata8 = 0x0c;
static const unsigned char DW_EH_PE_pcrel = 0x10;
static const unsigned char DW_EH_PE_textrel = 0x20;
static const unsigned char DW_EH_PE_datarel = 0x30;
static const unsigned char DW_EH_PE_funcrel = 0x40;
static const unsigned char DW_EH_PE_aligned = 0x50;
static const unsigned char DW_EH_PE_indirect = 0x80;

typedef uintptr_t _uleb128_t;
typedef intptr_t _sleb128_t;

// the arm tables hold 32 bit words.
typedef uint32_t _uw32;

static const unsigned char* read_uleb128(const unsigned char* p, _uleb128_t* val)
{
    unsigned int shift = 0;
    unsigned char byte;
    _uleb128_t result = 0;
    do {
        byte = *p++;
        result |= (static_cast<_uleb128_t>(byte) & 0x7f) << shift;
        shift += 7;
    } while (byte & 0x80);
    *val = result;
    return p;
}

// 0036db28
static const unsigned char* read_sleb128(const unsigned char* p, _sleb128_t* val)
{
    unsigned int shift = 0;
    unsigned char byte;
    _uleb128_t result = 0;
    do {
        byte = *p++;
        result |= (static_cast<_uleb128_t>(byte) & 0x7f) << shift;
        shift += 7;
    } while (byte & 0x80);
    // sign extend a negative value
    if (shift < 8 * sizeof(result) && (byte & 0x40) != 0)
        result |= -(static_cast<_uleb128_t>(1) << shift);
    *val = static_cast<_sleb128_t>(result);
    return p;
}

// 0036db74
static const unsigned char* read_encoded_value_with_base(unsigned char encoding, _Unwind_Ptr base,
    const unsigned char* p, _Unwind_Ptr* val)
{
    const unsigned char* u = p;
    _Unwind_Ptr result;

    if (encoding == DW_EH_PE_aligned) {
        uintptr_t a = reinterpret_cast<uintptr_t>(p);
        a = (a + sizeof(_uw32) - 1) & -sizeof(_uw32);
        result = *reinterpret_cast<const _uw32*>(a);
        p = reinterpret_cast<const unsigned char*>(a + sizeof(_uw32));
    } else {
        switch (encoding & 0x0f) {
        case DW_EH_PE_absptr:
            result = *reinterpret_cast<const _uw32*>(u);
            p += sizeof(_uw32);
            break;
        case DW_EH_PE_uleb128: {
            _uleb128_t tmp;
            p = read_uleb128(p, &tmp);
            result = static_cast<_Unwind_Ptr>(tmp);
        } break;
        case DW_EH_PE_sleb128: {
            _sleb128_t tmp;
            p = read_sleb128(p, &tmp);
            result = static_cast<_Unwind_Ptr>(tmp);
        } break;
        case DW_EH_PE_udata2:
            result = *reinterpret_cast<const uint16_t*>(u);
            p += 2;
            break;
        case DW_EH_PE_udata4:
            result = *reinterpret_cast<const uint32_t*>(u);
            p += 4;
            break;
        case DW_EH_PE_udata8:
            result = static_cast<_Unwind_Ptr>(*reinterpret_cast<const uint64_t*>(u));
            p += 8;
            break;
        case DW_EH_PE_sdata2:
            result = static_cast<_Unwind_Ptr>(*reinterpret_cast<const int16_t*>(u));
            p += 2;
            break;
        case DW_EH_PE_sdata4:
            result = static_cast<_Unwind_Ptr>(*reinterpret_cast<const int32_t*>(u));
            p += 4;
            break;
        case DW_EH_PE_sdata8:
            result = static_cast<_Unwind_Ptr>(*reinterpret_cast<const int64_t*>(u));
            p += 8;
            break;
        default:
            abort();
        }
        if (result != 0) {
            result += ((encoding & 0x70) == DW_EH_PE_pcrel ? reinterpret_cast<_Unwind_Ptr>(u) : base);
            if (encoding & DW_EH_PE_indirect)
                result = *reinterpret_cast<const _Unwind_Ptr*>(result);
        }
    }
    *val = result;
    return p;
}

// 0036dcd0
static _Unwind_Ptr base_of_encoded_value(unsigned char encoding, _Unwind_Context* context)
{
    if (encoding == DW_EH_PE_omit)
        return 0;
    switch (encoding & 0x70) {
    case DW_EH_PE_absptr:
    case DW_EH_PE_pcrel:
    case DW_EH_PE_aligned:
        return 0;
    case DW_EH_PE_textrel:
        return _Unwind_GetTextRelBase(context);
    case DW_EH_PE_datarel:
        return _Unwind_GetDataRelBase(context);
    case DW_EH_PE_funcrel:
        return _Unwind_GetRegionStart(context);
    }
    abort();
}

static const unsigned char* read_encoded_value(_Unwind_Context* context, unsigned char encoding,
    const unsigned char* p, _Unwind_Ptr* val)
{
    return read_encoded_value_with_base(encoding, base_of_encoded_value(encoding, context), p, val);
}

struct lsda_header_info {
    _Unwind_Ptr Start;                 // 0x00
    _Unwind_Ptr LPStart;               // 0x04
    _Unwind_Ptr ttype_base;            // 0x08
    const unsigned char* TType;        // 0x0c
    const unsigned char* action_table; // 0x10
    unsigned char ttype_encoding;      // 0x14
    unsigned char call_site_encoding;  // 0x15
};

// 0036dd48
static const unsigned char* parse_lsda_header(_Unwind_Context* context, const unsigned char* p,
    lsda_header_info* info)
{
    _uleb128_t tmp;
    unsigned char lpstart_encoding;

    info->Start = (context ? _Unwind_GetRegionStart(context) : 0);

    // the base landing pad offsets are relative to
    lpstart_encoding = *p++;
    if (lpstart_encoding != DW_EH_PE_omit)
        p = read_encoded_value(context, lpstart_encoding, p, &info->LPStart);
    else
        info->LPStart = info->Start;

    // the handler and exception spec type data
    info->ttype_encoding = *p++;
    if (info->ttype_encoding != DW_EH_PE_omit) {
        p = read_uleb128(p, &tmp);
        info->TType = p + tmp;
    } else {
        info->TType = nullptr;
    }

    // the call site table; the action table follows it
    info->call_site_encoding = *p++;
    p = read_uleb128(p, &tmp);
    info->action_table = p + tmp;
    return p;
}

// target2 is got relative on arm linux: the word holds the offset to a got slot holding the address.
static _Unwind_Ptr _Unwind_decode_target2(_Unwind_Ptr ptr)
{
    _Unwind_Ptr tmp = static_cast<_Unwind_Ptr>(*reinterpret_cast<const int32_t*>(ptr));
    if (!tmp)
        return 0;
    tmp += ptr;
    tmp = *reinterpret_cast<const _Unwind_Ptr*>(tmp);
    return tmp;
}

static const type_info* get_ttype_entry(lsda_header_info* info, _uleb128_t i)
{
    _Unwind_Ptr ptr = reinterpret_cast<_Unwind_Ptr>(info->TType - (i * 4));
    ptr = _Unwind_decode_target2(ptr);
    return reinterpret_cast<const type_info*>(ptr);
}

static bool get_adjusted_ptr(const type_info* catch_type, _Unwind_Control_Block* throw_type, void** thrown_ptr_p)
{
    return __cxa_type_match(throw_type, catch_type, false, thrown_ptr_p) != ctm_failed;
}

// true when the exception matches one of the filter's types.
static bool check_exception_spec(lsda_header_info* info, _Unwind_Control_Block* throw_type, void* thrown_ptr,
    _sleb128_t filter_value)
{
    const _uw32* e = reinterpret_cast<const _uw32*>(info->TType) - filter_value - 1;
    while (1) {
        const type_info* catch_type;
        _Unwind_Ptr tmp = *e;
        if (tmp == 0)
            return false;
        tmp = _Unwind_decode_target2(reinterpret_cast<_Unwind_Ptr>(e));
        catch_type = reinterpret_cast<const type_info*>(tmp);
        if (get_adjusted_ptr(catch_type, throw_type, &thrown_ptr))
            return true;
        e++;
    }
}

// throw() has an empty list.
static bool empty_exception_spec(lsda_header_info* info, _sleb128_t filter_value)
{
    const _uw32* e = reinterpret_cast<const _uw32*>(info->TType) - filter_value - 1;
    return *e == 0;
}

static inline void save_caught_exception(_Unwind_Exception* ue_header, _Unwind_Context* context, void* thrown_ptr,
    int handler_switch_value, const unsigned char* language_specific_data, _Unwind_Ptr landing_pad)
{
    ue_header->barrier_cache.sp = _Unwind_GetGR(context, UNWIND_STACK_REG);
    ue_header->barrier_cache.bitpattern[0] = reinterpret_cast<_uw>(thrown_ptr);
    ue_header->barrier_cache.bitpattern[1] = static_cast<_uw>(handler_switch_value);
    ue_header->barrier_cache.bitpattern[2] = reinterpret_cast<_uw>(language_specific_data);
    ue_header->barrier_cache.bitpattern[3] = static_cast<_uw>(landing_pad);
}

static inline void restore_caught_exception(_Unwind_Exception* ue_header, int& handler_switch_value,
    const unsigned char*& language_specific_data, _Unwind_Ptr& landing_pad)
{
    handler_switch_value = static_cast<int>(ue_header->barrier_cache.bitpattern[1]);
    language_specific_data = reinterpret_cast<const unsigned char*>(ue_header->barrier_cache.bitpattern[2]);
    landing_pad = static_cast<_Unwind_Ptr>(ue_header->barrier_cache.bitpattern[3]);
}

static inline _Unwind_Reason_Code continue_unwinding(_Unwind_Exception* ue_header, _Unwind_Context* context)
{
    if (__gnu_unwind_frame(ue_header, context) != _URC_OK)
        return _URC_FAILURE;
    return _URC_CONTINUE_UNWIND;
}

typedef int _Unwind_Action;
static const _Unwind_Action _UA_SEARCH_PHASE = 1;
static const _Unwind_Action _UA_CLEANUP_PHASE = 2;
static const _Unwind_Action _UA_HANDLER_FRAME = 4;
static const _Unwind_Action _UA_FORCE_UNWIND = 8;

// 0036de20
_Unwind_Reason_Code __gxx_personality_v0(_Unwind_State state, _Unwind_Exception* ue_header,
    _Unwind_Context* context)
{
    enum found_handler_type { found_nothing, found_terminate, found_cleanup, found_handler } found_type;

    lsda_header_info info;
    const unsigned char* language_specific_data;
    const unsigned char* action_record;
    const unsigned char* p;
    _Unwind_Ptr landing_pad, ip;
    int handler_switch_value;
    void* thrown_ptr = nullptr;
    bool foreign_exception;
    int ip_before_insn = 0;
    _Unwind_Action actions;

    switch (state & _US_ACTION_MASK) {
    case _US_VIRTUAL_UNWIND_FRAME:
        actions = _UA_SEARCH_PHASE;
        break;
    case _US_UNWIND_FRAME_STARTING:
        actions = _UA_CLEANUP_PHASE;
        if (!(state & _US_FORCE_UNWIND) && ue_header->barrier_cache.sp == _Unwind_GetGR(context, UNWIND_STACK_REG))
            actions |= _UA_HANDLER_FRAME;
        break;
    case _US_UNWIND_FRAME_RESUME:
        return continue_unwinding(ue_header, context);
    default:
        abort();
    }
    actions |= state & _US_FORCE_UNWIND;

    // the runtime of the exception is not known here; the abi routines hide it.
    foreign_exception = false;

    // the control block stands in for the context's function and lsda pointers: r12 points at it.
    ip = reinterpret_cast<_Unwind_Ptr>(ue_header);
    _Unwind_SetGR(context, UNWIND_POINTER_REG, ip);

    // phase 2 at the handler frame found in phase 1.
    if (actions == (_UA_CLEANUP_PHASE | _UA_HANDLER_FRAME) && !foreign_exception) {
        restore_caught_exception(ue_header, handler_switch_value, language_specific_data, landing_pad);
        found_type = (landing_pad == 0 ? found_terminate : found_handler);
        goto install_context;
    }

    language_specific_data = static_cast<const unsigned char*>(_Unwind_GetLanguageSpecificData(context));

    // no lsda: no handlers or cleanups.
    if (!language_specific_data)
        return continue_unwinding(ue_header, context);

    p = parse_lsda_header(context, language_specific_data, &info);
    info.ttype_base = base_of_encoded_value(info.ttype_encoding, context);
    ip = _Unwind_GetIPInfo(context, &ip_before_insn);
    if (!ip_before_insn)
        --ip;
    landing_pad = 0;
    action_record = nullptr;
    handler_switch_value = 0;

    // the call site holding ip
    while (p < info.action_table) {
        _Unwind_Ptr cs_start, cs_len, cs_lp;
        _uleb128_t cs_action;

        // call site encodings are absolute displacements
        p = read_encoded_value(nullptr, info.call_site_encoding, p, &cs_start);
        p = read_encoded_value(nullptr, info.call_site_encoding, p, &cs_len);
        p = read_encoded_value(nullptr, info.call_site_encoding, p, &cs_lp);
        p = read_uleb128(p, &cs_action);

        // sorted: past ip means not present
        if (ip < info.Start + cs_start) {
            p = info.action_table;
        } else if (ip < info.Start + cs_start + cs_len) {
            if (cs_lp)
                landing_pad = info.LPStart + cs_lp;
            if (cs_action)
                action_record = info.action_table + cs_action - 1;
            goto found_something;
        }
    }

    // not in the table: a throw where the compiler expected none.
    found_type = found_terminate;
    goto do_something;

found_something:
    if (landing_pad == 0) {
        found_type = found_nothing;
    } else if (action_record == nullptr) {
        // only cleanups, with a zero switch value
        found_type = found_cleanup;
    } else {
        // a catch handler or an exception specification
        _sleb128_t ar_filter, ar_disp;
        const type_info* catch_type;
        _Unwind_Control_Block* throw_type;
        bool saw_cleanup = false;
        bool saw_handler = false;

        throw_type = ue_header;
        if (actions & _UA_FORCE_UNWIND)
            memcpy(ue_header->exception_class, "GNUCFOR", 8);
        else if (!foreign_exception)
            thrown_ptr = __get_object_from_ue(ue_header);

        while (1) {
            p = action_record;
            p = read_sleb128(p, &ar_filter);
            read_sleb128(p, &ar_disp);

            if (ar_filter == 0) {
                saw_cleanup = true;
            } else if (ar_filter > 0) {
                // a handler; a null type catches everything, foreign exceptions too
                catch_type = get_ttype_entry(&info, ar_filter);
                if (!catch_type || (throw_type && get_adjusted_ptr(catch_type, throw_type, &thrown_ptr))) {
                    saw_handler = true;
                    break;
                }
            } else {
                // an exception specification; foreign and forced unwinds only pass a non empty one
                if ((throw_type && !(actions & _UA_FORCE_UNWIND) && !foreign_exception) ?
                        !check_exception_spec(&info, throw_type, thrown_ptr, ar_filter) :
                        empty_exception_spec(&info, ar_filter)) {
                    saw_handler = true;
                    break;
                }
            }

            if (ar_disp == 0)
                break;
            action_record = p + ar_disp;
        }

        if (saw_handler) {
            handler_switch_value = static_cast<int>(ar_filter);
            found_type = found_handler;
        } else {
            found_type = (saw_cleanup ? found_cleanup : found_nothing);
        }
    }

do_something:
    if (found_type == found_nothing)
        return continue_unwinding(ue_header, context);

    if (actions & _UA_SEARCH_PHASE) {
        if (found_type == found_cleanup)
            return continue_unwinding(ue_header, context);

        // phase 1 data for phase 2
        if (!foreign_exception)
            save_caught_exception(ue_header, context, thrown_ptr, handler_switch_value, language_specific_data,
                landing_pad);
        return _URC_HANDLER_FOUND;
    }

install_context:
    // the cxa routines need a __cxa_exception, so forced unwinds and foreign exceptions go straight to the handlers.
    if ((actions & _UA_FORCE_UNWIND) || foreign_exception) {
        if (found_type == found_terminate)
            zamf_rt::terminate();
        else if (handler_switch_value < 0) {
            try {
                zamf_rt::unexpected();
            } catch (...) {
                zamf_rt::terminate();
            }
        }
    } else {
        if (found_type == found_terminate)
            __cxa_call_terminate(ue_header);

        // the spec list for __cxa_call_unexpected, which has no context: count, base, stride and head.
        if (handler_switch_value < 0) {
            parse_lsda_header(context, language_specific_data, &info);
            const _uw32* e = reinterpret_cast<const _uw32*>(info.TType) - handler_switch_value - 1;
            _Unwind_Word n = 0;
            while (e[n] != 0)
                n++;
            ue_header->barrier_cache.bitpattern[1] = n;
            ue_header->barrier_cache.bitpattern[2] = 0;
            ue_header->barrier_cache.bitpattern[3] = 4;
            ue_header->barrier_cache.bitpattern[4] = reinterpret_cast<_Unwind_Word>(e);
        }
    }

    _Unwind_SetGR(context, 0, reinterpret_cast<_Unwind_Word>(ue_header));
    _Unwind_SetGR(context, 1, static_cast<_Unwind_Word>(handler_switch_value));
    _Unwind_SetIP(context, landing_pad);
    if (found_type == found_cleanup)
        __cxa_begin_cleanup(ue_header);
    return _URC_INSTALL_CONTEXT;
}

// eh_call.cc

// typeid(std::exception) and typeid(std::bad_exception).
static const __class_type_info kExceptionTypeInfo("St9exception");
static const __si_class_type_info kBadExceptionTypeInfo("St13bad_exception", &kExceptionTypeInfo);

// 0036d550: an exception specification was violated. the spec list was left in the control block by the
// personality routine; a new exception from the unexpected handler passes when the list allows it.
void __cxa_call_unexpected(void* exc_obj_in)
{
    _Unwind_Exception* exc_obj = static_cast<_Unwind_Exception*>(exc_obj_in);
    int rtti_count = 0;
    _Unwind_Word rtti_stride = 0;
    _uw32* rtti_list = nullptr;
    bool foreign_exception;
    unexpected_handler unexpectedHandler = nullptr;
    terminate_handler terminateHandler = nullptr;
    __cxa_exception* xh;

    if (__is_gxx_exception_class(exc_obj->exception_class)) {
        // __cxa_begin_catch may clobber these
        xh = __get_exception_header_from_ue(exc_obj);
        unexpectedHandler = xh->unexpectedHandler;
        terminateHandler = xh->terminateHandler;
        rtti_count = static_cast<int>(exc_obj->barrier_cache.bitpattern[1]);
        rtti_stride = exc_obj->barrier_cache.bitpattern[3];
        rtti_list = reinterpret_cast<_uw32*>(exc_obj->barrier_cache.bitpattern[4]);
        foreign_exception = false;
    } else {
        foreign_exception = true;
    }

    __cxa_begin_catch(exc_obj);

    // leaving by a new exception still ends this catch.
    struct end_catch_protect {
        end_catch_protect() {}
        ~end_catch_protect() { __cxa_end_catch(); }
    } end_catch_protect_obj;

    try {
        if (foreign_exception)
            zamf_rt::unexpected();
        else
            __unexpected(unexpectedHandler);
    } catch (...) {
        if (foreign_exception)
            zamf_rt::terminate();

        __cxa_eh_globals* globals = __cxa_get_globals_fast();
        __cxa_exception* new_xh = globals->caughtExceptions;
        void* new_ptr = __get_object_from_ambiguous_exception(new_xh);
        const type_info* catch_type;
        int n;
        bool bad_exception_allowed = false;
        const type_info& bad_exc = kBadExceptionTypeInfo;

        for (n = 0; n < rtti_count; n++) {
            _Unwind_Ptr offset = reinterpret_cast<_Unwind_Ptr>(&rtti_list[n * (rtti_stride >> 2)]);
            offset = _Unwind_decode_target2(offset);
            catch_type = reinterpret_cast<const type_info*>(offset);

            if (__cxa_type_match(&new_xh->unwindHeader, catch_type, false, &new_ptr) != ctm_failed)
                throw;

            if (catch_type->__do_catch(&bad_exc, nullptr, 1))
                bad_exception_allowed = true;
        }

        if (bad_exception_allowed)
            throw bad_exception();

        __terminate(terminateHandler);
    }
}

} // namespace __cxxabiv1

} // namespace zamf_rt
