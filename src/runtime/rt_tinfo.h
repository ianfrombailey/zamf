// libsupc++ type_info classes (typeinfo, cxxabi.h, tinfo.h of gcc 4.6), inside zamf_rt.
#pragma once

#include "rt.h"

#include <cstddef>

namespace zamf_rt {

namespace __cxxabiv1 {
class __class_type_info;
}

class type_info {
public:
    virtual ~type_info();
    const char* name() const { return __name[0] == '*' ? __name + 1 : __name; }
    bool before(const type_info& arg) const;
    bool operator==(const type_info& arg) const;
    bool operator!=(const type_info& arg) const { return !operator==(arg); }

    virtual bool __is_pointer_p() const;
    virtual bool __is_function_p() const;
    virtual bool __do_catch(const type_info* thr_type, void** thr_obj, unsigned outer) const;
    virtual bool __do_upcast(const __cxxabiv1::__class_type_info* target, void** obj_ptr) const;

protected:
    explicit type_info(const char* n) : __name(n) {}
    const char* __name; // 0x04
};

namespace __cxxabiv1 {

class __fundamental_type_info : public type_info {
public:
    explicit __fundamental_type_info(const char* n) : type_info(n) {}
    virtual ~__fundamental_type_info();
};

class __pbase_type_info : public type_info {
public:
    unsigned int __flags;       // 0x08
    const type_info* __pointee; // 0x0c

    explicit __pbase_type_info(const char* n, int quals, const type_info* type) :
        type_info(n), __flags(quals), __pointee(type)
    {
    }
    virtual ~__pbase_type_info();

    enum __masks {
        __const_mask = 0x1,
        __volatile_mask = 0x2,
        __restrict_mask = 0x4,
        __incomplete_mask = 0x8,
        __incomplete_class_mask = 0x10
    };

protected:
    virtual bool __do_catch(const type_info* thr_type, void** thr_obj, unsigned outer) const;
    virtual bool __pointer_catch(const __pbase_type_info* thr_type, void** thr_obj, unsigned outer) const;
};

class __pointer_type_info : public __pbase_type_info {
public:
    explicit __pointer_type_info(const char* n, int quals, const type_info* type) : __pbase_type_info(n, quals, type)
    {
    }
    virtual ~__pointer_type_info();

protected:
    virtual bool __is_pointer_p() const;
    virtual bool __pointer_catch(const __pbase_type_info* thr_type, void** thr_obj, unsigned outer) const;
};

class __base_class_type_info {
public:
    const __class_type_info* __base_type; // 0x00
    long __offset_flags;                  // 0x04

    enum __offset_flags_masks { __virtual_mask = 0x1, __public_mask = 0x2, __hwm_bit = 2, __offset_shift = 8 };

    bool __is_virtual_p() const { return __offset_flags & __virtual_mask; }
    bool __is_public_p() const { return __offset_flags & __public_mask; }
    ptrdiff_t __offset() const { return static_cast<ptrdiff_t>(__offset_flags) >> __offset_shift; }
};

class __class_type_info : public type_info {
public:
    explicit __class_type_info(const char* n) : type_info(n) {}
    virtual ~__class_type_info();

    enum __sub_kind {
        __unknown = 0,
        __not_contained,
        __contained_ambig,
        __contained_virtual_mask = __base_class_type_info::__virtual_mask,
        __contained_public_mask = __base_class_type_info::__public_mask,
        __contained_mask = 1 << __base_class_type_info::__hwm_bit,
        __contained_private = __contained_mask,
        __contained_public = __contained_mask | __contained_public_mask
    };

    struct __upcast_result;
    struct __dyncast_result;

protected:
    virtual bool __do_upcast(const __class_type_info* dst_type, void** obj_ptr) const;
    virtual bool __do_catch(const type_info* thr_type, void** thr_obj, unsigned outer) const;

public:
    virtual bool __do_upcast(const __class_type_info* dst, const void* obj, __upcast_result& result) const;

    __sub_kind __find_public_src(ptrdiff_t src2dst, const void* obj_ptr, const __class_type_info* src_type,
        const void* src_ptr) const;

    virtual bool __do_dyncast(ptrdiff_t src2dst, __sub_kind access_path, const __class_type_info* dst_type,
        const void* obj_ptr, const __class_type_info* src_type, const void* src_ptr, __dyncast_result& result) const;
    virtual __sub_kind __do_find_public_src(ptrdiff_t src2dst, const void* obj_ptr,
        const __class_type_info* src_type, const void* src_ptr) const;
};

class __si_class_type_info : public __class_type_info {
public:
    const __class_type_info* __base_type; // 0x08

    explicit __si_class_type_info(const char* n, const __class_type_info* base) :
        __class_type_info(n), __base_type(base)
    {
    }
    virtual ~__si_class_type_info();

protected:
    virtual bool __do_dyncast(ptrdiff_t src2dst, __sub_kind access_path, const __class_type_info* dst_type,
        const void* obj_ptr, const __class_type_info* src_type, const void* src_ptr, __dyncast_result& result) const;
    virtual __sub_kind __do_find_public_src(ptrdiff_t src2dst, const void* obj_ptr,
        const __class_type_info* src_type, const void* sub_ptr) const;
    virtual bool __do_upcast(const __class_type_info* dst, const void* obj, __upcast_result& result) const;
};

class __vmi_class_type_info : public __class_type_info {
public:
    unsigned int __flags;                     // 0x08
    unsigned int __base_count;                // 0x0c
    __base_class_type_info __base_info[1];    // 0x10

    explicit __vmi_class_type_info(const char* n, int flags) : __class_type_info(n), __flags(flags), __base_count(0) {}
    virtual ~__vmi_class_type_info();

    enum __flags_masks {
        __non_diamond_repeat_mask = 0x1,
        __diamond_shaped_mask = 0x2,
        __flags_unknown_mask = 0x10
    };

protected:
    virtual bool __do_dyncast(ptrdiff_t src2dst, __sub_kind access_path, const __class_type_info* dst_type,
        const void* obj_ptr, const __class_type_info* src_type, const void* src_ptr, __dyncast_result& result) const;
    virtual __sub_kind __do_find_public_src(ptrdiff_t src2dst, const void* obj_ptr,
        const __class_type_info* src_type, const void* src_ptr) const;
    virtual bool __do_upcast(const __class_type_info* dst, const void* obj, __upcast_result& result) const;
};

struct __class_type_info::__upcast_result {
    const void* dst_ptr;               // 0x00
    __sub_kind part2dst;               // 0x04
    int src_details;                   // 0x08
    const __class_type_info* base_type; // 0x0c

    __upcast_result(int d) : dst_ptr(nullptr), part2dst(__unknown), src_details(d), base_type(nullptr) {}
};

struct __class_type_info::__dyncast_result {
    const void* dst_ptr;  // 0x00
    __sub_kind whole2dst; // 0x04
    __sub_kind whole2src; // 0x08
    __sub_kind dst2src;   // 0x0c
    int whole_details;    // 0x10

    __dyncast_result(int details = __vmi_class_type_info::__flags_unknown_mask) :
        dst_ptr(nullptr), whole2dst(__unknown), whole2src(__unknown), dst2src(__unknown), whole_details(details)
    {
    }
};

void* __dynamic_cast(const void* src_ptr, const __class_type_info* src_type,
    const __class_type_info* dst_type, ptrdiff_t src2dst);

// typeid(void), which __pointer_type_info::__pointer_catch compares against.
extern const __fundamental_type_info kVoidTypeInfo;

} // namespace __cxxabiv1

} // namespace zamf_rt
