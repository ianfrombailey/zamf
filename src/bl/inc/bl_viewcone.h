// a view cone (a triangle from a position along a direction) tested against a uniform grid, from bl_viewcone.cpp.
#pragma once

#include "bl.h"

// ARM size 0x3c.
struct SViewCone {
    blVec2 vertices[3]; // 0x00: sorted by y, lowest first
    f32 radius;         // 0x18: the circle around the position
    f32 length;         // 0x1c
    f32 angle;          // 0x20: degrees
    f32 halfWidth;      // 0x24: tan(half angle) * length, set once by CreateFromDimensions
    f32 angleRadians;   // 0x28
    f32 halfAngle;      // 0x2c: radians
    void* pUserData;    // 0x30
};

void* BlViewCone_CreateFromDimensions(u32 id, blVec2 position, f32 length, f32 angle, const blVec2& direction,
    f32 radius, void* userData);
void BlViewCone_Update(void* cone, blVec2 position, f32 length, f32 angle, const blVec2& direction, f32 radius);
int BlViewCone_IsInLineofSight(void* cone, void* grid, void* self, blVec2 unused);
u32 BlViewCone_GetUniformGridCoords(void* cone, void* grid, blVec2 position, blVec2* coords, u32 maxCoords,
    int addCircle, int allowDuplicates);
void BlViewCone_Free(void* cone);
f32 BlViewCone_SlopeFromVertices(void* cone, u32 a, u32 b);
blVec2 BlViewCone_GetVertex(void* cone, u32 index);
f32 BlViewCone_GetCircleRadius(void* cone);
