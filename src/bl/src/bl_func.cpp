#include "bl_func.h"

#include "GLES2/gl2.h"
#include "bl_graphics.h"
#include "jni.h"

#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <pthread.h>
#include <sys/time.h>
#include <strings.h>
#include <unistd.h>

// 003fe758
static const char* s_anchorNames[] = {
    "top-left",
    "top",
    "top-right",
    "left",
    "center",
    "right",
    "bottom-left",
    "bottom",
    "bottom-right",
};

// 0038a350
static const u32 s_bitsPerPixel[] = {8, 24, 32, 16, 16, 16};

// 003fe77c
static const char* s_pixelFormatNames[] = {
    "a_8",
    "rgb_888",
    "rgba_8888",
    "rgb_565",
    "rgba_5551",
    "rgba_4444",
};

extern JavaVM* s_pBlJNI_Vm;
extern jobject s_BlJNI_jobj;

// 00403ab4: set by the file's static initializer (00113c28, _INIT_12 at 00113c58)
static pthread_t s_mainThread = pthread_self();
// 00403a30
char s_contryCode[128];
// 00403ab0
int s_contryCodeCached;
// 003fe754: above 2 means not asked yet
static int s_currentMarketType = 3;
// 00403ab8: the game time offset in whole seconds, milliseconds and as given
static s32 s_timeOffsetSeconds;
// 00403ac0
static f64 s_timeOffset;
// 00403ac8
static s32 s_timeOffsetMs;

// 0010fb88
u32 BlWordAlignOffset(u32 offset)
{
    return (offset + 3) & ~3u;
}

// 0010fb9c
int BlStrCaseCmp(const char* a, const char* b)
{
    return strcasecmp(a, b);
}

// 0010fbb8
blAnchor BlAnchorFromName(const char* name)
{
    for (u32 i = 0; i < 9; i++) {
        if (BlStrCmp(s_anchorNames[i], name) == 0)
            return static_cast<blAnchor>(i);
    }
    return kBlAnchorTopLeft;
}

// 0010fc0c
blAnchor BlAnchorFromNameHash(u32 hash)
{
    for (u32 i = 0; i < 9; i++) {
        if (BlHash(s_anchorNames[i]) == hash)
            return static_cast<blAnchor>(i);
    }
    return kBlAnchorTopLeft;
}

// 003fe794
static const char* s_errorDescs[] = {
    "success",
    "unknown",
    "out of memory",
    "out of space",
    "bad operation",
    "end of file",
    "not a BL file",
    "bad data code",
    "bad version",
    "bad hash",
    "file not found",
    "bad handle",
    "bad data",
    "item not found",
    "Network Error: General",
    "Network Error: Bad Response",
    "Network Error: 404",
    "Network Error: Malformed URL",
    "Network Error: Host Not Found",
    "Network Error: Timed Out",
    "Network Error: Socket Died",
    "file is too old",
    "bad timestamp",
    "Duplicate",
    "???",
};

// 0010fc60
const char* BlGetErrorDesc(blErrorCode error)
{
    return s_errorDescs[error];
}

// 0010fc78
char* BlStrGetExtension(char* path)
{
    return BlStrGetLastCharOccurrence(path, '.');
}

// 0010fc90
void BlSetMainThread()
{
    s_mainThread = pthread_self();
}

// 0010fca8
int BlIsInMainThread()
{
    return pthread_equal(s_mainThread, pthread_self());
}

// 0010fcc8: the process id stands in for a thread id.
int BlGetThreadId()
{
    return getpid();
}

// 0010fcd4: the last '/' or '\\'
char* BlStrGetLastPathDelimOccurrence(char* path)
{
    char* last = nullptr;
    while (*path != '\0') {
        if (*path == '/' || *path == '\\')
            last = path;
        path++;
    }
    return last;
}

// 0010fd10
char* BlStrGetLastCharOccurrence(char* text, char c)
{
    char* last = nullptr;
    while (*text != '\0') {
        if (c == *text)
            last = text;
        text++;
    }
    return last;
}

// 0010fd50
char* BlStrGetFirstCharOccurrence(char* text, char c)
{
    while (*text != '\0') {
        if (c == *text)
            return text;
        text++;
    }
    return nullptr;
}

// arm gives 0 for a shift of 32 or more; c does not.
static u32 L_NibbleMask(u32 index)
{
    return index < 8 ? 0xfu << (index * 4) : 0;
}

// 0010fd8c: reads up to 8 hex digits (after an optional "0x") into nibbles 0..7 in reading order, filling the
// nibbles past the end of the string (and those of non-hex characters) from fill, then swaps the two nibbles of
// every byte. lowercase letters are taken as anything from 'A' to 'f' that is not 'A'-'F', as in the original.
u32 BlHexStringToInt(const char* text, u32 fill)
{
    u32 value = 0;
    const char* p = text;
    if (p[0] == '0' && p[1] == 'x')
        p += 2;
    for (u32 i = 0; i < 8; i++) {
        if (*p == '\0') {
            for (; i < 8; i++)
                value |= L_NibbleMask(i) & fill;
        }
        if (*p > '0' - 1 && *p <= '9')
            value |= static_cast<u32>(*p - '0') << (i * 4);
        else if (*p > 'A' - 1 && *p <= 'F')
            value |= static_cast<u32>(*p - 'A' + 10) << (i * 4);
        else if (*p > 'A' - 1 && *p <= 'f')
            value |= static_cast<u32>(*p - 'a' + 10) << (i * 4);
        else
            value |= L_NibbleMask(i) & fill;
        p++;
    }
    u32 high = value >> 28 << 28;
    u32 low = value & 0x0f000000;
    value = (high >> 4 | low << 4) | (value << 8 >> 8);
    high = value & 0x00f00000;
    low = value & 0x000f0000;
    value = (high >> 4 | low << 4) | (value & 0xff00ffff);
    high = value & 0x0000f000;
    low = value & 0x00000f00;
    value = (high >> 4 | low << 4) | (value & 0xffff00ff);
    high = value & 0x000000f0;
    low = value & 0x0000000f;
    value = (high >> 4 | low << 4) | (value & ~0xffu);
    return value;
}

// 0010ff48: writes up to size characters and then the terminator, so dst needs size + 1 bytes.
void BlStrToLower(char* dst, const char* src, u32 size)
{
    u32 i = 0;
    while (src[i] != '\0' && i < size) {
        if (src[i] > 'A' - 1 && src[i] <= 'Z')
            dst[i] = src[i] + 0x20;
        else
            dst[i] = src[i];
        i++;
    }
    dst[i] = '\0';
}

// 0010ffc8: as BlStrToLower.
void BlStrToUpper(char* dst, const char* src, u32 size)
{
    u32 i = 0;
    while (src[i] != '\0' && i < size) {
        if (src[i] > 'a' - 1 && src[i] <= 'z')
            dst[i] = src[i] - 0x20;
        else
            dst[i] = src[i];
        i++;
    }
    dst[i] = '\0';
}

// 00110048: true when some '.' in path starts exactly the extension (which includes its dot).
bool BlStrMatchesExtension(const char* path, const char* extension)
{
    while (*path != '\0') {
        if (*path == '.' && BlStrCmp(path, extension) == 0)
            return true;
        path++;
    }
    return false;
}

// 00110094
u32 BlCalcBitsPerPixel(blPixelFormat format)
{
    return s_bitsPerPixel[format];
}

// 001100ac
bool BlPixelFormatIsByteAligned(blPixelFormat format)
{
    return true;
}

// 001100b8
u32 BlCalcPixelRowStride(blPixelFormat format, u32 width)
{
    u32 bytes = BlCalcBitsPerPixel(format) * width >> 3;
    return BlWordAlignOffset(bytes);
}

// 001100e4
u32 BlCalcPixelBufferSz(blPixelFormat format, u32 width, u32 height)
{
    return BlCalcPixelRowStride(format, width) * height;
}

// 00110108
blPixelFormat BlGetPixelFormatFromName(const char* name)
{
    for (u32 i = 0; i < 6; i++) {
        if (BlStrCaseCmp(name, s_pixelFormatNames[i]) == 0)
            return static_cast<blPixelFormat>(i);
    }
    return kBlPixelFormatUnknown;
}

// 0011015c
const char* BlGetPixelFormatName(blPixelFormat format)
{
    return s_pixelFormatNames[format];
}

// 00110174
u32 BlNextPO2(u32 value)
{
    value--;
    value |= value >> 1;
    value |= value >> 2;
    value |= value >> 4;
    value |= value >> 8;
    value |= value >> 16;
    return value + 1;
}

// 001101bc
void BlClampVec(blVec2& vec)
{
    vec.x = static_cast<f32>(BlRound(vec.x));
    vec.y = static_cast<f32>(BlRound(vec.y));
}

// 001101f8
int BlGetMaxTextureSize()
{
    GLint size;
    glGetIntegerv(GL_MAX_TEXTURE_SIZE, &size);
    return size;
}

// 00110214: the largest unit only, counted one up (a part unit counts as a whole one).
void BlSecondsDurationInFriendlyVeryShortPlusOne(char* text, u32 size, u32 seconds)
{
    u32 years = 0;
    u32 days = 0;
    u32 hours = 0;
    u32 minutes = 0;
    for (; seconds >= 31536000; seconds -= 31536000)
        years++;
    for (; seconds >= 86400; seconds -= 86400)
        days++;
    for (; seconds >= 3600; seconds -= 3600)
        hours++;
    for (; seconds >= 60; seconds -= 60)
        minutes++;
    if (years != 0)
        years++;
    if (days != 0)
        days++;
    if (hours != 0)
        hours++;
    if (minutes != 0)
        minutes++;
    if (years != 0)
        BlStrPrintf(__FILE__, __LINE__, text, size, "%d year%s", years, years < 2 ? "" : "s");
    else if (days != 0)
        BlStrPrintf(__FILE__, __LINE__, text, size, "%d day%s", days, days < 2 ? "" : "s");
    else if (hours != 0)
        BlStrPrintf(__FILE__, __LINE__, text, size, "%d hour%s", hours, hours < 2 ? "" : "s");
    else if (minutes != 0)
        BlStrPrintf(__FILE__, __LINE__, text, size, "%d min%s", minutes, minutes < 2 ? "" : "s");
    else
        BlStrPrintf(__FILE__, __LINE__, text, size, "%d sec%s", seconds, seconds == 1 ? "" : "s");
}

// 00110478: the largest unit only.
void BlSecondsDurationInFriendlyVeryShort(char* text, u32 size, u32 seconds)
{
    u32 years = 0;
    u32 days = 0;
    u32 hours = 0;
    u32 minutes = 0;
    for (; seconds >= 31536000; seconds -= 31536000)
        years++;
    for (; seconds >= 86400; seconds -= 86400)
        days++;
    for (; seconds >= 3600; seconds -= 3600)
        hours++;
    for (; seconds >= 60; seconds -= 60)
        minutes++;
    if (years != 0)
        BlStrPrintf(__FILE__, __LINE__, text, size, "%d year%s", years, years < 2 ? "" : "s");
    else if (days != 0)
        BlStrPrintf(__FILE__, __LINE__, text, size, "%d day%s", days, days < 2 ? "" : "s");
    else if (hours != 0)
        BlStrPrintf(__FILE__, __LINE__, text, size, "%d hr%s", hours, hours < 2 ? "" : "s");
    else if (minutes != 0)
        BlStrPrintf(__FILE__, __LINE__, text, size, "%d min%s", minutes, minutes < 2 ? "" : "s");
    else
        BlStrPrintf(__FILE__, __LINE__, text, size, "%d sec%s", seconds, seconds == 1 ? "" : "s");
}

// 001106ac: the two largest units, one letter each ("2d 5h").
void BlSecondsDurationInFriendlyReallyShort(char* text, u32 size, u32 seconds)
{
    int years = 0;
    int days = 0;
    int hours = 0;
    int minutes = 0;
    for (; seconds >= 31536000; seconds -= 31536000)
        years++;
    for (; seconds >= 86400; seconds -= 86400)
        days++;
    for (; seconds >= 3600; seconds -= 3600)
        hours++;
    for (; seconds >= 60; seconds -= 60)
        minutes++;
    if (years != 0) {
        if (days != 0)
            BlStrPrintf(__FILE__, __LINE__, text, size, "%dy %dd", years, days);
        else
            BlStrPrintf(__FILE__, __LINE__, text, size, "%dy", years);
    } else if (days != 0) {
        if (hours != 0)
            BlStrPrintf(__FILE__, __LINE__, text, size, "%dd %dh", days, hours);
        else
            BlStrPrintf(__FILE__, __LINE__, text, size, "%dd", days);
    } else if (hours != 0) {
        if (minutes != 0)
            BlStrPrintf(__FILE__, __LINE__, text, size, "%dh %dm", hours, minutes);
        else
            BlStrPrintf(__FILE__, __LINE__, text, size, "%dh", hours);
    } else if (minutes != 0) {
        if (seconds != 0)
            BlStrPrintf(__FILE__, __LINE__, text, size, "%dm %ds", minutes, seconds);
        else
            BlStrPrintf(__FILE__, __LINE__, text, size, "%dm", minutes);
    } else {
        BlStrPrintf(__FILE__, __LINE__, text, size, "%ds", seconds);
    }
}

// 00110914: the two largest units, in words.
void BlSecondsDurationInFriendlyShort(char* text, u32 size, u32 seconds)
{
    u32 years = 0;
    u32 days = 0;
    u32 hours = 0;
    u32 minutes = 0;
    for (; seconds >= 31536000; seconds -= 31536000)
        years++;
    for (; seconds >= 86400; seconds -= 86400)
        days++;
    for (; seconds >= 3600; seconds -= 3600)
        hours++;
    for (; seconds >= 60; seconds -= 60)
        minutes++;
    if (years != 0) {
        if (days != 0)
            BlStrPrintf(__FILE__, __LINE__, text, size, "%d year%s %d day%s", years, years < 2 ? "" : "s", days,
                days < 2 ? "" : "s");
        else
            BlStrPrintf(__FILE__, __LINE__, text, size, "%d year%s", years, years < 2 ? "" : "s");
    } else if (days != 0) {
        if (hours != 0)
            BlStrPrintf(__FILE__, __LINE__, text, size, "%d day%s %d hour%s", days, days < 2 ? "" : "s", hours,
                hours < 2 ? "" : "s");
        else
            BlStrPrintf(__FILE__, __LINE__, text, size, "%d day%s", days, days < 2 ? "" : "s");
    } else if (hours != 0) {
        if (minutes != 0)
            BlStrPrintf(__FILE__, __LINE__, text, size, "%d hour%s %d min%s", hours, hours < 2 ? "" : "s", minutes,
                minutes < 2 ? "" : "s");
        else
            BlStrPrintf(__FILE__, __LINE__, text, size, "%d hour%s", hours, hours < 2 ? "" : "s");
    } else if (minutes != 0) {
        if (seconds != 0)
            BlStrPrintf(__FILE__, __LINE__, text, size, "%d min%s %d sec%s", minutes, minutes < 2 ? "" : "s",
                seconds, seconds < 2 ? "" : "s");
        else
            BlStrPrintf(__FILE__, __LINE__, text, size, "%d min%s", minutes, minutes < 2 ? "" : "s");
    } else {
        BlStrPrintf(__FILE__, __LINE__, text, size, "%d second%s", seconds, seconds == 1 ? "" : "s");
    }
}

// 00110d1c: "m:ss" or "h:mm:ss".
void BlSecondsDurationInFriendlySuperShort(char* text, u32 size, u32 seconds)
{
    u32 hours = 0;
    u32 minutes = 0;
    for (; seconds >= 3600; seconds -= 3600)
        hours++;
    for (; seconds >= 60; seconds -= 60)
        minutes++;
    if (hours != 0)
        BlStrPrintf(__FILE__, __LINE__, text, size, "%d:%02d:%02d", hours, minutes, seconds);
    else
        BlStrPrintf(__FILE__, __LINE__, text, size, "%d:%02d", minutes, seconds);
}

// 00110de0
void BlSecondsDurationInShort(char* text, u32 size, u32 seconds)
{
    u32 hours = 0;
    u32 minutes = 0;
    for (; seconds >= 3600; seconds -= 3600)
        hours++;
    for (; seconds >= 60; seconds -= 60)
        minutes++;
    if (hours >= 8)
        BlStrPrintf(__FILE__, __LINE__, text, size, "%02d hrs", hours);
    else if (hours == 0 || minutes >= 60)
        BlStrPrintf(__FILE__, __LINE__, text, size, "%02d min", minutes);
    else
        BlStrPrintf(__FILE__, __LINE__, text, size, "%01d hrs %02d min", hours, minutes);
}

// 00110ed4: real time, or game time (real time plus the offset) when real is 0. the name is not in the binary.
static int L_BlGetTimeInMs(int real)
{
    struct timeval now;
    now.tv_usec = 0;
    now.tv_sec = 0;
    gettimeofday(&now, nullptr);
    if (real == 0)
        return static_cast<int>(now.tv_sec) * 1000 + static_cast<int>(now.tv_usec) / 1000 + s_timeOffsetMs;
    return static_cast<int>(now.tv_sec) * 1000 + static_cast<int>(now.tv_usec) / 1000;
}

// 00110f54
u32 BlGetTimeInMs(int real)
{
    return L_BlGetTimeInMs(real);
}

// 00110fa8: the name is not in the binary.
static u32 L_BlSecondsSince1970(int real)
{
    struct timeval now;
    now.tv_usec = 0;
    now.tv_sec = 0;
    gettimeofday(&now, nullptr);
    if (real == 0) {
        u32 seconds = static_cast<u32>(static_cast<f64>(static_cast<int>(now.tv_sec)) +
                                       static_cast<f64>(static_cast<int>(now.tv_usec)) / 1000000.0);
        return seconds + s_timeOffsetSeconds;
    }
    return static_cast<u32>(static_cast<f64>(static_cast<int>(now.tv_sec)) +
                            static_cast<f64>(static_cast<int>(now.tv_usec)) / 1000000.0);
}

// 00111078
u32 BlSecondsSince1970(int real)
{
    return L_BlSecondsSince1970(real);
}

// 00111090: seconds since 2001-01-01, the apple reference date. the name is not in the binary.
static f64 L_BlSecondsSinceReferenceDate(int real)
{
    struct timeval now;
    now.tv_usec = 0;
    now.tv_sec = 0;
    gettimeofday(&now, nullptr);
    if (real == 0)
        return static_cast<f64>(static_cast<int>(now.tv_sec)) + s_timeOffset - 978307200.0 +
               static_cast<f64>(static_cast<int>(now.tv_usec)) / 1000000.0;
    return static_cast<f64>(static_cast<int>(now.tv_sec)) - 978307200.0 +
           static_cast<f64>(static_cast<int>(now.tv_usec)) / 1000000.0;
}

// 00111190
f64 BlGameTimeToRealTime(f64 gameTime)
{
    f64 real = BlSecondsSinceReferenceDate(1);
    f64 game = BlSecondsSinceReferenceDate(0);
    return real + gameTime - game;
}

// 001111dc
f64 BlSecondsSinceReferenceDate(int real)
{
    return L_BlSecondsSinceReferenceDate(real);
}

// 001111f8
void BlSetTimeOffset(f64 offset)
{
    s_timeOffsetMs = static_cast<s32>(offset * 1000.0);
    s_timeOffsetSeconds = static_cast<s32>(offset);
    s_timeOffset = offset;
}

// 00111258
u32 BlConvertSecondsSince1970ToSecondsSinceReferenceDate(u32 seconds)
{
    return seconds - 978307200;
}

// 0011126c: the current time as java formats it. the symbol is SMessageItem in the binary.
void SMessageItem(char* text, u32 size)
{
    JNIEnv* env;
    s_pBlJNI_Vm->GetEnv(reinterpret_cast<void**>(&env), 0x10004);
    jclass rendererClass = env->GetObjectClass(s_BlJNI_jobj);
    jmethodID method = env->GetMethodID(rendererClass, "formatCurrentTime", "(DZZ)Ljava/lang/String;");
    jstring result = static_cast<jstring>(env->CallObjectMethod(s_BlJNI_jobj, method, static_cast<f64>(0.0f),
        JNI_FALSE, JNI_FALSE));
    jboolean isCopy;
    const char* chars = env->GetStringUTFChars(result, &isCopy);
    BlStrCpy(text, chars, size);
    env->ReleaseStringUTFChars(result, chars);
}

// 00111344
void BlGetFormattedTimeFromDouble(char* text, u32 size, f64 time)
{
    JNIEnv* env;
    s_pBlJNI_Vm->GetEnv(reinterpret_cast<void**>(&env), 0x10004);
    jclass rendererClass = env->GetObjectClass(s_BlJNI_jobj);
    jmethodID method = env->GetMethodID(rendererClass, "formatCurrentTime", "(DZZ)Ljava/lang/String;");
    jstring result = static_cast<jstring>(env->CallObjectMethod(s_BlJNI_jobj, method, time, JNI_FALSE, JNI_FALSE));
    jboolean isCopy;
    const char* chars = env->GetStringUTFChars(result, &isCopy);
    BlStrCpy(text, chars, size);
    env->ReleaseStringUTFChars(result, chars);
}

// 00111410
void BlGetMmmDdYyyyFormattedTimeFromDouble(char* text, u32 size, f64 time)
{
    JNIEnv* env;
    s_pBlJNI_Vm->GetEnv(reinterpret_cast<void**>(&env), 0x10004);
    jclass rendererClass = env->GetObjectClass(s_BlJNI_jobj);
    jmethodID method = env->GetMethodID(rendererClass, "formatCurrentTime", "(DZZ)Ljava/lang/String;");
    jstring result = static_cast<jstring>(env->CallObjectMethod(s_BlJNI_jobj, method, time, JNI_FALSE, JNI_TRUE));
    jboolean isCopy;
    const char* chars = env->GetStringUTFChars(result, &isCopy);
    BlStrCpy(text, chars, size);
    env->ReleaseStringUTFChars(result, chars);
}

// 001114dc
void BlGetNiceFormattedTimeFromDouble(char* text, u32 size, f64 time)
{
    JNIEnv* env;
    s_pBlJNI_Vm->GetEnv(reinterpret_cast<void**>(&env), 0x10004);
    jclass rendererClass = env->GetObjectClass(s_BlJNI_jobj);
    jmethodID method = env->GetMethodID(rendererClass, "formatCurrentTime", "(DZZ)Ljava/lang/String;");
    jstring result = static_cast<jstring>(env->CallObjectMethod(s_BlJNI_jobj, method, time, JNI_TRUE, JNI_FALSE));
    jboolean isCopy;
    const char* chars = env->GetStringUTFChars(result, &isCopy);
    BlStrCpy(text, chars, size);
    env->ReleaseStringUTFChars(result, chars);
}

// 001115a8: time is in reference date seconds; java takes seconds since 1970.
void BlGenerateDayOfWeekText(char* text, u32 size, f64 time, blFormattedDayType type)
{
    f64 since1970 = time + 978307200.0;
    JNIEnv* env;
    s_pBlJNI_Vm->GetEnv(reinterpret_cast<void**>(&env), 0x10004);
    jclass rendererClass = env->GetObjectClass(s_BlJNI_jobj);
    jmethodID method = env->GetMethodID(rendererClass, "getDayOfWeek", "(DZ)Ljava/lang/String;");
    jstring result;
    if (type == 1)
        result = static_cast<jstring>(env->CallObjectMethod(s_BlJNI_jobj, method, since1970, JNI_TRUE));
    else
        result = static_cast<jstring>(env->CallObjectMethod(s_BlJNI_jobj, method, since1970, JNI_FALSE));
    jboolean isCopy;
    const char* chars = env->GetStringUTFChars(result, &isCopy);
    BlStrCpy(text, chars, size);
    env->ReleaseStringUTFChars(result, chars);
}

// 001116b8
void BlStopSpinner()
{
    JNIEnv* env;
    s_pBlJNI_Vm->GetEnv(reinterpret_cast<void**>(&env), 0x10004);
    bool attached = env == nullptr;
    if (attached)
        s_pBlJNI_Vm->AttachCurrentThread(&env, nullptr);
    jclass rendererClass = env->GetObjectClass(s_BlJNI_jobj);
    jmethodID method = env->GetMethodID(rendererClass, "StopSpinner", "()V");
    env->CallVoidMethod(s_BlJNI_jobj, method);
    if (attached)
        s_pBlJNI_Vm->DetachCurrentThread();
}

// 0011176c
void BlStartSpinner()
{
    JNIEnv* env;
    s_pBlJNI_Vm->GetEnv(reinterpret_cast<void**>(&env), 0x10004);
    bool attached = env == nullptr;
    if (attached)
        s_pBlJNI_Vm->AttachCurrentThread(&env, nullptr);
    jclass rendererClass = env->GetObjectClass(s_BlJNI_jobj);
    jmethodID method = env->GetMethodID(rendererClass, "StartSpinner", "()V");
    env->CallVoidMethod(s_BlJNI_jobj, method);
    if (attached)
        s_pBlJNI_Vm->DetachCurrentThread();
}

// 00111820
void BlSaveComplete(int a, int b, int c, int d)
{
    JNIEnv* env;
    s_pBlJNI_Vm->GetEnv(reinterpret_cast<void**>(&env), 0x10004);
    bool attached = env == nullptr;
    if (attached)
        s_pBlJNI_Vm->AttachCurrentThread(&env, nullptr);
    jclass rendererClass = env->GetObjectClass(s_BlJNI_jobj);
    jmethodID method = env->GetMethodID(rendererClass, "SaveComplete", "(IIII)V");
    env->CallVoidMethod(s_BlJNI_jobj, method, a, b, c, d);
    if (attached)
        s_pBlJNI_Vm->DetachCurrentThread();
}

// 001118e4
void BlShowLicensingDialog()
{
    JNIEnv* env;
    s_pBlJNI_Vm->GetEnv(reinterpret_cast<void**>(&env), 0x10004);
    bool attached = env == nullptr;
    if (attached)
        s_pBlJNI_Vm->AttachCurrentThread(&env, nullptr);
    jclass uiClass = env->FindClass("com/glu/plugins/ajavatools/AJTUI");
    if (uiClass != nullptr) {
        jmethodID method = env->GetStaticMethodID(uiClass, "ShowLicensingDialog",
            "(Ljava/lang/String;Ljava/lang/String;)V");
        jstring name = env->NewStringUTF("Zombies Ate My Friends");
        if (method != nullptr)
            env->CallStaticVoidMethod(uiClass, method, name, name);
        env->DeleteLocalRef(uiClass);
        env->DeleteLocalRef(name);
    }
    if (attached)
        s_pBlJNI_Vm->DetachCurrentThread();
}

// 001119cc
void BlGetDeviceModelName(char* text, u32 size)
{
    *text = '\0';
}

// 001119dc
int BlGetDeviceType()
{
    if (BlGraphics_GetScreenScaleFactor() > 1.001f)
        return 2;
    return 5;
}

// 00110f6c: wraps at 32 bits, as in the original.
u32 BlGetTimeInMicro()
{
    struct timeval now = {0, 0};
    gettimeofday(&now, nullptr);
    return static_cast<u32>(now.tv_sec) * 1000000 + static_cast<u32>(now.tv_usec);
}

// 00111a0c: copies format into dst, replacing each %name% with what lookup returns for name. size is not checked.
void BlStrFillInVars(char* dst, u32 size, const char* format, BlStrVarLookup lookup, void* context)
{
    char name[128];
    char* out = dst;
    for (int i = 0; format[i] != '\0'; i++) {
        if (format[i] == '%') {
            if (format[i + 1] == '%') {
                *out++ = '%';
                i++;
            } else {
                int n = 0;
                while (format[i + n + 1] != '\0' && format[i + n + 1] != '%') {
                    name[n] = format[i + n + 1];
                    n++;
                }
                name[n] = '\0';
                i = n + i + 1;
                const char* value = lookup(context, name);
                for (n = 0; value[n] != '\0'; n++)
                    *out++ = value[n];
            }
        } else {
            *out++ = format[i];
        }
    }
    *out = '\0';
}

// 00111b64: like BlStrFillInVars, but stops at size characters and keeps an unclosed % as text.
void BlStrFillInVars_s(char* dst, u32 size, const char* format, BlStrVarLookup lookup, void* context)
{
    // one more than the original's 128, which a 128 character name overran by one
    char name[129];
    char* out = dst;
    u32 written = 0;
    int i = 0;
    while (format[i] != '\0' && written < size) {
        if (format[i] == '%') {
            if (format[i + 1] == '%') {
                *out++ = '%';
                i++;
                written++;
            } else if (format[i + 1] == '\0') {
                *out++ = '%';
                written++;
            } else {
                u32 n = 0;
                while (format[i + n + 1] != '\0' && format[i + n + 1] != '%' && n < 128) {
                    name[n] = format[i + n + 1];
                    n++;
                }
                name[n] = '\0';
                if (format[i + n + 1] == '\0') {
                    *out++ = '%';
                    written++;
                } else {
                    i = n + i + 1;
                    const char* value = lookup(context, name);
                    for (n = 0; value[n] != '\0' && written < size; n++) {
                        *out++ = value[n];
                        written++;
                    }
                }
            }
        } else {
            *out++ = format[i];
            written++;
        }
        i++;
    }
    // port: the original writes the terminator at dst[size] when the text fills the buffer; on this host's heap
    // that byte belongs to the next block.
    if (written >= size && size != 0)
        out = dst + size - 1;
    *out = '\0';
}

// 00111d3c: 1234567 -> "1,234,567"
void BlUIntToNiceFormat(char* text, u32 size, u32 value)
{
    char rest[256];
    *text = '\0';
    for (; value > 999; value /= 1000) {
        BlStrCpy(rest, text, sizeof(rest));
        BlStrPrintf(__FILE__, __LINE__, text, size, ",%03u%s", value % 1000, rest);
    }
    BlStrCpy(rest, text, sizeof(rest));
    BlStrPrintf(__FILE__, __LINE__, text, size, "%u%s", value, rest);
}

// 00111e38
void BlIntToNiceFormat(char* text, u32 size, int value)
{
    char rest[256];
    *text = '\0';
    int left = value;
    if (value < 0)
        left = -value;
    for (; left > 999; left /= 1000) {
        BlStrCpy(rest, text, sizeof(rest));
        BlStrPrintf(__FILE__, __LINE__, text, size, ",%03u%s", left % 1000, rest);
    }
    BlStrCpy(rest, text, sizeof(rest));
    if (value < 0)
        BlStrPrintf(__FILE__, __LINE__, text, size, "-%u%s", left, rest);
    else
        BlStrPrintf(__FILE__, __LINE__, text, size, "%u%s", left, rest);
}

// 00111f90: 1234567 -> "1.23m", 123456 -> "123.45k"; below 100000 the plain nice format.
void BlIntToDescriptiveShort(char* text, u32 size, u32 value)
{
    char rest[256];
    *text = '\0';
    u32 left = value;
    if (value >= 1000000000) {
        BlStrPrintf(__FILE__, __LINE__, text, size, ".%01db", value % 1000000000 / 1000000);
        left = value / 1000000000;
    } else if (value >= 1000000) {
        BlStrPrintf(__FILE__, __LINE__, text, size, ".%02dm", value % 1000000 / 10000);
        left = value / 1000000;
    } else if (value > 99999) {
        BlStrPrintf(__FILE__, __LINE__, text, size, ".%dk", value % 1000 / 10);
        left = value / 1000;
    }
    for (; left > 999; left /= 1000) {
        BlStrCpy(rest, text, sizeof(rest));
        BlStrPrintf(__FILE__, __LINE__, text, size, ",%03u%s", left % 1000, rest);
    }
    BlStrCpy(rest, text, sizeof(rest));
    BlStrPrintf(__FILE__, __LINE__, text, size, "%u%s", left, rest);
}

// 001121b4: text needs 33 bytes.
void BlMakeNiceMd5(const u8* md5, char* text)
{
    snprintf(text, 33, "%02x%02x%02x%02x%02x%02x%02x%02x%02x%02x%02x%02x%02x%02x%02x%02x", md5[0], md5[1], md5[2],
        md5[3], md5[4], md5[5], md5[6], md5[7], md5[8], md5[9], md5[10], md5[11], md5[12], md5[13], md5[14], md5[15]);
}

// 00112294
const char* BlGetOSName()
{
    return "Android";
}

// 001122a0: text needs 128 bytes.
void BlGetModelName(char* text)
{
    BlStrCpy(text, "unknown", 128);
}

// 001122d0
int BlGetBuildType()
{
    return 0;
}

// 001122d8: appends "?key=value" (first) or "&key=value", both escaped.
void BlAddParamToUrl(int first, char* url, const char* key, const char* value, u32 size)
{
    char escaped[2048];
    if (first == 0)
        BlStrCat(url, "&", size);
    else
        BlStrCat(url, "?", size);
    BlStrCpy(escaped, key, sizeof(escaped));
    BlEscapeForUrl(escaped, sizeof(escaped));
    BlStrCat(url, escaped, size);
    BlStrCat(url, "=", size);
    BlStrCpy(escaped, value, sizeof(escaped));
    BlEscapeForUrl(escaped, sizeof(escaped));
    BlStrCat(url, escaped, size);
}

// 0011240c: the percent code of a reserved url character. '@', '{' and '}' get wrong codes, as in the original.
static bool L_BlEscapeCharForUrl(char c, char* code)
{
    *code = '\0';
    const char* text;
    switch (c) {
    case ' ': text = "%20"; break;
    case '!': text = "%21"; break;
    case '"': text = "%22"; break;
    case '#': text = "%23"; break;
    case '$': text = "%24"; break;
    case '%': text = "%25"; break;
    case '&': text = "%26"; break;
    case '\'': text = "%27"; break;
    case '(': text = "%28"; break;
    case ')': text = "%29"; break;
    case '*': text = "%2A"; break;
    case '+': text = "%2B"; break;
    case ',': text = "%2C"; break;
    case '/': text = "%2F"; break;
    case ':': text = "%3A"; break;
    case ';': text = "%3B"; break;
    case '<': text = "%3C"; break;
    case '=': text = "%3D"; break;
    case '>': text = "%3E"; break;
    case '?': text = "%3F"; break;
    case '@': text = "%4A"; break;
    case '[': text = "%5B"; break;
    case '\\': text = "%5C"; break;
    case ']': text = "%5D"; break;
    case '^': text = "%5E"; break;
    case '`': text = "%60"; break;
    case '{': text = "%FB"; break;
    case '}': text = "%FD"; break;
    default: return false;
    }
    BlStrCpy(code, text, 32);
    return true;
}

// 001129d8: false if dst filled up before the end of src. characters with no code are dropped.
bool BlEscapeForUrl(const char* src, char* dst, u32 size)
{
    char code[32];
    const u8* in = reinterpret_cast<const u8*>(src);
    char* out = dst;
    do {
        u8 c = *in;
        if (c == 0)
            return true;
        if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '-' || c == '.' ||
            c == '_' || c == '~') {
            out[0] = static_cast<char>(c);
            out[1] = '\0';
            out++;
        } else {
            L_BlEscapeCharForUrl(static_cast<char>(c), code);
            BlStrCpy(out, code, sizeof(code));
            out += strlen(code);
        }
        in++;
    } while (static_cast<u32>(out - dst) < size);
    return false;
}

// 00112ae0: in place, through a 2048 byte buffer.
bool BlEscapeForUrl(char* text, u32 size)
{
    char escaped[2048];
    if (size > 2048)
        return false;
    bool ok = BlEscapeForUrl(text, escaped, size);
    if (ok)
        BlStrCpy(text, escaped, size);
    return ok;
}

// 00112b70: letters, digits, '-', '_' and space.
bool BlCharIsAlphaNumeric(char c)
{
    if (c >= 'a' && c <= 'z')
        return true;
    if (c >= 'A' && c <= 'Z')
        return true;
    if (c >= '0' && c <= '9')
        return true;
    return c == '-' || c == '_' || c == ' ';
}

// 00112bf4
bool BlCharIsAlphaNumericOrPunctuation(char c)
{
    if (c >= 'a' && c <= 'z')
        return true;
    if (c >= 'A' && c <= 'Z')
        return true;
    if (c >= '0' && c <= '9')
        return true;
    if (c == '-' || c == '_' || c == ' ')
        return true;
    return c == ' ' || c == '`' || c == '!' || c == '`' || c == '@' || c == '#' || c == '$' || c == '^' ||
        c == '&' || c == '*' || c == '(' || c == ')' || c == '=' || c == '+' || c == '\\' || c == ':' || c == ';' ||
        c == '"' || c == '\'' || c == '<' || c == '>' || c == ',' || c == '.' || c == '/' || c == '?';
}

// 00112d84
bool BlStringIsAlphaNumeric(const char* text, u32 size)
{
    for (const char* c = text; *c != '\0'; c++) {
        if (!BlCharIsAlphaNumeric(*c))
            return false;
    }
    return true;
}

// 00112dc8
bool BlStringIsAlphaNumericWithPunctuation(const char* text, u32 size)
{
    for (const char* c = text; *c != '\0'; c++) {
        if (!BlCharIsAlphaNumericOrPunctuation(*c))
            return false;
    }
    return true;
}

// 00112e0c: file and line are only for debugging.
int BlStrPrintf(const char* file, u32 line, char* dst, u32 size, const char* format, ...)
{
    va_list args;
    va_start(args, format);
    int result = vsnprintf(dst, size, format, args);
    va_end(args);
    return result;
}

// 00112e2c: inserts item into the sorted array of count elements before the first element not less than it.
void BlInsertionSort(void* array, u32 count, u32 elementSize, BlCompareFunc compare, void* item)
{
    u8* base = static_cast<u8*>(array);
    for (u32 i = 0; i < count; i++) {
        u8* at = base + i * elementSize;
        if (compare(at, item) >= 0) {
            BlMemMove(at + elementSize, at, elementSize * (count - i));
            BlMemCpy(at, item, elementSize);
            return;
        }
    }
    BlMemCpy(base + count * elementSize, item, elementSize);
}

// 0038a110
static const u32 s_md5Shifts[64] = {
    7, 12, 17, 22, 7, 12, 17, 22, 7, 12, 17, 22, 7, 12, 17, 22,
    5, 9, 14, 20, 5, 9, 14, 20, 5, 9, 14, 20, 5, 9, 14, 20,
    4, 11, 16, 23, 4, 11, 16, 23, 4, 11, 16, 23, 4, 11, 16, 23,
    6, 10, 15, 21, 6, 10, 15, 21, 6, 10, 15, 21, 6, 10, 15, 21,
};

// 0038a210
static const u32 s_md5Constants[64] = {
    0xd76aa478, 0xe8c7b756, 0x242070db, 0xc1bdceee, 0xf57c0faf, 0x4787c62a, 0xa8304613, 0xfd469501,
    0x698098d8, 0x8b44f7af, 0xffff5bb1, 0x895cd7be, 0x6b901122, 0xfd987193, 0xa679438e, 0x49b40821,
    0xf61e2562, 0xc040b340, 0x265e5a51, 0xe9b6c7aa, 0xd62f105d, 0x02441453, 0xd8a1e681, 0xe7d3fbc8,
    0x21e1cde6, 0xc33707d6, 0xf4d50d87, 0x455a14ed, 0xa9e3e905, 0xfcefa3f8, 0x676f02d9, 0x8d2a4c8a,
    0xfffa3942, 0x8771f681, 0x6d9d6122, 0xfde5380c, 0xa4beea44, 0x4bdecfa9, 0xf6bb4b60, 0xbebfbc70,
    0x289b7ec6, 0xeaa127fa, 0xd4ef3085, 0x04881d05, 0xd9d4d039, 0xe6db99e5, 0x1fa27cf8, 0xc4ac5665,
    0xf4292244, 0x432aff97, 0xab9423a7, 0xfc93a039, 0x655b59c3, 0x8f0ccc92, 0xffeff47d, 0x85845dd1,
    0x6fa87e4f, 0xfe2ce6e0, 0xa3014314, 0x4e0811a1, 0xf7537e82, 0xbd3af235, 0x2ad7d2bb, 0xeb86d391,
};

// 0038a310: the md5 padding, 0x80 then zeros.
static const u8 s_md5Padding[64] = {0x80};

// 00112ec4
static u32 L_BlFunc_Md5_LeftRotate(u32 value, u32 count)
{
    return (value << count) | (value >> (32 - count));
}

// 00112ee0: one 64 byte block into hash[4].
void BlMd5_ProcessBlock(const u32* block, u32* hash)
{
    u32 a = hash[0];
    u32 b = hash[1];
    u32 c = hash[2];
    u32 d = hash[3];
    u32 f = 0;
    u32 g = 0;
    for (u32 i = 0; i < 64; i++) {
        if (i < 16) {
            f = (~b & d) | (c & b);
            g = i;
        } else if (i < 32) {
            f = (~d & c) | (b & d);
            g = (i * 5 + 1) & 0xf;
        } else if (i < 48) {
            f = d ^ b ^ c;
            g = (i * 3 + 5) & 0xf;
        } else if (i < 64) {
            f = c ^ (~d | b);
            g = (i * 7) & 0xf;
        }
        u32 old = d;
        d = c;
        c = b;
        b = b + L_BlFunc_Md5_LeftRotate(a + f + s_md5Constants[i] + block[g], s_md5Shifts[i]);
        a = old;
    }
    hash[0] += a;
    hash[1] += b;
    hash[2] += c;
    hash[3] += d;
}

// 00113044
void BlMd5_InitHash(u32* hash)
{
    hash[0] = 0x67452301;
    hash[1] = 0xefcdab89;
    hash[2] = 0x98badcfe;
    hash[3] = 0x10325476;
}

// 0011307c: the last tail bytes, then padding and the bit count (low 32 bits only, as in the original).
void BlMd5_Finalize(const u32* tail, u32* hash, u32 tailSize, u32 totalSize)
{
    u32 bits[2];
    u32 blocks[32];
    memset(blocks, 0, sizeof(blocks));
    u8* bytes = reinterpret_cast<u8*>(blocks);
    if (tailSize != 0)
        BlMemCpy(bytes, tail, tailSize);
    u32 pad = ((0x37 - totalSize) & 0x3f) + 1;
    BlMemCpy(bytes + tailSize, s_md5Padding, pad);
    bits[0] = totalSize * 8;
    bits[1] = 0;
    BlMemCpy(bytes + tailSize + pad, bits, 8);
    BlMd5_ProcessBlock(blocks, hash);
    if (tailSize + pad == 0x78)
        BlMd5_ProcessBlock(blocks + 16, hash);
}

// 0011314c: md5 of data into md5[16].
void BlFileMd5(const u8* data, u32 size, u8* md5)
{
    u32* hash = reinterpret_cast<u32*>(md5);
    BlMd5_InitHash(hash);
    const u32* block = reinterpret_cast<const u32*>(data);
    for (int offset = 0; offset + 0x40u <= size; offset += 0x40) {
        BlMd5_ProcessBlock(block, hash);
        block = reinterpret_cast<const u32*>(data + offset + 0x40);
    }
    BlMd5_Finalize(block, hash, size & 0x3f, size);
}

// 001131b4: a malloc'd copy of text with every find replaced; the caller frees it. null if out of memory.
char* BlReplaceSubstring(const char* text, const char* find, const char* replace)
{
    char* result;
    if (find == nullptr || replace == nullptr) {
        result = strdup(text);
    } else {
        char* scan = strdup(text);
        result = scan;
        char* at;
        while ((at = strstr(scan, find)) != nullptr) {
            char* next = static_cast<char*>(malloc(strlen(result) - strlen(find) + strlen(replace) + 1));
            if (next == nullptr) {
                free(result);
                return nullptr;
            }
            size_t before = at - result;
            memcpy(next, result, before);
            memcpy(next + before, replace, strlen(replace));
            memcpy(next + before + strlen(replace), at + strlen(find), strlen(result) - strlen(find) - before);
            next[strlen(result) - strlen(find) + strlen(replace)] = '\0';
            scan = next + before + strlen(replace);
            free(result);
            result = next;
        }
    }
    return result;
}

// 00113338
int BlGetCurrentOrientation()
{
    return 2;
}

// 00113340
void BlOpenUrl(const char* url)
{
    JNIEnv* env;
    s_pBlJNI_Vm->GetEnv(reinterpret_cast<void**>(&env), 0x10004);
    bool attached = env == nullptr;
    if (attached)
        s_pBlJNI_Vm->AttachCurrentThread(&env, nullptr);
    jstring urlString = env->NewStringUTF(url);
    jclass rendererClass = env->GetObjectClass(s_BlJNI_jobj);
    jmethodID method = env->GetMethodID(rendererClass, "openUrl", "(Ljava/lang/String;)V");
    env->CallVoidMethod(s_BlJNI_jobj, method, urlString);
    env->DeleteLocalRef(urlString);
    if (attached)
        s_pBlJNI_Vm->DetachCurrentThread();
}

// 00113410
void BlQuitGame()
{
    JNIEnv* env;
    s_pBlJNI_Vm->GetEnv(reinterpret_cast<void**>(&env), 0x10004);
    jclass rendererClass = env->GetObjectClass(s_BlJNI_jobj);
    jmethodID method = env->GetMethodID(rendererClass, "quitGame", "()V");
    env->CallVoidMethod(s_BlJNI_jobj, method);
}

// calls a renderer method that returns a String and copies it into text. the original repeats this in each caller.
static void L_BlCallStringMethod(const char* name, char* text, u32 size)
{
    JNIEnv* env;
    jboolean isCopy;
    s_pBlJNI_Vm->GetEnv(reinterpret_cast<void**>(&env), 0x10004);
    jclass rendererClass = env->GetObjectClass(s_BlJNI_jobj);
    jmethodID method = env->GetMethodID(rendererClass, name, "()Ljava/lang/String;");
    jstring result = static_cast<jstring>(env->CallObjectMethod(s_BlJNI_jobj, method));
    const char* chars = env->GetStringUTFChars(result, &isCopy);
    BlStrCpy(text, chars, size);
    env->ReleaseStringUTFChars(result, chars);
}

// 00113488
void BlGetCurrentAPID(char* text, u32 size)
{
    L_BlCallStringMethod("getCurrentAPID", text, size);
}

// 00113548
void BlGetCurrentBuildTag(char* text, u32 size)
{
    L_BlCallStringMethod("getCurrentBuildTag", text, size);
}

// 00113608
void BlGetCurrentVersionName(char* text, u32 size)
{
    L_BlCallStringMethod("getCurrentVersionName", text, size);
}

// 001136c8
void BlPrintCurrentBuildTag()
{
    JNIEnv* env;
    s_pBlJNI_Vm->GetEnv(reinterpret_cast<void**>(&env), 0x10004);
    jclass rendererClass = env->GetObjectClass(s_BlJNI_jobj);
    jmethodID method = env->GetMethodID(rendererClass, "printCurrentBuildTag", "()V");
    env->CallVoidMethod(s_BlJNI_jobj, method);
}

// 00113740
void BlPrintCurrentAPID()
{
    JNIEnv* env;
    s_pBlJNI_Vm->GetEnv(reinterpret_cast<void**>(&env), 0x10004);
    jclass rendererClass = env->GetObjectClass(s_BlJNI_jobj);
    jmethodID method = env->GetMethodID(rendererClass, "printCurrentAPID", "()V");
    env->CallVoidMethod(s_BlJNI_jobj, method);
}

// 001137b8
void BlGetDownloadFilename(char* text, u32 size)
{
    L_BlCallStringMethod("getCurrentDownloadFilename", text, size);
}

// 00113878: asked from java once, then cached.
int BlGetCurrentMarketType()
{
    if (s_currentMarketType > 2) {
        JNIEnv* env;
        s_pBlJNI_Vm->GetEnv(reinterpret_cast<void**>(&env), 0x10004);
        bool attached = env == nullptr;
        if (attached)
            s_pBlJNI_Vm->AttachCurrentThread(&env, nullptr);
        jclass rendererClass = env->GetObjectClass(s_BlJNI_jobj);
        jmethodID method = env->GetMethodID(rendererClass, "getCurrentMarketType", "()I");
        s_currentMarketType = env->CallIntMethod(s_BlJNI_jobj, method);
        if (attached)
            s_pBlJNI_Vm->DetachCurrentThread();
    }
    return s_currentMarketType;
}

// 00113964
bool BlDeviceIsJailbroken()
{
    return false;
}

// 0011396c
void BlGenUUID(char* text, u32 size)
{
    L_BlCallStringMethod("genUUID", text, size);
}

// 00113a2c
void BlCopyStringToClipboard(const char* text)
{
    JNIEnv* env;
    s_pBlJNI_Vm->GetEnv(reinterpret_cast<void**>(&env), 0x10004);
    jstring textString = env->NewStringUTF(text);
    jclass rendererClass = env->GetObjectClass(s_BlJNI_jobj);
    jmethodID method = env->GetMethodID(rendererClass, "copyStringToClipboard", "(Ljava/lang/String;)V");
    env->CallVoidMethod(s_BlJNI_jobj, method, textString);
    env->DeleteLocalRef(textString);
}

// 00113abc
const char* BlGetOpenUDID()
{
    return "";
}

// 00113ac8
const char* BlGetOSVersion()
{
    return "";
}

// 00113ad4: asked from java once. the cache copy uses the caller's size, though the cache is 128 bytes.
void BlGetCountryCode(char* text, u32 size)
{
    if (s_contryCodeCached != 0) {
        BlStrCpy(text, s_contryCode, size);
        return;
    }
    s_contryCodeCached = 1;
    bool attached = false;
    JNIEnv* env;
    jboolean isCopy;
    s_pBlJNI_Vm->GetEnv(reinterpret_cast<void**>(&env), 0x10004);
    if (env == nullptr) {
        s_pBlJNI_Vm->AttachCurrentThread(&env, nullptr);
        attached = true;
    }
    jclass rendererClass = env->GetObjectClass(s_BlJNI_jobj);
    jmethodID method = env->GetMethodID(rendererClass, "GetDeviceCountry", "()Ljava/lang/String;");
    jstring result = static_cast<jstring>(env->CallObjectMethod(s_BlJNI_jobj, method));
    const char* chars = env->GetStringUTFChars(result, &isCopy);
    BlStrCpy(text, chars, size);
    BlStrCpy(s_contryCode, chars, size);
    env->ReleaseStringUTFChars(result, chars);
    if (attached)
        s_pBlJNI_Vm->DetachCurrentThread();
}
