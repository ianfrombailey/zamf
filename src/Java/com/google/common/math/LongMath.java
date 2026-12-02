package com.google.common.math;

import com.google.common.annotations.GwtCompatible;
import com.google.common.annotations.GwtIncompatible;
import com.google.common.annotations.VisibleForTesting;
import com.google.common.base.Ascii;
import com.google.common.base.Preconditions;
import java.math.RoundingMode;

@GwtCompatible(emulated = true)
public final class LongMath {

    @VisibleForTesting
    @GwtIncompatible("TODO")
    static final long FLOOR_SQRT_MAX_LONG = 3037000499L;

    @VisibleForTesting
    static final long MAX_POWER_OF_SQRT2_UNSIGNED = -5402926248376769404L;

    @VisibleForTesting
    static final byte[] maxLog10ForLeadingZeros = {19, Ascii.DC2, Ascii.DC2, Ascii.DC2, Ascii.DC2, 17, 17, 17, Ascii.DLE, Ascii.DLE, Ascii.DLE, Ascii.SI, Ascii.SI, Ascii.SI, Ascii.SI, Ascii.SO, Ascii.SO, Ascii.SO, Ascii.CR, Ascii.CR, Ascii.CR, Ascii.FF, Ascii.FF, Ascii.FF, Ascii.FF, Ascii.VT, Ascii.VT, Ascii.VT, 10, 10, 10, 9, 9, 9, 9, 8, 8, 8, 7, 7, 7, 6, 6, 6, 6, 5, 5, 5, 4, 4, 4, 3, 3, 3, 3, 2, 2, 2, 1, 1, 1, 0, 0, 0};

    @VisibleForTesting
    @GwtIncompatible("TODO")
    static final long[] powersOf10 = {1, 10, 100, 1000, 10000, 100000, 1000000, 10000000, 100000000, 1000000000, 10000000000L, 100000000000L, 1000000000000L, 10000000000000L, 100000000000000L, 1000000000000000L, 10000000000000000L, 100000000000000000L, 1000000000000000000L};

    @VisibleForTesting
    @GwtIncompatible("TODO")
    static final long[] halfPowersOf10 = {3, 31, 316, 3162, 31622, 316227, 3162277, 31622776, 316227766, 3162277660L, 31622776601L, 316227766016L, 3162277660168L, 31622776601683L, 316227766016837L, 3162277660168379L, 31622776601683793L, 316227766016837933L, 3162277660168379331L};
    static final long[] factorials = {1, 1, 2, 6, 24, 120, 720, 5040, 40320, 362880, 3628800, 39916800, 479001600, 6227020800L, 87178291200L, 1307674368000L, 20922789888000L, 355687428096000L, 6402373705728000L, 121645100408832000L, 2432902008176640000L};
    static final int[] biggestBinomials = {Integer.MAX_VALUE, Integer.MAX_VALUE, Integer.MAX_VALUE, 3810779, 121977, 16175, 4337, 1733, 887, 534, 361, 265, 206, 169, 143, 125, 111, 101, 94, 88, 83, 79, 76, 74, 72, 70, 69, 68, 67, 67, 66, 66, 66, 66};

    @VisibleForTesting
    static final int[] biggestSimpleBinomials = {Integer.MAX_VALUE, Integer.MAX_VALUE, Integer.MAX_VALUE, 2642246, 86251, 11724, 3218, 1313, 684, 419, 287, 214, 169, 139, 119, 105, 95, 87, 81, 76, 73, 70, 68, 66, 64, 63, 62, 62, 61, 61, 61};

    public static boolean isPowerOfTwo(long x) {
        return (((x - 1) & x) == 0) & (x > 0);
    }

    public static int log2(long x, RoundingMode mode) {
        MathPreconditions.checkPositive("x", x);
        switch (mode) {
            case UNNECESSARY:
                MathPreconditions.checkRoundingUnnecessary(isPowerOfTwo(x));
                break;
            case DOWN:
            case FLOOR:
                break;
            case UP:
            case CEILING:
                return 64 - Long.numberOfLeadingZeros(x - 1);
            case HALF_DOWN:
            case HALF_UP:
            case HALF_EVEN:
                int leadingZeros = Long.numberOfLeadingZeros(x);
                long cmp = MAX_POWER_OF_SQRT2_UNSIGNED >>> leadingZeros;
                int logFloor = 63 - leadingZeros;
                return x > cmp ? logFloor + 1 : logFloor;
            default:
                throw new AssertionError("impossible");
        }
        return 63 - Long.numberOfLeadingZeros(x);
    }

    @GwtIncompatible("TODO")
    public static int log10(long x, RoundingMode mode) {
        MathPreconditions.checkPositive("x", x);
        if (fitsInInt(x)) {
            return IntMath.log10((int) x, mode);
        }
        int logFloor = log10Floor(x);
        long floorPow = powersOf10[logFloor];
        switch (mode) {
            case UNNECESSARY:
                MathPreconditions.checkRoundingUnnecessary(x == floorPow);
                return logFloor;
            case DOWN:
            case FLOOR:
                return logFloor;
            case UP:
            case CEILING:
                return x != floorPow ? logFloor + 1 : logFloor;
            case HALF_DOWN:
            case HALF_UP:
            case HALF_EVEN:
                return x > halfPowersOf10[logFloor] ? logFloor + 1 : logFloor;
            default:
                throw new AssertionError();
        }
    }

    @GwtIncompatible("TODO")
    static int log10Floor(long x) {
        int y = maxLog10ForLeadingZeros[Long.numberOfLeadingZeros(x)];
        long sgn = (x - powersOf10[y]) >>> 63;
        return y - ((int) sgn);
    }

    @GwtIncompatible("TODO")
    public static long pow(long b, int k) {
        MathPreconditions.checkNonNegative("exponent", k);
        if (-2 <= b && b <= 2) {
            switch ((int) b) {
                case -2:
                    if (k < 64) {
                        return (k & 1) == 0 ? 1 << k : -(1 << k);
                    }
                    return 0L;
                case -1:
                    return (k & 1) != 0 ? -1L : 1L;
                case 0:
                    return k == 0 ? 1L : 0L;
                case 1:
                    return 1L;
                case 2:
                    return k < 64 ? 1 << k : 0L;
                default:
                    throw new AssertionError();
            }
        }
        long accum = 1;
        while (true) {
            switch (k) {
                case 0:
                    return accum;
                case 1:
                    return accum * b;
                default:
                    accum *= (k & 1) == 0 ? 1L : b;
                    b *= b;
                    k >>= 1;
                    break;
            }
        }
    }

    @GwtIncompatible("TODO")
    public static long sqrt(long x, RoundingMode mode) {
        MathPreconditions.checkNonNegative("x", x);
        if (fitsInInt(x)) {
            return IntMath.sqrt((int) x, mode);
        }
        long sqrtFloor = sqrtFloor(x);
        switch (mode) {
            case UNNECESSARY:
                MathPreconditions.checkRoundingUnnecessary(sqrtFloor * sqrtFloor == x);
                return sqrtFloor;
            case DOWN:
            case FLOOR:
                return sqrtFloor;
            case UP:
            case CEILING:
                return sqrtFloor * sqrtFloor != x ? sqrtFloor + 1 : sqrtFloor;
            case HALF_DOWN:
            case HALF_UP:
            case HALF_EVEN:
                long halfSquare = (sqrtFloor * sqrtFloor) + sqrtFloor;
                return !((halfSquare < 0) | ((halfSquare > x ? 1 : (halfSquare == x ? 0 : -1)) >= 0)) ? sqrtFloor + 1 : sqrtFloor;
            default:
                throw new AssertionError();
        }
    }

    @GwtIncompatible("TODO")
    private static long sqrtFloor(long x) {
        long guess = (long) Math.sqrt(x);
        long guessSquared = guess * guess;
        if (x - guessSquared >= guess + guess + 1) {
            return guess + 1;
        }
        if (x < guessSquared) {
            return guess - 1;
        }
        return guess;
    }

    public static long divide(long p, long q, RoundingMode mode) {
        Preconditions.checkNotNull(mode);
        long div = p / q;
        long rem = p - (q * div);
        if (rem == 0) {
            return div;
        }
        // signum is 1 if p and q have the same sign, else -1
        int signum = ((int) ((p ^ q) >> 63)) | 1;
        boolean increment;
        switch (mode) {
            case UNNECESSARY:
                MathPreconditions.checkRoundingUnnecessary(rem == 0);
                // fall through
            case DOWN:
                increment = false;
                break;
            case FLOOR:
                increment = signum < 0;
                break;
            case UP:
                increment = true;
                break;
            case CEILING:
                increment = signum > 0;
                break;
            case HALF_DOWN:
            case HALF_UP:
            case HALF_EVEN:
                long absRem = Math.abs(rem);
                long cmpRemToHalfDivisor = absRem - (Math.abs(q) - absRem);
                if (cmpRemToHalfDivisor == 0) {
                    increment = mode == RoundingMode.HALF_UP | ((1 & div) != 0 & mode == RoundingMode.HALF_EVEN);
                } else {
                    increment = cmpRemToHalfDivisor > 0;
                }
                break;
            default:
                throw new AssertionError();
        }
        return increment ? div + signum : div;
    }

    @GwtIncompatible("TODO")
    public static int mod(long x, int m) {
        return (int) mod(x, (long) m);
    }

    @GwtIncompatible("TODO")
    public static long mod(long x, long m) {
        if (m <= 0) {
            throw new ArithmeticException("Modulus " + m + " must be > 0");
        }
        long result = x % m;
        return result >= 0 ? result : result + m;
    }

    public static long gcd(long a, long b) {
        MathPreconditions.checkNonNegative("a", a);
        MathPreconditions.checkNonNegative("b", b);
        if (a == 0) {
            return b;
        }
        if (b != 0) {
            int aTwos = Long.numberOfTrailingZeros(a);
            long a2 = a >> aTwos;
            int bTwos = Long.numberOfTrailingZeros(b);
            long b2 = b >> bTwos;
            while (a2 != b2) {
                long delta = a2 - b2;
                long minDeltaOrZero = delta & (delta >> 63);
                long a3 = (delta - minDeltaOrZero) - minDeltaOrZero;
                b2 += minDeltaOrZero;
                a2 = a3 >> Long.numberOfTrailingZeros(a3);
            }
            return a2 << Math.min(aTwos, bTwos);
        }
        return a;
    }

    @GwtIncompatible("TODO")
    public static long checkedAdd(long a, long b) {
        long result = a + b;
        MathPreconditions.checkNoOverflow(((a ^ result) >= 0) | ((a ^ b) < 0));
        return result;
    }

    @GwtIncompatible("TODO")
    public static long checkedSubtract(long a, long b) {
        long result = a - b;
        MathPreconditions.checkNoOverflow(((a ^ result) >= 0) | ((a ^ b) >= 0));
        return result;
    }

    @GwtIncompatible("TODO")
    public static long checkedMultiply(long a, long b) {
        int leadingZeros = Long.numberOfLeadingZeros(a) + Long.numberOfLeadingZeros(a ^ (-1)) + Long.numberOfLeadingZeros(b) + Long.numberOfLeadingZeros(b ^ (-1));
        if (leadingZeros > 65) {
            return a * b;
        }
        MathPreconditions.checkNoOverflow(leadingZeros >= 64);
        MathPreconditions.checkNoOverflow((b != Long.MIN_VALUE) | (a >= 0));
        long result = a * b;
        MathPreconditions.checkNoOverflow(a == 0 || result / a == b);
        return result;
    }

    @GwtIncompatible("TODO")
    public static long checkedPow(long b, int k) {
        MathPreconditions.checkNonNegative("exponent", k);
        if ((b <= 2) & (b >= -2)) {
            switch ((int) b) {
                case -2:
                    MathPreconditions.checkNoOverflow(k < 64);
                    return (k & 1) == 0 ? 1 << k : (-1) << k;
                case -1:
                    return (k & 1) != 0 ? -1L : 1L;
                case 0:
                    return k == 0 ? 1L : 0L;
                case 1:
                    return 1L;
                case 2:
                    MathPreconditions.checkNoOverflow(k < 63);
                    return 1 << k;
                default:
                    throw new AssertionError();
            }
        }
        long accum = 1;
        while (true) {
            switch (k) {
                case 0:
                    return accum;
                case 1:
                    return checkedMultiply(accum, b);
                default:
                    if ((k & 1) != 0) {
                        accum = checkedMultiply(accum, b);
                    }
                    k >>= 1;
                    if (k > 0) {
                        MathPreconditions.checkNoOverflow(b <= FLOOR_SQRT_MAX_LONG);
                        b *= b;
                    }
                    break;
            }
        }
    }

    @GwtIncompatible("TODO")
    public static long factorial(int n) {
        MathPreconditions.checkNonNegative("n", n);
        if (n < factorials.length) {
            return factorials[n];
        }
        return Long.MAX_VALUE;
    }

    public static long binomial(int n, int k) {
        MathPreconditions.checkNonNegative("n", n);
        MathPreconditions.checkNonNegative("k", k);
        Preconditions.checkArgument(k <= n, "k (%s) > n (%s)", Integer.valueOf(k), Integer.valueOf(n));
        if (k > (n >> 1)) {
            k = n - k;
        }
        switch (k) {
            case 0:
                return 1L;
            case 1:
                return n;
            default:
                if (n < factorials.length) {
                    return factorials[n] / (factorials[k] * factorials[n - k]);
                }
                if (k >= biggestBinomials.length || n > biggestBinomials[k]) {
                    return Long.MAX_VALUE;
                }
                if (k < biggestSimpleBinomials.length && n <= biggestSimpleBinomials[k]) {
                    long result = n;
                    int n2 = n - 1;
                    for (int i = 2; i <= k; i++) {
                        result = (result * ((long) n2)) / ((long) i);
                        n2--;
                    }
                    return result;
                }
                int nBits = log2(n, RoundingMode.CEILING);
                long result2 = 1;
                long numerator = n;
                long denominator = 1;
                int numeratorBits = nBits;
                int i2 = 2;
                int n3 = n - 1;
                while (i2 <= k) {
                    if (numeratorBits + nBits < 63) {
                        numerator *= (long) n3;
                        denominator *= (long) i2;
                        numeratorBits += nBits;
                    } else {
                        result2 = multiplyFraction(result2, numerator, denominator);
                        numerator = n3;
                        denominator = i2;
                        numeratorBits = nBits;
                    }
                    i2++;
                    n3--;
                }
                return multiplyFraction(result2, numerator, denominator);
        }
    }

    static long multiplyFraction(long x, long numerator, long denominator) {
        if (x == 1) {
            return numerator / denominator;
        }
        long commonDivisor = gcd(x, denominator);
        return (numerator / (denominator / commonDivisor)) * (x / commonDivisor);
    }

    @GwtIncompatible("TODO")
    static boolean fitsInInt(long x) {
        return ((long) ((int) x)) == x;
    }

    public static long mean(long x, long y) {
        return (x & y) + ((x ^ y) >> 1);
    }

    private LongMath() {
    }
}
