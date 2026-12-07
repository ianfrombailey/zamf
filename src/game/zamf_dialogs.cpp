// the dialogs: the stat point dialog and the "not enough" popups.
#include "zamf_dialogs.h"
#include "Decomp.h"
#include "bl_commandbuffer.h"
#include "bl_fontrenderer.h"
#include "bl_graphics.h"
#include "character_base.h"
#include "decorator_player.h"
#include "episode_manager.h"
#include "global.h"
#include "zamf_utilities.h"
#include "zombie_game.h"
#include "bloo/bl_app.h"
#include "bloo/bl_effectmanager.h"
#include "bloo/bl_eventmanager.h"
#include "bloo/bl_objectmanager.h"
#include "bloo/bl_popup.h"
#include "bloo/bl_rendermanager.h"
#include "bloo/bl_scenenode.h"
#include "bloo/bl_sceneobject.h"
#include "bloo/bl_stringmanager.h"

// 003fead0
const char* ZamfDialogs::kResourceNames[2] = {"stats_pop_up.bl2d", "settings_pop_up.bl2d"};
// set by the static init 002cd9e0 (after zamf_utilities.h's statics).
u32 ZamfDialogs::kStats_AttackColour = BlColour_FromHexString("FFCA11");
u32 ZamfDialogs::kStats_EnergyColour = BlColour_FromHexString("28BBFE");
u32 ZamfDialogs::kStats_HealthColour = BlColour_FromHexString("FE1F60");
u32 ZamfDialogs::kStats_LuckColour = BlColour_FromHexString("87F51F");

// the highest a stat can be raised to.
static const u32 kMaxStatPoints = 20;

// 002c96e8
ZamfDialogs::ZamfDialogs()
{
    m_pActive = nullptr;
}

// 002c9704
ZamfDialogs::~ZamfDialogs()
{
}

// 002c971c
void ZamfDialogs::Init()
{
}

// 002c9724
void ZamfDialogs::LoadResources()
{
    for (u32 i = 0; i < 2; i++) {
        m_dialogs[i] =
            blSceneObject::CreateAsBl2D(kResourceNames[i], kZAMF_DefaultMaterial, 0, GetHudSceneBatchLoaderForDevice());
        m_dialogs[i]->SetAnimState(blSceneObject::kBl2DAnimState2, (u32)-1, 0);
    }
}

// 002c97b8
void ZamfDialogs::UnloadResources()
{
    blEffectManager* effects = blSingleton<blEffectManager>::Instance();
    effects->RemoveButton(m_objects[0]->GetUniqueID());
    effects->RemoveButton(m_objects[1]->GetUniqueID());
    effects->RemoveButton(m_dialogs[0], BlHash("gold_btn"));
    effects->RemoveButton(m_dialogs[0], BlHash("attack_plus_btn"));
    effects->RemoveButton(m_dialogs[0], BlHash("attack_minus_btn"));
    effects->RemoveButton(m_dialogs[0], BlHash("energy_plus_btn"));
    effects->RemoveButton(m_dialogs[0], BlHash("energy_minus_btn"));
    effects->RemoveButton(m_dialogs[0], BlHash("health_plus_btn"));
    effects->RemoveButton(m_dialogs[0], BlHash("health_minus_btn"));
    effects->RemoveButton(m_dialogs[0], BlHash("luck_plus_btn"));
    effects->RemoveButton(m_dialogs[0], BlHash("luck_minus_btn"));
    m_dialogs[1]->RemoveEventCallback(0x1f4, this, &ZamfDialogs::TouchSprite);
    for (u32 i = 0; i < 23; i++) {
        if (m_objects[i] != nullptr) {
            blSingleton<blObjectManager>::Instance()->PrepareToDelete(m_objects[i]);
            m_objects[i] = nullptr;
        }
    }
    for (u32 i = 0; i < 2; i++) {
        if (m_dialogs[i] != nullptr) {
            blSingleton<blObjectManager>::Instance()->PrepareToDelete(m_dialogs[i]);
            m_dialogs[i] = nullptr;
        }
    }
}

// a coloured text in one of the stats dialog's markers.
static blSceneObject* L_AddText(blSceneObject* dialog, const char* id, const char* text, u32 font, u32 minSize,
    u32 unknown, const char* colour, const char* marker, u32 line)
{
    blSceneObject* object = blSceneObject::CreateAsFont(BlHash(id), text, font, kZAMF_DefaultFontMaterial, minSize,
        kBlTextAlignCenter, unknown, __FILE__, line);
    if (colour != nullptr)
        object->SetColour(BlColour_FromHexString(colour), (u32)-1);
    if (marker != nullptr)
        blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(dialog, BlHash(marker), object);
    return object;
}

static const char* L_Localized(const char* text)
{
    return blSingleton<blStringManager>::Instance()->GetLocalizedString(text, 0x81);
}

// 002c9ac4: builds the stats dialog. m_objects: 0 Done, 1 Undo, 2 title, 3..6 stat names, 7..10 descriptions,
// 11..14 the pending stat bars, 15 Done text, 16 Undo text, 17 Reset All, 18 points left, 19..22 stat values.
void ZamfDialogs::InitializeStats()
{
    blRenderManager* render = blSingleton<blRenderManager>::Instance();
    blEffectManager* effects = blSingleton<blEffectManager>::Instance();
    blSceneObject* stats = m_dialogs[0];
    stats->ColourBl2DSprite(BlHash("attack_bg_bar"), kStats_AttackColour);
    m_dialogs[0]->ColourBl2DSprite(BlHash("energy_bg_bar"), kStats_EnergyColour);
    m_dialogs[0]->ColourBl2DSprite(BlHash("health_bg_bar"), kStats_HealthColour);
    m_dialogs[0]->ColourBl2DSprite(BlHash("luck_bg_bar"), kStats_LuckColour);
    m_dialogs[0]->HideBl2DSprite(BlHash("attack_milestone_marker"));
    m_dialogs[0]->HideBl2DSprite(BlHash("energy_milestone_marker"));
    m_dialogs[0]->HideBl2DSprite(BlHash("health_milestone_marker"));
    m_dialogs[0]->HideBl2DSprite(BlHash("luck_milestone_marker"));

    m_objects[0] = blSceneObject::CreateAsThreePatch(BlHash("generic_btn_left"), BlHash("generic_btn_middle"),
        BlHash("generic_btn_right"), GetAtlasForDevice("ui.blta"), kZAMF_UIMaterial);
    m_objects[0]->SetRenderDepth((blSceneObject::ERenderDepth_Level)3);
    m_objects[0]->SetUniqueID(BlHash("DoneButton"));
    m_objects[0]->SetColour(BlColour_FromHexString("23b0ab"), (u32)-1);
    render->RegisterBl2DSpriteReplacement(m_dialogs[0], BlHash("btn_left"), m_objects[0]);

    // the undo button's material is the hash of "ui.blmt" rather than kZAMF_UIMaterial.
    m_objects[1] = blSceneObject::CreateAsThreePatch(BlHash("generic_btn_left"), BlHash("generic_btn_middle"),
        BlHash("generic_btn_right"), GetAtlasForDevice("ui.blta"), BlHash("ui.blmt"));
    m_objects[1]->SetRenderDepth((blSceneObject::ERenderDepth_Level)3);
    m_objects[1]->SetUniqueID(BlHash("UndoButton"));
    m_objects[1]->SetColour(BlColour_FromHexString("23b0ab"), (u32)-1);
    render->RegisterBl2DSpriteReplacement(m_dialogs[0], BlHash("undo_btn"), m_objects[1]);

    blSingleton<blEffectManager>::Instance()->MakeButton(m_dialogs[0], BlHash("info_btn"), BlHash("info_btn_down"),
        this, &ZamfDialogs::OnTouchStatsMoreInfo, 0, nullptr, 0, 0, blEffectManager::kDefaultButtonSound);
    blSingleton<blEffectManager>::Instance()->MakeButton(m_dialogs[0], BlHash("back_btn"), BlHash("back_btn_down"),
        this, &ZamfDialogs::OnTouchStatsBackBtn, 0, nullptr, 0, 0, blEffectManager::kDefaultButtonSound);

    const u32 barColours[4] = {kStats_AttackColour, kStats_EnergyColour, kStats_HealthColour, kStats_LuckColour};
    for (u32 i = 0; i < 4; i++) {
        m_objects[0xb + i] = blSceneObject::CreateAsBl2D("stats_bar_anim.bl2d", kZAMF_DefaultMaterial, 0,
            GetHudSceneBatchLoaderForDevice());
        m_objects[0xb + i]->SetColour(barColours[i], (u32)-1);
    }

    m_objects[2] = L_AddText(m_dialogs[0], "DialogTitleText", L_Localized("Your Stats"), GetTitleFontForDevice(), 0x20,
        0, nullptr, "title_text_marker", 0x88);
    m_objects[3] = L_AddText(m_dialogs[0], "DialogAttackSubText", L_Localized("Attack"), GetTitleFontForDevice(), 0x20,
        0, "F0CA54", "attack_text_marker", 0x8c);
    m_objects[4] = L_AddText(m_dialogs[0], "DialogEnergySubText", L_Localized("Energy"), GetTitleFontForDevice(), 0x20,
        0, "50C4FF", "energy_text_marker", 0x91);
    m_objects[5] = L_AddText(m_dialogs[0], "DialogHealthSubText", L_Localized("Health"), GetTitleFontForDevice(), 0x20,
        0, "FA5C54", "health_text_marker", 0x96);
    m_objects[6] = L_AddText(m_dialogs[0], "DialogLuckSubText", L_Localized("Luck"), GetTitleFontForDevice(), 0x20, 0,
        "29B054", "luck_text_marker", 0x9b);
    m_objects[7] = L_AddText(m_dialogs[0], "DialogAttackDesc",
        L_Localized("Determines your attack damage with all weapons."), GetDefaultFontForDevice(), 0x100, 0, "F0CA54",
        "attack_description_text_marker", 0xa0);
    m_objects[8] = L_AddText(m_dialogs[0], "DialogEnergyDesc", L_Localized("Energy is used to perform most actions."),
        GetDefaultFontForDevice(), 0x100, 0, "50C4FF", "energy_description_text_marker", 0xa5);
    m_objects[9] = L_AddText(m_dialogs[0], "DialogHealthDesc", L_Localized("Health keeps you alive."),
        GetDefaultFontForDevice(), 0x100, 0, "FA5C54", "health_description_text_marker", 0xaa);
    m_objects[10] = L_AddText(m_dialogs[0], "DialogLuckDesc",
        L_Localized("Luck triggers critical attack hits and quick time events."), GetDefaultFontForDevice(), 0x100, 0,
        "29B054", "luck_description_text_marker", 0xaf);

    m_objects[15] = L_AddText(m_dialogs[0], "DoneButtonText", L_Localized("Done"), GetTitleFontForDevice(), 0x20, 1,
        nullptr, nullptr, 0xb4);
    m_objects[0]->GetNode()->AddChild(m_objects[15]);
    effects->MakeButtonColoured(m_objects[0], kZAMF_ConfirmButtonColour, kZAMF_ConfirmButtonDownColour, this,
        &ZamfDialogs::HideStatsDialog, 0, nullptr, blEffectManager::kDefaultButtonSound);
    m_objects[16] = L_AddText(m_dialogs[0], "UndoButtonText", L_Localized("Undo"), GetTitleFontForDevice(), 0x20, 1,
        nullptr, nullptr, 0xb9);
    m_objects[1]->GetNode()->AddChild(m_objects[16]);
    effects->MakeButtonColoured(m_objects[1], kZAMF_RejectButtonColour, kZAMF_RejectButtonDownColour, this,
        &ZamfDialogs::ResetPendingPoints, 0, nullptr, blEffectManager::kDefaultButtonSound);
    m_objects[17] = L_AddText(m_dialogs[0], "ResetText", L_Localized("Reset All"), GetTitleFontForDevice(), 0x20, 1,
        nullptr, "reset_all_text_marker", 0xbe);

    char text[0x80];
    BlStrPrintf(__FILE__, __LINE__, text, sizeof(text), "");
    m_objects[18] = L_AddText(m_dialogs[0], "AssignmentText", text, GetDefaultFontForDevice(), 0x80, 0, nullptr,
        "assign_points_text_marker", 0xc3);
    m_objects[19] = L_AddText(m_dialogs[0], "MaxAttackText", "", GetDefaultFontForDevice(), 0x20, 0, nullptr,
        "max_attack_text_marker", 0xc7);
    m_objects[20] = L_AddText(m_dialogs[0], "MaxEnergyText", "", GetDefaultFontForDevice(), 0x20, 0, nullptr,
        "max_energy_text_marker", 0xca);
    m_objects[21] = L_AddText(m_dialogs[0], "MaxHealthText", "", GetDefaultFontForDevice(), 0x20, 0, nullptr,
        "max_health_text_marker", 0xcd);
    m_objects[22] = L_AddText(m_dialogs[0], "MaxLuckText", "", GetDefaultFontForDevice(), 0x20, 0, nullptr,
        "max_luck_text_marker", 0xd0);

    // the button user data is the stat (1 attack .. 4 luck), negative to take a point back.
    effects->MakeButton(m_dialogs[0], BlHash("gold_btn"), BlHash("gold_btn_down"), this,
        &ZamfDialogs::RespecSkillPoints, 0, nullptr, 0, 0, blEffectManager::kDefaultButtonSound);
    const char* const buttons[8][2] = {
        {"attack_plus_btn", "attack_plus_btn_down"}, {"attack_minus_btn", "attack_minus_btn_down"},
        {"energy_plus_btn", "energy_plus_btn_down"}, {"energy_minus_btn", "energy_minus_btn_down"},
        {"health_plus_btn", "health_plus_btn_down"}, {"health_minus_btn", "health_minus_btn_down"},
        {"luck_plus_btn", "luck_plus_btn_down"}, {"luck_minus_btn", "luck_minus_btn_down"},
    };
    for (int i = 0; i < 8; i++) {
        intptr_t stat = (i / 2 + 1) * ((i & 1) ? -1 : 1);
        effects->MakeButton(m_dialogs[0], BlHash(buttons[i][0]), BlHash(buttons[i][1]), this,
            &ZamfDialogs::ModifyStatPoints, 0, (void*)stat, 0, 0, blEffectManager::kDefaultButtonSound);
    }
    ResetPendingPoints(nullptr);
}

// 002cb428: only the stats dialog (1) shows anything; 2 and 3 do nothing.
void ZamfDialogs::ShowDialog(u32 type)
{
    if (type != 2 && type != 3 && type == kDialogStats) {
        ShowStatsDialog();
        m_dialogs[0]->SetTouchable(1);
        m_pActive = m_dialogs[0];
    }
}

// 002cb480
void ZamfDialogs::ShowStatsDialog()
{
    blSceneObject* dialog = m_dialogs[0];
    IGame::GetGrandParent()->GetNode()->AddChild(dialog);
    dialog->SetAnimState(blSceneObject::kBl2DAnimState0, BlHash("ambient"), 0);
    blVec2 centre = BlRect_GetCenter(BlGraphics_GetScreenRect());
    dialog->SetPosition(centre.x, centre.y);
    dialog->SetRenderDepth((blSceneObject::ERenderDepth_Level)3);
    dialog->SetVisible(1);
    if (dialog->IsFlippedY() == 0)
        dialog->FlipY();
    ResetPendingPoints(nullptr);
    blSingleton<blEventManager>::Instance()->PushExclusivetouch(dialog->GetUniqueID());
}

// 002cb54c: "not enough" popup with a store button (or a plain OK popup inside the store).
void ZamfDialogs::ShowNotEnoughDialog(u32 type, u32 amount)
{
    blPopup* popup = blSingleton<blPopup>::Instance();
    DPlayer* player = blSingleton<EpisodeManager>::Instance()->GetPlayer();
    const char* format = L_Localized("You don't have enough %s, you need %u more.");
    const char* name = nullptr;
    char title[0x20];
    char message[0x80];
    char cancel[0x80];
    char getMore[0x80];
    BlStrCpy(title, L_Localized("Not enough "), sizeof(title));
    BlStrCpy(cancel, L_Localized("Cancel"), sizeof(cancel));
    BlStrCpy(getMore, L_Localized("Get More"), sizeof(getMore));
    blPopup::PopUpInformation info;
    u32 have; // unset for an unknown type, as in the original
    blPopup::EPopUpType popupType;
    if (type == 1) {
        have = player->GetAttributeValue(ICharacter::kAttributeCash);
        name = L_GetCashName();
        popupType = (blPopup::EPopUpType)0xb;
    } else if (type == 0) {
        have = *blSingleton<EpisodeManager>::Instance()->GetCurrentGold();
        name = L_GetGoldName();
        popupType = (blPopup::EPopUpType)0xc;
    } else if (type == 2) {
        have = player->GetAttributeValue(ICharacter::kAttributeEnergy);
        name = L_GetEnergyName();
        popupType = (blPopup::EPopUpType)0xd;
    }
    // any other type leaves the name null and the rest unset, as in the original.
    BlStrCat(title, name, sizeof(title));
    BlStrPrintf(__FILE__, __LINE__, message, sizeof(message), format, name, amount - have);
    GetApp();
    if (ZombieGame::InIAPState()) {
        popup->ShowOKPopup(title, message);
    } else {
        GetApp();
        if (ZombieGame::InGameplayState())
            blPopup::SetOption1Callback(&info, this, &ZamfDialogs::StorePushCallback, (void*)(uintptr_t)type);
        else
            blPopup::SetOption1Callback(&info, this, &ZamfDialogs::StoreSwitchCallback, (void*)(uintptr_t)type);
        BlStrCpy(info.title, title, sizeof(info.title));
        BlStrCpy(info.text, message, sizeof(info.text));
        BlStrCpy(info.option1Text, getMore, sizeof(info.option1Text));
        popup->ShowPopup(popupType, &info);
    }
}

// 002cb8ac
void ZamfDialogs::Hide(blEvent*)
{
    m_dialogs[0]->SetVisible(0);
    m_dialogs[1]->SetVisible(0);
    IGame::GetGrandParent()->GetNode()->RemoveChild(m_pActive);
    m_pActive = nullptr;
    for (u32 i = 0xb; i <= 0xe; i++)
        m_objects[i]->RemoveAllRegisteredParents();
}

// 002cb968
void ZamfDialogs::HideStatsDialog(blEvent* event)
{
    if (m_dirty != 0)
        CommitStatPoints(event);
    Hide(event);
}

// 002cb990: the button's user data is the stat, negative to take a point back.
void ZamfDialogs::ModifyStatPoints(blEvent* event)
{
    DPlayer* player = blSingleton<EpisodeManager>::Instance()->GetPlayer();
    if (player == nullptr)
        return;
    int data = (int)(intptr_t)event->m_pUserData;
    int sign = data > 0 ? 1 : -1;
    u32 stat = BlAbs(data);
    u32 attack = player->GetAttributeValue(ICharacter::kAttributeStatAttack) + m_pending[1];
    u32 energy = player->GetAttributeValue(ICharacter::kAttributeStatEnergy) + m_pending[2];
    u32 health = player->GetAttributeValue(ICharacter::kAttributeStatHealth) + m_pending[3];
    u32 luck = player->GetAttributeValue(ICharacter::kAttributeStatLuck) + m_pending[4];
    u32 current = 0;
    switch (stat) {
    case 1:
        current = attack;
        break;
    case 2:
        current = energy;
        break;
    case 3:
        current = health;
        break;
    case 4:
        current = luck;
        break;
    }
    if (sign > 0) {
        if (m_points != 0 && current < kMaxStatPoints) {
            m_pending[stat]++;
            m_points--;
            m_dirty = 1;
        }
    } else if (m_pending[stat] != 0) {
        m_pending[stat]--;
        m_points++;
        m_dirty = 1;
    }
    RefreshStatAssignmentUI();
}

// 002cbb44: the bars show the committed points; the pending ones carry a stat bar animation each.
void ZamfDialogs::RefreshStatAssignmentUI()
{
    blEffectManager* effects = blSingleton<blEffectManager>::Instance();
    DPlayer* player = blSingleton<EpisodeManager>::Instance()->GetPlayer();
    if (player == nullptr)
        return;
    char text[0x80];
    for (u32 i = 0xb; i <= 0xe; i++)
        m_objects[i]->RemoveAllRegisteredParents();
    for (u32 i = 1; i < 0x15; i++) {
        BlStrPrintf(__FILE__, __LINE__, text, sizeof(text), "attack_bar%u", i);
        m_dialogs[0]->HideBl2DSprite(BlHash(text));
        BlStrPrintf(__FILE__, __LINE__, text, sizeof(text), "energy_bar%u", i);
        m_dialogs[0]->HideBl2DSprite(BlHash(text));
        BlStrPrintf(__FILE__, __LINE__, text, sizeof(text), "health_bar%u", i);
        m_dialogs[0]->HideBl2DSprite(BlHash(text));
        BlStrPrintf(__FILE__, __LINE__, text, sizeof(text), "luck_bar%u", i);
        m_dialogs[0]->HideBl2DSprite(BlHash(text));
    }
    u32 attack = player->GetAttributeValue(ICharacter::kAttributeStatAttack);
    u32 energy = player->GetAttributeValue(ICharacter::kAttributeStatEnergy);
    u32 health = player->GetAttributeValue(ICharacter::kAttributeStatHealth);
    u32 luck = player->GetAttributeValue(ICharacter::kAttributeStatLuck);
    u32 attackTotal = m_pending[1] + attack;
    u32 energyTotal = m_pending[2] + energy;
    u32 healthTotal = m_pending[3] + health;
    u32 luckTotal = m_pending[4] + luck;

    // the health plus button follows the energy total and the energy plus button the health total, as in the
    // original.
    if (attackTotal < kMaxStatPoints)
        effects->EnableButton(m_dialogs[0], BlHash("attack_plus_btn"));
    else
        effects->DisableButton(m_dialogs[0], BlHash("attack_plus_btn"), 1);
    if (energyTotal < kMaxStatPoints)
        effects->EnableButton(m_dialogs[0], BlHash("health_plus_btn"));
    else
        effects->DisableButton(m_dialogs[0], BlHash("health_plus_btn"), 1);
    if (healthTotal < kMaxStatPoints)
        effects->EnableButton(m_dialogs[0], BlHash("energy_plus_btn"));
    else
        effects->DisableButton(m_dialogs[0], BlHash("energy_plus_btn"), 1);
    if (luckTotal < kMaxStatPoints)
        effects->EnableButton(m_dialogs[0], BlHash("luck_plus_btn"));
    else
        effects->DisableButton(m_dialogs[0], BlHash("luck_plus_btn"), 1);
    if (m_points == 0) {
        effects->DisableButton(m_dialogs[0], BlHash("attack_plus_btn"), 1);
        effects->DisableButton(m_dialogs[0], BlHash("health_plus_btn"), 1);
        effects->DisableButton(m_dialogs[0], BlHash("energy_plus_btn"), 1);
        effects->DisableButton(m_dialogs[0], BlHash("luck_plus_btn"), 1);
    }
    bool none;
    if (m_pending[1] == 0 && m_pending[2] == 0 && m_pending[3] == 0 && m_pending[4] == 0)
        none = true;
    else
        none = false;
    if (none)
        m_objects[1]->SetVisible(0);
    else
        m_objects[1]->SetVisible(1);
    if (attackTotal == attack)
        effects->DisableButton(m_dialogs[0], BlHash("attack_minus_btn"), 1);
    else
        effects->EnableButton(m_dialogs[0], BlHash("attack_minus_btn"));
    if (healthTotal == health)
        effects->DisableButton(m_dialogs[0], BlHash("health_minus_btn"), 1);
    else
        effects->EnableButton(m_dialogs[0], BlHash("health_minus_btn"));
    if (energyTotal == energy)
        effects->DisableButton(m_dialogs[0], BlHash("energy_minus_btn"), 1);
    else
        effects->EnableButton(m_dialogs[0], BlHash("energy_minus_btn"));
    if (luckTotal == luck)
        effects->DisableButton(m_dialogs[0], BlHash("luck_minus_btn"), 1);
    else
        effects->EnableButton(m_dialogs[0], BlHash("luck_minus_btn"));

    BlStrPrintf(__FILE__, __LINE__, text, sizeof(text), L_Localized("You have %u stat points to assign"), m_points);
    m_objects[18]->SetText(text, sizeof(text), __FILE__, __LINE__);
    BlStrPrintf(__FILE__, __LINE__, text, sizeof(text), "%u",
        player->GetAttributeValue(ICharacter::kAttributeAttack) + m_pending[1]);
    m_objects[19]->SetText(text, sizeof(text), __FILE__, __LINE__);
    BlStrPrintf(__FILE__, __LINE__, text, sizeof(text), "%u",
        player->GetAttributeValue(ICharacter::kAttributeMaxEnergy) + m_pending[2]);
    m_objects[20]->SetText(text, sizeof(text), __FILE__, __LINE__);
    BlStrPrintf(__FILE__, __LINE__, text, sizeof(text), "%u",
        player->GetAttributeValue(ICharacter::kAttributeMaxHealth) + m_pending[3]);
    m_objects[21]->SetText(text, sizeof(text), __FILE__, __LINE__);
    BlStrPrintf(__FILE__, __LINE__, text, sizeof(text), "%u",
        player->GetAttributeValue(ICharacter::kAttributeLuck) + m_pending[4]);
    m_objects[22]->SetText(text, sizeof(text), __FILE__, __LINE__);

    const char* const formats[4] = {"attack_bar%u", "energy_bar%u", "health_bar%u", "luck_bar%u"};
    const u32 totals[4] = {attackTotal, energyTotal, healthTotal, luckTotal};
    const u32 committed[4] = {attack, energy, health, luck};
    for (u32 s = 0; s < 4; s++) {
        for (u32 i = 1; i <= totals[s]; i++) {
            BlStrPrintf(__FILE__, __LINE__, text, sizeof(text), formats[s], i);
            m_dialogs[0]->ShowBl2DSprite(BlHash(text), 0);
            if (i > committed[s])
                blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(m_dialogs[0], BlHash(text),
                    m_objects[0xb + s]);
        }
    }
}

// 002cc734: drops the pending points and redraws from the player's stats.
void ZamfDialogs::ResetPendingPoints(blEvent*)
{
    DPlayer* player = blSingleton<EpisodeManager>::Instance()->GetPlayer();
    if (player == nullptr)
        return;
    char text[0x80];
    for (u32 i = 0xb; i <= 0xe; i++)
        m_objects[i]->RemoveAllRegisteredParents();
    for (u32 i = 1; i < 0x15; i++) {
        BlStrPrintf(__FILE__, __LINE__, text, sizeof(text), "attack_bar%u", i);
        m_dialogs[0]->HideBl2DSprite(BlHash(text));
        m_dialogs[0]->ColourBl2DSprite(BlHash(text), kStats_AttackColour);
        BlStrPrintf(__FILE__, __LINE__, text, sizeof(text), "energy_bar%u", i);
        m_dialogs[0]->HideBl2DSprite(BlHash(text));
        m_dialogs[0]->ColourBl2DSprite(BlHash(text), kStats_EnergyColour);
        BlStrPrintf(__FILE__, __LINE__, text, sizeof(text), "health_bar%u", i);
        m_dialogs[0]->HideBl2DSprite(BlHash(text));
        m_dialogs[0]->ColourBl2DSprite(BlHash(text), kStats_HealthColour);
        BlStrPrintf(__FILE__, __LINE__, text, sizeof(text), "luck_bar%u", i);
        m_dialogs[0]->HideBl2DSprite(BlHash(text));
        m_dialogs[0]->ColourBl2DSprite(BlHash(text), kStats_LuckColour);
    }
    u32 attack = player->GetAttributeValue(ICharacter::kAttributeStatAttack);
    u32 energy = player->GetAttributeValue(ICharacter::kAttributeStatEnergy);
    u32 health = player->GetAttributeValue(ICharacter::kAttributeStatHealth);
    u32 luck = player->GetAttributeValue(ICharacter::kAttributeStatLuck);
    for (u32 i = 1; i <= attack; i++) {
        BlStrPrintf(__FILE__, __LINE__, text, sizeof(text), "attack_bar%u", i);
        m_dialogs[0]->ShowBl2DSprite(BlHash(text), 0);
    }
    for (u32 i = 1; i <= energy; i++) {
        BlStrPrintf(__FILE__, __LINE__, text, sizeof(text), "energy_bar%u", i);
        m_dialogs[0]->ShowBl2DSprite(BlHash(text), 0);
    }
    for (u32 i = 1; i <= health; i++) {
        BlStrPrintf(__FILE__, __LINE__, text, sizeof(text), "health_bar%u", i);
        m_dialogs[0]->ShowBl2DSprite(BlHash(text), 0);
    }
    for (u32 i = 1; i <= luck; i++) {
        BlStrPrintf(__FILE__, __LINE__, text, sizeof(text), "luck_bar%u", i);
        m_dialogs[0]->ShowBl2DSprite(BlHash(text), 0);
    }
    m_points = player->GetNumSkillPoints();
    BlMemZero(&m_pending, 0x14);
    m_dirty = 0;
    RefreshStatAssignmentUI();
}

// 002ccbf0: asks to reset the spent points for one gold.
void ZamfDialogs::RespecSkillPoints(blEvent*)
{
    CharacterBase* character = blSingleton<EpisodeManager>::Instance()->GetPlayer()->As<CharacterBase>(nullptr);
    blPopup* popup = blSingleton<blPopup>::Instance();
    char text[0x80];
    blPopup::PopUpInformation info;
    if (character->HasSpentSkillPoints() == 0) {
        BlStrPrintf(__FILE__, __LINE__, text, sizeof(text),
            L_Localized("You do not have skill points, or have not used any. No gold has been spent. "));
        popup->ShowOKPopup(L_Localized("Cannot Reset"), text);
    } else {
        BlStrPrintf(__FILE__, __LINE__, text, sizeof(text),
            L_Localized("Are you sure you want to reset your skills for 1 gold?"));
        blPopup::SetOption1Callback(&info, this, &ZamfDialogs::OnResetStats, nullptr);
        BlStrCpy(info.title, L_Localized("Reset Skills"), 0x20);
        BlStrCpy(info.text, text, 0x100);
        blSingleton<blPopup>::Instance()->ShowPopup((blPopup::EPopUpType)1, &info);
    }
}

// 002ccde8: spends a gold, commits what is pending, then gives every spent point back.
void ZamfDialogs::OnResetStats(blEvent* event)
{
    DPlayer* player = blSingleton<EpisodeManager>::Instance()->GetPlayer();
    CharacterBase* character = player->As<CharacterBase>(nullptr);
    if (player->Spend(0, 1) == 4) {
        blSingleton<ZamfDialogs>::Instance()->ShowNotEnoughDialog(0, 1); // port: gold; the original's 4 crashes
        return;
    }
    CommitStatPoints(event);
    int attack = player->GetAttributeValue(ICharacter::kAttributeStatAttack);
    int energy = player->GetAttributeValue(ICharacter::kAttributeStatEnergy);
    int health = player->GetAttributeValue(ICharacter::kAttributeStatHealth);
    int luck = player->GetAttributeValue(ICharacter::kAttributeStatLuck);
    character->ResetStats();
    int attackAfter = player->GetAttributeValue(ICharacter::kAttributeStatAttack);
    int energyAfter = player->GetAttributeValue(ICharacter::kAttributeStatEnergy);
    int healthAfter = player->GetAttributeValue(ICharacter::kAttributeStatHealth);
    int luckAfter = player->GetAttributeValue(ICharacter::kAttributeStatLuck);
    player->SetSkillPoints((attack + energy + health + luck) - (attackAfter + energyAfter + healthAfter + luckAfter) +
        m_points);
    ResetPendingPoints(event);
}

// 002ccf30
void ZamfDialogs::CommitStatPoints(blEvent*)
{
    DPlayer* player = blSingleton<EpisodeManager>::Instance()->GetPlayer();
    CharacterBase* character = player->As<CharacterBase>(nullptr);
    bool none;
    if (m_pending[1] == 0 && m_pending[2] == 0 && m_pending[3] == 0 && m_pending[4] == 0)
        none = true;
    else
        none = false;
    if (none) {
        m_dirty = 0;
        return;
    }
    character->ModifyAttribute(ICharacter::kAttributeStatAttack, m_pending[1], 0);
    character->ModifyAttribute(ICharacter::kAttributeStatEnergy, m_pending[2], 0);
    character->ModifyAttribute(ICharacter::kAttributeStatHealth, m_pending[3], 0);
    character->ModifyAttribute(ICharacter::kAttributeStatLuck, m_pending[4], 0);
    player->SetSkillPoints(m_points);
    m_dirty = 0;
}

// 002cd060: the settings dialog's check boxes.
void ZamfDialogs::TouchSprite(blEvent* event)
{
    u32 sprite = static_cast<bl2dSceneSpriteEvent*>(event)->m_sprite;
    if (sprite == (u32)BlHash("allow_invite_box") && m_allowInvite == 0) {
        m_dialogs[1]->ShowBl2DSprite(BlHash("check_mark"), 0);
        m_allowInvite = 1;
    }
    sprite = static_cast<bl2dSceneSpriteEvent*>(event)->m_sprite;
    if (sprite == (u32)BlHash("boot_player_box") && m_bootPlayer == 0) {
        m_dialogs[1]->ShowBl2DSprite(BlHash("x_mark"), 0);
        m_bootPlayer = 1;
    }
    sprite = static_cast<bl2dSceneSpriteEvent*>(event)->m_sprite;
    if (sprite == (u32)BlHash("check_mark") && m_allowInvite != 0) {
        m_dialogs[1]->HideBl2DSprite(BlHash("check_mark"));
        m_allowInvite = 0;
    }
    sprite = static_cast<bl2dSceneSpriteEvent*>(event)->m_sprite;
    if (sprite == (u32)BlHash("x_mark") && m_bootPlayer != 0) {
        m_dialogs[1]->HideBl2DSprite(BlHash("x_mark"));
        m_bootPlayer = 0;
    }
}

// 002cd1cc
void ZamfDialogs::StoreSwitchCallback(blEvent* event)
{
    GetApp()->OpenStore((u32)(uintptr_t)event->m_pUserData, 1);
}

// 002cd1f4
void ZamfDialogs::StorePushCallback(blEvent* event)
{
    u32 type = (u32)(uintptr_t)event->m_pUserData;
    const char* name;
    if (type == 1)
        name = "Pop_GetMoreCash";
    else if (type == 0)
        name = "Pop_GetMoreGold";
    else if (type == 2)
        name = "Pop_GetMoreEnergy";
    else
        name = "INVALID_GETMORE_EVENT";
    LogPlayerGoalEvent(name, nullptr, kBlFlurryValInt, nullptr);
    GetApp()->OpenStore(type, 0);
}

// 002cd270
void ZamfDialogs::OnTouchStatsMoreInfo(blEvent*)
{
    m_dialogs[0]->SetAnimState(blSceneObject::kBl2DAnimState0, BlHash("description ambient"), 0);
}

// 002cd2a8
void ZamfDialogs::OnTouchStatsBackBtn(blEvent*)
{
    m_dialogs[0]->SetAnimState(blSceneObject::kBl2DAnimState0, BlHash("ambient"), 0);
}
