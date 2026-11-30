// a reader for csv files, from bl_csvparser.cpp.
#pragma once

#include "bl.h"

void* BlCsvParser_Open(const char* path);
void BlCsvParser_Close(void* parser);
bool BlCsvParser_HasRow(void* parser);
bool BlCsvParser_IsEmptyRow(void* parser);
bool BlCsvParser_HasColumn(void* parser);
void BlCsvParser_NextRow(void* parser);
char* BlCsvParser_NextColumn(void* parser);
char* BlCsvParser_ReadCurrentCell(void* parser);
char* BlCsvParser_PeekColumn(void* parser);
void BlCsvParser_GetLastCellName(void* parser, char* text, u32 size);
void BlCsvParser_PushPos(void* parser);
void BlCsvParser_PopPos(void* parser);
