// libgcc config/arm/linux-atomic.c: the __sync operations through the kernel cmpxchg helper; also the
// lib1funcs.asm thumb1 switch helper.
#include "rt.h"

namespace zamf_rt {

#define FETCH_AND_OP_WORD(OP, PFX_OP, INF_OP)                                   \
    int __sync_fetch_and_##OP##_4(int* ptr, int val)                            \
    {                                                                           \
        int failure, tmp;                                                       \
        do {                                                                    \
            tmp = *ptr;                                                         \
            failure = __kernel_cmpxchg(tmp, PFX_OP(tmp INF_OP val), ptr);       \
        } while (failure != 0);                                                 \
        return tmp;                                                             \
    }

// 0037bdb4
FETCH_AND_OP_WORD(add, , +)
// 0037bdec
FETCH_AND_OP_WORD(sub, , -)
// 0037be24
FETCH_AND_OP_WORD(or, , |)
// 0037be5c
FETCH_AND_OP_WORD(and, , &)
// 0037be94
FETCH_AND_OP_WORD(xor, , ^)
FETCH_AND_OP_WORD(nand, ~, &)

#define OP_AND_FETCH_WORD(OP, PFX_OP, INF_OP)                                   \
    int __sync_##OP##_and_fetch_4(int* ptr, int val)                            \
    {                                                                           \
        int tmp, failure;                                                       \
        do {                                                                    \
            tmp = *ptr;                                                         \
            failure = __kernel_cmpxchg(tmp, PFX_OP(tmp INF_OP val), ptr);       \
        } while (failure != 0);                                                 \
        return PFX_OP(tmp INF_OP val);                                          \
    }

OP_AND_FETCH_WORD(add, , +)
// 0037c3c8
OP_AND_FETCH_WORD(sub, , -)
// 0037c400
OP_AND_FETCH_WORD(or, , |)
// 0037c438
OP_AND_FETCH_WORD(and, , &)
// 0037c470
OP_AND_FETCH_WORD(xor, , ^)
// 0037c4a8
OP_AND_FETCH_WORD(nand, ~, &)

// the sub-word helpers work on the aligned word holding the value (little endian).
static const unsigned int MASK_1 = 0xffu;
static const unsigned int MASK_2 = 0xffffu;

#define SUBWORD_VAL_CAS(TYPE, WIDTH)                                                                   \
    TYPE __sync_val_compare_and_swap_##WIDTH(TYPE* ptr, TYPE oldval, TYPE newval)                      \
    {                                                                                                  \
        int* wordptr = reinterpret_cast<int*>(reinterpret_cast<uintptr_t>(ptr) & ~static_cast<uintptr_t>(3)); \
        int fail;                                                                                      \
        unsigned int mask, shift, actual_oldval, actual_newval;                                        \
        shift = (reinterpret_cast<uintptr_t>(ptr) & 3) << 3;                                           \
        mask = MASK_##WIDTH << shift;                                                                  \
        while (1) {                                                                                    \
            actual_oldval = *wordptr;                                                                  \
            if (((actual_oldval & mask) >> shift) != static_cast<unsigned int>(oldval))                \
                return (actual_oldval & mask) >> shift;                                                \
            actual_newval = (actual_oldval & ~mask) | ((static_cast<unsigned int>(newval) << shift) & mask); \
            fail = __kernel_cmpxchg(actual_oldval, actual_newval, wordptr);                            \
            if (!fail)                                                                                 \
                return oldval;                                                                         \
        }                                                                                              \
    }

// 0037ca10
SUBWORD_VAL_CAS(unsigned short, 2)
// 0037ca7c
SUBWORD_VAL_CAS(unsigned char, 1)

// 0037cae0
bool __sync_bool_compare_and_swap_4(int* ptr, int oldval, int newval)
{
    int failure = __kernel_cmpxchg(oldval, newval, ptr);
    return failure == 0;
}

#define SUBWORD_BOOL_CAS(TYPE, WIDTH)                                                       \
    bool __sync_bool_compare_and_swap_##WIDTH(TYPE* ptr, TYPE oldval, TYPE newval)          \
    {                                                                                       \
        TYPE actual_oldval = __sync_val_compare_and_swap_##WIDTH(ptr, oldval, newval);      \
        return oldval == actual_oldval;                                                     \
    }

SUBWORD_BOOL_CAS(unsigned short, 2)
// 0037cb28
SUBWORD_BOOL_CAS(unsigned char, 1)

// 0037cb44: the kernel memory barrier helper at 0xffff0fa0.
void __sync_synchronize()
{
    __atomic_thread_fence(__ATOMIC_SEQ_CST);
}

// 0037cb58
int __sync_lock_test_and_set_4(int* ptr, int val)
{
    int failure, oldval;
    do {
        oldval = *ptr;
        failure = __kernel_cmpxchg(oldval, val, ptr);
    } while (failure != 0);
    return oldval;
}

#define SUBWORD_TEST_AND_SET(TYPE, WIDTH)                                                              \
    TYPE __sync_lock_test_and_set_##WIDTH(TYPE* ptr, TYPE val)                                         \
    {                                                                                                  \
        int failure;                                                                                   \
        unsigned int oldval, newval, shift, mask;                                                      \
        int* wordptr = reinterpret_cast<int*>(reinterpret_cast<uintptr_t>(ptr) & ~static_cast<uintptr_t>(3)); \
        shift = (reinterpret_cast<uintptr_t>(ptr) & 3) << 3;                                           \
        mask = MASK_##WIDTH << shift;                                                                  \
        do {                                                                                           \
            oldval = *wordptr;                                                                         \
            newval = (oldval & ~mask) | ((static_cast<unsigned int>(val) << shift) & mask);            \
            failure = __kernel_cmpxchg(oldval, newval, wordptr);                                       \
        } while (failure != 0);                                                                        \
        return (oldval & mask) >> shift;                                                               \
    }

// 0037cb90
SUBWORD_TEST_AND_SET(unsigned short, 2)
// 0037cbf0
SUBWORD_TEST_AND_SET(unsigned char, 1)

} // namespace zamf_rt

namespace zamf_rt {

// 0037b504: libgcc lib1funcs.asm switch helper for thumb1 code. the table of signed word offsets sits after the
// calling bl, word aligned; the return goes to table + table[index]. here it returns that address.
uintptr_t __gnu_thumb1_case_si(uintptr_t lr, int index)
{
    const int32_t* table = reinterpret_cast<const int32_t*>((lr + 2) & ~static_cast<uintptr_t>(3));
    return reinterpret_cast<uintptr_t>(table) + table[index];
}

} // namespace zamf_rt
