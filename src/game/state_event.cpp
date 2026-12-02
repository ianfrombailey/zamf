#include "state_event.h"
#include "Decomp.h"
#include "bl_func.h"
#include "bl_graphics.h"
#include "bl_random.h"
#include "bloo/bl_app.h"
#include "bloo/bl_effectmanager.h"
#include "bloo/bl_eventmanager.h"
#include "bloo/bl_gameobject.h"
#include "bloo/bl_hudmanager.h"
#include "bloo/bl_keyboardmanager.h"
#include "bloo/bl_objectmanager.h"
#include "bloo/bl_popup.h"
#include "bloo/bl_rendermanager.h"
#include "bloo/bl_scenenode.h"
#include "bloo/bl_sceneobject.h"
#include "bloo/bl_soundmanager.h"
#include "bloo/bl_stringmanager.h"
#include "bloo/bl_tweener.h"
#include "bl_teammanager.h"
#include "decorator_player.h"
#include "episode_manager.h"
#include "event_hud.h"
#include "global.h"
#include "loot_manager.h"
#include "promo_hud.h"
#include "state_gameplay.h"
#include "todo_hud.h"
#include "zamf_quests.h"
#include "zamf_utilities.h"
#include "zf_eventmanager.h"
#include "zf_taskmanager.h"
#include "zombie_game.h"

// 003fe98c: the name popup's hints, one at random.
static const char* const s_nameErrors[3] = {"<Names can not be less than 3 letters long.>",
    "<Names can not start with a space.>", "<Names can not contain profanity.>"};

// 0022cca0: 0, or 0xc for a name under two letters or starting with a space or '<'.
static blErrorCode L_NameValid(const char* name)
{
    if (BlStrLen(name) < 2)
        return (blErrorCode)0xc;
    if (BlStrnCmp(name, " ", 1) == 0)
        return (blErrorCode)0xc;
    if (BlStrnCmp(name, "<", 1) == 0)
        return (blErrorCode)0xc;
    return (blErrorCode)0;
}

// 0022bc64 (0022bbd8 base object)
EventState::EventState()
{
    m_pScene = nullptr;
    m_pTimeText = nullptr;
    m_pRankText = nullptr;
    m_isPreviewEvent = 0;
    m_eventID = 0;
    m_unknown38 = 0;
    m_unknown3C = 0;
    m_touchX = 0.0f;
    m_touchY = 0.0f;
    m_touching = 0;
    m_scrolling = 0;
    m_velocity = 0.0f;
    m_minY = 0.0f;
    m_maxY = 0.0f;
}

// 0022bd34 (0022bd00 base object)
EventState::~EventState() {}

// 0022bd8c (0022bd70 thunk): the poster, scrollable between its top and bottom edge, with the event's texts and the
// player's score and rank. no event pops the state.
void EventState::Init()
{
    if (m_eventID == 0) {
        blSingleton<blStateManager>::Instance()->PopState();
        return;
    }
    ZFEventManager* events = blSingleton<ZFEventManager>::Instance();
    blRenderManager* render = blSingleton<blRenderManager>::Instance();
    blStringManager* strings = blSingleton<blStringManager>::Instance();
    render->ClearTextureAtlas(kZAMF_TemporaryAtlas, 1);
    L_SlideHudsOut();
    u32 screenHeight = BlGraphics_GetScreenHeight();
    u32 screenWidth = BlGraphics_GetScreenWidth();
    m_pScene = blSceneObject::CreateAsBl2D("event_fullscreen.bl2d", kZAMF_DefaultMaterial, kZAMF_TemporaryAtlas, 0);
    f32 width = m_pScene->GetWidth();
    f32 height = m_pScene->GetHeight();
    if (blSingleton<blTeamManager>::Instance()->IsTeamsDisabled() == 0)
        m_maxY = BlAbs(height * 0.5f);
    else
        m_maxY = BlAbs(height * 0.25f);
    m_minY = (f32)screenHeight - height * 0.5f;
    m_maxY = m_maxY - 5.0f;
    f32 overhang = BlAbs((f32)screenWidth - width);
    m_pScene->SetPosition(width * 0.5f - overhang * 0.5f, m_minY);
    m_pScene->FlipY();
    IGame::GetGrandParent()->GetNode()->AddChild(m_pScene);
    m_pScene->AddEventCallback(100, this, &EventState::TouchScene, nullptr);
    m_pScene->AddEventCallback(102, this, &EventState::TouchScene, nullptr);
    IGame::GetGrandParent()->AddEventCallback(101, this, &EventState::TouchScene, nullptr);
    blSingleton<blEffectManager>::Instance()->MakeButton(m_pScene, BlHash("close_btn"), BlHash("close_btn_down"), this,
        &EventState::Close, 0, nullptr, 0, 0, blEffectManager::kDefaultButtonSound);
    blSingleton<blEffectManager>::Instance()->MakeButton(m_pScene, BlHash("join_btn1"), BlHash("join_btn1_down"), this,
        &EventState::NamePlayer, 0, nullptr, 0, 0, blEffectManager::kDefaultButtonSound);
    blSingleton<blEffectManager>::Instance()->MakeButton(m_pScene, BlHash("join_btn2"), BlHash("join_btn2_down"), this,
        &EventState::NamePlayer, 0, nullptr, 0, 0, blEffectManager::kDefaultButtonSound);
    if (m_isPreviewEvent != 0) {
        blSingleton<blEffectManager>::Instance()->DisableButton(m_pScene, BlHash("join_btn1"), 1);
        blSingleton<blEffectManager>::Instance()->DisableButton(m_pScene, BlHash("join_btn2"), 1);
    }
    m_pTimeText = blSceneObject::CreateAsFont(BlHash("event_poster:time"), "", GetDefaultFontForDevice(),
        kZAMF_DefaultFontMaterial, 0x20, (blTextAlign)2, 0, __FILE__, __LINE__);
    render->RegisterBl2DSpriteReplacement(m_pScene, BlHash("time_text_marker"), m_pTimeText);
    m_pScoreText = blSceneObject::CreateAsFont(BlHash("event_poster:score"), "", GetDefaultFontForDevice(),
        kZAMF_DefaultFontMaterial, 0x20, (blTextAlign)2, 0, __FILE__, __LINE__);
    render->RegisterBl2DSpriteReplacement(m_pScene, BlHash("currency_text_marker"), m_pScoreText);
    m_pRankText = blSceneObject::CreateAsFont(BlHash("event_poster:rank"), "", GetDefaultFontForDevice(),
        kZAMF_DefaultFontMaterial, 0x20, (blTextAlign)2, 0, __FILE__, __LINE__);
    render->RegisterBl2DSpriteReplacement(m_pScene, BlHash("rank_text_marker"), m_pRankText);
    m_pNameText = blSceneObject::CreateAsFont(BlHash("event_poster:name"), "", GetDefaultFontForDevice(),
        kZAMF_DefaultFontMaterial, 0x20, (blTextAlign)2, 0, __FILE__, __LINE__);
    render->RegisterBl2DSpriteReplacement(m_pScene, BlHash("event_name_marker"), m_pNameText);
    m_pDescriptionText = blSceneObject::CreateAsFont(BlHash("event_poster:description"), "", GetDefaultFontForDevice(),
        kZAMF_DefaultFontMaterial, 0x80, (blTextAlign)2, 0, __FILE__, __LINE__);
    render->RegisterBl2DSpriteReplacement(m_pScene, BlHash("event_description_marker"), m_pDescriptionText);
    m_pHintText = blSceneObject::CreateAsFont(BlHash("event_poster:hint_text"), "", GetDefaultFontForDevice(),
        kZAMF_DefaultFontMaterial, 0x80, (blTextAlign)2, 0, __FILE__, __LINE__);
    render->RegisterBl2DSpriteReplacement(m_pScene, BlHash("hint_text_marker"), m_pHintText);
    m_pTopRankText = blSceneObject::CreateAsFont(BlHash("event_poster:toprank_text"), "", GetTitleFontForDevice(),
        kZAMF_DefaultFontMaterial, 0x80, (blTextAlign)2, 0, __FILE__, __LINE__);
    render->RegisterBl2DSpriteReplacement(m_pScene, BlHash("rewards_text_marker"), m_pTopRankText);
    m_pBountyText = blSceneObject::CreateAsFont(BlHash("event_poster:bounty_text"), "", GetTitleFontForDevice(),
        kZAMF_DefaultFontMaterial, 0x80, (blTextAlign)2, 0, __FILE__, __LINE__);
    render->RegisterBl2DSpriteReplacement(m_pScene, BlHash("bounty_text_marker"), m_pBountyText);
    // the team text reuses the top-rank text's name (faithful).
    m_pTeamText = blSceneObject::CreateAsFont(BlHash("event_poster:toprank_text"), "", GetTitleFontForDevice(),
        kZAMF_DefaultFontMaterial, 0x80, (blTextAlign)2, 0, __FILE__, __LINE__);
    render->RegisterBl2DSpriteReplacement(m_pScene, BlHash("team_text_marker"), m_pTeamText);
    u32 player = BlHash(blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetUUID());
    ZFEventManager::SEventRanking* ranking =
        blSingleton<ZFEventManager>::Instance()->GetPlayerRankingForEvent(player, m_eventID);
    int score = -1;
    int rank = -1;
    if (ranking != nullptr) {
        score = (int)ranking->score;
        rank = (int)ranking->rank;
    }
    char scoreText[0x20];
    char rankText[0x20];
    if (!events->HasPlayerStartedEvent(m_eventID) || rank == -1 || score == -1) {
        L_BlStrCpy(scoreText, "-", 0x20, __FILE__, __LINE__);
        L_BlStrCpy(rankText, blSingleton<blStringManager>::Instance()->GetString(BlHash("event_fullscreen_unranked")),
            0x20, __FILE__, __LINE__);
    } else {
        BlStrPrintf(__FILE__, __LINE__, scoreText, 0x20, "%u", score);
        BlStrPrintf(__FILE__, __LINE__, rankText, 0x20, "%u", rank + 1);
    }
    ZFEventManager::SEvent* data = blSingleton<ZFEventManager>::Instance()->GetEventByID(m_eventID);
    if (data != nullptr) {
        m_pScoreText->SetText(scoreText, 0x20, __FILE__, __LINE__);
        m_pRankText->SetText(rankText, 0x20, __FILE__, __LINE__);
        m_pNameText->SetText(strings->GetLocalizedString(data->name, 0x81), 0x20, __FILE__, __LINE__);
        m_pDescriptionText->SetText(strings->GetLocalizedString(data->description, 0x81), 0x80, __FILE__, __LINE__);
        m_pHintText->SetText(strings->GetLocalizedString(data->hintText, 0x81), 0x80, __FILE__, __LINE__);
        m_pTopRankText->SetText(strings->GetLocalizedString(data->topRewardText, 0x81), 0x80, __FILE__, __LINE__);
        m_pBountyText->SetText(strings->GetLocalizedString(data->bountyRewardText, 0x81), 0x80, __FILE__, __LINE__);
        m_pTeamText->SetText(strings->GetLocalizedString(data->teamRewardText, 0x81), 0x80, __FILE__, __LINE__);
    }
    PromoHud* promo = (PromoHud*)blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_PromoHud);
    if (promo != nullptr)
        promo->SlideUp();
    blSingleton<EpisodeManager>::Instance()->SetEnteringFullScreenUI(0);
    if (m_isPreviewEvent == 0)
        blSingleton<EpisodeManager>::Instance()->CheckTutorialFlag(0x400);
}

// 0022c920
void EventState::SetEvent(u32 id)
{
    m_eventID = id;
}

// 0022c930: joining needs a valid name: an invalid one opens the name popup with the keyboard (OK comes back
// here).
void EventState::NamePlayer(blEvent* event)
{
    blKeyboardManager* keyboard = blSingleton<blKeyboardManager>::Instance();
    DPlayer* player = blSingleton<EpisodeManager>::Instance()->GetPlayer();
    const char* name = player->GetName();
    if (blSingleton<EpisodeManager>::Instance()->IsNameValid(name, 0x80)) {
        Join(nullptr);
        return;
    }
    if (keyboard->IsKeyboardShowing() != 0)
        return;
    blStringManager* strings = blSingleton<blStringManager>::Instance();
    blPopup* popup = blSingleton<blPopup>::Instance();
    blPopup::PopUpInformation info;
    info.type = static_cast<blPopup::EPopUpType>(0x15);
    L_BlStrCpy(info.option1Text, strings->GetLocalizedString("Okay", 0x81), 0x80, __FILE__, __LINE__);
    L_BlStrCpy(info.option2Text, strings->GetLocalizedString("Decline", 0x81), 0x80, __FILE__, __LINE__);
    L_BlStrCpy(info.text, s_nameErrors[BlRandom_NextUInt(0, 2)], 0x204, __FILE__, __LINE__);
    L_BlStrCpy(info.title, strings->GetLocalizedString("Enter your name", 0x81), 0x80, __FILE__, __LINE__);
    info.pTextBuffer = reinterpret_cast<char*>(player->GetSaveData());
    blPopup::SetOption1Callback(&info, this, &EventState::NamePlayer, nullptr);
    popup->ShowPopup(static_cast<blPopup::EPopUpType>(0x15), &info);
    keyboard->ShowKeyboard(static_cast<blKeyboardType>(0), 0x14, name, info.title);
    keyboard->AddEventCallback(kBlEventKeyboardTextChanged, popup, &blPopup::KeyboardInputChanged, nullptr);
    keyboard->AddEventCallback(kBlEventKeyboardDismissed, popup, &blPopup::KeyboardDismissed, player->GetSaveData());
    blKeyboardEvent marker(0x516);
    marker.m_type = 0x516;
    marker.sprite = BlHash("text_field_marker");
    // faithful: the popup's text buffer stands in for the marker object
    marker.pObject = reinterpret_cast<blSceneObject*>(info.text);
    marker.colour = 0xff000000;
    marker.unknownA0 = 4;
    keyboard->RaiseEvent(&marker);
}

// 0022cd14: starts the event (an episode event quits the running episode and plays the event's episode), or
// closes when there is nothing to join.
void EventState::Join(blEvent* event)
{
    ZFEventManager* events = blSingleton<ZFEventManager>::Instance();
    EpisodeManager* episodes = blSingleton<EpisodeManager>::Instance();
    blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetName();
    ZFEventManager::SEvent* data = events->GetEventByID(m_eventID);
    if (data == nullptr) {
        blSingleton<blSoundManager>::Instance()->Play(BlHash("ZAMF_NoCurrency.wav"), 0, 0);
        Close(nullptr);
        return;
    }
    if (L_NameValid(episodes->GetPlayer()->GetName()) != 0) {
        blSingleton<blPopup>::Instance()->ShowOKPopup("Invalid name",
            "Your current name is not valid, please enter a new name before you can join this event");
        Close(nullptr);
        return;
    }
    if (!events->HasEventStarted(*data) || events->IsEventOver(*data)) {
        Close(nullptr);
        return;
    }
    if (events->GetActiveEventID() != 0) {
        Close(nullptr);
        return;
    }
    blEffectManager* effects = blSingleton<blEffectManager>::Instance();
    effects->DisableButton(m_pScene, BlHash("close_btn"), 0);
    blSingleton<blEffectManager>::Instance()->DisableButton(m_pScene, BlHash("join_btn1"), 0);
    blSingleton<blEffectManager>::Instance()->DisableButton(m_pScene, BlHash("join_btn2"), 0);
    if (data == nullptr || data->episode == 0) {
        if (!events->HasPlayerStartedEvent(m_eventID)) {
            events->StartEvent(m_eventID);
            GetApp()->SaveGame(1);
        }
        Close(nullptr);
    } else {
        if (blSingleton<EpisodeManager>::Instance()->IsGameActive() != 0) {
            blSingleton<LootManager>::Instance()->CollectAll();
            episodes->ShelfCurrentEpisodeSaveData();
            episodes->GetQuestManager()->ShelfActiveQuestData();
            blSingleton<ZFTaskManager>::Instance()->ShelfTaskState();
            episodes->QuitCurrentEpisode(1);
        }
        blSingleton<blTweener>::Instance()
            ->AddTween(m_pScene, kZAMF_LocationFadeDurationMS, (blTweener::ETweenProgress_Style)0)
            ->TweenFade(1.0f)
            ->WithCallback(blStateManager::ChangeTransitionCallback, blSingleton<GameplayState>::Instance());
        episodes->SetCurrentEpisode(episodes->FindEpisodeIndexByEpisodeName(data->episode));
        episodes->SetEpisodeFirstTime();
        TodoHud* todo = (TodoHud*)blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_TodoHud);
        if (todo != nullptr)
            todo->RaiseNotice((TodoHud::Notice_Flag)1);
    }
    LogPlayerGoalEvent("Event_Joined_Go", "EventName", kBlFlurryValString, data->name);
    blSingleton<blSoundManager>::Instance()->Play(BlHash("ZAMF_Multiplayer.wav"), 0, 0);
}

// 0022d068: fades out into the state pop, hides the event hud and slides the huds back.
void EventState::Close(blEvent* event)
{
    blSingleton<blEffectManager>::Instance()->DisableButton(m_pScene, BlHash("close_btn"), 0);
    blSingleton<blEffectManager>::Instance()->DisableButton(m_pScene, BlHash("join_btn1"), 0);
    blSingleton<blEffectManager>::Instance()->DisableButton(m_pScene, BlHash("join_btn2"), 0);
    blSingleton<blTweener>::Instance()
        ->AddTween(m_pScene, kZAMF_LocationFadeDurationMS, (blTweener::ETweenProgress_Style)0)
        ->TweenFade(1.0f)
        ->WithCallback(blStateManager::PopTransitionCallback, nullptr);
    blSingleton<EpisodeManager>::Instance()->SetEnteringFullScreenUI(1);
    blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_EventHud)->Hide();
    L_SlideHudsIn();
}

// 0022d17c: drags the poster (steps over 200 are dropped) and keeps a damped velocity for the fling.
void EventState::TouchScene(blEvent* event)
{
    blTouchEvent* touch = static_cast<blTouchEvent*>(event);
    if (event->m_type == 0x65) {
        m_touching = 0;
    } else if (event->m_type == 0x66) {
        f32 delta = touch->m_position.y - m_touchY;
        if (!((f32)200 < delta) && !(-delta > (f32)200)) {
            m_touchY = touch->m_position.y;
            m_pScene->SetY(m_pScene->GetPosition().y + delta);
            if (m_pScene->GetPosition().y <= m_minY) {
                m_pScene->SetY(m_minY);
                m_velocity = 0.0f;
            }
            if (m_pScene->GetPosition().y >= m_maxY) {
                m_pScene->SetY(m_maxY);
                m_velocity = 0.0f;
            }
            m_velocity = m_velocity * 0.72f + 0.42f * delta;
            if (m_velocity > (f32)120)
                m_velocity = (f32)120;
            else if (m_velocity < (f32)-120)
                m_velocity = (f32)-120;
            m_scrolling = 1;
            return;
        }
        m_touchY = touch->m_position.y;
    } else if (event->m_type == 100 && m_touching == 0) {
        m_touching = 1;
        m_touchX = touch->m_position.x;
        m_touchY = touch->m_position.y;
    }
}

// 0022d41c (0022d400 thunk)
void EventState::Cleanup()
{
    blEffectManager* effects = blSingleton<blEffectManager>::Instance();
    if (m_pScene != nullptr) {
        effects->RemoveButton(m_pScene, BlHash("close_btn"));
        effects->RemoveButton(m_pScene, BlHash("join_btn"));
        effects->RemoveButton(m_pScene, BlHash("join_btn2"));
        m_pScene->RemoveEventCallback(100, this, &EventState::TouchScene);
        m_pScene->RemoveEventCallback(102, this, &EventState::TouchScene);
    }
    IGame::GetGrandParent()->RemoveEventCallback(101, this, &EventState::TouchScene);
    if (m_pScene != nullptr) {
        blSingleton<blObjectManager>::Instance()->PrepareToDelete(m_pScene);
        m_pScene = nullptr;
    }
    blSingleton<blRenderManager>::Instance()->ClearTextureAtlas(kZAMF_TemporaryAtlas, 1);
}

// 0022d57c (0022d560 thunk)
void EventState::Pause() {}

// 0022d5a0 (0022d584 thunk)
void EventState::Resume() {}

// 0022d5cc (0022d5a8 thunk): the fling slows by 5 a frame inside the scroll range; the time text shows the time
// left, the time to the start or "Event Over!".
void EventState::Update(IGame* game)
{
    if (m_pScene != nullptr && m_scrolling != 0 && m_touching == 0) {
        if (m_velocity > 0.0f)
            m_velocity = BlMax(m_velocity - 5.0f, 0.0f);
        else
            m_velocity = BlMin(m_velocity + 5.0f, 0.0f);
        f32 y = m_pScene->GetPosition().y + m_velocity;
        if (m_maxY < y) {
            y = m_maxY;
            m_velocity = 0.0f;
        } else if (m_minY > y) {
            y = m_minY;
            m_velocity = 0.0f;
        }
        m_pScene->SetY(y);
        if (BlFloatEqu(m_velocity, 0.0f, 0.01f))
            m_scrolling = 0;
    }
    char text[0x80];
    BlMemZero(text, 0x80);
    ZFEventManager* events = blSingleton<ZFEventManager>::Instance();
    ZFEventManager::SEvent* data = events->GetEventByID(m_eventID);
    if (events->IsEventRunning(*data)) {
        BlSecondsDurationInFriendlyShort(text, 0x80, events->EventTimeRemaining(*data));
        BlStrCat(text, blSingleton<blStringManager>::Instance()->GetLocalizedString(" remaining!", 0x81), 0x80);
    } else if (!events->HasEventStarted(*data)) {
        char time[0x80];
        BlSecondsDurationInFriendlyShort(time, 0x80, events->TimeUntilEvent(*data));
        BlStrPrintf(__FILE__, __LINE__, text, 0x80, "%s %s",
            blSingleton<blStringManager>::Instance()->GetLocalizedString("Starts in: ", 0x81), time);
    } else if (events->HasEventEnded(*data)) {
        BlStrCat(text, blSingleton<blStringManager>::Instance()->GetLocalizedString("Event Over!", 0x81), 0x80);
    }
    m_pTimeText->SetText(text, 0x80, __FILE__, __LINE__);
}

// 0022d8d0 (0022d8b0 thunk)
blSceneObject* EventState::GetMainScene() const
{
    return m_pScene;
}

// 0022d900 (0022d8e0 thunk)
int EventState::HandleBackKey()
{
    Close(nullptr);
    return 1;
}
