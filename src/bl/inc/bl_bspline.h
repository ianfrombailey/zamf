// one dimensional splines through timed control points, from bl_bspline.cpp.
#pragma once

#include "bl.h"

struct blBSplinePoint {
    f32 value; // 0x0
    f32 time; // 0x4
};

struct blBSpline {
    u32 capacity; // 0x0
    u32 count; // 0x4
    blBSplinePoint* points; // 0x8
};
CHECK_SIZE(blBSpline, 0xc);

blErrorCode BlBSpline_Init(blBSpline* spline, u32 capacity);
void BlBSpline_Free(blBSpline* spline);
void BlBSpline_Clear(blBSpline* spline);
f32 BlBSpline_GetTotalTime(blBSpline* spline);
blErrorCode BlBSpline_InsertPoint(blBSpline* spline, f32 time, f32 value);
blErrorCode BlBSpline_InsertMultiplePoints(blBSpline* spline, u32 count, f32* times, f32* values);
f32 BlBSpline_Sample(blBSpline* spline, f32 time);
u32 BlBSpline_GetControlPointIndexBeforeTime(blBSpline* spline, f32 time);
f32 BlBSpline_GetControlPointValue(blBSpline* spline, u32 index);
f32 BlBSpline_GetControlPointTime(blBSpline* spline, u32 index);
blErrorCode BlBSpline_GetBounds(blBSpline* spline, f32* min, f32* max);
int BlBSpline_ClearPointsBeforeTime(blBSpline* spline, f32 time);
