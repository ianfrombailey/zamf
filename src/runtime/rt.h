// shared declarations for the runtime library. everything lives in namespace zamf_rt so the host's own libc, libm
// and c++ runtime symbols are never replaced.
#pragma once

#include <stddef.h>
#include <stdint.h>

namespace zamf_rt {

typedef int _Atomic_word;

// the arm linux kernel helper at 0xffff0fc0: stores newval when *ptr == oldval, returns 0 on success.
inline int __kernel_cmpxchg(int oldval, int newval, int* ptr)
{
    return __atomic_compare_exchange_n(ptr, &oldval, newval, false, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST) ? 0 : 1;
}

int __sync_fetch_and_add_4(int* ptr, int val);
int __sync_fetch_and_sub_4(int* ptr, int val);
int __sync_fetch_and_or_4(int* ptr, int val);
int __sync_fetch_and_and_4(int* ptr, int val);
int __sync_fetch_and_xor_4(int* ptr, int val);
int __sync_fetch_and_nand_4(int* ptr, int val);
int __sync_add_and_fetch_4(int* ptr, int val);
int __sync_sub_and_fetch_4(int* ptr, int val);
int __sync_or_and_fetch_4(int* ptr, int val);
int __sync_and_and_fetch_4(int* ptr, int val);
int __sync_xor_and_fetch_4(int* ptr, int val);
int __sync_nand_and_fetch_4(int* ptr, int val);

} // namespace zamf_rt
