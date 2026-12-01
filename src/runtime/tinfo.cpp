// libsupc++ type_info classes (tinfo.cc, tinfo2.cc, class_type_info.cc, si_class_type_info.cc,
// vmi_class_type_info.cc, pbase_type_info.cc, pointer_type_info.cc, fundamental_type_info.cc, dyncast.cc).
#include "rt_tinfo.h"

#include <cstring>
#include <typeinfo>

namespace zamf_rt {

namespace __cxxabiv1 {

// the gcc tinfo.h helpers.
static inline bool contained_p(__class_type_info::__sub_kind access_path)
{
    return access_path >= __class_type_info::__contained_mask;
}

static inline bool public_p(__class_type_info::__sub_kind access_path)
{
    return access_path & __class_type_info::__contained_public_mask;
}

static inline bool virtual_p(__class_type_info::__sub_kind access_path)
{
    return access_path & __class_type_info::__contained_virtual_mask;
}

static inline bool contained_public_p(__class_type_info::__sub_kind access_path)
{
    return (access_path & __class_type_info::__contained_public) == __class_type_info::__contained_public;
}

static inline bool contained_nonvirtual_p(__class_type_info::__sub_kind access_path)
{
    return (access_path & (__class_type_info::__contained_mask | __class_type_info::__contained_virtual_mask)) ==
        __class_type_info::__contained_mask;
}

template <typename T> static inline const T* adjust_pointer(const void* base, ptrdiff_t offset)
{
    return reinterpret_cast<const T*>(reinterpret_cast<const char*>(base) + offset);
}

// a virtual base's offset is read from the object's vtable.
static inline const void* convert_to_base(const void* addr, bool is_virtual, ptrdiff_t offset)
{
    if (is_virtual) {
        const void* vtable = *static_cast<const void* const*>(addr);
        offset = *adjust_pointer<ptrdiff_t>(vtable, offset);
    }
    return adjust_pointer<void>(addr, offset);
}

// the base type marker for a non virtual path (sizeof(__class_type_info) on arm: 8).
static const __class_type_info* const nonvirtual_base_type =
    reinterpret_cast<const __class_type_info*>(static_cast<uintptr_t>(sizeof(__class_type_info)));

} // namespace __cxxabiv1

using namespace __cxxabiv1;

// 0036ef68 (complete), 0036ef98 (deleting)
type_info::~type_info()
{
}

// 0036efc0: names starting with '*' are local to their object and never equal another object's.
bool type_info::operator==(const type_info& arg) const
{
    if (&arg == this)
        return true;
    const char* a = __name;
    if (a[0] == '*') {
        if (a[1] == '*')
            return false;
        a++;
    }
    const char* b = arg.__name;
    if (b[0] == '*')
        b++;
    return strcmp(a, b) == 0;
}

// not in the counted binary (inlined where used).
bool type_info::before(const type_info& arg) const
{
    return strcmp(name(), arg.name()) < 0;
}

// 0036ef80
bool type_info::__is_pointer_p() const
{
    return false;
}

// 0036ef88
bool type_info::__is_function_p() const
{
    return false;
}

// 0036f01c
bool type_info::__do_catch(const type_info* thr_type, void**, unsigned) const
{
    return *this == *thr_type;
}

// 0036ef90
bool type_info::__do_upcast(const __class_type_info*, void**) const
{
    return false;
}

namespace __cxxabiv1 {

const __fundamental_type_info kVoidTypeInfo("v");

// 0036e628 (complete), 0036e650 (deleting)
__fundamental_type_info::~__fundamental_type_info()
{
}

// 00373bac (complete), 00373bd4 (deleting)
__pbase_type_info::~__pbase_type_info()
{
}

// 00373bf0: pointers of the same kind, with no qualifier the catch lacks; const is needed at every outer level.
bool __pbase_type_info::__do_catch(const type_info* thr_type, void** thr_obj, unsigned outer) const
{
    if (*this == *thr_type)
        return true;
    if (typeid(*this) != typeid(*thr_type))
        return false;
    if (!(outer & 1))
        return false;
    const __pbase_type_info* thrown_type = static_cast<const __pbase_type_info*>(thr_type);
    if (thrown_type->__flags & ~__flags)
        return false;
    if (!(__flags & __const_mask))
        outer &= ~1;
    return __pointer_catch(thrown_type, thr_obj, outer);
}

// 00373b8c
bool __pbase_type_info::__pointer_catch(const __pbase_type_info* thrown_type, void** thr_obj, unsigned outer) const
{
    return __pointee->__do_catch(thrown_type->__pointee, thr_obj, outer + 2);
}

// 0036ecc4 (complete), 0036ecec (deleting)
__pointer_type_info::~__pointer_type_info()
{
}

// 0036ecbc
bool __pointer_type_info::__is_pointer_p() const
{
    return true;
}

// 0036ed08: void* catches any object pointer, not a function pointer.
bool __pointer_type_info::__pointer_catch(const __pbase_type_info* thrown_type, void** thr_obj, unsigned outer) const
{
    if (outer < 2 && *__pointee == kVoidTypeInfo)
        return !thrown_type->__pointee->__is_function_p();
    return __pbase_type_info::__pointer_catch(thrown_type, thr_obj, outer);
}

// 0036ca98 (complete), 0036cac0 (deleting)
__class_type_info::~__class_type_info()
{
}

// 0036cb48
bool __class_type_info::__do_catch(const type_info* thr_type, void** thr_obj, unsigned outer) const
{
    if (*this == *thr_type)
        return true;
    if (outer >= 4)
        return false;
    return thr_type->__do_upcast(this, thr_obj);
}

// 0036c9f4
bool __class_type_info::__do_upcast(const __class_type_info* dst_type, void** obj_ptr) const
{
    __upcast_result result(__vmi_class_type_info::__flags_unknown_mask);
    __do_upcast(dst_type, *obj_ptr, result);
    if (!contained_public_p(result.part2dst))
        return false;
    *obj_ptr = const_cast<void*>(result.dst_ptr);
    return true;
}

// inline in tinfo.h.
__class_type_info::__sub_kind __class_type_info::__find_public_src(ptrdiff_t src2dst, const void* obj_ptr,
    const __class_type_info* src_type, const void* src_ptr) const
{
    if (src2dst >= 0)
        return adjust_pointer<void>(obj_ptr, src2dst) == src_ptr ? __contained_public : __not_contained;
    if (src2dst == -2)
        return __not_contained;
    return __do_find_public_src(src2dst, obj_ptr, src_type, src_ptr);
}

// 0036ca50
__class_type_info::__sub_kind __class_type_info::__do_find_public_src(ptrdiff_t, const void* obj_ptr,
    const __class_type_info*, const void* src_ptr) const
{
    if (src_ptr == obj_ptr)
        return __contained_public;
    return __not_contained;
}

// 0036cadc
bool __class_type_info::__do_dyncast(ptrdiff_t, __sub_kind access_path, const __class_type_info* dst_type,
    const void* obj_ptr, const __class_type_info* src_type, const void* src_ptr, __dyncast_result& result) const
{
    if (obj_ptr == src_ptr && *this == *src_type) {
        result.whole2src = access_path;
        return false;
    }
    if (*this == *dst_type) {
        result.dst_ptr = obj_ptr;
        result.whole2dst = access_path;
        result.dst2src = __not_contained;
        return false;
    }
    return false;
}

// 0036ca64
bool __class_type_info::__do_upcast(const __class_type_info* dst, const void* obj, __upcast_result& result) const
{
    if (*this == *dst) {
        result.dst_ptr = obj;
        result.part2dst = __contained_public;
        result.base_type = nonvirtual_base_type;
        return true;
    }
    return false;
}

// 0036eda8 (complete), 0036edd0 (deleting)
__si_class_type_info::~__si_class_type_info()
{
}

// 0036ef04
__class_type_info::__sub_kind __si_class_type_info::__do_find_public_src(ptrdiff_t src2dst, const void* obj_ptr,
    const __class_type_info* src_type, const void* src_ptr) const
{
    if (src_ptr == obj_ptr && *this == *src_type)
        return __contained_public;
    return __base_type->__do_find_public_src(src2dst, obj_ptr, src_type, src_ptr);
}

// 0036ee34
bool __si_class_type_info::__do_dyncast(ptrdiff_t src2dst, __sub_kind access_path, const __class_type_info* dst_type,
    const void* obj_ptr, const __class_type_info* src_type, const void* src_ptr, __dyncast_result& result) const
{
    if (*this == *dst_type) {
        result.dst_ptr = obj_ptr;
        result.whole2dst = access_path;
        if (src2dst >= 0)
            result.dst2src = adjust_pointer<void>(obj_ptr, src2dst) == src_ptr ? __contained_public : __not_contained;
        else if (src2dst == -2)
            result.dst2src = __not_contained;
        return false;
    }
    if (obj_ptr == src_ptr && *this == *src_type) {
        result.whole2src = access_path;
        return false;
    }
    return __base_type->__do_dyncast(src2dst, access_path, dst_type, obj_ptr, src_type, src_ptr, result);
}

// 0036edec
bool __si_class_type_info::__do_upcast(const __class_type_info* dst, const void* obj_ptr,
    __upcast_result& result) const
{
    if (__class_type_info::__do_upcast(dst, obj_ptr, result))
        return true;
    return __base_type->__do_upcast(dst, obj_ptr, result);
}

// 0036f020 (complete), 0036f048 (deleting)
__vmi_class_type_info::~__vmi_class_type_info()
{
}

// 0036f064
__class_type_info::__sub_kind __vmi_class_type_info::__do_find_public_src(ptrdiff_t src2dst, const void* obj_ptr,
    const __class_type_info* src_type, const void* src_ptr) const
{
    if (obj_ptr == src_ptr && *this == *src_type)
        return __contained_public;
    for (size_t i = __base_count; i--;) {
        if (!__base_info[i].__is_public_p())
            continue;
        const void* base = obj_ptr;
        ptrdiff_t offset = __base_info[i].__offset();
        bool is_virtual = __base_info[i].__is_virtual_p();
        if (is_virtual) {
            if (src2dst == -3)
                continue;
        }
        base = convert_to_base(base, is_virtual, offset);
        __sub_kind base_kind = __base_info[i].__base_type->__do_find_public_src(src2dst, base, src_type, src_ptr);
        if (contained_p(base_kind)) {
            if (is_virtual)
                base_kind = __sub_kind(base_kind | __contained_virtual_mask);
            return base_kind;
        }
    }
    return __not_contained;
}

// 0036f33c
bool __vmi_class_type_info::__do_dyncast(ptrdiff_t src2dst, __sub_kind access_path,
    const __class_type_info* dst_type, const void* obj_ptr, const __class_type_info* src_type, const void* src_ptr,
    __dyncast_result& result) const
{
    if (result.whole_details & __flags_unknown_mask)
        result.whole_details = __flags;

    if (obj_ptr == src_ptr && *this == *src_type) {
        result.whole2src = access_path;
        return false;
    }
    if (*this == *dst_type) {
        result.dst_ptr = obj_ptr;
        result.whole2dst = access_path;
        if (src2dst >= 0)
            result.dst2src = adjust_pointer<void>(obj_ptr, src2dst) == src_ptr ? __contained_public : __not_contained;
        else if (src2dst == -2)
            result.dst2src = __not_contained;
        return false;
    }

    bool result_ambig = false;
    for (size_t i = __base_count; i--;) {
        __dyncast_result result2(result.whole_details);
        const void* base = obj_ptr;
        __sub_kind base_access = access_path;
        ptrdiff_t offset = __base_info[i].__offset();
        bool is_virtual = __base_info[i].__is_virtual_p();

        if (is_virtual)
            base_access = __sub_kind(base_access | __contained_virtual_mask);
        base = convert_to_base(base, is_virtual, offset);

        if (!__base_info[i].__is_public_p()) {
            if (src2dst == -2 && !(result.whole_details & (__non_diamond_repeat_mask | __diamond_shaped_mask)))
                continue;
            base_access = __sub_kind(base_access & ~__contained_public_mask);
        }

        bool result2_ambig = __base_info[i].__base_type->__do_dyncast(src2dst, base_access, dst_type, base,
            src_type, src_ptr, result2);
        result.whole2src = __sub_kind(result.whole2src | result2.whole2src);
        if (result2.dst2src == __contained_public || result2.dst2src == __contained_ambig) {
            result.dst_ptr = result2.dst_ptr;
            result.whole2dst = result2.whole2dst;
            result.dst2src = result2.dst2src;
            return result2_ambig;
        }

        if (!result_ambig && !result.dst_ptr) {
            result.dst_ptr = result2.dst_ptr;
            result.whole2dst = result2.whole2dst;
            result_ambig = result2_ambig;
            if (result.dst_ptr && result.whole2src != __unknown && !(__flags & __non_diamond_repeat_mask))
                break;
        } else if (result.dst_ptr && result.dst_ptr == result2.dst_ptr) {
            result.whole2dst = __sub_kind(result.whole2dst | result2.whole2dst);
        } else if ((result.dst_ptr != nullptr && result2.dst_ptr != nullptr) ||
                   (result_ambig && result2.dst_ptr != nullptr) || (result2_ambig && result.dst_ptr != nullptr)) {
            // two different dsts: which one (if either) is the base of src decides.
            __sub_kind new_sub_kind = result2.dst2src;
            __sub_kind old_sub_kind = result.dst2src;

            if (contained_p(result.whole2src) &&
                (!virtual_p(result.whole2src) || !(result.whole_details & __diamond_shaped_mask))) {
                if (old_sub_kind == __unknown)
                    old_sub_kind = __not_contained;
                if (new_sub_kind == __unknown)
                    new_sub_kind = __not_contained;
            } else {
                if (old_sub_kind >= __not_contained)
                    ;
                else if (contained_p(new_sub_kind) &&
                         (!virtual_p(new_sub_kind) || !(__flags & __diamond_shaped_mask)))
                    old_sub_kind = __not_contained;
                else
                    old_sub_kind = dst_type->__find_public_src(src2dst, result.dst_ptr, src_type, src_ptr);

                if (new_sub_kind >= __not_contained)
                    ;
                else if (contained_p(old_sub_kind) &&
                         (!virtual_p(old_sub_kind) || !(__flags & __diamond_shaped_mask)))
                    new_sub_kind = __not_contained;
                else
                    new_sub_kind = dst_type->__find_public_src(src2dst, result2.dst_ptr, src_type, src_ptr);
            }

            if (contained_p(__sub_kind(new_sub_kind ^ old_sub_kind))) {
                if (contained_p(new_sub_kind)) {
                    result.dst_ptr = result2.dst_ptr;
                    result.whole2dst = result2.whole2dst;
                    result_ambig = false;
                    old_sub_kind = new_sub_kind;
                }
                result.dst2src = old_sub_kind;
                if (public_p(result.dst2src))
                    return false;
                if (!virtual_p(result.dst2src))
                    return false;
            } else if (contained_p(__sub_kind(new_sub_kind & old_sub_kind))) {
                result.dst_ptr = nullptr;
                result.dst2src = __contained_ambig;
                return true;
            } else {
                result.dst_ptr = nullptr;
                result.dst2src = __not_contained;
                result_ambig = true;
            }
        }

        if (result.whole2src == __contained_private)
            return result_ambig;
    }
    return result_ambig;
}

// 0036f140
bool __vmi_class_type_info::__do_upcast(const __class_type_info* dst, const void* obj_ptr,
    __upcast_result& result) const
{
    if (__class_type_info::__do_upcast(dst, obj_ptr, result))
        return true;

    int src_details = result.src_details;
    if (src_details & __flags_unknown_mask)
        src_details = __flags;

    for (size_t i = __base_count; i--;) {
        __upcast_result result2(src_details);
        const void* base = obj_ptr;
        ptrdiff_t offset = __base_info[i].__offset();
        bool is_virtual = __base_info[i].__is_virtual_p();
        bool is_public = __base_info[i].__is_public_p();

        if (!is_public && !(src_details & __non_diamond_repeat_mask))
            continue;
        if (base)
            base = convert_to_base(base, is_virtual, offset);

        if (__base_info[i].__base_type->__do_upcast(dst, base, result2)) {
            if (result2.base_type == nonvirtual_base_type && is_virtual)
                result2.base_type = __base_info[i].__base_type;
            if (contained_p(result2.part2dst) && !is_public)
                result2.part2dst = __sub_kind(result2.part2dst & ~__contained_public_mask);

            if (!result.base_type) {
                result = result2;
                if (!contained_p(result.part2dst))
                    return true;
                if (result.part2dst & __contained_public_mask) {
                    if (!(__flags & __non_diamond_repeat_mask))
                        return true;
                } else {
                    if (!virtual_p(result.part2dst))
                        return true;
                    if (!(__flags & __diamond_shaped_mask))
                        return true;
                }
            } else if (result.dst_ptr != result2.dst_ptr) {
                result.dst_ptr = nullptr;
                result.part2dst = __contained_ambig;
                return true;
            } else if (result.dst_ptr) {
                result.part2dst = __sub_kind(result.part2dst | result2.part2dst);
            } else {
                if (result2.base_type == nonvirtual_base_type || result.base_type == nonvirtual_base_type ||
                    !(*result2.base_type == *result.base_type)) {
                    result.part2dst = __contained_ambig;
                    return true;
                }
                result.part2dst = __sub_kind(result.part2dst | result2.part2dst);
            }
        }
    }
    return result.part2dst != __unknown;
}

// the vtable words before the address point.
struct vtable_prefix {
    ptrdiff_t whole_object;               // -0x8
    const __class_type_info* whole_type;  // -0x4
    const void* origin;                   // 0x0
};

// 0036cbb0: gcc 4.6's, without the check that the whole object's vptr matches.
void* __dynamic_cast(const void* src_ptr, const __class_type_info* src_type,
    const __class_type_info* dst_type, ptrdiff_t src2dst)
{
    const void* vtable = *static_cast<const void* const*>(src_ptr);
    const vtable_prefix* prefix =
        adjust_pointer<vtable_prefix>(vtable, -static_cast<ptrdiff_t>(offsetof(vtable_prefix, origin)));
    const void* whole_ptr = adjust_pointer<void>(src_ptr, prefix->whole_object);
    const __class_type_info* whole_type = prefix->whole_type;
    __class_type_info::__dyncast_result result;

    whole_type->__do_dyncast(src2dst, __class_type_info::__contained_public, dst_type, whole_ptr, src_type, src_ptr,
        result);
    if (!result.dst_ptr)
        return nullptr;
    if (contained_public_p(result.dst2src))
        return const_cast<void*>(result.dst_ptr);
    if (contained_public_p(__class_type_info::__sub_kind(result.whole2src & result.whole2dst)))
        return const_cast<void*>(result.dst_ptr);
    if (contained_nonvirtual_p(result.whole2src))
        return nullptr;
    if (result.dst2src == __class_type_info::__unknown)
        result.dst2src = dst_type->__find_public_src(src2dst, result.dst_ptr, src_type, src_ptr);
    if (contained_public_p(result.dst2src))
        return const_cast<void*>(result.dst_ptr);
    return nullptr;
}

} // namespace __cxxabiv1

} // namespace zamf_rt
