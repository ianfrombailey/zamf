#include "bl_permdata.h"

#include "bl_filemgr.h"
#include "bl_func.h"
#include "bl_hashtable.h"
#include "bl_mutablebuffer.h"

// 00403e14
blHashTable<u32, 4>* s_pPermDataHash;

// 00121964
void BlPermData_ReleaseHashTable()
{
    if (s_pPermDataHash != nullptr) {
        delete s_pPermDataHash;
        s_pPermDataHash = nullptr;
    }
}

// 0012199c: made on first use, filled from permdata.blpd in the documents folder ('BLPD' version 1: a count, then
// key and value pairs).
static blHashTable<u32, 4>* L_BlPermData_GetHashTable()
{
    char path[516];
    if (s_pPermDataHash == nullptr) {
        s_pPermDataHash = new blHashTable<u32, 4>(0x200);
        if (BlFileMgr_FindFilePathFromDocuments(path, sizeof(path), "permdata.blpd") == kBlErrorSuccess) {
            void* buffer = BlMutableBuffer_Create(0, nullptr);
            if (BlFileMgr_LoadBlFile(path, 0x44504c42, 1, buffer, nullptr) == kBlErrorSuccess) {
                u32* data = reinterpret_cast<u32*>(BlMutableBuffer_GetData(buffer));
                for (u32 i = 0; i < data[0]; i++)
                    s_pPermDataHash->SetItem(data[i * 2 + 1], data[i * 2 + 2]);
            }
            BlMutableBuffer_Destroy(buffer);
        }
    }
    return s_pPermDataHash;
}

// 00121ad4: writes count << 5 bytes although the data is count * 8 + 4, as in the original; the buffer holds 512
// pairs.
static void L_BlPermData_SaveNow()
{
    char documents[516];
    char path[516];
    u32 data[1025];
    blHashTable<u32, 4>* table = L_BlPermData_GetHashTable();
    u32 count = table->GetNumItems();
    u32 size = count << 5;
    data[0] = count;
    u32* pairs = data + 1;
    u32 i = 0;
    u32* value = nullptr;
    u32 key;
    while (table->IterationHasNext(value) && i < count) {
        value = table->IterationNext(value, &key);
        pairs[i * 2] = key;
        pairs[i * 2 + 1] = *value;
        i++;
    }
    BlFileMgr_GetDocumentsPath(documents, sizeof(documents), nullptr);
    BlStrPrintf(__FILE__, __LINE__, path, sizeof(path), "%s/permdata.blpd", documents);
    BlFileMgr_SaveBlFile(path, 0x44504c42, 1, reinterpret_cast<const u8*>(data), size, 0, 1, nullptr);
}

// 00121c0c
u32 BlPermData_GetUInt(u32 key)
{
    u32* value = L_BlPermData_GetHashTable()->GetItem(key);
    return value != nullptr ? *value : 0;
}

// 00121c40
int BlPermData_GetInt(u32 key)
{
    u32* value = L_BlPermData_GetHashTable()->GetItem(key);
    return value != nullptr ? static_cast<int>(*value) : 0;
}

// 00121c74
f32 BlPermData_GetFloat(u32 key)
{
    u32* value = L_BlPermData_GetHashTable()->GetItem(key);
    f32 result = 0.0f;
    if (value != nullptr)
        memcpy(&result, value, 4);
    return result;
}

// 00121cac: saved at once.
void BlPermData_SetUInt(u32 key, u32 value)
{
    blHashTable<u32, 4>* table = L_BlPermData_GetHashTable();
    table->SetItem(key, value);
    L_BlPermData_SaveNow();
}

// 00121cd8
void BlPermData_SetInt(u32 key, int value)
{
    blHashTable<u32, 4>* table = L_BlPermData_GetHashTable();
    table->SetItem(key, static_cast<u32>(value));
    L_BlPermData_SaveNow();
}

// 00121d08
void BlPermData_SetFloat(u32 key, f32 value)
{
    blHashTable<u32, 4>* table = L_BlPermData_GetHashTable();
    u32 bits;
    memcpy(&bits, &value, 4);
    table->SetItem(key, bits);
    L_BlPermData_SaveNow();
}

// 00121d38
bool BlPermData_VarExists(u32 key)
{
    return L_BlPermData_GetHashTable()->GetItem(key) != nullptr;
}
