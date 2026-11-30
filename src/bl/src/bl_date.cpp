#include "bl_date.h"

#include "bl_func.h"

#include <cstdlib>

// 003fe128: day of the year for [day - 1][month - 1] in a non leap year, 0 past the end of a month. february 29
// has 60, like march 1.
static const u32 s_ordinals[31][12] = {
    {1, 32, 60, 91, 121, 152, 182, 213, 244, 274, 305, 335},
    {2, 33, 61, 92, 122, 153, 183, 214, 245, 275, 306, 336},
    {3, 34, 62, 93, 123, 154, 184, 215, 246, 276, 307, 337},
    {4, 35, 63, 94, 124, 155, 185, 216, 247, 277, 308, 338},
    {5, 36, 64, 95, 125, 156, 186, 217, 248, 278, 309, 339},
    {6, 37, 65, 96, 126, 157, 187, 218, 249, 279, 310, 340},
    {7, 38, 66, 97, 127, 158, 188, 219, 250, 280, 311, 341},
    {8, 39, 67, 98, 128, 159, 189, 220, 251, 281, 312, 342},
    {9, 40, 68, 99, 129, 160, 190, 221, 252, 282, 313, 343},
    {10, 41, 69, 100, 130, 161, 191, 222, 253, 283, 314, 344},
    {11, 42, 70, 101, 131, 162, 192, 223, 254, 284, 315, 345},
    {12, 43, 71, 102, 132, 163, 193, 224, 255, 285, 316, 346},
    {13, 44, 72, 103, 133, 164, 194, 225, 256, 286, 317, 347},
    {14, 45, 73, 104, 134, 165, 195, 226, 257, 287, 318, 348},
    {15, 46, 74, 105, 135, 166, 196, 227, 258, 288, 319, 349},
    {16, 47, 75, 106, 136, 167, 197, 228, 259, 289, 320, 350},
    {17, 48, 76, 107, 137, 168, 198, 229, 260, 290, 321, 351},
    {18, 49, 77, 108, 138, 169, 199, 230, 261, 291, 322, 352},
    {19, 50, 78, 109, 139, 170, 200, 231, 262, 292, 323, 353},
    {20, 51, 79, 110, 140, 171, 201, 232, 263, 293, 324, 354},
    {21, 52, 80, 111, 141, 172, 202, 233, 264, 294, 325, 355},
    {22, 53, 81, 112, 142, 173, 203, 234, 265, 295, 326, 356},
    {23, 54, 82, 113, 143, 174, 204, 235, 266, 296, 327, 357},
    {24, 55, 83, 114, 144, 175, 205, 236, 267, 297, 328, 358},
    {25, 56, 84, 115, 145, 176, 206, 237, 268, 298, 329, 359},
    {26, 57, 85, 116, 146, 177, 207, 238, 269, 299, 330, 360},
    {27, 58, 86, 117, 147, 178, 208, 239, 270, 300, 331, 361},
    {28, 59, 87, 118, 148, 179, 209, 240, 271, 301, 332, 362},
    {29, 60, 88, 119, 149, 180, 210, 241, 272, 302, 333, 363},
    {30, 0, 89, 120, 150, 181, 211, 242, 273, 303, 334, 364},
    {31, 0, 90, 0, 151, 0, 212, 243, 0, 304, 0, 365},
};

// 003fe6f8
static const u32 s_daysInMonth[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};

// 003fe728
static const blDate s_referenceDate = {2001, 1, 1};

// 00387fa4
static const blDate s_invalidDate = {0, 0, 0};

// 0010718c
bool operator==(const blDate& a, const blDate& b)
{
    return a.day == b.day && a.month == b.month && a.year == b.year;
}

// 001071c4
bool operator<(const blDate& a, const blDate& b)
{
    if (a.year < b.year)
        return true;
    if (a.year <= b.year && a.month < b.month)
        return true;
    if (a.year <= b.year && a.month <= b.month && a.day < b.day)
        return true;
    return false;
}

// 00107228
bool operator<=(const blDate& a, const blDate& b)
{
    if (a == b)
        return true;
    if (a.year < b.year)
        return true;
    if (a.year == b.year && a.month < b.month)
        return true;
    if (a.year == b.year && a.month == b.month && a.day < b.day)
        return true;
    return false;
}

// 002e93ac: sits outside the object, after the game code.
bool operator>(const blDate& a, const blDate& b)
{
    return !(a <= b);
}

// 001072a8
blDate operator+(const blDate& date, u32 days)
{
    blDate result;
    BlMemZero(&result, sizeof(result));
    result = date;
    while (days != 0) {
        u32 left = BlDate_GetDaysInMonth(result.month, result.year) - result.day;
        if (days <= left) {
            result.day += days;
            break;
        }
        if (left != 0)
            days -= left;
        if (result.month == 12)
            result.year++;
        result.month = (result.month + 1) % 13;
        if (result.month == 0)
            result.month = 1;
        result.day = 1;
        days--;
    }
    return result;
}

// 00107380: unreferenced self test.
[[maybe_unused]] static void L_Test()
{
    blDate a = BlDate_Parse("2013-01-01");
    blDate b = BlDate_Parse("2013-01-02");
    blDate c = BlDate_Parse("2013-02-01");
    BlDate_IsDateBetweenRange(a, c, b);
    blDate reference = BlDate_New(2001, 1, 1);
    static_cast<void>(static_cast<u32>(BlDate_ToSecondsFromReferenceDate(reference)));
    BlDate_FromSecondsSinceReferenceDate(BlSecondsSinceReferenceDate(0));
}

// 00107410: unreferenced.
[[maybe_unused]] static u32 L_GetDayOfMonthAccountingForLeapYear(u32 year, u32 month)
{
    return 0;
}

// 00107420: day 0 passes, and so does february 30 in a leap year.
static bool L_ValidateDate(const blDate& date)
{
    if (date == s_invalidDate)
        return false;
    if (date.year == 0)
        return false;
    if (date.month > 12 || date.month == 0)
        return false;
    if (date.day > 31)
        return false;
    if (!BlDate_IsLeapYear(date) && date.month == 2 && date.day > 28)
        return false;
    return true;
}

// 001074a8
blDate BlDate_New(u32 year, u32 month, u32 day)
{
    blDate date;
    BlMemZero(&date, sizeof(date));
    date.year = year;
    date.month = month == 0 ? 1 : month;
    date.day = day == 0 ? 1 : day;
    return date;
}

// 001074f4: the date of a day of the year.
blDate BlDate_Ordinal(u32 year, u32 ordinal)
{
    blDate date;
    BlMemZero(&date, sizeof(date));
    if (year != 0)
        date.year = year;
    if (ordinal == 0 || ordinal > 365)
        return s_invalidDate;
    for (u32 day = 0; day < 31; day++) {
        for (u32 month = 0; month < 12; month++) {
            if (s_ordinals[day][month] == ordinal) {
                date.month = month + 1;
                date.day = day + 1;
                if (BlDate_IsLeapYear(date) && date.month >= 2)
                    date = date + 1;
                return date;
            }
        }
    }
    return s_invalidDate;
}

// 00107628: year, month and day split by '-', '/' or '.'.
blDate BlDate_Parse(const char* text)
{
    if (text == nullptr)
        return s_invalidDate;
    blDate date;
    BlMemZero(&date, sizeof(date));
    const char* month = nullptr;
    const char* day = nullptr;
    int part = 1;
    for (const char* c = text; *c != '\0'; c++) {
        if (*c == '-' || *c == '/' || *c == '.') {
            if (part == 1)
                month = c + 1;
            else if (part == 2)
                day = c + 1;
            part++;
        }
    }
    if (part != 3 || text == nullptr || month == nullptr || day == nullptr)
        return s_invalidDate;
    // the sizes are not checked against the buffers.
    char yearText[32];
    char monthText[32];
    char dayText[32];
    BlStrCpy(yearText, text, static_cast<u32>(month - text));
    BlStrCpy(monthText, month, static_cast<u32>(day - month));
    BlStrCpy(dayText, day, 3);
    date.year = atoi(yearText);
    date.month = atoi(monthText);
    date.day = atoi(dayText);
    if (!L_ValidateDate(date))
        return s_invalidDate;
    return date;
}

// 001077e0
blDate BlDate_Today()
{
    blDate date;
    BlMemZero(&date, sizeof(date));
    f64 seconds = BlSecondsSinceReferenceDate(0);
    u32 days = static_cast<u32>(seconds / 3600.0 / 24.0);
    return s_referenceDate + days;
}

// 00107890: months after the first are counted without leap days.
int BlDate_NumberOfDaysBetween(const blDate& a, const blDate& b)
{
    int days = 0;
    u32 years = BlAbs(static_cast<int>(b.year - a.year));
    if (static_cast<int>(years) > 0) {
        u32 first = a <= b ? a.year : b.year;
        for (u32 i = 0; i < years; i++)
            days += BlDate_IsLeapYear(first + i) ? 366 : 365;
    }
    u32 months = BlAbs(static_cast<int>(b.month - a.month));
    for (u32 i = 0; i < months; i++) {
        u32 first = a <= b ? a.month : b.month;
        days += BlDate_GetDaysInMonth(first + i, 0);
    }
    int dayCount = BlAbs(static_cast<int>(b.day - a.day));
    if (dayCount != 0)
        days += dayCount;
    return days;
}

// 001079a8
bool BlDate_IsLeapYear(u32 year)
{
    return (year & 3) == 0 && (year % 100 != 0 || year % 400 == 0);
}

// 001079e0
bool BlDate_IsLeapYear(const blDate& date)
{
    return BlDate_IsLeapYear(date.year);
}

// 001079f8
u32 BlDate_GetDaysInMonth(u32 month, u32 year)
{
    if (month > 12 || month == 0)
        return 0;
    u32 days = s_daysInMonth[month - 1];
    if (year != 0 && month == 2) {
        blDate date;
        date.year = year;
        date.month = month;
        if (BlDate_IsLeapYear(date))
            days++;
    }
    return days;
}

// 00107a68
bool BlDate_IsDateBetweenRange(const blDate& date, const blDate& start, const blDate& end)
{
    if (date < start)
        return false;
    return date <= end;
}

// 00107ab4
f64 BlDate_ToSecondsFromReferenceDate(const blDate& date)
{
    return static_cast<f64>(static_cast<u32>(BlDate_NumberOfDaysBetween(s_referenceDate, date) * 86400));
}

// 00107af8
blDate BlDate_FromSecondsSinceReferenceDate(f64 seconds)
{
    blDate date;
    BlMemZero(&date, sizeof(date));
    u32 days = static_cast<u32>(seconds / 86400.0);
    return s_referenceDate + days;
}

// 00107b78
void BlDate_String(blDate date, char* text, u32 size)
{
    if (text == nullptr || size == 0)
        return;
    BlMemZero(text, size);
    BlStrPrintf(__FILE__, __LINE__, text, size, "%u/%u/%u", date.day, date.month, date.year);
}
