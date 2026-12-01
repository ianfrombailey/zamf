// libstdc++-v3 libmath/stubs.c: float math functions through their double versions.
#include "rt.h"

#include <math.h>

namespace zamf_rt {

// 00332cc8
float fabsf(float x)
{
    return (float)::fabs(x);
}

// 00332cd0
float acosf(float x)
{
    return (float)::acos(x);
}

// 00332ce4
float asinf(float x)
{
    return (float)::asin(x);
}

// 00332cf8
float atanf(float x)
{
    return (float)::atan(x);
}

// 00332d0c
float atan2f(float x, float y)
{
    return (float)::atan2(x, y);
}

// 00332d44
float ceilf(float x)
{
    return (float)::ceil(x);
}

// 00332d58
float cosf(float x)
{
    return (float)::cos(x);
}

// 00332d6c
float coshf(float x)
{
    return (float)::cosh(x);
}

// 00332d80
float expf(float x)
{
    return (float)::exp(x);
}

// 00332d94
float floorf(float x)
{
    return (float)::floor(x);
}

// 00332da8
float fmodf(float x, float y)
{
    return (float)::fmod(x, y);
}

// 00332de0
float frexpf(float x, int* exp)
{
    return (float)::frexp(x, exp);
}

// 00332dfc
float sqrtf(float x)
{
    return (float)::sqrt(x);
}

// 00332e10
float hypotf(float x, float y)
{
    float s = fabsf(x) + fabsf(y);
    if (s == 0.0F)
        return s;
    x /= s;
    y /= s;
    return s * sqrtf(x * x + y * y);
}

// 00332eb0
float ldexpf(float x, int exp)
{
    return (float)::ldexp(x, exp);
}

// 00332ecc
float logf(float x)
{
    return (float)::log(x);
}

// 00332ee0
float log10f(float x)
{
    return (float)::log10(x);
}

// 00332ef4
float modff(float x, float* iptr)
{
    double result, temp;
    result = ::modf(x, &temp);
    *iptr = (float)temp;
    return (float)result;
}

// 00332f34
float powf(float x, float y)
{
    return (float)::pow(x, y);
}

// 00332f6c
float sinf(float x)
{
    return (float)::sin(x);
}

// 00332f80
float sinhf(float x)
{
    return (float)::sinh(x);
}

// 00332f94
float tanf(float x)
{
    return (float)::tan(x);
}

// 00332fa8
float tanhf(float x)
{
    return (float)::tanh(x);
}

} // namespace zamf_rt
