// the stats screen: spends skill points (with a button animation), resets them for gold, and opens the inventory
// or the customization screen.
#include "state_player_stats.h"

#include "Decomp.h"
#include "bl_graphics.h"
#include "decorator_player.h"
#include "default_hud.h"
#include "enemy_hud.h"
#include "episode_manager.h"
#include "event_hud.h"
#include "global.h"
#include "item_components.h"
#include "promo_hud.h"
#include "state_customization.h"
#include "state_inventory.h"
#include "todo_hud.h"
#include "zamf_utilities.h"
#include "bloo/bl_effectmanager.h"
#include "bloo/bl_hudmanager.h"
#include "bloo/bl_objectmanager.h"
#include "bloo/bl_popup.h"
#include "bloo/bl_rendermanager.h"
#include "bloo/bl_scenenode.h"
#include "bloo/bl_sceneobject.h"
#include "bloo/bl_soundmanager.h"
#include "bloo/bl_stringmanager.h"
#include "bloo/bl_tweener.h"

// 00262290 (00262250 base object)
PlayerStatusState::PlayerStatusState()
{
    m_pScene = nullptr;
    m_totalSkillPoints = 0;
}

// 00262314 (002622e0 base object)
PlayerStatusState::~PlayerStatusState() {}

// 0026236c (00262350 thunk)
void PlayerStatusState::Init()
{
    LoadResources();
    SetButtonState(kStatAll, 1);
    SetSkillPoints(kStatAll, 0);
    UpdateUnusedSkillPoint(1);
    m_pScene->SetFade(1.0f);
    blSingleton<blTweener>::Instance()
        ->AddTween(m_pScene, kZAMF_LocationFadeDurationMS, (blTweener::ETweenProgress_Style)0)
        ->TweenFade(0.0f);
    blSingleton<EpisodeManager>::Instance()->SetEnteringFullScreenUI(0);
}

// 00262418 (002623fc thunk)
void PlayerStatusState::Cleanup()
{
    blEffectManager* effects = blSingleton<blEffectManager>::Instance();
    blRenderManager* render = blSingleton<blRenderManager>::Instance();
    DPlayer* player = blSingleton<EpisodeManager>::Instance()->GetPlayer()->As<DPlayer>(nullptr);
    if (m_wasFacingLeft != 0)
        player->SetFacing(0);
    blSceneObject* playerScene = player->GetSceneObject();
    render->UnregisterBl2DSpriteReplacement(m_pScene->GetUniqueID(), player->GetSceneObject()->GetUniqueID());
    playerScene->RemoveConstraint(m_pScene->GetUniqueID());
    // faithful: the notice's id is read before the null check
    render->UnregisterBl2DSpriteReplacement(m_pScene->GetUniqueID(), m_pNotice->GetUniqueID());
    if (m_pNotice != nullptr) {
        blSingleton<blObjectManager>::Instance()->PrepareToDelete(m_pNotice);
        m_pNotice = nullptr;
    }
    effects->RemoveButton(m_pScene, BlHash("customize_character_btn"));
    effects->RemoveButton(m_pScene, BlHash("inventory_btn"));
    effects->RemoveButton(m_pScene, BlHash("close_btn_up"));
    effects->RemoveButton(m_pScene, BlHash("energy_btn"));
    effects->RemoveButton(m_pScene, BlHash("attack_btn"));
    effects->RemoveButton(m_pScene, BlHash("health_btn"));
    effects->RemoveButton(m_pScene, BlHash("luck_btn"));
    effects->RemoveButton(m_pScene, BlHash("reset_btn"));
    for (u32 i = 0; i < 10; i++) {
        if (m_texts[i] != nullptr) {
            blSingleton<blObjectManager>::Instance()->PrepareToDelete(m_texts[i]);
            m_texts[i] = nullptr;
        }
    }
    if (m_pScene != nullptr) {
        blSingleton<blObjectManager>::Instance()->PrepareToDelete(m_pScene);
        m_pScene = nullptr;
    }
    render->ClearTextureAtlas(kZAMF_TemporaryAtlas, 1);
}

// 002626cc (002626b0 thunk)
void PlayerStatusState::Pause()
{
    m_pScene->SetVisible(0);
    m_pScene->SetTouchable(0);
}

// 0026270c (002626f0 thunk)
void PlayerStatusState::Resume()
{
    m_pScene->SetVisible(1);
    m_pScene->SetTouchable(1);
}

// 00262754 (00262730 thunk)
void PlayerStatusState::Update(IGame* game)
{
}

// 00262780 (00262760 thunk)
blSceneObject* PlayerStatusState::GetMainScene() const
{
    return m_pScene;
}

// 00262790: the screen, the player on the character marker (turned right), the buttons and the texts.
void PlayerStatusState::LoadResources()
{
    char cost[0x80];
    blStringManager* strings = blSingleton<blStringManager>::Instance();
    blEffectManager* effects = blSingleton<blEffectManager>::Instance();
    blSceneNode* root = IGame::GetGrandParent()->GetNode();
    DPlayer* player = blSingleton<EpisodeManager>::Instance()->GetPlayer()->As<DPlayer>(nullptr);
    blRenderManager* render = blSingleton<blRenderManager>::Instance();
    render->ClearTextureAtlas(kZAMF_TemporaryAtlas, 1);
    m_pScene = blSceneObject::CreateAsBl2D("stats_screen.bl2d", kZAMF_DefaultMaterial, kZAMF_TemporaryAtlas, 0);
    m_pScene->SetAnimState((blSceneObject::EBl2DAnim_State)2, BlHash("ambient"), 0);
    root->AddChild(m_pScene);
    m_pScene->SetTouchable(1);
    m_pScene->FlipY();
    m_pScene->SetRenderDepth((blSceneObject::ERenderDepth_Level)1);
    m_pScene->SetPosition((f32)(BlGraphics_GetScreenWidth() >> 1), (f32)(BlGraphics_GetScreenHeight() >> 1));
    m_wasFacingLeft = player->GetSceneObject()->IsFlippedX() == 0;
    player->SetFacing(1);
    blSceneObject* playerScene = player->GetSceneObject();
    render->RegisterBl2DSpriteReplacement(m_pScene, BlHash("idle_character_marker"), playerScene);
    playerScene->AddConstraint(m_pScene->GetUniqueID(), 1);
    playerScene->SetSubFade(0.0f);
    playerScene->ClearAnimationQueue();
    m_pScene->HideBl2DSprite(BlHash("energy_anim"));
    m_pScene->HideBl2DSprite(BlHash("attack_anim"));
    m_pScene->HideBl2DSprite(BlHash("health_anim"));
    m_pScene->HideBl2DSprite(BlHash("luck_anim"));
    m_pScene->HideBl2DSprite(BlHash("energy_btn_grey"));
    m_pScene->HideBl2DSprite(BlHash("attack_btn_grey"));
    m_pScene->HideBl2DSprite(BlHash("health_btn_grey"));
    m_pScene->HideBl2DSprite(BlHash("luck_btn_grey"));

    effects->MakeButton<PlayerStatusState>(m_pScene, BlHash("close_btn_up"), BlHash("close_btn_down"), this,
        &PlayerStatusState::CloseEvent, 0, nullptr, 0, 0, blEffectManager::kDefaultButtonSound);
    effects->MakeButton<PlayerStatusState>(m_pScene, BlHash("energy_btn"), BlHash("energy_btn_down"), this,
        &PlayerStatusState::OnSkillPointSet, BlHash("energy_btn"), (void*)kStatEnergy, 0, 0,
        blEffectManager::kDefaultButtonSound);
    effects->MakeButton<PlayerStatusState>(m_pScene, BlHash("attack_btn"), BlHash("attack_btn_down"), this,
        &PlayerStatusState::OnSkillPointSet, BlHash("attack_btn"), (void*)kStatAttack, 0, 0,
        blEffectManager::kDefaultButtonSound);
    effects->MakeButton<PlayerStatusState>(m_pScene, BlHash("health_btn"), BlHash("health_btn_down"), this,
        &PlayerStatusState::OnSkillPointSet, BlHash("health_btn"), (void*)kStatHealth, 0, 0,
        blEffectManager::kDefaultButtonSound);
    effects->MakeButton<PlayerStatusState>(m_pScene, BlHash("luck_btn"), BlHash("luck_btn_down"), this,
        &PlayerStatusState::OnSkillPointSet, BlHash("luck_btn"), (void*)kStatLuck, 0, 0,
        blEffectManager::kDefaultButtonSound);
    effects->MakeButton<PlayerStatusState>(m_pScene, BlHash("customize_character_btn"),
        BlHash("customize_character_btn_down"), this, &PlayerStatusState::Customize, 0, nullptr, 0, 0,
        blEffectManager::kDefaultButtonSound);
    effects->MakeButton<PlayerStatusState>(m_pScene, BlHash("inventory_btn"), BlHash("inventory_btn_down"), this,
        &PlayerStatusState::InventoryButton, 0, nullptr, 0, 0, blEffectManager::kDefaultButtonSound);
    effects->MakeButton<PlayerStatusState>(m_pScene, BlHash("reset_btn"), BlHash("reset_btn_down"), this,
        &PlayerStatusState::OnResetPoints, 0, nullptr, 0, 0, blEffectManager::kDefaultButtonSound);

    // the labels
    static const char* const s_labels[][2] = {{"damage_text", "skill_point_damage"},
        {"health_text", "skill_point_health"}, {"energy_text", "skill_point_energy"},
        {"luck_text", "skill_point_luck"}, {"reset_points_text", "skill_point_reset"}};
    for (const auto& label : s_labels) {
        blSceneObject* text = blSceneObject::CreateAsFont(BlHash(label[0]), strings->GetString(BlHash(label[1])),
            GetTitleFontForDevice(), kZAMF_DefaultFontMaterial, 0x80, kBlTextAlignLeft, 1, __FILE__, __LINE__);
        blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(m_pScene, BlHash(label[0]), text);
    }

    // the values: {sprite, initial text, index, align}
    struct SValue {
        const char* sprite;
        const char* text;
        u32 index;
        u32 align;
    };
    static const SValue s_values[] = {{"damage_amount", "999-999", 4, kBlTextAlignLeft},
        {"health_amount", "999", 5, kBlTextAlignLeft}, {"energy_amount", "999 max", 6, kBlTextAlignLeft},
        {"luck_amount", "+100", 7, kBlTextAlignLeft}, {"attack_amount_marker", "0", 0, kBlTextAlignCenter},
        {"health_amount_marker", "0", 2, kBlTextAlignCenter}, {"energy_amount_marker", "0", 1, kBlTextAlignCenter},
        {"luck_amount_marker", "0", 3, kBlTextAlignCenter}, {"points_amount_marker", "points: 0/0", 8,
        kBlTextAlignCenter}};
    for (const SValue& value : s_values) {
        m_texts[value.index] = blSceneObject::CreateAsFont(BlHash(value.sprite), value.text, GetTitleFontForDevice(),
            kZAMF_DefaultFontMaterial, 0x20, (blTextAlign)value.align, 1, __FILE__, __LINE__);
        blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(m_pScene, BlHash(value.sprite),
            m_texts[value.index]);
    }

    BlStrPrintf(__FILE__, __LINE__, cost, 0x80, "");
    BlStrPrintf(__FILE__, __LINE__, cost, 0x80, " #^#RII%u %u", BlHash("mini_gold_icon"),
        player->GetSkillResetCost());
    m_texts[9] = blSceneObject::CreateAsFont(BlHash("currency_amount_marker"), cost, GetTitleFontForDevice(),
        kZAMF_DefaultFontMaterial, 0x20, kBlTextAlignCenter, 1, __FILE__, __LINE__);
    blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(m_pScene,
        BlHash("currency_amount_marker"), m_texts[9]);

    m_pNotice = blSceneObject::CreateAsBl2D("notification_bounce.bl2d", kZAMF_DefaultMaterial, 0,
        GetHudSceneBatchLoaderForDevice());
    SPlayerSaveData* save = blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetSaveData();
    if (save != nullptr && save->numNewCustomizations != 0) {
        blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(m_pScene,
            BlHash("customize_notice_yellow"), m_pNotice);
        m_pScene->ShowBl2DSprite(BlHash("customize_notice_yellow"), 0);
    }
}

// 00263824: the "points: unspent/total" text; with nothing left to spend the stat buttons grey out.
void PlayerStatusState::UpdateUnusedSkillPoint(int recount)
{
    DPlayer* player = blSingleton<EpisodeManager>::Instance()->GetPlayer()->As<DPlayer>(nullptr);
    if (recount == 0) {
        if (player->GetNumSkillPoints() == 0)
            SetButtonState(kStatAll, 0);
    } else {
        m_totalSkillPoints = player->GetNumSkillPoints();
        m_totalSkillPoints += player->GetAttributeValue(ICharacter::kAttributeStatAttack);
        m_totalSkillPoints += player->GetAttributeValue(ICharacter::kAttributeStatEnergy);
        m_totalSkillPoints += player->GetAttributeValue(ICharacter::kAttributeStatHealth);
        m_totalSkillPoints += player->GetAttributeValue(ICharacter::kAttributeStatLuck);
    }
    BlStrPrintf(__FILE__, __LINE__, m_texts[8]->GetFontInfo()->pText, 0x20,
        blSingleton<blStringManager>::Instance()->GetLocalizedString("points: %d/%d", 0x81),
        player->GetNumSkillPoints(), m_totalSkillPoints);
}

// 00263958: damage range (+-10%), health, energy, luck bonus and the reset cost.
void PlayerStatusState::UpdatePlayerStats()
{
    DPlayer* player = blSingleton<EpisodeManager>::Instance()->GetPlayer()->As<DPlayer>(nullptr);
    int attack = player->GetAttributeValue(ICharacter::kAttributeAttack);
    u32 weaponDamage = 0;
    if (player->HasWeaponEquipped()) {
        WeaponComponent* weapon;
        blLevelObject* item = player->GetEquippedItem((DPlayer::EPlayerEquip_Type)0);
        if (item == nullptr)
            weapon = static_cast<WeaponComponent*>(
                player->GetEquippedItem((DPlayer::EPlayerEquip_Type)1)->GetComponent(kWeaponComponent_Name));
        else
            weapon = static_cast<WeaponComponent*>(item->GetComponent(kWeaponComponent_Name));
        weaponDamage = weapon->GetAttributes()->unknown00;
    }
    u32 low = (u32)((f64)(weaponDamage + attack) * 0.9);
    u32 high = (u32)((f64)(weaponDamage + attack) * 1.1);
    BlStrPrintf(__FILE__, __LINE__, m_texts[4]->GetFontInfo()->pText, 0x20, "%u-%u", low, high);
    BlStrPrintf(__FILE__, __LINE__, m_texts[5]->GetFontInfo()->pText, 0x20, "%u",
        player->GetAttributeValue(ICharacter::kAttributeMaxHealth));
    BlStrPrintf(__FILE__, __LINE__, m_texts[6]->GetFontInfo()->pText, 0x20, "%u",
        player->GetAttributeValue(ICharacter::kAttributeMaxEnergy));
    f32 luck = player->GetAttributeValueF(ICharacter::kAttributeLuck, 1);
    BlStrPrintf(__FILE__, __LINE__, m_texts[7]->GetFontInfo()->pText, 0x20, "+%g%s", (f64)luck, "%");
    BlStrPrintf(__FILE__, __LINE__, m_texts[9]->GetFontInfo()->pText, 0x20, " #^#RII%u %u", BlHash("mini_gold_icon"),
        player->GetSkillResetCost());
    if (player->GetAttributeValue(ICharacter::kAttributeHealth) >
        player->GetAttributeValue(ICharacter::kAttributeMaxHealth))
        player->SetAttribute(ICharacter::kAttributeHealth, player->GetAttributeValue(ICharacter::kAttributeMaxHealth));
    ((DefaultHud*)blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_DefaultHud))->Refresh();
}

// 00263cb8: assign spends a point on the stat; otherwise kStatAll redraws every stat (and greys out maxed ones).
void PlayerStatusState::SetSkillPoints(EPlayerStatID stat, int assign)
{
    DPlayer* player = blSingleton<EpisodeManager>::Instance()->GetPlayer()->As<DPlayer>(nullptr);
    if (assign == 0) {
        if (stat == kStatAll) {
            for (u32 i = kStatAttack; i < kStatAll; i++) {
                u32 value = player->GetAttributeValue((ICharacter::ECharacterAttribute_Type)i);
                BlStrPrintf(__FILE__, __LINE__, m_texts[i - kStatAttack]->GetFontInfo()->pText, 0x20, "%d", value);
                player->SetAttribute((ICharacter::ECharacterAttribute_Type)i, value);
                if (value >= player->GetMaxSkill())
                    SetButtonState(i, 0);
            }
        }
    } else {
        if (player->AssignSkillPoints(stat) != 0)
            SetButtonState(stat, 0);
        BlStrPrintf(__FILE__, __LINE__, m_texts[stat - kStatAttack]->GetFontInfo()->pText, 0x20, "%d",
            player->GetAttributeValue((ICharacter::ECharacterAttribute_Type)stat));
    }
    UpdatePlayerStats();
    UpdateUnusedSkillPoint(0);
}

// 00263e38
void PlayerStatusState::DoBtnAnimation(u32 sprite)
{
    m_pScene->SetTouchable(0);
    m_pScene->SetAnimState((blSceneObject::EBl2DAnim_State)0, BlHash("btn_animations"), 0);
    m_pScene->AddEventCallback<PlayerStatusState>(0x12c, this, &PlayerStatusState::OnAnimationEnd, nullptr);
    m_pScene->ShowBl2DSprite(sprite, 0);
}

// 00263ebc: a disabled stat shows its grey sprite over the button. any other id sets all four.
void PlayerStatusState::SetButtonState(u32 stat, int enabled)
{
    char button[0x20];
    char grey[0x20];
    blEffectManager* effects = blSingleton<blEffectManager>::Instance();
    const char* name;
    switch (stat) {
    case kStatAttack:
        name = "attack";
        break;
    case kStatEnergy:
        name = "energy";
        break;
    case kStatHealth:
        name = "health";
        break;
    case kStatLuck:
        name = "luck";
        break;
    default:
        for (u32 i = kStatAttack; i < kStatAll; i++)
            SetButtonState(i, enabled);
        return;
    }
    BlStrPrintf(__FILE__, __LINE__, button, 0x20, "%s_btn", name);
    BlStrPrintf(__FILE__, __LINE__, grey, 0x20, "%s_btn_grey", name);
    if (enabled == 0) {
        m_pScene->ShowBl2DSprite(BlHash(grey), 0);
        effects->DisableButton(BlHash(button), 1);
    } else {
        m_pScene->HideBl2DSprite(BlHash(grey));
        effects->EnableButton(BlHash(button));
    }
    BlMemZero(button, 0x20);
    BlMemZero(grey, 0x20);
}

// 0026411c
void PlayerStatusState::CloseEvent(blEvent* event)
{
    blSingleton<blPopup>::Instance()->HidePopup();
    blSingleton<EpisodeManager>::Instance()->SetEnteringFullScreenUI(1);
    blSingleton<blTweener>::Instance()
        ->AddTween(m_pScene, kZAMF_LocationFadeDurationMS, (blTweener::ETweenProgress_Style)0)
        ->TweenFade(1.0f)
        ->WithCallback(&blStateManager::PopTransitionCallback, nullptr);
    DefaultHud* defaultHud = (DefaultHud*)blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_DefaultHud);
    if (defaultHud != nullptr)
        defaultHud->SlideHudIn();
    TodoHud* todoHud = (TodoHud*)blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_TodoHud);
    if (todoHud != nullptr)
        todoHud->SlideHudIn();
    EnemyHud* enemyHud = (EnemyHud*)blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_EnemyHud);
    if (enemyHud != nullptr)
        enemyHud->SlideHudIn();
    EventHud* eventHud = (EventHud*)blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_EventHud);
    if (eventHud != nullptr)
        eventHud->SlideIn();
    PromoHud* promoHud = (PromoHud*)blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_PromoHud);
    if (promoHud != nullptr)
        promoHud->SlideIn();
}

// 00264270
void PlayerStatusState::InventoryButton(blEvent* event)
{
    InventoryState* inventory = blSingleton<InventoryState>::Instance();
    blSingleton<blTweener>::Instance()
        ->AddTween(m_pScene, kZAMF_LocationFadeDurationMS, (blTweener::ETweenProgress_Style)0)
        ->TweenFade(1.0f)
        ->WithCallback(&blStateManager::ChangeTransitionCallback, inventory);
}

// 002642dc
void PlayerStatusState::Customize(blEvent* event)
{
    CustomizationState* customization = blSingleton<CustomizationState>::Instance();
    blSingleton<blTweener>::Instance()
        ->AddTween(m_pScene, kZAMF_LocationFadeDurationMS, (blTweener::ETweenProgress_Style)0)
        ->TweenFade(1.0f)
        ->WithCallback(&blStateManager::ChangeTransitionCallback, customization);
}

// 00264348: nothing spent, not enough gold (offers the store), or a confirm popup.
void PlayerStatusState::OnResetPoints(blEvent* event)
{
    DPlayer* player = blSingleton<EpisodeManager>::Instance()->GetPlayer()->As<DPlayer>(nullptr);
    blStringManager* strings = blSingleton<blStringManager>::Instance();
    blPopup* popup = blSingleton<blPopup>::Instance();
    blPopup::PopUpInformation info;
    if (player->HasSpentSkillPoints() == 0) {
        info.type = (blPopup::EPopUpType)0;
        BlStrCpy(info.text, strings->GetString(BlHash("skill_point_no_reset_body")), 0x100);
        BlStrCpy(info.title, strings->GetString(BlHash("skill_point_no_reset_title")), 0x80);
        popup->ShowPopup((blPopup::EPopUpType)0, &info);
    } else if (!blSingleton<EpisodeManager>::Instance()->HasGold(player->GetSkillResetCost())) {
        info.type = (blPopup::EPopUpType)0xc;
        BlStrPrintf(__FILE__, __LINE__, info.text, 0x204, strings->GetString(BlHash("not_enough_currency_body")),
            blSingleton<blStringManager>::Instance()->GetLocalizedString("gold", 0x81));
        BlStrCpy(info.title, strings->GetString(BlHash("not_enough_currency_title")), 0x80);
        blSingleton<blPopup>::Instance()->SetOption1Callback<EpisodeManager>(&info,
            blSingleton<EpisodeManager>::Instance(), &EpisodeManager::OpenInAppStore, nullptr);
        blSingleton<blPopup>::Instance()->SetOption2Callback<EpisodeManager>(&info,
            blSingleton<EpisodeManager>::Instance(), &EpisodeManager::OpenInAppStore, nullptr);
        popup->ShowPopup((blPopup::EPopUpType)0xc, &info);
    } else {
        info.type = (blPopup::EPopUpType)1;
        BlStrCpy(info.option2Text, strings->GetString(BlHash("inventory_button_cancel")), 0x80);
        BlStrCpy(info.option1Text, strings->GetString(BlHash("skill_point_confirm")), 0x80);
        BlStrCpy(info.text, strings->GetString(BlHash("skill_point_body")), 0x204);
        BlStrCpy(info.title, strings->GetString(BlHash("skill_point_title")), 0x80);
        popup->SetOption1Callback<PlayerStatusState>(&info, this, &PlayerStatusState::OnMenuConfirm, nullptr);
        popup->ShowPopup((blPopup::EPopUpType)1, &info);
    }
}

// 00264760: the stat id is the button's user data.
void PlayerStatusState::OnSkillPointSet(blEvent* event)
{
    blSingleton<blSoundManager>::Instance()->Play(BlHash("ZAMF_SkillPoint.wav"), 0, 1);
    EPlayerStatID stat = (EPlayerStatID)(uintptr_t)event->m_pUserData;
    switch (stat) {
    case kStatAttack:
        DoBtnAnimation(BlHash("attack_anim"));
        break;
    case kStatEnergy:
        DoBtnAnimation(BlHash("energy_anim"));
        break;
    case kStatHealth:
        DoBtnAnimation(BlHash("health_anim"));
        break;
    case kStatLuck:
        DoBtnAnimation(BlHash("luck_anim"));
        break;
    default:
        return;
    }
    SetSkillPoints(stat, 1);
}

// 00264838
void PlayerStatusState::OnAnimationEnd(blEvent* event)
{
    m_pScene->SetTouchable(1);
    m_pScene->RemoveEventCallback<PlayerStatusState>(0x12c, this, &PlayerStatusState::OnAnimationEnd);
    m_pScene->SetAnimState((blSceneObject::EBl2DAnim_State)0, BlHash("ambient"), 0);
    m_pScene->HideBl2DSprite(BlHash("energy_anim"));
    m_pScene->HideBl2DSprite(BlHash("attack_anim"));
    m_pScene->HideBl2DSprite(BlHash("health_anim"));
    m_pScene->HideBl2DSprite(BlHash("luck_anim"));
}

// 00264918: pays for the reset.
void PlayerStatusState::OnMenuConfirm(blEvent* event)
{
    DPlayer* player = blSingleton<EpisodeManager>::Instance()->GetPlayer()->As<DPlayer>(nullptr);
    blSingleton<EpisodeManager>::Instance()->RemGold(player->GetSkillResetCost());
    player->ResetSkillPoints();
    SetSkillPoints(kStatAll, 0);
    SetButtonState(kStatAll, 1);
}

// 00264998 (00264978 thunk)
int PlayerStatusState::HandleBackKey()
{
    CloseEvent(nullptr);
    return 1;
}
