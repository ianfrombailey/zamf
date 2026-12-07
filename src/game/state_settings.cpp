// the settings menu: sound and notification toggles, facebook login, help, privacy, more games, restart and quit,
// and the hidden issue reporter (three taps on the close button).
#include "state_settings.h"
#include "PortConfig.h"

#include "Decomp.h"
#include "bl_func.h"
#include "bl_graphics.h"
#include "bl_commandbuffer.h"
#include "bl_playhaven.h"
#include "bl_sessionm.h"
#include "customization_manager.h"
#include "decorator_player.h"
#include "default_hud.h"
#include "enemy_hud.h"
#include "episode_manager.h"
#include "event_hud.h"
#include "global.h"
#include "loot_manager.h"
#include "promo_hud.h"
#include "safehouse.h"
#include "state_help.h"
#include "state_mainmenu.h"
#include "todo_hud.h"
#include "zamf_quests.h"
#include "zamf_utilities.h"
#include "zf_chatcontroller.h"
#include "zf_combatcontroller.h"
#include "zf_taskmanager.h"
#include "zombie_game.h"
#include "bloo/bl_app.h"
#include "bloo/bl_effectmanager.h"
#include "bloo/bl_eventmanager.h"
#include "bloo/bl_hudmanager.h"
#include "bloo/bl_networkmanager.h"
#include "bloo/bl_objectmanager.h"
#include "bloo/bl_popup.h"
#include "bloo/bl_rendermanager.h"
#include "bloo/bl_scenenode.h"
#include "bloo/bl_sceneobject.h"
#include "bloo/bl_serializationmanager.h"
#include "bloo/bl_stringmanager.h"
#include "bloo/bl_timer.h"
#include "bloo/bl_tweener.h"

// 001aafa4
SettingsState::SettingsState()
{
    m_pScene = nullptr;
    m_pSoundText = nullptr;
    m_pNotificationsText = nullptr;
    m_issueTouched = 0;
}

// 0030c020
SettingsState::~SettingsState() {}

// 00267c48 (00267c2c thunk)
void SettingsState::Init()
{
    m_issueTouched = 0;
    m_unknown20 = 0;
    m_unknown24 = 0;
    m_refreshFacebook = 0;
    blSingleton<blRenderManager>::Instance()->ClearTextureAtlas(kZAMF_TemporaryAtlas, 1);
    m_pScene = blSceneObject::CreateAsBl2D("settings_menu.bl2d", kZAMF_DefaultMaterial, kZAMF_TemporaryAtlas, 0);
    IGame::GetGrandParent()->GetNode()->AddChild(m_pScene);
    m_pScene->SetTouchable(1);
    m_pScene->FlipY();
    m_pScene->SetRenderDepth((blSceneObject::ERenderDepth_Level)1);
    m_pScene->SetPosition((f32)(BlGraphics_GetScreenWidth() >> 1), (f32)(BlGraphics_GetScreenHeight() >> 1));
    m_pScene->HideBl2DSprite(BlHash("icloud_btn"));
    m_pScene->HideBl2DSprite(BlHash("icloud_btn_down"));
    m_pScene->HideBl2DSprite(BlHash("icloud_off_btn"));
    m_pScene->HideBl2DSprite(BlHash("icloud_off_btn_down"));
    m_pScene->HideBl2DSprite(BlHash("icloud_text"));

    blSingleton<blEffectManager>::Instance()->MakeButton<SettingsState>(m_pScene, BlHash("close_btn"),
        BlHash("close_btn_down"), this, &SettingsState::HandleButtonTouch, BlHash("close_btn"), nullptr, 0, 0,
        blEffectManager::kDefaultButtonSound);
    blSingleton<blEffectManager>::Instance()->MakeButton<SettingsState>(m_pScene, BlHash("menu_btn"),
        BlHash("menu_btn_down"), this, &SettingsState::HandleButtonTouch, BlHash("menu_btn"), nullptr, 0, 0,
        blEffectManager::kDefaultButtonSound);
    blSingleton<blEffectManager>::Instance()->MakeButton<SettingsState>(m_pScene, BlHash("restart_btn"),
        BlHash("restart_btn_down"), this, &SettingsState::HandleButtonTouch, BlHash("restart_btn"), nullptr, 0, 0,
        blEffectManager::kDefaultButtonSound);
    blSingleton<blEffectManager>::Instance()->MakeButton<SettingsState>(m_pScene, BlHash("sound_btn"),
        BlHash("sound_btn_down"), this, &SettingsState::HandleButtonTouch, BlHash("sound_btn"), nullptr, 0, 0,
        blEffectManager::kDefaultButtonSound);
    blSingleton<blEffectManager>::Instance()->MakeButton<SettingsState>(m_pScene, BlHash("sound_off_btn"),
        BlHash("sound_off_btn_down"), this, &SettingsState::HandleButtonTouch, BlHash("sound_off_btn"), nullptr, 0, 0,
        blEffectManager::kDefaultButtonSound);
    blSingleton<blEffectManager>::Instance()->MakeButton<SettingsState>(m_pScene, BlHash("notifications_btn"),
        BlHash("notifications_btn_down"), this, &SettingsState::HandleButtonTouch, BlHash("notifications_btn"), nullptr, 0, 0,
        blEffectManager::kDefaultButtonSound);
    blSingleton<blEffectManager>::Instance()->MakeButton<SettingsState>(m_pScene, BlHash("notifications_off_btn"),
        BlHash("notifications_off_btn_down"), this, &SettingsState::HandleButtonTouch, BlHash("notifications_off_btn"), nullptr, 0, 0,
        blEffectManager::kDefaultButtonSound);
    blSingleton<blEffectManager>::Instance()->MakeButton<SettingsState>(m_pScene, BlHash("privacy_btn"),
        BlHash("privacy_btn_down"), this, &SettingsState::HandleButtonTouch, BlHash("privacy_btn"), nullptr, 0, 0,
        blEffectManager::kDefaultButtonSound);
    blSingleton<blEffectManager>::Instance()->MakeButton<SettingsState>(m_pScene, BlHash("help_btn"),
        BlHash("help_btn_down"), this, &SettingsState::HandleButtonTouch, BlHash("help_btn"), nullptr, 0, 0,
        blEffectManager::kDefaultButtonSound);
    blSingleton<blEffectManager>::Instance()->MakeButton<SettingsState>(m_pScene, BlHash("facebook_btn"),
        BlHash("facebook_btn_down"), this, &SettingsState::OnFaceBookTouch, BlHash("facebook_btn"), nullptr, 0, 0,
        blEffectManager::kDefaultButtonSound);
    blSingleton<blEffectManager>::Instance()->MakeButton<SettingsState>(m_pScene, BlHash("games_btn"),
        BlHash("games_btn_down"), this, &SettingsState::HandleButtonTouch, BlHash("games_btn"), nullptr, 0, 0,
        blEffectManager::kDefaultButtonSound);

    blStringManager* strings = blSingleton<blStringManager>::Instance();
    ReplaceSpriteWithText(m_pScene, strings->GetLocalizedString("Settings", 0x81), BlHash("settings_title"),
        GetTitleFontForDevice(), kZAMF_DefaultFontMaterial, 1);
    ReplaceSpriteWithText(m_pScene, blSingleton<blStringManager>::Instance()->GetLocalizedString("Quit Episode", 0x81),
        BlHash("menu_text"), GetDefaultFontForDevice(), kZAMF_DefaultFontMaterial, 1);
    ReplaceSpriteWithText(m_pScene, blSingleton<blStringManager>::Instance()->GetLocalizedString("Restart Game", 0x81),
        BlHash("restart_text"), GetDefaultFontForDevice(), kZAMF_DefaultFontMaterial, 1);
    ReplaceSpriteWithText(m_pScene, blSingleton<blStringManager>::Instance()->GetLocalizedString("privacy/terms", 0x81),
        BlHash("privacy_text"), GetDefaultFontForDevice(), kZAMF_DefaultFontMaterial, 1);
    ReplaceSpriteWithText(m_pScene, blSingleton<blStringManager>::Instance()->GetLocalizedString("Help", 0x81),
        BlHash("help_text"), GetDefaultFontForDevice(), kZAMF_DefaultFontMaterial, 1);
    ReplaceSpriteWithText(m_pScene, blSingleton<blStringManager>::Instance()->GetLocalizedString("More Games", 0x81),
        BlHash("games_text"), GetDefaultFontForDevice(), kZAMF_DefaultFontMaterial, 1);

    m_pNotificationsText = blSceneObject::CreateAsFont(BlHash("notifications_text"),
        blSingleton<blStringManager>::Instance()->GetLocalizedString("Notifications Off", 0x81),
        GetDefaultFontForDevice(), kZAMF_DefaultFontMaterial, 0x20, kBlTextAlignCenter, 2, __FILE__, __LINE__);
    blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(m_pScene, BlHash("notifications_text"),
        m_pNotificationsText);
    m_pSoundText = blSceneObject::CreateAsFont(BlHash("sound_text"),
        blSingleton<blStringManager>::Instance()->GetLocalizedString("Sound Off", 0x81), GetDefaultFontForDevice(),
        kZAMF_DefaultFontMaterial, 0x20, kBlTextAlignCenter, 2, __FILE__, __LINE__);
    blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(m_pScene, BlHash("sound_text"),
        m_pSoundText);
    m_pFacebookText = blSceneObject::CreateAsFont(BlHash("facebook_text"),
        blSingleton<blStringManager>::Instance()->GetLocalizedString("Log in to Facebook", 0x81),
        GetDefaultFontForDevice(), kZAMF_DefaultFontMaterial, 0x20, kBlTextAlignCenter, 2, __FILE__, __LINE__);
    blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(m_pScene, BlHash("facebook_text"),
        m_pFacebookText);
    m_pFacebookName = blSceneObject::CreateAsFont(BlHash("facebook_name"),
        blSingleton<blStringManager>::Instance()->GetLocalizedString("You are not logged in", 0x81),
        GetDefaultFontForDevice(), kZAMF_DefaultFontMaterial, 0x20, kBlTextAlignCenter, 2, __FILE__, __LINE__);
    blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(m_pScene, BlHash("facebook_name"),
        m_pFacebookName);

    EpisodeManager* episode = blSingleton<EpisodeManager>::Instance();
    if (episode->IsSoundEnabled() == 0) {
        blSingleton<blEffectManager>::Instance()->HideButton(m_pScene, BlHash("sound_btn"));
    } else {
        blSingleton<blEffectManager>::Instance()->HideButton(m_pScene, BlHash("sound_off_btn"));
        m_pSoundText->SetText(blSingleton<blStringManager>::Instance()->GetLocalizedString("Sound On", 0x81), 0x20,
            __FILE__, __LINE__);
    }
    if (episode->AreNotificationsEnabled() == 0) {
        blSingleton<blEffectManager>::Instance()->HideButton(m_pScene, BlHash("notifications_btn"));
    } else {
        blSingleton<blEffectManager>::Instance()->HideButton(m_pScene, BlHash("notifications_off_btn"));
        m_pNotificationsText->SetText(
            blSingleton<blStringManager>::Instance()->GetLocalizedString("Notifications On", 0x81), 0x20, __FILE__,
            __LINE__);
    }
    RefreshFacebook(nullptr);
    // port: no facebook log in and no more games button on the ports (user decision).
    if (!PortConfig_Facebook()) {
        blSingleton<blEffectManager>::Instance()->DisableButton(m_pScene, BlHash("facebook_btn"), 1);
        m_pScene->HideBl2DSprite(BlHash("facebook_text"));
        m_pScene->HideBl2DSprite(BlHash("facebook_name"));
    }
    if (!PortConfig_MoreGames()) {
        blSingleton<blEffectManager>::Instance()->DisableButton(m_pScene, BlHash("games_btn"), 1);
        m_pScene->HideBl2DSprite(BlHash("games_text"));
    }
    m_pScene->SetFade(1.0f);
    blSingleton<blTweener>::Instance()
        ->AddTween(m_pScene, kZAMF_LocationFadeDurationMS, (blTweener::ETweenProgress_Style)0)
        ->TweenFade(0.0f);
    blSingleton<EpisodeManager>::Instance()->SetEnteringFullScreenUI(0);

    m_pCloseButton = blSceneObject::CreateAsBl2D("close_btn.bl2d", kZAMF_DefaultMaterial, kZAMF_TemporaryAtlas,
        GetHudSceneBatchLoaderForDevice());
    IGame::GetGrandParent()->GetNode()->AddChild(m_pCloseButton);
    m_pCloseButton->SetRenderDepth((blSceneObject::ERenderDepth_Level)3);
    m_pCloseButton->FlipY();
    m_pCloseButton->SetAlpha(0.0f);
    m_pCloseButton->SetPosition(m_pCloseButton->GetWidth() / 2.0f,
        m_pCloseButton->GetHeight() / 2.0f + (f32)BlGraphics_GetScreenHeight());
    blSingleton<blEffectManager>::Instance()->MakeButton<SettingsState>(m_pCloseButton, BlHash("close_btn_up"),
        BlHash("close_btn_down"), this, &SettingsState::OnTouchIssue, 0, nullptr, 0, 0,
        blEffectManager::kDefaultButtonSound);
    m_pIssueText = blSceneObject::CreateAsFont(BlHash("issuereport"), "Please Wait...", GetDefaultFontForDevice(),
        kZAMF_DefaultFontMaterial, 0x20, kBlTextAlignCenter, 0, __FILE__, __LINE__);
    IGame::GetGrandParent()->GetNode()->AddChild(m_pIssueText);
    m_pIssueText->SetRenderDepth((blSceneObject::ERenderDepth_Level)3);
    m_pIssueText->SetPosition((f32)(BlGraphics_GetScreenWidth() >> 1), (f32)(BlGraphics_GetScreenHeight() >> 1));
    m_pIssueText->SetVisible(0);
    if (blSingleton<EpisodeManager>::Instance()->IsPlayHavenActive() == 0 || BlGetCurrentMarketType() == 2) {
        blSingleton<blEffectManager>::Instance()->DisableButton(m_pScene, BlHash("games_btn"), 0);
        m_pScene->ColourBl2DSprite(BlHash("games_text"), BlColour_FromHexString("BBBBBB"));
    }
    BlSessionM_ShowButton(1);
}

// 00268ca0 (00268c84 thunk)
void SettingsState::Cleanup()
{
    m_pSoundText = nullptr;
    m_pNotificationsText = nullptr;
    m_pFacebookText = nullptr;
    m_pFacebookName = nullptr;
    blSingleton<zfCombatController>::Instance()->ReturnFromStore();
    Hud* hud = blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_DefaultHud);
    if (hud == nullptr || hud->Visible() == 0)
        BlSessionM_ShowButton(0);
    if (m_pIssueText != nullptr) {
        blSingleton<blObjectManager>::Instance()->PrepareToDelete(m_pIssueText);
        m_pIssueText = nullptr;
    }
    if (m_pCloseButton != nullptr) {
        blSingleton<blObjectManager>::Instance()->PrepareToDelete(m_pCloseButton);
        m_pCloseButton = nullptr;
    }
    if (m_pScene != nullptr) {
        blSingleton<blObjectManager>::Instance()->PrepareToDelete(m_pScene);
        m_pScene = nullptr;
    }
}

// 00268d98 (00268d7c thunk)
void SettingsState::Pause()
{
    m_pScene->SetVisible(0);
}

// 00268dcc (00268db0 thunk)
void SettingsState::Resume()
{
    m_pScene->SetVisible(1);
    blSingleton<blTweener>::Instance()
        ->AddTween(m_pScene, kZAMF_LocationFadeDurationMS, (blTweener::ETweenProgress_Style)0)
        ->TweenFade(0.0f);
}

// 00268e44 (00268e20 thunk)
void SettingsState::Update(IGame* game)
{
    if (m_refreshFacebook != 0)
        RefreshFacebook(nullptr);
}

// 00268e84 (00268e64 thunk)
blSceneObject* SettingsState::GetMainScene() const
{
    return m_pScene;
}

// 00268e94
void SettingsState::WaitOnIssueReporter()
{
    m_pScene->SetTouchable(0);
    m_pScene->SetFade(0.5f);
    m_pIssueText->SetVisible(1);
    blSingleton<blEffectManager>::Instance()->DisableButton(m_pCloseButton, BlHash("close_btn_up"), 0);
}

// 00268ef0
void SettingsState::EndWaitOnIssueReporter()
{
    m_pIssueText->SetVisible(0);
    m_pScene->SetTouchable(1);
    m_pScene->SetFade(0.0f);
    blSingleton<blEffectManager>::Instance()->EnableButton(m_pCloseButton, BlHash("close_btn_up"));
}

// 00268f4c
void SettingsState::HandleButtonTouch(blEvent* event)
{
    if (m_unknown20 != 0)
        return;
    if (m_unknown24 != 0)
        return;
    blStringManager* strings = blSingleton<blStringManager>::Instance();
    blPopup* popup = blSingleton<blPopup>::Instance();
    blPopup::PopUpInformation info;
    u32 sprite = static_cast<bl2dSceneSpriteEvent*>(event)->m_sprite;
    if (sprite == BlHash("close_btn") || sprite == BlHash("close_btn_down")) {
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
        EventHud* eventHud = (EventHud*)blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_EventHud);
        if (eventHud != nullptr)
            eventHud->SlideIn();
        EnemyHud* enemyHud = (EnemyHud*)blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_EnemyHud);
        if (enemyHud != nullptr)
            enemyHud->SlideHudIn();
        PromoHud* promoHud = (PromoHud*)blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_PromoHud);
        if (promoHud != nullptr)
            promoHud->SlideIn();
    } else if (sprite == BlHash("menu_btn") || sprite == BlHash("menu_btn_down")) {
        BlStrPrintf(__FILE__, __LINE__, info.text, 0x204, "%s", strings->GetString(BlHash("quit_episode_body")));
        BlStrPrintf(__FILE__, __LINE__, info.title, 0x80, "%s", strings->GetString(BlHash("quit_episode_title")));
        BlStrCpy(info.option1Text, strings->GetString(BlHash("quit_episode_button")), 0x80);
        popup->SetOption1Callback<SettingsState>(&info, this, &SettingsState::OnMenuConfirm, nullptr);
        popup->ShowPopup((blPopup::EPopUpType)1, &info);
    } else if (sprite == BlHash("restart_btn") || sprite == BlHash("restart_btn_down")) {
        BlStrPrintf(__FILE__, __LINE__, info.text, 0x204, "%s", strings->GetString(BlHash("reset_game_body")));
        BlStrPrintf(__FILE__, __LINE__, info.title, 0x80, "%s", strings->GetString(BlHash("reset_game_title")));
        BlStrCpy(info.option1Text, strings->GetString(BlHash("reset_game_button")), 0x80);
        popup->SetOption1Callback<SettingsState>(&info, this, &SettingsState::OnResetConfirm, nullptr);
        popup->ShowPopup((blPopup::EPopUpType)1, &info);
    } else if (sprite == BlHash("help_btn") || sprite == BlHash("help_btn_down")) {
        blSingleton<blTweener>::Instance()
            ->AddTween(m_pScene, kZAMF_LocationFadeDurationMS, (blTweener::ETweenProgress_Style)0)
            ->TweenFade(1.0f)
            ->WithCallback(&blStateManager::PushTransitionCallback, blSingleton<HelpState>::Instance());
    } else if (sprite == BlHash("sound_btn") || sprite == BlHash("sound_btn_down")) {
        blSingleton<EpisodeManager>::Instance()->SetSounds(0);
        blSingleton<blEffectManager>::Instance()->ShowButton(m_pScene, BlHash("sound_off_btn"));
        blSingleton<blEffectManager>::Instance()->HideButton(m_pScene, BlHash("sound_btn"));
        m_pSoundText->SetText(blSingleton<blStringManager>::Instance()->GetLocalizedString("Sound Off", 0x81), 0x20,
            __FILE__, __LINE__);
    } else if (sprite == BlHash("sound_off_btn") || sprite == BlHash("sound_off_btn_down")) {
        blSingleton<EpisodeManager>::Instance()->SetSounds(1);
        blSingleton<blEffectManager>::Instance()->HideButton(m_pScene, BlHash("sound_off_btn"));
        blSingleton<blEffectManager>::Instance()->ShowButton(m_pScene, BlHash("sound_btn"));
        m_pSoundText->SetText(blSingleton<blStringManager>::Instance()->GetLocalizedString("Sound On", 0x81), 0x20,
            __FILE__, __LINE__);
    } else if (sprite == BlHash("notifications_btn") || sprite == BlHash("notifications_btn_down")) {
        blSingleton<EpisodeManager>::Instance()->SetNotifications(0);
        blSingleton<blEffectManager>::Instance()->ShowButton(m_pScene, BlHash("notifications_off_btn"));
        blSingleton<blEffectManager>::Instance()->HideButton(m_pScene, BlHash("notifications_btn"));
        m_pNotificationsText->SetText(
            blSingleton<blStringManager>::Instance()->GetLocalizedString("Notifications Off", 0x81), 0x20, __FILE__,
            __LINE__);
    } else if (sprite == BlHash("notifications_off_btn") || sprite == BlHash("notifications_off_btn_down")) {
        blSingleton<EpisodeManager>::Instance()->SetNotifications(1);
        blSingleton<blEffectManager>::Instance()->HideButton(m_pScene, BlHash("notifications_off_btn"));
        blSingleton<blEffectManager>::Instance()->ShowButton(m_pScene, BlHash("notifications_btn"));
        m_pNotificationsText->SetText(
            blSingleton<blStringManager>::Instance()->GetLocalizedString("Notifications On", 0x81), 0x20, __FILE__,
            __LINE__);
    } else if (sprite == BlHash("games_btn") || sprite == BlHash("games_btn_down")) {
        if (BlGetCurrentMarketType() == 0) {
            if (blSingleton<EpisodeManager>::Instance()->IsPlayHavenActive() != 0)
                BlPlayHaven_RequestContentForPlacement(BlGetPlayHavenInstance(), "more_games");
        } else {
            BlOpenUrl("more_games");
        }
    } else if (sprite == BlHash("privacy_btn") || sprite == BlHash("privacy_btn_down")) {
        BlOpenUrl("http://www.glu.com/privacy");
    } else {
        BlStrPrintf(__FILE__, __LINE__, info.text, 0x204, "%s", "This feature is currently unavailable.");
        BlStrPrintf(__FILE__, __LINE__, info.title, 0x80, "%s", "Not Available");
        popup->ShowPopup((blPopup::EPopUpType)0, &info);
    }
    blSingleton<EpisodeManager>::Instance()->ForceSave();
}

// 00269940: after the fade: quit to the main menu, restart the whole game, or just close.
void SettingsState::OnFadeOutCB(blEvent* event)
{
    if (m_unknown24 != 0) {
        blGameState* state = blSingleton<EpisodeManager>::Instance()->QuitCurrentEpisode(0);
        blSingleton<blStateManager>::Instance()->Clear();
        blSingleton<blStateManager>::Instance()->PushState(state);
        if (static_cast<blGameState*>(blSingleton<MainMenuState>::Instance()) == state)
            blSingleton<MainMenuState>::Instance()->SetToStartOnEpisodes();
        blSingleton<zfCombatController>::Instance()->SetLevelUpQueued(0);
        blSingleton<zfChatController>::Instance()->SetLevelUpQueued(0);
    } else if (m_unknown20 != 0) {
        blSingleton<LootManager>::Instance()->CollectAll();
        blSingleton<ZFTaskManager>::Instance()->Reset();
        blSingleton<EpisodeManager>::Instance()->GetQuestManager()->GetTodoHud()->ClearAll(1);
        blSingleton<EpisodeManager>::Instance()->GetQuestManager()->GetTodoHud()->ClearPendingCollectables();
        CharacterBase* player = blSingleton<EpisodeManager>::Instance()->GetPlayer()->As<CharacterBase>(nullptr);
        CustomizationManager* customization = blSingleton<CustomizationManager>::Instance();
        CustomizationManager::MarkAllCustomizationsUnpurchased();
        customization->ClearCustomizationsForCharacter(player, nullptr);
        customization->Customize(player);
        customization->UpdateCustomizations(player, 0, 0);
        EpisodeManager* episode = blSingleton<EpisodeManager>::Instance();
        blSingleton<blStateManager>::Instance()->Clear();
        episode->SetGameActive(0);
        episode->ResetGameData();
        blSingleton<blTimer>::Instance()->ClearAllPersistentDelays();
        blSingleton<blSerializationManager>::Instance()->SerializeOut(1);
        int level = blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetPlayerLevel();
        int energy = blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetExpendableValue(0);
        int gold = blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetExpendableValue(1);
        int cash = blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetExpendableValue(2);
        BlSaveComplete(level, energy, gold, cash);
        blSingleton<blStateManager>::Instance()->PushState(blSingleton<MainMenuState>::Instance());
        GetApp()->EnteredGameplay(1);
        blSingleton<zfCombatController>::Instance()->SetLevelUpQueued(0);
        blSingleton<zfChatController>::Instance()->SetLevelUpQueued(0);
    } else {
        blSingleton<blStateManager>::Instance()->PopState();
    }
}

// 00269b8c: quitting needs a living player.
void SettingsState::OnMenuConfirm(blEvent* event)
{
    bool dead = blSingleton<EpisodeManager>::Instance()->GetPlayer() != nullptr &&
                blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetSaveData()->unknownD0 == 0;
    if (dead) {
        blPopup* popup = blSingleton<blPopup>::Instance();
        const char* title = blSingleton<blStringManager>::Instance()->GetLocalizedString("Can't quit yet!", 0x81);
        popup->ShowOKPopup(title, blSingleton<blStringManager>::Instance()->GetLocalizedString(
                                      "You must revive before you can quit the episode.", 0x81));
        return;
    }
    m_unknown24 = 1;
    blSingleton<zfChatController>::Instance()->InstantCloseChat();
    blSingleton<zfCombatController>::Instance()->FastDeactivate();
    EpisodeManager* episode = blSingleton<EpisodeManager>::Instance();
    episode->GetSafeHouse(blSingleton<EpisodeManager>::Instance()->GetCurrentLocationHash());
    SafeHouse::HideTutorialArrows();
    blSingleton<blTweener>::Instance()
        ->AddTween(m_pScene, kZAMF_LocationFadeDurationMS, (blTweener::ETweenProgress_Style)0)
        ->TweenFade(1.0f)
        ->WithCallback<SettingsState>(this, &SettingsState::OnFadeOutCB, nullptr);
}

// 00269cd0
void SettingsState::OnResetConfirm(blEvent* event)
{
    m_unknown20 = 1;
    blSingleton<zfChatController>::Instance()->InstantCloseChat();
    blSingleton<zfCombatController>::Instance()->FastDeactivate();
    blSingleton<blTweener>::Instance()
        ->AddTween(m_pScene, kZAMF_LocationFadeDurationMS, (blTweener::ETweenProgress_Style)0)
        ->TweenFade(1.0f)
        ->WithCallback<SettingsState>(this, &SettingsState::OnFadeOutCB, nullptr);
}

// 00269d60
void SettingsState::RefreshFacebookOnNextUpdate(blEvent* event)
{
    m_refreshFacebook = 1;
}

// 00269d70
void SettingsState::RefreshFacebook(blEvent* event)
{
    blNetworkManager* network = blSingleton<blNetworkManager>::Instance();
    network->RemoveEventCallback<SettingsState>(0x192, this, &SettingsState::RefreshFacebookOnNextUpdate);
    if (network->IsLoggedInFb() == 0) {
        m_pFacebookText->SetText(
            blSingleton<blStringManager>::Instance()->GetLocalizedString("Log in to Facebook", 0x81), 0x20, __FILE__,
            __LINE__);
        m_pFacebookName->SetText(
            blSingleton<blStringManager>::Instance()->GetLocalizedString("You are not logged in", 0x81), 0x80,
            __FILE__, __LINE__);
    } else {
        m_pFacebookText->SetText(blSingleton<blStringManager>::Instance()->GetLocalizedString("Log Out", 0x81), 0x20,
            __FILE__, __LINE__);
        m_pFacebookName->SetText(network->GetFacebookName(), 0x80, __FILE__, __LINE__);
    }
}

// 00269ea8
void SettingsState::OnFaceBookTouch(blEvent* event)
{
    blNetworkManager* network = blSingleton<blNetworkManager>::Instance();
    network->RemoveEventCallback<SettingsState>(0x192, this, &SettingsState::RefreshFacebookOnNextUpdate);
    if (network->IsLoggedInFb() == 0) {
        network->LogInFb();
        network->AddEventCallback<SettingsState>(0x192, this, &SettingsState::RefreshFacebookOnNextUpdate, nullptr);
    } else {
        network->LogoutFb();
        RefreshFacebook(event);
    }
}

// 00269f48: the third tap within 3 s of the last opens the issue reporter.
void SettingsState::OnTouchIssue(blEvent* event)
{
    blSingleton<blTimer>::Instance()->RemoveDelay<SettingsState>(this, &SettingsState::OnExpireIssue, nullptr);
    m_issueTouched++;
    if ((u32)m_issueTouched < 3) {
        blSingleton<blTimer>::Instance()->AddDelay<SettingsState>(3000, this, &SettingsState::OnExpireIssue,
            nullptr, 0);
    } else {
        BlIssueReporter_Present(L_OnReportIssueButton, nullptr);
        OnExpireIssue(event);
    }
}

// 00269ff0
void SettingsState::OnExpireIssue(blEvent* event)
{
    m_issueTouched = 0;
}

// 0026a020 (0026a000 thunk)
int SettingsState::HandleBackKey()
{
    bl2dSceneSpriteEvent event(0, GetMainScene(), BlHash("close_btn"), blVec2{0.0f, 0.0f});
    HandleButtonTouch(&event);
    return 1;
}
