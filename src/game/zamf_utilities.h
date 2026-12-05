// game helpers from jni/src/zamf_utilities.h. they are file statics, so every object that includes the header has
// its own copy (as in the original).
#pragma once

#include "bl.h"
#include "bl_func.h"
#include "bl_resourcemgr.h"
#include "bl_flurry.h"
#include "bl_permdata.h"
#include "bl_particleemitter.h"
#include "bl_random.h"
#include "bloo/bl_rendermanager.h"
#include "bloo/bl_scenenode.h"
#include "bloo/bl_sceneobject.h"
#include "Decomp.h"
#include "global.h"
#include "decorator_player.h"
#include "episode_manager.h"
#include "todo_hud.h"
#include "bloo/bl_hudmanager.h"
#include "bl_colour.h"
#include "bl_web.h"
#include "bloo/bl_levelobject.h"
#include "bloo/bl_objectmanager.h"
#include "bloo/bl_popup.h"
#include "bloo/bl_stringmanager.h"
#include "default_hud.h"
#include "enemy_hud.h"
#include "event_hud.h"
#include "promo_hud.h"
#include "inventory.h"
#include "item_components.h"
#include "loot_manager.h"
#include "object_factory.h"
#include "zamf_quests.h"
#include "zf_eventmanager.h"
#include "zombie_game.h"

#include <vector>

// defined in global.cpp (set up at 001d802c).
extern u32 kZAMF_DefaultMaterial; // 0040eaa0
extern u32 kZAMF_SceneAtlas;      // 0040ead0
extern u32 kZAMF_DefaultHud;      // 0040ec10
// run11: also global.cpp, defined temporarily in episode_manager.cpp until global.cpp has them.
extern u32 kZAMF_CharacterAtlas;           // 0040ead4
extern u32 kMetatype_NPC;                  // 0040eb9c
extern u32 kSerialization_GameDataTypeID;  // 0040ec50
u32 GetHudSceneBatchLoaderForDevice();     // 001d7ba4
extern u32 kZAMF_TodoHud;                  // 0040ec20
extern u32 kZAMF_InjuredMaterial;          // 0040eaac
extern const u32 kZAMF_LocationFadeDurationMS; // 003a19ac

// the file statics. every object that includes the header runs its own copy of this init, e.g. at 003ff658
// (bl_emittermanager, init 000cb0e8), 003ff758 (bl_hud, init 000d1e30) and 00403d60 (bl_inapppurchase).
static u32 s_damageNormal = BlHash("normal");
static u32 s_damageFire = BlHash("fire");
static u32 s_damageFrost = BlHash("frost");
static u32 s_damageElectric = BlHash("electric");
static u32 s_damagePoison = BlHash("poison");
static u32 s_actionRepair = BlHash("action_repair_UNSAFE");
static u32 s_actionEnergy = BlHash("action_energy_UNSAFE");
static u32 s_actionAmmo = BlHash("action_ammo_UNSAFE");
static u32 s_actionReload = BlHash("action_reload_UNSAFE");
// colours, names unknown.
static u32 s_colours[30] = {
    BlColour_FromRGBA(0x47, 0x97, 0x12, 0xff), BlColour_FromRGBA(0x0d, 0x86, 0xa1, 0xff),
    BlColour_FromRGBA(0xc7, 0xc7, 0x12, 0xff), BlColour_FromRGBA(0xf7, 0xbc, 0x00, 0xff),
    BlColour_FromRGBA(0x97, 0x47, 0x12, 0xff), BlColour_FromRGBA(0x66, 0x66, 0x66, 0xff),
    BlColour_FromRGBA(0xa8, 0xa8, 0xa8, 0xff), BlColour_FromRGBA(0x00, 0x00, 0x00, 0xff),
    BlColour_FromRGBA(0x6f, 0x1e, 0x7b, 0xff), BlColour_FromRGBA(0xc7, 0x37, 0x96, 0xff),
    BlColour_FromRGBA(0x25, 0xa1, 0xbb, 0xff), BlColour_FromRGBA(0x25, 0xa1, 0xbb, 0xff),
    BlColour_FromRGBA(0x47, 0xde, 0xee, 0xff), BlColour_FromRGBA(0x47, 0xde, 0xee, 0xff),
    BlColour_FromRGBA(0x62, 0x30, 0x72, 0xff), BlColour_FromRGBA(0x62, 0x30, 0x72, 0xff),
    BlColour_FromRGBA(0xe6, 0x34, 0xa0, 0xff), BlColour_FromRGBA(0xe6, 0x34, 0xa0, 0xff),
    BlColour_FromRGBA(0x0a, 0x89, 0xa6, 0xff), BlColour_FromRGBA(0x0a, 0x89, 0xa6, 0xff),
    BlColour_FromRGBA(0x0e, 0xd3, 0xe5, 0xff), BlColour_FromRGBA(0x0e, 0xd3, 0xe5, 0xff),
    BlColour_FromRGBA(0xa3, 0x0a, 0x1f, 0xff), BlColour_FromRGBA(0xa3, 0x0a, 0x1f, 0xff),
    BlColour_FromRGBA(0xda, 0x11, 0x43, 0xff), BlColour_FromRGBA(0xda, 0x11, 0x43, 0xff),
    BlColour_FromRGBA(0x33, 0x33, 0x33, 0xff), BlColour_FromRGBA(0x33, 0x33, 0x33, 0xff),
    BlColour_FromRGBA(0x33, 0x33, 0x33, 0xff), BlColour_FromRGBA(0x33, 0x33, 0x33, 0xff),
};

// 00118694 (bl_inapppurchase): puts a rich text icon tag before (prepend) or after the text.
static inline u32 AddRichTextIcon(char* text, u32 size, u32 icon, int prepend)
{
    u32 length = BlStrLen(text);
    char tag[128];
    BlStrPrintf(__FILE__, __LINE__, tag, 128, " #^#RII%u ", icon);
    if (size < BlStrLen(tag) + length)
        return BlDebug_PushError(kBlErrorOutOfSpace, __FILE__, 0x20, false);
    std::vector<char> result(size);
    if (prepend != 0)
        BlStrPrintf(__FILE__, __LINE__, result.data(), size, "%s%s", tag, text);
    else
        BlStrPrintf(__FILE__, __LINE__, result.data(), size, "%s%s", text, tag);
    BlStrCpy(text, result.data(), size);
    return 0;
}

// 00118834 (bl_inapppurchase): the name up to its first '.'.
static inline u32 GetNameWithoutExtension(char* dst, char* src, u32 size)
{
    u32 length = BlStrGetFirstCharOccurrence(src, '.') + 1 - src;
    if (size < length)
        return kBlErrorBadData;
    BlStrCpy(dst, src, length);
    return 0;
}

// 00118880 (bl_inapppurchase): a buffer size class for the text.
static inline u32 GetTextBufferSize(const char* text)
{
    u32 size = BlStrLen(text);
    if (size < 0x20)
        size = 0x20;
    else if (size < 0x80)
        size = 0x80;
    else if (size < 0x100)
        size = 0x100;
    else if (size < 0x204)
        size = 0x204;
    return size;
}

// 001188d4 (bl_inapppurchase): turns "%%" into "%" in place.
static inline char* UnescapePercents(char* text, u32 size)
{
    std::vector<char> result(size);
    int src = 0;
    for (u32 dst = 0; dst < size; dst++) {
        result[dst] = text[src];
        if (result[dst] == '\0')
            break;
        if (result[dst] == '%' && text[src + 1] == '%')
            src++;
        src++;
    }
    BlStrCpy(text, result.data(), size);
    return text;
}

// 001189d4 (bl_inapppurchase), 001d5854 (global): the "2x" version of a resource when the pack has one.
static inline void GetRetinaResourceName(const char* src, u32 size, char* dst)
{
    BlStrCpy(dst, src, size);
    char suffix[32] = {};
    BlStrCpy(suffix, "2x", 32);
    char* extension = BlStrGetExtension(dst);
    if (extension != nullptr) {
        BlStrCat(suffix, extension, 32);
        *extension = '\0';
    }
    BlStrCat(dst, suffix, size);
    if (!BlResourceMgr_BlFileExists(dst))
        BlStrCpy(dst, src, size);
}

// 001193e4 (bl_inapppurchase): a smoke emitter (type 0 or 1) under the object or in place of one of its sprites.
static inline blSceneObject* AddSmoke(blSceneObject* object, int type, u32 sprite, int front)
{
    blSceneObject::ERenderDepth_Level depth = static_cast<blSceneObject::ERenderDepth_Level>(3);
    if (front != 0)
        depth = static_cast<blSceneObject::ERenderDepth_Level>(1);
    u32 effect = 0;
    if (type == 0)
        effect = BlHash("smoke_1");
    else if (type == 1)
        effect = BlHash("smoke_2");
    char name[128];
    BlStrPrintf(__FILE__, __LINE__, name, 128, "%s%u", "smoke", BlGetTimeInMs(1));
    blSceneObject* emitter =
        blSceneObject::CreateAsParticleEmitter(name, effect, kZAMF_SceneAtlas, kZAMF_DefaultMaterial);
    if (emitter == nullptr)
        return nullptr;
    emitter->StartParticleEffect();
    emitter->SetRenderDepth(depth);
    if (sprite == 0)
        object->GetNode()->AddChild(emitter);
    else
        blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(object, sprite, emitter);
    return emitter;
}

// 0011950c (bl_inapppurchase): the fire effect scene with smoke on its marker.
static inline blSceneObject* CreateFireEffect(u32 atlas, blVec2 scale)
{
    char resource[128];
    GetSceneResourceForDevice(resource, 128, "fire_effect.bl2d");
    blSceneObject* fire = blSceneObject::CreateAsBl2D(resource, kZAMF_DefaultMaterial, atlas, 0);
    blSceneObject* smoke = AddSmoke(fire, 0, BlHash("position_marker"), 1);
    fire->SetRenderDepth(static_cast<blSceneObject::ERenderDepth_Level>(1));
    // 0038b6f8
    static const blVec2 s_zero = {0.0f, 0.0f};
    if (scale != s_zero)
        fire->SetScale(scale.x, scale.y);
    // registered a second time, as in the original.
    if (smoke != nullptr)
        blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(fire, BlHash("position_marker"), smoke);
    return fire;
}

// 00119600 (bl_inapppurchase)
static inline blSceneObject* AddHelicopterSparks(blSceneObject* object, u32 sprite)
{
    blSceneObject* emitter = blSceneObject::CreateAsParticleEmitter("sparks", BlHash("helicopter_sparks"),
        kZAMF_SceneAtlas, kZAMF_DefaultMaterial);
    if (emitter == nullptr)
        return nullptr;
    emitter->StartParticleEffect();
    emitter->SetRenderDepth(static_cast<blSceneObject::ERenderDepth_Level>(3));
    if (sprite == 0)
        object->GetNode()->AddChild(emitter);
    else
        blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(object, sprite, emitter);
    return emitter;
}

// 001196a0 (bl_inapppurchase): a glow in the colour, fading out, sized to the loot.
static inline void AddLootGlow(blSceneObject* object, u32 colour, u32 size)
{
    u32 time = BlGetTimeInMs(1);
    char name[128];
    BlStrPrintf(__FILE__, __LINE__, name, 128, "%s%u", "loot_glow", (u32)(uintptr_t)object + time);
    blSceneObject* emitter = blSceneObject::CreateAsParticleEmitter(name, BlHash("loot_glow"), kZAMF_SceneAtlas,
        kZAMF_DefaultMaterial);
    if (emitter != nullptr) {
        blParticleEffect* effect = BlParticleEmitter_GetCurrentEffect(
            static_cast<blSceneObject::SParticleEmitterInfo*>(emitter->GetParticleEmitterInfo())->pEmitter);
        effect->startColour = colour;
        BlColour_SetA(colour, 0);
        effect->endColour = colour;
        effect->startSize = (f32)size;
        effect->endSize = (f32)size;
        object->GetNode()->AddChild(emitter);
        emitter->StartParticleEffect();
    }
}

// 001197b8 (bl_inapppurchase)
static inline void AddGoldLootEffect(blSceneObject* object)
{
    u32 time = BlGetTimeInMs(1);
    AddLootGlow(object, BlColour_FromRGBA(0xff, 0xf2, 0x00, 10), 0x80);
    char name[128];
    BlStrPrintf(__FILE__, __LINE__, name, 128, "%s%u", "gold_glitter_a", (u32)(uintptr_t)object + time);
    blSceneObject* glitterA = blSceneObject::CreateAsParticleEmitter(name, BlHash("gold_glitter_a"),
        kZAMF_SceneAtlas, kZAMF_DefaultMaterial);
    if (glitterA == nullptr)
        return;
    BlStrPrintf(__FILE__, __LINE__, name, 128, "%s%u", "gold_glitter_b", (u32)(uintptr_t)object + time);
    blSceneObject* glitterB = blSceneObject::CreateAsParticleEmitter(name, BlHash("gold_glitter_b"),
        kZAMF_SceneAtlas, kZAMF_DefaultMaterial);
    if (glitterB == nullptr)
        return;
    object->GetNode()->AddChild(glitterA);
    object->GetNode()->AddChild(glitterB);
    glitterA->StartParticleEffect();
    glitterB->StartParticleEffect();
}

// 0011991c (bl_inapppurchase)
static inline void AddEnergyLootEffect(blSceneObject* object)
{
    AddLootGlow(object, BlColour_FromRGBA(0x00, 0x93, 0xf1, 0x37), 0x80);
    u32 time = BlGetTimeInMs(1);
    char name[128];
    BlStrPrintf(__FILE__, __LINE__, name, 128, "%s%u", "loot_energy", (u32)(uintptr_t)object + time);
    blSceneObject* emitter =
        blSceneObject::CreateAsParticleEmitter(name, BlHash("loot_energy"), kZAMF_SceneAtlas, kZAMF_DefaultMaterial);
    if (emitter != nullptr) {
        object->GetNode()->AddChild(emitter);
        emitter->StartParticleEffect();
    }
}

// 001199fc (bl_inapppurchase)
static inline void AddHealthLootEffect(blSceneObject* object)
{
    AddLootGlow(object, BlColour_FromRGBA(0xff, 0x02, 0x7f, 0x40), 0xc4);
    u32 time = BlGetTimeInMs(1);
    char name[128];
    BlStrPrintf(__FILE__, __LINE__, name, 128, "%s%u", "loot_health", (u32)(uintptr_t)object + time);
    blSceneObject* emitter =
        blSceneObject::CreateAsParticleEmitter(name, BlHash("loot_health"), kZAMF_SceneAtlas, kZAMF_DefaultMaterial);
    if (emitter != nullptr) {
        object->GetNode()->AddChild(emitter);
        emitter->StartParticleEffect();
    }
}

// 00119adc (bl_inapppurchase)
static inline void AddQuestLootEffect(blSceneObject* object)
{
    AddLootGlow(object, BlColour_FromRGBA(0xff, 0xf2, 0x00, 0x30), 0xc4);
    u32 time = BlGetTimeInMs(1);
    char name[128];
    BlStrPrintf(__FILE__, __LINE__, name, 128, "%s%u", "loot_quest", (u32)(uintptr_t)object + time);
    blSceneObject* emitter =
        blSceneObject::CreateAsParticleEmitter(name, BlHash("loot_quest"), kZAMF_SceneAtlas, kZAMF_DefaultMaterial);
    if (emitter != nullptr) {
        object->GetNode()->AddChild(emitter);
        emitter->StartParticleEffect();
    }
}

// 00119bb8 (bl_inapppurchase)
static inline void AddEquipmentLootEffect(blSceneObject* object)
{
    AddLootGlow(object, BlColour_FromRGBA(0x4a, 0xe1, 0xf3, 0x40), 0xc4);
    u32 time = BlGetTimeInMs(1);
    char name[128];
    BlStrPrintf(__FILE__, __LINE__, name, 128, "%s%u", "loot_weapquipment", (u32)(uintptr_t)object + time);
    blSceneObject* emitter =
        blSceneObject::CreateAsParticleEmitter(name, BlHash("loot_weapquipment"), kZAMF_SceneAtlas, kZAMF_DefaultMaterial);
    if (emitter != nullptr) {
        object->GetNode()->AddChild(emitter);
        emitter->StartParticleEffect();
    }
}

// 00119e38 (bl_inapppurchase)
static inline void AddHalloweenLootEffect(blSceneObject* object)
{
    AddLootGlow(object, BlColour_FromRGBA(0x39, 0xb5, 0x4a, 0x30), 0xc4);
    u32 time = BlGetTimeInMs(1);
    char name[128];
    BlStrPrintf(__FILE__, __LINE__, name, 128, "%s%u", "loot_halloween", (u32)(uintptr_t)object + time);
    blSceneObject* emitter =
        blSceneObject::CreateAsParticleEmitter(name, BlHash("loot_halloween"), kZAMF_SceneAtlas, kZAMF_DefaultMaterial);
    if (emitter != nullptr) {
        object->GetNode()->AddChild(emitter);
        emitter->StartParticleEffect();
    }
}

// 0011a110 (bl_inapppurchase): replaces a sprite of the parent with a centred text object.
static inline void ReplaceSpriteWithText(blSceneObject* parent, const char* text, u32 sprite, u32 font, u32 material,
    u32 unknown)
{
    blSceneObject* object = blSceneObject::CreateAsFont(BlHash(text), text, font, material, BlStrLen(text) + 1,
        kBlTextAlignCenter, unknown, __FILE__, __LINE__);
    blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(parent, sprite, object);
}

// 0011a368 (bl_inapppurchase): the player's a/b test group, 1..20, picked once.
static inline u32 GetABGroup()
{
    if (!BlPermData_VarExists(BlHash("ab_group")))
        BlPermData_SetUInt(BlHash("ab_group"), BlRandom_NextUInt(1, 20));
    return BlPermData_GetUInt(BlHash("ab_group"));
}

// 0011a3cc (bl_inapppurchase): above 100, keeps only the leading digit (1234 -> 1000).
static inline u32 RoundDownToLeadingDigit(u32 value)
{
    if (value > 100) {
        int digits = 0;
        u32 scale = value;
        while (scale > 9) {
            scale /= 10;
            digits++;
        }
        scale = 1;
        while (--digits != 0)
            scale *= 10;
        value = scale * (value / scale);
    }
    return value;
}

// 0011a8a4 (bl_inapppurchase): a flurry event with the a/b group as its first value.
static inline void LogABGroupEvent(const char* name, const char* key2, BlFlurryValType type2, const void* value2,
    const char* key3, BlFlurryValType type3, const void* value3, const char* key4, BlFlurryValType type4,
    const void* value4, const char* key5, BlFlurryValType type5, const void* value5, const char* key6,
    BlFlurryValType type6, const void* value6, const char* key7, BlFlurryValType type7, const void* value7,
    const char* key8, BlFlurryValType type8, const void* value8, const char* key9, BlFlurryValType type9,
    const void* value9, const char* key10, BlFlurryValType type10, const void* value10)
{
    u32 group = GetABGroup();
    BlFlurry_LogEvent(name, "ab_group", kBlFlurryValInt, &group, key2, type2, value2, key3, type3, value3, key4,
        type4, value4, key5, type5, value5, key6, type6, value6, key7, type7, value7, key8, type8, value8, key9,
        type9, value9, key10, type10, value10);
}

// 0011a448 (bl_inapppurchase), 001ad05c (episode_manager), 000f982c (bloo_dailyreward_controller): logs an event with the player's stats, the episode and
// the active goal. name invented.
static inline void LogPlayerGoalEvent(const char* name, const char* key, BlFlurryValType type, const void* value)
{
    EpisodeManager* episodes = blSingleton<EpisodeManager>::Instance();
    DPlayer* player = episodes->GetPlayer();
    if (player == nullptr)
        return;
    u32 timestamp = BlSecondsSince1970(0);
    int level = player->GetAttributeValue(ICharacter::kAttributeLevel);
    int health = player->GetAttributeValue(ICharacter::kAttributeHealth);
    int energy = player->GetAttributeValue(ICharacter::kAttributeEnergy);
    u32 cash = RoundDownToLeadingDigit(player->GetAttributeValue(ICharacter::kAttributeCash));
    u32 gold = RoundDownToLeadingDigit(*episodes->GetCurrentGold());
    u32 episode = 0;
    if (episodes->IsEpisodeCompleted() == 0)
        episode = episodes->GetCurrentEpisode();
    const char* goal = "no goal";
    TodoHud* hud = static_cast<TodoHud*>(blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_TodoHud));
    TodoHud::SGoal* active;
    if (hud != nullptr && (active = hud->GetActiveGoal())->name != 0xffffffff)
        goal = active->title;
    u32 group = GetABGroup();
    BlFlurry_LogEvent(name, "ab_group", kBlFlurryValInt, &group, "playerlevel", kBlFlurryValInt, &level,
        "playerhealth", kBlFlurryValInt, &health, "playerenergy", kBlFlurryValInt, &energy, "playercash",
        kBlFlurryValInt, &cash, "playergold", kBlFlurryValInt, &gold, "currentepisode", kBlFlurryValInt, &episode,
        "currentgoal", kBlFlurryValString, goal, "timestamp", kBlFlurryValInt, &timestamp, key, type, value);
}

// 0011a624 (bl_inapppurchase), 001ad238 (episode_manager): logs an event with the player's stats. name invented.
static inline void LogPlayerStatsEvent(const char* name, const char* key1, BlFlurryValType type1, const void* value1,
    const char* key2, BlFlurryValType type2, const void* value2, const char* key3, BlFlurryValType type3,
    const void* value3)
{
    EpisodeManager* episodes = blSingleton<EpisodeManager>::Instance();
    DPlayer* player = episodes->GetPlayer();
    if (player == nullptr)
        return;
    u32 timestamp = BlSecondsSince1970(0);
    int level = player->GetAttributeValue(ICharacter::kAttributeLevel);
    int health = player->GetAttributeValue(ICharacter::kAttributeHealth);
    int energy = player->GetAttributeValue(ICharacter::kAttributeEnergy);
    u32 cash = RoundDownToLeadingDigit(player->GetAttributeValue(ICharacter::kAttributeCash));
    u32 gold = RoundDownToLeadingDigit(*episodes->GetCurrentGold());
    u32 group = GetABGroup();
    BlFlurry_LogEvent(name, "ab_group", kBlFlurryValInt, &group, "playerlevel", kBlFlurryValInt, &level,
        "playerhealth", kBlFlurryValInt, &health, "playerenergy", kBlFlurryValInt, &energy, "playercash",
        kBlFlurryValInt, &cash, "playergold", kBlFlurryValInt, &gold, "timestamp", kBlFlurryValInt, &timestamp,
        key1, type1, value1, key2, type2, value2, key3, type3, value3);
}

// 0011a780 (bl_inapppurchase), 001ad394 (episode_manager): logs an event with the player's level and money. name
// invented.
static inline void LogPlayerMoneyEvent(const char* name, const char* key1, BlFlurryValType type1, const void* value1,
    const char* key2, BlFlurryValType type2, const void* value2, const char* key3, BlFlurryValType type3,
    const void* value3, const char* key4, BlFlurryValType type4, const void* value4, const char* key5,
    BlFlurryValType type5, const void* value5)
{
    EpisodeManager* episodes = blSingleton<EpisodeManager>::Instance();
    DPlayer* player = episodes->GetPlayer();
    if (player == nullptr)
        return;
    u32 timestamp = BlSecondsSince1970(0);
    int level = player->GetAttributeValue(ICharacter::kAttributeLevel);
    u32 cash = RoundDownToLeadingDigit(player->GetAttributeValue(ICharacter::kAttributeCash));
    u32 gold = RoundDownToLeadingDigit(*episodes->GetCurrentGold());
    u32 group = GetABGroup();
    BlFlurry_LogEvent(name, "ab_group", kBlFlurryValInt, &group, "playerlevel", kBlFlurryValInt, &level,
        "playercash", kBlFlurryValInt, &cash, "playergold", kBlFlurryValInt, &gold, "timestamp", kBlFlurryValInt,
        &timestamp, key1, type1, value1, key2, type2, value2, key3, type3, value3, key4, type4, value4, key5, type5,
        value5);
}

// 002c7498 / 002c74a4 / 002c74b0: currency names for messages. these six helpers are only in the zamf_dialogs
// and IAPStateNew objects (a newer copy of this header); names invented.
static inline const char* L_GetEnergyName()
{
    return "energy";
}

static inline const char* L_GetGoldName()
{
    return "skulls";
}

static inline const char* L_GetCashName()
{
    return "cash";
}

// 002c74bc: the attribute (0xb attack .. 0xe luck) of the highest stat, random when all are equal.
static inline u32 L_GetHighestStat(u32 attack, u32 energy, u32 health, u32 luck, u32* value)
{
    u32 stat = 0xb;
    u32 highest = attack;
    if (attack < energy) {
        stat = 0xc;
        highest = energy;
    }
    if (energy < health) {
        stat = 0xd;
        highest = health;
    }
    if (health < luck) {
        stat = 0xe;
        highest = luck;
    }
    // compares the comparison results, as the original does.
    if ((u32)((u32)((attack == energy) == health) == luck))
        stat = BlRandom_NextUInt(0xb, 0xe);
    if (value != nullptr)
        *value = highest;
    return stat;
}

// 002c7538
static inline int L_HasEnteredGameplay()
{
    return GetApp()->HasEnteredGameplay();
}

// 002c754c: an item that holds more than one.
static inline int L_HasMultiple(blLevelObject* object)
{
    int multiple = 0;
    if (object->HasComponent(kItemComponent_Name)) {
        ItemComponent* item = static_cast<ItemComponent*>(object->GetComponent(kItemComponent_Name));
        if (item->GetAttributes()->unknown08 > 1)
            multiple = 1;
    }
    return multiple;
}

// the weapon type of an item (its weapon attribute 0x8), 0 when it has none. a header static copied into each
// object (FUN_002e9a80 in zf_eventmanager); its header is not known.
static inline u32 L_GetWeaponType(blLevelObject* object)
{
    if (object == nullptr)
        return 0;
    WeaponComponent* weapon = static_cast<WeaponComponent*>(object->GetComponent(kWeaponComponent_Name));
    if (weapon == nullptr)
        return 0;
    return weapon->GetAttributes()->unknown08;
}

// the ammunition icon of an ammo type, 0 for none. a header static copied into each object (FUN_002e9cd4 in
// zf_eventmanager); its header is not known.
static inline u32 L_GetAmmoIcon(u32 ammoType)
{
    switch (ammoType) {
    case 1:
        return BlHash("pistol_ammo_icon");
    case 2:
        return BlHash("assault_ammo_icon");
    case 3:
        return BlHash("shotgun_ammo_icon");
    case 4:
        return BlHash("gas_ammo_icon");
    case 5:
        return BlHash("energy_ammo_icon");
    case 6:
        return BlHash("arrow_ammo_icon");
    case 7:
        return BlHash("rocket_ammo_icon");
    default:
        return 0;
    }
}

// true when the object is a weapon. a header static copied into each object (FUN_0023ca3c in the inventory
// state, FUN_0027d510 in the workshop state); its header is not known.
static inline bool L_IsWeapon(blLevelObject* object)
{
    if (object == nullptr)
        return false;
    return object->GetMetatype() == kMetatype_Weapon;
}

// item and loot helpers (run 16/17 wrote them in state_inventory.cpp). addresses are the inventory copies; the
// copies in bl_inapppurchase (00118d0c..0011a178) and episode_manager (001ab920..001acd8c) have the same sizes
// and order. L_IsWeapon, L_GetWeaponType and L_GetAmmoIcon of the same run are in card_factory.h.

// 0023ca00
static inline bool L_IsEquipment(blLevelObject* object)
{
    if (object == nullptr)
        return false;
    return object->GetMetatype() == kMetatype_Equipment;
}

// 0023ca78: the item attributes word 0 (stackable, as card_factory.h reads it). name invented.
static inline bool L_IsStackable(blLevelObject* object)
{
    if (object == nullptr)
        return false;
    ItemComponent* item = static_cast<ItemComponent*>(object->GetComponent(kItemComponent_Name));
    if (item == nullptr)
        return false;
    zamf::SItemComponent* attributes = item->GetAttributes();
    if (attributes == nullptr)
        return false;
    return attributes->unknown00 != 0;
}

// 0023cad4: groups the ammo types (1..3 -> 2, 4..6 -> 1, 7 -> 3). name invented.
static inline u32 L_GetAmmoClass(u32 ammoType)
{
    switch (ammoType) {
    case 1:
    case 2:
    case 3:
        return 2;
    case 4:
    case 5:
    case 6:
        return 1;
    case 7:
        return 3;
    default:
        return 0;
    }
}

// 0023cb68: the weapon's damage type, "normal" without one.
static inline u32 L_GetDamageType(blLevelObject* object)
{
    if (object == nullptr)
        return s_damageNormal;
    WeaponComponent* weapon = static_cast<WeaponComponent*>(object->GetComponent(kWeaponComponent_Name));
    if (weapon == nullptr)
        return s_damageNormal;
    return weapon->GetAttributes()->unknown14;
}

// 0023cbc8
static inline u32 L_GetEquipmentValue(blLevelObject* object)
{
    if (object == nullptr)
        return 0;
    u32 value = 0;
    EquipmentComponent* equipment = static_cast<EquipmentComponent*>(object->GetComponent(kEquipmentComponent_Name));
    if (equipment != nullptr) {
        zamf::SEquipmentComponent* attributes = equipment->GetAttributes();
        if (attributes != nullptr)
            value = attributes->unknown2C;
    }
    return value;
}

// 0023cc24: the goods attributes' word 0x14. name invented.
static inline u32 L_GetGoods14(blLevelObject* object)
{
    GoodsComponent* goods = static_cast<GoodsComponent*>(object->GetComponent(kGoodsComponent_Name));
    if (goods != nullptr) {
        zamf::SGoodsComponent* attributes = goods->GetAttributes();
        if (attributes != nullptr)
            return attributes->unknown14;
    }
    return 0;
}

// 0023cc70: the goods attributes' word 0xc. name invented.
static inline u32 L_GetGoods0C(blLevelObject* object)
{
    GoodsComponent* goods = static_cast<GoodsComponent*>(object->GetComponent(kGoodsComponent_Name));
    if (goods != nullptr) {
        zamf::SGoodsComponent* attributes = goods->GetAttributes();
        if (attributes != nullptr)
            return attributes->unknown0C;
    }
    return 0;
}

// 0023ccbc: the name in the item's type record, "" without one. name invented.
static inline const char* L_GetItemTypeName(blLevelObject* object)
{
    if (object == nullptr)
        return "";
    bloo::SLevelObjectSerializable* data = blSingleton<blObjectManager>::Instance()->GetItemTypeData(object->GetType());
    if (data == nullptr)
        return "";
    return reinterpret_cast<const char*>(data);
}

// 0023cd0c: the goods attributes' words 0x14 or 0x18 are set. name invented.
static inline bool L_HasGoodsPrice(blLevelObject* object)
{
    GoodsComponent* goods = static_cast<GoodsComponent*>(object->GetComponent(kGoodsComponent_Name));
    if (goods == nullptr)
        return false;
    zamf::SGoodsComponent* attributes = goods->GetAttributes();
    if (attributes == nullptr)
        return false;
    if (attributes->unknown18 == 0 && attributes->unknown14 == 0)
        return false;
    return true;
}

// 0023d0cc: the goods attributes' word 2 (the customization id of equipment).
static inline u32 L_GetGoodsCustomization(blLevelObject* object)
{
    GoodsComponent* goods = static_cast<GoodsComponent*>(object->GetComponent(kGoodsComponent_Name));
    if (goods != nullptr) {
        zamf::SGoodsComponent* attributes = goods->GetAttributes();
        if (attributes != nullptr)
            return attributes->unknown00[2];
    }
    return 0;
}

// 0023ce24: drops a pack of the weapon's ammo into the loot container at the player. name invented.
static inline void L_DropAmmoForWeapon(blLevelObject* weapon, LootManager::SLoot* loot, u32 unused)
{
    if (weapon == nullptr) {
        blPopup* popup = blSingleton<blPopup>::Instance();
        const char* title = blSingleton<blStringManager>::Instance()->GetLocalizedString("No weapon equipped", 0x81);
        popup->ShowOKPopup(title, blSingleton<blStringManager>::Instance()->GetLocalizedString(
            "You want ammo for your fists? Alright then...", 0x81));
        return;
    }
    if (loot == nullptr)
        return;
    blSceneObject* player = blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetSceneObject();
    LootManager* lootManager = blSingleton<LootManager>::Instance();
    const char* name;
    switch (L_GetWeaponType(weapon)) {
    case 1:
        name = "pistol bullet";
        break;
    case 2:
        name = "rifle bullet";
        break;
    case 3:
        name = "shotgun shell";
        break;
    case 4:
        name = "flamethrower ammo";
        break;
    case 5:
        name = "battery ammo";
        break;
    case 6:
        name = "arrow ammo";
        break;
    case 7:
        name = "rocket ammo";
        break;
    default:
        return;
    }
    u32 item = BlHash(name);
    lootManager->AddLootItem(loot, item, 1, 1, 1, player->GetWorldPos(1).x, 0);
}

// 0023d118: marks the item seen (its save word 0x14). name invented.
static inline void L_MarkItemSeen(blLevelObject* object, Inventory* inventory)
{
    if (object == nullptr)
        return;
    Inventory::SInventoryItem* data = inventory->GetItemData(object);
    if (data != nullptr)
        data->unknown18 = 1;
}

// 0023d150: name invented.
static inline bool L_IsItemUnseen(blLevelObject* object, Inventory* inventory)
{
    if (object == nullptr)
        return false;
    Inventory::SInventoryItem* data = inventory->GetItemData(object);
    if (data == nullptr)
        return false;
    return data->unknown18 == 0;
}

// 0023d18c: equipment keeps an identified word at 0x38 of its save data; everything else counts as identified.
// name invented.
static inline u32 L_IsItemIdentified(blLevelObject* object, Inventory* inventory)
{
    if (object == nullptr)
        return 0;
    Inventory::SInventoryItem* data = inventory->GetItemData(object);
    if (data == nullptr)
        return 1;
    if (object->GetMetatype() != kMetatype_Equipment)
        return 1;
    return data->unknown3C;
}

// the rest are zamf_utilities.h statics no other object has written yet (main's file; they could move there).

// 0023daa4: the event currency glitter (christmas glitter in the "Happy Holidayz" event) over a glow. name
// invented.
static inline void L_AddEventCurrencyEffect(blSceneObject* object, u32 colour)
{
    u32 light = BlColour_Lighten(colour, 0.15f);
    u32 glow = light;
    BlColour_SetA(glow, 30);
    AddLootGlow(object, glow, 0x80);
    u32 time = BlGetTimeInMs(1);
    u32 start = light;
    u32 end = light;
    BlColour_SetA(start, 0xff);
    BlColour_SetA(end, 0);
    char name[128];
    BlStrPrintf(__FILE__, __LINE__, name, 128, "%s%u", "event_currency", (u32)(uintptr_t)object + time);
    blSceneObject* emitter = nullptr;
    if (blSingleton<ZFEventManager>::Instance()->GetActiveEventData()->episode == BlHash("Happy Holidayz"))
        emitter = blSceneObject::CreateAsParticleEmitter(name, BlHash("event_christmas"), kZAMF_SceneAtlas,
            kZAMF_DefaultMaterial);
    else
        emitter = blSceneObject::CreateAsParticleEmitter(name, BlHash("event_currency"), kZAMF_SceneAtlas,
            kZAMF_DefaultMaterial);
    if (emitter != nullptr) {
        blParticleEffect* effect = BlParticleEmitter_GetCurrentEffect(
            static_cast<blSceneObject::SParticleEmitterInfo*>(emitter->GetParticleEmitterInfo())->pEmitter);
        effect->startColour = start;
        effect->endColour = end;
        object->GetNode()->AddChild(emitter);
        emitter->StartParticleEffect();
    }
}

// 0023dd24: the item has a bonus (its first value, read as an int and as a float, is above 0). name invented.
static inline bool L_HasBonus(blLevelObject* object)
{
    BonusesComponent* bonuses = static_cast<BonusesComponent*>(object->GetComponent(kBonusesComponent_Name));
    if (bonuses == nullptr)
        return false;
    zamf::SBonusComponent* attributes = bonuses->GetAttributes();
    if (attributes == nullptr)
        return false;
    f32 asFloat;
    BlMemCpy(&asFloat, &attributes->values[0], 4);
    return (s32)attributes->values[0] > 0 || asFloat > 0.0f;
}

// 0023dd98: the item is a scavenge goal or a fetch target. name invented.
static inline bool L_IsQuestItem(blLevelObject* object)
{
    blGuardedArray<ZFQuests::SScavengeGoalObject, 4>* goals =
        blSingleton<EpisodeManager>::Instance()->GetQuestManager()->GetScavengeGoals();
    for (u32 i = 0; i < 4; i++) {
        if (object->GetLootID() == (*goals)[i].item)
            return true;
    }
    return blSingleton<EpisodeManager>::Instance()->GetQuestManager()->IsFetchTarget(object) != 0;
}

// 0023e74c, 0023e788, 0023e7c4, 0023e800, 0023e83c: a component's attributes, no null check. names invented.
static inline zamf::SEquipmentComponent* L_GetEquipmentAttributes(blLevelObject* object)
{
    return static_cast<EquipmentComponent*>(object->GetComponent(kEquipmentComponent_Name))->GetAttributes();
}
static inline zamf::SWeaponsComponent* L_GetWeaponAttributes(blLevelObject* object)
{
    return static_cast<WeaponComponent*>(object->GetComponent(kWeaponComponent_Name))->GetAttributes();
}
static inline zamf::SItemComponent* L_GetItemAttributes(blLevelObject* object)
{
    return static_cast<ItemComponent*>(object->GetComponent(kItemComponent_Name))->GetAttributes();
}
static inline zamf::SGoodsComponent* L_GetGoodsAttributes(blLevelObject* object)
{
    return static_cast<GoodsComponent*>(object->GetComponent(kGoodsComponent_Name))->GetAttributes();
}
static inline zamf::SBonusComponent* L_GetBonusAttributes(blLevelObject* object)
{
    return static_cast<BonusesComponent*>(object->GetComponent(kBonusesComponent_Name))->GetAttributes();
}

// 0023de30: the bonus value 4 is above 0. name invented.
static inline bool L_HasBonusValue4(blLevelObject* object)
{
    return (s32)L_GetBonusAttributes(object)->values[4] > 0;
}

// 0023de58: one of the halloween candies. name invented.
static inline bool L_IsCandy(blLevelObject* object)
{
    u32 id = object->GetLootID();
    return BlHash("candy_cupcake") == id || BlHash("candy_jellypink") == id || BlHash("candy_jellyblue") == id ||
        BlHash("candy_jellygreen") == id || BlHash("candy_apple") == id || BlHash("candy_android") == id;
}

// 0023df84: a new loot object of the same type with the item's attributes copied over. name invented.
static inline blLevelObject* L_CloneItem(blLevelObject* object)
{
    blLevelObject* clone = blSingleton<ObjectFactory>::Instance()->CreateLoot(object->GetLootID(), 0);
    if (object->HasComponent(kWeaponComponent_Name)) {
        zamf::SWeaponsComponent* src =
            static_cast<WeaponComponent*>(object->GetComponent(kWeaponComponent_Name))->GetAttributes();
        *static_cast<WeaponComponent*>(clone->GetComponent(kWeaponComponent_Name))->GetAttributes() = *src;
    }
    if (object->HasComponent(kItemComponent_Name)) {
        zamf::SItemComponent* src = static_cast<ItemComponent*>(object->GetComponent(kItemComponent_Name))->GetAttributes();
        *static_cast<ItemComponent*>(clone->GetComponent(kItemComponent_Name))->GetAttributes() = *src;
    }
    if (object->HasComponent(kGoodsComponent_Name)) {
        zamf::SGoodsComponent* src =
            static_cast<GoodsComponent*>(object->GetComponent(kGoodsComponent_Name))->GetAttributes();
        *static_cast<GoodsComponent*>(clone->GetComponent(kGoodsComponent_Name))->GetAttributes() = *src;
    }
    if (object->HasComponent(kEquipmentComponent_Name)) {
        zamf::SEquipmentComponent* src =
            static_cast<EquipmentComponent*>(object->GetComponent(kEquipmentComponent_Name))->GetAttributes();
        *static_cast<EquipmentComponent*>(clone->GetComponent(kEquipmentComponent_Name))->GetAttributes() = *src;
    }
    return clone;
}

// hud and issue reporter helpers (run 17 wrote them in state_inventory.cpp; addresses are the inventory copies).
// 0023e878: hides the visible huds for a full screen ui .
static inline void L_SlideHudsOut()
{
    Hud* hud = blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_DefaultHud);
    if (hud != nullptr && hud->Visible())
        ((DefaultHud*)hud)->SlideHudOut(0);
    hud = blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_TodoHud);
    if (hud != nullptr && hud->Visible())
        ((TodoHud*)hud)->SlideHudOut();
    EnemyHud* enemy = (EnemyHud*)blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_EnemyHud);
    if (enemy != nullptr)
        enemy->SlideHudOut();
    hud = blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_EventHud);
    if (hud != nullptr && hud->Visible())
        ((EventHud*)hud)->SlideOut();
    hud = blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_PromoHud);
    if (hud != nullptr && hud->Visible())
        ((PromoHud*)hud)->SlideOut();
}

// 0023e9c0: brings the visible huds back.
static inline void L_SlideHudsIn()
{
    Hud* hud = blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_DefaultHud);
    if (hud != nullptr && hud->Visible())
        ((DefaultHud*)hud)->SlideHudIn();
    hud = blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_TodoHud);
    if (hud != nullptr && hud->Visible())
        ((TodoHud*)hud)->SlideHudIn();
    EnemyHud* enemy = (EnemyHud*)blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_EnemyHud);
    if (enemy != nullptr)
        enemy->SlideHudIn();
    hud = blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_EventHud);
    if (hud != nullptr && hud->Visible())
        ((EventHud*)hud)->SlideIn();
    PromoHud* promo = (PromoHud*)blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_PromoHud);
    if (promo != nullptr)
        promo->SlideIn();
}

// 0023eaf0: the issue reporter's web callback .
static inline void L_OnReportIssueResponse(blHttpResponseInfo& info, blWebRequestUserData* userData)
{
    EpisodeManager::ReportIssueComplete(info);
}

// 0023eb04: button 2 sends the report.
static inline void L_OnReportIssueButton(int button, const char* email, const char* description,
    const char* category, void* data)
{
    if (button == 2)
        blSingleton<EpisodeManager>::Instance()->ReportIssue(category, description, email, data);
}
