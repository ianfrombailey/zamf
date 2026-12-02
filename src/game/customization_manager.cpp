#include "customization_manager.h"
#include "Decomp.h"
#include "decorator_player.h"
#include "episode_manager.h"
#include "global.h"
#include "zamf_utilities.h"
#include "bl_commandbuffer.h"
#include "bl_func.h"
#include "bl_mutablebuffer.h"
#include "bl_random.h"
#include "bl_resourcemgr.h"
#include "bl_textureatlas.h"
#include "bloo/bl_app.h"
#include "bloo/bl_buffermanager.h"
#include "bloo/bl_levelobject.h"
#include "bloo/bl_objectmanager.h"
#include "bloo/bl_popup.h"
#include "bloo/bl_rendermanager.h"
#include "bloo/bl_sceneobject.h"

// a character key for the active part table (the original keys by the 32-bit pointer).
static u32 L_CharacterKey(CharacterBase* character)
{
    return (u32)(uintptr_t)character;
}

// 003fe83c: the slot names by index.
static const char* const s_slotNames[12] = {"head", "hair", "nose", "mouth", "body", "hands", "legs", "feet",
    "accessory_head", "accessory_body", "accessory_belt", "accessory_back"};

// 001645a8
CustomizationManager::CustomizationManager()
{
    m_pActive = nullptr;
    BlMemZero(&m_generatedLists, sizeof(m_generatedLists));
    BlMemZero(&m_lists, sizeof(m_lists));
    BlMemZero(&m_strings, sizeof(m_strings));
    m_pActive = new blHashTable<CustomizationPartList, 4>(5);
}

// 00164614
CustomizationManager::~CustomizationManager()
{
    CustomizationPartList* list = nullptr;
    while (m_pActive->IterationHasNext(list)) {
        u32 key = 0;
        list = m_pActive->IterationNext(list, &key);
        if (list->count != 0) {
            CharacterBase* character = list->parts[0].pCharacter;
            if (ClearCustomizationsForCharacter(character, list) != 0)
                list = nullptr;
        }
    }
    if (m_pActive != nullptr) {
        delete m_pActive;
        m_pActive = nullptr;
    }
    if (m_pConfigurations != nullptr)
        free(m_pConfigurations);
    if (m_pParts != nullptr)
        free(m_pParts);
    if (m_pCustomizations != nullptr)
        free(m_pCustomizations);
    BlStringTable_Free(&m_strings);
    BlListManager_Free(&m_generatedLists);
    BlListManager_Free(&m_lists);
    m_pCustomizations = nullptr;
    m_pParts = nullptr;
    m_pConfigurations = nullptr;
    m_numConfigurations = 0;
    m_unknown74 = 0;
    m_numCustomizations = 0;
    m_numParts = 0;
}

// 00164754
void CustomizationManager::Init()
{
    if (BlListManager_Init(&m_generatedLists, "customization_lists_generated.blls", nullptr, nullptr, 300) != 0)
        BlDebug_PushError((blErrorCode)2, __FILE__, __LINE__, false);
    if (BlListManager_Init(&m_lists, "customization_lists.blls", nullptr, nullptr, 300) != 0)
        BlDebug_PushError((blErrorCode)2, __FILE__, __LINE__, false);
    m_pCustomizations = nullptr;
    m_pParts = nullptr;
    m_pConfigurations = nullptr;
    m_numConfigurations = 0;
    m_unknown74 = 0;
    m_numCustomizations = 0;
    m_numParts = 0;
    BlMemZero(&m_list, sizeof(m_list));
    if (SerializeInCustomizations() != 0)
        BlDebug_PushError((blErrorCode)0xc, __FILE__, __LINE__, false);
    if (SerializeInCharacterConfigurations() != 0)
        BlDebug_PushError((blErrorCode)0xc, __FILE__, __LINE__, false);
    m_list.count = 0;
}

// 00164870: character_configurations.zfcc, plain 0x74 records.
int CustomizationManager::SerializeInCharacterConfigurations()
{
    void* buffer = BlMutableBuffer_CreateInt(0, __FILE__, __LINE__, nullptr);
    int error = BlResourceMgr_LoadBlFile("character_configurations.zfcc", 0x4343465a, 1, buffer, nullptr);
    if (error != 0)
        return error;
    int* data = (int*)BlMutableBuffer_GetData(buffer);
    CharacterBase::SCustomization* configurations = (CharacterBase::SCustomization*)malloc(data[0] * 0x74);
    BlMemCpy(configurations, data + 1, data[0] * 0x74);
    m_pConfigurations = configurations;
    m_numConfigurations = data[0];
    BlMutableBuffer_Destroy(buffer);
    return 0;
}

// 00164920: customizations.zfco: counts, the 0x54 customization records, the 0xc part records, then the string
// table. The records hold string offsets and a part index; on the host they are widened into the pointer structs.
int CustomizationManager::SerializeInCustomizations()
{
    void* buffer = BlMutableBuffer_CreateInt(0, __FILE__, __LINE__, nullptr);
    int error = BlResourceMgr_LoadBlFile("customizations.zfco", 0x4f43465a, 9, buffer, nullptr);
    if (error != 0)
        return error;
    u32* data = (u32*)BlMutableBuffer_GetData(buffer);
    u32* records = data + 2;
    m_numCustomizations = data[0];
    m_numParts = data[1];
    m_pCustomizations = (SCustomization*)malloc(data[0] * sizeof(SCustomization));
    for (u32 i = 0; i < data[0]; i++) {
        const u32* r = records + i * 0x15;
        SCustomization* c = &m_pCustomizations[i];
        memcpy(&c->id, r, 0x18);
        c->name = (const char*)(uintptr_t)r[6];
        memcpy(&c->unknown1C, r + 7, 0x30);
        c->partCount = r[0x12];
        c->parts = (SCustomizationPart*)(uintptr_t)r[0x13];
        c->pBase = (SCustomization*)(uintptr_t)r[0x14];
    }
    u32 count = data[0];
    m_pParts = (SCustomizationPart*)malloc(data[1] * sizeof(SCustomizationPart));
    const u32* parts = records + count * 0x15;
    for (u32 i = 0; i < data[1]; i++) {
        m_pParts[i].resource = (const char*)(uintptr_t)parts[i * 3];
        m_pParts[i].unknown4 = parts[i * 3 + 1];
        m_pParts[i].remapped = parts[i * 3 + 2];
    }
    u32 numParts = data[1];
    error = BlStringTable_SerializeIntoNewData(&m_strings, (const u8*)(parts + numParts * 3), nullptr);
    if (error != 0)
        return error;
    for (u32 i = 0; i < data[0]; i++) {
        SCustomization* customization = &m_pCustomizations[i];
        customization->name = BlStringTable_RemapString(&m_strings, customization->name);
        if (customization->list != (u32)BlHash("storeicons"))
            MapToStoreIconCustomization(customization);
    }
    for (u32 i = 0; i < data[0]; i++) {
        u32 partCount = m_pCustomizations[i].partCount;
        m_pCustomizations[i].parts = m_pParts + (uintptr_t)m_pCustomizations[i].parts;
        for (u32 j = 0; j < partCount; j++) {
            SCustomizationPart* part = &m_pCustomizations[i].parts[j];
            if (part->remapped == 0) {
                part->resource = BlStringTable_RemapString(&m_strings, part->resource);
                part->remapped = 1;
            }
        }
    }
    BlMutableBuffer_Destroy(buffer);
    return 0;
}

// 00164b80: the store icon record of the same slot, part and gender.
void CustomizationManager::MapToStoreIconCustomization(SCustomization* customization)
{
    for (u32 i = 0; i < m_numCustomizations; i++) {
        SCustomization* found = &m_pCustomizations[i];
        if (found->list == (u32)BlHash("storeicons") && found->part == customization->part &&
            found->slot == customization->slot && found->gender == customization->gender) {
            customization->pBase = found;
            return;
        }
    }
}

// 00164c08
CharacterBase::SCustomization* CustomizationManager::GetCharacterCustomizations(u32 type)
{
    for (u32 i = 0; i < m_numConfigurations; i++) {
        if (m_pConfigurations[i].unknown0 == type)
            return &m_pConfigurations[i];
    }
    return nullptr;
}

// 00164c58: the user data is the character.
void CustomizationManager::RecycleCharacter(blEvent* event)
{
    CharacterBase* character = (CharacterBase*)event->m_pUserData;
    if (character == nullptr)
        return;
    if (character != nullptr && HasActiveCustomizations(character) != 0)
        ClearCustomizationsForCharacter(character, nullptr);
}

// picks a random colour from a colour list.
static const char* L_RandomColour(blListManager* lists, const char* name)
{
    u32 count = BlListManager_GetListSize(lists, BlHash(name));
    u32 index = BlRandom_NextUInt(0, count - 1);
    return BlListManager_GetItemAtIndex(lists, BlHash(name), index);
}

// 00164ca4: dresses a character from its configuration ("random" picks, "default" shows the base parts, "none"
// hides); a failed random pick is retried up to four times.
u32 CustomizationManager::Customize(CharacterBase* character)
{
    u32 result = 0;
    CharacterBase::SCustomization* configuration = GetCharacterCustomizations(character->GetLevelObject()->GetType());
    if (configuration == nullptr)
        return 0;
    u32 random = BlHash("random");
    u32 standard = BlHash("default");
    u32 none = BlHash("none");
    if (configuration->gender == random)
        character->SetGender(BlRandom_NextUInt(1, 2));
    else
        character->SetGender(configuration->gender);
    u32 zombie = character->GetLevelObject()->GetMetatype() == kMetatype_Zombie;
    const char* colour;
    if (configuration->colours[0] == random) {
        if (zombie == 0)
            colour = L_RandomColour(&m_lists, "player_colours:skin");
        else
            colour = L_RandomColour(&m_lists, "zombie_colours:skin");
        if (colour != nullptr)
            character->SetSkinColour(BlColour_FromHexString(colour));
    } else {
        character->SetSkinColour(configuration->colours[0]);
    }
    if (configuration->colours[1] == random) {
        if (zombie == 0)
            colour = L_RandomColour(&m_lists, "player_colours:hair");
        else
            colour = L_RandomColour(&m_lists, "zombie_colours:hair");
        if (colour != nullptr)
            character->SetHairColour(BlColour_FromHexString(colour));
    } else {
        character->SetHairColour(configuration->colours[1]);
    }
    if (configuration->colours[2] == random) {
        if (zombie == 0)
            colour = L_RandomColour(&m_lists, "player_colours:eyes");
        else
            colour = L_RandomColour(&m_lists, "zombie_colours:eyes");
        if (colour != nullptr)
            character->SetEyeColour(BlColour_FromHexString(colour));
    } else {
        character->SetEyeColour(configuration->colours[2]);
    }
    u32 retries = 0;
    for (u32 i = 0; i < 12; i++) {
        u32 slot = BlHash(GetSlotNameFromIndex(i));
        u32 part = configuration->customizations[i];
        u32 slotColour = configuration->slotColours[i];
        character->SetSlotColour(i, slotColour);
        if (part == none) {
            character->m_pData->customization.customizations[i] = none;
            HidePartsForSlot(character->GetSceneObject(), slot, 0);
            continue;
        }
        if (part == random) {
            const char* item = GetRandomItemForCharacter(character, i);
            part = standard;
            if (item != nullptr)
                part = BlHash(item);
        }
        if (part == standard) {
            ShowPartsForSlot(character->GetSceneObject(), slot, 0, 0, zombie);
            SCustomization* first = GetFirstDefaultCustomizationForSlot(character, slot);
            if (first == nullptr)
                character->m_pData->customization.customizations[i] = none;
            else
                character->m_pData->customization.customizations[i] = first->id;
        } else {
            u32 done = Customize(character, slot, part, slotColour, 0);
            if (done == 0 && part != standard && retries < 4) {
                retries++;
                i--;
            } else {
                retries = 0;
                result |= done;
            }
        }
    }
    return result;
}

// 00165258: the 2d scene's customization tag (boy for anything unknown).
u32 CustomizationManager::GetResourceTag(const char* resource)
{
    u32 tag = BlHash("boy");
    if (BlHash(resource) == BlHash("bosszombie.bl2d"))
        tag = BlHash("bosszombie");
    else if (BlHash(resource) == BlHash("boy.bl2d"))
        tag = BlHash("boy");
    else if (BlHash(resource) == BlHash("zombie.bl2d"))
        tag = BlHash("zombie");
    else if (BlHash(resource) == BlHash("animalzombie.bl2d"))
        tag = BlHash("animalzombie");
    return tag;
}

// 00165368: puts a customization in a slot (by part tag, or by id); a premium one only on the player.
int CustomizationManager::Customize(CharacterBase* character, u32 slot, u32 part, u32 colour, u32 id)
{
    u32 index = GetSlotIndexFromName(slot);
    if (index == (u32)-1)
        return 0;
    if ((u32)BlHash("none") == part) {
        character->m_pData->customization.customizations[index] = part;
        return 0;
    }
    SCustomization* customization;
    if (id == 0) {
        u32 tag = GetResourceTag(character->GetLevelObject()->GetSceneObject()->GetBl2DInfo()->name);
        customization = GetCustomization(slot, part, character->m_pData->customization.gender, tag, 0, 0);
    } else {
        customization = GetCustomizationByID(id);
    }
    CharacterBase* player = blSingleton<EpisodeManager>::Instance()->GetPlayer()->As<CharacterBase>(nullptr);
    if (customization == nullptr)
        return 0;
    if (customization->premium != 0 && character != player) {
        character->m_pData->customization.customizations[index] = BlHash("none");
        return 0;
    }
    character->m_pData->customization.customizations[index] = customization->id;
    if (colour != 0)
        character->m_pData->customization.slotColours[index] = colour;
    return 1;
}

// 001654ec
void CustomizationManager::UnloadCustomization(CharacterBase* character, blSceneObject* object)
{
    if (object == nullptr)
        return;
    blSingleton<blRenderManager>::Instance()->UnregisterBl2DSpriteReplacement(
        character->GetSceneObject()->GetUniqueID(), object->GetUniqueID());
    if (object != nullptr)
        blSingleton<blObjectManager>::Instance()->PrepareToDelete(object);
}

// 00165550
void CustomizationManager::ClearCustomizationAtlas()
{
    blSingleton<blRenderManager>::Instance()->ClearTextureAtlas(kZAMF_CustomizationAtlas, 1);
}

// 00165580: reloads every active part into the cleared atlas.
void CustomizationManager::ReloadCustomizations()
{
    blTextureAtlas* atlas = blSingleton<blRenderManager>::Instance()->GetTextureAtlas(kZAMF_CustomizationAtlas);
    ClearCustomizationAtlas();
    CustomizationPartList* list = nullptr;
    while (m_pActive->IterationHasNext(list)) {
        u32 key = 0;
        list = m_pActive->IterationNext(list, &key);
        for (u32 i = 0; i < list->count; i++) {
            SActiveCustomizationPart* active = &list->parts[i];
            if (LoadCustomizationPartIntoAtlas(active->pPart, atlas, 0) == 0)
                active->pObject->ResetSpriteSource();
        }
    }
}

// 00165654
void CustomizationManager::GetResourceForPart(SCustomizationPart* part, char* dst, u32 size)
{
    BlStrCpy(dst, part->resource, size);
}

// 00165680: splits "<sprite>_<node>_<gender>_<colouring>.ext".
CustomizationManager::SPartInfo CustomizationManager::GetPartInfo(SCustomizationPart* part)
{
    SPartInfo info;
    char resource[128];
    char sprite[128];
    char node[128];
    char gender[128];
    char colouring[128];
    GetResourceForPart(part, resource, 0x80);
    char* second = BlStrGetFirstCharOccurrence(resource, '_') + 1;
    char* third = BlStrGetFirstCharOccurrence(second, '_') + 1;
    char* fourth = BlStrGetFirstCharOccurrence(third, '_') + 1;
    char* end = BlStrGetFirstCharOccurrence(fourth, '.');
    L_BlStrCpy(sprite, resource, second - resource, __FILE__, __LINE__);
    L_BlStrCpy(node, second, third - second, __FILE__, __LINE__);
    L_BlStrCpy(gender, third, fourth - third, __FILE__, __LINE__);
    L_BlStrCpy(colouring, fourth, (end + 1) - fourth, __FILE__, __LINE__);
    info.sprite = BlHash(sprite);
    info.node = BlHash(node);
    info.resource = part->resource;
    if (BlStrCmp(gender, "boy") == 0)
        info.gender = 1;
    else if (BlStrCmp(gender, "girl") == 0)
        info.gender = 2;
    else if (BlStrCmp(gender, "uni") == 0)
        info.gender = 0;
    if (BlStrCmp(colouring, "x") == 0 || BlStrCmp(colouring, "x-icon") == 0)
        info.colouring = 0;
    else if (BlStrCmp(colouring, "hair") == 0 || BlStrCmp(colouring, "hair-icon") == 0)
        info.colouring = 1;
    else if (BlStrCmp(colouring, "skin") == 0 || BlStrCmp(colouring, "skin-icon") == 0)
        info.colouring = 2;
    else if (BlStrCmp(colouring, "cm") == 0 || BlStrCmp(colouring, "cm-icon") == 0)
        info.colouring = 3;
    return info;
}

// 00165924
int CustomizationManager::IsPartForCharacter(CharacterBase* character, SCustomizationPart* part, u32 unknown)
{
    int result = 1;
    SPartInfo info = GetPartInfo(part);
    if (info.gender != 0 && info.gender != character->m_pData->customization.gender)
        result = 0;
    return result;
}

// 0016596c: unloads the character's parts in the slot (the customization is not used).
void CustomizationManager::RemoveActiveCustomization(CharacterBase* character, u32 slot, SCustomization* customization)
{
    if (character == nullptr)
        return;
    CustomizationPartList* list = m_pActive->GetItem(L_CharacterKey(character));
    if (list == nullptr)
        return;
    u32 i = 0;
    while (i < list->count) {
        SActiveCustomizationPart* active = &list->parts[i];
        if (active->slot == slot) {
            UnloadCustomization(character, active->pObject);
            list->parts.RemoveAt(i);
            list->count--;
        } else {
            i++;
        }
    }
}

// 00165a0c
int CustomizationManager::HasCustomization(CharacterBase* character, SCustomization* customization)
{
    if (character == nullptr)
        return 0;
    CustomizationPartList* list = m_pActive->GetItem(L_CharacterKey(character));
    if (list == nullptr)
        return 0;
    for (u32 i = 0; i < list->count; i++) {
        if (list->parts[i].pShown == customization)
            return 1;
    }
    return 0;
}

// 00165a84
int CustomizationManager::HasCustomization(CharacterBase* character, u32 slot, u32 part)
{
    if (character == nullptr)
        return 0;
    CustomizationPartList* list = m_pActive->GetItem(L_CharacterKey(character));
    if (list == nullptr)
        return 0;
    for (u32 i = 0; i < list->count; i++) {
        if (list->parts[i].pShown->slot == slot && list->parts[i].pShown->part == part)
            return 1;
    }
    return 0;
}

// 00165b1c
int CustomizationManager::HasActiveCustomizations(CharacterBase* character)
{
    if (character == nullptr)
        return 0;
    CustomizationPartList* list = m_pActive->GetItem(L_CharacterKey(character));
    return list != nullptr && list->count != 0 ? 1 : 0;
}

// 00165b5c: unloads every part of the character (its list found by walking the table when not given).
int CustomizationManager::ClearCustomizationsForCharacter(CharacterBase* character, CustomizationPartList* parts)
{
    if (character == nullptr)
        return 0;
    CustomizationPartList* list = parts;
    if (parts == nullptr) {
        CustomizationPartList* walk = nullptr;
        u32 key = 0;
        int found = 0;
        while (m_pActive->IterationHasNext(walk)) {
            walk = m_pActive->IterationNext(walk, &key);
            if (L_CharacterKey(character) == key) {
                found = 1;
                break;
            }
        }
        if (found == 0)
            return 0;
        list = walk;
    }
    SActiveCustomizationPart* active = &list->parts[0];
    while (list->count != 0) {
        UnloadCustomization(character, active->pObject);
        list->parts.RemoveAt(0);
        list->count--;
        active = &list->parts[0];
    }
    m_pActive->RemoveItem(L_CharacterKey(character));
    return 1;
}

// 00165c48: loads a part's sprite file into the atlas under its name (a reload keeps an already loaded sprite).
int CustomizationManager::LoadCustomizationPartIntoAtlas(SCustomizationPart* part, blTextureAtlas* atlas, int reload)
{
    static const blUIntPoint2 kNoPadding = {0, 0};
    int error = 0;
    blStaticBuffer* buffer = blSingleton<blBufferManager>::Instance()->GetSecondaryLoadBuffer();
    char resource[128];
    char name[128];
    GetSceneResourceForDevice(resource, 0x80, part->resource);
    GetNameWithoutExtension(name, (char*)part->resource, 0x80);
    if (reload != 0) {
        const blSprite* sprite = BlTextureAtlas_GetSpriteByName(atlas, BlHash(name));
        if (sprite != nullptr && sprite->id != (u32)BlHash("DEBUG_SPRITE"))
            return 0;
    }
    const blLoadedSprite* loaded = BlResourceMgr_LoadSpriteInt(resource, (blPixelFormat)5, buffer, __FILE__, __LINE__);
    if (loaded == nullptr)
        return 0xc;
    blUIntPoint2 size = {loaded->width, loaded->height};
    blSprite sprite;
    memcpy(&sprite, loaded, 0x54);
    sprite.id = BlHash(name);
    if (BlTextureAtlas_AddSprite(atlas, sprite, size, loaded->pPixels, 0.0f, 1, 0, kNoPadding) == nullptr) {
        BlResourceMgr_UnloadSprite(loaded);
        error = 3;
    } else {
        BlResourceMgr_UnloadSprite(loaded);
    }
    return error;
}

// 00165dc8
blSceneObject* CustomizationManager::LoadCustomizationPartEx(SCustomizationPart* part, u32 atlas, int reload)
{
    blTextureAtlas* textures = blSingleton<blRenderManager>::Instance()->GetTextureAtlas(atlas);
    int error = LoadCustomizationPartIntoAtlas(part, textures, reload);
    if (error != 0) {
        BlDebug_PushError((blErrorCode)error, __FILE__, __LINE__, false);
        return nullptr;
    }
    char name[128];
    GetNameWithoutExtension(name, (char*)part->resource, 0x80);
    blSceneObject* object = blSceneObject::CreateAsSprite(BlHash(name), kZAMF_DefaultMaterial, atlas);
    L_BlStrCpy(object->GetSpriteInfo()->name, part->resource, 0x40, __FILE__, __LINE__);
    return object;
}

// 00165eb0
void CustomizationManager::LoadCustomizationPartEx_NoScene(SCustomizationPart* part, u32 atlas)
{
    blTextureAtlas* textures = blSingleton<blRenderManager>::Instance()->GetTextureAtlas(atlas);
    int error = LoadCustomizationPartIntoAtlas(part, textures, 0);
    if (error != 0)
        BlDebug_PushError((blErrorCode)error, __FILE__, __LINE__, false);
}

// 00165f10: a part sprite replaces its node on the character and joins the character's active list.
int CustomizationManager::LoadCustomization(CharacterBase* character, blSceneObject* object, blTextureAtlas* atlas,
    SCustomization* customization, SCustomizationPart* part, u32 unknown, u32 slot, blStaticBuffer* buffer1,
    blStaticBuffer* buffer2)
{
    int error = LoadCustomizationPartIntoAtlas(part, atlas, 0);
    if (error != 0)
        return error;
    char name[128];
    GetNameWithoutExtension(name, (char*)part->resource, 0x80);
    blSceneObject* sprite = blSceneObject::CreateAsSprite(BlHash(name), kZAMF_UIMaterial, kZAMF_CustomizationAtlas);
    sprite->SetPersistent(1);
    sprite->SetRenderDepth((blSceneObject::ERenderDepth_Level)1);
    sprite->AddEventCallback(1, this, &CustomizationManager::OnPartDestroyed, character);
    u32 node = GetReplacementNodeForPart(slot, part);
    sprite->SetUniqueID(object->GetUniqueID() + node);
    blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(object, node, sprite);
    SPartInfo info = GetPartInfo(part);
    info.colour = customization->colour;
    ColourPart(sprite, info, character, slot);
    SActiveCustomizationPart active;
    active.slot = slot;
    active.pCharacter = character;
    active.pObject = sprite;
    active.pShown = customization;
    active.pPart = part;
    CustomizationPartList* list = m_pActive->GetItem(L_CharacterKey(character));
    if (list == nullptr) {
        CustomizationPartList empty;
        empty.count = 0;
        BlMemZero(&empty.parts, sizeof(empty.parts));
        list = m_pActive->SetItem(L_CharacterKey(character), empty);
        if (list == nullptr)
            error = 3;
    }
    if (list == nullptr) {
        error = 3;
    } else if (list->count < 48) {
        list->parts[list->count] = active;
        list->count++;
        ShowPartsForSlot(character->GetSceneObject(), slot, node, unknown, 0);
    } else {
        error = 3;
    }
    return error;
}

// 001661fc: dresses every slot (a slot that needed a reload clears and restarts once) or just the named one.
void CustomizationManager::UpdateCustomizations(CharacterBase* character, u32 slot, u32 id)
{
    bool reload = false;
    bool reloaded = false;
    if (slot == 0) {
        for (u32 i = 0; i < 12; i++) {
            if (reload && !reloaded) {
                ClearCustomizationsForCharacter(character, nullptr);
                reload = false;
                ReloadCustomizations();
                reloaded = true;
                i = 0;
            } else if (reload && reloaded) {
                break;
            }
            if (CustomizeSlot(character, i, character->m_pData->customization.customizations[i]) != 0)
                reload = true;
        }
    } else {
        u32 index = GetSlotIndexFromName(slot);
        if (CustomizeSlot(character, index, id) != 0) {
            ReloadCustomizations();
            CustomizeSlot(character, index, id);
        }
    }
    character->GetSceneObject()->RemoveEventCallback(0x578, this, &CustomizationManager::RecycleCharacter);
    character->GetSceneObject()->AddEventCallback(0x578, this, &CustomizationManager::RecycleCharacter, nullptr);
}

// 00166378: loads the slot's customization (by id, or the one matching what is saved) onto the character.
int CustomizationManager::CustomizeSlot(CharacterBase* character, u32 index, u32 id)
{
    blSceneObject* scene = character->GetSceneObject();
    blTextureAtlas* atlas = blSingleton<blRenderManager>::Instance()->GetTextureAtlas(kZAMF_CustomizationAtlas);
    blStaticBuffer* primary = blSingleton<blBufferManager>::Instance()->GetPrimaryLoadBuffer();
    blStaticBuffer* persistent = &blSingleton<blBufferManager>::Instance()->GetPersistentBuffer(kZAMF_CustomizationAtlas)->buffer;
    char name[128];
    GetNameWithoutExtension(name, (char*)character->GetSceneObject()->GetResourceName(), 0x80);
    u32 tag = BlHash(name);
    u32 slot = BlHash(GetSlotNameFromIndex(index));
    u32 current = character->m_pData->customization.customizations[index];
    u32 colour = character->m_pData->customization.slotColours[index];
    SCustomization* customization;
    if (id == 0)
        customization = GetCustomization(slot, 0, character->m_pData->customization.gender, tag, 0, current);
    else
        customization = GetCustomizationByID(id);
    u32 zombie = character->GetLevelObject()->GetMetatype() == kMetatype_Zombie;
    if (zombie == 0) {
        if ((u32)BlHash("none") == id) {
            HidePartsForSlot(scene, slot, 0);
            return 0;
        }
    } else {
        ColourZombiePart(character->GetSceneObject(), character, slot, colour);
    }
    int error = 0;
    if (customization == nullptr) {
        if ((u32)BlHash("hair") == slot && zombie != 0)
            HidePartsForSlot(scene, slot, zombie);
        return error;
    }
    HidePartsForSlot(scene, slot, zombie);
    // a zombie in its default body has no arms of its own.
    if (zombie != 0 && index == 4 &&
        ((u32)BlHash("body_default_body_default_basic_zombie_boy") == current ||
            (u32)BlHash("body_default_body_default_basic_zombie_girl") == current)) {
        blSceneObject* body = character->GetSceneObject();
        body->HideBl2DSprite(BlHash("armleft1"));
        body->HideBl2DSprite(BlHash("armleft2"));
        body->HideBl2DSprite(BlHash("armright1"));
        body->HideBl2DSprite(BlHash("armright2"));
    }
    SCustomizationPart* parts = customization->parts;
    if (parts == nullptr)
        return error;
    RemoveActiveCustomization(character, slot, customization);
    for (u32 i = 0; i < customization->partCount; i++) {
        if (IsPartForCharacter(character, &parts[i], index) == 0)
            continue;
        int result = LoadCustomization(character, scene, atlas, customization, &parts[i], customization->partCount,
            slot, primary, persistent);
        if (result != 0) {
            RemoveActiveCustomization(character, slot, customization);
            error = result;
        }
    }
    return error;
}

// 001666f8: kind 0 skin, 1 hair, 2 eyes (out of range index 0), else clothing (-1 random).
u32 CustomizationManager::GetCustomizationColour(u32 kind, u32 index)
{
    const char* colour;
    u32 pick = index;
    if (kind == 1) {
        if (BlListManager_GetListSize(&m_lists, BlHash("player_colours:hair")) <= index)
            pick = 0;
        colour = BlListManager_GetItemAtIndex(&m_lists, BlHash("player_colours:hair"), pick);
    } else if (kind == 0) {
        if (BlListManager_GetListSize(&m_lists, BlHash("player_colours:skin")) <= index)
            pick = 0;
        colour = BlListManager_GetItemAtIndex(&m_lists, BlHash("player_colours:skin"), pick);
    } else if (kind == 2) {
        if (BlListManager_GetListSize(&m_lists, BlHash("player_colours:eyes")) <= index)
            pick = 0;
        colour = BlListManager_GetItemAtIndex(&m_lists, BlHash("player_colours:eyes"), pick);
    } else if (index == (u32)-1) {
        colour = BlListManager_GetRandomItem(&m_lists, BlHash("player_colours:clothing"));
    } else {
        colour = BlListManager_GetItemAtIndex(&m_lists, BlHash("player_colours:clothing"), index);
    }
    return BlColour_FromHexString(colour);
}

// 00166894
u32 CustomizationManager::GetNumberCustomizationColours(u32 kind)
{
    if (kind == 1)
        return BlListManager_GetListSize(&m_lists, BlHash("player_colours:hair"));
    if (kind == 0)
        return BlListManager_GetListSize(&m_lists, BlHash("player_colours:skin"));
    if (kind == 2)
        return BlListManager_GetListSize(&m_lists, BlHash("player_colours:eyes"));
    return 0;
}

// 0016691c: hides the base sprites a slot's customization covers (a zombie keeps its arms under a body).
void CustomizationManager::HidePartsForSlot(blSceneObject* object, u32 slot, int zombie)
{
    if ((u32)BlHash("hair") == slot) {
        object->HideBl2DSprite(BlHash("hat1"));
        object->HideBl2DSprite(BlHash("hat2"));
        object->HideBl2DSprite(BlHash("hat3"));
    } else if ((u32)BlHash("accessory_back") == slot) {
        object->HideBl2DSprite(BlHash("backx"));
    } else if ((u32)BlHash("accessory_belt") == slot) {
        object->HideBl2DSprite(BlHash("beltx"));
    } else if ((u32)BlHash("accessory_body") == slot) {
        object->HideBl2DSprite(BlHash("bodyx"));
    } else if ((u32)BlHash("accessory_head") == slot) {
        object->HideBl2DSprite(BlHash("headx"));
    } else if ((u32)BlHash("body") == slot) {
        if (zombie == 0) {
            object->HideBl2DSprite(BlHash("armleft1"));
            object->HideBl2DSprite(BlHash("armleft2"));
            object->HideBl2DSprite(BlHash("armright1"));
            object->HideBl2DSprite(BlHash("armright2"));
        }
        object->HideBl2DSprite(BlHash("shirt2"));
        object->HideBl2DSprite(BlHash("shirt1"));
    } else if ((u32)BlHash("feet") == slot) {
        object->HideBl2DSprite(BlHash("foot1"));
        object->HideBl2DSprite(BlHash("foot2"));
    } else if ((u32)BlHash("hands") == slot) {
        object->HideBl2DSprite(BlHash("handleft1"));
        object->HideBl2DSprite(BlHash("handleft2"));
        object->HideBl2DSprite(BlHash("handright1"));
    } else if ((u32)BlHash("head") == slot) {
        object->HideBl2DSprite(BlHash("head"));
        object->HideBl2DSprite(BlHash("head2"));
    } else if ((u32)BlHash("legs") == slot) {
        object->HideBl2DSprite(BlHash("legleft1"));
        object->HideBl2DSprite(BlHash("legleft2"));
        object->HideBl2DSprite(BlHash("legright1"));
        object->HideBl2DSprite(BlHash("legright2"));
    } else if ((u32)BlHash("mouth1") == slot || (u32)BlHash("mouth2") == slot || (u32)BlHash("mouth3") == slot ||
        (u32)BlHash("mouth4") == slot || (u32)BlHash("mouth5") == slot || (u32)BlHash("mouth") == slot) {
        object->HideBl2DSprite(BlHash("mouth"));
        object->HideBl2DSprite(BlHash("jaw"));
    } else if ((u32)BlHash("teeth1") == slot || (u32)BlHash("teeth2") == slot || (u32)BlHash("teeth3") == slot ||
        (u32)BlHash("teeth4") == slot || (u32)BlHash("teeth5") == slot || (u32)BlHash("teeth") == slot) {
        object->HideBl2DSprite(BlHash("teeth"));
        object->HideBl2DSprite(BlHash("teeth2"));
        object->HideBl2DSprite(BlHash("teeth3"));
        object->HideBl2DSprite(BlHash("teeth4"));
        object->HideBl2DSprite(BlHash("teeth5"));
    } else if ((u32)BlHash("nose") == slot) {
        object->HideBl2DSprite(BlHash("nose"));
    }
}

// 00166f20: shows the base sprites of a slot again, or just the replaced node.
void CustomizationManager::ShowPartsForSlot(blSceneObject* object, u32 slot, u32 node, u32 unknown, int zombie)
{
    if (node != 0) {
        object->ShowBl2DSprite(node, 0);
        return;
    }
    if ((u32)BlHash("hair") == slot) {
        if (zombie == 0)
            object->ShowBl2DSprite(BlHash("hat2"), 0);
        object->ShowBl2DSprite(BlHash("hat1"), 0);
        object->ShowBl2DSprite(BlHash("hat3"), 0);
    } else if ((u32)BlHash("accessory_back") == slot) {
        object->ShowBl2DSprite(BlHash("backx"), 0);
    } else if ((u32)BlHash("accessory_belt") == slot) {
        object->ShowBl2DSprite(BlHash("beltx"), 0);
    } else if ((u32)BlHash("accessory_body") == slot) {
        object->ShowBl2DSprite(BlHash("bodyx"), 0);
    } else if ((u32)BlHash("accessory_head") == slot) {
        object->ShowBl2DSprite(BlHash("headx"), 0);
    } else if ((u32)BlHash("body") == slot) {
        object->ShowBl2DSprite(BlHash("armleft1"), 0);
        object->ShowBl2DSprite(BlHash("armleft2"), 0);
        object->ShowBl2DSprite(BlHash("armright1"), 0);
        object->ShowBl2DSprite(BlHash("armright2"), 0);
        object->ShowBl2DSprite(BlHash("shirt2"), 0);
        object->ShowBl2DSprite(BlHash("shirt1"), 0);
    } else if ((u32)BlHash("feet") == slot) {
        object->ShowBl2DSprite(BlHash("foot1"), 0);
        object->ShowBl2DSprite(BlHash("foot2"), 0);
    } else if ((u32)BlHash("hands") == slot) {
        object->ShowBl2DSprite(BlHash("handleft1"), 0);
        object->ShowBl2DSprite(BlHash("handleft2"), 0);
        object->ShowBl2DSprite(BlHash("handright1"), 0);
    } else if ((u32)BlHash("head") == slot) {
        object->ShowBl2DSprite(BlHash("head"), 0);
        object->ShowBl2DSprite(BlHash("head2"), 0);
    } else if ((u32)BlHash("legs") == slot) {
        object->ShowBl2DSprite(BlHash("pelvis1"), 0);
        object->ShowBl2DSprite(BlHash("legleft1"), 0);
        object->ShowBl2DSprite(BlHash("legleft2"), 0);
        object->ShowBl2DSprite(BlHash("legright1"), 0);
        object->ShowBl2DSprite(BlHash("legright2"), 0);
    } else if ((u32)BlHash("mouth1") == slot || (u32)BlHash("mouth2") == slot || (u32)BlHash("mouth3") == slot ||
        (u32)BlHash("mouth4") == slot || (u32)BlHash("mouth5") == slot || (u32)BlHash("mouth") == slot) {
        object->ShowBl2DSprite(BlHash("mouth"), 0);
    } else if ((u32)BlHash("teeth1") == slot || (u32)BlHash("teeth2") == slot || (u32)BlHash("teeth3") == slot ||
        (u32)BlHash("teeth4") == slot || (u32)BlHash("teeth5") == slot || (u32)BlHash("teeth") == slot) {
        object->ShowBl2DSprite(BlHash("teeth"), 0);
        object->ShowBl2DSprite(BlHash("teeth2"), 0);
        object->ShowBl2DSprite(BlHash("teeth3"), 0);
        object->ShowBl2DSprite(BlHash("teeth4"), 0);
        object->ShowBl2DSprite(BlHash("teeth5"), 0);
    } else if ((u32)BlHash("nose") == slot) {
        object->ShowBl2DSprite(BlHash("nose"), 0);
    }
}

// 0016757c: hides every slot's base sprites but the first.
void CustomizationManager::ResetCharacter(CharacterBase* character)
{
    for (u32 i = 0; i < 12; i++) {
        u32 slot = BlHash(GetSlotNameFromIndex(i));
        if (i != 0)
            HidePartsForSlot(character->GetSceneObject(), slot, 0);
    }
}

// 001675e0
void CustomizationManager::ResetCustomizations(CharacterBase* character)
{
    ResetCharacter(character);
    for (u32 i = 0; i < 12; i++)
        character->m_pData->customization.customizations[i] = BlHash("default");
    UpdateCustomizations(character, 0, 0);
}

// 00167650: a random entry of the slot's randomization list ("default" when empty), else of its component list.
const char* CustomizationManager::GetRandomItemForCharacter(CharacterBase* character, u32 slot)
{
    const char* item = nullptr;
    char name[128];
    ListnameForRandomization(name, 0x80, character, slot);
    if (BlStrLen(name) != 0) {
        u32 count = BlListManager_GetListSize(&m_lists, BlHash(name));
        if (count == 0)
            return "default";
        item = BlListManager_GetItemAtIndex(&m_lists, BlHash(name), BlRandom_NextUInt(0, count - 1));
    } else {
        ListnameForComponents(name, 0x80, character, slot);
        u32 count = BlListManager_GetListSize(&m_generatedLists, BlHash(name));
        if (count != 0)
            item = BlListManager_GetItemAtIndex(&m_generatedLists, BlHash(name), BlRandom_NextUInt(0, count - 1));
    }
    if (item == nullptr)
        item = "none";
    return item;
}

// 0016777c: a random purchased customization's id for the slot (drawn without repeats), or 0.
u32 CustomizationManager::RandomPurchasedCustomizationForSlot(CharacterBase* character, u32 slot)
{
    if (blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetSaveData()->numPurchasedCustomizations == 0)
        return 0;
    ResetCustomizationList();
    AppendToCustomizationList(character, slot, 0x11);
    for (u32 i = 0; i < m_list.count; i++) {
        u32 pick = BlRandom_NextUInt(0, m_list.count - 1);
        if (m_list.items[pick] != nullptr && IsCustomizationPurchasedByID(m_list.items[pick]->id) != 0)
            return m_list.items[pick]->id;
        m_list.items[pick] = m_list.items[m_list.count - 1];
        m_list.count--;
    }
    return 0;
}

// 00167894: clothing slots (past 3) also get a random colour.
void CustomizationManager::RandomizeSlot(CharacterBase* character, u32 slot)
{
    u32 id = RandomPurchasedCustomizationForSlot(character, slot);
    if (id == 0) {
        character->m_pData->customization.customizations[slot] = BlHash("none");
        return;
    }
    if (slot > 3)
        character->SetSlotColour(slot, GetCustomizationColour(slot, (u32)-1));
    character->m_pData->customization.customizations[slot] = id;
}

// 00167934: random colours and slots 0..7 (8..11 are left).
void CustomizationManager::RandomizeBase(CharacterBase* character)
{
    if (IsOnlyOneCharacterCustomized())
        ClearCustomizationAtlas();
    ClearCustomizationsForCharacter(character, nullptr);
    character->BaseCharacterComponents();
    const char* hair = BlListManager_GetRandomItem(&m_lists, BlHash("player_colours:hair"));
    const char* skin = BlListManager_GetRandomItem(&m_lists, BlHash("player_colours:skin"));
    const char* eyes = BlListManager_GetRandomItem(&m_lists, BlHash("player_colours:eyes"));
    if (eyes != nullptr)
        character->SetEyeColour(BlColour_FromHexString(eyes));
    if (hair != nullptr)
        character->SetHairColour(BlColour_FromHexString(hair));
    if (skin != nullptr)
        character->SetSkinColour(BlColour_FromHexString(skin));
    for (u32 i = 0; i < 12; i++) {
        if (i == 11 || i == 10 || i == 9 || i == 8)
            continue;
        RandomizeSlot(character, i);
        HidePartsForSlot(character->GetSceneObject(), BlHash(GetSlotNameFromIndex(i)), 0);
    }
    UpdateCustomizations(character, 0, 0);
}

// 00167aac: the skip-th customization (not a store icon) for the slot and part, of the list when given, whose
// parts all suit the gender; or the one with the id.
CustomizationManager::SCustomization* CustomizationManager::GetCustomization(u32 slot, u32 part, u32 gender, u32 list,
    u32 skip, u32 id)
{
    u32 matches = 0;
    if (part == 0 || slot == 0)
        return nullptr;
    for (u32 i = 0; i < m_numCustomizations; i++) {
        SCustomization* customization = &m_pCustomizations[i];
        if (customization->list == (u32)BlHash("storeicons"))
            continue;
        bool listed = list == 0 || (list != 0 && customization->list == list);
        bool slotted = customization->slot == slot ||
            (customization->slot == (u32)BlHash("jaw") && (u32)BlHash("mouth") == slot);
        if ((customization->part == part && slotted && listed && id == 0) || (id != 0 && customization->id == id)) {
            bool suits = true;
            for (u32 j = 0; j < customization->partCount; j++) {
                SPartInfo info = GetPartInfo(&customization->parts[j]);
                if (info.gender != gender && info.gender != 0) {
                    suits = false;
                    customization = nullptr;
                    break;
                }
            }
            if (suits) {
                BlHash("storeicons");
                if (matches == skip)
                    return customization;
                matches++;
            }
        }
    }
    return nullptr;
}

// 00167c48: the node is the resource's first token (the slot is not used).
u32 CustomizationManager::GetReplacementNodeForPart(u32 slot, const SCustomizationPart* part)
{
    char node[32];
    const char* end = BlStrGetFirstCharOccurrence((char*)part->resource, '_');
    L_BlStrCpy(node, part->resource, (end + 1) - part->resource, __FILE__, __LINE__);
    return BlHash(node);
}

// 00167cbc: a missing customization is read through null (faithful).
u32 CustomizationManager::GetNumPartsForCustomization(u32 slot, u32 part, u32 gender)
{
    return GetCustomization(slot, part, gender, 0, 0, 0)->partCount;
}

// 00167cf0
CustomizationManager::SCustomizationPart* CustomizationManager::GetCustomizationParts(u32 slot, u32 part, u32 gender)
{
    return GetCustomization(slot, part, gender, 0, 0, 0)->parts;
}

// 00167d24
const char* CustomizationManager::GetSlotNameFromIndex(u32 index)
{
    return s_slotNames[index];
}

// 00167d40
u32 CustomizationManager::GetSlotIndexFromName(u32 name)
{
    u32 i = 0;
    while (i <= 11) {
        if ((u32)BlHash(s_slotNames[i]) == name)
            return i;
        i++;
    }
    return (u32)-1;
}

// 00167d98: "<zombie type>:<slot>" for zombies, empty for anyone else.
void CustomizationManager::ListnameForRandomization(char* dst, u32 size, CharacterBase* character, u32 slot)
{
    u32 metatype = character->GetLevelObject()->GetMetatype();
    u32 type = character->GetLevelObject()->GetType();
    if (metatype != kMetatype_Zombie) {
        L_BlStrCpy(dst, "", size, __FILE__, __LINE__);
        return;
    }
    char name[32];
    char slotName[32];
    L_BlStrCpy(name, blSingleton<blObjectManager>::Instance()->GetObjectTypeName(metatype, type), 0x20, __FILE__,
        __LINE__);
    L_BlStrCpy(slotName, GetSlotNameFromIndex(slot), 0x20, __FILE__, __LINE__);
    BlStrPrintf(__FILE__, __LINE__, dst, size, "%s:%s", name, slotName);
}

// 00167ebc: "<boy|zombie|red>_<boy|girl>:<slot>"; another gender leaves the middle unset (zeroed here).
void CustomizationManager::ListnameForComponents(char* dst, u32 size, CharacterBase* character, u32 slot)
{
    char base[32];
    char slotName[32];
    char gender[32] = {};
    u32 metatype = character->GetLevelObject()->GetMetatype();
    u32 type = character->GetLevelObject()->GetType();
    if (metatype == kMetatype_Player)
        L_BlStrCpy(base, "boy", 0x20, __FILE__, __LINE__);
    else if (metatype == kMetatype_Zombie)
        L_BlStrCpy(base, "zombie", 0x20, __FILE__, __LINE__);
    else if (metatype == kMetatype_NPC && (u32)BlHash("red") == type)
        L_BlStrCpy(base, "red", 0x20, __FILE__, __LINE__);
    else
        L_BlStrCpy(base, "boy", 0x20, __FILE__, __LINE__);
    if (character->m_pData->customization.gender == 1)
        L_BlStrCpy(gender, "boy", 0x20, __FILE__, __LINE__);
    else if (character->m_pData->customization.gender == 2)
        L_BlStrCpy(gender, "girl", 0x20, __FILE__, __LINE__);
    L_BlStrCpy(slotName, GetSlotNameFromIndex(slot), 0x20, __FILE__, __LINE__);
    BlStrPrintf(__FILE__, __LINE__, dst, size, "%s_%s:%s", base, gender, slotName);
}

// 001680c8
u32 CustomizationManager::GetNumCustomizations(CharacterBase* character, u32 slot)
{
    char name[128];
    ListnameForComponents(name, 0x80, character, slot);
    return BlListManager_GetListSize(&m_generatedLists, BlHash(name));
}

// 00168128: the "boy" list customizations of the part not made only for the other gender.
u32 CustomizationManager::GetNumCustomizationVariations(CharacterBase* character, u32 slot, u32 part)
{
    blMutableArray<SCustomization*> found;
    found.EnsureCapacity(10);
    u32 count = 0;
    u32 gender = character->GetGender();
    u32 boy = BlHash("boy");
    u32 girl = BlHash("girl");
    for (u32 i = 0; i < m_numCustomizations; i++) {
        SCustomization* customization = &m_pCustomizations[i];
        if (customization->part == part && customization->slot == slot && customization->list == boy &&
            (gender != 2 || customization->gender != boy) && (gender != 1 || customization->gender != girl) &&
            customization->pBase != nullptr)
            found.PushBack(customization);
    }
    count = found.GetNumItems();
    return count;
}

// 0016822c
CustomizationManager::CustomizationPartList* CustomizationManager::GetActiveCustomizations(CharacterBase* character)
{
    if (character == nullptr)
        return nullptr;
    return m_pActive->GetItem(L_CharacterKey(character));
}

// 0016825c: filter bits: 1 above the player's level, 2/4 premium/not, 8/0x10 purchased/not, 0x20/0x40 boy/girl
// parts, 0x80 a locked one (0x30 set) not purchased. Returns 1 to leave it out.
int CustomizationManager::FilterItemFromList(SCustomization* customization, u32 filter)
{
    DPlayer* player = blSingleton<EpisodeManager>::Instance()->GetPlayer();
    int out = 0;
    if ((filter & 1) != 0 && (u32)player->GetAttributeValue(ICharacter::kAttributeLevel) < customization->unknown1C)
        out = 1;
    if ((filter & 2) == 0) {
        if ((filter & 4) != 0 && IsCustomizationPremiumByID(customization->id) == 0)
            out = 1;
    } else if (IsCustomizationPremiumByID(customization->id) != 0) {
        out = 1;
    }
    if ((filter & 8) == 0) {
        if ((filter & 0x10) != 0 && IsCustomizationPurchasedByID(customization->id) == 0)
            out = 1;
    } else if (IsCustomizationPurchasedByID(customization->id) != 0) {
        out = 1;
    }
    for (u32 i = 0; i < customization->partCount; i++) {
        SPartInfo info = GetPartInfo(&customization->parts[i]);
        if ((filter & 0x20) == 0) {
            if ((filter & 0x40) != 0 && info.gender == 2)
                out = 1;
        } else if (info.gender == 1) {
            out = 1;
        }
    }
    if ((filter & 0x80) != 0 && customization->unknown30 != 0 && IsCustomizationPurchasedByID(customization->id) == 0)
        out = 1;
    return out;
}

// 00164448: purchased first, then by 0x1c, slot, part, 0x24, 0x20.
static int L_SortCustomizations(const void* a, const void* b)
{
    const CustomizationManager::SCustomization* left = *(CustomizationManager::SCustomization* const*)a;
    const CustomizationManager::SCustomization* right = *(CustomizationManager::SCustomization* const*)b;
    blSingleton<CustomizationManager>::Instance();
    int leftPurchased = CustomizationManager::IsCustomizationPurchasedByID(left->id);
    blSingleton<CustomizationManager>::Instance();
    int rightPurchased = CustomizationManager::IsCustomizationPurchasedByID(right->id);
    int order = 0;
    if (leftPurchased != 0 && rightPurchased == 0)
        order = -100000;
    else if (leftPurchased == 0 && rightPurchased != 0)
        order = 100000;
    if (left->unknown1C < right->unknown1C)
        order -= 10000;
    else if (right->unknown1C < left->unknown1C)
        order += 10000;
    if (left->slot < right->slot)
        order -= 1000;
    else if (right->slot < left->slot)
        order += 1000;
    if (left->part < right->part)
        order -= 100;
    else if (right->part < left->part)
        order += 100;
    if (left->unknown24 < right->unknown24)
        order -= 10;
    else if (right->unknown24 < left->unknown24)
        order += 10;
    if (left->unknown20 < right->unknown20)
        order -= 1;
    else if (right->unknown20 < left->unknown20)
        order += 1;
    return order;
}

// 001683e0: adds the slot's component list entries that pass the filter, then sorts the list.
CustomizationManager::SCustomizationList* CustomizationManager::AppendToCustomizationList(CharacterBase* character,
    u32 slot, u32 filter)
{
    char name[128];
    ListnameForComponents(name, 0x80, character, slot);
    u32 list = BlHash(name);
    u32 count = BlListManager_GetListSize(&m_generatedLists, list);
    u32 tag = 0;
    if (character->GetLevelObject()->GetMetatype() == kMetatype_Player)
        tag = BlHash("boy");
    for (u32 i = 0; i < count; i++) {
        u32 part = BlHash(BlListManager_GetItemAtIndex(&m_generatedLists, list, i));
        u32 slotName = BlHash(GetSlotNameFromIndex(slot));
        u32 variations = GetNumCustomizationVariations(character, slotName, part);
        if (variations == 0)
            continue;
        if (variations == 1) {
            SCustomization* customization = GetCustomization(slotName, part, character->GetGender(), tag, 0, 0);
            if (customization != nullptr && FilterItemFromList(customization, filter) == 0)
                m_list.items[m_list.count++] = customization;
        } else {
            for (u32 j = 0; j < variations; j++) {
                SCustomization* customization = GetCustomization(slotName, part, character->GetGender(), tag, j, 0);
                if (customization != nullptr && FilterItemFromList(customization, filter) == 0)
                    m_list.items[m_list.count++] = customization;
            }
        }
    }
    BlQSort(&m_list.items[0], m_list.count, sizeof(SCustomization*), L_SortCustomizations);
    return &m_list;
}

// 00168630
void CustomizationManager::ResetCustomizationList()
{
    m_list.count = 0;
}

// 00168640: recolours the loaded parts in the slot (a jaw counts as the mouth) whose colouring is the kind
// (1 hair, 2 skin); slot coloured parts take their customization's colour.
void CustomizationManager::RecolourExistingCustomization(CharacterBase* character, u32 slot, u32 colour, u32 kind)
{
    if (character == nullptr)
        return;
    CustomizationPartList* list = m_pActive->GetItem(L_CharacterKey(character));
    if (list == nullptr)
        return;
    for (u32 i = 0; i < list->count; i++) {
        SActiveCustomizationPart* active = &list->parts[i];
        SCustomization* shown = active->pShown;
        if (GetSlotIndexFromName(shown->slot) != slot && !(shown->slot == (u32)BlHash("jaw") && slot == 3))
            continue;
        SPartInfo info = GetPartInfo(active->pPart);
        if ((info.colouring == 1 && kind == 1) || (info.colouring == 2 && kind == 2)) {
            info.colour = colour;
            active->pObject->SetColour(colour, (u32)-1);
        } else if (info.colouring == 3) {
            info.colour = shown->colour;
            active->pObject->SetColour(shown->colour, (u32)-1);
        }
    }
}

// 00168770
void CustomizationManager::ColourPart(blSceneObject* object, SPartInfo& info, CharacterBase* character, u32 slot)
{
    if (info.colouring == 1) {
        object->SetColour(character->GetHairColour(), (u32)-1);
    } else if (info.colouring == 2) {
        object->SetColour(character->GetSkinColour(), (u32)-1);
    } else if (info.colouring == 3) {
        u32 colour = info.colour;
        if (colour == 0)
            colour = (u32)-1;
        object->SetColour(colour, (u32)-1);
    }
}

// 001687fc: a zombie's bare arms or legs take the slot colour.
void CustomizationManager::ColourZombiePart(blSceneObject* object, CharacterBase* character, u32 slot, u32 colour)
{
    if ((u32)BlHash("body") == slot) {
        character->GetSceneObject()->ColourBl2DSprite(BlHash("armright1"), colour);
        character->GetSceneObject()->ColourBl2DSprite(BlHash("armleft1"), colour);
    } else if ((u32)BlHash("legs") == slot) {
        character->GetSceneObject()->ColourBl2DSprite(BlHash("legright1"), colour);
        character->GetSceneObject()->ColourBl2DSprite(BlHash("legleft1"), colour);
        character->GetSceneObject()->ColourBl2DSprite(BlHash("legleft2"), colour);
        character->GetSceneObject()->ColourBl2DSprite(BlHash("legright2"), colour);
    }
}

// 0016894c
bool CustomizationManager::IsOnlyOneCharacterCustomized()
{
    return m_pActive->GetNumItems() == 1;
}

// 00168978
bool CustomizationManager::IsCharacterCustomization(SCustomization* customization)
{
    return customization != nullptr && customization->list == (u32)BlHash("boy");
}

// 001689b4: returns whether it was newly added.
bool CustomizationManager::MarkCustomizationPurchasedByID(u32 id)
{
    SPlayerSaveData* save = blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetSaveData();
    int purchased = IsCustomizationPurchasedByID(id);
    if (purchased == 0) {
        save->purchasedCustomizations[save->numPurchasedCustomizations] = id;
        save->numPurchasedCustomizations++;
        GetApp()->FlagDirty();
    }
    return purchased == 0;
}

// 00168a34: a character customization of the part with either price set.
int CustomizationManager::IsCustomizationPremiumByName(u32 name)
{
    for (u32 i = 0; i < m_numCustomizations; i++) {
        SCustomization* customization = &m_pCustomizations[i];
        if (IsCharacterCustomization(customization) && customization->part == name &&
            (customization->unknown24 != 0 || customization->unknown20 != 0))
            return 1;
    }
    return 0;
}

// 00168aa8
int CustomizationManager::IsCustomizationPremiumByID(u32 id)
{
    for (u32 i = 0; i < m_numCustomizations; i++) {
        SCustomization* customization = &m_pCustomizations[i];
        if (IsCharacterCustomization(customization) && customization->id == id &&
            (customization->unknown24 != 0 || customization->unknown20 != 0))
            return 1;
    }
    return 0;
}

// 00168b1c
int CustomizationManager::IsCustomizationPurchasedByID(u32 id)
{
    SPlayerSaveData* save = blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetSaveData();
    for (u32 i = 0; i < save->numPurchasedCustomizations; i++) {
        if (save->purchasedCustomizations[i] == id)
            return 1;
    }
    return 0;
}

// 00168b98
int CustomizationManager::CustomizationMatchesGender(SCustomization* customization, u32 gender)
{
    if (customization == nullptr)
        return 0;
    u32 boy = BlHash("boy");
    u32 girl = BlHash("girl");
    return (customization->gender == boy && gender == 1) || (customization->gender == girl && gender == 2) ? 1 : 0;
}

// 00168bfc: marks the character customizations unlocked at the level as new.
int CustomizationManager::MarkCustomizationsNewByLevel(CharacterBase* character, u32 level)
{
    u32 marked = 0;
    u32 boy = BlHash("boy");
    u32 gender = character->GetGender();
    for (u32 i = 0; i < m_numCustomizations; i++) {
        SCustomization* customization = &m_pCustomizations[i];
        int matches = CustomizationMatchesGender(customization, gender);
        if (customization->unknown1C != 0 && customization->list == boy && matches != 0 &&
            customization->unknown1C == level)
            marked |= MarkCustomizationNewByID(customization->id);
    }
    GetApp()->FlagDirty();
    return marked;
}

// 00168cbc: returns whether it was newly added.
bool CustomizationManager::MarkCustomizationNewByID(u32 id)
{
    SPlayerSaveData* save = blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetSaveData();
    int marked = IsCustomizationNewByID(id);
    if (marked == 0) {
        save->newCustomizations[save->numNewCustomizations] = id;
        save->numNewCustomizations++;
    }
    return marked == 0;
}

// 00168d2c
int CustomizationManager::IsCustomizationNewByID(u32 id)
{
    SPlayerSaveData* save = blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetSaveData();
    for (u32 i = 0; i < save->numNewCustomizations; i++) {
        if (save->newCustomizations[i] == id)
            return 1;
    }
    return 0;
}

// 00168da8
int CustomizationManager::ClearCustomizationNewByID(u32 id)
{
    SPlayerSaveData* save = blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetSaveData();
    for (u32 i = 0; i < save->numNewCustomizations; i++) {
        if (save->newCustomizations[i] == id) {
            save->newCustomizations.RemoveAt(i);
            save->numNewCustomizations--;
            return 1;
        }
    }
    return 0;
}

// 00168e3c: drops the id from the new list (the entry after a removed one is skipped) and the purchased list.
int CustomizationManager::MarkCustomizationUnpurchasedByID(u32 id)
{
    SPlayerSaveData* save = blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetSaveData();
    for (u32 i = 0; i < save->numNewCustomizations; i++) {
        if (save->newCustomizations[i] == id) {
            save->newCustomizations.RemoveAt(i);
            save->numNewCustomizations--;
        }
    }
    for (u32 i = 0; i < save->numPurchasedCustomizations; i++) {
        if (save->purchasedCustomizations[i] == id) {
            save->purchasedCustomizations.RemoveAt(i);
            save->numPurchasedCustomizations--;
            return 1;
        }
    }
    return 0;
}

// 00168f3c
void CustomizationManager::MarkAllCustomizationsUnpurchased()
{
    SPlayerSaveData* save = blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetSaveData();
    for (u32 i = 0; i < save->numNewCustomizations; i++)
        save->newCustomizations[i] = 0;
    for (u32 i = 0; i < save->numPurchasedCustomizations; i++)
        save->purchasedCustomizations[i] = 0;
    save->numPurchasedCustomizations = 0;
    save->numNewCustomizations = 0;
}

// 00168ff4: the free character customizations of level 0 or 1.
void CustomizationManager::MarkAllNonPremiumCustomizationsAsPurchased()
{
    for (u32 i = 0; i < m_numCustomizations; i++) {
        SCustomization* customization = &m_pCustomizations[i];
        if (customization != nullptr && IsCustomizationPremiumByID(customization->id) == 0 &&
            IsCharacterCustomization(customization) && customization->unknown1C <= 1)
            MarkCustomizationPurchasedByID(customization->id);
    }
}

// 00169078
CustomizationManager::SCustomization* CustomizationManager::GetCustomizationByID(u32 id)
{
    for (u32 i = 0; i < m_numCustomizations; i++) {
        if (m_pCustomizations[i].id == id)
            return &m_pCustomizations[i];
    }
    return nullptr;
}

// 001690c8: a look is valid once it has a gender.
int CustomizationManager::IsValid(const CharacterBase::SCustomization* customization)
{
    if (customization == nullptr)
        return 0;
    if (customization->gender == 0)
        return 0;
    return 1;
}

// 001690ec: unloads everyone's parts but the player's, then reloads the atlas.
void CustomizationManager::Reset()
{
    CharacterBase* player = blSingleton<EpisodeManager>::Instance()->GetPlayer()->As<CharacterBase>(nullptr);
    CustomizationPartList* list = nullptr;
    while (m_pActive->IterationHasNext(list)) {
        u32 key = 0;
        list = m_pActive->IterationNext(list, &key);
        if (L_CharacterKey(player) != key) {
            CharacterBase* character = list->parts[0].pCharacter;
            if (ClearCustomizationsForCharacter(character, list) != 0)
                list = nullptr;
        }
    }
    ReloadCustomizations();
}

// 00169194
u32 CustomizationManager::GenerateIdentifierForCustomization(const char* a, const char* b, const char* c,
    const char* d, const char* e)
{
    if (a == nullptr || b == nullptr || c == nullptr || d == nullptr || e == nullptr)
        return 0;
    char text[128];
    BlStrPrintf(__FILE__, __LINE__, text, 0x80, "%s_%s_%s_%s_%s", a, b, c, d, e);
    return BlHash(text);
}

// 00169244: the slot's "default" customization of the character's 2d scene that suits its gender.
CustomizationManager::SCustomization* CustomizationManager::GetFirstDefaultCustomizationForSlot(CharacterBase* character,
    u32 slot)
{
    if (character == nullptr)
        return nullptr;
    char name[128];
    BlMemZero(name, 0x80);
    GetNameWithoutExtension(name, (char*)character->GetSceneObject()->GetResourceName(), 0x80);
    u32 scene = BlHash(name);
    for (u32 i = 0; i < m_numCustomizations; i++) {
        SCustomization* customization = &m_pCustomizations[i];
        if (customization == nullptr || customization->slot != slot || customization->list != scene ||
            customization->part != (u32)BlHash("default"))
            continue;
        if (customization->gender == (u32)BlHash("uni"))
            return customization;
        if (customization->gender == (u32)BlHash("boy") && character->GetGender() != 1)
            continue;
        if (customization->gender == (u32)BlHash("girl") && character->GetGender() != 2)
            continue;
        return customization;
    }
    return nullptr;
}

// 001693b0: a destroyed part sprite is forgotten (the user data is the character).
void CustomizationManager::OnPartDestroyed(blEvent* event)
{
    CustomizationPartList* list = m_pActive->GetItem(L_CharacterKey((CharacterBase*)event->m_pUserData));
    if (list == nullptr)
        return;
    for (u32 i = 0; i < list->count; i++) {
        if (list->parts[i].pObject == (blSceneObject*)event->m_pSender)
            list->parts[i].pObject = nullptr;
    }
}

// 00169434
u32 CustomizationManager::FindCustomizationIDByTag(u32 tag)
{
    for (u32 i = 0; i < m_numCustomizations; i++) {
        if (m_pCustomizations[i].tag == tag)
            return m_pCustomizations[i].id;
    }
    return 0;
}

// 00169480
int CustomizationManager::FindAllCustomizationsByTag(u32 tag, void (CustomizationManager::*action)(SCustomization*))
{
    int count = 0;
    for (u32 i = 0; i < m_numCustomizations; i++) {
        SCustomization* customization = &m_pCustomizations[i];
        if (customization != nullptr && customization->tag == tag) {
            (this->*action)(customization);
            count++;
        }
    }
    return count;
}

// 00169518: purchases it, and marks it new when it is the player's gender.
void CustomizationManager::UnlockWithTag(SCustomization* customization)
{
    if (customization == nullptr || customization->pBase == nullptr)
        return;
    u32 gender;
    if (blSingleton<EpisodeManager>::Instance()->GetPlayer()->As<CharacterBase>(nullptr)->GetGender() == 1)
        gender = BlHash("boy");
    else
        gender = BlHash("girl");
    MarkCustomizationPurchasedByID(customization->id);
    if (customization->gender == gender)
        MarkCustomizationNewByID(customization->id);
}

// 001695a8
void CustomizationManager::UnlockAll()
{
    for (u32 i = 0; i < m_numCustomizations; i++) {
        if (m_pCustomizations[i].pBase != nullptr)
            MarkCustomizationPurchasedByID(m_pCustomizations[i].id);
    }
}

// 001695f0: unlocks every customization sharing the id's tag.
void CustomizationManager::RewardCustomization(u32 id)
{
    SCustomization* customization = GetCustomizationByID(id);
    if (customization != nullptr) {
        FindAllCustomizationsByTag(customization->tag, &CustomizationManager::UnlockWithTag);
        return;
    }
    char text[128];
    BlMemZero(text, 0x80);
    BlStrPrintf(__FILE__, __LINE__, text, 0x80, "D_ Didn't find customization (%s - %u)", Unhash(id), id);
    blSingleton<blPopup>::Instance()->ShowDebugPopup("D_ Not found", text);
}

// 001696bc: the record of the same part and slot with the other gender, or the customization itself.
CustomizationManager::SCustomization* CustomizationManager::FindOppositeGenderVersion(SCustomization* customization)
{
    for (u32 i = 0; i < m_numCustomizations; i++) {
        SCustomization* other = &m_pCustomizations[i];
        if (other->part == customization->part && other->slot == customization->slot &&
            other->gender != customization->gender)
            return other;
    }
    return customization;
}

// 00161da4
const char* Unhash(u32 hash)
{
    return "";
}
