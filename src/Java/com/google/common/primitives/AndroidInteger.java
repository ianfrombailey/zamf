package com.google.common.primitives;

import com.google.common.base.Preconditions;

final class AndroidInteger {
    static Integer tryParse(String string) {
        return tryParse(string, 10);
    }

    static Integer tryParse(String string, int radix) {
        Preconditions.checkNotNull(string);
        Preconditions.checkArgument(radix >= 2, "Invalid radix %s, min radix is %s", Integer.valueOf(radix), 2);
        Preconditions.checkArgument(radix <= 36, "Invalid radix %s, max radix is %s", Integer.valueOf(radix), 36);
        int length = string.length();
        int i = 0;
        if (length == 0) {
            return null;
        }
        boolean negative = string.charAt(0) == '-';
        if (negative && (i = 0 + 1) == length) {
            return null;
        }
        return tryParse(string, i, radix, negative);
    }

    private static Integer tryParse(String string, int offset, int radix, boolean negative) {
        int next;
        int max = Integer.MIN_VALUE / radix;
        int result = 0;
        int length = string.length();
        int offset2 = offset;
        while (offset2 < length) {
            int offset3 = offset2 + 1;
            int digit = Character.digit(string.charAt(offset2), radix);
            if (digit == -1 || max > result || (next = (result * radix) - digit) > result) {
                return null;
            }
            result = next;
            offset2 = offset3;
        }
        if (!negative && (result = -result) < 0) {
            return null;
        }
        if (result > Integer.MAX_VALUE || result < Integer.MIN_VALUE) {
            return null;
        }
        return Integer.valueOf(result);
    }

    private AndroidInteger() {
    }
}
