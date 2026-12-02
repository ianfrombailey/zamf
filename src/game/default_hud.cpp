#include "default_hud.h"
#include "PortConfig.h"
#include "Decomp.h"
#include "decorator_player.h"
#include "episode_manager.h"
#include "global.h"
#include "zamf_quests.h"
#include "safehouse.h"
#include "bloo/bl_stringmanager.h"
#include "hud_element_types.h"
#include "zombie_game.h"
#include "bloo/bl_hudmanager.h"
#include "zf_eventmanager.h"
#include "bl_graphics.h"
#include "bloo/bl_soundmanager.h"
#include "zf_chatcontroller.h"
#include "zf_combatcontroller.h"
#include "bl_commandbuffer.h"
#include "bl_func.h"
#include "bloo/bl_timer.h"
#include "bl_resourcemgr.h"
#include "bl_sessionm.h"
#include "bloo/bl_effectmanager.h"
#include "bloo/bl_hudelements.h"
#include "bloo/bl_popup.h"
#include "bloo/bl_rendermanager.h"
#include "bloo/bl_sceneobject.h"
#include "bloo/bl_tweener.h"

// port: the cash and gold "+" buttons open the real money store, which the earn-only ports leave out. the buttons
// wrap the whole hud scene, so only their sprites are hidden.
static void L_HideRealMoneyButtons(blGuardedArray<CWrappedButtonElement*, 7>& buttons, blSceneObject* hud)
{
    if (PortConfig_RealMoneyStore())
        return;
    buttons[2]->Disable(1);
    buttons[3]->Disable(1);
    hud->HideBl2DSprite(BlHash("add_cash_button_up"));
    hud->HideBl2DSprite(BlHash("add_cash_button_down"));
    hud->HideBl2DSprite(BlHash("add_gold_button_up"));
    hud->HideBl2DSprite(BlHash("add_gold_button_down"));
}

// 00197cd0
DefaultHud::DefaultHud()
{
    m_storeOpened = 0;
    m_showTimer = 0;
    m_timer = 0.0f;
    m_slidingOut = 0;
    SetID(kZAMF_DefaultHud);
}

// 00197d40 (00197d80 deleting)
DefaultHud::~DefaultHud() {}

// a hud font: an empty text of the size.
static blSceneObject* L_Font(const char* id, const char* text, u32 font, u32 size, u32 align, u32 line)
{
    return blSceneObject::CreateAsFont(BlHash(id), text, font, kZAMF_DefaultFontMaterial, size, (blTextAlign)align, 1,
        __FILE__, line);
}

// 00197da0: the hud scenes, its fonts and liquid colours, the elements on the two panels and their markers.
void DefaultHud::Init()
{
    blHudElementFactory* factory = blSingleton<blHudElementFactory>::Instance();
    blSceneObject* hud = blSceneObject::CreateAsBl2D("HUD.bl2d", kZAMF_DefaultMaterial, 0, GetHudSceneBatchLoaderForDevice());
    blSceneObject* expLiquid = blSceneObject::CreateAsBl2D("liquid_bars_animation.bl2d", kZAMF_DefaultMaterial, 0,
        GetHudSceneBatchLoaderForDevice());
    blSceneObject* energyLiquid = blSceneObject::CreateAsBl2D("liquid_bars_animation.bl2d", kZAMF_DefaultMaterial, 0,
        GetHudSceneBatchLoaderForDevice());
    blSceneObject* health = blSceneObject::CreateAsBl2D("health_anim.bl2d", kZAMF_DefaultMaterial, 0,
        GetHudSceneBatchLoaderForDevice());
    blSceneObject* location = blSceneObject::CreateAsBl2D("location_ui.bl2d", kZAMF_DefaultMaterial, 0,
        GetHudSceneBatchLoaderForDevice());
    blSceneObject* energyText = L_Font("main_hud_nrg_text", "", GetDefaultFontForDevice(), 0x20, 2, 0x28);
    blSceneObject* goldText = L_Font("main_hud_gold_text", "", GetDefaultFontForDevice(), 0x20, 2, 0x29);
    blSceneObject* cashText = L_Font("main_hud_cash_text", "", GetDefaultFontForDevice(), 0x20, 2, 0x2a);
    blSceneObject* nameText = L_Font("main_hud_name_text", "", GetTitleFontForDevice(), 0x20, 0, 0x2b);
    blSceneObject* levelText = L_Font("main_hud_level_text", "", GetDefaultFontForDevice(), 0x20, 2, 0x2c);
    blSceneObject* healthText = L_Font("main_hud_health_text", "", GetDefaultFontForDevice(), 0x20, 2, 0x2d);
    blSceneObject* multiplierText = L_Font("main_hud_multiplier_text", "2", GetDefaultFontForDevice(), 0x20, 2, 0x2e);
    blSceneObject* title = L_Font("locationui_title", "", GetTitleFontForDevice(), 0x80, 0, 0x2f);
    blSceneObject* title2 = L_Font("locationui_title2", "", GetTitleFontForDevice(), 0x80, 0, 0x30);
    blSceneObject* subText = L_Font("locationui_subtext", "", GetDefaultFontForDevice(), 0x80, 0, 0x33);
    hud->HideBl2DSprite(BlHash("health_crop_marker"));
    hud->HideBl2DSprite(BlHash("energy_crop_marker"));
    hud->HideBl2DSprite(BlHash("exp_crop_marker"));
    hud->HideBl2DSprite(BlHash("safehouse_effect"));
    hud->HideBl2DSprite(BlHash("multiplier_number_text"));
    expLiquid->ColourBl2DSprite(BlHash("liquid_middle"), BlColour_FromHexString("BB82E4"));
    expLiquid->ColourBl2DSprite(BlHash("liquid_right_cap"), BlColour_FromHexString("BB82E4"));
    expLiquid->ColourBl2DSprite(BlHash("liquid_rim"), BlColour_FromHexString("DFBDF7"));
    expLiquid->ColourBl2DSprite(BlHash("liquid_ripple"), BlColour_FromHexString("DFBDF7"));
    expLiquid->ColourBl2DSprite(BlHash("bubbles"), BlColour_FromHexString("DFBDF7"));
    energyLiquid->ColourBl2DSprite(BlHash("liquid_middle"), BlColour_FromHexString("419CC2"));
    energyLiquid->ColourBl2DSprite(BlHash("liquid_right_cap"), BlColour_FromHexString("419CC2"));
    energyLiquid->ColourBl2DSprite(BlHash("liquid_rim"), BlColour_FromHexString("A9D7EA"));
    energyLiquid->ColourBl2DSprite(BlHash("liquid_ripple"), BlColour_FromHexString("A9D7EA"));
    energyLiquid->ColourBl2DSprite(BlHash("bubbles"), BlColour_FromHexString("A9D7EA"));
    m_panels[0] = factory->NewHUDElement("main_hud_topbar", hud);
    m_panels[1] = factory->NewHUDElement("locationui_plate", location);
    m_bars[1] = (CProgressBarHudElement<int>*)factory->NewProgressIntElement("main_hud_expbar", expLiquid);
    m_bars[2] = (CProgressBarHudElement<int>*)factory->NewProgressIntElement("main_hud_nrgbar", energyLiquid);
    m_bars[0] = (CProgressBarHudElement<int>*)factory->NewProgressIntElement("main_hud_health", health);
    m_buttons[0] = factory->NewWrappedButtonElement("energy_hitbox", hud, BlHash("energy_hitbox"),
        BlHash("energy_hitbox"), 0, 0, blEffectManager::kDefaultButtonSound);
    m_buttons[0]->AttachButtonCallback(this, &DefaultHud::OpenStore, (void*)2);
    m_buttons[1] = factory->NewWrappedButtonElement("get_more_btn", hud, BlHash("get_more_btn_down"),
        BlHash("get_more_btn"), 0, 0, blEffectManager::kDefaultButtonSound);
    m_buttons[1]->AttachButtonCallback(this, &DefaultHud::OpenStore, (void*)2);
    m_buttons[2] = factory->NewWrappedButtonElement("get_cash_btn", hud, BlHash("add_cash_button_down"),
        BlHash("add_cash_button_up"), 0, 0, blEffectManager::kDefaultButtonSound);
    m_buttons[2]->AttachButtonCallback(this, &DefaultHud::OpenStore, (void*)1);
    m_buttons[3] = factory->NewWrappedButtonElement("get_gold_btn", hud, BlHash("add_gold_button_down"),
        BlHash("add_gold_button_up"), 0, 0, blEffectManager::kDefaultButtonSound);
    m_buttons[3]->AttachButtonCallback(this, &DefaultHud::OpenStore, nullptr);
    L_HideRealMoneyButtons(m_buttons, m_panels[0]->GetScene());
    m_buttons[4] = factory->NewWrappedButtonElement("location_fortify_btn", location, BlHash("safehouse_btn_down"),
        BlHash("safehouse_btn"), 0, 0, blEffectManager::kDefaultButtonSound);
    m_buttons[4]->AttachButtonCallback(this, &DefaultHud::FortifySafehouse, nullptr);
    m_buttons[5] = factory->NewWrappedButtonElement("location_map_btn", location, BlHash("compass_btn_down"),
        BlHash("compass_btn"), 0, 0, blEffectManager::kDefaultButtonSound);
    m_buttons[5]->AttachButtonCallback(this, &DefaultHud::OpenMap, nullptr);
    m_buttons[6] = factory->NewWrappedButtonElement("settings_btn", hud, BlHash("options_button_down"),
        BlHash("options_button_up"), 0, 0, blEffectManager::kDefaultButtonSound);
    m_buttons[6]->AttachButtonCallback(this, &DefaultHud::OpenSettings, nullptr);
    m_numbers[0] = (CTextHudElement<int>*)factory->NewIntElement("main_hud_level_text", levelText);
    m_numbers[1] = (CTextHudElement<int>*)factory->NewIntElement("main_hud_health_text", healthText);
    m_numbers[2] = (CTextHudElement<int>*)factory->NewIntElement("main_hud_multiplier_text", multiplierText);
    m_counters[2] = (CCounterHudElement<u32>*)factory->NewCounterElement("main_hud_cash_text", cashText);
    m_counters[1] = (CCounterHudElement<u32>*)factory->NewCounterElement("main_hud_gold_text", goldText);
    m_counters[0] = (CCounterHudElement<u32>*)factory->NewCounterElement("main_hud_nrg_text", energyText);
    m_texts[0] = (CTextHudElement<char*>*)factory->NewCharTextElement("main_hud_name_text", nameText);
    m_texts[1] = (CTextHudElement<char*>*)factory->NewCharTextElement("locationUI_titletext", title);
    m_texts[2] = (CTextHudElement<char*>*)factory->NewCharTextElement("locationUI_titletext2", title2);
    m_texts[3] = (CTextHudElement<char*>*)factory->NewCharTextElement("locationUI_subtext", subText);
    AddElement(m_panels[0]);
    AddElement(m_panels[1]);
    AddElement(m_bars[0], m_panels[0]);
    AddElement(m_bars[1], m_panels[0]);
    AddElement(m_bars[2], m_panels[0]);
    AddElement(m_counters[0], m_panels[0]);
    AddElement(m_counters[1], m_panels[0]);
    AddElement(m_counters[2], m_panels[0]);
    AddElement(m_texts[0], m_panels[0]);
    AddElement(m_texts[1], m_panels[1]);
    AddElement(m_texts[2], m_panels[1]);
    AddElement(m_texts[3], m_panels[1]);
    AddElementRaw(m_buttons[1]);
    AddElementRaw(m_buttons[2]);
    AddElementRaw(m_buttons[3]);
    AddElementRaw(m_buttons[4]);
    AddElementRaw(m_buttons[5]);
    AddElementRaw(m_buttons[6]);
    AddElement(m_numbers[0], m_panels[0]);
    AddElement(m_numbers[1], m_panels[0]);
    AddElement(m_numbers[2], m_panels[0]);
    m_panels[0]->SetAnchorPosition((bl2DAnchor)0);
    m_panels[1]->SetAnchorPosition((bl2DAnchor)6);
    m_bars[1]->SetMarkerPosition(BlHash("exp_bar_marker"));
    m_bars[0]->SetMarkerPosition(BlHash("health_anim_marker"));
    m_bars[2]->SetMarkerPosition(BlHash("energy_bar_marker"));
    m_counters[1]->SetMarkerPosition(BlHash("gold_amount_text"));
    m_counters[0]->SetMarkerPosition(BlHash("energy_amount_text"));
    m_counters[2]->SetMarkerPosition(BlHash("cash_amount_text"));
    m_texts[0]->SetMarkerPosition(BlHash("player_name_text"));
    m_texts[1]->SetMarkerPosition(BlHash("street_name_text"));
    m_texts[2]->SetMarkerPosition(BlHash("street_name_text_2"));
    m_texts[3]->SetMarkerPosition(BlHash("area_name_text"));
    m_numbers[0]->SetMarkerPosition(BlHash("player_lvl_text"));
    m_numbers[1]->SetMarkerPosition(BlHash("player_health_text"));
    m_numbers[2]->SetMarkerPosition(BlHash("multiplier_number_text"));
    m_pHeartDamaged = blSceneObject::CreateAsBl2D("heart_damaged_anim.bl2d", kZAMF_DefaultMaterial, 0,
        GetHudSceneBatchLoaderForDevice());
    blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(hud, BlHash("heart_damaged_anim_marker"),
        m_pHeartDamaged);
    m_pHeartDamaged->SetVisible(0);
    m_pLowEnergy = blSceneObject::CreateAsBl2D("low_energy_anim.bl2d", kZAMF_DefaultMaterial, 0,
        GetHudSceneBatchLoaderForDevice());
    blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(hud, BlHash("low_energy_anim_marker"),
        m_pLowEnergy);
    m_pLowEnergy->SetVisible(0);
    m_topIn = m_panels[0]->GetScene()->GetPosition();
    m_topOut = m_topIn;
    m_topOut.y = m_topOut.y + m_panels[0]->GetScene()->GetRealHeight();
    m_plateIn = m_panels[1]->GetScene()->GetPosition();
    m_plateOut = m_plateIn;
    m_plateOut.y = m_plateOut.y - m_panels[1]->GetScene()->GetRealHeight();
    Show();
}

// 001991e8
void DefaultHud::OpenSettings(blEvent* event)
{
    blSingleton<EpisodeManager>::Instance()->OpenSettings();
}

// 00199200
void DefaultHud::OpenMap(blEvent* event)
{
    if (BlResourceMgr_BlFileExists(blSingleton<EpisodeManager>::Instance()->GetEpisodeMapFile()))
        blSingleton<EpisodeManager>::Instance()->OpenMap();
    else
        blSingleton<blPopup>::Instance()->ShowDebugPopup("D_ Map Unavailable", nullptr);
}

// 00199264: the user data is the store tab; outside gameplay the store is forced.
void DefaultHud::OpenStore(blEvent* event)
{
    u32 tab = (u32)(uintptr_t)event->m_pUserData;
    GetApp();
    if (!ZombieGame::InGameplayState()) {
        GetApp()->OpenStore(tab, 1);
        if (blSingleton<EpisodeManager>::Instance()->IsInFullScreenUI())
            m_storeOpened = 1;
    } else {
        GetApp()->OpenStore(tab, 0);
        if (blSingleton<EpisodeManager>::Instance()->IsInFullScreenUI())
            m_storeOpened = 1;
    }
}

// 001992f8: 0..3 the store buttons (hidden), 4..6 the plate buttons (hidden when instant), else the fortify and map
// buttons.
void DefaultHud::Disable(u32 item, int instant)
{
    if (item == 0) {
        m_buttons[0]->Disable(1);
    } else if (item == 1) {
        m_buttons[1]->Disable(1);
    } else if (item == 2) {
        m_buttons[2]->Disable(1);
    } else if (item == 3) {
        m_buttons[3]->Disable(1);
    } else if (item == 4) {
        m_buttons[4]->Disable(0);
        if (instant != 0)
            m_buttons[4]->Hide();
    } else if (item == 5) {
        m_buttons[5]->Disable(0);
        if (instant != 0)
            m_buttons[5]->Hide();
    } else if (item == 6) {
        m_buttons[6]->Disable(0);
        if (instant != 0)
            m_buttons[6]->Hide();
    } else {
        m_buttons[4]->Disable(0);
        m_buttons[5]->Disable(0);
        if (instant != 0) {
            m_buttons[4]->Hide();
            m_buttons[5]->Hide();
        }
    }
}

// 001994b4: one button back, or the plate and every button but get more and fortify.
void DefaultHud::Enable(u32 item)
{
    if (item <= 6) {
        m_buttons[item]->Enable();
        m_buttons[item]->Show();
        L_HideRealMoneyButtons(m_buttons, m_panels[0]->GetScene());
        return;
    }
    m_panels[1]->Show();
    m_buttons[0]->Enable();
    m_buttons[2]->Enable();
    m_buttons[3]->Enable();
    m_buttons[5]->Enable();
    m_buttons[6]->Enable();
    m_buttons[0]->Enable();
    m_buttons[2]->Show();
    m_buttons[3]->Show();
    m_buttons[5]->Show();
    m_buttons[6]->Show();
    m_panels[0]->GetScene()->SetTouchable(1);
    L_HideRealMoneyButtons(m_buttons, m_panels[0]->GetScene());
}

// 0019a178
void DefaultHud::OnPlayerReadyForUpdate(blEvent* event)
{
    blSingleton<EpisodeManager>::Instance()->GetPlayer()->RemoveEventCallback(0x1453, this,
        &DefaultHud::OnPlayerReadyForUpdate);
    ExpBarFilled(nullptr);
}

// 0019a8b4
void DefaultHud::SlideTopIn()
{
    blSceneObject* scene = m_panels[0]->GetScene();
    scene->SetVisible(1);
    blSingleton<blTweener>::Instance()->AddTween(scene, 250, (blTweener::ETweenProgress_Style)4)->TweenY(m_topIn.y);
}

// 0019a918: the sender is the panel scene.
void DefaultHud::SlideOutCompleteCallBack(blEvent* event)
{
    ((blSceneObject*)event->m_pSender)->SetVisible(0);
}

// 0019ab04
void DefaultHud::OnPlayerExhausted(blEvent* event)
{
    m_pLowEnergy->SetVisible(1);
}

// 0019ab1c
void DefaultHud::OnPlayerRefreshed(blEvent* event)
{
    m_pLowEnergy->SetVisible(0);
}

// 0019ab34
void DefaultHud::EnableLowEnergyMode() {}

// 0019ab3c
void DefaultHud::DisableLowEnergyMode() {}

// 0019ad3c
void DefaultHud::Hide()
{
    Hud::Hide();
    BlSessionM_ShowButton(0);
}

// 00199770: points the elements at the player's values, hooks the player's hit and energy events and sets the
// fortify button for a safe house.
void DefaultHud::Refresh()
{
    DPlayer* player = blSingleton<EpisodeManager>::Instance()->GetPlayer();
    blSceneObject* scene = m_panels[0]->GetScene();
    blRect healthBounds = scene->GetSpriteBounds(BlHash("health_crop_marker"), GetHudSceneBatchLoaderForDevice());
    blRect energyBounds = scene->GetSpriteBounds(BlHash("energy_crop_marker"), GetHudSceneBatchLoaderForDevice());
    blRect expBounds = scene->GetSpriteBounds(BlHash("exp_crop_marker"), GetHudSceneBatchLoaderForDevice());
    int expMax = player->CharacterWrapper::GetAttributeValue((ICharacter::ECharacterAttribute_Type)9);
    m_bars[0]->SetUpProgress((bloo::CProgressBarHudElement::EProgress_Style)2, healthBounds,
        player->GetAttributeValuePtr(ICharacter::kAttributeHealth),
        player->GetAttributeValue(ICharacter::kAttributeMaxHealth));
    m_bars[2]->SetUpProgress((bloo::CProgressBarHudElement::EProgress_Style)0, energyBounds,
        player->GetAttributeValuePtr(ICharacter::kAttributeEnergy),
        player->GetAttributeValue(ICharacter::kAttributeMaxEnergy));
    m_bars[1]->SetUpProgress((bloo::CProgressBarHudElement::EProgress_Style)0, expBounds,
        player->GetAttributeValuePtr((ICharacter::ECharacterAttribute_Type)10), expMax);
    m_bars[1]->AttachPercentageCallback(this, &DefaultHud::ExpBarFilled, nullptr);
    blSingleton<EpisodeManager>::Instance()->GetPlayer()->RemoveEventCallback(0x1453, this,
        &DefaultHud::OnPlayerReadyForUpdate);
    m_texts[0]->SetObservedData((char* const*)player->temp_GetNamePtr());
    m_texts[1]->SetObservedData(blSingleton<EpisodeManager>::Instance()->GetLocationNamePtr());
    m_texts[2]->SetObservedData(blSingleton<EpisodeManager>::Instance()->GetLocationNamePtr());
    m_texts[3]->SetObservedData(blSingleton<EpisodeManager>::Instance()->GetLocationSubtextPtr());
    m_counters[0]->SetObservedData((u32*)player->GetAttributeValuePtr(ICharacter::kAttributeEnergy));
    m_counters[2]->SetObservedData((u32*)player->GetAttributeValuePtr(ICharacter::kAttributeCash));
    m_counters[1]->SetObservedData(DPlayer::temp_GetGoldPtr());
    m_numbers[0]->SetObservedData(player->GetAttributeValuePtr(ICharacter::kAttributeLevel));
    m_numbers[1]->SetObservedData(player->GetAttributeValuePtr(ICharacter::kAttributeHealth));
    m_numbers[0]->SetFormatString(blSingleton<blStringManager>::Instance()->GetLocalizedString("Lvl %d", 0x81));
    m_numbers[1]->SetFormatString("%d");
    player->RemoveEventCallback(0x1455, this, &DefaultHud::OnPlayerTookHit);
    player->RemoveEventCallback(0x1454, this, &DefaultHud::OnPlayerWounded);
    player->RemoveEventCallback(0x1456, this, &DefaultHud::OnHealthEffectComplete);
    player->RemoveEventCallback(0x1457, this, &DefaultHud::OnPlayerExhausted);
    player->RemoveEventCallback(0x1458, this, &DefaultHud::OnPlayerRefreshed);
    player->AddEventCallback(0x1455, this, &DefaultHud::OnPlayerTookHit, nullptr);
    player->AddEventCallback(0x1454, this, &DefaultHud::OnPlayerWounded, nullptr);
    player->AddEventCallback(0x1456, this, &DefaultHud::OnHealthEffectComplete, nullptr);
    player->AddEventCallback(0x1457, this, &DefaultHud::OnPlayerExhausted, nullptr);
    player->AddEventCallback(0x1458, this, &DefaultHud::OnPlayerRefreshed, nullptr);
    EpisodeManager* episodes = blSingleton<EpisodeManager>::Instance();
    if (episodes->IsInSafeHouse()) {
        SafeHouse* safeHouse =
            episodes->GetSafeHouse(blSingleton<EpisodeManager>::Instance()->GetCurrentLocationHash());
        if (safeHouse->GetSaveData()->unknown4 == 0) {
            m_buttons[4]->Enable();
            m_buttons[4]->Show();
        } else {
            m_buttons[4]->Disable(0);
        }
    }
}

// 00199da0: tints the bar (the user data) by its fill: green over 0.3, yellow over 0.1, else red.
void DefaultHud::ProgressBarStateChange(blEvent* event)
{
    blSceneObject* bar = (blSceneObject*)event->m_pUserData;
    f32 progress = static_cast<blProgressBarEvent*>(event)->m_progress;
    if ((f64)progress > 0.3)
        bar->SetColour(BlColour_FromHexString("00ff84"), (u32)-1);
    else if ((f64)progress > 0.1)
        bar->SetColour(BlColour_FromHexString("ffd800"), (u32)-1);
    else
        bar->SetColour(BlColour_FromHexString("ff0054"), (u32)-1);
}

// 00199e90: the experience bar filled (or a deferred call with no event): level the player up and pan to them;
// during combat or chat nothing happens, between scenes or in a full screen ui it waits for the player.
void DefaultHud::ExpBarFilled(blEvent* event)
{
    if (event != nullptr) {
        if (static_cast<blProgressBarEvent*>(event)->m_progress < 1.0f)
            return;
        m_bars[1]->RemovePercentageCallback();
    }
    if (blSingleton<zfCombatController>::Instance()->IsActive())
        return;
    if (blSingleton<zfChatController>::Instance()->IsActive(0))
        return;
    if (blSingleton<EpisodeManager>::Instance()->IsInBetweenScenes() ||
        blSingleton<EpisodeManager>::Instance()->IsInFullScreenUI()) {
        blSingleton<EpisodeManager>::Instance()->GetPlayer()->AddEventCallback(0x1453, this,
            &DefaultHud::OnPlayerReadyForUpdate, nullptr);
        return;
    }
    DPlayer* player = blSingleton<EpisodeManager>::Instance()->GetPlayer();
    if (player->GetSaveData()->unknownD0 == 0)
        return;
    blSceneObject* playerScene = player->GetSceneObject();
    blSceneObject* scene = blSingleton<EpisodeManager>::Instance()->GetCurrentScene();
    blVec2 position = playerScene->GetWorldPos(0);
    f32 width = scene->GetRealWidth();
    f32 screen = (f32)BlGraphics_GetScreenWidth();
    f32 left = (f32)((f64)position.x - (f64)width * 0.5);
    f32 centre = (f32)((f64)screen * 0.5 + 200.0);
    f32 x = centre - left;
    x = BlMax(x, blSingleton<EpisodeManager>::Instance()->GetMinScroll());
    x = BlMin(x, blSingleton<EpisodeManager>::Instance()->GetMaxScroll());
    blSingleton<blTweener>::Instance()->AddTween(scene, 500, (blTweener::ETweenProgress_Style)4)->TweenX(x);
    player->AdvancePlayerLevel(1);
    blSingleton<zfChatController>::Instance()->SetLevelUpQueued(1);
    blSingleton<zfCombatController>::Instance()->SetLevelUpQueued(1);
    blSingleton<blSoundManager>::Instance()->Play(BlHash("ZAMF_LevelUp_COD.mp3"), 0, 0);
}

// 0019a1d0: fortifies the safe house for cash, or offers the cash store when the player can't afford it.
void DefaultHud::FortifySafehouse(blEvent* event)
{
    if (blSingleton<blPopup>::Instance()->IsActive())
        return;
    EpisodeManager* episodes = blSingleton<EpisodeManager>::Instance();
    if (!episodes->IsInSafeHouse())
        return;
    SafeHouse* safeHouse = episodes->GetSafeHouse(blSingleton<EpisodeManager>::Instance()->GetCurrentLocationHash());
    blSceneObject* plate = m_panels[1]->GetScene();
    if (safeHouse->GetSaveData()->unknown4 == 0) {
        if (episodes->GetPlayer()->Spend(2, safeHouse->GetFortifyCost()) == 0) {
            safeHouse->Fortify();
            episodes->Fortify();
            episodes->GetQuestManager()->FortifiedLocation(episodes->GetCurrentLocationHash());
            blSingleton<blSoundManager>::Instance()->Play(BlHash("ZAMF_Fortify.wav"), 0, 1);
            plate->SetAnimState((blSceneObject::EBl2DAnim_State)1, BlHash("fortfiy active ambient"), 0);
            plate->QueueAnimation(BlHash("fortify btn press"), 0.0f, 1, (blSceneObject::EBl2DAnim_State)0, (u32)-1);
        } else {
            blPopup::PopUpInformation info;
            blPopup::SetOption1Callback(&info, blSingleton<EpisodeManager>::Instance(),
                &EpisodeManager::OpenInAppStore, (void*)2);
            blPopup::SetOption2Callback(&info, blSingleton<EpisodeManager>::Instance(),
                &EpisodeManager::OpenInAppStore, (void*)2);
            blSingleton<blPopup>::Instance()->ShowPopup((blPopup::EPopUpType)0xd, &info);
        }
        episodes->RefreshLocation();
    } else {
        blSingleton<EpisodeManager>::Instance()->RefreshLocation();
        plate->SetAnimState((blSceneObject::EBl2DAnim_State)1, BlHash("fortfiy active ambient"), 0);
    }
}

// 0019a484: 0 a plain location, 1 a safe house (fortified when instant is set).
void DefaultHud::SwitchLocationType(u32 type, int instant)
{
    blSceneObject* plate = m_panels[1]->GetScene();
    if (type == 0) {
        plate->ClearAnimationQueue();
        plate->SetAnimState((blSceneObject::EBl2DAnim_State)1, BlHash("Location ambient"), 0);
        plate->SetTouchable(1);
        Refresh();
    } else if (type == 1) {
        if (instant == 0) {
            m_buttons[4]->Enable();
            m_buttons[4]->Show();
            plate->SetAnimState((blSceneObject::EBl2DAnim_State)1, BlHash("fortify ambient"), 0);
            plate->SetTouchable(1);
        } else {
            m_buttons[4]->Disable(0);
            plate->SetAnimState((blSceneObject::EBl2DAnim_State)1, BlHash("fortfiy active ambient"), 0);
        }
        Refresh();
    }
}

// 0019a594
void DefaultHud::SetLocationHasSubText(int hasSubText)
{
    blSceneObject* plate = m_panels[1]->GetScene();
    if (hasSubText == 0) {
        plate->ShowBl2DSprite(BlHash("street_name_text_2"), 0);
        plate->HideBl2DSprite(BlHash("street_name_text"));
        plate->HideBl2DSprite(BlHash("area_name_text"));
    } else {
        plate->HideBl2DSprite(BlHash("street_name_text_2"));
        plate->ShowBl2DSprite(BlHash("street_name_text"), 0);
        plate->ShowBl2DSprite(BlHash("area_name_text"), 0);
    }
}

// 0019a664: slides the plate (and the top bar unless keepTop) off screen.
void DefaultHud::SlideHudOut(int keepTop)
{
    if (keepTop == 0) {
        blSceneObject* top = m_panels[0]->GetScene();
        blSingleton<blTweener>::Instance()->AddTween(top, 250, (blTweener::ETweenProgress_Style)4)
            ->TweenY(m_topOut.y)
            ->WithCallback(this, &DefaultHud::SlideOutCompleteCallBack, nullptr);
    }
    blSceneObject* plate = m_panels[1]->GetScene();
    blSingleton<blTweener>::Instance()->AddTween(plate, 250, (blTweener::ETweenProgress_Style)4)
        ->TweenY(m_plateOut.y)
        ->WithCallback(this, &DefaultHud::SlideOutCompleteCallBack, nullptr);
    BlSessionM_ShowButton(0);
    m_slidingOut = 1;
}

// 0019a77c: the session button shows unless the event hud is up; the plate stays away during combat.
void DefaultHud::SlideHudIn()
{
    blSceneObject* top = m_panels[0]->GetScene();
    top->SetVisible(1);
    blSingleton<blTweener>::Instance()->AddTween(top, 250, (blTweener::ETweenProgress_Style)4)->TweenY(m_topIn.y);
    blSingleton<ZFEventManager>::Instance();
    Hud* events = blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_EventHud);
    if (events == nullptr || !events->Visible())
        BlSessionM_ShowButton(1);
    if (!blSingleton<zfCombatController>::Instance()->IsActive()) {
        blSceneObject* plate = m_panels[1]->GetScene();
        plate->SetVisible(1);
        blSingleton<blTweener>::Instance()->AddTween(plate, 250, (blTweener::ETweenProgress_Style)4)
            ->TweenY(m_plateIn.y);
    }
    m_storeOpened = 0;
    m_slidingOut = 0;
}

// 0019a934
void DefaultHud::OnPlayerTookHit(blEvent* event)
{
    m_pHeartDamaged->SetVisible(1);
    m_pHeartDamaged->SetAnimState((blSceneObject::EBl2DAnim_State)0, BlHash("losing health anim"), 0);
    m_pHeartDamaged->AddEventCallback(300, this, &DefaultHud::OnHealthEffectComplete, nullptr);
}

// 0019a9a8
void DefaultHud::OnPlayerWounded(blEvent* event)
{
    m_pHeartDamaged->SetVisible(1);
    m_pHeartDamaged->SetAnimState((blSceneObject::EBl2DAnim_State)1, BlHash("low health ambient"), 0);
    m_pHeartDamaged->RemoveEventCallback(300, this, &DefaultHud::OnHealthEffectComplete);
    blSoundManager* sounds = blSingleton<blSoundManager>::Instance();
    u32 sound = BlHash("ZAMF_LowHealth.wav");
    if (!sounds->IsSoundPlaying(sound))
        sounds->Play(sound, 1, 0);
}

// 0019aa58
void DefaultHud::OnHealthEffectComplete(blEvent* event)
{
    m_pHeartDamaged->SetAnimState((blSceneObject::EBl2DAnim_State)1, BlHash("low health ambient"), 0);
    m_pHeartDamaged->SetVisible(0);
    m_pHeartDamaged->RemoveEventCallback(300, this, &DefaultHud::OnHealthEffectComplete);
    blSoundManager* sounds = blSingleton<blSoundManager>::Instance();
    u32 sound = BlHash("ZAMF_LowHealth.wav");
    if (sounds->IsSoundPlaying(sound))
        sounds->Stop(sound);
}

// 0019ab44: at a quarter energy or less the get more button shows and every 5000 the energy text swaps between
// the amount and the refill time. the original reads through a null player when there is none.
void DefaultHud::UpdateEnergyTimer(f32 elapsed)
{
    DPlayer* player = blSingleton<EpisodeManager>::Instance()->GetPlayer();
    if (player != nullptr) {
        u32 energy = player->CharacterWrapper::GetAttributeValue(ICharacter::kAttributeEnergy);
        u32 maxEnergy = player->CharacterWrapper::GetAttributeValue(ICharacter::kAttributeMaxEnergy);
        if ((f32)energy / (f32)maxEnergy <= 0.25f && m_storeOpened == 0) {
            if (!m_buttons[1]->IsEnabled() && GetApp()->HasEnteredGameplay())
                Enable(1);
            m_timer = m_timer + elapsed;
        } else {
            if (m_buttons[1]->IsEnabled())
                Disable(1, 0);
            m_showTimer = 0;
        }
    }
    if (m_showTimer != 0) {
        u32 remaining = blSingleton<blTimer>::Instance()->GetPersistentTimeRemaining(BlHash("player_energy_regen"));
        BlSecondsDurationInFriendlySuperShort(m_timerText, sizeof(m_timerText), remaining);
        m_counters[0]->SetObservedData(nullptr);
        m_counters[0]->SetText(m_timerText);
    } else {
        m_counters[0]->SetObservedData((u32*)player->GetAttributeValuePtr(ICharacter::kAttributeEnergy));
    }
    if (m_timer >= 5000.0f) {
        m_showTimer = m_showTimer == 0;
        m_timer = 0.0f;
    }
}
