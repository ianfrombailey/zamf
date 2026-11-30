// calendar dates, from bl_date.cpp.
#pragma once

#include "bl.h"

struct blDate {
    u32 year; // 0x0
    u32 month; // 0x4: 1..12
    u32 day; // 0x8: 1..31
};
CHECK_SIZE(blDate, 0xc);

blDate BlDate_New(u32 year, u32 month, u32 day);
blDate BlDate_Ordinal(u32 year, u32 month);
blDate BlDate_Parse(const char* text);
blDate BlDate_Today();
int BlDate_NumberOfDaysBetween(const blDate& a, const blDate& b);
bool BlDate_IsLeapYear(u32 year);
bool BlDate_IsLeapYear(const blDate& date);
u32 BlDate_GetDaysInMonth(u32 month, u32 year);
bool BlDate_IsDateBetweenRange(const blDate& date, const blDate& start, const blDate& end);
f64 BlDate_ToSecondsFromReferenceDate(const blDate& date);
blDate BlDate_FromSecondsSinceReferenceDate(f64 seconds);
void BlDate_String(blDate date, char* text, u32 size);
bool operator==(const blDate& a, const blDate& b);
bool operator<(const blDate& a, const blDate& b);
bool operator<=(const blDate& a, const blDate& b);
bool operator>(const blDate& a, const blDate& b);
blDate operator+(const blDate& date, u32 days);
