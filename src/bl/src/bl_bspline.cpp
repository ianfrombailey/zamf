#include "bl_bspline.h"

#include "bl_debug.h"

#include <cstdlib>

// 00102e2c
blErrorCode BlBSpline_Init(blBSpline* spline, u32 capacity)
{
    if (spline == nullptr)
        return BlDebug_PushError(kBlErrorBadOperation, __FILE__, __LINE__, false);
    spline->capacity = capacity;
    spline->count = 0;
    spline->points = static_cast<blBSplinePoint*>(malloc(capacity * sizeof(blBSplinePoint)));
    if (spline->points == nullptr)
        return BlDebug_PushError(kBlErrorOutOfMemory, __FILE__, __LINE__, false);
    return kBlErrorSuccess;
}

// 00102e98
void BlBSpline_Free(blBSpline* spline)
{
    if (spline->points != nullptr)
        free(spline->points);
}

// 00102eb8
void BlBSpline_Clear(blBSpline* spline)
{
    for (u32 i = 0; i < BlMin(spline->count, spline->capacity); i++) {
        spline->points[i].value = 0.0f;
        spline->points[i].time = 0.0f;
    }
    spline->count = 0;
}

// 00102f18
f32 BlBSpline_GetTotalTime(blBSpline* spline)
{
    if (spline->count == 0)
        return 0.0f;
    return spline->points[spline->count - 1].time;
}

// 00102f44: a negative time shifts the points and puts the new one at 0 without counting it. a point inserted in
// the middle is also added at the end.
blErrorCode BlBSpline_InsertPoint(blBSpline* spline, f32 time, f32 value)
{
    if (spline->count >= spline->capacity)
        return BlDebug_PushError(kBlErrorOutOfSpace, __FILE__, __LINE__, false);
    u32 count = spline->count;
    u32 insertAt = 0;
    bool insert = false;
    bool replaced = false;
    blBSplinePoint* points = spline->points;
    if (time < 0.0f) {
        for (int i = static_cast<int>(count) - 1; i >= 0; i--) {
            spline->points[i + 1].time = spline->points[i].time - time;
            spline->points[i + 1].value = spline->points[i].value;
        }
        points[0].value = value;
        points[0].time = 0.0f;
        return kBlErrorSuccess;
    }
    for (u32 i = 0; i < count; i++) {
        if (points[i].time == time) {
            points[i].value = value;
            points[i].time = time;
            replaced = true;
            break;
        }
        if (i < count - 1 && points[i].time < time && points[i + 1].time > time) {
            insertAt = i + 1;
            insert = true;
            break;
        }
    }
    if (insert) {
        for (u32 i = insertAt; i < count; i++) {
            points[i + 1].value = points[i].value;
            points[i + 1].time = points[i].time;
        }
        points[insertAt].value = value;
        points[insertAt].time = time;
        spline->count++;
    }
    if (!replaced) {
        points[count].value = value;
        points[count].time = time;
        spline->count++;
    }
    return kBlErrorSuccess;
}

// 00103178: returns the last result.
blErrorCode BlBSpline_InsertMultiplePoints(blBSpline* spline, u32 count, f32* times, f32* values)
{
    blErrorCode error = kBlErrorSuccess;
    for (u32 i = 0; i < count; i++)
        error = BlBSpline_InsertPoint(spline, times[i], values[i]);
    return error;
}

// 001031d0: cubic hermite between the points around time, with mirrored points past the ends.
f32 BlBSpline_Sample(blBSpline* spline, f32 time)
{
    blBSplinePoint* points = spline->points;
    if (spline->count == 0)
        return 0.0f;
    if (BlBSpline_GetTotalTime(spline) <= time)
        return spline->points[spline->count - 1].value;
    if (spline->count == 2)
        return BlLerp(points[0].value, points[1].value, time / (points[1].time - points[0].time));
    for (u32 i = 0; i < spline->count - 1; i++) {
        if (points[i + 1].time == time)
            return points[i + 1].value;
        if (!(points[i].time < time && points[i + 1].time >= time))
            continue;
        blBSplinePoint p0, p1, p2, p3;
        if (i == 0) {
            p1 = points[0];
            p2 = points[1];
            p3 = points[2];
            p0.time = -points[1].time;
            p0.value = p1.value - (p2.value - p1.value);
        } else if (i == spline->count - 2) {
            p0 = points[i - 1];
            p1 = points[i];
            p2 = points[i + 1];
            p3.time = p2.time + (p2.time - p1.time);
            p3.value = p2.value + (p2.value - p1.value);
        } else {
            p0 = points[i - 1];
            p1 = points[i];
            p2 = points[i + 1];
            p3 = points[i + 2];
        }
        f32 m0 = (p2.value - p0.value) * ((p1.time - p0.time) / (p2.time - p0.time));
        f32 m1 = (p3.value - p1.value) * ((p3.time - p2.time) / (p3.time - p1.time));
        f32 s = (time - points[i].time) / (points[i + 1].time - points[i].time);
        f32 s2 = s * s;
        f32 s3 = s2 * s;
        f32 h00 = (s3 + s3) - s2 * 3.0f + 1.0f;
        f32 h01 = s3 * -2.0f + s2 * 3.0f;
        f32 h10 = (s3 - (s2 + s2)) + s;
        f32 h11 = s3 - s2;
        return h00 * p1.value + h01 * p2.value + h10 * m0 + h11 * m1;
    }
    if (time <= 0.0f)
        return spline->points[0].value;
    if (spline->count == 0)
        return 0.0f;
    return spline->points[spline->count - 1].value;
}

// 001036a4
u32 BlBSpline_GetControlPointIndexBeforeTime(blBSpline* spline, f32 time)
{
    if (time <= 0.0f)
        return 0;
    for (u32 i = 0; i < spline->count - 1; i++) {
        if (spline->points[i].time == time)
            return BlMax(0, static_cast<int>(i) - 1);
        if (spline->points[i].time < time && spline->points[i + 1].time > time)
            return i;
    }
    if (spline->count == 0)
        return 0xffffffff;
    return spline->count - 1;
}

// 00103784
f32 BlBSpline_GetControlPointValue(blBSpline* spline, u32 index)
{
    if (index < spline->count)
        return spline->points[index].value;
    return -1.0f;
}

// 001037b0
f32 BlBSpline_GetControlPointTime(blBSpline* spline, u32 index)
{
    if (index < spline->count)
        return spline->points[index].time;
    return -1.0f;
}

// 001037dc: of the values.
blErrorCode BlBSpline_GetBounds(blBSpline* spline, f32* min, f32* max)
{
    if (spline->count == 0)
        return BlDebug_PushError(kBlErrorBadData, __FILE__, __LINE__, false);
    *min = spline->points[0].value;
    *max = spline->points[0].value;
    for (u32 i = 1; i < spline->count; i++) {
        *min = BlMin(*min, spline->points[i].value);
        *max = BlMax(*max, spline->points[i].value);
    }
    return kBlErrorSuccess;
}

// 00103880: keeps one point before time; returns how many were removed.
int BlBSpline_ClearPointsBeforeTime(blBSpline* spline, f32 time)
{
    u32 last = 0xffffffff;
    for (u32 i = 0; i < spline->count && !(spline->points[i].time >= time); i++)
        last = i;
    if (last < 2 || last == 0xffffffff)
        return 0;
    int removed = static_cast<int>(last - 1);
    BlMemMove(spline->points, &spline->points[removed], (spline->count - removed) * sizeof(blBSplinePoint));
    spline->count -= removed;
    return removed;
}
