// value printing helpers for the observing hud elements (bloo/bl_util.h).
#pragma once

#include "bl.h"
#include "bl_func.h"

template <class T> struct printFunctor;
template <class T> struct printFunctorFmt;

template <> struct printFunctor<char*> {
    // 0015b10c
    static int printf(char* dst, u32 size, const char* value, int unused)
    {
        L_BlStrCpy(dst, "", size, __FILE__, __LINE__);
        return BlStrPrintf(__FILE__, __LINE__, dst, size, "%s", value);
    }
};

template <> struct printFunctor<u32> {
    // 00195284
    static int printf(char* dst, u32 size, u32 value, int unused)
    {
        L_BlStrCpy(dst, "", size, __FILE__, __LINE__);
        return BlStrPrintf(__FILE__, __LINE__, dst, size, "%u", value);
    }
};

template <> struct printFunctor<int> {
    // 001952d8: descriptive writes the short form (1.2k).
    static int printf(char* dst, u32 size, int value, int descriptive)
    {
        if (descriptive == 0) {
            L_BlStrCpy(dst, "", size, __FILE__, __LINE__);
            return BlStrPrintf(__FILE__, __LINE__, dst, size, "%d", value);
        }
        BlIntToDescriptiveShort(dst, size, value);
        return 0;
    }
};

template <> struct printFunctorFmt<char*> {
    // 0015b160
    static int printf(char* dst, const char* format, u32 size, const char* value, int unused)
    {
        L_BlStrCpy(dst, "", size, __FILE__, __LINE__);
        return BlStrPrintf(__FILE__, __LINE__, dst, size, format, value);
    }
};

template <> struct printFunctorFmt<u32> {
    // 00195344
    static int printf(char* dst, const char* format, u32 size, u32 value, int unused)
    {
        L_BlStrCpy(dst, "", size, __FILE__, __LINE__);
        return BlStrPrintf(__FILE__, __LINE__, dst, size, format, value);
    }
};

template <> struct printFunctorFmt<int> {
    // 00195390
    static int printf(char* dst, const char* format, u32 size, int value, int unused)
    {
        L_BlStrCpy(dst, "", size, __FILE__, __LINE__);
        return BlStrPrintf(__FILE__, __LINE__, dst, size, format, value);
    }
};
