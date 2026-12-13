// the player decorator: levels, xp, skill points, equipment, regen timers and the player's side of combat.
#include "decorator_player.h"
#include "Decomp.h"
#include "character_base.h"
#include "episode_manager.h"
#include "inventory.h"
#include "location_manager.h"
#include "pet.h"
#include "bl_mutablebuffer.h"
#include "bl_resourcemgr.h"
#include "bl_commandbuffer.h"
#include "global.h"
#include "state_inventory.h"
#include "enemy_hud.h"
#include "bl_random.h"
#include "state_iap_new.h"
#include "zamf_quests.h"
#include "zf_eventmanager.h"
#include "bloo/bl_objectmanager.h"
#include "bloo/bl_effectmanager.h"
#include "bloo/bl_eventmanager.h"
#include "bloo/bl_soundmanager.h"
#include "event_hud.h"
#include "promo_hud.h"
#include "state_player_stats.h"
#include "bloo/bl_statemanager.h"
#include "zamf_dialogs.h"
#include "zf_chatcontroller.h"
#include "bloo/bl_popup.h"
#include "loot_manager.h"
#include "todo_hud.h"
#include "bloo/bl_stringmanager.h"
#include "achievement_manager.h"
#include "bl_sessionm.h"
#include "customization_manager.h"
#include "default_hud.h"
#include "hud_element_types.h"
#include "bloo/bl_hudelements.h"
#include "bloo/bl_hudmanager.h"
#include "decorator_enemy.h"
#include "zamf_utilities.h"
#include "zf_combatcontroller.h"
#include "bloo/bl_event.h"
#include "bl_func.h"
#include "bloo/bl_app.h"
#include "bl_teammanager.h"
#include "zombie_game.h"
#include "bloo/bl_levelobject.h"
#include "bloo/bl_rendermanager.h"
#include "bloo/bl_scenenode.h"
#include "bloo/bl_sceneobject.h"
#include "bloo/bl_timer.h"
#include "bloo/bl_tweener.h"

// 0040e514..0040e5d0: static init 00190460, after zamf_utilities.h's statics.
u32 kPlayer_StartRunAnimation = BlHash("move_start");
u32 kPlayer_LoopRunAnimation = BlHash("move_cycle");
u32 kPlayer_EndRunAnimation = BlHash("move_end");
u32 kPlayer_StartTiredRunAnimation = BlHash("tired_start");
u32 kPlayer_LoopTiredRunAnimation = BlHash("tired_cycle");
u32 kPlayer_EndTiredRunAnimation = BlHash("tired_end");
static u32 s_energyRegenTimer = BlHash("player_energy_regen");
static u32 s_healthRegenTimer = BlHash("player_health_regen");
static u32 s_attack = BlHash("attack");


// 000c7a64
blSceneObject* DPlayer::GetSceneObject()
{
    return As<CharacterBase>(nullptr)->GetSceneObject();
}

// 0017e8e8
u32 DPlayer::GetSpentSkillPoints()
{
    return CharacterWrapper::GetAttributeValue(kAttributeStatHealth) +
        CharacterWrapper::GetAttributeValue(kAttributeStatEnergy) +
        CharacterWrapper::GetAttributeValue(kAttributeStatAttack) +
        CharacterWrapper::GetAttributeValue(kAttributeStatLuck);
}

// 0017e944
u32 DPlayer::GetSkillResetCost()
{
    if (GetSpentSkillPoints() == 0)
        return m_skillBaseResetCost;
    return m_skillBaseResetCost * GetSpentSkillPoints();
}

// 0017e97c
blLevelObject* DPlayer::GetShownWeapon()
{
    return m_pShownWeapon;
}

// a float of the config table (a copy is taken each time, as in the original).
static f32 L_ConfigFloat(u32 offset)
{
    SConfigTable config = blSingleton<EpisodeManager>::Instance()->GetConfigTable();
    f32 value;
    BlMemCpy(&value, (u8*)&config + offset, 4);
    return value;
}

// the skill point bonus of an attribute: points in its stat times the config's per point value.
static f32 L_StatBonus(DPlayer* player, ICharacter::ECharacterAttribute_Type type, f32 value)
{
    switch (type) {
    case ICharacter::kAttributeMaxHealth:
        return value + (f32)player->CharacterWrapper::GetAttributeValue(ICharacter::kAttributeStatHealth) *
            L_ConfigFloat(0x40);
    case ICharacter::kAttributeAttack:
        return value + (f32)player->CharacterWrapper::GetAttributeValue(ICharacter::kAttributeStatAttack) *
            L_ConfigFloat(0x48);
    case ICharacter::kAttributeMaxEnergy:
        return value + (f32)player->CharacterWrapper::GetAttributeValue(ICharacter::kAttributeStatEnergy) *
            L_ConfigFloat(0x44);
    case ICharacter::kAttributeLuck:
        return value + (f32)player->CharacterWrapper::GetAttributeValue(ICharacter::kAttributeStatLuck) *
            L_ConfigFloat(0x50);
    default:
        return value;
    }
}

// 00181138
void L_GenerateOffhandString(char* name)
{
    char suffix[0x20];
    char text[0x100];
    // "name.ext" becomes "name02.ext" (the extension is cut off the copy).
    BlStrCpy(text, name, 0x100);
    BlMemZero(suffix, sizeof(suffix));
    BlStrCpy(suffix, "02", 0x20);
    const char* extension = BlStrGetExtension(text);
    if (extension != nullptr)
        BlStrCat(suffix, extension, 0x20);
    BlStrCat(text, suffix, 0x100);
    BlStrCpy(name, text, 0x100);
}

// 0018122c
DPlayer::DPlayer(ICharacter* decorated, SPlayerSaveData* save) : CharacterWrapper(decorated)
{
    m_unknown1A4 = 0;
    m_attackFlags = 0;
    m_unknown1AC = 0;
    m_playerLevel = 0;
    m_numLevels = 0;
    m_pendingXP = 0;
    m_pName = nullptr;
    m_pShownWeapon = nullptr;
    m_offhandWeapons[0] = nullptr;
    m_offhandWeapons[1] = nullptr;
    m_pInventory = nullptr;
    m_unknown1E4 = 0;
    m_unknown1E8 = 0;
    m_unknown1EC = 0.15f;
    m_pSaveData = save;
    m_energyRegenRate = 0xf0;
    m_healthRegenRate = 0xf0;
    m_pLevels = nullptr;
    m_pTarget = nullptr;
    m_pActivePet = nullptr;
    m_skillBaseResetCost = 2;
    m_maxSkill = 10;
    m_newSkillPoints = 0;
    m_skillPointsPending = 0;
    m_skillsAssigned = 0;
    m_unknown260 = 0;
    if (SerializeInPlayerLevels() != 0)
        BlDebug_PushError(kBlErrorBadData, __FILE__, __LINE__, false);
    for (int i = 0; i < 4; i++)
        m_weaponSlots[i] = nullptr;
    CharacterBase* base = As<CharacterBase>(nullptr);
    m_pInventory = new Inventory(base);
    blSceneObject* scene = base->GetSceneObject();
    blLevelObject* object = base->GetLevelObject();
    WeaponComponent* weapon = new WeaponComponent(object);
    zamf::SWeapon fists = blSingleton<LocationManager>::Instance()->GetWeaponInfo(BlHash("default"));
    weapon->SetAttributes(*(zamf::SWeaponsComponent*)&fists.rest[(0x7c - 0x20) / 4]);
    object->AttachComponent(weapon);
    m_pLevelText = blSceneObject::CreateAsFont(BlHash("Player_lvl_txt"), "0/0", GetTitleFontForDevice(),
        kZAMF_DefaultFontMaterial, 0x20, static_cast<blTextAlign>(2), 1, __FILE__, __LINE__);
    m_pLevelTextShadow = blSceneObject::CreateAsFont(BlHash("Player_lvl_txt_shadow"), "0/0", GetTitleFontForDevice(),
        kZAMF_DefaultFontMaterial, 0x20, static_cast<blTextAlign>(2), 1, __FILE__, __LINE__);
    blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(scene, BlHash("levelup"), m_pLevelText);
    m_pLevelText->GetNode()->AddChild(m_pLevelTextShadow);
    m_pLevelTextShadow->SetPosition(2.4f, 2.4f);
    m_pLevelTextShadow->AddConstraint(m_pLevelText->GetUniqueID(), 4);
    m_pLevelText->SetColour(0xff000000, 0xffffffff);
    m_pLevelTextShadow->SetColour(BlColour_FromHexString("ff66cb"), 0xffffffff);
    m_currentAttack.unknown18 = BlHash("melee01_1");
    m_currentAttack.strong = 0;
    m_pExpressionIcon =
        blSceneObject::CreateAsBl2D("expression_icon.bl2d", kZAMF_DefaultMaterial, kZAMF_CharacterAtlas, 0);
    blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(scene, BlHash("placement_marker"),
        m_pExpressionIcon);
    GetSceneObject()->AddEventCallback(0x12d, this, &DPlayer::OnPlayerExpression, m_pExpressionIcon);
    // every weapon sprite starts hidden.
    blSceneObject* own = GetSceneObject();
    own->HideBl2DSprite(BlHash("bite"));
    own->HideBl2DSprite(BlHash("swipe"));
    own->HideBl2DSprite(BlHash("fists"));
    own->HideBl2DSprite(BlHash("melee"));
    own->HideBl2DSprite(BlHash("grenade"));
    own->HideBl2DSprite(BlHash("handgun"));
    own->HideBl2DSprite(BlHash("shotgun"));
    own->HideBl2DSprite(BlHash("crossbow"));
    own->HideBl2DSprite(BlHash("machinegun"));
    own->HideBl2DSprite(BlHash("flamethrower"));
    own->HideBl2DSprite(BlHash("electric"));
}

// 00181820
DPlayer::~DPlayer()
{
    blSingleton<blTimer>::Instance()->RemoveDelay(this);
    blSingleton<blTweener>::Instance()->RemoveTween(GetSceneObject());
    if (m_pActivePet != nullptr) {
        delete m_pActivePet;
        m_pActivePet = nullptr;
    }
    if (m_pLevels != nullptr) {
        delete m_pLevels;
        m_pLevels = nullptr;
    }
    if (m_pInventory != nullptr) {
        delete m_pInventory;
        m_pInventory = nullptr;
    }
}

// 00181960
int DPlayer::SerializeInPlayerLevels()
{
    m_pLevels = new blMutableArray<zamf::SPlayerLevel>();
    void* buffer = BlMutableBuffer_CreateInt(0, __FILE__, __LINE__, nullptr);
    int error = BlResourceMgr_LoadBlFile("level_table.zcfg", 0x4746435a, 0x1d, buffer, nullptr);
    if (error != 0)
        return error;
    u32* data = (u32*)BlMutableBuffer_GetData(buffer);
    zamf::SPlayerLevel* row = (zamf::SPlayerLevel*)(data + 1);
    // rows go in by their 1 based level.
    for (u32 i = 0; i < data[0]; i++, row++)
        (*m_pLevels)[row->level - 1] = *row;
    BlMutableBuffer_Destroy(buffer);
    m_numLevels = m_pLevels->GetNumItems();
    return error;
}

// 00181a60
int DPlayer::CheckSkillPointCount()
{
    u32 earned = 0;
    u32 total = GetNumSkillPoints() + GetSpentSkillPoints();
    for (u32 i = 0; i < m_playerLevel; i++)
        earned += (*m_pLevels)[i].skillPoints;
    if (total < earned) {
        AddSkillPoints(earned - total);
        return 1;
    }
    if (earned < total) {
        SetSkillPoints(earned);
        SetAttribute(kAttributeStatAttack, 0);
        SetAttribute(kAttributeStatEnergy, 0);
        SetAttribute(kAttributeStatHealth, 0);
        SetAttribute(kAttributeStatLuck, 0);
        return 1;
    }
    return 0;
}

// 00181b4c
void DPlayer::Reset()
{
    CharacterWrapper::Reset();
    for (int i = 0; i < 4; i++)
        m_weaponSlots[i] = nullptr;
    m_unknown1E4 = 0;
    m_unknown1E8 = 0;
}

// 00181bac
void DPlayer::CombatShutDownCallBack(blEvent* event)
{
    blSingleton<zfCombatController>::Instance()->RemoveEventCallback(1600, this, &DPlayer::CombatShutDownCallBack);
    u32 flag = (u32)(uintptr_t)event->m_pUserData;
    if (blSingleton<EpisodeManager>::Instance()->IsTutorialFlagSet(flag) != 0)
        return;
    blSingleton<EpisodeManager>::Instance()->CheckTutorialFlag(flag);
    // the first low energy, health, durability or death after combat sets a quest variable.
    const char* goal = nullptr;
    u32 variable;
    int value;
    if (flag == 0x80) {
        goal = "Tutorial_Energy";
        variable = BlHash("Low Energy");
        value = 1;
    } else if (flag == 0x40) {
        goal = "Tutorial_Health";
        variable = BlHash("Low Health");
        value = 1;
    } else if (flag == 0x100) {
        goal = "Tutorial_Repair";
        variable = BlHash("Low Dur");
        value = 1;
    } else if (flag == 0x200) {
        goal = "Tutorial_Revive";
        variable = BlHash("Low Health");
        value = 3;
    } else {
        variable = 0;
        value = 0;
    }
    if (goal != nullptr)
        LogPlayerGoalEvent(goal, nullptr, (BlFlurryValType)1, nullptr);
    blSingleton<EpisodeManager>::Instance()->SetVariable(variable, value, 0);
    blSingleton<EpisodeManager>::Instance()->RefreshNPCs();
    GetApp()->FlagDirty();
}

// 00181d2c
void DPlayer::Attack(ICharacter* target)
{
    CharacterWrapper::Attack(target);
    blSceneObject* scene = GetSceneObject();
    scene->ClearAnimationQueue();
    scene->QueueAnimation(m_currentAttack.unknown18, 0, 1, blSceneObject::kBl2DAnimState0, 0xffffffff);
    scene->QueueAnimation(m_currentAttack.unknown18 + 1, 0, 1, blSceneObject::kBl2DAnimState0, 0xffffffff);
    scene->AddEventCallback(0x12c, this, &DPlayer::OnAttackPartTwo, target);
    u32 sound = 0;
    if (m_currentAttack.unknown18 == BlHash("fists_1"))
        sound = BlHash("ZAMF_Punches.wav");
    u32 damageType = 0;
    if (m_pShownWeapon != nullptr) {
        u32 ammoType =
            static_cast<WeaponComponent*>(m_pShownWeapon->GetComponent(kWeaponComponent_Name))->GetAttributes()->unknown08;
        damageType =
            static_cast<WeaponComponent*>(m_pShownWeapon->GetComponent(kWeaponComponent_Name))->GetAttributes()->unknown14;
        // the weapon plays its attack unless it is the chainsaw or an ammo weapon firing nothing.
        if (m_currentAttack.unknown18 != BlHash("chainsaw_1") &&
            (ammoType == 0 || (ammoType != 0 && m_currentAttack.ammoCost != 0)))
            m_pShownWeapon->GetSceneObject()->QueueAnimation(s_attack, 0, 1, blSceneObject::kBl2DAnimState0,
                0xffffffff);
    }
    if (m_offhandWeapons[0] != nullptr && m_offhandWeapons[0]->IsVisible(0))
        m_offhandWeapons[0]->QueueAnimation(s_attack, 0, 1, blSceneObject::kBl2DAnimState0, 0xffffffff);
    if (m_offhandWeapons[1] != nullptr && m_offhandWeapons[1]->IsVisible(0))
        m_offhandWeapons[1]->QueueAnimation(s_attack, 0, 1, blSceneObject::kBl2DAnimState0, 0xffffffff);
    if (sound != 0)
        blSingleton<blSoundManager>::Instance()->Play(sound, 0, 0);
    target->React(m_currentAttack.unknown18, m_currentAttack.strong, damageType);
    if (m_unknown1A4 == 0) {
        m_unknown1A4 = DEnemy::ShouldDoEnemyQTE();
        if (m_unknown1A4 != 0) {
            u32 action;
            m_pQuickAction = blSingleton<zfCombatController>::Instance()->ChooseQuickTime(&action, 0x200);
            m_attack = action;
        }
    }
    if (m_unknown1A4 != 0)
        scene->AddEventCallback(0x12f, this, &DPlayer::CheckForQAFrame, nullptr);
    m_unknown1A4 = 0;
    // the extra hits of a triple, double or reflected attack cost nothing.
    if ((m_attackFlags & kAttackTriple) == 0 && (m_attackFlags & kAttackDouble) == 0 &&
        (m_attackFlags & kAttackReflect) == 0) {
        Spend(0, m_currentAttack.goldCost);
        Spend(2, m_currentAttack.energyCost);
        if (m_pShownWeapon != nullptr)
            m_pInventory->GetItemData(m_pShownWeapon)->ammo -= m_currentAttack.ammoCost;
    }
    UpdateWeaponText();
    m_unknown260 = 0;
    PlayerEvent event(0x1451, this, GetSceneObject());
    RaiseEvent(&event);
}

// a haloed text over the player's swing: the shadow first, then the text.
static void L_AttackText(const char* text, blVec2 position, blVec2 shadow, u32 colour)
{
    blSingleton<blEffectManager>::Instance()->AddTextHalo(text, shadow, 0xff000000);
    blSingleton<blEffectManager>::Instance()->AddTextHalo(text, position, colour);
}

// a haloed text at the player's feet (durability warnings).
static void L_WearText(DPlayer* player, const char* text)
{
    blVec2 position = player->GetSceneObject()->GetWorldPos(0);
    blSingleton<blEffectManager>::Instance()->AddTextHalo(text, position, 0xff000000);
    position.x = position.x - 2.0f;
    position.y = position.y + 2.0f;
    blSingleton<blEffectManager>::Instance()->AddTextHalo(text, position, BlColour_FromHexString("C31758"));
}

// 00182138
void DPlayer::OnAttackPartTwo(blEvent* event)
{
    char text[0x80];
    blSceneObject* scene = GetSceneObject();
    ICharacter* target = (ICharacter*)event->m_pUserData;
    scene->RemoveEventCallback(0x12c, this, &DPlayer::OnAttackPartTwo);
    scene->AddEventCallback(0x12c, blSingleton<zfCombatController>::Instance(), &zfCombatController::OnPlayerAttackEnd,
        nullptr);
    // double and triple attacks swing again instead of ending.
    if (m_attackFlags & kAttackDouble) {
        scene->RemoveEventCallback(0x12c, blSingleton<zfCombatController>::Instance(),
            &zfCombatController::OnPlayerAttackEnd);
        scene->AddEventCallback(0x12c, this, &DPlayer::RepeatAttack, nullptr);
    }
    if (m_attackFlags & kAttackTriple) {
        if ((m_attackFlags & kAttackDouble) == 0) {
            scene->RemoveEventCallback(0x12c, blSingleton<zfCombatController>::Instance(),
                &zfCombatController::OnPlayerAttackEnd);
            scene->AddEventCallback(0x12c, this, &DPlayer::RepeatAttack, nullptr);
        } else {
            scene->AddEventCallback(0x12c, this, &DPlayer::TripleAttack, nullptr);
        }
    }
    u32 weaponDamage = 0;
    int worn = 0;
    if (m_pShownWeapon != nullptr) {
        weaponDamage =
            static_cast<WeaponComponent*>(m_pShownWeapon->GetComponent(kWeaponComponent_Name))->GetAttributes()->unknown00;
        zamf::SEquipmentComponent* equipment =
            static_cast<EquipmentComponent*>(m_pShownWeapon->GetComponent(kEquipmentComponent_Name))->GetAttributes();
        worn = (f64)equipment->unknown04 <= 0.1;
    }
    // where the texts go: over the swing, in front of the player.
    blVec2 position;
    if (!scene->IsSubRendered(0)) {
        position = scene->GetFinalPosition();
        position.x = position.x + scene->GetRealWidth() / 2.0f;
        position.y = position.y + scene->GetHeight();
    } else {
        position = scene->GetPosition();
        position.x = position.x - scene->GetWidth() / 2.0f;
        position.y = position.y - scene->GetHeight() / 4.0f;
    }
    position.y = position.y + 90.0f;
    position.x = position.x + (scene->IsFlippedX() ? 400.0f : -400.0f);
    blVec2 shadow = {position.x + 2.0f, position.y - 2.0f};
    // the attack's min and max damage are floats in the attack table.
    f32 minDamage;
    f32 maxDamage;
    BlMemCpy(&minDamage, &m_currentAttack.minDamage, 4);
    BlMemCpy(&maxDamage, &m_currentAttack.maxDamage, 4);
    f32 roll = BlRandom_NextFloat(minDamage, maxDamage);
    u32 damage = (u32)(roll * (f32)(u32)(GetAttributeValue(kAttributeAttack) + weaponDamage));
    u32 bonus = 0;
    if (worn == 0) {
        if (m_attackFlags & kAttackExtraDamage) {
            bonus = (u32)((f32)damage * BlRandom_NextFloat(0.5f, 0.8f));
            BlStrPrintf(__FILE__, __LINE__, text, sizeof(text),
                blSingleton<blStringManager>::Instance()->GetLocalizedString("(%u Bonus)", 0x81), bonus);
            L_AttackText(text, position, shadow, 0xffffffff);
        } else if (m_attackFlags & kAttackStagger) {
            BlStrPrintf(__FILE__, __LINE__, text, sizeof(text),
                blSingleton<blStringManager>::Instance()->GetLocalizedString("DAZE!", 0x81));
            L_AttackText(text, position, shadow, BlColour_FromHexString("3A6660"));
            damage = (u32)((f64)damage * 1.25);
            m_pTarget->Stagger();
        } else if (m_attackFlags & kAttackTriple) {
            BlStrPrintf(__FILE__, __LINE__, text, sizeof(text),
                blSingleton<blStringManager>::Instance()->GetLocalizedString("TRIPLE", 0x81));
            L_AttackText(text, position, shadow, BlColour_FromHexString("3A6660"));
            damage = (u32)((f64)damage * 0.65);
        } else if (m_attackFlags & kAttackDouble) {
            BlStrPrintf(__FILE__, __LINE__, text, sizeof(text),
                blSingleton<blStringManager>::Instance()->GetLocalizedString("DOUBLE", 0x81));
            L_AttackText(text, position, shadow, BlColour_FromHexString("3A6660"));
            damage = (u32)((f64)damage * 0.75);
        }
    } else {
        // a worn weapon hits for half.
        damage = damage >> 1;
        BlStrPrintf(__FILE__, __LINE__, text, sizeof(text),
            blSingleton<blStringManager>::Instance()->GetLocalizedString("(-50%%)", 0x81));
        L_AttackText(text, position, shadow, 0xff0000ff);
    }
    f32 critical = BlRandom_NextFloat(0.0f, 1.0f);
    int criticalHit = 0;
    f32 chance = BlMin((f32)GetAttributeValue(kAttributeAttack) * 0.005f +
            (f32)GetAttributeValue(kAttributeStatAttack) * 0.25f, 0.4f);
    if (worn == 0 && ((m_attackFlags & kAttackCritical) != 0 || critical < chance)) {
        damage = (u32)((f32)damage * BlRandom_NextFloat(1.8f, 2.3f));
        criticalHit = 1;
    }
    damage = damage + bonus;
    if (m_attackFlags & kAttackInstaKill) {
        damage = 9001;
        criticalHit = 0;
        BlStrPrintf(__FILE__, __LINE__, text, sizeof(text),
            blSingleton<blStringManager>::Instance()->GetLocalizedString("INSTAKILL", 0x81));
        L_AttackText(text, position, shadow, BlColour_FromHexString("C31758"));
    }
    if (m_attackFlags & kAttackBreakShield) {
        damage = damage >> 1;
        m_pTarget->BreakShield();
        BlStrPrintf(__FILE__, __LINE__, text, sizeof(text),
            blSingleton<blStringManager>::Instance()->GetLocalizedString("Break Shield", 0x81));
        L_AttackText(text, position, shadow, BlColour_FromHexString("C31758"));
    }
    if (m_attackFlags & kAttackPenetrate) {
        m_pTarget->Penetrate();
        BlStrPrintf(__FILE__, __LINE__, text, sizeof(text),
            blSingleton<blStringManager>::Instance()->GetLocalizedString("Penetrated", 0x81));
        L_AttackText(text, position, shadow, BlColour_FromHexString("C31758"));
    }
    if (m_attackFlags & kAttackStaggerAlt) {
        damage = damage >> 1;
        m_pTarget->Stagger();
        BlStrPrintf(__FILE__, __LINE__, text, sizeof(text),
            blSingleton<blStringManager>::Instance()->GetLocalizedString("Stagger!", 0x81));
        L_AttackText(text, position, shadow, BlColour_FromHexString("C31758"));
    }
    if (m_attackFlags & kAttackReflect) {
        // a counter returns twice the blocked hit.
        damage = m_unknown1AC << 1;
        criticalHit = 0;
    }
    // the first hit of an attack wears the weapon.
    if (worn == 0 && m_pShownWeapon != nullptr && (m_attackFlags & kAttackTriple) == 0 &&
        (m_attackFlags & kAttackDouble) == 0 && (m_attackFlags & kAttackReflect) == 0) {
        EquipmentComponent* equipment =
            static_cast<EquipmentComponent*>(m_pShownWeapon->GetComponent(kEquipmentComponent_Name));
        zamf::SEquipmentComponent* attributes = equipment->GetAttributes();
        attributes->unknown04 = attributes->unknown04 - 1.0f;
        f32 low = (f32)BlFloatFloor((f32)((f64)equipment->GetAttributes()->unknown08 * 0.2));
        if (BlFloatEqu(equipment->GetAttributes()->unknown04, low, 0.1f)) {
            BlStrPrintf(__FILE__, __LINE__, text, sizeof(text),
                blSingleton<blStringManager>::Instance()->GetLocalizedString("Durability Low", 0x81));
            L_WearText(this, text);
            if (blSingleton<EpisodeManager>::Instance()->IsTutorialFlagSet(0x100) == 0) {
                blSingleton<zfCombatController>::Instance()->AddEventCallback(1600, this,
                    &DPlayer::CombatShutDownCallBack, reinterpret_cast<void*>(0x100));
                blSingleton<zfCombatController>::Instance()->RequestShutdown();
            }
        }
        if (equipment->GetAttributes()->unknown04 <= 0.1f) {
            BlStrPrintf(__FILE__, __LINE__, text, sizeof(text),
                blSingleton<blStringManager>::Instance()->GetLocalizedString("Broken", 0x81));
            L_WearText(this, text);
            LogPlayerGoalEvent("Play_Broken", nullptr, (BlFlurryValType)1, nullptr);
            equipment->GetAttributes()->unknown04 = 0.0f;
        }
        RecalculateBonuses();
    }
    u32 weaponType = L_GetWeaponType(m_pShownWeapon);
    u32 sound = 0;
    if (m_currentAttack.unknown18 == BlHash("melee01_1")) {
        if (BlRandom_NextBool() == 0)
            sound = BlHash("ZAMF_Melee2.wav");
        else
            sound = BlHash("ZAMF_Melee1.wav");
    } else if (m_currentAttack.unknown18 == BlHash("handgun_1")) {
        sound = BlHash("ZAMF_PistolFire.wav");
    } else if (m_currentAttack.unknown18 == BlHash("machine_1")) {
        sound = BlHash("ZAMF_RifleFire.wav");
    } else if (m_currentAttack.unknown18 == BlHash("shotgun_1")) {
        sound = BlHash("ZAMF_ShotgunFire.wav");
    } else if (m_currentAttack.unknown18 == BlHash("chainsaw_1") && m_pShownWeapon != nullptr &&
               (weaponType == 0 || m_currentAttack.ammoCost == 0)) {
        sound = BlHash("ZAMF_StabAttack.wav");
    }
    if (sound != 0)
        blSingleton<blSoundManager>::Instance()->Play(sound, 0, 0);
    target->TakeHit(damage, L_GetDamageType(m_pShownWeapon), criticalHit, 1.0f);
    if (target->GetAttributeValue(kAttributeHealth) <= 0 && m_attackFlags != 0) {
        blSingleton<AchievementManager>::Instance()->RaiseFlag(BlHash("execute_quicktime"));
        blSingleton<AchievementManager>::Instance()->SetGCAchievementProgress("ZAMF_SPOON", 1.0f);
        BlSessionM_LogAction("ZAMF_SPOON");
    }
    m_unknown1E4 = 0;
}

// 00183250
void DPlayer::RepeatAttack(blEvent* event)
{
    m_unknown1A4 = 0;
    GetSceneObject()->RemoveEventCallback(0x12c, this, &DPlayer::RepeatAttack);
    if (m_pTarget->GetAttributeValue(kAttributeHealth) <= 0) {
        if (m_attackFlags & kAttackDouble)
            blSingleton<zfCombatController>::Instance()->OnPlayerAttackEnd(nullptr);
        else if (m_attackFlags & kAttackReflect)
            blSingleton<zfCombatController>::Instance()->OnZombieAttackEnd(nullptr);
        else
            blSingleton<zfCombatController>::Instance()->Deactivate();
        m_attackFlags = 0;
        return;
    }
    // the second hit of a double attack, or the reflected one.
    Attack(m_pTarget);
    if (m_attackFlags & kAttackReflect) {
        m_pTarget->ChooseIdleAnimation();
        m_pTarget->GetSceneObject()->AddEventCallback(0x12c, m_pTarget->As<CharacterBase>(nullptr),
            &CharacterBase::IdleAnimationCompleteCallback, nullptr);
        m_pTarget->Stagger();
    }
    m_attackFlags = 0;
}

// 001833d0
void DPlayer::CheckForQAFrame(blEvent* event)
{
    blSceneObject* scene = GetSceneObject();
    blAnimationEvent* animation = static_cast<blAnimationEvent*>(event);
    if (m_attack < 9 || m_attack > 0x1ff) {
        // the quick time starts at 80% of the attack animation.
        if (animation->m_frame < animation->m_frameCount - 1 &&
            !((f32)animation->m_frame > (f32)animation->m_frameCount * 0.8f))
            return;
        blSingleton<zfCombatController>::Instance()->StartQuickTime();
        scene->RemoveEventCallback(0x12f, this, &DPlayer::CheckForQAFrame);
    } else if (m_pTarget->ShouldStartQTE()) {
        blSingleton<zfCombatController>::Instance()->StartQuickTime();
        scene->RemoveEventCallback(0x12f, this, &DPlayer::CheckForQAFrame);
    }
}

// 001834e4
void DPlayer::ActivateQuickTime()
{
    switch (m_attack) {
    case 0x1:
        ExtraDamage(m_pTarget);
        break;
    case 0x2:
        DoubleAttack(m_pTarget);
        break;
    case 0x4:
        InstaKill(m_pTarget);
        break;
    case 0x8:
        CriticalAttack(m_pTarget);
        break;
    case 0x10:
        Stagger(m_pTarget);
        break;
    case 0x20:
        TripleHit(m_pTarget);
        break;
    case 0x40:
        Dodge(m_pTarget);
        break;
    case 0x80:
        Block(m_pTarget);
        break;
    case 0x100:
        Reflect(m_pTarget);
        break;
    case 0x200:
        BreakShield(m_pTarget);
        break;
    case 0x400:
        Penetrate(m_pTarget);
        break;
    case 0x800:
        // the alternative stagger staggers like the plain one.
        Stagger(m_pTarget);
        break;
    }
}

// 00183640
void DPlayer::DoubleAttack(ICharacter* target)
{
    m_attackFlags |= kAttackDouble;
}

// 00183660
void DPlayer::ExtraDamage(ICharacter* target)
{
    m_attackFlags |= kAttackExtraDamage;
}

// 00183680
void DPlayer::InstaKill(ICharacter* target)
{
    m_attackFlags |= kAttackInstaKill;
}

// 001836a0
void DPlayer::CriticalAttack(ICharacter* target)
{
    m_attackFlags |= kAttackCritical;
}

// 001836c0
void DPlayer::Stagger(ICharacter* target)
{
    m_attackFlags |= kAttackStagger;
}

// 001836e0
void DPlayer::TripleHit(ICharacter* target)
{
    m_attackFlags |= kAttackTripleHit;
}

// 00183700
void DPlayer::TripleAttack(blEvent* event)
{
    GetSceneObject()->RemoveEventCallback(0x12c, this, &DPlayer::TripleAttack);
    m_attackFlags |= kAttackTriple;
}

// 00183760
void DPlayer::Reflect(ICharacter* target)
{
    m_attackFlags |= kAttackReflect;
    blSceneObject* scene = GetSceneObject();
    blSceneObject* attacker = target->As<CharacterBase>(nullptr)->GetSceneObject();
    scene->ClearAnimationQueue();
    // the boss's big swipe needs the big dodge.
    bool big = BlHash(attacker->GetResourceName()) == BlHash("bosszombie.bl2d") &&
        attacker->IsAnimState((blSceneObject::EBl2DAnim_State)0, BlHash("bigswipe_1")) != 0;
    if (big)
        scene->QueueAnimation(BlHash("bigdodge"), 0, 1, blSceneObject::kBl2DAnimState0, 0xffffffff);
    else
        scene->QueueAnimation(BlHash("dodge"), 0, 1, blSceneObject::kBl2DAnimState0, 0xffffffff);
    m_unknown1AC = 0;
    target->As<CharacterBase>(nullptr)->GetSceneObject()->RemoveEventCallback(0x12e,
        blSingleton<zfCombatController>::Instance(), &zfCombatController::OnZombieAttackEnd);
    scene->AddEventCallback(0x12c, this, &DPlayer::RepeatAttack, nullptr);
}

// 001838e4
void DPlayer::Dodge(ICharacter* target)
{
    m_attackFlags |= kAttackDodge;
    blSceneObject* scene = GetSceneObject();
    blSceneObject* attacker = target->As<CharacterBase>(nullptr)->GetSceneObject();
    scene->ClearAnimationQueue();
    // the boss's big swipe needs the big dodge.
    bool big = BlHash(attacker->GetResourceName()) == BlHash("bosszombie.bl2d") &&
        attacker->IsAnimState((blSceneObject::EBl2DAnim_State)0, BlHash("bigswipe_1")) != 0;
    if (big)
        scene->QueueAnimation(BlHash("bigdodge"), 0, 1, blSceneObject::kBl2DAnimState0, 0xffffffff);
    else
        scene->QueueAnimation(BlHash("dodge"), 0, 1, blSceneObject::kBl2DAnimState0, 0xffffffff);
}

// 001839e0
void DPlayer::Block(ICharacter* target)
{
    m_attackFlags |= kAttackBlock;
    blSceneObject* scene = GetSceneObject();
    blSceneObject* attacker = target->As<CharacterBase>(nullptr)->GetSceneObject();
    scene->ClearAnimationQueue();
    // the boss's big swipe needs the big dodge.
    bool big = BlHash(attacker->GetResourceName()) == BlHash("bosszombie.bl2d") &&
        attacker->IsAnimState((blSceneObject::EBl2DAnim_State)0, BlHash("bigswipe_1")) != 0;
    if (big)
        scene->QueueAnimation(BlHash("bigdodge"), 0, 1, blSceneObject::kBl2DAnimState0, 0xffffffff);
    else
        scene->QueueAnimation(BlHash("dodge"), 0, 1, blSceneObject::kBl2DAnimState0, 0xffffffff);
}

// 00183adc
void DPlayer::BreakShield(ICharacter* target)
{
    m_attackFlags |= kAttackBreakShield;
}

// 00183b00
void DPlayer::Penetrate(ICharacter* target)
{
    m_attackFlags |= kAttackPenetrate;
}

// 00183b24
void DPlayer::StaggerAlt(ICharacter* target)
{
    m_attackFlags |= kAttackStaggerAlt;
}

// 00183b48
int DPlayer::CheckRange(blSceneObject* target, int face)
{
    blSceneObject* scene = GetSceneObject();
    blVec2 own = scene->GetWorldPos(1);
    blVec2 other = target->GetWorldPos(1);
    f32 distance;
    if (own.x > other.x)
        distance = own.x - other.x;
    else
        distance = other.x - own.x;
    // steps of 244 past the first.
    u32 steps = BlFloatRound((distance - 244.0f - 0.5f) / 244.0f);
    if (face != 0) {
        int direction = own.x < other.x ? 1 : -1;
        if ((direction == 1 && !scene->IsFlippedX()) || (direction == -1 && scene->IsFlippedX()))
            scene->FlipX();
    }
    return steps;
}

// 00183c68
int DPlayer::RunToTarget(blSceneObject* target)
{
    blSingleton<zfCombatController>::Instance()->HideBubble();
    blSceneObject* scene = GetSceneObject();
    if (target == scene)
        return 0;
    blVec2 own = scene->GetWorldPos(1);
    blVec2 other = target->GetWorldPos(1);
    f32 distance;
    if (own.x > other.x)
        distance = own.x - other.x;
    else
        distance = other.x - own.x;
    int steps = BlFloatRound((distance - 244.0f - 0.5f) / 244.0f);
    int direction = own.x < other.x ? 1 : -1;
    if ((direction == 1 && !scene->IsFlippedX()) || (direction == -1 && scene->IsFlippedX()))
        scene->FlipX();
    if (steps <= 0)
        return 0;
    {
        // past two steps the player jumps ahead and runs the last two.
        if (steps > 2) {
            int skip = steps - 2;
            steps = 2;
            blVec2 position = scene->blGameObject::GetPosition();
            position.x = position.x + (f32)(direction * skip * 244);
            scene->SetPosition(position.x, position.y);
        }
        f32 energy = (f32)(u32)GetAttributeValue(kAttributeEnergy) / (f32)(u32)GetAttributeValue(kAttributeMaxEnergy);
        u32 maxHealth = GetAttributeValue(kAttributeMaxHealth);
        u32 health = GetAttributeValue(kAttributeHealth);
        if (energy >= 0.25f && (f32)health / (f32)maxHealth >= 0.25f) {
            scene->QueueAnimation(kPlayer_StartRunAnimation, (f32)(direction * 122), 1, blSceneObject::kBl2DAnimState0,
                0xffffffff);
            scene->QueueAnimation(kPlayer_LoopRunAnimation, (f32)(direction * 244), steps - 1,
                blSceneObject::kBl2DAnimState0, 0xffffffff);
            scene->QueueAnimation(kPlayer_EndRunAnimation, (f32)(direction * 122), 1, blSceneObject::kBl2DAnimState0,
                0xffffffff);
        } else {
            scene->QueueAnimation(kPlayer_StartTiredRunAnimation, (f32)(direction * 122), 1,
                blSceneObject::kBl2DAnimState0, 0xffffffff);
            scene->QueueAnimation(kPlayer_LoopTiredRunAnimation, (f32)(direction * 244), steps - 1,
                blSceneObject::kBl2DAnimState0, 0xffffffff);
            scene->QueueAnimation(kPlayer_EndTiredRunAnimation, (f32)(direction * 122), 1,
                blSceneObject::kBl2DAnimState0, 0xffffffff);
        }
    }
    return 1;
}

// 00183fd8
void DPlayer::UpdateWeaponText()
{
}

// hides a weapon slot's sprite and offhand sprite on the player.
static void L_HideWeaponSlot(blSceneObject* scene, blLevelObject* item)
{
    u32 sprite = static_cast<EquipmentComponent*>(item->GetComponent(kEquipmentComponent_Name))->GetAttributes()->unknown00;
    zamf::SWeaponsComponent* weapon =
        static_cast<WeaponComponent*>(item->GetComponent(kWeaponComponent_Name))->GetAttributes();
    if (weapon->unknown10 != 0) {
        blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(scene, weapon->unknown10, nullptr);
        scene->HideBl2DSprite(weapon->unknown10);
    }
    scene->HideBl2DSprite(sprite);
    blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(scene, sprite, nullptr);
}

// 00183fe0
void DPlayer::ShowWeapon(EPlayerEquip_Type slot)
{
    char name[0x100];
    blSceneObject* scene = GetSceneObject();
    if (m_weaponSlots[0] != nullptr)
        L_HideWeaponSlot(scene, m_weaponSlots[0]);
    if (m_weaponSlots[1] != nullptr)
        L_HideWeaponSlot(scene, m_weaponSlots[1]);
    if (m_weaponSlots[slot] != nullptr) {
        zamf::SEquipmentComponent* equipment =
            static_cast<EquipmentComponent*>(m_weaponSlots[slot]->GetComponent(kEquipmentComponent_Name))
                ->GetAttributes();
        zamf::SWeaponsComponent* weapon =
            static_cast<WeaponComponent*>(m_weaponSlots[slot]->GetComponent(kWeaponComponent_Name))->GetAttributes();
        if (weapon->unknown10 != 0) {
            // the offhand half is its own bl2d, "<weapon>02".
            BlStrCpy(name, m_weaponSlots[slot]->GetSceneObject()->GetBl2DInfo()->name, 0x100);
            L_GenerateOffhandString(name);
            blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(GetSceneObject(), weapon->unknown10,
                nullptr);
            for (u32 i = 0; i < 2; i++) {
                if (slot != i)
                    continue;
                if (m_offhandWeapons[i] != nullptr) {
                    blSingleton<blObjectManager>::Instance()->PrepareToDelete(m_offhandWeapons[i]);
                    m_offhandWeapons[i] = nullptr;
                }
                m_offhandWeapons[i] = blSceneObject::CreateAsBl2D(name, kZAMF_DefaultMaterial, kZAMF_SceneAtlas, 0);
                m_offhandWeapons[i]->EnableAutomaticReload();
                m_offhandWeapons[i]->SetPersistent(1);
                m_offhandWeapons[i]->SetVisible(1);
                m_offhandWeapons[i]->ColourBl2DSprite(BlHash("cm"), equipment->colour);
                m_offhandWeapons[i]->SetAnimState((blSceneObject::EBl2DAnim_State)1, BlHash("idle"), 0);
                blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(GetSceneObject(),
                    weapon->unknown10, m_offhandWeapons[i]);
                GetSceneObject()->ShowBl2DSprite(weapon->unknown10, 0);
            }
        }
        scene->ShowBl2DSprite(equipment->unknown00, 0);
        if (blSingleton<blRenderManager>::Instance()->GetBl2DSpriteSceneObject(scene->GetUniqueID(),
                equipment->unknown00) != m_weaponSlots[slot]->GetSceneObject())
            blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(scene, equipment->unknown00,
                m_weaponSlots[slot]->GetSceneObject());
    }
    m_pShownWeapon = m_weaponSlots[slot];
}

// 001845e0
int DPlayer::ReloadWeapon(blLevelObject* weapon)
{
    if (m_weaponSlots[0] == weapon)
        return ReloadWeapon((EPlayerEquip_Type)0);
    if (m_weaponSlots[1] == weapon)
        return ReloadWeapon((EPlayerEquip_Type)1);
    return 0;
}

// 0018464c
int DPlayer::ReloadWeapon(EPlayerEquip_Type slot)
{
    zamf::SWeaponsComponent* weapon =
        static_cast<WeaponComponent*>(m_weaponSlots[slot]->GetComponent(kWeaponComponent_Name))->GetAttributes();
    u32 ammoType = weapon->unknown08;
    u32 clip = weapon->unknown0C;
    Inventory::SInventoryItem* data = m_pInventory->GetItemData(m_weaponSlots[slot]);
    int missing = clip - data->ammo;
    blSceneObject* scene = GetSceneObject();
    if (clip == data->ammo)
        return 0;
    ShowWeapon(slot);
    // ammo items of the weapon's type, last first, fill the clip.
    for (int i = (int)m_pInventory->NumItems() - 1; i >= 0 && data->ammo != clip; i--) {
        blLevelObject* item = m_pInventory->GetItemAtIndex(i);
        if (item->HasComponent(kItemComponent_Name) == 0)
            continue;
        zamf::SItemComponent* ammo = static_cast<ItemComponent*>(item->GetComponent(kItemComponent_Name))->GetAttributes();
        if (ammo->unknown00 != ammoType || data->ammo >= clip)
            continue;
        u32 count = m_pInventory->GetItemData(item)->count;
        for (u32 j = 0; j < count; j++) {
            data->ammo += ammo->unknown04;
            m_pInventory->RemoveItem(item, 1);
            if (clip <= data->ammo) {
                data->ammo = clip;
                break;
            }
        }
    }
    if (missing > 0 && missing == (int)(clip - data->ammo))
        return 0;
    scene->QueueAnimation(BlHash("reload"), 0, 1, blSceneObject::kBl2DAnimState0, 0xffffffff);
    blSingleton<blSoundManager>::Instance()->Play(BlHash("ZAMF_Reload.wav"), 0, 0);
    m_unknown1E4 = 1;
    UpdateWeaponText();
    return 1;
}

// 001848b8
void DPlayer::ClearCombat()
{
    m_unknown1E4 = 0;
    m_unknown1A4 = 0;
    m_attack = 0x1000;
    m_attackFlags = 0;
    blSceneObject* scene = GetSceneObject();
    scene->RemoveEventCallback(0x12c, blSingleton<zfCombatController>::Instance(),
        &zfCombatController::OnPlayerAttackEnd);
    scene->RemoveEventCallback(0x12c, this, &DPlayer::RepeatAttack);
}

// 00184960
int DPlayer::PrepareAttack(ICharacter* target, zamf::SAttackType attack, EPlayerEquip_Type equip)
{
    blStringManager* strings = blSingleton<blStringManager>::Instance();
    // the energy and ammo options open the store instead of attacking.
    if (attack.id == s_actionEnergy) {
        LogPlayerGoalEvent("Attack_GetMoreEnergy", nullptr, (BlFlurryValType)1, nullptr);
        blSingleton<zfCombatController>::Instance()->GotoIAP();
        return 0;
    }
    if (attack.id == s_actionAmmo) {
        LogPlayerGoalEvent("Attack_GetMoreAmmo", nullptr, (BlFlurryValType)1, nullptr);
        blSingleton<InventoryState>::Instance()->SetTargetTab(2);
        blSingleton<zfCombatController>::Instance()->GotoPremium();
        return 0;
    }
    if (m_pSaveData->unknownD0 == 0)
        m_pSaveData->unknownD0 = 1;
    blSceneObject* scene = GetSceneObject();
    blSceneObject* other = target->As<CharacterBase>(nullptr)->GetSceneObject();
    int direction = scene->GetWorldPos(0).x < other->GetWorldPos(0).x ? 1 : -1;
    if ((u32)CheckRange(other, 0) < 3 &&
        ((direction == 1 && !scene->IsFlippedX()) || (direction == -1 && scene->IsFlippedX())))
        scene->FlipX();
    m_unknown1A4 = 0;
    ShowWeapon(equip);
    EnemyHud* hud = static_cast<EnemyHud*>(blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_EnemyHud));
    if (hud != nullptr)
        hud->RefreshClone();
    int worn = 0;
    if (m_pShownWeapon != nullptr) {
        zamf::SEquipmentComponent* equipment =
            static_cast<EquipmentComponent*>(m_pShownWeapon->GetComponent(kEquipmentComponent_Name))->GetAttributes();
        worn = (f64)equipment->unknown04 <= 0.1;
        blEvent event;
        event.m_pUserData = m_pShownWeapon;
        HandleDamageEquipment(&event);
    }
    if (attack.id == s_actionRepair) {
        // the broken item popup: repair for gold, or take it off.
        blPopup* popup = blSingleton<blPopup>::Instance();
        blPopup::PopUpInformation info;
        BlStrCpy(info.title, strings->GetString(BlHash("item_broken_title")), 0x80);
        BlStrCpy(info.text, strings->GetString(BlHash("item_broken_body")), 0x204);
        BlStrCpy(info.option2Text, strings->GetString(BlHash("item_broken_button")), 0x20);
        BlStrCpy(info.option1Text, strings->GetString(BlHash("item_broken_cancel")), 0x20);
        info.currency1 = BlHash("gold");
        info.cost1 = 2;
        info.currency2 = BlHash("gold");
        info.cost2 = 0;
        blPopup::SetCloseCallback(&info, blSingleton<zfCombatController>::Instance(),
            &zfCombatController::OnFailedPopup, nullptr);
        blPopup::SetOption1Callback(&info, this, &DPlayer::UnEquipCallback,
            reinterpret_cast<void*>((uintptr_t)equip));
        blPopup::SetOption2Callback(&info, this, &DPlayer::TryRepairPurchase, nullptr);
        popup->ShowPopup((blPopup::EPopUpType)3, &info);
        blSingleton<zfCombatController>::Instance()->Broken();
        return 1;
    }
    // a reload takes the turn without attacking.
    if (attack.id == s_actionReload) {
        int reloaded = ReloadWeapon(equip);
        if (reloaded != 0)
            GetSceneObject()->AddEventCallback(0x12c, blSingleton<zfCombatController>::Instance(),
                &zfCombatController::OnPlayerAttackEnd, nullptr);
        return reloaded;
    }
    m_unknown1E4 = 1;
    m_currentAttack = attack;
    m_unknown1A4 = 0;
    m_attackFlags = 0;
    // luck gives a quick time on the player's attack too (not with a worn item).
    f32 roll = BlRandom_NextFloat(0.0f, 1.0f);
    f32 chance = BlMin((f32)GetAttributeValue(kAttributeLuck) * 0.005f, 0.3f);
    if (worn == 0 && roll < chance && GetAttributeValue(kAttributeLevel) > 2) {
        if (chance - roll <= (f32)m_pSaveData->unknown2FAC4[kAttributeLuck] * 0.01f) {
            EnemyHud* enemyHud = static_cast<EnemyHud*>(blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_EnemyHud));
            if (enemyHud != nullptr)
                enemyHud->SetLuckyQTE();
        }
        u32 action;
        int chosen = 0;
        while (chosen == 0) {
            m_pQuickAction = blSingleton<zfCombatController>::Instance()->ChooseQuickTime(&action, 1);
            if (m_pQuickAction != nullptr)
                chosen = 1;
        }
        m_attack = action;
        m_unknown1A4 = 1;
    }
    // ranges 2 and 5 run to the target first; 1, 3 and 4 attack from here.
    if (m_currentAttack.range < 6 && ((1u << m_currentAttack.range) & 0x24) != 0) {
        if (RunToTarget(other) == 0)
            Attack(target);
        else
            GetSceneObject()->AddEventCallback(0x12e, this, &DPlayer::OnReadyToAttack, target);
    } else if (m_currentAttack.range < 6 && ((1u << m_currentAttack.range) & 0x1a) != 0) {
        Attack(target);
    } else {
        m_unknown1E4 = 0;
    }
    return m_unknown1E4;
}

// 001851e8
void DPlayer::ChooseIdleAnimation()
{
    CharacterWrapper::ChooseIdleAnimation();
    u32 maxEnergy = GetAttributeValue(kAttributeMaxEnergy);
    u32 energy = GetAttributeValue(kAttributeEnergy);
    u32 maxHealth = GetAttributeValue(kAttributeMaxHealth);
    u32 health = GetAttributeValue(kAttributeHealth);
    // under a quarter of energy or health looks tired.
    if ((f32)energy / (f32)maxEnergy < 0.25f || (f32)health / (f32)maxHealth < 0.25f)
        GetSceneObject()->SetAnimState((blSceneObject::EBl2DAnim_State)1, BlHash("tired"), 1);
}

// 001852e0
void DPlayer::OnReadyToAttack(blEvent* event)
{
    blSceneObject* scene = GetSceneObject();
    ICharacter* target = (ICharacter*)event->m_pUserData;
    scene->RemoveEventCallback(0x12e, this, &DPlayer::OnReadyToAttack);
    Attack(target);
}

// 00185344
void DPlayer::React(u32 type, int value, u32 data)
{
    blSceneObject* scene = GetSceneObject();
    f32 roll = BlRandom_NextFloat(0.0f, 1.0f);
    m_unknown1A4 = 0;
    // luck gives a quick time on the zombie's attack (past level 2, 30% at most).
    f32 chance = BlMin((f32)GetAttributeValue(kAttributeLuck) * 0.005f, 0.3f);
    if (roll < chance && blSingleton<zfCombatController>::Instance()->IsActive() != 0 &&
        GetAttributeValue(kAttributeLevel) > 2) {
        if (chance - roll <= (f32)m_pSaveData->unknown2FAC4[kAttributeLuck] * 0.01f) {
            EnemyHud* hud = static_cast<EnemyHud*>(blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_EnemyHud));
            if (hud != nullptr)
                hud->SetLuckyQTE();
        }
        u32 action;
        int chosen = 0;
        while (chosen == 0) {
            m_pQuickAction = blSingleton<zfCombatController>::Instance()->ChooseQuickTime(&action, 0x40);
            if (m_pQuickAction != nullptr)
                chosen = 1;
        }
        m_attack = action;
        m_unknown1A4 = 1;
    }
    scene->HideBl2DSprite(BlHash("bite"));
    scene->HideBl2DSprite(BlHash("swipe"));
    scene->HideBl2DSprite(BlHash("fists"));
    scene->HideBl2DSprite(BlHash("melee"));
    scene->HideBl2DSprite(BlHash("critical"));
    scene->HideBl2DSprite(BlHash("grenade"));
    scene->HideBl2DSprite(BlHash("handgun"));
    scene->HideBl2DSprite(BlHash("shotgun"));
    scene->HideBl2DSprite(BlHash("crossbow"));
    scene->HideBl2DSprite(BlHash("machinegun"));
    scene->HideBl2DSprite(BlHash("flamethrower"));
    scene->HideBl2DSprite(BlHash("electric"));
    scene->HideBl2DSprite(BlHash("chainsaw"));
    // the zombie's attack shows the matching hit sprite on the player.
    u32 animation = type;
    if (BlHash("bite_1") == animation || BlHash("bigbite_1") == animation)
        scene->ShowBl2DSprite(BlHash("bite"), 0);
    else if (BlHash("swipe_1") == animation || BlHash("bigswipe_1") == animation ||
             BlHash("critical_attack_1") == animation)
        scene->ShowBl2DSprite(BlHash("swipe"), 0);
    else if (BlHash("fists_1") == animation)
        scene->ShowBl2DSprite(BlHash("fists"), 0);
    else if (BlHash("melee01_1") == animation)
        scene->ShowBl2DSprite(BlHash("melee"), 0);
    else if (BlHash("crossbow_1") == animation)
        scene->ShowBl2DSprite(BlHash("crossbow"), 0);
    else if (BlHash("grenade_1") == animation)
        scene->ShowBl2DSprite(BlHash("grenade"), 0);
    else if (BlHash("handgun_1") == animation)
        scene->ShowBl2DSprite(BlHash("handgun"), 0);
    else if (BlHash("machine_1") == animation)
        scene->ShowBl2DSprite(BlHash("machinegun"), 0);
    else if (BlHash("shotgun_1") == animation)
        scene->ShowBl2DSprite(BlHash("shotgun"), 0);
    else if (BlHash("chainsaw_1") == animation)
        scene->ShowBl2DSprite(BlHash("chainsaw"), 0);
    else if (BlHash("flamethrower_1") == animation)
        scene->ShowBl2DSprite(BlHash("flamethrower"), 0);
    if (scene->HasAnim(animation) == 0)
        scene->QueueAnimation(BlHash("bite_1"), 0, 1, blSceneObject::kBl2DAnimState0, 0xffffffff);
    else
        scene->QueueAnimation(animation, 0, 1, blSceneObject::kBl2DAnimState0, 0xffffffff);
    if (m_unknown1A4 != 0)
        GetSceneObject()->AddEventCallback(0x12f, this, &DPlayer::CheckForQAFrame, nullptr);
}

// a grey haloed text over the player (dodge, counter, blocked).
static void L_HitText(blSceneObject* scene, const char* text, f32 xOffset)
{
    blVec2 position;
    if (!scene->IsSubRendered(0)) {
        position = scene->GetFinalPosition();
        position.y = position.y + scene->GetHeight();
    } else {
        position = scene->GetPosition();
        position.x = position.x - scene->GetWidth() / 2.0f;
        position.y = position.y - scene->GetHeight() / 4.0f;
    }
    position.y = position.y + 70.0f;
    position.x = position.x + xOffset;
    blSingleton<blEffectManager>::Instance()->AddTextHalo(text, position, 0xff000000);
    position.x = position.x - 2.0f;
    position.y = position.y + 2.0f;
    blSingleton<blEffectManager>::Instance()->AddTextHalo(text, position, BlColour_FromHexString("A9A9A9"));
}

// 001859ec
void DPlayer::TakeHit(u32 hitDamage, u32 type, int hitCritical, f32 scale)
{
    char text[0x20];
    u32 damage = hitDamage;
    int critical = hitCritical;
    blSceneObject* scene = GetSceneObject();
    blSingleton<EpisodeManager>::Instance()->ForceSave();
    if (m_pSaveData->unknownD0 == 0)
        return;
    if (m_attackFlags & kAttackDodge) {
        damage = 0;
        critical = 0;
        BlStrPrintf(__FILE__, __LINE__, text, sizeof(text),
            blSingleton<blStringManager>::Instance()->GetLocalizedString("DODGE!", 0x81));
        L_HitText(scene, text, 100.0f);
    } else {
        if ((m_attackFlags & kAttackReflect) && blSingleton<zfCombatController>::Instance()->IsActive() != 0) {
            BlStrPrintf(__FILE__, __LINE__, text, sizeof(text),
                blSingleton<blStringManager>::Instance()->GetLocalizedString("COUNTER!", 0x81));
            L_HitText(scene, text, 100.0f);
            m_unknown1AC = damage;
        }
        if (m_attackFlags & kAttackBlock) {
            damage = damage >> 1;
            BlStrPrintf(__FILE__, __LINE__, text, sizeof(text),
                blSingleton<blStringManager>::Instance()->GetLocalizedString("(%u BLOCKED)", 0x81), damage);
            L_HitText(scene, text, 330.0f);
        }
    }
    if (m_unknown260 != 0) {
        damage = m_unknown264;
        critical = 0;
    }
    if (damage == 0)
        return;
    CharacterWrapper::TakeHit(damage, type, critical, scale);
    // a hit wears one equipment item, picked at random when both are on.
    blLevelObject* worn = nullptr;
    if (m_weaponSlots[2] != nullptr && m_weaponSlots[3] != nullptr) {
        if (BlRandom_NextFloat(0.0f, 1.0f) < 0.5f)
            worn = m_weaponSlots[2];
        else
            worn = m_weaponSlots[3];
    } else if (m_weaponSlots[2] != nullptr) {
        worn = m_weaponSlots[2];
    } else if (m_weaponSlots[3] != nullptr) {
        worn = m_weaponSlots[3];
    }
    if (m_unknown260 == 0)
        ModifyAttribute(kAttributeHealth, -(int)damage, 0);
    u32 health = GetAttributeValue(kAttributeHealth);
    u32 maxHealth = GetAttributeValue(kAttributeMaxHealth);
    if (health == 0) {
        PlayerEvent event(0x1450, this, scene);
        RaiseEvent(&event);
        Die();
    } else if ((f32)health / (f32)maxHealth < 0.25f) {
        PlayerEvent event(0x1454, this, scene);
        RaiseEvent(&event);
        // the first time health runs low, combat ends for the health tutorial.
        if (blSingleton<EpisodeManager>::Instance()->IsTutorialFlagSet(0x40) == 0) {
            blSingleton<zfCombatController>::Instance()->AddEventCallback(1600, this,
                &DPlayer::CombatShutDownCallBack, reinterpret_cast<void*>(0x40));
            blSingleton<zfCombatController>::Instance()->RequestShutdown();
        }
    } else {
        PlayerEvent event(0x1455, this, scene);
        RaiseEvent(&event);
    }
    if (health != 0) {
        u32 sound = BlHash("ZAMF_MaleHurt.wav");
        if (((u32*)As<CharacterBase>(nullptr)->GetCustomiztions())[1] == 2)
            sound = BlHash("ZAMF_GirlHurt.wav");
        blSingleton<blSoundManager>::Instance()->Play(sound, 0, 0);
    }
    if (worn != nullptr) {
        EquipmentComponent* equipment = static_cast<EquipmentComponent*>(worn->GetComponent(kEquipmentComponent_Name));
        equipment->GetAttributes()->unknown04 = equipment->GetAttributes()->unknown04 - 1.0f;
        if (equipment->GetAttributes()->unknown04 <= 0.0f)
            equipment->GetAttributes()->unknown04 = 0.0f;
    }
    RecalculateBonuses();
    m_attackFlags = 0;
    m_unknown260 = 0;
}

// 00186348
void DPlayer::Revive()
{
    blSceneObject* scene = GetSceneObject();
    m_pSaveData->unknownD0 = 1;
    scene->SetTouchable(1);
    blSingleton<EpisodeManager>::Instance()->OnPlayerDeathRevive(0);
}

// 00186384
int DPlayer::IsEquipped(blLevelObject* object)
{
    if (m_weaponSlots[0] == object || m_weaponSlots[1] == object || m_weaponSlots[2] == object ||
        m_weaponSlots[3] == object)
        return 1;
    return 0;
}

// 001863f8
int DPlayer::IsAlive()
{
    return CharacterWrapper::IsAlive();
}

// 00186410
void DPlayer::Die()
{
    blSoundManager* sounds = blSingleton<blSoundManager>::Instance();
    blSceneObject* scene = GetSceneObject();
    m_pSaveData->unknownD0 = 0;
    scene->RemoveAllEventCallbacks();
    scene->SetTouchable(0);
    scene->QueueAnimation(BlHash("DEATH"), 0, 1, (blSceneObject::EBl2DAnim_State)3, 0xffffffff);
    scene->AddEventCallback(0x12e, this, &DPlayer::HandleDiedCallback, nullptr);
    scene->AddEventCallback(0x12d, this, &DPlayer::OnPlayerExpression, m_pExpressionIcon);
    blSingleton<zfCombatController>::Instance()->RequestShutdown();
    sounds->Play(BlHash("ZAMF_DeathSting.mp3"), 0, 0);
    // the customization's second word is the gender.
    u32 gender = ((u32*)As<CharacterBase>(nullptr)->GetCustomiztions())[1];
    if (gender == 1)
        sounds->Play(BlHash("ZAMF_MaleDeath.wav"), 0, 0);
    else if (((u32*)As<CharacterBase>(nullptr)->GetCustomiztions())[1] == 2)
        sounds->Play(BlHash("ZAMF_GirlDeath.wav"), 0, 0);
    blSingleton<EpisodeManager>::Instance()->OnPlayerDeathRevive(1);
    blSingleton<LootManager>::Instance()->CollectAll();
}

// 001865b0
void DPlayer::HandleDiedCallback(blEvent* event)
{
    blSceneObject* scene = GetSceneObject();
    scene->RemoveEventCallback(0x12e, this, &DPlayer::HandleDiedCallback);
    if (event != nullptr) {
        PlayerEvent died(0x1452, this, scene);
        RaiseEvent(&died);
    }
}

// 00186624
bool DPlayer::HasWeaponEquipped()
{
    return m_weaponSlots[0] != nullptr || m_weaponSlots[1] != nullptr;
}

// 0018666c
void DPlayer::AdvancePlayerLevel(int dropRewards)
{
    char text[0x20];
    if (m_playerLevel >= m_numLevels)
        return;
    blSceneObject* scene = GetSceneObject();
    zamf::SPlayerLevel& next = (*m_pLevels)[m_playerLevel];
    if (dropRewards != 0) {
        LootManager* loot = blSingleton<LootManager>::Instance();
        LootManager::SLoot* container = loot->CreateLootContainer(scene);
        blSingleton<LootManager>::Instance()->AddReward(container, DPlayer::kPlayerRewardCash, next.values[1], 1,
            scene->GetWorldPos(1).x, 0);
        blSingleton<LootManager>::Instance()->AddReward(container, DPlayer::kPlayerRewardGold, next.values[0], 1,
            scene->GetWorldPos(1).x, 0);
        blSingleton<LootManager>::Instance()->AddReward(container, DPlayer::kPlayerRewardEnergy, next.values[2], 1,
            scene->GetWorldPos(1).x, 0);
    }
    // a level up refills energy (when low) and health.
    if (GetAttributeValue(kAttributeEnergy) < GetAttributeValue(kAttributeMaxEnergy))
        Reward(kPlayerRewardEnergy, GetAttributeValue(kAttributeMaxEnergy), nullptr);
    SetAttribute(kAttributeHealth, GetAttributeValue(kAttributeMaxHealth));
    SetPlayerLevel(m_playerLevel + 1);
    scene->ShowBl2DSprite(BlHash("levelup"), 0);
    scene->TrimAnimationQueue();
    scene->QueueAnimation(BlHash("level_up"), 0, 1, blSceneObject::kBl2DAnimState0, 0xffffffff);
    scene->AddEventCallback(0x12e, this, &DPlayer::OnLevelUpAnimComplete, nullptr);
    AcceptedLevelUpDialog(nullptr);
    BlStrPrintf(__FILE__, __LINE__, text, sizeof(text), "LevelUp[%u]", m_playerLevel);
    LogPlayerGoalEvent(text, nullptr, (BlFlurryValType)1, nullptr);
    blSingleton<EpisodeManager>::Instance()->SetVariable(BlHash("level"), m_playerLevel, 0);
    if (blSingleton<CustomizationManager>::Instance()->MarkCustomizationsNewByLevel(As<CharacterBase>(nullptr),
            m_playerLevel) != 0)
        static_cast<TodoHud*>(blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_TodoHud))
            ->RaiseNotice((TodoHud::Notice_Flag)2);
    if (next.skillPoints != 0) {
        AddSkillPoints(next.skillPoints);
        m_newSkillPoints = 1;
    }
    blSingleton<EpisodeManager>::Instance()->SetVariable(BlHash("player_level"), m_playerLevel, 0);
}

// 001869c8
void DPlayer::SetPlayerLevel(u32 level)
{
    char text[0x20];
    if (m_playerLevel >= m_numLevels)
        return;
    m_playerLevel = level;
    SetAttribute(kAttributeLevel, m_playerLevel);
    if (m_playerLevel < m_numLevels - 1)
        SetAttribute((ECharacterAttribute_Type)9, (*m_pLevels)[m_playerLevel].xp);
    BlStrPrintf(__FILE__, __LINE__, text, sizeof(text), "%s %u!",
        blSingleton<blStringManager>::Instance()->GetLocalizedString("Level", 0x81), m_playerLevel);
    m_pLevelText->SetText(text, 0x20, __FILE__, __LINE__);
    m_pLevelTextShadow->SetText(text, 0x20, __FILE__, __LINE__);
    blSingleton<AchievementManager>::Instance()->SetFlag(BlHash("reach_level"), m_playerLevel);
    blSingleton<AchievementManager>::Instance()->SetGCAchievementProgress("ZAMF_LVL10",
        (f32)blSingleton<AchievementManager>::Instance()->GetFlagCount(BlHash("reach_level")) / 10.0f);
    if (blSingleton<AchievementManager>::Instance()->GetFlagCount(BlHash("reach_level")) != 0 &&
        blSingleton<AchievementManager>::Instance()->GetFlagCount(BlHash("reach_level")) % 3 == 0)
        BlSessionM_LogAction("ZAMF_LVL10");
}

// 00186bfc
void DPlayer::AddXP(int xp)
{
    if (m_playerLevel >= m_numLevels)
        return;
    u32 needed = GetAttributeValue((ECharacterAttribute_Type)9) - GetAttributeValue((ECharacterAttribute_Type)10);
    if ((u32)xp < needed) {
        ModifyAttribute((ECharacterAttribute_Type)10, m_pendingXP + xp, 0);
    } else {
        // the rest waits for the level up dialog.
        m_pendingXP = xp - needed;
        ModifyAttribute((ECharacterAttribute_Type)10, needed, 0);
    }
}

// 00186ca8
void DPlayer::OnLevelUpAnimComplete(blEvent* event)
{
    GetSceneObject()->RemoveEventCallback(0x12e, this, &DPlayer::OnLevelUpAnimComplete);
    blSingleton<zfCombatController>::Instance()->SetLevelUpQueued(0);
    blSingleton<zfChatController>::Instance()->SetLevelUpQueued(0);
    blSingleton<EpisodeManager>::Instance()->SetPremiumMerchantRestockTime(0.0);
    blSingleton<EpisodeManager>::Instance()->RefreshLocation();
    // past level 6 the rating prompt comes 20 s later.
    if (GetAttributeValue(kAttributeLevel) > 6) {
        blSingleton<blTimer>::Instance()->RemoveDelay(blSingleton<EpisodeManager>::Instance(),
            &EpisodeManager::LaunchRatingTimerCB, nullptr);
        blSingleton<blTimer>::Instance()->AddDelay(20000, blSingleton<EpisodeManager>::Instance(),
            &EpisodeManager::LaunchRatingTimerCB, nullptr, 0);
    }
    // past level 8 the second equipment slot is offered.
    if (IsEquipmentSlotUnlocked(1) == 0 && m_playerLevel > 8) {
        blPopup* popup = blSingleton<blPopup>::Instance();
        blStringManager* strings = blSingleton<blStringManager>::Instance();
        blPopup::PopUpInformation info;
        zamf::SSlotCost cost = blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetEquipmentSlotCosts(1);
        info.type = (blPopup::EPopUpType)2;
        info.cost1 = cost.values[0];
        info.currency1 = BlHash("cash");
        BlStrCpy(info.text, strings->GetString(BlHash("equipment_slot_1_body")), 0x204);
        BlStrCpy(info.title, strings->GetString(BlHash("equipment_slot_title")), 0x80);
        blPopup::SetOption2Callback(&info, this, &DPlayer::OnUnlockWeaponSlot, nullptr);
        popup->ShowPopup((blPopup::EPopUpType)2, &info);
    }
    LevelupPopup(0);
}

// 00186ff8
void DPlayer::LevelupPopup(int force)
{
    if ((m_newSkillPoints == 0 || GetNumSkillPoints() == 0) && force == 0)
        return;
    blPopup* popup = blSingleton<blPopup>::Instance();
    blPopup::PopUpInformation info;
    // the skill point popup reads these.
    m_skillPopup.attack = GetAttributeValue(kAttributeStatAttack);
    m_skillPopup.health = GetAttributeValue(kAttributeStatHealth);
    m_skillPopup.luck = GetAttributeValue(kAttributeStatLuck);
    m_skillPopup.energy = GetAttributeValue(kAttributeStatEnergy);
    m_skillPopup.maxLevel = m_maxSkill;
    m_skillPopup.cost = GetSkillResetCost();
    m_skillPopup.unknown1C = GetNumSkillPoints();
    info.type = (blPopup::EPopUpType)0x11;
    blPopup::SetOption1Callback(&info, this, &DPlayer::OnLevelupSkillPoints, &m_skillPopup);
    blPopup::SetOption2Callback(&info, this, &DPlayer::OnSkillPointReset, &m_skillPopup);
    popup->ShowPopup((blPopup::EPopUpType)0x11, &info);
}

// 001871f4
void DPlayer::AcceptedLevelUpDialog(blEvent* event)
{
    SetAttribute((ECharacterAttribute_Type)10, 0);
    static_cast<DefaultHud*>(blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_DefaultHud))->Refresh();
    int pending = m_pendingXP;
    m_pendingXP = 0;
    AddXP(pending);
}

// 00187260
int DPlayer::Spend(u32 type, u32 amount)
{
    char text[0x20];
    if (amount == 0)
        return 0;
    GetApp()->FlagDirty();
    // 2 no cash, 4 no gold, 1 no energy; the type's currency is not spent then.
    if (type == 1) {
        if ((u32)GetAttributeValue(kAttributeCash) < amount)
            return 2;
        ModifyAttribute(kAttributeCash, -(int)amount, 0);
    } else if (type == 0) {
        if (blSingleton<EpisodeManager>::Instance()->HasGold(amount) != true)
            return 4;
        blSingleton<EpisodeManager>::Instance()->RemGold(amount);
        blSingleton<EpisodeManager>::Instance()->ForceSave();
    } else if (type == 2) {
        if ((u32)GetAttributeValue(kAttributeEnergy) < amount)
            return 1;
        ModifyAttribute(kAttributeEnergy, -(int)amount, 0);
        blSingleton<EpisodeManager>::Instance()->SetVariable(BlHash("curr_energy"), GetAttributeValue(kAttributeEnergy),
            0);
        f32 energy = (f32)GetAttributeValue(kAttributeEnergy);
        f32 maxEnergy = (f32)GetAttributeValue(kAttributeMaxEnergy);
        // the first time energy runs low in combat, combat ends for the energy tutorial.
        if (blSingleton<EpisodeManager>::Instance()->IsTutorialFlagSet(0x80) == 0 && energy / maxEnergy < 0.25f &&
            blSingleton<zfCombatController>::Instance()->IsActive() != 0) {
            blSingleton<zfCombatController>::Instance()->AddEventCallback(1600, this,
                &DPlayer::CombatShutDownCallBack, reinterpret_cast<void*>(0x80));
            blSingleton<zfCombatController>::Instance()->RequestShutdown();
        }
        if (energy / maxEnergy < 0.25f) {
            PlayerEvent event(0x1457, this, GetSceneObject());
            RaiseEvent(&event);
        }
        BlStrPrintf(__FILE__, __LINE__, text, sizeof(text), "-%u", amount);
        blVec2 touch = blSingleton<blEventManager>::Instance()->GetLastTouchPos();
        blVec2 offset = {3.0f, -3.0f};
        blSingleton<blEffectManager>::Instance()->AddTextHalo(text, touch + offset, 0xff000000);
        blSingleton<blEffectManager>::Instance()->AddTextHalo(text, touch, BlColour_FromHexString("2DA7ED"));
    }
    return 0;
}

// 00187580
void DPlayer::EnergyTutorialCallback(blEvent* event)
{
    Hud* hud = blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_DefaultHud);
    hud->GetElement(BlHash("get_more_btn"))
        ->ShowTutorialArrow("tutorial_arrow.bl2d", kZAMF_DefaultMaterial, 0, GetHudSceneBatchLoaderForDevice(),
            {-40.0f, 100.0f}, 0);
}

// 00187620
int DPlayer::CanSpend(u32 type, u32 amount)
{
    if (type == 1)
        return amount <= (u32)GetAttributeValue(kAttributeCash);
    if (type == 0)
        return blSingleton<EpisodeManager>::Instance()->HasGold(amount);
    if (type == 2)
        return amount <= (u32)As<CharacterBase>(nullptr)->GetAttributeValue(kAttributeEnergy);
    return 0;
}

// 0018769c
u32* DPlayer::temp_GetGoldPtr()
{
    return blSingleton<EpisodeManager>::Instance()->GetCurrentGold();
}

// 001876b8
int DPlayer::Reward(EPlayerReward_Type type, u32 amount, blSceneObject* source)
{
    if (source != nullptr) {
        source->SetPosition(0.0f, 0.0f);
        blMat2x3 identity = {1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f};
        source->SetSubTransform(identity);
        source->SetSubRender(0);
    }
    GetApp()->FlagDirty();
    switch (type) {
    case kPlayerRewardEnergy:
        if (GetAttributeValue(kAttributeEnergy) < GetAttributeValue(kAttributeMaxEnergy))
            SetAttribute(kAttributeEnergy,
                BlMin((int)(GetExpendableValue(2) + amount), GetAttributeValue(kAttributeMaxEnergy)));
        break;
    case kPlayerRewardCash:
        // cash stops at 99999.
        if (GetAttributeValue(kAttributeCash) + amount < 100000)
            ModifyAttribute(kAttributeCash, amount, 0);
        break;
    case kPlayerRewardGold:
        blSingleton<EpisodeManager>::Instance()->AddGold(amount);
        blSingleton<EpisodeManager>::Instance()->ForceSave();
        break;
    case kPlayerRewardXP:
        AddXP(amount);
        break;
    case kPlayerRewardItem: {
        // an item: the source's level object goes into the inventory.
        blSceneNode* parent = source->GetNode()->GetParentNode();
        if (parent == nullptr)
            return 0;
        parent->RemoveChild(source);
        source->SetPosition(0.0f, 0.0f);
        source->SetVisible(1);
        blLevelObject* item = (blLevelObject*)source->GetLevelObject();
        item->GetSceneObject()->RemoveAttachedParticleEmitters();
        if (m_pInventory->AddItem(item, amount, 0) == 0)
            return 0;
        if (item->HasComponent(kWeaponComponent_Name)) {
            blSingleton<AchievementManager>::Instance()->RaiseFlag(item->GetType());
            blSingleton<AchievementManager>::Instance()->RaiseFlag(BlHash("collect_weapon"));
            blSingleton<AchievementManager>::Instance()->SetGCAchievementProgress("ZAMF_WEAPON",
                (f32)blSingleton<AchievementManager>::Instance()->GetFlagCount(BlHash("collect_weapon")) / 100.0f);
            BlSessionM_LogAction("ZAMF_WEAPON");
            blSingleton<EpisodeManager>::Instance()->GetQuestManager()->GetTodoHud()->RaiseNotice(
                (TodoHud::Notice_Flag)2);
        } else if (item->HasComponent(kEquipmentComponent_Name)) {
            GoodsComponent* goods = static_cast<GoodsComponent*>(item->GetComponent(kGoodsComponent_Name));
            blSingleton<AchievementManager>::Instance()->RaiseFlag(goods->GetAttributes()->unknown00[2]);
            blSingleton<AchievementManager>::Instance()->RaiseFlag(BlHash("collect_equipment"));
            blSingleton<EpisodeManager>::Instance()->GetQuestManager()->GetTodoHud()->RaiseNotice(
                (TodoHud::Notice_Flag)2);
        } else if (item->HasComponent(kItemComponent_Name)) {
            if (item->GetType() == BlHash("item_largehealth"))
                blSingleton<AchievementManager>::Instance()->RaiseFlag(BlHash("collect_medkit"));
            if (item->GetType() == BlHash("pills"))
                blSingleton<AchievementManager>::Instance()->RaiseFlag(BlHash("collect_pills"));
        }
        blSingleton<EpisodeManager>::Instance()->ForceSave();
        blSingleton<EpisodeManager>::Instance()->EntityScavenged(item->GetUID());
        return 1;
    }
    case kPlayerRewardEvent: {
        // event points go to the running event, or the latest one while it still runs.
        ZFEventManager* events = blSingleton<ZFEventManager>::Instance();
        u32 id = events->GetActiveEventID();
        if (id == 0) {
            ZFEventManager::SEvent* recent = events->GetMostRecentEvent();
            if (recent != nullptr && events->IsEventRunning(*recent))
                id = recent->id;
        }
        if (id == 0) {
            if (source != nullptr)
                blSingleton<blObjectManager>::Instance()->PrepareToDelete(source);
            return 0;
        }
        events->UpdateLocalEventScore(id, events->GetLocalEventScore(id) + amount);
        break;
    }
    case kPlayerRewardHealth:
        if (IsAlive() && GetAttributeValue(kAttributeHealth) < GetAttributeValue(kAttributeMaxHealth))
            SetAttribute(kAttributeHealth, BlMin((u32)(GetAttributeValue(kAttributeHealth) + amount),
                (u32)GetAttributeValue(kAttributeMaxHealth)));
        break;
    default:
        return 1;
    }
    if (source != nullptr)
        blSingleton<blObjectManager>::Instance()->PrepareToDelete(source);
    return 1;
}

// 00187d20
u32 DPlayer::GetExpendableValue(u32 type)
{
    if (type == 1)
        return GetAttributeValue(kAttributeCash);
    if (type == 0)
        return *blSingleton<EpisodeManager>::Instance()->GetCurrentGold();
    if (type == 2)
        return GetAttributeValue(kAttributeEnergy);
    return (u32)-1;
}

// 00187d7c
void DPlayer::SetEquipmentSlotCosts(blGuardedArray<zamf::SSlotCost, 2>* costs)
{
    BlMemCpy(&m_slotCosts, costs, 0x10);
}

// 00187d9c
zamf::SSlotCost DPlayer::GetEquipmentSlotCosts(u32 slot)
{
    if (slot == 1)
        return m_slotCosts[0];
    if (slot == 3)
        return m_slotCosts[1];
    return {};
}

// 00187e24
blMutableArray<DPlayer::SBasicItemInfo>& DPlayer::GetHealthItems()
{
    SBasicItemInfo info;
    info.type = 0;
    m_basicItems.RemoveAllItems();
    info.lootID = BlHash("health pills");
    info.count = m_pInventory->GetNumItemsWithLootID(info.lootID);
    m_basicItems.PushBack(info);
    info.lootID = BlHash("health bandage");
    info.count = m_pInventory->GetNumItemsWithLootID(info.lootID);
    m_basicItems.PushBack(info);
    info.lootID = BlHash("large health");
    info.count = m_pInventory->GetNumItemsWithLootID(info.lootID);
    m_basicItems.PushBack(info);
    return m_basicItems;
}

// 00187f14
blMutableArray<DPlayer::SBasicItemInfo>& DPlayer::GetEnergyItems()
{
    SBasicItemInfo info;
    info.type = 0;
    m_basicItems.RemoveAllItems();
    info.lootID = BlHash("catfood energy");
    info.count = m_pInventory->GetNumItemsWithLootID(info.lootID);
    m_basicItems.PushBack(info);
    info.lootID = BlHash("chocolate energy");
    info.count = m_pInventory->GetNumItemsWithLootID(info.lootID);
    m_basicItems.PushBack(info);
    info.lootID = BlHash("beans food");
    info.count = m_pInventory->GetNumItemsWithLootID(info.lootID);
    m_basicItems.PushBack(info);
    info.lootID = BlHash("rations energy");
    info.count = m_pInventory->GetNumItemsWithLootID(info.lootID);
    m_basicItems.PushBack(info);
    info.lootID = BlHash("soda energy");
    info.count = m_pInventory->GetNumItemsWithLootID(info.lootID);
    m_basicItems.PushBack(info);
    return m_basicItems;
}

// 0018808c
blMutableArray<DPlayer::SBasicItemInfo>& DPlayer::GetAmmoItems()
{
    SBasicItemInfo info;
    info.type = 0;
    m_basicItems.RemoveAllItems();
    info.lootID = BlHash("pistol bullet");
    info.count = m_pInventory->GetNumItemsWithLootID(info.lootID);
    info.type = 1;
    m_basicItems.PushBack(info);
    info.lootID = BlHash("rifle bullet");
    info.count = m_pInventory->GetNumItemsWithLootID(info.lootID);
    info.type = 2;
    m_basicItems.PushBack(info);
    info.lootID = BlHash("shotgun shell");
    info.count = m_pInventory->GetNumItemsWithLootID(info.lootID);
    info.type = 3;
    m_basicItems.PushBack(info);
    info.lootID = BlHash("arrow ammo");
    info.count = m_pInventory->GetNumItemsWithLootID(info.lootID);
    info.type = 6;
    m_basicItems.PushBack(info);
    info.lootID = BlHash("rocket ammo");
    info.count = m_pInventory->GetNumItemsWithLootID(info.lootID);
    info.type = 7;
    m_basicItems.PushBack(info);
    info.lootID = BlHash("battery ammo");
    info.count = m_pInventory->GetNumItemsWithLootID(info.lootID);
    info.type = 5;
    m_basicItems.PushBack(info);
    info.lootID = BlHash("flamethrower ammo");
    info.count = m_pInventory->GetNumItemsWithLootID(info.lootID);
    info.type = 4;
    m_basicItems.PushBack(info);
    return m_basicItems;
}

// 001882b4
void DPlayer::RecalculateBonuses()
{
    if (m_pInventory == nullptr)
        return;
    // each equipment item's saved wear is refreshed from its component.
    for (u32 i = 0; i < m_pInventory->NumItems(); i++) {
        blLevelObject* item = m_pInventory->GetItemAtIndex(i);
        if (item == nullptr || item->HasComponent(kEquipmentComponent_Name) == 0)
            continue;
        Inventory::SInventoryItem* data = m_pInventory->GetItemData(item);
        zamf::SEquipmentComponent* equipment =
            static_cast<EquipmentComponent*>(item->GetComponent(kEquipmentComponent_Name))->GetAttributes();
        data->durability = equipment->unknown08 - equipment->unknown04;
    }
    BlMemZero(m_pSaveData->unknown2FB04.GetData(), 0x40);
    BlMemZero(m_pSaveData->unknown2FAC4.GetData(), 0x40);
    f32* scale = m_pSaveData->petBonusScale;
    // customization bonuses.
    u32* customization = (u32*)As<CharacterBase>(nullptr)->GetCustomiztions();
    if (customization != nullptr) {
        for (u32 i = 0; i < 12; i++) {
            CustomizationManager::SCustomization* part =
                blSingleton<CustomizationManager>::Instance()->GetCustomizationByID(customization[5 + i]);
            if (part == nullptr)
                continue;
            int* bonus = m_pSaveData->unknown2FAC4.GetData();
            bonus[kAttributeMaxHealth] = (int)((f32)bonus[kAttributeMaxHealth] + (f32)part->bonus38 * scale[0]);
            bonus[kAttributeAttack] = (int)((f32)bonus[kAttributeAttack] + (f32)part->bonus44 * scale[2]);
            bonus[kAttributeLuck] = (int)((f32)bonus[kAttributeLuck] + (f32)part->bonus40 * scale[4]);
            bonus[kAttributeMaxEnergy] = (int)((f32)bonus[kAttributeMaxEnergy] + (f32)part->bonus3C * scale[1]);
        }
    }
    // equipped item bonuses (only while not broken), then their wear tint.
    for (int i = 0; i < 4; i++) {
        if (m_weaponSlots[i] == nullptr)
            continue;
        EquipmentComponent* equipment =
            static_cast<EquipmentComponent*>(m_weaponSlots[i]->GetComponent(kEquipmentComponent_Name));
        if (equipment == nullptr)
            continue;
        if (equipment->GetAttributes()->unknown04 > 0.0f) {
            BonusesComponent* bonuses =
                static_cast<BonusesComponent*>(m_weaponSlots[i]->GetComponent(kBonusesComponent_Name));
            if (bonuses == nullptr)
                continue;
            zamf::SBonusComponent values = *bonuses->GetAttributes();
            int* bonus = m_pSaveData->unknown2FAC4.GetData();
            bonus[kAttributeMaxHealth] = (int)((f32)bonus[kAttributeMaxHealth] + (f32)(int)values.values[0] * scale[0]);
            bonus[kAttributeAttack] = (int)((f32)bonus[kAttributeAttack] + (f32)(int)values.values[1] * scale[2]);
            bonus[3] = (int)((f32)bonus[3] + (f32)(int)values.values[2] * scale[3]);
            bonus[kAttributeLuck] = (int)((f32)bonus[kAttributeLuck] + (f32)(int)values.values[3] * scale[4]);
            bonus[kAttributeMaxEnergy] = (int)((f32)bonus[kAttributeMaxEnergy] + (f32)(int)values.values[4] * scale[1]);
        }
        blEvent event;
        event.m_pUserData = m_weaponSlots[i];
        HandleDamageEquipment(&event);
    }
}

// 00188894
void DPlayer::HandleDamageEquipment(blEvent* event)
{
    blLevelObject* item = (blLevelObject*)event->m_pUserData;
    if (item == nullptr)
        return;
    blSceneObject* scene = item->GetSceneObject();
    blSceneObject* offhand = nullptr;
    if (item->HasComponent(kEquipmentComponent_Name) == 0)
        return;
    if (L_IsEquipment(item)) {
        WeaponComponent* weapon = static_cast<WeaponComponent*>(item->GetComponent(kWeaponComponent_Name));
        if (weapon == nullptr)
            return;
        zamf::SWeaponsComponent* attributes = weapon->GetAttributes();
        if (attributes->unknown10 != 0)
            offhand = blSingleton<blRenderManager>::Instance()->GetBl2DSpriteSceneObject(
                GetSceneObject()->GetUniqueID(), attributes->unknown10);
    }
    zamf::SEquipmentComponent* equipment =
        static_cast<EquipmentComponent*>(item->GetComponent(kEquipmentComponent_Name))->GetAttributes();
    blSingleton<blTweener>::Instance()->RemoveTween(scene);
    if (offhand != nullptr)
        blSingleton<blTweener>::Instance()->RemoveTween(offhand);
    f32 condition = equipment->unknown04 / equipment->unknown08;
    u32 red = BlColour_FromHexString("ff0064");
    scene->SetColour(0xffffffff, 0xffffffff);
    if (offhand != nullptr)
        offhand->SetColour(0xffffffff, 0xffffffff);
    // only the shown item is tinted, unless it is not an equipment item.
    if (L_IsEquipment(item) && m_pShownWeapon != item)
        return;
    if (equipment->unknown04 == 0.0f) {
        // broken: solid red.
        scene->SetColour(red, 0xffffffff);
        if (offhand != nullptr)
            offhand->SetColour(red, 0xffffffff);
        return;
    }
    if (condition > 0.2f)
        return;
    // worn: pulses red, faster the more worn, and calls itself again.
    u32 duration = (u32)(condition * 750.0f * 5.0f + 250.0f);
    if (offhand != nullptr)
        blSingleton<blTweener>::Instance()
            ->AddTween(offhand, duration, (blTweener::ETweenProgress_Style)4)
            ->TweenColour(red)
            ->SetEffect((blTweener::ETweenEffect_Type)3);
    blSingleton<blTweener>::Instance()
        ->AddTween(scene, duration, (blTweener::ETweenProgress_Style)4)
        ->TweenColour(red)
        ->SetEffect((blTweener::ETweenEffect_Type)3)
        ->WithCallback(this, &DPlayer::HandleDamageEquipment, item);
}

// 00188b78
int DPlayer::EquipRequirements(blLevelObject* item)
{
    if (item->HasComponent(kEquipmentComponent_Name) == 0)
        return 0;
    zamf::SEquipmentComponent attributes =
        *static_cast<EquipmentComponent*>(item->GetComponent(kEquipmentComponent_Name))->GetAttributes();
    // a bit per requirement the player does not meet.
    u8 missing = (u32)GetAttributeValue(kAttributeLevel) < attributes.unknown2C;
    if ((u32)GetAttributeValue(kAttributeMaxHealth) < attributes.unknown30[0])
        missing += 2;
    if ((u32)GetAttributeValue(kAttributeAttack) < attributes.unknown30[2])
        missing += 0x10;
    if ((u32)GetAttributeValue((ECharacterAttribute_Type)3) < attributes.unknown30[3])
        missing += 0x20;
    if ((u32)GetAttributeValue(kAttributeMaxEnergy) < attributes.unknown30[1])
        missing += 4;
    if ((u32)GetAttributeValue(kAttributeLuck) < attributes.unknown30[4])
        missing += 8;
    return missing;
}

// an OK popup with a localized title and text.
static void L_ItemPopup(const char* title, const char* text)
{
    blPopup::PopUpInformation info;
    BlStrCpy(info.text, blSingleton<blStringManager>::Instance()->GetLocalizedString(text, 0x81), 0x204);
    BlStrCpy(info.title, blSingleton<blStringManager>::Instance()->GetLocalizedString(title, 0x81), 0x80);
    blSingleton<blPopup>::Instance()->ShowPopup((blPopup::EPopUpType)0, &info);
}

// healing: the health used chat event, sound and animation, and the low health tint goes once past a quarter.
static void L_Heal(DPlayer* player, int amount)
{
    player->GetSceneObject()->QueueAnimation(BlHash("heal"), 0, 1, blSceneObject::kBl2DAnimState0, 0xffffffff);
    blSingleton<EpisodeManager>::Instance()->GetQuestManager()->ChatEventFired(BlHash("health used"));
    blSingleton<blSoundManager>::Instance()->Play(BlHash("ZAMF_MedUse.wav"), 0, 0);
    player->ModifyAttribute(ICharacter::kAttributeHealth, amount, 0);
    if ((f64)player->GetAttributeValue(ICharacter::kAttributeHealth) >=
        (f64)player->GetAttributeValue(ICharacter::kAttributeMaxHealth) * 0.25)
        blSingleton<EpisodeManager>::Instance()->GetCurrentScene()->SetMaterial(kZAMF_DefaultMaterial);
}

static void L_Energize(DPlayer* player, int amount)
{
    blSingleton<blSoundManager>::Instance()->Play(BlHash("ZAMF_MedUse.wav"), 0, 0);
    player->GetSceneObject()->QueueAnimation(BlHash("energy"), 0, 1, blSceneObject::kBl2DAnimState0, 0xffffffff);
    player->ModifyAttribute(ICharacter::kAttributeEnergy, amount, 0);
}

// 00188ce8
int DPlayer::UseItem(blLevelObject* item)
{
    int used = 0;
    if (item == nullptr)
        return 0;
    item->HasComponent(kItemComponent_Name);
    item->HasComponent(kGoodsComponent_Name);
    ItemComponent* itemComponent = static_cast<ItemComponent*>(item->GetComponent(kItemComponent_Name));
    BonusesComponent* bonuses = static_cast<BonusesComponent*>(item->GetComponent(kBonusesComponent_Name));
    zamf::SItemComponent* attributes = itemComponent->GetAttributes();
    // a quest's fetch target can't be used up.
    if (blSingleton<EpisodeManager>::Instance()->GetQuestManager()->IsFetchTarget(item) != 0) {
        L_ItemPopup("Cannot Use", "You can't use this item here");
        return 0;
    }
    // no bonuses, or an ammo item: loads the ammo into an equipped weapon taking that ammo type.
    if (bonuses == nullptr || attributes->unknown00 != 0) {
        int shown = 0;
        WeaponComponent* weapons[2] = {nullptr, nullptr};
        zamf::SWeaponsComponent* weaponAttributes[2] = {nullptr, nullptr};
        for (u32 slot = 0; slot < 2; slot++) {
            if (m_weaponSlots[slot] != nullptr)
                weapons[slot] = static_cast<WeaponComponent*>(m_weaponSlots[slot]->GetComponent(kWeaponComponent_Name));
        }
        for (u32 slot = 0; slot < 2; slot++) {
            if (weapons[slot] != nullptr)
                weaponAttributes[slot] = weapons[slot]->GetAttributes();
        }
        for (u32 slot = 0; slot < 2; slot++) {
            zamf::SWeaponsComponent* weapon = weaponAttributes[slot];
            // the second weapon only when the first took nothing.
            if (weapon == nullptr || (slot == 1 && used != 0) || attributes->unknown00 == 0 ||
                attributes->unknown00 != weapon->unknown08)
                continue;
            Inventory::SInventoryItem* data = m_pInventory->GetItemData(m_weaponSlots[slot]);
            u32 missing = weapon->unknown0C - data->count;
            if (data->count < weapon->unknown0C) {
                data->count += attributes->unknown04;
                if (data->count >= weapon->unknown0C)
                    data->count = weapon->unknown0C;
                used = 1;
                UpdateWeaponText();
                char text[0x80];
                BlStrPrintf(__FILE__, __LINE__, text, 0x80,
                    blSingleton<blStringManager>::Instance()->GetLocalizedString("Put %d Ammo into your weapon", 0x81),
                    data->count + (missing - weapon->unknown0C));
                blSingleton<blPopup>::Instance()->ShowOKPopup(
                    blSingleton<blStringManager>::Instance()->GetLocalizedString("Reloaded", 0x81), text);
            } else if (slot == 0) {
                L_ItemPopup("Clip Full", "Your clip is already filled.");
            } else {
                // the text is a format and is localised twice, as in the original.
                char text[0x80];
                BlStrPrintf(__FILE__, __LINE__, text, 0x80,
                    blSingleton<blStringManager>::Instance()->GetLocalizedString("your clip is already filled.", 0x81));
                const char* title = blSingleton<blStringManager>::Instance()->GetLocalizedString("Clip Full", 0x81);
                blSingleton<blPopup>::Instance()->ShowOKPopup(title,
                    blSingleton<blStringManager>::Instance()->GetLocalizedString(text, 0x81));
            }
            shown = 1;
        }
        // the item name is not filled in, as in the original.
        if (used == 0 && shown == 0)
            L_ItemPopup("Not Used", "This Item(\"%s\") cannot be used right now.");
        if (used == 1) {
            m_pInventory->RemoveItem(item, 1);
            AddItemUsed();
        }
        return used;
    }
    zamf::SBonusComponent* values = bonuses->GetAttributes();
    if (values->type == 0) {
        // flat amounts.
        if (values->values[0] != 0) {
            if (GetAttributeValue(kAttributeHealth) < GetAttributeValue(kAttributeMaxHealth)) {
                L_Heal(this, values->values[0]);
                used = 1;
            } else {
                L_ItemPopup("Health Full", "You don't need health right now!");
            }
        }
        if (values->values[4] != 0) {
            if (GetAttributeValue(kAttributeEnergy) < GetAttributeValue(kAttributeMaxEnergy)) {
                L_Energize(this, values->values[4]);
                used = 1;
            } else {
                L_ItemPopup("Energy Full", "You don't need energy right now!");
            }
        }
    } else {
        // fractions of the maximum.
        f32 health;
        f32 energy;
        BlMemCpy(&health, &values->values[0], 4);
        BlMemCpy(&energy, &values->values[4], 4);
        if (health != 0.0f) {
            if (GetAttributeValue(kAttributeHealth) < GetAttributeValue(kAttributeMaxHealth)) {
                L_Heal(this, (int)(health * (f32)GetAttributeValue(kAttributeMaxHealth)));
                used = 1;
                blSingleton<AchievementManager>::Instance()->RaiseFlag(BlHash("heal_player"));
                blSingleton<AchievementManager>::Instance()->SetGCAchievementProgress("ZAMF_APOCALYPSE",
                    (f32)blSingleton<AchievementManager>::Instance()->GetFlagCount(BlHash("heal_player")) / 50.0f);
                if (blSingleton<AchievementManager>::Instance()->GetFlagCount(BlHash("heal_player")) != 0 &&
                    blSingleton<AchievementManager>::Instance()->GetFlagCount(BlHash("heal_player")) % 25 == 0)
                    BlSessionM_LogAction("ZAMF_APOCALYPSE");
            } else {
                L_ItemPopup("Health Full", "You don't need health right now!");
            }
        }
        if (energy != 0.0f) {
            if (GetAttributeValue(kAttributeEnergy) < GetAttributeValue(kAttributeMaxEnergy)) {
                L_Energize(this, (int)(energy * (f32)GetAttributeValue(kAttributeMaxEnergy)));
                used = 1;
            } else {
                L_ItemPopup("Energy Full", "You don't need energy right now!");
            }
        }
    }
    if (used != 0) {
        if (item->GetType() == BlHash("catfood"))
            blSingleton<AchievementManager>::Instance()->RaiseFlag(BlHash("catfood energy"));
        else
            blSingleton<AchievementManager>::Instance()->RaiseFlag(item->GetType());
    }
    if (used == 1) {
        m_pInventory->RemoveItem(item, 1);
        AddItemUsed();
    }
    return used;
}

// 00189c78
void DPlayer::EquipItem(blLevelObject* item, u32 slot)
{
    char text[0x20];
    item->HasComponent(kEquipmentComponent_Name);
    blSingleton<blRenderManager>::Instance();
    zamf::SEquipmentComponent attributes =
        *static_cast<EquipmentComponent*>(item->GetComponent(kEquipmentComponent_Name))->GetAttributes();
    if (EquipRequirements(item) != 0) {
        // the "can't use" popup names the level through the "level" string.
        BlStrPrintf(__FILE__, __LINE__, text, sizeof(text), "%u", attributes.unknown14);
        blSingleton<blStringManager>::Instance()->RemoveString(BlHash("level"));
        blSingleton<blStringManager>::Instance()->AddString(BlHash("level"), text, 0);
        blSingleton<blPopup>::Instance()->ShowOKPopup(
            blSingleton<blStringManager>::Instance()->GetString(BlHash("cant_use_title")),
            blSingleton<blStringManager>::Instance()->GetString(BlHash("cant_use_body")));
        return;
    }
    u32 found = FindAvailableSlotForItem(item, slot);
    if (m_weaponSlots[found] != nullptr)
        UnEquipItem(m_weaponSlots[found], found);
    if (item->GetMetatype() == kMetatype_Weapon) {
        m_weaponSlots[found] = item;
        m_weaponSlots[found]->SetLocked();
        blSingleton<blTweener>::Instance()->RemoveTween(m_weaponSlots[found]->GetSceneObject());
        m_weaponSlots[found]->GetSceneObject()->SetAnimState((blSceneObject::EBl2DAnim_State)1, BlHash("idle"), 0);
        m_weaponSlots[found]->GetSceneObject()->SetPosition(0.0f, 0.0f);
        m_weaponSlots[found]->GetSceneObject()->SetScale(1.0f, 1.0f);
        ShowWeapon((EPlayerEquip_Type)found);
    } else if (item->GetMetatype() == kMetatype_Equipment) {
        m_weaponSlots[found] = item;
        m_weaponSlots[found]->SetLocked();
        ShowCustomizationForEquipment(item);
    }
    m_pSaveData->equipped[found] = item->GetUID();
    PlayerEvent event(0x1459, AsHead(), GetSceneObject());
    RaiseEvent(&event);
    RecalculateBonuses();
    GetApp()->FlagDirty();
}

// 0018a030
void DPlayer::ShowCustomizationForEquipment(blLevelObject* item)
{
    CharacterBase* base = As<CharacterBase>(nullptr);
    CustomizationManager* customizations = blSingleton<CustomizationManager>::Instance();
    u32 gender = base->GetGender() == 1 ? BlHash("boy") : BlHash("girl");
    CustomizationManager::SCustomization* customization =
        customizations->GetCustomizationByID(L_GetGoodsCustomization(item));
    if (customization == nullptr)
        return;
    if (customization->gender != gender)
        customization = customizations->FindOppositeGenderVersion(customization);
    u32 slot = customization->slot;
    customizations->Customize(base, slot, customization->part, 0, 0);
    customizations->UpdateCustomizations(base, slot, customization->id);
}

// 0018a0f0
void DPlayer::HideCustomizationForEquipment(blLevelObject* item)
{
    CustomizationManager* customizations = blSingleton<CustomizationManager>::Instance();
    CustomizationManager::SCustomization* customization =
        customizations->GetCustomizationByID(L_GetGoodsCustomization(item));
    CharacterBase* base = As<CharacterBase>(nullptr);
    if (customization == nullptr)
        return;
    u32 slot = customization->slot;
    customizations->Customize(base, slot, BlHash("none"), 0, customization->id);
    customizations->HidePartsForSlot(base->GetSceneObject(), slot, 0);
}

// 0018a180
int DPlayer::FindAvailableSlotForItem(blLevelObject* item, u32 slot)
{
    u32 found = slot;
    u32 metatype = item->GetMetatype();
    // "any" (4) takes the first slot of the kind, or the second when only that one is free.
    if (metatype == kMetatype_Equipment) {
        if (slot == 4) {
            found = 2;
            if (m_weaponSlots[2] != nullptr && m_weaponSlots[3] == nullptr)
                found = 3;
        }
    } else if (metatype == kMetatype_Weapon && slot == 4) {
        found = 0;
        if (m_weaponSlots[0] != nullptr && m_weaponSlots[1] == nullptr)
            found = 1;
    }
    return found;
}

// 0018a254
int DPlayer::FindEquippedSlotForItem(blLevelObject* item)
{
    if (m_weaponSlots[2] == item)
        return 2;
    if (m_weaponSlots[3] == item)
        return 3;
    if (m_weaponSlots[0] == item)
        return 0;
    if (m_weaponSlots[1] == item)
        return 1;
    return 4;
}

// shows the other weapon slot's item in the hands, with its offhand sprite.
static void L_ShowOtherWeapon(DPlayer* player, u32 other, blSceneObject* offhand)
{
    u32 sprite = static_cast<EquipmentComponent*>(player->m_weaponSlots[other]->GetComponent(kEquipmentComponent_Name))
                     ->GetAttributes()->unknown00;
    blSceneObject* scene = player->GetSceneObject();
    scene->ShowBl2DSprite(sprite, 0);
    blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(scene, sprite,
        player->m_weaponSlots[other]->GetSceneObject());
    player->m_pShownWeapon = player->m_weaponSlots[other];
    zamf::SWeaponsComponent* weapon =
        static_cast<WeaponComponent*>(player->m_pShownWeapon->GetComponent(kWeaponComponent_Name))->GetAttributes();
    if (weapon->unknown10 != 0 && offhand != nullptr) {
        blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(scene, weapon->unknown10, offhand);
        scene->ShowBl2DSprite(weapon->unknown10, 0);
    }
}

// 0018a2f4
void DPlayer::UnEquipItem(blLevelObject* item, u32 slot)
{
    if (item->HasComponent(kEquipmentComponent_Name) == 0 || IsEquipped(item) == 0)
        return;
    u32 metatype = item->GetMetatype();
    if (slot == 4)
        slot = FindEquippedSlotForItem(item);
    if (metatype == kMetatype_Weapon) {
        if (m_weaponSlots[slot] == nullptr || m_weaponSlots[slot] != item)
            return;
        if (m_pShownWeapon != nullptr) {
            u32 sprite = static_cast<EquipmentComponent*>(m_pShownWeapon->GetComponent(kEquipmentComponent_Name))
                             ->GetAttributes()->unknown00;
            blSceneObject* scene = GetSceneObject();
            zamf::SWeaponsComponent* weapon =
                static_cast<WeaponComponent*>(m_pShownWeapon->GetComponent(kWeaponComponent_Name))->GetAttributes();
            if (weapon->unknown10 != 0) {
                blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(scene, weapon->unknown10,
                    nullptr);
                scene->HideBl2DSprite(weapon->unknown10);
            }
            scene->HideBl2DSprite(sprite);
            blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(scene, sprite, nullptr);
            m_pShownWeapon = nullptr;
        }
        m_weaponSlots[slot] = nullptr;
        m_pSaveData->equipped[slot] = 0;
        for (u32 i = 0; i < 2; i++) {
            if (slot != i)
                continue;
            if (m_offhandWeapons[i] != nullptr) {
                blSingleton<blObjectManager>::Instance()->PrepareToDelete(m_offhandWeapons[i]);
                m_offhandWeapons[i] = nullptr;
            }
            m_offhandWeapons[i] = nullptr;
        }
        // the other weapon goes into the hands.
        if (slot == 0 && m_weaponSlots[1] != nullptr)
            L_ShowOtherWeapon(this, 1, m_offhandWeapons[1]);
        else if (slot == 1 && m_weaponSlots[0] != nullptr)
            L_ShowOtherWeapon(this, 0, m_offhandWeapons[0]);
    } else if (metatype == kMetatype_Equipment) {
        if (m_weaponSlots[slot] == nullptr || m_weaponSlots[slot] != item)
            return;
        CustomizationManager* customizations = blSingleton<CustomizationManager>::Instance();
        u32 customizationSlot =
            customizations->GetCustomizationByID(L_GetGoodsCustomization(m_weaponSlots[slot]))->slot;
        HideCustomizationForEquipment(m_weaponSlots[slot]);
        m_weaponSlots[slot] = nullptr;
        m_pSaveData->equipped[slot] = 0;
        // the other equipment item shows again when it uses the same customization slot.
        blLevelObject* other = nullptr;
        if (slot == 2)
            other = m_weaponSlots[3];
        else if (slot == 3)
            other = m_weaponSlots[2];
        if (other != nullptr &&
            customizationSlot == customizations->GetCustomizationByID(L_GetGoodsCustomization(other))->slot)
            ShowCustomizationForEquipment(other);
    }
    PlayerEvent event(0x1459, AsHead(), GetSceneObject());
    RaiseEvent(&event);
    RecalculateBonuses();
    GetApp()->FlagDirty();
}

// 0018a978
blLevelObject* DPlayer::GetEquippedWeapon(u32 slot)
{
    if (slot < 2)
        return m_weaponSlots[slot];
    return nullptr;
}

// 0018a9a8
blLevelObject* DPlayer::GetEquippedItem(EPlayerEquip_Type slot)
{
    if ((u32)slot < 4)
        return m_weaponSlots[slot];
    return nullptr;
}

// 0018a9e8
void DPlayer::UnlockEquipmentSlot(u32 slot)
{
    m_pSaveData->unlockedSlots[slot] = 1;
    GetApp()->FlagDirty();
}

// 0018aa24
int DPlayer::IsEquipmentSlotUnlocked(u32 slot)
{
    return m_pSaveData->unlockedSlots[slot];
}

// 0018aa50
void DPlayer::ShowEquipmentSlot(u32 slot)
{
    blSceneObject* scene;
    // the shown item's sprite and offhand sprite are hidden and released.
    if (m_pShownWeapon != nullptr) {
        u32 sprite = static_cast<EquipmentComponent*>(m_pShownWeapon->GetComponent(kEquipmentComponent_Name))
                         ->GetAttributes()->unknown00;
        scene = GetSceneObject();
        scene->HideBl2DSprite(sprite);
        blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(scene, sprite, nullptr);
        zamf::SWeaponsComponent* weapon =
            static_cast<WeaponComponent*>(m_pShownWeapon->GetComponent(kWeaponComponent_Name))->GetAttributes();
        if (weapon->unknown10 != 0) {
            blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(scene, weapon->unknown10, nullptr);
            scene->HideBl2DSprite(weapon->unknown10);
        }
    }
    m_pShownWeapon = m_weaponSlots[slot];
    if (m_pShownWeapon == nullptr)
        return;
    u32 sprite = static_cast<EquipmentComponent*>(m_pShownWeapon->GetComponent(kEquipmentComponent_Name))
                     ->GetAttributes()->unknown00;
    scene = GetSceneObject();
    scene->ShowBl2DSprite(sprite, 0);
    blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(scene, sprite,
        m_pShownWeapon->GetSceneObject());
    zamf::SWeaponsComponent* weapon =
        static_cast<WeaponComponent*>(m_pShownWeapon->GetComponent(kWeaponComponent_Name))->GetAttributes();
    if (weapon->unknown10 != 0) {
        if (m_offhandWeapons[0] != nullptr && slot == 0)
            blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(scene, weapon->unknown10,
                m_offhandWeapons[0]);
        if (m_offhandWeapons[1] != nullptr && slot == 1)
            blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(scene, weapon->unknown10,
                m_offhandWeapons[1]);
    }
}

// 0018ac44
int DPlayer::CanDoAttack(u32 attack, EPlayerEquip_Type equip, int& reason)
{
    if (attack == 0)
        return 0;
    blSceneObject* target = m_pTarget->GetSceneObject();
    zamf::SAttackType type = blSingleton<LocationManager>::Instance()->GetAttackType(attack);
    if (type.id == 0)
        return 0;
    Inventory::SInventoryItem* item = m_pInventory->GetItemData(m_weaponSlots[equip]);
    if (item != nullptr && item->ammo < type.ammoCost) {
        reason = 1;
        return 0;
    }
    int inRange = CheckRange(target, 0);
    int ok = 1;
    switch (type.range - 1) {
    case 0:
        // must be out of melee range.
        if (inRange != 0)
            ok = 0;
        break;
    case 1:
    case 2:
        if (inRange == 0)
            ok = 0;
        break;
    case 3:
    case 4:
        break;
    default:
        ok = 0;
        break;
    }
    if (ok == 0)
        return ok;
    if ((u32)GetAttributeValue(kAttributeEnergy) < type.energyCost)
        return 0;
    if (CanSpend(0, type.goldCost) == 0)
        return 0;
    return ok;
}

// 0018ad94
void DPlayer::UnEquipCallback(blEvent* event)
{
    u32 slot = (u32)(uintptr_t)event->m_pUserData;
    UnEquipItem(m_weaponSlots[slot], slot);
    blSingleton<zfCombatController>::Instance()->OnFailedPopup(nullptr);
}

// 0018add8
void DPlayer::TryRepairPurchase(blEvent* event)
{
    SConfigTable config = blSingleton<EpisodeManager>::Instance()->GetConfigTable();
    u32 badRepair = config.values[0x490 / 4];
    config = blSingleton<EpisodeManager>::Instance()->GetConfigTable();
    u32 repair = config.values[0x494 / 4];
    // under half durability costs the higher price.
    f32 durability = GetInventory()->GetItemData(GetShownWeapon())->durability;
    u32 cost = durability < (f32)(GetInventory()->GetItemData(GetShownWeapon())->maxDurability >> 1) ? badRepair : repair;
    if (!blSingleton<EpisodeManager>::Instance()->HasGold(cost)) {
        // the store opens, and a purchase comes back here.
        blSingleton<IAPStateNew>::Instance()->SetPurchaseCallback(0, cost, this, &DPlayer::TryRepairPurchase, nullptr);
        blPopup::PopUpInformation info;
        blPopup::SetCloseCallback(&info, blSingleton<zfCombatController>::Instance(),
            &zfCombatController::OnFailedPopup, nullptr);
        blPopup::SetOption1Callback(&info, blSingleton<EpisodeManager>::Instance(), &EpisodeManager::OpenInAppStore,
            nullptr);
        blPopup::SetOption2Callback(&info, blSingleton<EpisodeManager>::Instance(), &EpisodeManager::OpenInAppStore,
            nullptr);
        blSingleton<blPopup>::Instance()->ShowPopup((blPopup::EPopUpType)0xc, &info);
        return;
    }
    blSingleton<EpisodeManager>::Instance()->RemGold(cost);
    LogPlayerGoalEvent("Gold_Repair", nullptr, (BlFlurryValType)1, nullptr);
    EquipmentComponent* equipment = static_cast<EquipmentComponent*>(m_pShownWeapon->GetComponent(kEquipmentComponent_Name));
    if (equipment == nullptr)
        blSingleton<zfCombatController>::Instance()->OnFailedPopup(nullptr);
    else
        equipment->GetAttributes()->unknown04 = equipment->GetAttributes()->unknown08;
    PlayerEvent changed(0x1459, AsHead(), GetSceneObject());
    RaiseEvent(&changed);
    RecalculateBonuses();
    blSingleton<zfCombatController>::Instance()->OnFailedPopup(nullptr);
    GetApp()->FlagDirty();
}

// 0018b14c
int DPlayer::HasAmmoOfType(zamf::EAmmo_Type type)
{
    if (type == 0)
        return 0;
    for (u32 i = 0; i < m_pInventory->NumItems(); i++) {
        blLevelObject* item = m_pInventory->GetItemAtIndex(i);
        if (item->HasComponent(kItemComponent_Name) == 0)
            continue;
        zamf::SItemComponent* attributes =
            static_cast<ItemComponent*>(item->GetComponent(kItemComponent_Name))->GetAttributes();
        if (attributes->unknown00 == (u32)type && attributes->unknown04 != 0)
            return 1;
    }
    return 0;
}

// the combat options of one weapon slot: its first usable attack, a random later one, or reload / buy ammo when out.
static void L_AddWeaponOptions(DPlayer* player, zamf::SWeaponsComponent* weapon, u32 slot, u32& count,
    blGuardedArray<u32, 5>& attacks, blGuardedArray<zamf::EAmmo_Type, 5>& ammo,
    blGuardedArray<DPlayer::EPlayerEquip_Type, 5>& equip)
{
    int reloadShown = 0;
    int noAmmo = 0;
    int first = 0;
    int second = 0;
    for (int i = 0; i < 5; i++) {
        int reason = 0;
        u32 attack = weapon->unknown18[i];
        if (player->CanDoAttack(attack, (DPlayer::EPlayerEquip_Type)slot, reason) == 0) {
            // out of ammo: reload, or buy ammo when none is left.
            if (reason != 0 && reloadShown == 0 && second == 0 && noAmmo == 0) {
                ammo[count] = (zamf::EAmmo_Type)weapon->unknown08;
                equip[count] = (DPlayer::EPlayerEquip_Type)slot;
                if (player->HasAmmoOfType((zamf::EAmmo_Type)weapon->unknown08) == 0) {
                    attacks[count] = s_actionAmmo;
                    noAmmo = 1;
                } else {
                    reloadShown = 1;
                    attacks[count] = s_actionReload;
                }
                if (first == 0)
                    count++;
            }
            continue;
        }
        // a later attack replaces the second option half of the time.
        if (second != 0 && BlRandom_NextFloat(0.0f, 1.0f) < 0.5f)
            continue;
        ammo[count] = (zamf::EAmmo_Type)weapon->unknown08;
        equip[count] = (DPlayer::EPlayerEquip_Type)slot;
        attacks[count] = attack;
        if (first == 0)
            count++;
        else
            second = 1;
        first = 1;
    }
    if (second != 0 || (first != 0 && (noAmmo != 0 || reloadShown != 0)))
        count++;
}

// 0018b210
void DPlayer::GetCombatOptions(u32* attacks, zamf::EAmmo_Type* ammo, EPlayerEquip_Type* equip)
{
    blGuardedArray<u32, 5> options;
    blGuardedArray<zamf::EAmmo_Type, 5> optionAmmo;
    blGuardedArray<EPlayerEquip_Type, 5> optionEquip;
    for (int i = 0; i < 5; i++) {
        attacks[i] = options[i] = 0;
        ammo[i] = optionAmmo[i] = (zamf::EAmmo_Type)0;
        equip[i] = optionEquip[i] = (EPlayerEquip_Type)4;
    }
    u32 count = 0;
    WeaponComponent* first = nullptr;
    zamf::SWeaponsComponent* firstAttributes = nullptr;
    WeaponComponent* second = nullptr;
    zamf::SWeaponsComponent* secondAttributes = nullptr;
    if (m_weaponSlots[0] != nullptr) {
        first = static_cast<WeaponComponent*>(m_weaponSlots[0]->GetComponent(kWeaponComponent_Name));
        firstAttributes = first->GetAttributes();
        static_cast<EquipmentComponent*>(m_weaponSlots[0]->GetComponent(kEquipmentComponent_Name))->GetAttributes();
    }
    if (m_weaponSlots[1] != nullptr) {
        second = static_cast<WeaponComponent*>(m_weaponSlots[1]->GetComponent(kWeaponComponent_Name));
        secondAttributes = second->GetAttributes();
        static_cast<EquipmentComponent*>(m_weaponSlots[1]->GetComponent(kEquipmentComponent_Name))->GetAttributes();
    }
    // no weapons: the fists on the player's own level object.
    if (second == nullptr && first == nullptr) {
        blLevelObject* own = As<CharacterBase>(nullptr)->GetLevelObject();
        first = static_cast<WeaponComponent*>(own->GetComponent(kWeaponComponent_Name));
        firstAttributes = first->GetAttributes();
    }
    if (firstAttributes != nullptr)
        L_AddWeaponOptions(this, firstAttributes, 0, count, options, optionAmmo, optionEquip);
    if (secondAttributes != nullptr)
        L_AddWeaponOptions(this, secondAttributes, 1, count, options, optionAmmo, optionEquip);
    for (u32 i = 0; i < count; i++) {
        attacks[i] = options[i];
        ammo[i] = optionAmmo[i];
        equip[i] = optionEquip[i];
    }
    for (u32 i = count; i < 5; i++)
        attacks[i] = 0;
    // under a quarter of energy adds the energy option.
    if (count < 4 && GetAttributeValue(kAttributeEnergy) < GetAttributeValue(kAttributeMaxEnergy) / 4) {
        attacks[count] = s_actionEnergy;
        ammo[count] = (zamf::EAmmo_Type)0;
        equip[count] = (EPlayerEquip_Type)4;
    }
}

// 0018b8f4
void DPlayer::SetEneryRegenRate(u32 rate)
{
    // a running timer longer than the new rate starts again.
    if (m_energyRegenRate < blSingleton<blTimer>::Instance()->GetPersistentTimeRemaining(s_energyRegenTimer))
        blSingleton<blTimer>::Instance()->ClearPersistentDelay(s_energyRegenTimer);
    m_energyRegenRate = rate;
    blSingleton<blTimer>::Instance()->AddPersistentDelay(s_energyRegenTimer, m_energyRegenRate, this,
        &DPlayer::OnEnergyRegen, 0);
}

// 0018b9a0
void DPlayer::OnEnergyRegen(blEvent* event)
{
    blTimerEvent* timer = static_cast<blTimerEvent*>(event);
    Reward((EPlayerReward_Type)kPlayerRewardEnergy, (u32)timer->m_intervals, nullptr);
    // the part of an interval left over shortens the next one.
    timer->m_intervals = timer->m_intervals - (f32)BlFloatFloor(timer->m_intervals);
    while (blSingleton<blTimer>::Instance()->HasPersistentDelay(s_energyRegenTimer))
        blSingleton<blTimer>::Instance()->ClearPersistentDelay(s_energyRegenTimer);
    while (blSingleton<blTimer>::Instance()->GetPersistentDelay(s_energyRegenTimer) != 0)
        blSingleton<blTimer>::Instance()->RemoveDelay(s_energyRegenTimer);
    blSingleton<blTimer>::Instance()->AddPersistentDelay(s_energyRegenTimer,
        (u32)((f32)m_energyRegenRate - (f32)m_energyRegenRate * timer->m_intervals), this, &DPlayer::OnEnergyRegen, 0);
}

// 0018bb08
void DPlayer::SetRegenTimesAfterClear(u32 first, u32 second)
{
    blSingleton<blTimer>::Instance()->AddPersistentDelay(s_energyRegenTimer, first, this, &DPlayer::OnEnergyRegen, 0);
    blSingleton<blTimer>::Instance()->AddPersistentDelay(s_healthRegenTimer, second, this, &DPlayer::OnHealthRegen, 0);
}

// 0018bbb4
void DPlayer::SetHealthRegenRate(u32 rate)
{
    if (m_healthRegenRate < blSingleton<blTimer>::Instance()->GetPersistentTimeRemaining(s_healthRegenTimer))
        blSingleton<blTimer>::Instance()->ClearPersistentDelay(s_healthRegenTimer);
    m_healthRegenRate = rate;
    blSingleton<blTimer>::Instance()->AddPersistentDelay(s_healthRegenTimer, m_healthRegenRate, this,
        &DPlayer::OnHealthRegen, 0);
}

// 0018bc60
void DPlayer::OnHealthRegen(blEvent* event)
{
    blTimerEvent* timer = static_cast<blTimerEvent*>(event);
    Reward(kPlayerRewardHealth, (u32)timer->m_intervals, nullptr);
    // the part of an interval left over shortens the next one.
    timer->m_intervals = timer->m_intervals - (f32)BlFloatFloor(timer->m_intervals);
    while (blSingleton<blTimer>::Instance()->HasPersistentDelay(s_healthRegenTimer))
        blSingleton<blTimer>::Instance()->ClearPersistentDelay(s_healthRegenTimer);
    while (blSingleton<blTimer>::Instance()->GetPersistentDelay(s_healthRegenTimer) != 0)
        blSingleton<blTimer>::Instance()->RemoveDelay(s_healthRegenTimer);
    blSingleton<blTimer>::Instance()->AddPersistentDelay(s_healthRegenTimer,
        (u32)((f32)m_healthRegenRate - (f32)m_healthRegenRate * timer->m_intervals), this, &DPlayer::OnHealthRegen, 0);
}

// a regen timer that is missing, half there, or longer than its rate starts again with one second left.
static void L_ValidateRegenTimer(DPlayer* player, u32 timer, u32 rate, void (DPlayer::*callback)(blEvent*))
{
    blTimer* timers = blSingleton<blTimer>::Instance();
    if (timers->HasPersistentDelay(timer) == 0) {
        while (timers->GetPersistentDelay(timer) != 0)
            timers->RemoveDelay(timer);
    } else if (timers->GetPersistentDelay(timer) == 0) {
        while (timers->HasPersistentDelay(timer) != 0)
            timers->ClearPersistentDelay(timer);
    } else if (rate < timers->GetPersistentTimeRemaining(timer) || timers->GetPersistentTimeRemaining(timer) == 0) {
        while (timers->GetPersistentDelay(timer) != 0)
            timers->RemoveDelay(timer);
        while (timers->HasPersistentDelay(timer) != 0)
            timers->ClearPersistentDelay(timer);
    } else {
        return;
    }
    blSingleton<blTimer>::Instance()->AddPersistentDelay(timer, 1, player, callback, 0);
}

// 0018bdc8
void DPlayer::ValidateTimers()
{
    L_ValidateRegenTimer(this, s_energyRegenTimer, m_energyRegenRate, &DPlayer::OnEnergyRegen);
    L_ValidateRegenTimer(this, s_healthRegenTimer, m_healthRegenRate, &DPlayer::OnHealthRegen);
}

// 0018c398
void DPlayer::SetSaveData(SPlayerSaveData* save)
{
    CharacterBase* base = As<CharacterBase>(nullptr);
    m_pSaveData = save;
    base->SetSpawnData((SSpawnSaveData*)((u8*)m_pSaveData + 0xbc));
    m_pInventory->SetSaveData(m_pSaveData->nameHash, 0);
    // the same item in both slots of a pair is looked up as the second copy.
    u32 same = m_pSaveData->equipped[0] == m_pSaveData->equipped[1];
    if (m_pSaveData->equipped[0] != 0 && m_pInventory->GetItemWithID(m_pSaveData->equipped[0], 0) != nullptr)
        EquipItem((blLevelObject*)m_pInventory->GetItemWithID(m_pSaveData->equipped[0], 0), 0);
    if (m_pSaveData->equipped[1] != 0 && m_pInventory->GetItemWithID(m_pSaveData->equipped[1], same) != nullptr)
        EquipItem((blLevelObject*)m_pInventory->GetItemWithID(m_pSaveData->equipped[1], same), 1);
    same = m_pSaveData->equipped[2] == m_pSaveData->equipped[3];
    if (m_pSaveData->equipped[2] != 0 && m_pInventory->GetItemWithID(m_pSaveData->equipped[2], 0) != nullptr)
        EquipItem((blLevelObject*)m_pInventory->GetItemWithID(m_pSaveData->equipped[2], 0), 2);
    if (m_pSaveData->equipped[3] != 0 && m_pInventory->GetItemWithID(m_pSaveData->equipped[3], same) != nullptr)
        EquipItem((blLevelObject*)m_pInventory->GetItemWithID(m_pSaveData->equipped[3], same), 3);
    m_playerLevel = base->GetAttributeValue(kAttributeLevel);
    // saved pets that no longer exist are dropped.
    for (u32 i = 0; i < m_pSaveData->petCount; i++) {
        if (Pet::GetPetDataByID(m_pSaveData->pets[i].id) == nullptr) {
            m_pSaveData->pets.RemoveAt(i);
            m_pSaveData->petCount--;
            i--;
        }
    }
    if (m_pSaveData->pet != 0 && m_pSaveData->pet != BlHash("")) {
        m_pActivePet = new Pet(m_pSaveData->pet, GetSceneObject(), 0);
        if (m_pActivePet->GetSceneObject() == nullptr) {
            if (m_pActivePet != nullptr) {
                delete m_pActivePet;
                m_pActivePet = nullptr;
            }
        } else {
            for (u32 i = 0; i < m_pSaveData->petCount; i++) {
                if (m_pSaveData->pets[i].id == m_pSaveData->pet && m_pSaveData->pets[i].applied == 0)
                    m_pActivePet->ApplyBonus();
            }
        }
    }
    // points fixed up from an older level table are announced (English only).
    if (CheckSkillPointCount() != 0 && BlHash(BlGetDeviceLanguage()) == BlHash("en")) {
        m_skillPointsPending = 1;
        m_skillsAssigned = 1;
    }
}

// 0018c8a4
void DPlayer::CheckNewSkillPoints()
{
    if (m_skillPointsPending == 0)
        return;
    // only in gameplay with no state change on the way.
    GetApp();
    if (!ZombieGame::InGameplayState() || blSingleton<blStateManager>::Instance()->NextState() != nullptr)
        return;
    m_skillPointsPending = 0;
    m_newSkillPoints = 1;
    blStringManager* strings = blSingleton<blStringManager>::Instance();
    blPopup* popup = blSingleton<blPopup>::Instance();
    blPopup::PopUpInformation info;
    info.type = (blPopup::EPopUpType)1;
    BlStrCpy(info.option1Text, strings->GetString(BlHash("skill_point_available_btn")), 0x80);
    BlStrCpy(info.option2Text, strings->GetString(BlHash("skill_point_available_btn_later")), 0x80);
    BlStrCpy(info.text, strings->GetString(BlHash("skill_point_available_body")), 0x204);
    BlStrCpy(info.title, strings->GetString(BlHash("skill_point_available_title")), 0x80);
    // 0xf is the skill point popup's done button: it opens the popup.
    blPopup::SetOption1Callback(&info, this, &DPlayer::OnLevelupSkillPoints, (void*)0xf);
    popup->ShowPopup((blPopup::EPopUpType)1, &info);
}

// 0018cae0
const char* DPlayer::GetTeam()
{
    return blSingleton<blTeamManager>::Instance()->GetTeamName();
}

// 0018cafc
void DPlayer::SetName(const char* name)
{
    BlStrCpy(m_pSaveData->name, name, 0x80);
}

// 0018cb30
void DPlayer::GenerateUUID()
{
    if (m_pSaveData != nullptr && BlStrLen(m_pSaveData->uuid) == 0)
        BlGenUUID(m_pSaveData->uuid, 0x28);
}

// 0018cb78
const char* DPlayer::GetUUID()
{
    if (m_pSaveData != nullptr && BlStrLen(m_pSaveData->uuid) != 0)
        return m_pSaveData->uuid;
    return nullptr;
}

// 0018cbbc
void DPlayer::ModifyAttribute(ECharacterAttribute_Type type, int delta, int unknown)
{
    int amount = delta;
    // healing and energy stop at their maximum.
    if (type == kAttributeHealth && unknown == 0 && delta > 0 &&
        GetAttributeValue(kAttributeHealth) + delta > GetAttributeValue(kAttributeMaxHealth)) {
        if (GetAttributeValue(kAttributeMaxHealth) < GetAttributeValue(kAttributeHealth))
            return;
        amount = GetAttributeValue(kAttributeMaxHealth) - GetAttributeValue(kAttributeHealth);
    }
    if (type == kAttributeEnergy && unknown == 0 && delta > 0 &&
        GetAttributeValue(kAttributeEnergy) + delta > GetAttributeValue(kAttributeMaxEnergy)) {
        if (GetAttributeValue(kAttributeMaxEnergy) < GetAttributeValue(kAttributeEnergy))
            return;
        amount = GetAttributeValue(kAttributeMaxEnergy) - GetAttributeValue(kAttributeEnergy);
    }
    CharacterWrapper::ModifyAttribute(type, amount, unknown);
    if (type == kAttributeHealth && delta > 0 &&
        (f32)GetAttributeValue(kAttributeHealth) / (f32)GetAttributeValue(kAttributeMaxHealth) > 0.25f) {
        // healed past a quarter: the low health tint goes.
        if (blSingleton<EpisodeManager>::Instance()->GetCurrentScene() != nullptr)
            blSingleton<EpisodeManager>::Instance()->GetCurrentScene()->SetMaterial(kZAMF_DefaultMaterial);
        PlayerEvent event(0x1456, this, GetSceneObject());
        RaiseEvent(&event);
    }
    if (type == kAttributeEnergy) {
        if ((f32)GetAttributeValue(kAttributeEnergy) / (f32)GetAttributeValue(kAttributeMaxEnergy) < 0.25f) {
            PlayerEvent event(0x1457, this, GetSceneObject());
            RaiseEvent(&event);
        } else {
            PlayerEvent event(0x1458, this, GetSceneObject());
            RaiseEvent(&event);
        }
    }
    if (type != kAttributeCash)
        return;
    AchievementManager* achievements = blSingleton<AchievementManager>::Instance();
    achievements->SetFlag(BlHash("collect_cash"), GetAttributeValue(kAttributeCash));
    blSingleton<AchievementManager>::Instance()->SetGCAchievementProgress("ZAMF_RICH",
        (f32)blSingleton<AchievementManager>::Instance()->GetFlagCount(BlHash("collect_cash")) / 1000.0f);
    // every thousand logs the action.
    if (blSingleton<AchievementManager>::Instance()->GetFlagCount(BlHash("collect_cash")) != 0 &&
        blSingleton<AchievementManager>::Instance()->GetFlagCount(BlHash("collect_cash")) % 1000 == 0)
        BlSessionM_LogAction("ZAMF_RICH");
}

// 0018cfcc
int DPlayer::GetAttributeValue(ECharacterAttribute_Type type)
{
    int value = CharacterWrapper::GetAttributeValue(type);
    blSingleton<EpisodeManager>::Instance();
    switch (type) {
    case kAttributeMaxHealth:
    case kAttributeAttack:
    case kAttributeLuck:
    case kAttributeMaxEnergy:
        value = (int)L_StatBonus(this, type, (f32)value);
        break;
    default:
        break;
    }
    // then the flat and scaled bonuses (equipment and pets).
    value += m_pSaveData->unknown2FAC4[type];
    return (int)((f32)value * (m_pSaveData->unknown2FB04[type] + 1.0f));
}

// 0018d23c
f32 DPlayer::GetAttributeValueF(ECharacterAttribute_Type type, int bonusOnly)
{
    f32 value = 0.0f;
    if (bonusOnly == 0)
        value = (f32)CharacterWrapper::GetAttributeValue(type);
    blSingleton<EpisodeManager>::Instance();
    value = L_StatBonus(this, type, value);
    value = value + (f32)m_pSaveData->unknown2FAC4[type];
    return value * (m_pSaveData->unknown2FB04[type] + 1.0f);
}

// 0018d494
void DPlayer::SetAttribute(ECharacterAttribute_Type type, u32 value)
{
    CharacterWrapper::SetAttribute(type, value);
    // back over a quarter of energy or health ends the low warning.
    if (type == kAttributeEnergy &&
        (f32)GetAttributeValue(kAttributeEnergy) / (f32)GetAttributeValue(kAttributeMaxEnergy) >= 0.25f) {
        PlayerEvent event(0x1458, this, GetSceneObject());
        RaiseEvent(&event);
    }
    if (type == kAttributeHealth &&
        (f32)GetAttributeValue(kAttributeHealth) / (f32)GetAttributeValue(kAttributeMaxHealth) >= 0.25f) {
        PlayerEvent event(0x1456, this, GetSceneObject());
        RaiseEvent(&event);
    }
}

// 0018d5d0
int* DPlayer::GetAttributeTable()
{
    return CharacterWrapper::GetAttributeTable();
}

// 0018d5e8
u32 DPlayer::GetNumSkillPoints()
{
    return m_pSaveData->skillPoints;
}

// 0018d600
void DPlayer::SetSkillPoints(u32 points)
{
    m_pSaveData->skillPoints = points;
}

// 0018d61c
void DPlayer::AddSkillPoints(u32 points)
{
    m_pSaveData->skillPoints += points;
}

// 0018d648
u32 DPlayer::ResetSkillPoints()
{
    // the spent points of each stat go back to the pool.
    for (u32 i = kAttributeStatAttack; i < kAttributeStatLuck + 1; i++) {
        m_pSaveData->skillPoints += GetAttributeValue((ECharacterAttribute_Type)i);
        SetAttribute((ECharacterAttribute_Type)i, 0);
    }
    return m_pSaveData->skillPoints;
}

// 0018d6c4
int DPlayer::HasSpentSkillPoints()
{
    for (u32 i = kAttributeStatAttack; i <= kAttributeStatLuck; i++) {
        if (GetAttributeValue((ECharacterAttribute_Type)i) > 0)
            return 1;
    }
    return 0;
}

// 0018d714
void DPlayer::AddEnemyKilled()
{
    GetSaveData()->enemiesKilled++;
}

// 0018d738
void DPlayer::AddItemUsed()
{
    GetSaveData()->itemsUsed++;
}

// 0018d75c
u32 DPlayer::GetTotalEnemiesKilled()
{
    return GetSaveData()->enemiesKilled;
}

// 0018d77c
u32 DPlayer::GetTotalItemsUsed()
{
    return GetSaveData()->itemsUsed;
}

// 0018d79c
void DPlayer::SwapPet()
{
    if (m_pActivePet == nullptr)
        return;
    // the first owned pet that is not the active one.
    u32 next = m_pSaveData->pets[0].id;
    for (u32 i = 0; i < m_pSaveData->petCount; i++) {
        if (m_pSaveData->pets[i].id != m_pActivePet->GetBasicData()->id) {
            next = m_pSaveData->pets[i].id;
            break;
        }
    }
    if (next != 0)
        AddPet(next);
}

// 0018d86c
int DPlayer::AddPet(u32 id)
{
    bool owned = false;
    for (u32 i = 0; i < m_pSaveData->petCount; i++) {
        if (m_pSaveData->pets[i].id == id) {
            // the active pet's bonus comes off before the switch.
            if (m_pActivePet != nullptr && Pet::GetActivePetData()->applied != 0)
                m_pActivePet->RemoveBonus();
            owned = true;
        }
    }
    if (GetSceneObject() != nullptr &&
        (m_pActivePet == nullptr || m_pActivePet->GetBasicData()->id != id)) {
        if (m_pActivePet != nullptr) {
            delete m_pActivePet;
            m_pActivePet = nullptr;
        }
        blSingleton<blRenderManager>::Instance()->ClearTextureAtlas(kZAMF_PetAtlas, 1);
        m_pActivePet = new Pet(id, GetSceneObject(), 0);
        if (m_pActivePet->GetSceneObject() == nullptr) {
            if (m_pActivePet != nullptr) {
                delete m_pActivePet;
                m_pActivePet = nullptr;
            }
        }
        if (!owned) {
            // two pets at most: the oldest goes.
            while (m_pSaveData->petCount > 1) {
                blSingleton<blPopup>::Instance()->ShowDebugPopup("D_ Too MANY PETS!!!",
                    "D_ Spawned too many pets, first will be lost!");
                m_pSaveData->pets.RemoveAt(0);
                m_pSaveData->petCount--;
            }
            m_pSaveData->pets[m_pSaveData->petCount++] = m_pActivePet->GetInitialSaveData();
        }
        m_pSaveData->pet = id;
        m_pActivePet->ApplyBonus();
    }
    // quest variables for the pets owned and their names.
    u32 active = Pet::GetActivePetData()->id;
    u32 first = m_pSaveData->pets[0].id;
    u32 second = m_pSaveData->pets[1].id;
    if (first != 0)
        blSingleton<EpisodeManager>::Instance()->SetVariable(first, 1, 0);
    if (second != 0)
        blSingleton<EpisodeManager>::Instance()->SetVariable(second, 1, 0);
    if (active != 0) {
        blSingleton<EpisodeManager>::Instance()->SetVariable(BlHash("active_pet"), 1, 0);
        const char* name = GetActivePet()->GetBasicData()->name;
        blSingleton<blStringManager>::Instance()->RemoveString(BlHash("active_pet"));
        blSingleton<blStringManager>::Instance()->AddString(BlHash("active_pet"), name, 0);
    }
    if (GetSaveData()->petCount > 1) {
        u32 reserve = first == active ? second : first;
        blSingleton<EpisodeManager>::Instance()->SetVariable(BlHash("reserve_pet"), 1, 0);
        Pet::SPetDefinition* definition = Pet::GetPetDataByID(reserve);
        if (definition != nullptr) {
            blSingleton<blStringManager>::Instance()->RemoveString(BlHash("reserve_pet"));
            blSingleton<blStringManager>::Instance()->AddString(BlHash("reserve_pet"), definition->name, 0);
        }
    }
    return 1;
}

// 0018dcb4
void DPlayer::RemovePet(u32 id)
{
    for (u32 i = 0; i < m_pSaveData->petCount; i++) {
        if (m_pSaveData->pets[i].id == id) {
            m_pSaveData->pets.RemoveAt(i);
            m_pSaveData->petCount--;
            break;
        }
    }
    // the active pet is read before the null check, as in the original.
    if (m_pActivePet->GetBasicData()->id == id && m_pActivePet != nullptr) {
        delete m_pActivePet;
        m_pActivePet = nullptr;
    }
}

// 0018dd90
int DPlayer::HasMadeDecentPurchase()
{
    if (m_pSaveData->boughtCash < 5000 && m_pSaveData->boughtSkulls < 50)
        return 0;
    return 1;
}

// 0018ddd0
void DPlayer::EmptyPlayerInventory()
{
    while (m_pInventory->GetItemAtIndex(0) != nullptr) {
        blLevelObject* item = m_pInventory->GetItemAtIndex(0);
        m_pInventory->RemoveItem(item, (u32)-1);
        item->Recycle();
    }
}

// 0018de44
void DPlayer::OnPlayerExpression(blEvent* event)
{
    blSceneObject* icon = (blSceneObject*)event->m_pUserData;
    u32 animation = static_cast<blAnimationEvent*>(event)->m_animation;
    if (animation == BlHash("happy"))
        icon->SetAnimState((blSceneObject::EBl2DAnim_State)3, BlHash("happy"), 1);
    else if (animation == BlHash("angry"))
        icon->SetAnimState((blSceneObject::EBl2DAnim_State)3, BlHash("angry"), 1);
}

// 0018ded8
void DPlayer::OnLevelupSkillPoints(blEvent* event)
{
    // the popup's button index (0xf is done).
    u32 button = (u32)(uintptr_t)event->m_pUserData;
    if (GetNumSkillPoints() != 0) {
        if (button == 0xf) {
            LevelupPopup(0);
            return;
        }
        AssignSkillPoints(button + kAttributeStatAttack);
    }
    m_skillPopup.attack = GetAttributeValue(kAttributeStatAttack);
    m_skillPopup.health = GetAttributeValue(kAttributeStatHealth);
    m_skillPopup.luck = GetAttributeValue(kAttributeStatLuck);
    m_skillPopup.energy = GetAttributeValue(kAttributeStatEnergy);
    m_skillPopup.maxLevel = m_maxSkill;
    m_skillPopup.cost = GetSkillResetCost();
    m_skillPopup.unknown1C = GetNumSkillPoints();
    m_skillPopup.Update();
    // the first point spent after a level up refills energy and health.
    if (m_skillsAssigned == 0) {
        if (GetAttributeValue(kAttributeEnergy) < GetAttributeValue(kAttributeMaxEnergy))
            SetAttribute(kAttributeEnergy, GetAttributeValue(kAttributeMaxEnergy));
        SetAttribute(kAttributeHealth, GetAttributeValue(kAttributeMaxHealth));
    }
    if (GetNumSkillPoints() == 0)
        m_skillsAssigned = 0;
    static_cast<DefaultHud*>(blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_DefaultHud))->Refresh();
}

// 0018e0ac
void DPlayer::OnSkillPointReset(blEvent* event)
{
    blStringManager* strings = blSingleton<blStringManager>::Instance();
    blPopup* popup = blSingleton<blPopup>::Instance();
    blPopup::PopUpInformation info;
    // every way out goes back to the skill point popup.
    if (HasSpentSkillPoints() == 0) {
        info.type = (blPopup::EPopUpType)0;
        BlStrCpy(info.text, strings->GetString(BlHash("skill_point_no_reset_body")), 0x100);
        BlStrCpy(info.title, strings->GetString(BlHash("skill_point_no_reset_title")), 0x80);
        blPopup::SetOption1Callback(&info, this, &DPlayer::OnClose, nullptr);
        blPopup::SetOption2Callback(&info, this, &DPlayer::OnClose, nullptr);
        blPopup::SetCloseCallback(&info, this, &DPlayer::OnClose, nullptr);
        popup->ShowPopup((blPopup::EPopUpType)0, &info);
    } else if (!blSingleton<EpisodeManager>::Instance()->HasGold(GetSkillResetCost())) {
        info.type = (blPopup::EPopUpType)0xc;
        BlStrPrintf(__FILE__, __LINE__, info.text, 0x204, strings->GetString(BlHash("not_enough_currency_body")),
            blSingleton<blStringManager>::Instance()->GetLocalizedString("gold", 0x81));
        BlStrCpy(info.title, strings->GetString(BlHash("not_enough_currency_title")), 0x80);
        blPopup::SetOption1Callback(&info, blSingleton<EpisodeManager>::Instance(), &EpisodeManager::OpenInAppStore,
            nullptr);
        blPopup::SetOption2Callback(&info, blSingleton<EpisodeManager>::Instance(), &EpisodeManager::OpenInAppStore,
            nullptr);
        blPopup::SetCloseCallback(&info, this, &DPlayer::OnClose, nullptr);
        popup->ShowPopup((blPopup::EPopUpType)0xc, &info);
    } else {
        info.type = (blPopup::EPopUpType)1;
        BlStrCpy(info.option2Text, strings->GetString(BlHash("inventory_button_cancel")), 0x80);
        BlStrCpy(info.option1Text, strings->GetString(BlHash("skill_point_confirm")), 0x80);
        BlStrCpy(info.text, strings->GetString(BlHash("skill_point_body")), 0x204);
        BlStrCpy(info.title, strings->GetString(BlHash("skill_point_title")), 0x80);
        blPopup::SetOption1Callback(&info, this, &DPlayer::OnMenuConfirm, nullptr);
        blPopup::SetOption2Callback(&info, this, &DPlayer::OnClose, nullptr);
        blPopup::SetCloseCallback(&info, this, &DPlayer::OnClose, nullptr);
        popup->ShowPopup((blPopup::EPopUpType)1, &info);
    }
}

// 0018e66c
void DPlayer::OnMenuConfirm(blEvent* event)
{
    ResetSkillPoints();
    DefaultHud* defaultHud = static_cast<DefaultHud*>(blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_DefaultHud));
    if (defaultHud != nullptr)
        defaultHud->SlideHudOut(1);
    TodoHud* todo = static_cast<TodoHud*>(blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_TodoHud));
    if (todo != nullptr)
        todo->SlideHudOut();
    EventHud* events = static_cast<EventHud*>(blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_EventHud));
    if (events != nullptr)
        events->SlideOut();
    PromoHud* promo = static_cast<PromoHud*>(blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_PromoHud));
    if (promo != nullptr)
        promo->SlideOut();
    LogPlayerGoalEvent("Gold_Point_Reset", nullptr, (BlFlurryValType)1, nullptr);
    // the stats screen opens after a fade, to spend the points again.
    blSingleton<blTweener>::Instance()
        ->AddTween(blSingleton<EpisodeManager>::Instance()->GetCurrentScene(), 0xfa, (blTweener::ETweenProgress_Style)0)
        ->TweenFade(1.0f)
        ->WithCallback(&blStateManager::PushTransitionCallback,
            static_cast<blGameState*>(blSingleton<PlayerStatusState>::Instance()));
}

// 0018e7ac
void DPlayer::OnClose(blEvent* event)
{
    m_skillPopup.attack = GetAttributeValue(kAttributeStatAttack);
    m_skillPopup.health = GetAttributeValue(kAttributeStatHealth);
    m_skillPopup.luck = GetAttributeValue(kAttributeStatLuck);
    m_skillPopup.energy = GetAttributeValue(kAttributeStatEnergy);
    m_skillPopup.maxLevel = m_maxSkill;
    m_skillPopup.cost = GetSkillResetCost();
    m_skillPopup.unknown1C = GetNumSkillPoints();
    if (m_skillPopup.unknown1C == 0)
        return;
    blPopup* popup = blSingleton<blPopup>::Instance();
    blPopup::PopUpInformation info;
    info.type = (blPopup::EPopUpType)0x11;
    blPopup::SetOption1Callback(&info, this, &DPlayer::OnLevelupSkillPoints, &m_skillPopup);
    blPopup::SetOption2Callback(&info, this, &DPlayer::OnSkillPointReset, &m_skillPopup);
    popup->ShowPopup((blPopup::EPopUpType)0x11, &info);
}

// 0018e988
void DPlayer::OnUnlockWeaponSlot(blEvent* event)
{
    DPlayer* player = blSingleton<EpisodeManager>::Instance()->GetPlayer();
    zamf::SSlotCost cost = blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetEquipmentSlotCosts(1);
    if (player->CanSpend(1, cost.values[0]) == 0) {
        blSingleton<ZamfDialogs>::Instance()->ShowNotEnoughDialog(1, cost.values[0]);
        return;
    }
    player->Spend(1, cost.values[0]);
    LogPlayerGoalEvent("Inventory_WeapB_Buy", nullptr, (BlFlurryValType)1, nullptr);
    player->UnlockEquipmentSlot(1);
}

// 0018ea20
int DPlayer::AssignSkillPoints(u32 attribute)
{
    if (GetNumSkillPoints() == 0)
        return 0;
    int value = 10;
    u32 stat = 0x10;
    switch (attribute - kAttributeStatAttack) {
    case 0:
        LogPlayerGoalEvent("LevelUp_Point", "type", (BlFlurryValType)0, "attack");
        stat = kAttributeStatAttack;
        value = GetAttributeValue((ECharacterAttribute_Type)stat);
        break;
    case 1:
        LogPlayerGoalEvent("LevelUp_Point", "type", (BlFlurryValType)0, "energy");
        stat = kAttributeStatEnergy;
        value = GetAttributeValue((ECharacterAttribute_Type)stat);
        break;
    case 2:
        LogPlayerGoalEvent("LevelUp_Point", "type", (BlFlurryValType)0, "health");
        stat = kAttributeStatHealth;
        value = GetAttributeValue((ECharacterAttribute_Type)stat);
        break;
    case 3:
        LogPlayerGoalEvent("LevelUp_Point", "type", (BlFlurryValType)0, "luck");
        stat = kAttributeStatLuck;
        value = GetAttributeValue((ECharacterAttribute_Type)stat);
        break;
    }
    if ((u32)value < m_maxSkill) {
        SetAttribute((ECharacterAttribute_Type)stat, value + 1);
        SetSkillPoints(GetNumSkillPoints() - 1);
    }
    // true once the stat is at the cap.
    return (u32)GetAttributeValue((ECharacterAttribute_Type)stat) >= m_maxSkill;
}

// 0018ebe0
int DPlayer::IsOnATeam()
{
    if (GetSaveData() == nullptr)
        return 0;
    return BlStrCmp(blSingleton<blTeamManager>::Instance()->GetTeamName(), "") != 0;
}

// 00195554
const char** DPlayer::temp_GetNamePtr()
{
    m_pName = GetName();
    return &m_pName;
}

// 001aaeb0
blLevelObject* DPlayer::GetLevelObject()
{
    return As<CharacterBase>(nullptr)->GetLevelObject();
}

// 003988b8 (run 33: defined for the main menu)
extern const int kPlayer_StartRunAnimationDist = 122;
// 003988bc
extern const int kPlayer_LoopRunAnimationDist = 244;
// 003988c0
extern const int kPlayer_EndRunAnimationDist = 122;
