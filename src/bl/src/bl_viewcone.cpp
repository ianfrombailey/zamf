#include "bl_viewcone.h"

#include "bl_uniformgrid.h"

#include <cmath>
#include <cstdlib>

// the grid cell size the cone code assumes.
static const int kCellSize = 40;
static const f32 kSlopeEpsilon = 0.0001f;

static void L_BlViewCone_OrderVertices(SViewCone* cone);

// 00143efc: the id is not used. Update builds the vertices from the length already in the cone, which is not set
// yet here (the new allocation is not cleared), as in the original.
void* BlViewCone_CreateFromDimensions(u32 id, blVec2 position, f32 length, f32 angle, const blVec2& direction,
    f32 radius, void* userData)
{
    SViewCone* cone = static_cast<SViewCone*>(malloc(sizeof(SViewCone)));
    cone->pUserData = userData;
    cone->angleRadians = angle * 0.0174533f;
    cone->halfAngle = cone->angleRadians * 0.5f;
    cone->halfWidth = tanf(cone->halfAngle) * length;
    BlViewCone_Update(cone, position, length, angle, direction, radius);
    return cone;
}

// 00143f88: the far corners use the length from before this update.
void BlViewCone_Update(void* cone, blVec2 position, f32 length, f32 angle, const blVec2& direction, f32 radius)
{
    SViewCone* self = static_cast<SViewCone*>(cone);
    blVec2 left = {direction.y, -direction.x};
    blVec2 right = {-direction.y, direction.x};
    self->vertices[0].x = position.x;
    self->vertices[0].y = position.y;
    self->vertices[1].x = position.x + direction.x * self->length + left.x * self->halfWidth;
    self->vertices[1].y = position.y + direction.y * self->length + left.y * self->halfWidth;
    self->vertices[2].x = position.x + direction.x * self->length + right.x * self->halfWidth;
    self->vertices[2].y = position.y + direction.y * self->length + right.y * self->halfWidth;
    self->radius = radius;
    self->length = length;
    self->angle = angle;
    L_BlViewCone_OrderVertices(self);
}

// 00144104: lowest y first, highest last.
static void L_BlViewCone_OrderVertices(SViewCone* cone)
{
    int low;
    if (cone->vertices[0].y < cone->vertices[1].y)
        low = cone->vertices[0].y < cone->vertices[2].y ? 0 : 2;
    else
        low = cone->vertices[1].y < cone->vertices[2].y ? 1 : 2;
    int high;
    if (cone->vertices[0].y > cone->vertices[1].y)
        high = cone->vertices[0].y > cone->vertices[2].y ? 0 : 2;
    else
        high = cone->vertices[1].y > cone->vertices[2].y ? 1 : 2;
    blVec2 first = cone->vertices[low];
    blVec2 middle = cone->vertices[3 - (low + high)];
    blVec2 last = cone->vertices[high];
    cone->vertices[0] = first;
    cone->vertices[1] = middle;
    cone->vertices[2] = last;
}

// walks the grid cells of one row between x first and last (step half a cell); true when a cell holds anything but
// a type 1 object whose data is self.
static int L_RowBlocked(void* grid, void* self, int y, int first, int last)
{
    for (int x = first; x <= last; x += kCellSize / 2) {
        u32 col = BlClamp(x / kCellSize, 0, static_cast<int>(BlUniformGrid_GetCols(grid)));
        u32 row = BlClamp(y / kCellSize, 0, static_cast<int>(BlUniformGrid_GetRows(grid)));
        for (void* object = BlUniformGrid_GetNextObjectInCell(grid, col, row, nullptr); object != nullptr;
             object = BlUniformGrid_GetNextObjectInCell(grid, col, row, object)) {
            if (!(BlUniformGrid_GetDataType(grid, object) == 1 && BlUniformGrid_GetGridItemData(grid, object) == self))
                return 1;
        }
    }
    return 0;
}

// 00144288: scans the cone from its far vertex down in half cell rows, upper part then lower part. the position is
// not used.
int BlViewCone_IsInLineofSight(void* cone, void* grid, void* self, blVec2 unused)
{
    SViewCone* view = static_cast<SViewCone*>(cone);
    f32 slope1 = BlViewCone_SlopeFromVertices(cone, 2, 1);
    f32 offset1 = view->vertices[2].y - view->vertices[2].x * slope1;
    f32 slope2 = BlViewCone_SlopeFromVertices(cone, 2, 0);
    f32 offset2 = view->vertices[2].y - view->vertices[2].x * slope2;
    for (int y = static_cast<int>(view->vertices[2].y); static_cast<f32>(y) > view->vertices[1].y;
         y -= kCellSize / 2) {
        if (BlAbs(slope1) <= kSlopeEpsilon)
            break;
        int first;
        int last;
        if (BlAbs(slope2) <= kSlopeEpsilon) {
            first = static_cast<int>(BlMin(view->vertices[2].x, view->vertices[1].x));
            last = static_cast<int>(BlMax(view->vertices[2].x, view->vertices[1].x));
        } else if (floor(static_cast<double>((static_cast<f32>(y) - offset1) / slope1)) <
                   floor(static_cast<double>((static_cast<f32>(y) - offset2) / slope2))) {
            first = BlFloatFloor((static_cast<f32>(y) - offset1) / slope1);
            last = BlFloatCeiling((static_cast<f32>(y) - offset2) / slope2);
        } else {
            first = BlFloatFloor((static_cast<f32>(y) - offset2) / slope2);
            last = BlFloatCeiling((static_cast<f32>(y) - offset1) / slope1);
        }
        if (L_RowBlocked(grid, self, y, first, last))
            return 1;
    }

    slope1 = BlViewCone_SlopeFromVertices(cone, 1, 0);
    offset1 = view->vertices[1].y - view->vertices[1].x * slope1;
    for (int y = static_cast<int>(view->vertices[1].y); static_cast<f32>(y) >= view->vertices[0].y;
         y -= kCellSize / 2) {
        int first;
        int last;
        if (BlAbs(slope1) <= kSlopeEpsilon) {
            f32 x = (static_cast<f32>(y) - offset2) / slope2;
            first = static_cast<int>(BlMin(view->vertices[1].x, x));
            last = static_cast<int>(BlMax(view->vertices[1].x, x));
        } else if (BlAbs(slope2) <= kSlopeEpsilon) {
            f32 x = (static_cast<f32>(y) - offset1) / slope1;
            first = static_cast<int>(BlMin(view->vertices[2].x, x));
            last = static_cast<int>(BlMax(view->vertices[2].x, x));
        } else if (BlFloatFloor((static_cast<f32>(y) - offset1) / slope1) <
                   BlFloatFloor((static_cast<f32>(y) - offset2) / slope2)) {
            first = BlFloatFloor((static_cast<f32>(y) - offset1) / slope1);
            last = BlFloatCeiling((static_cast<f32>(y) - offset2) / slope2);
        } else {
            first = BlFloatFloor((static_cast<f32>(y) - offset2) / slope2);
            last = BlFloatCeiling((static_cast<f32>(y) - offset1) / slope1);
        }
        if (L_RowBlocked(grid, self, y, first, last))
            return 1;
    }
    return 0;
}

// one cell of the cone scan: skipped inside the circle, a duplicate (unless allowed) or with its centre beyond the
// length. col and row are clamped in place, as the original's loop variables are.
static void L_AddConeCell(SViewCone* cone, void* grid, const blVec2& position, blVec2* coords, u32 maxCoords,
    int allowDuplicates, u32* count, u32 col, u32* row)
{
    if (*count >= maxCoords)
        return;
    int found = 0;
    if (allowDuplicates == 0) {
        for (u32 i = 0; i < *count; i++) {
            if (coords[i].x == static_cast<f32>(col) && coords[i].y == static_cast<f32>(*row)) {
                found = 1;
                break;
            }
        }
    }
    if (found != 0)
        return;
    col = BlClamp(col, 0u, BlUniformGrid_GetCols(grid) - 1);
    *row = BlClamp(*row, 0u, BlUniformGrid_GetRows(grid) - 1);
    blVec2 centre = {static_cast<f32>(col * kCellSize) + 20.0f, static_cast<f32>(*row * kCellSize) + 20.0f};
    blVec2 offset = centre - position;
    if (BlVec2_LengthSq(offset) < cone->length * cone->length) {
        coords[*count].x = static_cast<f32>(col);
        coords[*count].y = static_cast<f32>(*row);
        (*count)++;
    }
}

// 00144920: the grid cells (col, row as floats) the cone covers, with the square around the circle first when
// addCircle is set. returns the count.
u32 BlViewCone_GetUniformGridCoords(void* cone, void* grid, blVec2 position, blVec2* coords, u32 maxCoords,
    int addCircle, int allowDuplicates)
{
    SViewCone* view = static_cast<SViewCone*>(cone);
    u32 count = 0;
    if (addCircle != 0) {
        u32 firstCol = BlMax(BlFloatFloor(position.x / 40.0f) - BlFloatFloor(view->radius / 40.0f), 0u);
        u32 lastCol = BlMin(BlFloatFloor(position.x / 40.0f) + BlFloatCeiling(view->radius / 40.0f),
            BlUniformGrid_GetCols(grid) - 1);
        for (u32 col = firstCol; col < lastCol; col++) {
            u32 firstRow = BlMax(BlFloatFloor(position.y / 40.0f) - BlFloatFloor(view->radius / 40.0f), 0u);
            u32 lastRow = BlMin(BlFloatFloor(position.y / 40.0f) + BlFloatCeiling(view->radius / 40.0f),
                BlUniformGrid_GetRows(grid) - 1);
            for (u32 row = firstRow; row < lastRow; row++) {
                if (count < maxCoords) {
                    col = BlClamp(col, 0u, BlUniformGrid_GetCols(grid) - 1);
                    row = BlClamp(row, 0u, BlUniformGrid_GetRows(grid) - 1);
                    coords[count].x = static_cast<f32>(col);
                    coords[count].y = static_cast<f32>(row);
                    count++;
                }
            }
        }
    }

    f32 slope1 = BlViewCone_SlopeFromVertices(cone, 2, 1);
    f32 offset1 = view->vertices[2].y - view->vertices[2].x * slope1;
    f32 slope2 = BlViewCone_SlopeFromVertices(cone, 2, 0);
    f32 offset2 = view->vertices[2].y - view->vertices[2].x * slope2;
    for (int y = static_cast<int>(view->vertices[2].y);
         static_cast<f32>(y) > BlMax(view->vertices[1].y - 40.0f, 0.0f); y -= kCellSize) {
        u32 row = static_cast<u32>(BlMin(floorf(static_cast<f32>(y / kCellSize)),
            static_cast<f32>(BlUniformGrid_GetRows(grid)) - 1.0f));
        if (BlAbs(slope1) <= kSlopeEpsilon)
            break;
        int first;
        int last;
        if (BlAbs(slope2) <= kSlopeEpsilon) {
            first = static_cast<int>(BlMin(view->vertices[2].x, view->vertices[1].x));
            last = static_cast<int>(BlMax(view->vertices[2].x, view->vertices[1].x));
        } else {
            f32 x1 = BlMax((static_cast<f32>(y) - offset1) / slope1, 0.0f);
            f32 x2 = BlMax((static_cast<f32>(y) - offset2) / slope2, 0.0f);
            if (BlFloatFloor(x1) < BlFloatFloor(x2)) {
                first = BlFloatFloor(x1);
                last = BlFloatCeiling(x2);
            } else {
                first = BlFloatFloor(x2);
                last = BlFloatCeiling(x1);
            }
        }
        for (int x = first; x <= last + kCellSize; x += kCellSize) {
            f32 distance = BlSq(position.x - static_cast<f32>(x)) + BlSq(position.y - static_cast<f32>(y));
            if (BlSq(view->radius) >= distance)
                continue;
            u32 col = static_cast<u32>(BlMax(floorf(static_cast<f32>(x / kCellSize)), 0.0f));
            L_AddConeCell(view, grid, position, coords, maxCoords, allowDuplicates, &count, col, &row);
        }
    }

    slope1 = BlViewCone_SlopeFromVertices(cone, 1, 0);
    offset1 = view->vertices[1].y - view->vertices[1].x * slope1;
    for (int y = static_cast<int>(view->vertices[1].y);
         static_cast<f32>(y) >= BlMax(view->vertices[0].y - 40.0f, 0.0f); y -= kCellSize) {
        u32 row = BlMin(BlFloatFloor(static_cast<f32>(y / kCellSize)), BlUniformGrid_GetRows(grid) - 1);
        int first;
        int last;
        if (BlAbs(slope1) <= kSlopeEpsilon) {
            f32 x = BlMax((static_cast<f32>(y) - offset2) / slope2, 0.0f);
            first = static_cast<int>(BlMin(view->vertices[1].x, x));
            last = static_cast<int>(BlMax(view->vertices[1].x, x));
        } else if (BlAbs(slope2) <= kSlopeEpsilon) {
            f32 x = BlMax((static_cast<f32>(y) - offset1) / slope1, 0.0f);
            first = static_cast<int>(BlMin(view->vertices[2].x, x));
            last = static_cast<int>(BlMax(view->vertices[2].x, x));
        } else {
            f32 x1 = BlMax((static_cast<f32>(y) - offset1) / slope1, 0.0f);
            f32 x2 = BlMax((static_cast<f32>(y) - offset2) / slope2, 0.0f);
            if (BlFloatFloor(x1) < BlFloatFloor(x2)) {
                first = BlFloatFloor(x1);
                last = BlFloatCeiling(x2);
            } else {
                first = BlFloatFloor(x2);
                last = BlFloatCeiling(x1);
            }
        }
        for (int x = first; x <= last + kCellSize; x += kCellSize) {
            f32 distance = BlSq(position.x - static_cast<f32>(x)) + BlSq(position.y - static_cast<f32>(y));
            if (BlSq(view->radius) >= distance)
                continue;
            u32 col = static_cast<u32>(BlMax(static_cast<f32>(BlFloatFloor(static_cast<f32>(x / kCellSize))), 0.0f));
            L_AddConeCell(view, grid, position, coords, maxCoords, allowDuplicates, &count, col, &row);
        }
    }
    return count;
}

// 001455c0
void BlViewCone_Free(void* cone)
{
    if (cone != nullptr)
        free(cone);
}

// 001455dc: 0 for a vertical edge.
f32 BlViewCone_SlopeFromVertices(void* cone, u32 a, u32 b)
{
    const blVec2* vertices = static_cast<SViewCone*>(cone)->vertices;
    if (vertices[b].x - vertices[a].x == 0.0f)
        return 0.0f;
    return (vertices[b].y - vertices[a].y) / (vertices[b].x - vertices[a].x);
}

// 00145668
blVec2 BlViewCone_GetVertex(void* cone, u32 index)
{
    return static_cast<SViewCone*>(cone)->vertices[index];
}

// 0014568c
f32 BlViewCone_GetCircleRadius(void* cone)
{
    if (cone == nullptr)
        return 0.0f;
    return static_cast<SViewCone*>(cone)->radius;
}
