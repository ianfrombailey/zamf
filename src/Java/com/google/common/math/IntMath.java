package com.google.common.math;

import android.support.v4.view.accessibility.AccessibilityEventCompat;
import com.google.common.annotations.GwtCompatible;
import com.google.common.annotations.GwtIncompatible;
import com.google.common.annotations.VisibleForTesting;
import com.google.common.base.Preconditions;
import java.math.RoundingMode;

@GwtCompatible(emulated = true)
public final class IntMath {

    @VisibleForTesting
    static final int FLOOR_SQRT_MAX_INT = 46340;

    @VisibleForTesting
    static final int MAX_POWER_OF_SQRT2_UNSIGNED = -1257966797;

    @VisibleForTesting
    static final byte[] maxLog10ForLeadingZeros = {9, 9, 9, 8, 8, 8, 7, 7, 7, 6, 6, 6, 6, 5, 5, 5, 4, 4, 4, 3, 3, 3, 3, 2, 2, 2, 1, 1, 1, 0, 0, 0, 0};

    @VisibleForTesting
    static final int[] powersOf10 = {1, 10, 100, 1000, 10000, 100000, 1000000, 10000000, 100000000, 1000000000};

    @VisibleForTesting
    static final int[] halfPowersOf10 = {3, 31, 316, 3162, 31622, 316227, 3162277, 31622776, 316227766, Integer.MAX_VALUE};
    private static final int[] factorials = {1, 1, 2, 6, 24, 120, 720, 5040, 40320, 362880, 3628800, 39916800, 479001600};

    @VisibleForTesting
    static int[] biggestBinomials = {Integer.MAX_VALUE, Integer.MAX_VALUE, AccessibilityEventCompat.TYPE_VIEW_ACCESSIBILITY_FOCUS_CLEARED, 2345, 477, 193, 110, 75, 58, 49, 43, 39, 37, 35, 34, 34, 33};

    public static boolean isPowerOfTwo(int x) {
        return (((x + (-1)) & x) == 0) & (x > 0);
    }

    public static int log2(int x, RoundingMode mode) {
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
                return 32 - Integer.numberOfLeadingZeros(x - 1);
            case HALF_DOWN:
            case HALF_UP:
            case HALF_EVEN:
                int leadingZeros = Integer.numberOfLeadingZeros(x);
                int cmp = MAX_POWER_OF_SQRT2_UNSIGNED >>> leadingZeros;
                int logFloor = 31 - leadingZeros;
                return x > cmp ? logFloor + 1 : logFloor;
            default:
                throw new AssertionError();
        }
        return 31 - Integer.numberOfLeadingZeros(x);
    }

    @GwtIncompatible("need BigIntegerMath to adequately test")
    public static int log10(int x, RoundingMode mode) {
        MathPreconditions.checkPositive("x", x);
        int logFloor = log10Floor(x);
        int floorPow = powersOf10[logFloor];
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

    private static int log10Floor(int x) {
        int y = maxLog10ForLeadingZeros[Integer.numberOfLeadingZeros(x)];
        int sgn = (x - powersOf10[y]) >>> 31;
        return y - sgn;
    }

    @GwtIncompatible("failing tests")
    public static int pow(int b, int k) {
        MathPreconditions.checkNonNegative("exponent", k);
        switch (b) {
            case -2:
                if (k < 32) {
                    return (k & 1) == 0 ? 1 << k : -(1 << k);
                }
                return 0;
            case -1:
                return (k & 1) != 0 ? -1 : 1;
            case 0:
                return k == 0 ? 1 : 0;
            case 1:
                return 1;
            case 2:
                return k < 32 ? 1 << k : 0;
            default:
                int accum = 1;
                while (true) {
                    switch (k) {
                        case 0:
                            return accum;
                        case 1:
                            return b * accum;
                        default:
                            accum *= (k & 1) == 0 ? 1 : b;
                            b *= b;
                            k >>= 1;
                            break;
                    }
                }
        }
    }

    @GwtIncompatible("need BigIntegerMath to adequately test")
    public static int sqrt(int x, RoundingMode mode) {
        MathPreconditions.checkNonNegative("x", x);
        int sqrtFloor = sqrtFloor(x);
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
                int halfSquare = (sqrtFloor * sqrtFloor) + sqrtFloor;
                return !((halfSquare < 0) | (x <= halfSquare)) ? sqrtFloor + 1 : sqrtFloor;
            default:
                throw new AssertionError();
        }
    }

    private static int sqrtFloor(int x) {
        return (int) Math.sqrt(x);
    }

    public static int divide(int p, int q, RoundingMode mode) {
        Preconditions.checkNotNull(mode);
        if (q == 0) {
            throw new ArithmeticException("/ by zero");
        }
        int div = p / q;
        int rem = p - (q * div);
        if (rem == 0) {
            return div;
        }
        // signum is 1 if p and q have the same sign, else -1
        int signum = ((p ^ q) >> 31) | 1;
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
                int absRem = Math.abs(rem);
                int cmpRemToHalfDivisor = absRem - (Math.abs(q) - absRem);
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

    public static int mod(int x, int m) {
        if (m <= 0) {
            throw new ArithmeticException("Modulus " + m + " must be > 0");
        }
        int result = x % m;
        return result >= 0 ? result : result + m;
    }

    public static int gcd(int a, int b) {
        MathPreconditions.checkNonNegative("a", a);
        MathPreconditions.checkNonNegative("b", b);
        if (a == 0) {
            return b;
        }
        if (b != 0) {
            int aTwos = Integer.numberOfTrailingZeros(a);
            int a2 = a >> aTwos;
            int bTwos = Integer.numberOfTrailingZeros(b);
            int b2 = b >> bTwos;
            while (a2 != b2) {
                int delta = a2 - b2;
                int minDeltaOrZero = delta & (delta >> 31);
                int a3 = (delta - minDeltaOrZero) - minDeltaOrZero;
                b2 += minDeltaOrZero;
                a2 = a3 >> Integer.numberOfTrailingZeros(a3);
            }
            return a2 << Math.min(aTwos, bTwos);
        }
        return a;
    }

    public static int checkedAdd(int a, int b) {
        long result = ((long) a) + ((long) b);
        MathPreconditions.checkNoOverflow(result == ((long) ((int) result)));
        return (int) result;
    }

    public static int checkedSubtract(int a, int b) {
        long result = ((long) a) - ((long) b);
        MathPreconditions.checkNoOverflow(result == ((long) ((int) result)));
        return (int) result;
    }

    public static int checkedMultiply(int a, int b) {
        long result = ((long) a) * ((long) b);
        MathPreconditions.checkNoOverflow(result == ((long) ((int) result)));
        return (int) result;
    }

    public static int checkedPow(int b, int k) {
        MathPreconditions.checkNonNegative("exponent", k);
        switch (b) {
            case -2:
                MathPreconditions.checkNoOverflow(k < 32);
                return (k & 1) == 0 ? 1 << k : (-1) << k;
            case -1:
                return (k & 1) != 0 ? -1 : 1;
            case 0:
                return k == 0 ? 1 : 0;
            case 1:
                return 1;
            case 2:
                MathPreconditions.checkNoOverflow(k < 31);
                return 1 << k;
            default:
                int accum = 1;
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
                                MathPreconditions.checkNoOverflow((b <= FLOOR_SQRT_MAX_INT) & (-46340 <= b));
                                b *= b;
                            }
                            break;
                    }
                }
        }
    }

    public static int factorial(int n) {
        MathPreconditions.checkNonNegative("n", n);
        return n < factorials.length ? factorials[n] : Integer.MAX_VALUE;
    }

    @GwtIncompatible("need BigIntegerMath to adequately test")
    public static int binomial(int n, int k) {
        MathPreconditions.checkNonNegative("n", n);
        MathPreconditions.checkNonNegative("k", k);
        Preconditions.checkArgument(k <= n, "k (%s) > n (%s)", Integer.valueOf(k), Integer.valueOf(n));
        if (k > (n >> 1)) {
            k = n - k;
        }
        if (k >= biggestBinomials.length || n > biggestBinomials[k]) {
            return Integer.MAX_VALUE;
        }
        switch (k) {
            case 0:
                return 1;
            case 1:
                return n;
            default:
                long result = 1;
                for (int i = 0; i < k; i++) {
                    result = (result * ((long) (n - i))) / ((long) (i + 1));
                }
                return (int) result;
        }
    }

    public static int mean(int x, int y) {
        return (x & y) + ((x ^ y) >> 1);
    }

    private IntMath() {
    }
}
