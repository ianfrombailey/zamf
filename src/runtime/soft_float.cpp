// libgcc soft float (config/arm/ieee754-sf.S, ieee754-df.S, libgcc2.c), written as c++ that gives the same results.
// values pass as their bit patterns so host float hardware settings never matter.
#include "rt.h"

#include <string.h>

namespace zamf_rt {

static inline uint32_t L_FBits(float f)
{
    uint32_t u;
    memcpy(&u, &f, 4);
    return u;
}

static inline float L_FFromBits(uint32_t u)
{
    float f;
    memcpy(&f, &u, 4);
    return f;
}

static inline uint64_t L_DBits(double d)
{
    uint64_t u;
    memcpy(&u, &d, 8);
    return u;
}

static inline bool L_FIsNan(uint32_t a)
{
    return (a & 0x7fffffff) > 0x7f800000;
}

static inline int L_Clz32(uint32_t v)
{
    return v == 0 ? 32 : __builtin_clz(v);
}

static inline int L_Clz64(uint64_t v)
{
    return v == 0 ? 64 : __builtin_clzll(v);
}

// packs sign, biased exponent and a 32 bit mantissa whose top bit is the leading one at bit 31, rounding to nearest
// even. exp is the exponent of bit 31.
static uint32_t L_RoundPackF(uint32_t sign, int exp, uint32_t mant, bool sticky)
{
    if (exp >= 0xff)
        return sign | 0x7f800000;
    if (exp <= 0) {
        // denormal: shift right, keep the lost bits as sticky
        int shift = 1 - exp;
        if (shift > 31) {
            sticky = sticky || mant != 0;
            mant = 0;
        } else {
            sticky = sticky || (mant & ((1u << shift) - 1)) != 0;
            mant >>= shift;
        }
        exp = 0;
    }
    uint32_t result = mant >> 8;
    uint32_t rest = mant & 0xff;
    bool roundUp = rest > 0x80 || (rest == 0x80 && (sticky || (result & 1)));
    // the leading one is folded into the exponent field by the add
    uint32_t bits = (exp == 0 ? 0 : ((uint32_t)(exp - 1) << 23)) + result;
    if (roundUp)
        bits++;
    return sign | bits;
}

// __cmpsf2 and friends: -1, 0 or 1; nanResult for unordered.
static int L_CmpSF(uint32_t a, uint32_t b, int nanResult)
{
    if (L_FIsNan(a) || L_FIsNan(b))
        return nanResult;
    if (((a | b) & 0x7fffffff) == 0)
        return 0;
    if ((int32_t)(a ^ b) < 0)
        return (int32_t)a < 0 ? -1 : 1;
    if (a == b)
        return 0;
    // same sign: magnitude order, reversed for negatives
    if ((a & 0x7fffffff) < (b & 0x7fffffff))
        return (int32_t)a < 0 ? 1 : -1;
    return (int32_t)a < 0 ? -1 : 1;
}

// 0037bb58: __gtsf2/__gesf2 entry (unordered gives -1).
int __gtsf2(float a, float b)
{
    return L_CmpSF(L_FBits(a), L_FBits(b), -1);
}

int __ltsf2(float a, float b)
{
    return L_CmpSF(L_FBits(a), L_FBits(b), 1);
}

int __cmpsf2(float a, float b)
{
    return L_CmpSF(L_FBits(a), L_FBits(b), 1);
}

// __aeabi_cfcmple returns its answer in the flags: z set when equal, c clear when a < b, unordered sets c.
// here the flags come back as the __cmpsf2 result.
int __aeabi_cfcmple(float a, float b)
{
    return __cmpsf2(a, b);
}

// 0037bbcc
int __aeabi_cfrcmple(float a, float b)
{
    return __aeabi_cfcmple(b, a);
}

// 0037bbf0
int __aeabi_fcmpeq(float a, float b)
{
    return __aeabi_cfcmple(a, b) == 0 ? 1 : 0;
}

// 0037bc04
int __aeabi_fcmplt(float a, float b)
{
    return __aeabi_cfcmple(a, b) < 0 ? 1 : 0;
}

// 0037bc18
int __aeabi_fcmple(float a, float b)
{
    return __aeabi_cfcmple(a, b) <= 0 ? 1 : 0;
}

// 0037bc2c
int __aeabi_fcmpge(float a, float b)
{
    return __aeabi_cfrcmple(a, b) <= 0 ? 1 : 0;
}

// 0037bc40
int __aeabi_fcmpgt(float a, float b)
{
    return __aeabi_cfrcmple(a, b) < 0 ? 1 : 0;
}

// 0037bc54: __fixsfsi. truncates; overflow saturates by sign, nan gives 0.
int __aeabi_f2iz(float f)
{
    uint32_t a = L_FBits(f);
    int exp = (int)((a >> 23) & 0xff);
    if (exp < 127)
        return 0;
    if (exp >= 127 + 31) {
        if (exp == 0xff && (a & 0x7fffff) != 0)
            return 0;
        return (int32_t)a < 0 ? (int)0x80000000 : 0x7fffffff;
    }
    uint32_t mant = (a << 8) | 0x80000000;
    uint32_t value = mant >> (31 - (exp - 127));
    return (int32_t)a < 0 ? -(int)value : (int)value;
}

// 0037bcb0: negatives give 0, overflow 0xffffffff, nan 0.
unsigned __fixunssfsi(float f)
{
    uint32_t a = L_FBits(f);
    if ((int32_t)a < 0)
        return 0;
    int exp = (int)((a >> 23) & 0xff);
    if (exp < 127)
        return 0;
    if (exp >= 127 + 32) {
        if (exp == 0xff && (a & 0x7fffff) != 0)
            return 0;
        return 0xffffffff;
    }
    uint32_t mant = (a << 8) | 0x80000000;
    return mant >> (31 - (exp - 127));
}

// 0037b7ac
float __floatunsisf(unsigned value)
{
    if (value == 0)
        return L_FFromBits(0);
    int lz = L_Clz32(value);
    return L_FFromBits(L_RoundPackF(0, 127 + 31 - lz, value << lz, false));
}

// 0037b7d4
float __floatundisf(uint64_t value)
{
    if (value == 0)
        return L_FFromBits(0);
    int lz = L_Clz64(value);
    uint64_t norm = value << lz;
    return L_FFromBits(L_RoundPackF(0, 127 + 63 - lz, (uint32_t)(norm >> 32), (uint32_t)norm != 0));
}

// 0037b51c: __fixunsdfsi. negatives give 0, overflow 0xffffffff, nan 0.
unsigned __aeabi_d2uiz(double d)
{
    uint64_t a = L_DBits(d);
    if ((int64_t)a < 0)
        return 0;
    int exp = (int)((a >> 52) & 0x7ff);
    if (exp < 1023)
        return 0;
    if (exp >= 1023 + 32) {
        if (exp == 0x7ff && (a & 0xfffffffffffffull) != 0)
            return 0;
        return 0xffffffff;
    }
    uint64_t mant = (a << 11) | 0x8000000000000000ull;
    return (uint32_t)(mant >> (63 - (exp - 1023)));
}

// 0037b570: rounds to nearest even; nan gives the default 0x7fc00000, overflow a signed infinity.
float __truncdfsf2(double d)
{
    uint64_t a = L_DBits(d);
    uint32_t sign = (uint32_t)(a >> 32) & 0x80000000;
    int exp = (int)((a >> 52) & 0x7ff);
    uint64_t frac = a & 0xfffffffffffffull;
    if (exp == 0x7ff)
        return L_FFromBits(frac != 0 ? 0x7fc00000 : (sign | 0x7f800000));
    if (exp == 0)
        return L_FFromBits(sign); // double denormals are far below the float range
    uint64_t mant = (frac << 11) | 0x8000000000000000ull;
    int fexp = exp - 1023 + 127;
    return L_FFromBits(L_RoundPackF(sign, fexp, (uint32_t)(mant >> 32), (uint32_t)mant != 0));
}

// 0037bd48: libgcc2 __fixunsdfdi.
uint64_t __fixunsdfdi(double a)
{
    // the divide only moves the radix point; the conversions chop
    uint32_t hi = __aeabi_d2uiz(a * (1.0 / 4294967296.0));
    uint32_t lo = __aeabi_d2uiz(a - (double)hi * 4294967296.0);
    return ((uint64_t)hi << 32) | lo;
}

// 0037bd04: __fixdfdi.
int64_t __aeabi_d2lz(double a)
{
    if (a < 0.0)
        return -(int64_t)__fixunsdfdi(-a);
    return (int64_t)__fixunsdfdi(a);
}

// unpacks a finite non zero float: mantissa normalised with its leading one at bit 23, exp biased (below 1 for
// denormals).
static void L_UnpackF(uint32_t a, int* exp, uint32_t* mant)
{
    int e = (int)((a >> 23) & 0xff);
    uint32_t m = a & 0x7fffff;
    if (e == 0) {
        e = 1;
        while (!(m & 0x800000)) {
            m <<= 1;
            e--;
        }
    } else {
        m |= 0x800000;
    }
    *exp = e;
    *mant = m;
}

// normalises a 64 bit value whose bit `point` has weight 2^(exp-127), then rounds.
static uint32_t L_NormRoundF(uint32_t sign, int exp, uint64_t value, int point, bool sticky)
{
    int lz = L_Clz64(value);
    exp += (63 - lz) - point;
    value <<= lz;
    return L_RoundPackF(sign, exp, (uint32_t)(value >> 32), sticky || (uint32_t)value != 0);
}

static uint32_t L_AddSF(uint32_t a, uint32_t b)
{
    uint32_t ea = (a >> 23) & 0xff, eb = (b >> 23) & 0xff;
    if (ea == 0xff || eb == 0xff) {
        // the finite one is replaced by the other; inf + inf of one sign stays, everything else is a quiet nan
        if (ea != 0xff)
            a = b;
        else if (eb != 0xff)
            b = a;
        if ((a << 9) == 0 && (b << 9) == 0 && a == b)
            return a;
        return a | 0x400000;
    }
    if ((a & 0x7fffffff) == 0)
        return (b & 0x7fffffff) == 0 ? (a & b) : b;
    if ((b & 0x7fffffff) == 0)
        return a;
    if ((a & 0x7fffffff) < (b & 0x7fffffff)) {
        uint32_t t = a;
        a = b;
        b = t;
    }
    int expA, expB;
    uint32_t mantA, mantB;
    L_UnpackF(a, &expA, &mantA);
    L_UnpackF(b, &expB, &mantB);
    uint64_t wideA = (uint64_t)mantA << 32;
    uint64_t wideB = (uint64_t)mantB << 32;
    int diff = expA - expB;
    if (diff > 0) {
        if (diff >= 63) {
            wideB = 1; // only sticky is left
        } else {
            bool lost = (wideB & ((1ull << diff) - 1)) != 0;
            wideB = (wideB >> diff) | (lost ? 1 : 0);
        }
    }
    uint64_t sum = ((a ^ b) & 0x80000000) ? wideA - wideB : wideA + wideB;
    if (sum == 0)
        return 0;
    return L_NormRoundF(a & 0x80000000, expA, sum, 55, false);
}

// 0037b610: __aeabi_frsub (b - a), with the __subsf3 and __addsf3 entries in the same block.
float __aeabi_frsub(float a, float b)
{
    return L_FFromBits(L_AddSF(L_FBits(a) ^ 0x80000000, L_FBits(b)));
}

float __subsf3(float a, float b)
{
    return L_FFromBits(L_AddSF(L_FBits(a), L_FBits(b) ^ 0x80000000));
}

float __addsf3(float a, float b)
{
    return L_FFromBits(L_AddSF(L_FBits(a), L_FBits(b)));
}

// 0037b860: nan results are the nan operand (or the infinity of inf * 0) or'd with 0x7fc00000.
float __mulsf3(float fa, float fb)
{
    uint32_t a = L_FBits(fa), b = L_FBits(fb);
    uint32_t sign = (a ^ b) & 0x80000000;
    uint32_t ea = (a >> 23) & 0xff, eb = (b >> 23) & 0xff;
    if (ea == 0xff || eb == 0xff) {
        if ((a & 0x7fffffff) == 0)
            return L_FFromBits(b | 0x7fc00000);
        if ((b & 0x7fffffff) == 0)
            return L_FFromBits(a | 0x7fc00000);
        if (ea == 0xff && (a << 9) != 0)
            return L_FFromBits(a | 0x7fc00000);
        if (eb == 0xff && (b << 9) != 0)
            return L_FFromBits(b | 0x7fc00000);
        return L_FFromBits(sign | 0x7f800000);
    }
    if ((a & 0x7fffffff) == 0 || (b & 0x7fffffff) == 0)
        return L_FFromBits(sign);
    int expA, expB;
    uint32_t mantA, mantB;
    L_UnpackF(a, &expA, &mantA);
    L_UnpackF(b, &expB, &mantB);
    return L_FFromBits(L_NormRoundF(sign, expA + expB - 127, (uint64_t)mantA * mantB, 46, false));
}

// 0037b9f8
float __divsf3(float fa, float fb)
{
    uint32_t a = L_FBits(fa), b = L_FBits(fb);
    uint32_t sign = (a ^ b) & 0x80000000;
    uint32_t ea = (a >> 23) & 0xff, eb = (b >> 23) & 0xff;
    if (ea == 0xff) {
        if ((a << 9) != 0)
            return L_FFromBits(a | 0x7fc00000);
        if (eb == 0xff)
            return L_FFromBits(b | 0x7fc00000);
        return L_FFromBits(sign | 0x7f800000);
    }
    if (eb == 0xff) {
        if ((b << 9) != 0)
            return L_FFromBits(b | 0x7fc00000);
        return L_FFromBits(sign);
    }
    if ((a & 0x7fffffff) == 0 || (b & 0x7fffffff) == 0) {
        if ((a & 0x7fffffff) != 0)
            return L_FFromBits(sign | 0x7f800000);
        if ((b & 0x7fffffff) != 0)
            return L_FFromBits(sign);
        return L_FFromBits(a | 0x7fc00000);
    }
    int expA, expB;
    uint32_t mantA, mantB;
    L_UnpackF(a, &expA, &mantA);
    L_UnpackF(b, &expB, &mantB);
    uint64_t num = (uint64_t)mantA << 40;
    uint64_t quot = num / mantB;
    bool rest = num % mantB != 0;
    return L_FFromBits(L_NormRoundF(sign, expA - expB + 127, quot, 40, rest));
}

} // namespace zamf_rt
