#include "bl_csvparser.h"

#include "bl_file.h"
#include "bl_func.h"
#include "bl_guardedarray.h"

#include <cstdlib>

struct SCsvParser {
    char* text; // 0x0
    char cell[0x1000]; // 0x4
    u32 pos; // 0x1004
    u32 column; // 0x1008
    u32 row; // 0x100c
    u32 lastColumn; // 0x1010
    u32 lastRow; // 0x1014
    u32 stackDepth; // 0x1018
    blGuardedArray<u32, 512> stack; // 0x101c
};
CHECK_OFFSET(SCsvParser, stack, 0x101c);
CHECK_SIZE(SCsvParser, 0x181c);

// host helper for the cell loop that NextColumn and ReadCurrentCell share. "\t" writes a tab and a backslash, as
// in the original; the cell size is not checked.
static void L_ReadCell(SCsvParser* parser)
{
    while (parser->text[parser->pos] == ' ')
        parser->pos++;
    bool quoted = parser->text[parser->pos] == '"';
    if (quoted)
        parser->pos++;
    u32 length = 0;
    for (;;) {
        char c = parser->text[parser->pos];
        if (c == '\0' || c == '\n' || c == '\r')
            break;
        if (!quoted && c == ',')
            break;
        if (quoted && c == '"') {
            parser->pos++;
            if (parser->text[parser->pos] == '"') {
                parser->cell[length] = parser->text[parser->pos];
                parser->pos++;
                length++;
            } else {
                quoted = false;
            }
        } else if (c == '\\') {
            char next = parser->text[parser->pos + 1];
            if (next == 'n') {
                parser->cell[length] = '\n';
                parser->pos += 2;
                length++;
            } else {
                if (next == 't') {
                    parser->cell[length] = '\t';
                    parser->pos += 2;
                    length++;
                }
                parser->cell[length] = '\\';
                parser->pos++;
                length++;
            }
        } else {
            parser->cell[length] = c;
            parser->pos++;
            length++;
        }
    }
    parser->cell[length] = '\0';
}

// 001058a4: the text alloc is not checked.
void* BlCsvParser_Open(const char* path)
{
    void* file = BlFile_Open(path, kBlFileOpenRead);
    if (file == nullptr)
        return nullptr;
    u32 size = BlFile_GetSize(file);
    char* text = static_cast<char*>(malloc(size + 1));
    text[size] = '\0';
    BlFile_Read(file, reinterpret_cast<u8*>(text), size);
    BlFile_Close(file);
    SCsvParser* parser = static_cast<SCsvParser*>(malloc(sizeof(SCsvParser)));
    if (parser == nullptr)
        return nullptr;
    parser->text = text;
    parser->cell[0] = '\0';
    parser->pos = 0;
    parser->column = 0;
    parser->row = 0;
    parser->lastColumn = 0;
    parser->lastRow = 0;
    parser->stackDepth = 0;
    parser->stack[0] = 0;
    return parser;
}

// 0010598c
void BlCsvParser_Close(void* handle)
{
    SCsvParser* parser = static_cast<SCsvParser*>(handle);
    if (parser->text != nullptr)
        free(parser->text);
    if (parser != nullptr)
        free(parser);
}

// 001059bc
bool BlCsvParser_HasRow(void* handle)
{
    SCsvParser* parser = static_cast<SCsvParser*>(handle);
    return parser->text[parser->pos] != '\0';
}

// 001059e0: only commas before the end of the line.
bool BlCsvParser_IsEmptyRow(void* handle)
{
    SCsvParser* parser = static_cast<SCsvParser*>(handle);
    for (u32 pos = parser->pos;; pos++) {
        char c = parser->text[pos];
        if (c == '\0' || c == '\r' || c == '\n')
            break;
        if (c != ',')
            return false;
    }
    return true;
}

// 00105a4c
bool BlCsvParser_HasColumn(void* handle)
{
    SCsvParser* parser = static_cast<SCsvParser*>(handle);
    char c = parser->text[parser->pos];
    return !(c == '\0' || c == '\n' || c == '\r');
}

// 00105a98: skips rows starting with '#'.
void BlCsvParser_NextRow(void* handle)
{
    SCsvParser* parser = static_cast<SCsvParser*>(handle);
    while (parser->text[parser->pos] != '\0' && parser->text[parser->pos] != '\n')
        parser->pos++;
    if (parser->text[parser->pos] == '\n')
        parser->pos++;
    if (parser->text[parser->pos] == '#')
        BlCsvParser_NextRow(handle);
    parser->lastColumn = parser->column;
    parser->lastRow = parser->row;
    parser->column = 0;
    parser->row++;
}

// 00105b60
char* BlCsvParser_NextColumn(void* handle)
{
    SCsvParser* parser = static_cast<SCsvParser*>(handle);
    L_ReadCell(parser);
    while (parser->text[parser->pos] == ' ')
        parser->pos++;
    if (parser->text[parser->pos] == ',')
        parser->pos++;
    parser->lastColumn = parser->column;
    parser->lastRow = parser->row;
    parser->column++;
    return parser->cell;
}

// 00105de4
char* BlCsvParser_ReadCurrentCell(void* handle)
{
    SCsvParser* parser = static_cast<SCsvParser*>(handle);
    u32 pos = parser->pos;
    L_ReadCell(parser);
    parser->pos = pos;
    return parser->cell;
}

// 00105ff8: the column counters still move.
char* BlCsvParser_PeekColumn(void* handle)
{
    SCsvParser* parser = static_cast<SCsvParser*>(handle);
    u32 pos = parser->pos;
    char* cell = BlCsvParser_NextColumn(handle);
    parser->pos = pos;
    return cell;
}

// 0010602c: spreadsheet style, like "B12". a column past Z gives "BA" and not "AA".
void BlCsvParser_GetLastCellName(void* handle, char* text, u32 size)
{
    SCsvParser* parser = static_cast<SCsvParser*>(handle);
    char name[128];
    u32 length = 0;
    u32 column = parser->lastColumn;
    do {
        if (length + 1 > 0x7f)
            break;
        name[length] = static_cast<char>(column % 26 + 'A');
        length++;
        column /= 26;
    } while (column != 0);
    for (u32 i = 0; i < length >> 1; i++) {
        char c = name[i];
        name[i] = name[length - i - 1];
        name[length - i - 1] = c;
    }
    name[length] = '\0';
    BlStrPrintf(__FILE__, __LINE__, text, size, "%s%u", name, parser->lastRow + 1);
}

// 00106154: not bounds checked.
void BlCsvParser_PushPos(void* handle)
{
    SCsvParser* parser = static_cast<SCsvParser*>(handle);
    parser->stack[parser->stackDepth] = parser->pos;
    parser->stackDepth++;
}

// 0010619c
void BlCsvParser_PopPos(void* handle)
{
    SCsvParser* parser = static_cast<SCsvParser*>(handle);
    if (parser->stackDepth != 0) {
        parser->stackDepth--;
        parser->pos = parser->stack[parser->stackDepth];
    }
}
