// libgcc unwind-c.c (arm ehabi): the personality routine for c code built with -fexceptions (cleanups only).
#include "rt_eh.h"

#include <stdlib.h>

namespace zamf_rt {

namespace {

typedef uintptr_t _uleb128_t;

struct lsda_header_info {
    _Unwind_Ptr Start;
    _Unwind_Ptr LPStart;
    const unsigned char* TType;
    const unsigned char* action_table;
    unsigned char ttype_encoding;
    unsigned char call_site_encoding;
};

const unsigned char* read_uleb128(const unsigned char* p, _uleb128_t* val)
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

// 0037cca8: base_of_encoded_value folded into read_encoded_value_with_base (unwind-pe.h).
const unsigned char* read_encoded_value(_Unwind_Context* context, unsigned char encoding, const unsigned char* p,
    _Unwind_Ptr* val)
{
    _Unwind_Ptr base = 0;
    if (encoding != 0xff) {
        switch (encoding & 0x70) {
        case 0x00:
        case 0x10:
        case 0x50:
            base = 0;
            break;
        case 0x20:
            base = _Unwind_GetTextRelBase(context);
            break;
        case 0x30:
            base = _Unwind_GetDataRelBase(context);
            break;
        case 0x40:
            base = _Unwind_GetRegionStart(context);
            break;
        default:
            abort();
        }
    }

    const unsigned char* u = p;
    _Unwind_Ptr result;
    if (encoding == 0x50) {
        uintptr_t a = reinterpret_cast<uintptr_t>(p);
        a = (a + sizeof(uint32_t) - 1) & -sizeof(uint32_t);
        result = *reinterpret_cast<const uint32_t*>(a);
        p = reinterpret_cast<const unsigned char*>(a + sizeof(uint32_t));
    } else {
        switch (encoding & 0x0f) {
        case 0x00:
            result = *reinterpret_cast<const uint32_t*>(u);
            p += 4;
            break;
        case 0x01: {
            _uleb128_t tmp;
            p = read_uleb128(p, &tmp);
            result = tmp;
        } break;
        case 0x09: {
            unsigned int shift = 0;
            unsigned char byte;
            _uleb128_t tmp = 0;
            do {
                byte = *p++;
                tmp |= (static_cast<_uleb128_t>(byte) & 0x7f) << shift;
                shift += 7;
            } while (byte & 0x80);
            if (shift < 8 * sizeof(tmp) && (byte & 0x40) != 0)
                tmp |= -(static_cast<_uleb128_t>(1) << shift);
            result = tmp;
        } break;
        case 0x02:
            result = *reinterpret_cast<const uint16_t*>(u);
            p += 2;
            break;
        case 0x03:
            result = *reinterpret_cast<const uint32_t*>(u);
            p += 4;
            break;
        case 0x04:
            result = static_cast<_Unwind_Ptr>(*reinterpret_cast<const uint64_t*>(u));
            p += 8;
            break;
        case 0x0a:
            result = static_cast<_Unwind_Ptr>(*reinterpret_cast<const int16_t*>(u));
            p += 2;
            break;
        case 0x0b:
            result = static_cast<_Unwind_Ptr>(*reinterpret_cast<const int32_t*>(u));
            p += 4;
            break;
        case 0x0c:
            result = static_cast<_Unwind_Ptr>(*reinterpret_cast<const int64_t*>(u));
            p += 8;
            break;
        default:
            abort();
        }
        if (result != 0) {
            result += ((encoding & 0x70) == 0x10 ? reinterpret_cast<_Unwind_Ptr>(u) : base);
            if (encoding & 0x80)
                result = *reinterpret_cast<const _Unwind_Ptr*>(result);
        }
    }
    *val = result;
    return p;
}

const unsigned char* parse_lsda_header(_Unwind_Context* context, const unsigned char* p, lsda_header_info* info)
{
    _uleb128_t tmp;
    unsigned char lpstart_encoding;

    info->Start = (context ? _Unwind_GetRegionStart(context) : 0);

    lpstart_encoding = *p++;
    if (lpstart_encoding != 0xff)
        p = read_encoded_value(context, lpstart_encoding, p, &info->LPStart);
    else
        info->LPStart = info->Start;

    info->ttype_encoding = *p++;
    if (info->ttype_encoding != 0xff) {
        p = read_uleb128(p, &tmp);
        info->TType = p + tmp;
    } else {
        info->TType = nullptr;
    }

    info->call_site_encoding = *p++;
    p = read_uleb128(p, &tmp);
    info->action_table = p + tmp;
    return p;
}

} // namespace

// 0037ce94: only the cleanup phase does anything; the landing pad gets the control block in r0 and 0 in r1.
_Unwind_Reason_Code __gcc_personality_v0(_Unwind_State state, _Unwind_Exception* ue_header,
    _Unwind_Context* context)
{
    lsda_header_info info;
    const unsigned char* language_specific_data;
    const unsigned char* p;
    _Unwind_Ptr landing_pad, ip;
    int ip_before_insn = 0;

    if ((state & _US_ACTION_MASK) != _US_UNWIND_FRAME_STARTING)
        goto continue_unwinding;

    // r12 points at the control block, which caches the function and lsda pointers.
    ip = reinterpret_cast<_Unwind_Ptr>(ue_header);
    _Unwind_SetGR(context, 12, ip);

    language_specific_data = static_cast<const unsigned char*>(_Unwind_GetLanguageSpecificData(context));
    if (!language_specific_data)
        goto continue_unwinding;

    p = parse_lsda_header(context, language_specific_data, &info);
    ip = _Unwind_GetIPInfo(context, &ip_before_insn);
    if (!ip_before_insn)
        --ip;
    landing_pad = 0;

    while (p < info.action_table) {
        _Unwind_Ptr cs_start, cs_len, cs_lp;
        _uleb128_t cs_action;

        p = read_encoded_value(nullptr, info.call_site_encoding, p, &cs_start);
        p = read_encoded_value(nullptr, info.call_site_encoding, p, &cs_len);
        p = read_encoded_value(nullptr, info.call_site_encoding, p, &cs_lp);
        p = read_uleb128(p, &cs_action);

        if (ip < info.Start + cs_start) {
            p = info.action_table;
        } else if (ip < info.Start + cs_start + cs_len) {
            if (cs_lp)
                landing_pad = info.LPStart + cs_lp;
            break;
        }
    }

    if (landing_pad == 0)
        goto continue_unwinding;

    _Unwind_SetGR(context, 0, reinterpret_cast<_Unwind_Ptr>(ue_header));
    _Unwind_SetGR(context, 1, 0);
    _Unwind_SetIP(context, landing_pad);
    return _URC_INSTALL_CONTEXT;

continue_unwinding:
    if (__gnu_unwind_frame(ue_header, context) != _URC_OK)
        return _URC_FAILURE;
    return _URC_CONTINUE_UNWIND;
}

} // namespace zamf_rt
