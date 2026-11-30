// a cols x rows grid of cells, each a linked list of objects from a pool, from bl_uniformgrid.cpp.
#pragma once

#include "bl.h"

struct blGridObject {
    void* data; // 0x00
    u32 index; // 0x04: the cell
    f32 col; // 0x08
    f32 row; // 0x0c
    blGridObject* pPrev; // 0x10
    blGridObject* pNext; // 0x14
    u32 type; // 0x18
    ~blGridObject() {}
};
CHECK_OFFSET(blGridObject, pNext, 0x14);
CHECK_SIZE(blGridObject, 0x1c);

void* BlUniformGrid_Create(u32 cols, u32 rows, u32 maxObjects);
int BlUniformGrid_Destroy(void* grid);
int BlUniformGrid_Reset(void* grid);
int BlUniformGrid_RemoveAllObjectsFromCell(void* grid, u32 col, u32 row);
blGridObject* BlUniformGrid_GetObjectFromCell(void* grid, int col, int row, void* data);
int BlUniformGrid_RemoveObject(void* grid, void* object);
blGridObject* BlUniformGrid_CreateObject(void* grid, u32 col, u32 row, void* data, u32 type);
blGridObject* BlUniformGrid_GetNextObjectInCell(void* grid, u32 col, u32 row, void* object);
void* BlUniformGrid_GetGridItemData(void* grid, void* object);
blGridObject* BlUniformGrid_GetGridItemWithData(void* grid, void* data);
u32 BlUniformGrid_GetRows(void* grid);
u32 BlUniformGrid_GetCols(void* grid);
blGridObject* BlUniformGrid_GetHeadObj(void* grid, u32 cell);
int BlUniformGrid_CellIsOccupied(void* grid, u32 cell);
u32 BlUniformGrid_GetDataType(void* grid, void* object);
u32 BlUniformGrid_GetNumCells(void* grid);
u32 BlUniformGrid_GetNumEmptyCells(void* grid);
int BlUniformGrid_GetCellListContainingObject(void* grid, void* data, u32 type, blVec2* cells, u32 maxCells);
