// general engine functions from bl_func.cpp: strings, threads, pixel formats.
#pragma once

#include "bl.h"

// returns the text for a %name% variable.
typedef const char* (*BlStrVarLookup)(void* context, const char* name);
typedef int (*BlCompareFunc)(const void* a, const void* b);

u32 BlWordAlignOffset(u32 offset);
int BlStrCaseCmp(const char* a, const char* b);
blAnchor BlAnchorFromName(const char* name);
blAnchor BlAnchorFromNameHash(u32 hash);
char* BlStrGetExtension(char* path);
// 0030bc08
inline const char* BlStrGetExtension(const char* path)
{
    return BlStrGetExtension(const_cast<char*>(path));
}
void BlSetMainThread();
int BlIsInMainThread();
int BlGetThreadId();
char* BlStrGetLastPathDelimOccurrence(char* path);
char* BlStrGetLastCharOccurrence(char* text, char c);
char* BlStrGetFirstCharOccurrence(char* text, char c);
u32 BlGetTimeInMs(int a);
const char* BlGetErrorDesc(blErrorCode error);
int BlStrPrintf(const char* file, u32 line, char* dst, u32 size, const char* format, ...);
void BlStrToLower(char* dst, const char* src, u32 size);
void BlStrToUpper(char* dst, const char* src, u32 size);
bool BlStrMatchesExtension(const char* path, const char* extension);
u32 BlCalcBitsPerPixel(blPixelFormat format);
bool BlPixelFormatIsByteAligned(blPixelFormat format);
u32 BlCalcPixelRowStride(blPixelFormat format, u32 width);
u32 BlCalcPixelBufferSz(blPixelFormat format, u32 width, u32 height);
blPixelFormat BlGetPixelFormatFromName(const char* name);
const char* BlGetPixelFormatName(blPixelFormat format);
u32 BlNextPO2(u32 value);
void BlClampVec(blVec2& vec);
int BlGetMaxTextureSize();
u32 BlGetTimeInMicro();
int BlRound(f32 value);
u32 BlHexStringToInt(const char* text, u32 fill);
u32 BlSecondsSince1970(int real);
f64 BlGameTimeToRealTime(f64 gameTime);
f64 BlSecondsSinceReferenceDate(int real);
void BlSetTimeOffset(f64 offset);
u32 BlConvertSecondsSince1970ToSecondsSinceReferenceDate(u32 seconds);
void BlSecondsDurationInFriendlyVeryShortPlusOne(char* text, u32 size, u32 seconds);
void BlSecondsDurationInFriendlyVeryShort(char* text, u32 size, u32 seconds);
void BlSecondsDurationInFriendlyReallyShort(char* text, u32 size, u32 seconds);
void BlSecondsDurationInFriendlyShort(char* text, u32 size, u32 seconds);
void BlSecondsDurationInFriendlySuperShort(char* text, u32 size, u32 seconds);
void BlSecondsDurationInShort(char* text, u32 size, u32 seconds);
enum blFormattedDayType {
};

void SMessageItem(char* text, u32 size);
void BlGetFormattedTimeFromDouble(char* text, u32 size, f64 time);
void BlGetMmmDdYyyyFormattedTimeFromDouble(char* text, u32 size, f64 time);
void BlGetNiceFormattedTimeFromDouble(char* text, u32 size, f64 time);
void BlGenerateDayOfWeekText(char* text, u32 size, f64 time, blFormattedDayType type);
void BlStopSpinner();
void BlStartSpinner();
void BlSaveComplete(int a, int b, int c, int d);
void BlShowLicensingDialog();
void BlGetDeviceModelName(char* text, u32 size);
int BlGetDeviceType();
void BlStrFillInVars(char* dst, u32 size, const char* format, BlStrVarLookup lookup, void* context);
void BlStrFillInVars_s(char* dst, u32 size, const char* format, BlStrVarLookup lookup, void* context);
void BlUIntToNiceFormat(char* text, u32 size, u32 value);
void BlIntToNiceFormat(char* text, u32 size, int value);
void BlIntToDescriptiveShort(char* text, u32 size, u32 value);
void BlMakeNiceMd5(const u8* md5, char* text);
const char* BlGetOSName();
void BlGetModelName(char* text);
int BlGetBuildType();
void BlAddParamToUrl(int first, char* url, const char* key, const char* value, u32 size);
bool BlEscapeForUrl(const char* src, char* dst, u32 size);
bool BlEscapeForUrl(char* text, u32 size);
bool BlCharIsAlphaNumeric(char c);
bool BlCharIsAlphaNumericOrPunctuation(char c);
bool BlStringIsAlphaNumeric(const char* text, u32 size);
bool BlStringIsAlphaNumericWithPunctuation(const char* text, u32 size);
void BlInsertionSort(void* array, u32 count, u32 elementSize, BlCompareFunc compare, void* item);
void BlMd5_ProcessBlock(const u32* block, u32* hash);
void BlMd5_InitHash(u32* hash);
void BlMd5_Finalize(const u32* tail, u32* hash, u32 tailSize, u32 totalSize);
void BlFileMd5(const u8* data, u32 size, u8* md5);
char* BlReplaceSubstring(const char* text, const char* find, const char* replace);
int BlGetCurrentOrientation();
void BlOpenUrl(const char* url);
void BlQuitGame();
void BlGetCurrentAPID(char* text, u32 size);
void BlGetCurrentBuildTag(char* text, u32 size);
void BlGetCurrentVersionName(char* text, u32 size);
void BlPrintCurrentBuildTag();
void BlPrintCurrentAPID();
void BlGetDownloadFilename(char* text, u32 size);
int BlGetCurrentMarketType();
bool BlDeviceIsJailbroken();
void BlGenUUID(char* text, u32 size);
void BlCopyStringToClipboard(const char* text);
const char* BlGetOpenUDID();
const char* BlGetOSVersion();
void BlGetCountryCode(char* text, u32 size);

// bl_rect.cpp
void BlClampRect(blRect& rect);
void BlFixRectangle(const blRect& rect, blRect& out);
bool BlIntersect(const blRect& a, const blRect& b, blRect& out);
void BlGetAnchorPointInRect(const blRect& rect, bl2DAnchor anchor, blVec2& point);
void BlLayoutRectToAnchor(const blVec2& position, const blVec2& size, bl2DAnchor anchor, blRect& rect);
void BlGetRectCentreForAnchor(const blVec2& position, const blVec2& size, bl2DAnchor anchor, blVec2& centre);
