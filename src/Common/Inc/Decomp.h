// base types and the markers for code that is not decompiled or not ported yet.
#pragma once

#include <cstddef>
#include <cstdint>

using s8 = int8_t;
using u8 = uint8_t;
using s16 = int16_t;
using u16 = uint16_t;
using s32 = int32_t;
using u32 = uint32_t;
using s64 = int64_t;
using u64 = uint64_t;
using f32 = float;
using f64 = double;

// logs a function that has not been decompiled yet and aborts.
[[noreturn]] void NotDecompiled(u32 address, const char* function);
// logs a platform call that has no host version yet and aborts.
[[noreturn]] void NotPorted(u32 address, const char* function);

// marks code that has not been decompiled yet. never leave one on a path that runs.
#define NOT_DECOMPILED(address) ::NotDecompiled(address, __func__)
// marks a platform call the host does not implement yet. the address is the function in the native library.
#define NOT_PORTED(address) ::NotPorted(address, __func__)

// checks a member's offset and a class size against the arm build. only on android: the ports' callback wrapper is larger.
#ifdef __ANDROID__
#define CHECK_OFFSET(type, member, offset) \
    static_assert(offsetof(type, member) == (offset), #type "::" #member " offset")
#define CHECK_SIZE(type, size) static_assert(sizeof(type) == (size), #type " size")
#else
#define CHECK_OFFSET(type, member, offset) static_assert(true)
#define CHECK_SIZE(type, size) static_assert(true)
#endif
