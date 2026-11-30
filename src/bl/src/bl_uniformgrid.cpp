#include "bl_uniformgrid.h"

#include "bl_dynamicpool.h"

#include <cstdlib>

using GridPool = blDynamicPool<blGridObject, 0xffffffffu>;

struct SUniformGrid {
    blGridObject** cells; // 0x0
    u32 cols; // 0x4
    u32 rows; // 0x8
    GridPool* pool; // 0xc
};
CHECK_SIZE(SUniformGrid, 0x10);

// 00142238
static u32 L_ConvertColAndRowToIndex(SUniformGrid* grid, u32 col, u32 row)
{
    return grid->cols * row + col;
}

// 00142254
void* BlUniformGrid_Create(u32 cols, u32 rows, u32 maxObjects)
{
    SUniformGrid* grid = static_cast<SUniformGrid*>(malloc(sizeof(SUniformGrid)));
    if (grid == nullptr)
        return nullptr;
    grid->cells = static_cast<blGridObject**>(malloc(rows * cols * sizeof(blGridObject*)));
    for (u32 i = 0; i < rows * cols; i++)
        grid->cells[i] = nullptr;
    if (grid->cells == nullptr)
        return nullptr;
    grid->pool = new GridPool(maxObjects);
    grid->cols = cols;
    grid->rows = rows;
    return grid;
}

// 001422f8: the grid struct itself is not freed.
int BlUniformGrid_Destroy(void* handle)
{
    SUniformGrid* grid = static_cast<SUniformGrid*>(handle);
    grid->pool->ReleaseAll();
    delete grid->pool;
    if (grid->cells != nullptr)
        free(grid->cells);
    grid->cells = nullptr;
    return 0;
}

// 00142340: clears the cell array pointer after each cell, so a second cell reads through null (faithful).
int BlUniformGrid_Reset(void* handle)
{
    SUniformGrid* grid = static_cast<SUniformGrid*>(handle);
    for (u32 row = 0; row < grid->rows; row++) {
        for (u32 col = 0; col < grid->cols; col++) {
            BlUniformGrid_RemoveAllObjectsFromCell(grid, col, row);
            grid->cells = nullptr;
        }
    }
    return 0;
}

// 001423a4
int BlUniformGrid_RemoveAllObjectsFromCell(void* handle, u32 col, u32 row)
{
    SUniformGrid* grid = static_cast<SUniformGrid*>(handle);
    u32 index = L_ConvertColAndRowToIndex(grid, col, row);
    if (index > grid->rows * grid->cols)
        return 4;
    blGridObject* object = grid->cells[index];
    while (object != nullptr) {
        grid->cells[index] = object->pNext;
        grid->pool->Release(object);
        object = grid->cells[index];
    }
    grid->cells[index] = nullptr;
    return 0;
}

// 0014243c
blGridObject* BlUniformGrid_GetObjectFromCell(void* handle, int col, int row, void* data)
{
    SUniformGrid* grid = static_cast<SUniformGrid*>(handle);
    if (static_cast<u32>(row) < grid->rows && static_cast<u32>(col) < grid->cols) {
        u32 index = L_ConvertColAndRowToIndex(grid, col, row);
        for (blGridObject* object = grid->cells[index]; object != nullptr; object = object->pNext) {
            if (object->data == data)
                return object;
        }
    }
    return nullptr;
}

// 001424b0: also removes the objects with the same data in the four neighbouring cells.
int BlUniformGrid_RemoveObject(void* handle, void* target)
{
    SUniformGrid* grid = static_cast<SUniformGrid*>(handle);
    blGridObject* removed = static_cast<blGridObject*>(target);
    bool found = false;
    void* data = removed->data;
    blGridObject** cell = &grid->cells[removed->index];
    int col = 0;
    int row = 0;
    blGridObject* object = *cell;
    while (object != nullptr && !found) {
        if (object == removed) {
            blGridObject* prev = object->pPrev;
            blGridObject* next = object->pNext;
            if (*cell == object) {
                *cell = next;
                if (*cell != nullptr)
                    (*cell)->pPrev = nullptr;
            } else {
                prev->pNext = next;
                if (next != nullptr)
                    next->pPrev = prev;
            }
            col = static_cast<int>(object->col);
            row = static_cast<int>(object->row);
            object->pPrev = nullptr;
            object->pNext = nullptr;
            grid->pool->Release(object);
            object = nullptr;
            found = true;
        }
        if (!found)
            object = object->pNext;
    }
    if (!found)
        return 4;
    blGridObject* other = BlUniformGrid_GetObjectFromCell(grid, col - 1, row, data);
    if (other != nullptr)
        BlUniformGrid_RemoveObject(grid, other);
    other = BlUniformGrid_GetObjectFromCell(grid, col + 1, row, data);
    if (other != nullptr)
        BlUniformGrid_RemoveObject(grid, other);
    other = BlUniformGrid_GetObjectFromCell(grid, col, row - 1, data);
    if (other != nullptr)
        BlUniformGrid_RemoveObject(grid, other);
    other = BlUniformGrid_GetObjectFromCell(grid, col, row + 1, data);
    if (other != nullptr)
        BlUniformGrid_RemoveObject(grid, other);
    return 0;
}

// 0014262c: fails when the cell already holds the data or the pool is full.
blGridObject* BlUniformGrid_CreateObject(void* handle, u32 col, u32 row, void* data, u32 type)
{
    SUniformGrid* grid = static_cast<SUniformGrid*>(handle);
    u32 index = L_ConvertColAndRowToIndex(grid, col, row);
    blGridObject* object = nullptr;
    while ((object = BlUniformGrid_GetNextObjectInCell(grid, col, row, object)) != nullptr) {
        if (object->data == data)
            return nullptr;
    }
    if (!grid->pool->CanReserve())
        return nullptr;
    object = grid->pool->Reserve();
    object->col = static_cast<f32>(col);
    object->row = static_cast<f32>(row);
    object->data = data;
    object->index = index;
    object->type = type;
    if (grid->cells[index] == nullptr) {
        object->pNext = nullptr;
        object->pPrev = nullptr;
        grid->cells[index] = object;
        return object;
    }
    blGridObject* head = grid->cells[index];
    grid->cells[index] = object;
    object->pPrev = nullptr;
    object->pNext = head;
    head->pPrev = object;
    return object;
}

// 00142738
blGridObject* BlUniformGrid_GetNextObjectInCell(void* handle, u32 col, u32 row, void* object)
{
    SUniformGrid* grid = static_cast<SUniformGrid*>(handle);
    u32 index = L_ConvertColAndRowToIndex(grid, col, row);
    if (object == nullptr)
        return grid->cells[index];
    return static_cast<blGridObject*>(object)->pNext;
}

// 00142780
void* BlUniformGrid_GetGridItemData(void* grid, void* object)
{
    if (object == nullptr || grid == nullptr)
        return nullptr;
    return static_cast<blGridObject*>(object)->data;
}

// 001427ac
blGridObject* BlUniformGrid_GetGridItemWithData(void* handle, void* data)
{
    SUniformGrid* grid = static_cast<SUniformGrid*>(handle);
    blGridObject* object = nullptr;
    do {
        if (!grid->pool->IterationHasNext(object))
            return nullptr;
        object = grid->pool->IterationNext(object);
    } while (object->data != data);
    return object;
}

// 00142800
u32 BlUniformGrid_GetRows(void* grid)
{
    return static_cast<SUniformGrid*>(grid)->rows;
}

// 00142814
u32 BlUniformGrid_GetCols(void* grid)
{
    return static_cast<SUniformGrid*>(grid)->cols;
}

// 00142828
blGridObject* BlUniformGrid_GetHeadObj(void* grid, u32 cell)
{
    if (grid == nullptr)
        return nullptr;
    return static_cast<SUniformGrid*>(grid)->cells[cell];
}

// 00142850
int BlUniformGrid_CellIsOccupied(void* grid, u32 cell)
{
    if (grid == nullptr)
        return 0;
    return static_cast<SUniformGrid*>(grid)->cells[cell] != nullptr ? 1 : 0;
}

// 00142880
u32 BlUniformGrid_GetDataType(void* grid, void* object)
{
    return static_cast<blGridObject*>(object)->type;
}

// 00142894
u32 BlUniformGrid_GetNumCells(void* grid)
{
    return static_cast<SUniformGrid*>(grid)->cols * static_cast<SUniformGrid*>(grid)->rows;
}

// 001428ac
u32 BlUniformGrid_GetNumEmptyCells(void* grid)
{
    u32 cells = BlUniformGrid_GetNumCells(grid);
    u32 empty = 0;
    for (u32 i = 0; i < cells; i++) {
        if (!BlUniformGrid_CellIsOccupied(grid, i))
            empty++;
    }
    return empty;
}

// 00142904: maxCells is never checked.
int BlUniformGrid_GetCellListContainingObject(void* handle, void* data, u32 type, blVec2* cells, u32 maxCells)
{
    SUniformGrid* grid = static_cast<SUniformGrid*>(handle);
    int count = 0;
    for (u32 col = 0; col < grid->cols; col++) {
        for (u32 row = 0; row < grid->rows; row++) {
            for (blGridObject* object = BlUniformGrid_GetNextObjectInCell(grid, col, row, nullptr); object != nullptr;
                 object = BlUniformGrid_GetNextObjectInCell(grid, col, row, object)) {
                if (BlUniformGrid_GetDataType(grid, object) == type
                    && BlUniformGrid_GetGridItemData(grid, object) == data) {
                    cells[count].x = static_cast<f32>(static_cast<s32>(col));
                    cells[count].y = static_cast<f32>(static_cast<s32>(row));
                    count++;
                }
            }
        }
    }
    return count;
}
