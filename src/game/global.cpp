#include "global.h"

#include "zamf_utilities.h"
#include "bl_commandbuffer.h"


// 001d7bdc: device 7 uses the "2x" scenes.
void GetSceneResourceForDevice(char* dst, u32 size, const char* name)
{
    BlStrCpy(dst, name, size);
    if (BlGetDeviceType() == 7)
        GetRetinaResourceName(name, size, dst);
}

// 001d7c28: the hash of the atlas name, its "2x" version on device 7.
u32 GetAtlasForDevice(const char* name)
{
    char resource[128];
    L_BlStrCpy(resource, name, 0x80, __FILE__, 0x180);
    if (BlGetDeviceType() == 7)
        GetRetinaResourceName(name, 0x80, resource);
    return BlHash(resource);
}

// 003fe90c..003fe920: atlas resource names (the 2x hud name is the same file).
const char* kZAMF_HUDAtlasName = "hudAtlas.blb2";
const char* kZAMF_HUDAtlasName_2x = "hudAtlas.blb2";
const char* kZAMF_UIAtlasName = "ui.blta";
const char* kZAMF_UIAtlasName_2x = "ui2x.blta";
const char* kZAMF_ItemsAtlasName = "items.blta";
const char* kZAMF_ItemsAtlasName_2x = "items2x.blta";

// 0040edac: fonts by language, four each: title and default at normal size, then title and default at 2x.
static u32 s_languageFonts[20] = {
    BlHash("ko_24.blfn"),
    BlHash("ko_24.blfn"),
    BlHash("ko_45.blfn"),
    BlHash("ko_45.blfn"),
    BlHash("zh-Hans_24.blfn"),
    BlHash("zh-Hans_24.blfn"),
    BlHash("zh-Hans_45.blfn"),
    BlHash("zh-Hans_45.blfn"),
    BlHash("zh-Hant_24.blfn"),
    BlHash("zh-Hant_24.blfn"),
    BlHash("zh-Hant_45.blfn"),
    BlHash("zh-Hant_45.blfn"),
    BlHash("ja_24.blfn"),
    BlHash("ja_24.blfn"),
    BlHash("ja_45.blfn"),
    BlHash("ja_45.blfn"),
    BlHash("ncjk_24.blfn"),
    BlHash("ncjk_24.blfn"),
    BlHash("ncjk_45.blfn"),
    BlHash("ncjk_45.blfn"),
};

// the game wide names and colours, set by this object's static init 001d802c in this order (it first fills this
// object's copies of the zamf_utilities.h statics).
u32 kZAMF_LocalizedStringBufferName = BlHash("localizationBuffer"); // 0040ea9c
u32 kZAMF_DefaultMaterial = BlHash("test.blmt"); // 0040eaa0
u32 kZAMF_DefaultFontMaterial = BlHash("fontmat.blmt"); // 0040eaa4
u32 kZAMF_UIMaterial = BlHash("ui.blmt"); // 0040eaa8
u32 kZAMF_InjuredMaterial = BlHash("injured.blmt"); // 0040eaac
u32 kZAMF_TitleFont = BlHash("cartoon_shout_19px_medium.blfn"); // 0040eab0
u32 kZAMF_DefaultFont = BlHash("calibrib_28px_medium.blfn"); // 0040eab4
u32 kZAMF_TitleFont_2x = BlHash("cartoon_shout_38px_medium.blfn"); // 0040eab8
u32 kZAMF_DefaultFont_2x = BlHash("calibrib_56px_medium.blfn"); // 0040eabc
u32 kZAMF_ItemsAtlas = BlHash(kZAMF_ItemsAtlasName); // 0040eac0
u32 kZAMF_ItemsAtlas_2x = BlHash(kZAMF_ItemsAtlasName_2x); // 0040eac4
u32 kZAMF_HUDBatchLoaderName = BlHash(kZAMF_HUDAtlasName); // 0040eac8
u32 kZAMF_HUDBatchLoaderName_2x = BlHash(kZAMF_HUDAtlasName_2x); // 0040eacc
u32 kZAMF_SceneAtlas = BlHash("sceneAtlas"); // 0040ead0
u32 kZAMF_CharacterAtlas = BlHash("characterAtlas"); // 0040ead4
u32 kZAMF_PetAtlas = BlHash("petAtlas"); // 0040ead8
u32 kZAMF_CustomizationAtlas = BlHash("customizationAtlas"); // 0040eadc
u32 kZAMF_TemporaryAtlas = BlHash("temporaryAtlas"); // 0040eae0
u32 kZAMF_WeaponAtlas = BlHash("weaponAtlas"); // 0040eae4
u32 kZAMF_DebugAtlas = BlHash("debugAtlas"); // 0040eae8
u32 kZAMF_HUDAtlas = BlHash(kZAMF_HUDAtlasName); // 0040eaec
u32 kZAMF_UIAtlas = BlHash(kZAMF_UIAtlasName); // 0040eaf0
u32 kZAMF_UIAtlas_2x = BlHash(kZAMF_UIAtlasName_2x); // 0040eaf4
u32 kZAMF_MainCharacterID = BlHash("main_character"); // 0040eaf8
u32 kCharacter_Weapon_OneHandGun = BlHash("weapon_one_handed_gun_hand"); // 0040eafc
u32 kCharacter_Weapon_TwoHandMachineGun = BlHash("weapon_two_handed_gun_machine"); // 0040eb00
u32 kCharacter_Weapon_OneHandMelee = BlHash("weapon_one_hand_melee"); // 0040eb04
u32 kCharacter_Weapon_TwoHandShotgun = BlHash("weapon_two_handed_gun_shot"); // 0040eb08
u32 kCharacter_Weapon_Chainsaw = BlHash("weapon_chainsaw"); // 0040eb0c
u32 kCharacter_Weapon_Flamethrower = BlHash("weapon_flamethrower01"); // 0040eb10
u32 kCharacter_Weapon_Wand = BlHash("weapon_magic_wand"); // 0040eb14
u32 kCharacter_Weapon_RocketLauncher = BlHash("weapon_rocket_launcher"); // 0040eb18
u32 kCharacter_Weapon_Fist = BlHash("weapon_fist"); // 0040eb1c
u32 kCharacter_Weapon_Fist2 = BlHash("weapon_fist2"); // 0040eb20
u32 kCharacter_Weapon_MagicWand = BlHash("weapon_magic_wand"); // 0040eb24
u32 kCharacter_Weapon_RockerLauncher = BlHash("weapon_rocket_launcher"); // 0040eb28
u32 kZAMF_FontIcon_Cash = BlHash("mini_cash_icon"); // 0040eb2c
u32 kZAMF_FontIcon_Gold = BlHash("mini_gold_icon"); // 0040eb30
u32 kZAMF_FontIcon_XP = BlHash("mini_exp_icon"); // 0040eb34
u32 kZAMF_FontIcon_EnergyCurrency = BlHash("mini_energy_icon"); // 0040eb38
u32 kZAMF_FontIcon_Health = BlHash("mini_health_icon"); // 0040eb3c
u32 kZAMF_FontIcon_Infinity = BlHash("infinity_icon"); // 0040eb40
u32 kZAMF_FontIcon_Arrow = BlHash("arrow_ammo_icon"); // 0040eb44
u32 kZAMF_FontIcon_EnergyAmmo = BlHash("energy_ammo_icon"); // 0040eb48
u32 kZAMF_FontIcon_Gas = BlHash("gas_ammo_icon"); // 0040eb4c
u32 kZAMF_FontIcon_Assault = BlHash("assault_ammo_icon"); // 0040eb50
u32 kZAMF_FontIcon_Pistol = BlHash("pistol_ammo_icon"); // 0040eb54
u32 kZAMF_FontIcon_Rocket = BlHash("rocket_ammo_icon"); // 0040eb58
u32 kZAMF_FontIcon_Shotgun = BlHash("shotgun_ammo_icon"); // 0040eb5c
u32 kZAMF_FontIcon_Unarmed = BlHash("attack_icon_unarmed_wep"); // 0040eb60
u32 kZAMF_FontIcon_Melee = BlHash("attack_icon_melee_wep"); // 0040eb64
u32 kZAMF_FontIcon_AttackPlus = BlHash("mini_attack_icon_plus"); // 0040eb68
u32 kZAMF_FontIcon_EnergyPlus = BlHash("mini_energy_icon_plus"); // 0040eb6c
u32 kZAMF_FontIcon_HealthPlus = BlHash("mini_health_icon_plus"); // 0040eb70
u32 kZAMF_FontIcon_LuckPlus = BlHash("mini_luck_icon_plus"); // 0040eb74
u32 kZAMF_ConfirmButtonColour = BlColour_FromHexString("23b0ab"); // 0040eb78
u32 kZAMF_ConfirmButtonDownColour = BlColour_FromHexString("3ad6c5"); // 0040eb7c
u32 kZAMF_RejectButtonColour = BlColour_FromHexString("d43b7c"); // 0040eb80
u32 kZAMF_RejectButtonDownColour = BlColour_FromHexString("f057a2"); // 0040eb84
u32 kZAMF_AttackOneColor = BlColour_FromHexString("00aeb9"); // 0040eb88
u32 kZAMF_AttackTwoColor = BlColour_FromHexString("e52c71"); // 0040eb8c
u32 kMetatype_Basic = BlHash("Basic"); // 0040eb90
u32 kMetatype_Player = BlHash("Player"); // 0040eb94
u32 kMetatype_Item = BlHash("Item"); // 0040eb98
u32 kMetatype_NPC = BlHash("NPC"); // 0040eb9c
u32 kMetatype_Structure = BlHash("Structure"); // 0040eba0
u32 kMetatype_SpawnPoint = BlHash("SpawnPoint"); // 0040eba4
u32 kMetatype_Weapon = BlHash("Weapon"); // 0040eba8
u32 kMetatype_Equipment = BlHash("Equipment"); // 0040ebac
u32 kMetatype_Zombie = BlHash("Zombie"); // 0040ebb0
u32 kZAMF_ObjectType_FriendOrNPC = BlHash("friend_or_npc"); // 0040ebb4
u32 kZAMF_ObjectType_FriendOrNothing = BlHash("friend_or_none"); // 0040ebb8
u32 kZAMF_ObjectType_EventAlly = BlHash("event_ally"); // 0040ebbc
u32 kDecoratorComponent_Name = BlHash("decorator_component"); // 0040ebc0
u32 kWeaponComponent_Name = BlHash("weapon_component"); // 0040ebc4
u32 kItemComponent_Name = BlHash("item_component"); // 0040ebc8
u32 kGoodsComponent_Name = BlHash("goods_component"); // 0040ebcc
u32 kEquipmentComponent_Name = BlHash("equipment_component"); // 0040ebd0
u32 kBonusesComponent_Name = BlHash("bonuses_component"); // 0040ebd4
u32 kTutorialArrowComponent_Name = BlHash("tutorial_arrow_component"); // 0040ebd8
u32 kTempBuff_EnergyRate = BlHash("energy_rate"); // 0040ebdc
u32 kTempBuff_HealthRate = BlHash("health_rate"); // 0040ebe0
u32 kTempBuff_MaxEnergy = BlHash("max_energy"); // 0040ebe4
u32 kTempBuff_Luck = BlHash("luck"); // 0040ebe8
u32 kTempBuff_MaxHealth = BlHash("max_health"); // 0040ebec
u32 kTempBuff_Attack = BlHash("attack"); // 0040ebf0
u32 kTempBuff_Defence = BlHash("defence"); // 0040ebf4
u32 kTempBuff_ExpGain = BlHash("exp_gain"); // 0040ebf8
u32 kTempBuff_CashGain = BlHash("cash_gain"); // 0040ebfc
u32 kTempBuff_ItemDrop = BlHash("item_drop"); // 0040ec00
u32 kTempBuff_RareDrop = BlHash("rare_drop"); // 0040ec04
u32 kTempBuff_RareSpawn = BlHash("rare_spawn"); // 0040ec08
u32 kZAMF_DebugHud = BlHash("DebugHUD"); // 0040ec0c
u32 kZAMF_DefaultHud = BlHash("DefaultHUD"); // 0040ec10
u32 kZAMF_EnemyHud = BlHash("EnemyHUD"); // 0040ec14
u32 kZAMF_ChatHud = BlHash("ChatHUD"); // 0040ec18
u32 kZAMF_RepairHud = BlHash("RepairHUD"); // 0040ec1c
u32 kZAMF_TodoHud = BlHash("TodoHUD"); // 0040ec20
u32 kZAMF_EventHud = BlHash("EventHUD"); // 0040ec24
u32 kZAMF_PromoHud = BlHash("PromoHUD"); // 0040ec28
u32 kZAMF_TaskLooting = BlHash("looting"); // 0040ec2c
u32 kZAMF_TaskDeathLoot = BlHash("deathloot"); // 0040ec30
u32 kZAMF_TaskFortification = BlHash("fortification"); // 0040ec34
u32 kZAMF_TaskScripted = BlHash("scripted"); // 0040ec38
u32 kZAMF_TaskRepairMedkitVendor = BlHash("repair_medkit_vendor"); // 0040ec3c
u32 kZAMF_TaskMedkitVendor = BlHash("medkit_vendor"); // 0040ec40
u32 kZAMF_TaskRepairWeaponStation = BlHash("repair_weapon_shop"); // 0040ec44
u32 kZAMF_TaskOpenWeaponStation = BlHash("open_weapon_shop"); // 0040ec48
u32 kZAMF_TaskPlacing = BlHash("placing"); // 0040ec4c
u32 kSerialization_GameDataTypeID = BlHash("serialization_game_data"); // 0040ec50
u32 kSerialization_CharacterBaseSpawnExt = BlHash("character_base_spawn"); // 0040ec54
u32 kSerialization_InventoryExt = BlHash("inventory"); // 0040ec58
u32 kSerialization_QuestsExt = BlHash("quests"); // 0040ec5c
u32 kSerialization_LootExt = BlHash("loot"); // 0040ec60
u32 kSerialization_MP_HelpQuest = BlHash("mp_help"); // 0040ec64
blVec2 kFriendNamePlateOffset = {0.0f, -200.0f}; // 0040ec78

// 003a19ac
extern const u32 kZAMF_LocationFadeDurationMS = 250;

// 001d931c: called by the static init for an unexpected priority; does nothing.
[[maybe_unused]] static void L_StaticInitCheck()
{
}

// 001d7ba4
u32 GetHudSceneBatchLoaderForDevice()
{
    if (BlGetDeviceType() == 7)
        return kZAMF_HUDBatchLoaderName_2x;
    return kZAMF_HUDBatchLoaderName;
}

// 0040ec74: the device language, hashed (set elsewhere).
u32 ZAMF_DeviceLanguageHash;

// the font slot for the device language, then 2x on device type 7.
static u32 L_FontForDevice(u32 font, u32 font2x, u32 index)
{
    u32 language = ZAMF_DeviceLanguageHash;
    u32 base;
    if (BlHash("en") == language)
        return BlGetDeviceType() == 7 ? font2x : font;
    if (BlHash("ko") == language)
        base = 0;
    else if (BlHash("ja") == language)
        base = 12;
    else if (BlHash("zh-Hans") == language)
        base = 4;
    else if (BlHash("zh-Hant") == language)
        base = 8;
    else
        base = 16;
    if (BlGetDeviceType() == 7)
        return s_languageFonts[base + 2 + index];
    return s_languageFonts[base + index];
}

// 001d7ca0
u32 GetDefaultFontForDevice()
{
    return L_FontForDevice(kZAMF_DefaultFont, kZAMF_DefaultFont_2x, 1);
}

// 001d7e58
u32 GetTitleFontForDevice()
{
    return L_FontForDevice(kZAMF_TitleFont, kZAMF_TitleFont_2x, 0);
}

// 001d8010
void SetDeviceLanguage(u32 language)
{
    ZAMF_DeviceLanguageHash = language;
}
