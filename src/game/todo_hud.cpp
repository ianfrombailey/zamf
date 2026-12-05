#include "todo_hud.h"
#include "PortConfig.h"

#include <stdio.h>
#include <string.h>
#include <strings.h>

#include "bl_commandbuffer.h"
#include "bl_cooldownmanager.h"
#include "bl_func.h"
#include "bl_permdata.h"
#include "bl_gamecenter.h"
#include "bl_web.h"
#include "episode_manager.h"
#include "default_hud.h"
#include "enemy_hud.h"
#include "event_hud.h"
#include "promo_hud.h"
#include "state_inventory.h"
#include "zf_chatcontroller.h"
#include "zf_combatcontroller.h"
#include "bloo/bl_eventmanager.h"
#include "bloo/bl_hudmanager.h"
#include "bloo/bl_sceneobjectmanager.h"
#include "bloo/bl_soundmanager.h"
#include "global.h"
#include "bl_teammanager.h"
#include "state_mainmenu.h"
#include "zamf_quests.h"
#include "zamf_utilities.h"
#include "zf_multiplayer.h"
#include "loot_manager.h"
#include "safehouse.h"
#include "bloo/bl_carousel.h"
#include "bloo/bl_effectmanager.h"
#include "bloo/bl_levelobject.h"
#include "bloo/bl_objectmanager.h"
#include "bloo/bl_serializationmanager.h"
#include "bloo/bl_rendermanager.h"
#include "bloo/bl_statemanager.h"
#include "bloo/bl_timer.h"
#include "bloo/bl_keyboardmanager.h"
#include "bloo/bl_popup.h"
#include "bloo/bl_sceneobject.h"
#include "bloo/bl_stringmanager.h"
#include "bloo/bl_tweener.h"

// 004105f8..00410650: the save data name, the panel animations and the caller heads.
static u32 s_pendingCollection = BlHash("todo_pending_collection");
static u32 s_menuAmbient = BlHash("menu ambient");
static u32 s_tasksIntro = BlHash("tasks intro");
static u32 s_tasksAmbient = BlHash("tasks ambient");
static u32 s_tasksOutro = BlHash("tasks outro");
static u32 s_friendsIntro = BlHash("friends intro");
static u32 s_friendsAmbient = BlHash("friends ambient");
static u32 s_friendsOutro = BlHash("friends outro");
static u32 s_tasksUpdateIntro = BlHash("tasks update intro");
static u32 s_tasksUpdateAmbient = BlHash("tasks update ambient");
static u32 s_tasksUpdateOutro = BlHash("tasks update outro");
static u32 s_incomingCallIntro = BlHash("incoming call intro");
static u32 s_incomingCallAmbient = BlHash("incoming call ambient");
static u32 s_incomingCallOutro = BlHash("incoming call outro");
static u32 s_headBigboss = BlHash("head_bigboss");
static u32 s_headHobo = BlHash("head_hobo");
static u32 s_headRed = BlHash("head_red");
static u32 s_headScavenger = BlHash("head_scavenger");
static u32 s_headScientist = BlHash("head_scientist");
static u32 s_headViolet = BlHash("head_violet");
static u32 s_headWuss = BlHash("head_wuss");
static u32 s_walkieTalkie = BlHash("walkie_talkie");
static u32 s_walkieTalkieSmall = BlHash("walkie_talkie_small");

// port: the original enables the facebook sign in button here. the ports have no facebook, so it is hidden.
static void L_ShowFacebookSignIn(blSceneObject* top)
{
    if (PortConfig_Facebook())
        blSingleton<blEffectManager>::Instance()->EnableButton(top, BlHash("facebook_sign_in_btn"));
    else {
        blSingleton<blEffectManager>::Instance()->DisableButton(top, BlHash("facebook_sign_in_btn"), 1);
        // the "f" beside the name (team_top_info.bl2d), never touched by the original code.
        top->HideBl2DSprite(BlHash("facebook_icon"));
    }
}

// 003feac4: the name rules shown in the name popup (an array in the data section, its object not known).
static const char* const s_nameErrors[2] = {"<Names can not be less than 3 letters long.>",
    "<Names can not start with a space.>"};

// the carousel's item touched event (0x384): the item index at +c (weak, its class not known).
struct L_CarouselEvent : blEvent {
    u32 index; // 0x0c
};

// 003be080
static const f32 s_activeIntroX = 50.0f;

// 0029dbc8: the size of the carousel (the same on every device).
static blVec2 L_GetCarouselSize()
{
    blVec2 size = {0.0f, 0.0f};
    size.x = 530.0f;
    size.y = 288.0f;
    u32 device = BlGetDeviceType();
    if (device < 8 && ((1u << device) & 0xb0) != 0) {
        size.x = 530.0f;
        size.y = 288.0f;
    }
    return size;
}

void L_GenerateGoalsString(char* text, u32 size, blQuestTodoGoal& goal, u32 group);

// 0029dc20
static f32 L_GetUnknown312()
{
    BlGetDeviceType();
    return 312.0f;
}

// 0029dc44: the width of the update progress bar.
static f32 L_GetProgressBarWidth()
{
    BlGetDeviceType();
    return 218.0f;
}

// 0029dc68: the bounds adjustment of the collapsed panel (the same on every device).
static blVec2 L_GetCollapsedBoundsAdjust()
{
    blVec2 adjust = {0.0f, 0.0f};
    u32 device = BlGetDeviceType();
    if (device < 8 && ((1u << device) & 0xb0) != 0) {
        adjust.x = -310.0f;
        adjust.y = -250.0f;
    } else {
        adjust.x = -310.0f;
        adjust.y = -250.0f;
    }
    return adjust;
}

// 0029dcc0: the bounds offset of the collapsed panel (the same on every device).
static blVec2 L_GetCollapsedBoundsOffset()
{
    blVec2 offset = {0.0f, 0.0f};
    offset.x = 280.0f;
    offset.y = -230.0f;
    u32 device = BlGetDeviceType();
    if (device < 8 && ((1u << device) & 0xb0) != 0) {
        offset.x = 280.0f;
        offset.y = -230.0f;
    }
    return offset;
}

// 002a5ce4: the progress of a counted goal (scavenge, kill, task, fetch) from the episode variables: the
// summed counts * 1000 plus the variables; any other goal counts as 1.
static int L_GetGoalProgress(const blQuestTodoGoal& goal, u32 group)
{
    if (goal.command->hash != BlHash("scavenge") && goal.command->hash != BlHash("kill") &&
        goal.command->hash != BlHash("task") && goal.command->hash != BlHash("fetch"))
        return 1;
    char type[0x20];
    if (goal.command->hash == BlHash("scavenge"))
        BlStrPrintf(__FILE__, __LINE__, type, sizeof(type), "scavenge");
    else if (goal.command->hash == BlHash("kill"))
        BlStrPrintf(__FILE__, __LINE__, type, sizeof(type), "killcount");
    else if (goal.command->hash == BlHash("task"))
        BlStrPrintf(__FILE__, __LINE__, type, sizeof(type), "task");
    else if (goal.command->hash == BlHash("fetch"))
        BlStrPrintf(__FILE__, __LINE__, type, sizeof(type), "fetch");
    int counted = 0;
    int progress = 0;
    for (u32 i = 0; i < goal.command->numArgs; i++) {
        // an argument 0 after an argument 1 is a fixed count
        if (i != 0 && goal.command->args[i] == 0 && goal.command->args[i - 1] == 1) {
            counted += goal.args[i];
            continue;
        }
        char name[0x80];
        if (goal.command->hash == BlHash("task"))
            BlStrPrintf(__FILE__, __LINE__, name, sizeof(name), "%u%u%u%u%s", group, BlHash(goal.desc), goal.args[i],
                goal.args[1], type);
        else
            BlStrPrintf(__FILE__, __LINE__, name, sizeof(name), "%u%u%u%s", group, BlHash(goal.desc), goal.args[i],
                type);
        progress += blSingleton<EpisodeManager>::Instance()->GetVariable(BlHash(name));
    }
    return counted * 1000 + progress;
}

// 0029b410
void TodoHud::OnRefreshActive(blEvent* event)
{
    RefreshOpenActive(event);
}

// 0029b428
blSceneObject* TodoHud::GetMainPanel()
{
    return m_panels[0]->GetScene();
}

// 0029e66c
void TodoHud::OnConflictingData(blEvent* event)
{
}

// 002a305c
void TodoHud::SwitchLeaderboards(blEvent* event)
{
    RequestLeaderboardData(static_cast<u32>(reinterpret_cast<uintptr_t>(event->m_pUserData)));
}

// 002a2324
void TodoHud::HideLoadingText()
{
    blSceneObject* panel = m_panels[0]->GetScene();
    if (panel != nullptr) {
        m_pLoadingText->SetVisible(0);
        blSingleton<blRenderManager>::Instance()->UnregisterBl2DSpriteReplacement(panel->GetUniqueID(),
            m_pLoadingText->GetUniqueID());
        m_loading = 0;
    }
}

// 002a23a4
void TodoHud::SetSearchText(const char* text)
{
    m_pSearchText->SetText(text, 0x20, __FILE__, __LINE__);
    m_panels[0]->GetScene()->ShowBl2DSprite(BlHash("text_field"), 0);
}

// 002ac258
void TodoHud::RefreshMyTeamData()
{
    if (blSingleton<blTeamManager>::Instance()->IsTeamsDisabled() != 0)
        return;
    blSingleton<blTeamManager>::Instance()->RefreshTeamData(nullptr);
    blSingleton<blTeamManager>::Instance()->AddEventCallback(0x1bc2, this, &TodoHud::OnMyTeamInfoUpdated, nullptr);
}

// 002ac798: back to the team page: the team data is cleared and the page rebuilt.
void TodoHud::OnReturnToTeamSelected(blEvent* event)
{
    BlMemZero(&m_teamData, 0x3a4);
    ClearPage(0);
    m_unknown7CC = 1;
    m_unknown7BC = 1;
    PopulatePage();
}

// 002ac90c
void TodoHud::OnTeamSettingsSelected(blEvent* event)
{
}

// 002ad954
void TodoHud::OnCreateTeamCancelled(blEvent* event)
{
    if (blSingleton<blKeyboardManager>::Instance()->IsKeyboardShowing() != 0)
        blSingleton<blKeyboardManager>::Instance()->HideKeyboard();
}

// 002af36c
void TodoHud::OnHideGoalsOrContacts(blEvent* event)
{
    blSceneObject* panel = m_panels[0]->GetScene();
    if (m_unknown7C8 != 0 || m_unknown7CC != 0) {
        panel->SetAnimState(static_cast<blSceneObject::EBl2DAnim_State>(1), s_menuAmbient, 0);
        HidePagesAndRefreshButtons();
    }
}

// 002af818
TodoHud::SQueuedItem::SQueuedItem()
{
}

// 002af830
TodoHud::SQueuedItem::~SQueuedItem()
{
}

// 002af848
TodoHud::SQueuedItem& TodoHud::SQueuedItem::operator=(const SQueuedItem& other)
{
    type = other.type;
    pData = other.pData;
    callback = other.callback;
    return *this;
}

// 002afee8
TodoHud::SQueuedItem::SQueuedItem(const SQueuedItem& other) : type(other.type), pData(other.pData),
    callback(other.callback)
{
}

// 002b2100
void TodoHud::OnTweenComplete(blEvent* event)
{
    m_tweening = 0;
}

// 002b2be0
void TodoHud::OnSigninFacebook(blEvent* event)
{
    blSingleton<blNetworkManager>::Instance()->LogInFb();
}

// 002b2bfc
void TodoHud::OnLaunchGameCircle(blEvent* event)
{
    BlGameCenter_LaunchAchievementsTab(nullptr);
}

// 002b2c10: signed in (or on a market without game center sign in) opens the achievements, else signs in.
void TodoHud::OnSigninGamecenter(blEvent* event)
{
    blNetworkManager* network = blSingleton<blNetworkManager>::Instance();
    bool signedIn;
    if (BlGetCurrentMarketType() != 1 && blSingleton<blNetworkManager>::Instance()->IsLoggedInGameCenter() == 0)
        signedIn = false;
    else
        signedIn = true;
    if (signedIn) {
        BlGameCenter_LaunchAchievementsTab(
            BlWeb_GetGamecenterMgr(blSingleton<blNetworkManager>::Instance()->GetWebInterface()));
    } else {
        network->LogInGC();
    }
}

// copies the event the refresh runs with.
static void L_CopyRefreshEvent(blNetworkEvent& to, blEvent* event)
{
    blNetworkEvent* from = static_cast<blNetworkEvent*>(event);
    to.m_pSender = from->m_pSender;
    to.m_type = from->m_type;
    to.m_pUserData = from->m_pUserData;
    to.m_pData = from->m_pData;
}

// 002b2c70
void TodoHud::RefreshFacebookOnNextUpdate(blEvent* event)
{
    m_refreshFacebook = 1;
    if (event != nullptr)
        L_CopyRefreshEvent(m_refreshEvent, event);
}

// 002b2ca4
void TodoHud::RefreshGamecenterOnNextUpdate(blEvent* event)
{
    m_refreshGamecenter = 1;
    if (event != nullptr)
        L_CopyRefreshEvent(m_refreshEvent, event);
}

// 002b48d0
void TodoHud::OnShareQuest(blEvent* event)
{
    blSingleton<blPopup>::Instance()->ShowOKPopup(
        blSingleton<blStringManager>::Instance()->GetLocalizedString("Not implemented", 0x81),
        blSingleton<blStringManager>::Instance()->GetLocalizedString("Feature isn't done yet, sorry.", 0x81));
}

// 002b556c: the check mark pops back to full size.
void TodoHud::CheckMarkAnimPartTwo(blEvent* event)
{
    blSingleton<blTweener>::Instance()
        ->AddTween(static_cast<blSceneObject*>(event->m_pSender), 75, static_cast<blTweener::ETweenProgress_Style>(0))
        ->TweenScaleX(1.0f)
        ->TweenScaleY(1.0f);
}

// 002b69a8
void TodoHud::OnActiveCollapsed(blEvent* event)
{
    blSingleton<blTweener>::Instance()
        ->AddTween(m_pActive, 125, static_cast<blTweener::ETweenProgress_Style>(0))
        ->TweenX(m_activeX);
    m_activeState = 4;
}

// 002b7518
void TodoHud::OnFriendAPIDataReady(blEvent* event)
{
    APIDataReturned(0x1b59);
    m_pendingPopulate = &TodoHud::PopulateFriendsTab;
}

// 002b7880
void TodoHud::OnSearchAPIDataReady(blEvent* event)
{
}

// 000c7a84: inline in the original.
TodoHud::SGoal* TodoHud::GetActiveGoal()
{
    return &m_activeGoal;
}

static void L_ReleaseCharacter(TodoHud* hud);

// 002b7bb4
void TodoHud::ClearAll(int unknown)
{
    ClearActive();
    ClearCalls();
    m_queue.Clear();
    DismissCall();
    if (unknown != 0) {
        blSceneObject* main = m_panels[0]->GetScene();
        main->RemoveEventCallback(100, this, &TodoHud::OnTouchCollectAchievement);
        main->RemoveEventCallback(100, this, &TodoHud::OnTouchComplete);
        blSingleton<blTimer>::Instance()->RemoveDelay(this);
    }
    L_ReleaseCharacter(this);
    m_unknown7D4 = 0;
    m_unknown7D0 = 0;
}

// 001aaf40: inline in the original.
int TodoHud::IsBusy()
{
    if (m_unknown7D0 == 0 && m_unknown7D4 == 0)
        return 0;
    return 1;
}

// 001aaf6c: inline in the original.
int TodoHud::IsOpen()
{
    if (m_unknown7C8 == 0 && m_unknown7CC == 0 && m_unknown7D4 == 0)
        return 0;
    return 1;
}

// 002b7a64
void TodoHud::ClearActive()
{
    m_activeGoal.name = 0xffffffff;
    blSingleton<EpisodeManager>::Instance()->SetCurrentQuestHash(0);
}

// 001aaf0c: inline in the original.
void TodoHud::ClearCalls()
{
    m_calls.Clear();
    DismissCall();
    m_pCallData = nullptr;
    m_unknown7D4 = 0;
}

// 002b15c4
void TodoHud::SlideHudOut()
{
    m_unknown308 = 1;
    CloseTodoOrSocial();
    blSceneObject* main = m_panels[0]->GetScene();
    blSingleton<blTweener>::Instance()
        ->AddTween(main, 250, static_cast<blTweener::ETweenProgress_Style>(4))
        ->TweenY(m_panelHiddenPos.y)
        ->WithCallback<TodoHud>(this, &TodoHud::SlideOutCompleteCallBack, nullptr);
    main->SetTouchable(0);
    blSceneObject* active = m_panels[1]->GetScene();
    if (m_activeState != 4) {
        OnCloseActive(nullptr);
        blSingleton<blTweener>::Instance()
            ->AddTween(active, 250, static_cast<blTweener::ETweenProgress_Style>(4))
            ->TweenX(m_activeX)
            ->WithCallback<TodoHud>(this, &TodoHud::SlideOutCompleteCallBack, nullptr);
    }
}

// 002b9fd8: bloo::blShittyList<blGraphIterator>::Length, a template member emitted here (bl_graph.h is main's).
static u32 L_ListLength(bloo::BlGraph::List* list)
{
    u32 count = 0;
    for (bloo::BlGraph::List::ListItr* itr = list->GetHead(); itr != nullptr && itr != list->GetTail(); itr = itr->next)
        count++;
    return count;
}

// 002add10: the move points toward the open goals of the active group light up (6 at most).
void TodoHud::RefreshTracking()
{
    if (blSingleton<EpisodeManager>::Instance()->IsInBetweenScenes() == 0)
        blSingleton<EpisodeManager>::Instance()->RefreshMovePoints();
    if (m_activeGoal.name == 0xffffffff)
        return;
    m_trackedCount = 0;
    ZFQuests* quests = blSingleton<EpisodeManager>::Instance()->GetQuestManager();
    bloo::BlGraph* graph = blSingleton<EpisodeManager>::Instance()->GetGraph();
    for (u32 i = 0;; i++) {
        bool more;
        if (i < m_activeGoal.numGoals && m_trackedCount < 6)
            more = true;
        else
            more = false;
        if (!more)
            break;
        blQuestTodoGoal* goal = &m_activeGoal.goals[i];
        if (quests->IsGoalCompleted(m_activeGoal.title, i))
            continue;
        bool hasNode;
        if (goal->unknown38 == BlHash("") || goal->unknown38 == 0)
            hasNode = false;
        else
            hasNode = true;
        if (!hasNode)
            continue;
        bloo::BlGraph::List* path = graph->FindNode(goal->unknown38);
        bool found;
        if (path == nullptr || L_ListLength(path) < 2)
            found = false;
        else
            found = true;
        if (found)
            m_tracked[m_trackedCount++] = path->GetHead()->next->node->node;
    }
    for (u32 i = 0; i < m_trackedCount; i++)
        blSingleton<EpisodeManager>::Instance()->HighlightMovePoint(m_tracked[i]->name);
}

// 002b7a88: no notice in the tutorial before level 2 and the Talk variable.
void TodoHud::RaiseNotice(TodoHud::Notice_Flag flag)
{
    if (blSingleton<EpisodeManager>::Instance()->IsTutorialEpisode() != 0) {
        int hide;
        if (blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetAttributeValue(ICharacter::kAttributeLevel) < 2 ||
            blSingleton<EpisodeManager>::Instance()->GetVariable(BlHash("Talk")) < 1)
            hide = 1;
        else
            hide = 0;
        if (hide)
            return;
    }
    blSceneObject* main = m_panels[0]->GetScene();
    switch (flag) {
    case 0:
        main->ShowBl2DSprite(BlHash("goals_notice_yellow"), 0);
        break;
    case 1:
        main->ShowBl2DSprite(BlHash("contacts_notice_yellow"), 0);
        break;
    case 2:
        main->ShowBl2DSprite(BlHash("inventory_notice_yellow"), 0);
        break;
    case 3:
        main->ShowBl2DSprite(BlHash("premium_notice_yellow"), 0);
        break;
    }
}

// 002b7de4: an open page closes first, then the active plate.
int TodoHud::HandleBackKey()
{
    if (m_unknown7C8 == 0 && m_unknown7CC == 0) {
        if (m_activeState == 0) {
            OnCloseActive(nullptr);
            return 1;
        }
        return 0;
    }
    OnHideGoalsOrContacts(nullptr);
    return 1;
}

// 002b148c
void TodoHud::DismissCall()
{
    if (m_unknown7D4 == 0)
        return;
    blSceneObject* main = m_panels[0]->GetScene();
    blSingleton<blTimer>::Instance()->RemoveDelay(this, &TodoHud::OnPickUpCall, nullptr);
    main->RemoveEventCallback(100, this, &TodoHud::OnPickUpCall);
    main->ClearAnimationQueue();
    main->SetAnimState(static_cast<blSceneObject::EBl2DAnim_State>(1), s_menuAmbient, 0);
    main->QueueAnimation(s_incomingCallOutro, 0, 1, static_cast<blSceneObject::EBl2DAnim_State>(0), 0xffffffff);
    m_unknown7D4 = 0;
    m_pCallData = nullptr;
    blSingleton<EpisodeManager>::Instance()->RefreshNPCs();
    blSingleton<blTimer>::Instance()->AddDelay(500, this, &TodoHud::ProcessQueue, nullptr, 0);
}

// 002b1704
void TodoHud::SlideHudIn()
{
    m_unknown308 = 0;
    if (blSingleton<zfCombatController>::Instance()->IsActive() != 0)
        return;
    blSceneObject* main = m_panels[0]->GetScene();
    main->SetVisible(1);
    main->SetTouchable(1);
    blSingleton<blTweener>::Instance()
        ->AddTween(main, 250, static_cast<blTweener::ETweenProgress_Style>(4))
        ->TweenY(m_panelPos.y);
    blSceneObject* active = m_panels[1]->GetScene();
    active->SetVisible(1);
    if (m_activeState != 4) {
        blSingleton<blTweener>::Instance()
            ->AddTween(active, 250, static_cast<blTweener::ETweenProgress_Style>(4))
            ->TweenX(m_unknown25C.x);
    }
}

// 002af308
void TodoHud::CloseTodoOrSocial()
{
    blSceneObject* panel = m_panels[0]->GetScene();
    if (m_unknown7C8 != 0 || m_unknown7CC != 0) {
        panel->SetAnimState(static_cast<blSceneObject::EBl2DAnim_State>(1), s_menuAmbient, 0);
        HidePagesAndRefreshButtons();
    }
}

// 002a2164
void TodoHud::RegisterForEvents(blQuestsController* quests)
{
    ZFQuests* events = static_cast<ZFQuests*>(quests);
    events->AddEventCallback(0x7d0, this, &TodoHud::OnGoalComplete, nullptr);
    events->AddEventCallback(0x7d1, this, &TodoHud::OnQuestStarted, nullptr);
    events->AddEventCallback(0x7d2, this, &TodoHud::OnQuestComplete, nullptr);
    events->AddEventCallback(0x7d3, this, &TodoHud::OnQuestFailed, nullptr);
    events->AddEventCallback(0x7d4, this, &TodoHud::OnGoalProgress, nullptr);
}

// 002a14f0: the inner frames are loaded once.
void TodoHud::CreateReferences()
{
    if (m_pUnknown1B8 == nullptr)
        m_pUnknown1B8 = blSceneObject::CreateAsBl2D("goals_inner_frame.bl2d", kZAMF_DefaultMaterial, 0,
            GetHudSceneBatchLoaderForDevice());
    if (m_pUnknown1BC == nullptr)
        m_pUnknown1BC = blSceneObject::CreateAsBl2D("achievements_inner_frame.bl2d", kZAMF_DefaultMaterial, 0,
            GetHudSceneBatchLoaderForDevice());
}

// 002a2818: -1 shows a dash.
void TodoHud::SetGroupScore(u32 score)
{
    char text[32];
    if (score == 0xffffffff)
        BlStrPrintf(__FILE__, __LINE__, text, 0x20, "-");
    else
        BlStrPrintf(__FILE__, __LINE__, text, 0x20, "%u", score);
    m_pUnknown220->SetText(text, 0x20, __FILE__, __LINE__);
}

// 002a28bc: -1 shows a dash, else the rank from 1.
void TodoHud::SetGroupRank(u32 rank)
{
    char text[32];
    if (rank == 0xffffffff)
        BlStrPrintf(__FILE__, __LINE__, text, 0x20, "-");
    else
        BlStrPrintf(__FILE__, __LINE__, text, 0x20, "%u", rank + 1);
    m_pUnknown21C->SetText(text, 0x20, __FILE__, __LINE__);
}

// the rate prompt flag: set once a goal is done unless this OS version was rated. the same code is written out in
// OnGoalComplete and OnQuestComplete.
static void L_FlagGoalCompleted()
{
    if (BlPermData_GetUInt(BlHash("given_free_energy")) != 0)
        blSingleton<EpisodeManager>::Instance()->SetVariable(BlHash("goal_completed"), 2, 0);
    char rated[32];
    snprintf(rated, 0x20, "rated_%s", BlGetOSVersion());
    bool flag;
    if (blSingleton<EpisodeManager>::Instance()->GetVariable(BlHash("goal_completed")) < 2 &&
        BlPermData_GetUInt(BlHash(rated)) == 0)
        flag = true;
    else
        flag = false;
    if (flag)
        blSingleton<EpisodeManager>::Instance()->SetVariable(BlHash("goal_completed"), 1, 0);
}

// 002b71c4: hidden goals show no update.
void TodoHud::OnGoalComplete(blEvent* event)
{
    if (event->m_type != 2000)
        return;
    const blQuestTodoGoal* goal = static_cast<const blQuestTodoGoal*>(event->m_pUserData);
    if (goal != nullptr && (goal->desc == nullptr || strncasecmp(goal->desc, "[Hidden]", 8) == 0))
        return;
    const blQuestTodoGroup* group = static_cast<ZFQuestEvent*>(event)->m_pGroup;
    ShowUpdate(group, 0, 0);
    if (group->name == m_activeGoal.name) {
        if (m_activeState == 3)
            OnOpenActive(nullptr);
        if (m_refreshQueued == 0) {
            m_refreshQueued = 1;
            blSingleton<blTimer>::Instance()->AddDelay(125, this, &TodoHud::OnRefreshActive, nullptr, 0);
        }
    }
    L_FlagGoalCompleted();
}

// 002b6fbc: the started quest becomes the active goal.
void TodoHud::OnQuestStarted(blEvent* event)
{
    const blQuestTodoGroup* group = static_cast<ZFQuestEvent*>(event)->m_pGroup;
    if (event->m_type != 0x7d1 || group == nullptr)
        return;
    BlMemCpy(&m_activeGoal, group, sizeof(m_activeGoal));
    blSingleton<EpisodeManager>::Instance()->SetCurrentQuestHash(m_activeGoal.name);
    if (m_activeState == 0) {
        m_activeState = 2;
        blSingleton<blTimer>::Instance()->RemoveDelay(this, &TodoHud::OnCloseActive, nullptr);
        blSingleton<blTimer>::Instance()->AddDelay(500, this, &TodoHud::OnCloseActive, nullptr, 0);
    } else if (m_activeState != 2) {
        if (m_activeState == 4)
            IntroduceActive();
        else if (m_activeState == 3)
            OnOpenActive(nullptr);
        else
            RefreshOpenActive(nullptr);
    }
    m_unknown270 = 1;
    RefreshTracking();
}

// 002b6d90
void TodoHud::OnQuestComplete(blEvent* event)
{
    if (event->m_type != 0x7d2)
        return;
    const blQuestTodoGroup* group = static_cast<ZFQuestEvent*>(event)->m_pGroup;
    if (m_activeGoal.name == group->name) {
        m_activeCompleted = 1;
        if (m_refreshQueued == 0) {
            m_refreshQueued = 1;
            blSingleton<blTimer>::Instance()->AddDelay(125, this, &TodoHud::OnRefreshActive, nullptr, 0);
        }
    }
    ShowUpdate(group, 1, 0);
    L_FlagGoalCompleted();
}

// 002b6f24
void TodoHud::OnQuestFailed(blEvent* event)
{
    if (event->m_type != 0x7d3)
        return;
    if (m_activeGoal.name != static_cast<ZFQuestEvent*>(event)->m_pGroup->name)
        return;
    m_activeFailed = 1;
    if (m_refreshQueued == 0) {
        m_refreshQueued = 1;
        blSingleton<blTimer>::Instance()->AddDelay(125, this, &TodoHud::OnRefreshActive, nullptr, 0);
    }
}

// 002b70f4: hidden goals show no update.
void TodoHud::OnGoalProgress(blEvent* event)
{
    if (event->m_type != 0x7d4)
        return;
    const blQuestTodoGoal* goal = static_cast<const blQuestTodoGoal*>(event->m_pUserData);
    if (goal != nullptr && (goal->desc == nullptr || strncasecmp(goal->desc, "[Hidden]", 8) == 0))
        return;
    const blQuestTodoGroup* group = static_cast<ZFQuestEvent*>(event)->m_pGroup;
    if (group->name == m_activeGoal.name && m_refreshQueued == 0) {
        m_refreshQueued = 1;
        blSingleton<blTimer>::Instance()->AddDelay(125, this, &TodoHud::OnRefreshActive, nullptr, 0);
    }
    ShowUpdate(group, 0, 0);
}

// 002b4d70: a hidden plate waits for the open refresh.
void TodoHud::IntroduceActive()
{
    if (m_activeState != 4)
        return;
    if (m_pActive->IsVisible(0) == 0) {
        blSingleton<blTimer>::Instance()->AddDelay(250, this, &TodoHud::RefreshOpenActive, nullptr, 0);
    } else {
        m_activeState = 5;
        blSingleton<blTweener>::Instance()
            ->AddTween(m_pActive, 125, static_cast<blTweener::ETweenProgress_Style>(0))
            ->TweenX(s_activeIntroX)
            ->WithCallback<TodoHud>(this, &TodoHud::OnActiveIntroduced, nullptr);
    }
}

// 002b5e48: opens the collapsed active plate: lays out its goal lines, the expiry countdown and grows the plate.
void TodoHud::OnOpenActive(blEvent* event)
{
    m_unknown270 = 0;
    if (m_activeState != 3 || m_activeGoal.name == static_cast<u32>(-1))
        return;
    ZFQuests* quests = blSingleton<EpisodeManager>::Instance()->GetQuestManager();
    m_activeState = 1;
    blSingleton<blEffectManager>::Instance()->RemoveButton(m_pActiveAmbient, BlHash("ambient"));
    blSingleton<blEffectManager>::Instance()->RemoveButton(m_pActiveAmbient, BlHash("ambient"));
    m_pUnknown2FC->SetVisible(0);
    m_pUnknown2F8->SetText(blSingleton<blStringManager>::Instance()->GetLocalizedString(m_activeGoal.title, 0x80), 0x80,
        __FILE__, __LINE__);
    f32 y = 75.0f;
    u32 line = 0;
    f32 firstHeight = m_activeElements[0].pUnknown4->GetRealHeight();
    for (u32 i = 0; i < m_activeGoal.numGoals && line < 5; i++) {
        blQuestTodoGoal& goal = m_activeGoal.goals[i];
        if (goal.desc == nullptr || strncasecmp(goal.desc, "[Hidden]", 8) == 0)
            continue;
        int completed = quests->IsGoalCompleted(m_activeGoal.title, i);
        char text[0x80];
        L_GenerateGoalsString(text, 0x80, goal, m_activeGoal.name);
        m_activeElements[line].pUnknown0->SetText(text, 0x80, __FILE__, __LINE__);
        f32 textHeight = blSingleton<blRenderManager>::Instance()->GetTextHeight(m_activeElements[line].pUnknown0,
            static_cast<blTextAlign>(0));
        f32 width = m_activeElements[line].pUnknown0->GetRealWidth();
        m_activeElements[line].pUnknown0->SetPosition(width / 2.0f + 40.0f,
            25.0f - y - textHeight / 2.0f + firstHeight / 2.0f);
        m_activeElements[line].pUnknown4->SetPosition(22.5f, 25.0f - y);
        m_activeElements[line].pCheck->SetVisible(completed);
        m_activeElements[line].pUnknown4->SetColour(BlColour_FromHexString("F3C903"), 0xffffffff);
        m_activeElements[line].pCheck->SetColour(BlColour_FromHexString("F3C903"), 0xffffffff);
        y += textHeight;
        line++;
    }
    y += 10.0f;
    if (line != 5)
        m_activeElements[line].pUnknown0->SetText("", 1, __FILE__, __LINE__);
    m_pUnknown300->SetPosition(270.0f, 40.0f - y);
    if (m_activeGoal.expirySecs == -1 || m_activeGoal.expirySecs == 0) {
        m_pUnknown304->SetText("", 0x80, __FILE__, __LINE__);
    } else {
        void* handle = blSingleton<EpisodeManager>::Instance()->GetQuestManager()->GetQuestHandle();
        f64 seconds = static_cast<u32>(
            BlQuests_SecondsUntilExpiry(handle, &m_activeGoal));
        blSingleton<blTimer>::Instance()->AddDelay(999, this, &TodoHud::OnTimerTick, nullptr, 0);
        char duration[0x80];
        BlSecondsDurationInFriendlySuperShort(duration, 0x80, static_cast<int>(seconds));
        m_pUnknown304->SetText(duration, 0x80, __FILE__, __LINE__);
    }
    blVec2 dims = {285.0f, y};
    blSingleton<blTweener>::Instance()->RemoveTween(m_pActiveButton);
    blSingleton<blTweener>::Instance()
        ->AddTween(m_pActiveButton, 200, static_cast<blTweener::ETweenProgress_Style>(0))
        ->TweenDimensions(dims)
        ->TweenX(285.0f * 0.5f)
        ->TweenY(static_cast<f32>(static_cast<f64>(-y) * 0.5 + 25.0))
        ->WithCallback<TodoHud>(this, &TodoHud::OnOpenedActive, nullptr);
}

// 002ada58: the saved current quest becomes the active goal (the last one by default) and the plate follows it.
void TodoHud::RefreshActiveHud()
{
    ZFQuests* quests = blSingleton<EpisodeManager>::Instance()->GetQuestManager();
    if (m_activeGoal.name == static_cast<u32>(-1)) {
        u32 current = blSingleton<EpisodeManager>::Instance()->GetCurrentQuestHash();
        u32 count = BlQuests_GetNumActiveTodoGroups(quests->GetQuestHandle());
        if (m_activeState == 0)
            OnCloseActive(nullptr);
        if (current == 0) {
            if (count != 0) {
                BlMemCpy(&m_activeGoal, BlQuests_GetActiveTodoGroup(quests->GetQuestHandle(), count - 1), sizeof(m_activeGoal));
                blSingleton<EpisodeManager>::Instance()->SetCurrentQuestHash(m_activeGoal.name);
            }
        } else if (count == 0) {
            blSingleton<EpisodeManager>::Instance()->SetCurrentQuestHash(0);
        } else {
            for (u32 i = 0; i < count; i++) {
                const blQuestTodoGroup* group = BlQuests_GetActiveTodoGroup(quests->GetQuestHandle(), i);
                if (*reinterpret_cast<const u32*>(group) == current) {
                    BlMemCpy(&m_activeGoal, group, sizeof(m_activeGoal));
                    break;
                }
            }
        }
        if (m_activeGoal.name == static_cast<u32>(-1)) {
            GetMainPanel()->HideBl2DSprite(BlHash("goals_notice_yellow"));
            if (m_activeState == 3) {
                HideActive();
            } else {
                blVec2 pos = {m_activeX, m_activeY};
                m_pActive->SetPosition(pos);
            }
        } else {
            m_unknown270 = 1;
            if (m_activeState == 4)
                IntroduceActive();
            else if (m_activeState == 3)
                OnOpenActive(nullptr);
        }
    } else {
        if (m_activeState == 4) {
            m_unknown270 = 1;
            IntroduceActive();
        }
        if (m_activeState == 0) {
            int line = 0;
            for (u32 i = 0; i < m_activeGoal.numGoals && line < 5; i++) {
                const blQuestTodoGoal* goal = &m_activeGoal.goals[i];
                if (goal->desc != nullptr && strncasecmp(goal->desc, "[Hidden]", 8) != 0) {
                    m_activeElements[line].pCheck->SetVisible(quests->IsGoalCompleted(m_activeGoal.title, i));
                    line++;
                }
            }
        }
    }
    RefreshTracking();
}

// 002b86c4
void TodoHud::SpawnPendingCollectables()
{
    blSceneObject* player = blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetSceneObject();
    LootManager::SLoot* loot = blSingleton<LootManager>::Instance()->CreateLootContainer(player);
    for (u32 i = 0; i < m_save.count; i++) {
        if (m_save.items[i].type == 4) {
            u32 item = m_save.items[i].count;
            blSingleton<LootManager>::Instance()->AddLootItem(loot, item, 1, 1,
                static_cast<int>(player->GetWorldPos(0).x), 0.0f, 0);
        } else {
            blSingleton<LootManager>::Instance()->AddReward(loot, m_save.items[i].type, m_save.items[i].count, 1,
                player->GetWorldPos(0).x, 0);
        }
    }
    m_save.count = 0;
}

// 002b4be4
void TodoHud::ExpandTouchArea()
{
    blSceneObject* panel = m_panels[0]->GetScene();
    panel->AdjustBounds(0.0f, 0.0f);
    blVec2 offset = {0.0f, 0.0f};
    panel->OffsetBounds(offset);
}

// 002b4c3c
void TodoHud::CollapseTouchArea()
{
    blSceneObject* panel = m_panels[0]->GetScene();
    f32 x = L_GetCollapsedBoundsAdjust().x;
    panel->AdjustBounds(x, L_GetCollapsedBoundsAdjust().y);
    panel->OffsetBounds(L_GetCollapsedBoundsOffset());
}

// 002adec0
void TodoHud::OnShowGoals(blEvent* event)
{
    if (blSingleton<zfChatController>::Instance()->IsActive(0) != 0)
        return;
    if (blSingleton<zfCombatController>::Instance()->IsActive() != 0 || m_unknown7C8 != 0)
        return;
    blSingleton<EpisodeManager>::Instance()->CheckTutorialFlag(8);
    blSceneObject* panel = m_panels[0]->GetScene();
    panel->SetTouchable(0);
    panel->SetAnimState(static_cast<blSceneObject::EBl2DAnim_State>(1), s_tasksAmbient, 0);
    HidePagesAndRefreshButtons();
    panel->QueueAnimation(s_tasksIntro, 0, 1, static_cast<blSceneObject::EBl2DAnim_State>(0), 0xffffffff);
    panel->RemoveEventCallback(0x12e, this, &TodoHud::OnEnableTouch);
    panel->AddEventCallback(0x12e, this, &TodoHud::OnEnableTouch, nullptr);
    panel->ShowBl2DSprite(BlHash("goals_btn_down"), 0);
    blSingleton<blEffectManager>::Instance()->RemoveButton(panel, BlHash("goals_btn"));
    m_unknown7C8 = 1;
    ExpandTouchArea();
    ClearPage(0);
    PopulatePage();
    panel->HideBl2DSprite(BlHash("goals_notice_yellow"));
    m_pSectionText->SetText(blSingleton<blStringManager>::Instance()->GetLocalizedString("Goals", 0x81), 0x20,
        __FILE__, __LINE__);
}

// 002ae198
void TodoHud::OnShowContacts(blEvent* event)
{
    if (blSingleton<zfChatController>::Instance()->IsActive(0) != 0)
        return;
    if (blSingleton<zfCombatController>::Instance()->IsActive() != 0)
        return;
    if (blSingleton<EpisodeManager>::Instance()->IsInFullScreenUI() != 0)
        return;
    if (blSingleton<EpisodeManager>::Instance()->IsEnteringFullScreenUI())
        return;
    blSingleton<EpisodeManager>::Instance()->CheckTutorialFlag(4);
    if (m_unknown7CC != 0)
        return;
    blSceneObject* panel = m_panels[0]->GetScene();
    panel->SetTouchable(0);
    panel->SetAnimState(static_cast<blSceneObject::EBl2DAnim_State>(1), s_friendsAmbient, 0);
    HidePagesAndRefreshButtons();
    panel->QueueAnimation(s_friendsIntro, 0, 1, static_cast<blSceneObject::EBl2DAnim_State>(0), 0xffffffff);
    panel->RemoveEventCallback(0x12e, this, &TodoHud::OnEnableTouch);
    panel->AddEventCallback(0x12e, this, &TodoHud::OnEnableTouch, nullptr);
    panel->ShowBl2DSprite(BlHash("contacts_btn_down"), 0);
    blSingleton<blEffectManager>::Instance()->RemoveButton(panel, BlHash("contacts_btn"));
    panel->HideBl2DSprite(BlHash("friend_character_marker"));
    m_unknown7CC = 1;
    ExpandTouchArea();
    ClearPage(0);
    PopulatePage();
    panel->HideBl2DSprite(BlHash("contacts_notice_yellow"));
    m_pSectionText->SetText(blSingleton<blStringManager>::Instance()->GetLocalizedString("Friends", 0x81), 0x20,
        __FILE__, __LINE__);
}

// 002ae3dc
void TodoHud::OnEnableTouch(blEvent* event)
{
    blSceneObject* panel = m_panels[0]->GetScene();
    panel->SetTouchable(1);
    panel->RemoveEventCallback(0x12e, this, &TodoHud::OnEnableTouch);
}

// the huds that slide out for a full screen state; the enemy hud is optional (the merchant leaves it).
static void L_SlideHudsOut(int enemy)
{
    blHudManager* huds = blSingleton<blHudManager>::Instance();
    DefaultHud* defaultHud = static_cast<DefaultHud*>(huds->GetHUD(kZAMF_DefaultHud));
    if (defaultHud != nullptr)
        defaultHud->SlideHudOut(1);
    TodoHud* todo = static_cast<TodoHud*>(blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_TodoHud));
    if (todo != nullptr)
        todo->SlideHudOut();
    EventHud* eventHud = static_cast<EventHud*>(blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_EventHud));
    if (eventHud != nullptr)
        eventHud->SlideOut();
    PromoHud* promo = static_cast<PromoHud*>(blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_PromoHud));
    if (promo != nullptr)
        promo->SlideOut();
    if (enemy != 0) {
        EnemyHud* enemyHud = static_cast<EnemyHud*>(blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_EnemyHud));
        if (enemyHud != nullptr)
            enemyHud->SlideHudOut();
    }
}

// the checks before a full screen state opens from the panel.
static bool L_CanOpenFullScreen()
{
    EpisodeManager* episode = blSingleton<EpisodeManager>::Instance();
    if (episode->IsInBetweenScenes() != 0)
        return false;
    if (blSingleton<EpisodeManager>::Instance()->IsInFullScreenUI() != 0)
        return false;
    if (blSingleton<zfCombatController>::Instance()->IsActive() != 0)
        return false;
    if (blSingleton<zfChatController>::Instance()->IsActive(0) != 0)
        return false;
    return blSingleton<EpisodeManager>::Instance()->GetPlayer()->IsAlive() != 0;
}

// 002ae444
void TodoHud::OnShowInventory(blEvent* event)
{
    blSceneObject* panel = m_panels[0]->GetScene();
    blSceneObject* scene = blSingleton<EpisodeManager>::Instance()->GetCurrentScene();
    if (scene == nullptr || !L_CanOpenFullScreen())
        return;
    blSingleton<EpisodeManager>::Instance()->EnterFullScreenUI();
    blSingleton<blSoundManager>::Instance()->Play(BlHash("ZAMF_Inventory.wav"), 0, 0);
    L_SlideHudsOut(1);
    blSingleton<blTweener>::Instance()
        ->AddTween(scene, kZAMF_LocationFadeDurationMS, static_cast<blTweener::ETweenProgress_Style>(0))
        ->TweenFade(1.0f)
        ->WithCallback(&blStateManager::PushTransitionCallback, blSingleton<InventoryState>::Instance());
    OnHideGoalsOrContacts(nullptr);
    panel->HideBl2DSprite(BlHash("inventory_notice_yellow"));
}

// 002ae6b8
void TodoHud::OnShowMerchant(blEvent* event)
{
    blSceneObject* panel = m_panels[0]->GetScene();
    blSceneObject* scene = blSingleton<EpisodeManager>::Instance()->GetCurrentScene();
    if (scene == nullptr || !L_CanOpenFullScreen())
        return;
    LogPlayerGoalEvent("HUD_OpenPremiumMerc", nullptr, static_cast<BlFlurryValType>(1), nullptr);
    if (blSingleton<EpisodeManager>::Instance()->IsTutorialEpisode() == 0) {
        blSingleton<EpisodeManager>::Instance()->EnterFullScreenUI();
        blSingleton<EpisodeManager>::Instance()->SetEnteringFullScreenUI(1);
        blSingleton<blSoundManager>::Instance()->Play(BlHash("ZAMF_Inventory.wav"), 0, 0);
        L_SlideHudsOut(0);
        blSingleton<InventoryState>::Instance()->SetMerchant(nullptr, 1);
        blSingleton<blTweener>::Instance()
            ->AddTween(scene, kZAMF_LocationFadeDurationMS, static_cast<blTweener::ETweenProgress_Style>(0))
            ->TweenFade(1.0f)
            ->WithCallback(&blStateManager::PushTransitionCallback, blSingleton<InventoryState>::Instance());
        OnHideGoalsOrContacts(nullptr);
        panel->HideBl2DSprite(BlHash("premium_notice_yellow"));
    } else {
        blPopup::PopUpInformation info;
        BlStrCpy(info.text,
            blSingleton<blStringManager>::Instance()->GetLocalizedString(
                "This special store isn't available until Episode 2.  Keep playing!", 0x100),
            0x100);
        BlStrCpy(info.title,
            blSingleton<blStringManager>::Instance()->GetLocalizedString("DAILY SPECIAL MERCHANT", 0x80), 0x80);
        blSingleton<blPopup>::Instance()->ShowPopup(static_cast<blPopup::EPopUpType>(0), &info);
    }
}

// 002af3d4: a tab of the open page; a tab already shown does nothing on the todo page.
void TodoHud::OnSwitchTab(blEvent* event)
{
    u32 sprite = static_cast<bl2dSceneSpriteEvent*>(event)->m_sprite;
    blSingleton<ZFMultiplayer>::Instance()->RemoveEventCallback(0x1b59, this, &TodoHud::OnFriendAPIDataReady);
    const char* title = nullptr;
    if (m_unknown7C8 == 0) {
        if (m_unknown7CC == 0)
            return;
        int* tab;
        if (sprite == BlHash("friends_tab")) {
            tab = &m_unknown7B4;
            title = "Friends";
        } else if (sprite == BlHash("team_tab")) {
            tab = &m_unknown7BC;
            title = "My Team";
        } else if (sprite == BlHash("leaderboards_tab")) {
            tab = &m_unknown7B8;
            title = "Leaderboards";
        } else if (sprite == BlHash("search_tab")) {
            tab = &m_unknown7C0;
            title = "Search";
        } else {
            return;
        }
        ClearPage(0);
        *tab = 1;
        PopulatePage();
    } else {
        int* tab;
        if (sprite == BlHash("achievements_tab") && m_unknown7AC != 1) {
            tab = &m_unknown7AC;
            title = "Achievements";
        } else if (sprite == BlHash("goals_tab") && m_unknown7A8 != 1) {
            tab = &m_unknown7A8;
            title = "Goals";
        } else if (sprite == BlHash("progress_tab") && m_unknown7B0 != 1) {
            tab = &m_unknown7B0;
            title = "Episode Progression";
        } else {
            return;
        }
        ClearPage(0);
        *tab = 1;
        PopulatePage();
        m_pUnknown770->SetVisible(0);
    }
    m_pSectionText->SetText(blSingleton<blStringManager>::Instance()->GetLocalizedString(title, 0x20), 0x20,
        __FILE__, __LINE__);
}

// 002ae0b8
void TodoHud::OnToggleGlobalTeams(blEvent* event)
{
    m_globalTeams = 1;
    m_pCarousel->Clear(0);
    blSingleton<blTimer>::Instance()->AddDelay(10, this, &TodoHud::SwitchLeaderboards,
        reinterpret_cast<void*>(uintptr_t(m_leaderboard)), 0);
}

// 002ae128
void TodoHud::OnToggleGlobalIndividuals(blEvent* event)
{
    m_globalTeams = 0;
    m_pCarousel->Clear(0);
    blSingleton<blTimer>::Instance()->AddDelay(10, this, &TodoHud::SwitchLeaderboards,
        reinterpret_cast<void*>(uintptr_t(m_leaderboard)), 0);
}

// 002b44ec: quits the episode; to the main menu it starts on the episodes.
void TodoHud::OnFadeOutQuit(blEvent* event)
{
    blGameState* state = blSingleton<EpisodeManager>::Instance()->QuitCurrentEpisode(0);
    blSingleton<blStateManager>::Instance()->Clear();
    blSingleton<blStateManager>::Instance()->PushState(state);
    if (static_cast<blGameState*>(blSingleton<MainMenuState>::Instance()) == state)
        blSingleton<MainMenuState>::Instance()->SetToStartOnEpisodes();
}

// 002b749c: stops waiting on the multiplayer listener and its timeout.
void TodoHud::APIDataReturned(u32 type)
{
    blSingleton<ZFMultiplayer>::Instance()->RemoveEventCallback(type, this, m_apiCallback);
    blSingleton<blTimer>::Instance()->RemoveDelay(this, &TodoHud::APITimeout, nullptr);
    m_apiDone = 1;
}

// 002b03c8: shows a goal update (or its completion when completed is set) now when nothing else is shown,
// else queues it; a completed goal's rewards are saved. newGoal shows the new goal notice.
void TodoHud::ShowUpdate(const blQuestTodoGroup* group, int completed, int newGoal)
{
    if (m_unknown7D4 != 0 || m_unknown7D0 != 0) {
        SQueuedItem item;
        if (completed == 0) {
            item.type = 1;
        } else {
            item.type = 0;
            for (u32 i = 0; i < group->complete.numRewards; i++)
                AddPendingCollectionData(BlHash(group->title), group->complete.rewards[i].values[0],
                    group->complete.rewards[i].values[1], static_cast<DPlayer::EPlayerReward_Type>(4));
        }
        item.pData = group;
        item.callback.Clear();
        EnqueueTodoItem(item);
        return;
    }
    blSceneObject* main = m_panels[0]->GetScene();
    if (completed == 0) {
        f32 progress = 0.0f;
        f32 target = 0.0f;
        for (u32 i = 0; i < group->numGoals && target < 3.0f; i++) {
            if (strstr(group->goals[i].desc, "HIDDEN") != nullptr)
                continue;
            char desc[0x80];
            // faithful: copied and never used
            if (target == 0.0f)
                BlStrPrintf(__FILE__, __LINE__, desc, sizeof(desc), "%s", group->goals[i].desc);
            u32 done = 0;
            u32 count;
            int value = L_GetGoalProgress(group->goals[i], group->name);
            if (value == 1) {
                count = 1;
            } else {
                count = value / 1000;
                done = value % 1000;
            }
            progress = progress + static_cast<f32>(done);
            target = target + static_cast<f32>(count);
        }
        if (progress == target && progress != 0.0f) {
            blSingleton<blTimer>::Instance()->AddDelay(0, this, &TodoHud::ProcessQueue, nullptr, 0);
            return;
        }
        main->ClearAnimationQueue();
        main->SetTouchable(1);
        main->SetAnimState(static_cast<blSceneObject::EBl2DAnim_State>(1), s_tasksUpdateAmbient, 0);
        if (m_unknown7D0 == 0) {
            HidePagesAndRefreshButtons();
            main->QueueAnimation(s_tasksUpdateIntro, 0, 1, static_cast<blSceneObject::EBl2DAnim_State>(0), 0xffffffff);
            main->SetTouchable(0);
        }
        blSingleton<blTimer>::Instance()->RemoveDelay(this, &TodoHud::OnHideUpdate, nullptr);
        blSingleton<blTimer>::Instance()->AddDelay(3000, this, &TodoHud::OnHideUpdate, nullptr, 0);
        blSingleton<blEffectManager>::Instance()->RemoveButton(main, BlHash("generic_btn"));
        main->HideBl2DSprite(BlHash("generic_btn"));
        main->HideBl2DSprite(BlHash("generic_btn_down"));
        main->HideBl2DSprite(BlHash("complete_text_marker"));
        main->HideBl2DSprite(BlHash("complete_icon"));
        main->HideBl2DSprite(BlHash("pop_out_glow"));
        if (progress != 0.0f) {
            m_pUpdateTitle->SetText(blSingleton<blStringManager>::Instance()->GetLocalizedString(group->title, 0x80),
                0x80, __FILE__, __LINE__);
            m_pUpdateDescription->SetVisible(0);
            m_pProgressBar->SetWidth(progress / target * L_GetProgressBarWidth());
            m_pProgressBar->SetVisible(1);
            m_pProgressText->SetVisible(1);
            char text[0x20];
            BlStrPrintf(__FILE__, __LINE__, text, sizeof(text), "%u/%u", static_cast<u32>(progress),
                static_cast<u32>(target));
            m_pProgressText->SetText(text, 0x20, __FILE__, __LINE__);
            main->ShowBl2DSprite(BlHash("back_bar"), 0);
        } else {
            m_pUpdateTitle->SetText(blSingleton<blStringManager>::Instance()->GetLocalizedString("New Quest!", 0x81),
                0x80, __FILE__, __LINE__);
            m_pProgressBar->SetVisible(0);
            m_pProgressText->SetVisible(0);
            main->HideBl2DSprite(BlHash("back_bar"));
            m_pUpdateDescription->SetText(
                blSingleton<blStringManager>::Instance()->GetLocalizedString(group->title, 0x80), 0x80, __FILE__,
                __LINE__);
            m_pUpdateDescription->SetVisible(1);
        }
    } else {
        RemovePendingCollectionData(BlHash(group->title));
        for (u32 i = 0; i < group->complete.numRewards; i++)
            AddPendingCollectionData(BlHash(group->title), group->complete.rewards[i].values[0],
                group->complete.rewards[i].values[1], static_cast<DPlayer::EPlayerReward_Type>(4));
        main->ClearAnimationQueue();
        main->SetTouchable(1);
        main->SetAnimState(static_cast<blSceneObject::EBl2DAnim_State>(1), s_tasksUpdateAmbient, 0);
        if (m_unknown7D0 == 0) {
            HidePagesAndRefreshButtons();
            main->QueueAnimation(s_tasksUpdateIntro, 0, 1, static_cast<blSceneObject::EBl2DAnim_State>(0), 0xffffffff);
            main->SetTouchable(0);
        }
        m_pUpdateTitle->SetText(blSingleton<blStringManager>::Instance()->GetLocalizedString(group->title, 0x80), 0x80,
            __FILE__, __LINE__);
        blSingleton<blEffectManager>::Instance()->RemoveButton(main, BlHash("generic_btn"));
        m_pProgressBar->SetVisible(0);
        m_pUpdateDescription->SetVisible(0);
        m_pProgressText->SetVisible(0);
        main->HideBl2DSprite(BlHash("back_bar"));
        main->ShowBl2DSprite(BlHash("generic_btn"), 0);
        main->ShowBl2DSprite(BlHash("generic_btn_down"), 0);
        main->ShowBl2DSprite(BlHash("complete_text_marker"), 0);
        main->SetTouchable(1);
        blSingleton<blTimer>::Instance()->RemoveDelay(this, &TodoHud::OnHideUpdate, nullptr);
        main->RemoveEventCallback(100, this, &TodoHud::OnTouchComplete);
        main->AddEventCallback(100, this, &TodoHud::OnTouchComplete, const_cast<blQuestTodoGroup*>(group));
        blSingleton<blTimer>::Instance()->RemoveDelay(this, &TodoHud::OnTouchComplete, nullptr);
        // pays out by itself after 3 minutes
        blSingleton<blTimer>::Instance()->AddDelay(180000, this, &TodoHud::OnTouchComplete,
            const_cast<blQuestTodoGroup*>(group), 0);
        main->ShowBl2DSprite(BlHash("complete_icon"), 0);
        main->ShowBl2DSprite(BlHash("pop_out_glow"), 0);
    }
    if (newGoal == 0)
        main->HideBl2DSprite(BlHash("new_goal_notice"));
    else
        main->ShowBl2DSprite(BlHash("new_goal_notice"), 0);
    blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(main, BlHash("update_icon"),
        m_pUpdateIcon);
    m_unknown7D0 = 1;
}

// ---- not written yet (run 21 stubs, replaced as written) ----

// 0029dd18
TodoHud::TodoHud() : m_refreshEvent(0, nullptr)
{
    // the queues' own constructors zero head and count.
    m_queue.Clear();
    m_calls.Clear();
    m_pUnknown1B8 = nullptr;
    m_pUnknown1BC = nullptr;
    m_pCallData = nullptr;
    m_pUnknown210 = nullptr;
    m_pSocialTop = nullptr;
    m_pUnknown21C = nullptr;
    m_pUnknown220 = nullptr;
    m_pUnknown224 = nullptr;
    m_pUnknown228 = nullptr;
    m_pSearchText = nullptr;
    m_pUnknown230 = nullptr;
    m_pUnknown23C = nullptr;
    m_pUnknown240 = nullptr;
    m_pCharacter = nullptr;
    m_unknown308 = 0;
    m_pSelectedContact = nullptr;
    m_unknown7A8 = 0;
    m_unknown7AC = 0;
    m_unknown7B0 = 0;
    m_unknown7C4 = 0;
    m_unknown7C8 = 0;
    m_unknown7CC = 0;
    m_unknown7D0 = 0;
    m_unknown7D4 = 0;
    m_tweening = 0;
    m_unknown7DC = 0;
    m_unknown7E0 = 0;
    m_teamPlateCount = 0;
    m_unknownF70 = 0;
    m_unknownFA4 = 0;
    m_ppUnknown11A8 = nullptr;
    m_contactCount = 0;
    m_inviteCount = 0;
    m_trackedCount = 0;
    m_pendingPopulate = nullptr;
    m_pendingLeaderboard = nullptr;
    m_apiDone = 0;
    m_unknown147C = 1;
    m_leaderboard = 3;
    m_unknown1484 = 0;
    m_unknown1488 = 0;
    m_unknown148C = 0;
    m_unknown1490 = 0;
    m_loading = 0;
    m_unknown1498 = 1;
    m_unknown149C = 1;
    m_unknown14A0 = 1;
    m_unknown14A4 = 1;
    m_refreshFacebook = 0;
    m_refreshGamecenter = 0;
    m_globalTeams = 1;
    m_unknown18B0 = 0;
    m_unknown18B4 = 0;
    SetID(kZAMF_TodoHud);
    m_activeGoal.name = 0xffffffff;
    BlMemZero(&m_teamData, sizeof(m_teamData));
    BlMemZero(&m_save, sizeof(m_save));
    BlMemZero(m_unknown1890, sizeof(m_unknown1890));
    BlMemZero(m_searchName, 0x80);
    BlMemZero(&m_invites, sizeof(m_invites));
    for (u32 i = 0; i < m_teamPlateCount; i++)
        BlMemZero(&m_teamPlates[i], sizeof(STeamPlate));
    BlMemZero(&m_panels, sizeof(m_panels));
    blSingleton<blSerializationManager>::Instance()->RegisterSerializationData<SSaveData, TodoHud>(
        kSerialization_GameDataTypeID, s_pendingCollection, 1, &m_save, this, &TodoHud::OnConflictingData);
    BlMemZero(&m_refreshEvent, sizeof(m_refreshEvent));
    m_unknown7E4 = -1;
    m_unknown7E8 = -1;
}

// 0029e1e0
TodoHud::~TodoHud()
{
    blSingleton<blTimer>::Instance()->RemoveDelay(this);
    if (m_pUnknown240 != nullptr) {
        m_pUnknown240->ClearLocked();
        m_pUnknown240->Recycle();
        m_pUnknown240 = nullptr;
    }
    if (m_pUnknown23C != nullptr) {
        blSingleton<blObjectManager>::Instance()->PrepareToDelete(m_pUnknown23C);
        m_pUnknown23C = nullptr;
    }
    blNetworkManager* network = blSingleton<blNetworkManager>::Instance();
    network->RemoveEventCallback(0x192, this, &TodoHud::RefreshFacebookOnNextUpdate);
    network->RemoveEventCallback(0x193, this, &TodoHud::RefreshGamecenterOnNextUpdate);
    network->RemoveEventCallback(0x194, this, &TodoHud::RefreshGamecenterOnNextUpdate);
    blEffectManager* effects = blSingleton<blEffectManager>::Instance();
    effects->RemoveButton(m_pSocialTop, BlHash("friends_btn"));
    effects->RemoveButton(m_pSocialTop, BlHash("global_btn"));
    effects->RemoveButton(m_pSocialTop, BlHash("top_players_btn"));
    effects->RemoveButton(m_pSocialTop, BlHash("facebook_sign_in_btn"));
    effects->RemoveButton(m_pSocialTop, BlHash("create_team_btn"));
    effects->RemoveButton(m_pSocialTop, BlHash("find_team_btn"));
    effects->RemoveButton(m_pSocialTop, BlHash("search_btn"));
    effects->RemoveButton(m_pSocialTop, BlHash("join_btn"));
    effects->RemoveButton(m_pSocialTop, BlHash("settings_btn"));
    m_pCharacter = nullptr;
    m_pCarousel->Clear(0);
    ClearPage(1);
    if (m_pCarousel != nullptr) {
        delete m_pCarousel;
        m_pCarousel = nullptr;
    }
    if (m_pLoadingText != nullptr) {
        blSingleton<blObjectManager>::Instance()->PrepareToDelete(m_pLoadingText);
        m_pLoadingText = nullptr;
    }
    if (m_pUnknown1C4 != nullptr) {
        blSingleton<blObjectManager>::Instance()->PrepareToDelete(m_pUnknown1C4);
        m_pUnknown1C4 = nullptr;
    }
    if (m_pUnknown1B8 != nullptr) {
        blSingleton<blObjectManager>::Instance()->PrepareToDelete(m_pUnknown1B8);
        m_pUnknown1B8 = nullptr;
    }
    if (m_pUnknown1BC != nullptr) {
        blSingleton<blObjectManager>::Instance()->PrepareToDelete(m_pUnknown1BC);
        m_pUnknown1BC = nullptr;
    }
}

// 0029e678
void TodoHud::Init()
{
    CreateMainPanel();
    CreateTodoPanel();
    CreateMoreInfoPlateRef();
    blNetworkManager* network = blSingleton<blNetworkManager>::Instance();
    network->AddEventCallback(0x192, this, &TodoHud::RefreshFacebookOnNextUpdate, nullptr);
    network->AddEventCallback(0x193, this, &TodoHud::RefreshGamecenterOnNextUpdate, nullptr);
    network->AddEventCallback(0x194, this, &TodoHud::RefreshGamecenterOnNextUpdate, nullptr);
}

// 0029e734: the social top bar (team_top_info.bl2d): its texts, the tab and team buttons (team ones disabled) and the
// market's sign in button.
void TodoHud::CreateSocialTopPanel()
{
    blRenderManager* render = blSingleton<blRenderManager>::Instance();
    blStringManager* strings = blSingleton<blStringManager>::Instance();
    blEffectManager* effects = blSingleton<blEffectManager>::Instance();
    blSceneObject* panel = m_panels[0]->GetScene();
    m_pSocialTitle = blSceneObject::CreateAsFont(BlHash("team_top:main"), "", GetTitleFontForDevice(),
        kZAMF_DefaultFontMaterial, 0x20, static_cast<blTextAlign>(2), 1, __FILE__, __LINE__);
    m_pSearchText = blSceneObject::CreateAsFont(BlHash("team_top:Search"), "", GetDefaultFontForDevice(),
        kZAMF_DefaultFontMaterial, 0x80, static_cast<blTextAlign>(0), 1, __FILE__, __LINE__);
    m_pUnknown230 = blSceneObject::CreateAsFont(BlHash("team_top:SearchButton"),
        blSingleton<blStringManager>::Instance()->GetLocalizedString("Search", 0x81), GetDefaultFontForDevice(),
        kZAMF_DefaultFontMaterial, 0x20, static_cast<blTextAlign>(2), 1, __FILE__, __LINE__);
    m_pUnknown228 = blSceneObject::CreateAsFont(BlHash("team_top:MemberAmmount"), "*/10", GetTitleFontForDevice(),
        kZAMF_DefaultFontMaterial, 0x20, static_cast<blTextAlign>(2), 1, __FILE__, __LINE__);
    m_pSocialTop = blSceneObject::CreateAsBl2D("team_top_info.bl2d", kZAMF_UIMaterial, 0,
        GetHudSceneBatchLoaderForDevice());
    m_pUnknown21C = blSceneObject::CreateAsFont(BlHash("team_top:TeamRank"), "9999", GetTitleFontForDevice(),
        kZAMF_DefaultFontMaterial, 0x20, static_cast<blTextAlign>(2), 1, __FILE__, __LINE__);
    m_pUnknown220 = blSceneObject::CreateAsFont(BlHash("team_top:TeamCurrency"), "123456", GetTitleFontForDevice(),
        kZAMF_DefaultFontMaterial, 0x20, static_cast<blTextAlign>(2), 1, __FILE__, __LINE__);
    m_pUnknown224 =
        blSceneObject::CreateAsSprite(BlHash("green_skull_small"), kZAMF_DefaultMaterial, GetAtlasForDevice("ui.blta"));
    m_pUnknown224->FlipY();
    blSceneObject* friendsText = blSceneObject::CreateAsFont(BlHash("team_top:leaderboard_text1"),
        strings->GetLocalizedString("Friends", 0x81), GetTitleFontForDevice(), kZAMF_DefaultFontMaterial, 0x20,
        static_cast<blTextAlign>(2), 1, __FILE__, __LINE__);
    blSceneObject* globalText = blSceneObject::CreateAsFont(BlHash("team_top:leaderboard_text2"),
        strings->GetLocalizedString("Global", 0x81), GetTitleFontForDevice(), kZAMF_DefaultFontMaterial, 0x20,
        static_cast<blTextAlign>(2), 1, __FILE__, __LINE__);
    blSceneObject* rankText = blSceneObject::CreateAsFont(BlHash("team_top:leaderboard_text3"),
        strings->GetLocalizedString("My Rank", 0x81), GetTitleFontForDevice(), kZAMF_DefaultFontMaterial, 0x20,
        static_cast<blTextAlign>(2), 1, __FILE__, __LINE__);
    blSceneObject* createText = blSceneObject::CreateAsFont(BlHash("team_top:create_text1"),
        strings->GetLocalizedString("Create Team", 0x81), GetTitleFontForDevice(), kZAMF_DefaultFontMaterial, 0x20,
        static_cast<blTextAlign>(2), 1, __FILE__, __LINE__);
    blSceneObject* findText = blSceneObject::CreateAsFont(BlHash("team_top:find_text"),
        strings->GetLocalizedString("Find Team", 0x81), GetTitleFontForDevice(), kZAMF_DefaultFontMaterial, 0x20,
        static_cast<blTextAlign>(2), 1, __FILE__, __LINE__);
    blSceneObject* joinText = blSceneObject::CreateAsFont(BlHash("team_top:join_text"),
        strings->GetLocalizedString("Join", 0x81), GetTitleFontForDevice(), kZAMF_DefaultFontMaterial, 0x20,
        static_cast<blTextAlign>(2), 1, __FILE__, __LINE__);
    // the leaderboard tabs carry their index as user data
    effects->MakeButton(m_pSocialTop, BlHash("friends_btn"), BlHash("friends_btn_down"), this,
        &TodoHud::SwitchLeaderboards, 0, reinterpret_cast<void*>(0), 0, 0, blEffectManager::kDefaultButtonSound);
    effects->MakeButton(m_pSocialTop, BlHash("global_btn"), BlHash("global_btn_down"), this,
        &TodoHud::SwitchLeaderboards, 0, reinterpret_cast<void*>(1), 0, 0, blEffectManager::kDefaultButtonSound);
    effects->MakeButton(m_pSocialTop, BlHash("top_players_btn"), BlHash("top_players_btn_down"), this,
        &TodoHud::SwitchLeaderboards, 0, reinterpret_cast<void*>(2), 0, 0, blEffectManager::kDefaultButtonSound);
    effects->MakeButton(m_pSocialTop, BlHash("facebook_sign_in_btn"), BlHash("facebook_sign_in_btn_down"), this,
        &TodoHud::OnSigninFacebook, 0, nullptr, 0, 0, blEffectManager::kDefaultButtonSound);
    effects->MakeButton(m_pSocialTop, BlHash("create_team_btn"), BlHash("create_team_btn_down"), this,
        &TodoHud::OnCreateTeamSelected, 0, nullptr, 0, 0, blEffectManager::kDefaultButtonSound);
    effects->MakeButton(m_pSocialTop, BlHash("find_team_btn"), BlHash("find_team_btn_down"), this,
        &TodoHud::OnFindTeamSelected, 0, nullptr, 0, 0, blEffectManager::kDefaultButtonSound);
    effects->MakeButton(m_pSocialTop, BlHash("search_btn"), BlHash("search_btn_down"), this,
        &TodoHud::OnSearchTeamSelected, 0, nullptr, 0, 0, blEffectManager::kDefaultButtonSound);
    effects->MakeButton(m_pSocialTop, BlHash("join_btn"), BlHash("join_btn_down"), this,
        &TodoHud::OnJoinTeamSelected, 0, nullptr, 0, 0, blEffectManager::kDefaultButtonSound);
    effects->MakeButton(m_pSocialTop, BlHash("settings_btn"), BlHash("settings_btn_down"), this,
        &TodoHud::OnTeamSettingsSelected, 0, nullptr, 0, 0, blEffectManager::kDefaultButtonSound);
    effects->DisableButton(m_pSocialTop, BlHash("create_team_btn"), 1);
    effects->DisableButton(m_pSocialTop, BlHash("find_team_btn"), 1);
    effects->DisableButton(m_pSocialTop, BlHash("search_btn"), 1);
    effects->DisableButton(m_pSocialTop, BlHash("join_btn"), 1);
    effects->DisableButton(m_pSocialTop, BlHash("settings_btn"), 1);
    effects->MakeButton(m_pSocialTop, BlHash("back_btn"), BlHash("back_btn_down"), this,
        &TodoHud::OnReturnToTeamSelected, 0, nullptr, 0, 0, blEffectManager::kDefaultButtonSound);
    if (BlGetCurrentMarketType() == 1) {
        // amazon: game circle
        m_pSocialTop->HideBl2DSprite(BlHash("gamecentre_icon"));
        m_pSocialTop->HideBl2DSprite(BlHash("gamecentre_icon2"));
        m_pSocialTop->HideBl2DSprite(BlHash("google_plus_normal"));
        m_pSocialTop->HideBl2DSprite(BlHash("google_plus_down"));
        m_pSocialTop->HideBl2DSprite(BlHash("google_achievements_normal"));
        m_pSocialTop->HideBl2DSprite(BlHash("google_achievements_down"));
        blSingleton<blEffectManager>::Instance()->DisableButton(panel, BlHash("google_achievement_tab"), 1);
        effects->MakeButton(m_pSocialTop, BlHash("amazon_normal"), BlHash("amazon_down"), this,
            &TodoHud::OnLaunchGameCircle, 0, nullptr, 0, 0, blEffectManager::kDefaultButtonSound);
    } else {
        m_pSocialTop->HideBl2DSprite(BlHash("gamecentre_icon"));
        m_pSocialTop->HideBl2DSprite(BlHash("gamecentre_icon2"));
        m_pSocialTop->HideBl2DSprite(BlHash("amazon_down"));
        m_pSocialTop->HideBl2DSprite(BlHash("amazon_normal"));
        m_pSocialTop->HideBl2DSprite(BlHash("gamecentre_sign_in_btn"));
        m_pSocialTop->HideBl2DSprite(BlHash("gamecentre_sign_in_btn_down"));
        m_pSocialTop->HideBl2DSprite(BlHash("google_achievements_normal"));
        m_pSocialTop->HideBl2DSprite(BlHash("google_achievements_down"));
        effects->MakeButton(m_pSocialTop, BlHash("google_plus_normal"), BlHash("google_plus_down"), this,
            &TodoHud::OnSigninGamecenter, 0, nullptr, 0, 0, blEffectManager::kDefaultButtonSound);
        blSingleton<blEffectManager>::Instance()->DisableButton(panel, BlHash("google_achievement_tab"), 1);
    }
    effects->DisableButton(m_pSocialTop, BlHash("friends_btn"), 1);
    effects->DisableButton(m_pSocialTop, BlHash("global_btn"), 1);
    effects->DisableButton(m_pSocialTop, BlHash("top_players_btn"), 1);
    render->RegisterBl2DSpriteReplacement(m_pSocialTop, BlHash("enter_team_name_text"), m_pSocialTitle);
    render->RegisterBl2DSpriteReplacement(m_pSocialTop, BlHash("search_text"), m_pUnknown230);
    render->RegisterBl2DSpriteReplacement(m_pSocialTop, BlHash("input_marker"), m_pSearchText);
    render->RegisterBl2DSpriteReplacement(m_pSocialTop, BlHash("friends_marker"), friendsText);
    render->RegisterBl2DSpriteReplacement(m_pSocialTop, BlHash("global_marker"), globalText);
    render->RegisterBl2DSpriteReplacement(m_pSocialTop, BlHash("top_players_marker"), rankText);
    render->RegisterBl2DSpriteReplacement(m_pSocialTop, BlHash("gamecentre_text_marker"), m_pGamecenterName);
    render->RegisterBl2DSpriteReplacement(m_pSocialTop, BlHash("facebook_text_marker"), m_pFacebookName);
    render->RegisterBl2DSpriteReplacement(m_pSocialTop, BlHash("members_amount_marker"), m_pUnknown228);
    render->RegisterBl2DSpriteReplacement(m_pSocialTop, BlHash("create_team_text"), createText);
    render->RegisterBl2DSpriteReplacement(m_pSocialTop, BlHash("find_team_text"), findText);
    render->RegisterBl2DSpriteReplacement(m_pSocialTop, BlHash("join_text_marker"), joinText);
    render->RegisterBl2DSpriteReplacement(m_pSocialTop, BlHash("rank_marker"), m_pUnknown21C);
    render->RegisterBl2DSpriteReplacement(m_pSocialTop, BlHash("currency_amount_marker"), m_pUnknown220);
    render->RegisterBl2DSpriteReplacement(m_pSocialTop, BlHash("currency_icon_marker"), m_pUnknown224);
    m_pSocialTitle->SetRenderDepth(static_cast<blSceneObject::ERenderDepth_Level>(3));
    m_pSocialTop->SetRenderDepth(static_cast<blSceneObject::ERenderDepth_Level>(3));
}

// 0029f85c
void TodoHud::CreateMainPanel()
{
    blRenderManager* render = blSingleton<blRenderManager>::Instance();
    blSceneObject* panel = blSceneObject::CreateAsBl2D("menu_pop_upz.bl2d", kZAMF_DefaultMaterial, 0,
        GetHudSceneBatchLoaderForDevice());
    panel->SetPersistent(1);
    panel->ForceToMainRenderer();
    m_panels[0] = blSingleton<blHudElementFactory>::Instance()->NewHUDElement(BlHash("TODO_HUD_MAIN_PANEL"), panel);
    AddElement(m_panels[0]);
    m_panels[0]->SetAnchorPosition(kBlAnchorBottomRight);
    panel->SetRenderDepth(static_cast<blSceneObject::ERenderDepth_Level>(3));
    blSingleton<blEffectManager>::Instance()->MakeButton(panel, BlHash("goals_btn"), BlHash("goals_btn_down"), this,
        &TodoHud::OnShowGoals, 0, nullptr, 0, 0, blEffectManager::kDefaultButtonSound);
    blSingleton<blEffectManager>::Instance()->MakeButton(panel, BlHash("contacts_btn"), BlHash("contacts_btn_down"),
        this, &TodoHud::OnShowContacts, 0, nullptr, 0, 0, blEffectManager::kDefaultButtonSound);
    blSingleton<blEffectManager>::Instance()->MakeButton(panel, BlHash("inventory_btn"),
        BlHash("inventory_btn_down"), this, &TodoHud::OnShowInventory, 0, nullptr, 0, 0,
        blEffectManager::kDefaultButtonSound);
    blSingleton<blEffectManager>::Instance()->MakeButton(panel, BlHash("premium_shop_btn"),
        BlHash("premium_shop_btn_down"), this, &TodoHud::OnShowMerchant, 0, nullptr, 0, 0,
        blEffectManager::kDefaultButtonSound);
    blSingleton<blEffectManager>::Instance()->MakeButton(panel, BlHash("close_btn"), BlHash("close_btn_down"), this,
        &TodoHud::OnHideGoalsOrContacts, 0, nullptr, 0, 0, blEffectManager::kDefaultButtonSound);
    blSingleton<blEffectManager>::Instance()->MakeButton(panel, BlHash("google_achievement_tab"),
        BlHash("google_achievement_tab_active"), this, &TodoHud::OnSigninGamecenter, 0, nullptr, 0, 0,
        blEffectManager::kDefaultButtonSound);
    blSingleton<blEffectManager>::Instance()->MakeButton(panel, BlHash("player_toggle_01"),
        BlHash("player_toggle_02"), this, &TodoHud::OnToggleGlobalIndividuals, 0, nullptr, 0, 0,
        blEffectManager::kDefaultButtonSound);
    blSingleton<blEffectManager>::Instance()->MakeButton(panel, BlHash("team_toggle_01"), BlHash("team_toggle_02"),
        this, &TodoHud::OnToggleGlobalTeams, 0, nullptr, 0, 0, blEffectManager::kDefaultButtonSound);
    panel->AddEventCallback(0x1f5, this, &TodoHud::OnSwitchTab, nullptr);

    m_pSectionText = blSceneObject::CreateAsFont(BlHash("goals_title"),
        blSingleton<blStringManager>::Instance()->GetLocalizedString("Section", 0x81), GetDefaultFontForDevice(),
        kZAMF_DefaultFontMaterial, 0x20, static_cast<blTextAlign>(2), 1, __FILE__, __LINE__);
    m_pSectionText->GetFontInfo()->align = static_cast<blTextAlign>(0);
    render->RegisterBl2DSpriteReplacement(panel, BlHash("section_text_marker"), m_pSectionText);

    m_pUpdateIcon = blSceneObject::CreateAsSprite(BlHash("temp_icon"), kZAMF_UIMaterial, GetAtlasForDevice("ui.blta"));
    m_pUpdateIcon->SetPosition(m_pUpdateIcon->GetRealWidth() / 2.0f, m_pUpdateIcon->GetRealHeight() / 2.0f);
    m_pUpdateIcon->FlipY();
    render->RegisterBl2DSpriteReplacement(panel, BlHash("update_icon"), m_pUpdateIcon);
    m_pUnknown1C4 = blSceneObject::CreateAsSprite(BlHash("achievement_general"), kZAMF_UIMaterial,
        GetAtlasForDevice("ui.blta"));
    m_pUnknown1C4->SetPosition(m_pUnknown1C4->GetRealWidth() / 2.0f, m_pUnknown1C4->GetRealHeight() / 2.0f);
    m_pUnknown1C4->FlipY();

    m_pCallTitle = blSceneObject::CreateAsFont(BlHash("call_title"),
        blSingleton<blStringManager>::Instance()->GetLocalizedString("Title", 0x81), GetTitleFontForDevice(),
        kZAMF_DefaultFontMaterial, 0x20, static_cast<blTextAlign>(2), 1, __FILE__, __LINE__);
    m_pCallTitle->SetColour(0xff000000, 0xffffffff);
    render->RegisterBl2DSpriteReplacement(panel, BlHash("caller_id_marker"), m_pCallTitle);
    m_pCallDescription = blSceneObject::CreateAsFont(BlHash("call_description"),
        blSingleton<blStringManager>::Instance()->GetLocalizedString("Description", 0x81), GetDefaultFontForDevice(),
        kZAMF_DefaultFontMaterial, 0x80, static_cast<blTextAlign>(2), 2, __FILE__, __LINE__);
    m_pCallDescription->SetColour(BlColour_FromHexString("130E2A"), 0xffffffff);
    render->RegisterBl2DSpriteReplacement(panel, BlHash("incoming_call_marker"), m_pCallDescription);

    m_pUpdateTitle = blSceneObject::CreateAsFont(BlHash("update_title"),
        blSingleton<blStringManager>::Instance()->GetLocalizedString("Title", 0x81), GetTitleFontForDevice(),
        kZAMF_DefaultFontMaterial, 0x20, static_cast<blTextAlign>(2), 1, __FILE__, __LINE__);
    m_pUpdateTitle->SetColour(0xff000000, 0xffffffff);
    render->RegisterBl2DSpriteReplacement(panel, BlHash("goals_title"), m_pUpdateTitle);
    m_pUpdateDescription = blSceneObject::CreateAsFont(BlHash("update_description"),
        blSingleton<blStringManager>::Instance()->GetLocalizedString("Description", 0x81), GetDefaultFontForDevice(),
        kZAMF_DefaultFontMaterial, 0x80, static_cast<blTextAlign>(2), 2, __FILE__, __LINE__);
    m_pUpdateDescription->SetColour(BlColour_FromHexString("130E2A"), 0xffffffff);
    render->RegisterBl2DSpriteReplacement(panel, BlHash("goals_description"), m_pUpdateDescription);

    m_pGamecenterName = blSceneObject::CreateAsFont(BlHash("gc_name"),
        blSingleton<blStringManager>::Instance()->GetLocalizedString("Gamecenter", 0x81), GetTitleFontForDevice(),
        kZAMF_DefaultFontMaterial, 0x20, static_cast<blTextAlign>(2), 1, __FILE__, __LINE__);
    m_pFacebookName = blSceneObject::CreateAsFont(BlHash("fb_name"),
        blSingleton<blStringManager>::Instance()->GetLocalizedString("Facebook", 0x81), GetTitleFontForDevice(),
        kZAMF_DefaultFontMaterial, 0x20, static_cast<blTextAlign>(2), 1, __FILE__, __LINE__);
    m_pPlayerLevel = blSceneObject::CreateAsFont(BlHash("playerlevel"), "", GetDefaultFontForDevice(),
        kZAMF_DefaultFontMaterial, 0x20, static_cast<blTextAlign>(2), 1, __FILE__, __LINE__);
    m_pLoadingText = blSceneObject::CreateAsFont(BlHash("data_loading"),
        blSingleton<blStringManager>::Instance()->GetLocalizedString("Loading ...", 0x81), GetTitleFontForDevice(),
        kZAMF_DefaultFontMaterial, 0x80, static_cast<blTextAlign>(2), 4, __FILE__, __LINE__);
    m_pLoadingText->SetPersistent(1);
    m_pLoadingText->SetWidth(250.0f);
    CreateSocialTopPanel();
    render->RegisterBl2DSpriteReplacement(panel, BlHash("top_info_marker"), m_pSocialTop);
    render->RegisterBl2DSpriteReplacement(panel, BlHash("character_level_text"), m_pPlayerLevel);
    m_pLoadingText->SetRenderDepth(static_cast<blSceneObject::ERenderDepth_Level>(3));
    m_pGamecenterName->SetVisible(0);
    L_ShowFacebookSignIn(m_pSocialTop);
    m_pFacebookName->SetVisible(0);

    m_pCompleteText = blSceneObject::CreateAsFont(BlHash("update_complete"),
        blSingleton<blStringManager>::Instance()->GetLocalizedString("Collect!", 0x81), GetTitleFontForDevice(),
        kZAMF_DefaultFontMaterial, 0x20, static_cast<blTextAlign>(2), 1, __FILE__, __LINE__);
    render->RegisterBl2DSpriteReplacement(panel, BlHash("complete_text_marker"), m_pCompleteText);
    panel->ColourBl2DSprite(BlHash("generic_btn"), BlColour_FromHexString("13D3C3"));
    panel->ColourBl2DSprite(BlHash("generic_btn_down"), BlColour_FromHexString("13D3C3"));
    m_pProgressBar = blSceneObject::CreateAsThreePatch(BlHash("front_bar_left"), BlHash("front_bar_middle"),
        BlHash("front_bar_right"), GetAtlasForDevice("ui.blta"), kZAMF_UIMaterial);
    m_pProgressBar->SetWidth(L_GetProgressBarWidth());
    m_pProgressBar->SetColour(BlColour_FromHexString("13D3C3"), 0xffffffff);
    m_pProgressBar->SetAnchor(kBlAnchorLeft);
    render->RegisterBl2DSpriteReplacement(panel, BlHash("progress_bar_marker"), m_pProgressBar);
    m_pProgressText = blSceneObject::CreateAsFont(BlHash("update_progress text"), "", GetTitleFontForDevice(),
        kZAMF_DefaultFontMaterial, 0x20, static_cast<blTextAlign>(2), 1, __FILE__, __LINE__);
    render->RegisterBl2DSpriteReplacement(panel, BlHash("progress_text_marker"), m_pProgressText);

    static const char* const kNotices[4] = {"goals_notice_yellow", "contacts_notice_yellow",
        "inventory_notice_yellow", "premium_notice_yellow"};
    for (u32 i = 0; i < 4; i++) {
        m_pNotices[i] = blSceneObject::CreateAsBl2D("notification_bounce.bl2d", kZAMF_DefaultMaterial, 0,
            GetHudSceneBatchLoaderForDevice());
        render->RegisterBl2DSpriteReplacement(panel, BlHash(kNotices[i]), m_pNotices[i]);
    }

    blSceneObject* container =
        blSingleton<blSceneObjectManager>::Instance()->CreateSceneObject(BlHash("todohud_carousel"));
    m_pCarousel = new blCarousel(container, L_GetCarouselSize());
    m_pCarousel->MakeVertical(1);
    m_pCarousel->SetEffect(static_cast<blCarousel::ESpecialEffect>(4), 0);
    m_pCarousel->SetEffect(static_cast<blCarousel::ESpecialEffect>(5), 1);
    m_pCarousel->SetEffect(static_cast<blCarousel::ESpecialEffect>(7), 1);
    m_pCarousel->SetEffect(static_cast<blCarousel::ESpecialEffect>(8), 1);
    panel->HideBl2DSprite(BlHash("goals_tab_active"));
    panel->HideBl2DSprite(BlHash("achievements_tab_active"));
    panel->HideBl2DSprite(BlHash("progress_tab_active"));
    panel->HideBl2DSprite(BlHash("friends_tab_active"));
    panel->HideBl2DSprite(BlHash("team_tab_active"));
    panel->HideBl2DSprite(BlHash("search_tab_active"));
    panel->HideBl2DSprite(BlHash("leaderboards_tab_active"));
    CollapseTouchArea();
    m_panelPos = m_panels[0]->GetScene()->GetPosition();
    m_panelHiddenPos = m_panelPos;
    m_panelHiddenPos.y = m_panelHiddenPos.y - 150.0f;
    for (u32 i = 0; i < 4; i++)
        panel->HideBl2DSprite(BlHash(kNotices[i]));
    panel->HideBl2DSprite(BlHash("new_goal_notice"));
    panel->HideBl2DSprite(BlHash("complete_icon"));
    panel->HideBl2DSprite(BlHash("pop_out_glow"));
}

// 002a0af8: the active goal plate (the todo tracker): a nine patch box with a title, a timer, five goal lines
// and the open/close arrows, parked at the left of the screen.
void TodoHud::CreateTodoPanel()
{
    m_refreshQueued = 0;
    m_activeCompleted = 0;
    m_activeFailed = 0;
    m_activeState = 4;
    m_activeGoal.name = 0xffffffff;
    m_pActive = blSingleton<blSceneObjectManager>::Instance()->CreateSceneObject(BlHash("Task_Container"));
    m_pActive->SetTouchable(1);
    blSceneNode* node = m_pActive->GetNode();
    m_panels[1] = blSingleton<blHudElementFactory>::Instance()->NewHUDElement(BlHash("TODO_HUD_TODO_TRACKER"),
        m_pActive);
    AddElement(m_panels[1]);
    m_pActive->SetRenderDepth(static_cast<blSceneObject::ERenderDepth_Level>(2));
    m_pActive->FlipY();
    m_pActiveAmbient = blSceneObject::CreateAsBl2D("task_icons.bl2d", kZAMF_DefaultMaterial, 0,
        GetHudSceneBatchLoaderForDevice());
    m_pActiveAmbient->FlipY();
    m_pActiveAmbient->SetRenderDepth(static_cast<blSceneObject::ERenderDepth_Level>(3));
    m_pUnknown2F8 = blSceneObject::CreateAsFont(BlHash("Active Quest Title"), "", GetTitleFontForDevice(),
        kZAMF_DefaultFontMaterial, 0x20, static_cast<blTextAlign>(2), 1, __FILE__, __LINE__);
    m_pUnknown2F8->SetWidth(225.0f);
    m_pUnknown2F8->SetPosition(155.0f, 0.0f);
    m_pUnknown2F8->SetVisible(0);
    m_pUnknown304 = blSceneObject::CreateAsFont(BlHash("Active Quest Timer"), "", GetDefaultFontForDevice(),
        kZAMF_DefaultFontMaterial, 0x20, static_cast<blTextAlign>(2), 1, __FILE__, __LINE__);
    m_pUnknown304->SetWidth(225.0f);
    m_pUnknown304->SetPosition(155.0f, -28.0f);
    m_pUnknown304->SetVisible(0);
    m_pActiveButton = blSceneObject::CreateAsNinePatch(BlHash("taskbox_top_left"), BlHash("taskbox_top_middle"),
        BlHash("taskbox_top_right"), BlHash("taskbox_left_middle"), BlHash("taskbox_middle_bg"),
        BlHash("taskbox_right_middle"), BlHash("taskbox_bot_left"), BlHash("taskbox_bot_middle"),
        BlHash("taskbox_bot_right"), GetAtlasForDevice(kZAMF_UIAtlasName), kZAMF_UIMaterial);
    m_pActiveButton->SetWidth(25.0f);
    m_pActiveButton->SetHeight(50.0f);
    m_pActiveButton->SetPosition(0.0f, 0.0f);
    m_pActiveButton->SetVisible(1);
    m_pActiveButton->SetTouchable(0);
    m_pUnknown2FC = blSceneObject::CreateAsSprite(BlHash("expand_arrow"), kZAMF_UIMaterial,
        GetAtlasForDevice(kZAMF_UIAtlasName));
    m_pUnknown2FC->SetPosition(0.0f, 0.0f);
    m_pUnknown300 = blSceneObject::CreateAsSprite(BlHash("compress_arrow"), kZAMF_UIMaterial,
        GetAtlasForDevice(kZAMF_UIAtlasName));
    m_pUnknown300->SetPosition(0.0f, 0.0f);
    m_pUnknown300->SetVisible(0);
    node->AddChild(m_pActiveButton);
    node->AddChild(m_pActiveAmbient);
    node->AddChild(m_pUnknown2F8);
    node->AddChild(m_pUnknown300);
    node->AddChild(m_pUnknown2FC);
    node->AddChild(m_pUnknown304);
    for (u32 i = 0; i < 5; i++) {
        char name[0x80];
        BlStrPrintf(__FILE__, __LINE__, name, sizeof(name), "goal_text_%u", i);
        m_activeElements[i].pUnknown0 = blSceneObject::CreateAsFont(BlHash(name), "", GetDefaultFontForDevice(),
            kZAMF_DefaultFontMaterial, 0x80, static_cast<blTextAlign>(0), 0, __FILE__, __LINE__);
        m_activeElements[i].pUnknown0->SetWidth(230.0f);
        m_activeElements[i].pUnknown4 = blSceneObject::CreateAsSprite(BlHash("task_check_box"), kZAMF_UIMaterial,
            GetAtlasForDevice(kZAMF_UIAtlasName));
        m_activeElements[i].pCheck = blSceneObject::CreateAsSprite(BlHash("task_checkmark"), kZAMF_UIMaterial,
            GetAtlasForDevice(kZAMF_UIAtlasName));
        m_activeElements[i].pUnknown4->FlipY();
        m_activeElements[i].pCheck->FlipY();
        m_activeElements[i].pUnknown0->SetVisible(0);
        m_activeElements[i].pUnknown4->SetVisible(0);
        m_activeElements[i].pCheck->SetVisible(0);
        m_activeElements[i].pUnknown4->SetTouchable(0);
        m_activeElements[i].pCheck->SetTouchable(0);
        node->AddChild(m_activeElements[i].pUnknown0);
        node->AddChild(m_activeElements[i].pUnknown4);
        m_activeElements[i].pUnknown4->GetNode()->AddChild(m_activeElements[i].pCheck);
    }
    IGame::GetGrandParent()->GetNode()->AddChild(m_pActive);
    blVec2 position = {50.0f, 0.75f};
    position.y = position.y * static_cast<f32>(BlGraphics_GetScreenHeight());
    position.x = 50.0f;
    m_pActive->SetPosition(position);
    blSingleton<blEffectManager>::Instance()->MakeButtonColoured(m_pUnknown2FC, 0xffffffff, 0xffffffff, this,
        &TodoHud::OnOpenActive, 0, nullptr, blEffectManager::kDefaultButtonSound);
    m_pUnknown2FC->AdjustBounds(20.0f, 20.0f);
    blSingleton<blEffectManager>::Instance()->MakeButtonColoured(m_pUnknown300, 0xffffffff, 0xffffffff, this,
        &TodoHud::OnCloseActive, 0, nullptr, blEffectManager::kDefaultButtonSound);
    m_pUnknown300->AdjustBounds(20.0f, 20.0f);
    m_unknown25C = position;
    m_activeX = position.x;
    m_activeY = position.y;
    m_activeX = m_activeX - 125.0f;
    m_pActive->SetPosition(m_activeX, m_activeY);
    m_activeState = 4;
}

// 002a157c: the drop down more info plate shared by achievements and contacts, hidden until used.
void TodoHud::CreateMoreInfoPlateRef()
{
    blSceneObject* main = m_panels[0]->GetScene();
    m_pUnknown770 = blSceneObject::CreateAsBl2D("achievement_drop_down.bl2d", kZAMF_DefaultMaterial, 0,
        GetHudSceneBatchLoaderForDevice());
    m_pUnknown770->SetVisible(0);
    m_pUnknown770->ColourBl2DSprite(BlHash("drop_down_bg"), BlColour_FromHexString("4E3E8E"));
    m_pUnknown770->SetRenderDepth(static_cast<blSceneObject::ERenderDepth_Level>(main->GetRenderDepth()));
    blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(main, BlHash("drop_down_marker"),
        m_pUnknown770);
    m_pUnknown770->AddEventCallback(500, this, &TodoHud::OnHideMoreInfoPlate, nullptr);

    blStringManager* strings = blSingleton<blStringManager>::Instance();
    blRenderManager* render = blSingleton<blRenderManager>::Instance();
    m_pAchievementName = blSceneObject::CreateAsFont(BlHash("more_info_achievement_title"),
        strings->GetLocalizedString("Achievement Title", 0x81), GetTitleFontForDevice(), kZAMF_DefaultFontMaterial,
        0x80, static_cast<blTextAlign>(2), 1, __FILE__, __LINE__);
    render->RegisterBl2DSpriteReplacement(m_pUnknown770, BlHash("achievement_title"), m_pAchievementName);
    m_pAchievementDescription = blSceneObject::CreateAsFont(BlHash("more_info_achievement_body"),
        strings->GetLocalizedString("Achievement Body", 0x81), GetDefaultFontForDevice(), kZAMF_DefaultFontMaterial,
        0x100, static_cast<blTextAlign>(2), 0, __FILE__, __LINE__);
    render->RegisterBl2DSpriteReplacement(m_pUnknown770, BlHash("achievement_body_text"), m_pAchievementDescription);
    m_pAchievementRewards = blSceneObject::CreateAsFont(BlHash("more_info_achievement_reward"),
        strings->GetLocalizedString("Achievement Reward", 0x81), GetDefaultFontForDevice(),
        kZAMF_DefaultFontMaterial, 0x80, static_cast<blTextAlign>(2), 0, __FILE__, __LINE__);
    render->RegisterBl2DSpriteReplacement(m_pUnknown770, BlHash("achievement_rewards"), m_pAchievementRewards);
    m_pAchievementProgress = blSceneObject::CreateAsFont(BlHash("more_info_achievement_progress"),
        strings->GetLocalizedString("Achievement Progress", 0x81), GetTitleFontForDevice(),
        kZAMF_DefaultFontMaterial, 0x80, static_cast<blTextAlign>(2), 0, __FILE__, __LINE__);
    render->RegisterBl2DSpriteReplacement(m_pUnknown770, BlHash("completion_text_marker"), m_pAchievementProgress);
    m_pAchievementBar = blSceneObject::CreateAsThreePatch(BlHash("front_bar_left"), BlHash("front_bar_middle"),
        BlHash("front_bar_right"), GetAtlasForDevice("ui.blta"), kZAMF_UIMaterial);
    m_pAchievementBar->SetAnchor(static_cast<bl2DAnchor>(3));
    m_pAchievementBar->SetWidth(L_GetUnknown312());
    m_pAchievementBar->SetColour(BlColour_FromHexString("13D3C3"), 0xffffffff);
    render->RegisterBl2DSpriteReplacement(m_pUnknown770, BlHash("achievement_progress_bar"), m_pAchievementBar);

    m_pContactName = blSceneObject::CreateAsFont(BlHash("more_info_contact_name"),
        strings->GetLocalizedString("Player Name", 0x81), GetTitleFontForDevice(), kZAMF_DefaultFontMaterial, 0x20,
        static_cast<blTextAlign>(2), 0, __FILE__, __LINE__);
    render->RegisterBl2DSpriteReplacement(m_pUnknown770, BlHash("friends_name_marker"), m_pContactName);
    m_pUnknown790 = blSceneObject::CreateAsFont(BlHash("more_info_allow_invite"),
        strings->GetLocalizedString("Allow to invite friends?", 0x81), GetDefaultFontForDevice(),
        kZAMF_DefaultFontMaterial, 0x80, static_cast<blTextAlign>(2), 0, __FILE__, __LINE__);
    render->RegisterBl2DSpriteReplacement(m_pUnknown770, BlHash("allow_invite_marker"), m_pUnknown790);
    m_pKickText = blSceneObject::CreateAsFont(BlHash("more_info_kick_player"),
        strings->GetLocalizedString("Kick this player?", 0x81), GetDefaultFontForDevice(), kZAMF_DefaultFontMaterial,
        0x80, static_cast<blTextAlign>(2), 0, __FILE__, __LINE__);
    render->RegisterBl2DSpriteReplacement(m_pUnknown770, BlHash("kick_player_marker"), m_pKickText);
    m_pContactLevel = blSceneObject::CreateAsFont(BlHash("more_info_player_level"),
        strings->GetLocalizedString("Level LAWL", 0x81), GetDefaultFontForDevice(), kZAMF_DefaultFontMaterial, 0x80,
        static_cast<blTextAlign>(2), 0, __FILE__, __LINE__);
    render->RegisterBl2DSpriteReplacement(m_pUnknown770, BlHash("friends_level_marker"), m_pContactLevel);

    m_pSendMessageText = blSceneObject::CreateAsFont(BlHash("more_info_button_1"),
        strings->GetLocalizedString("Send Message", 0x81), GetDefaultFontForDevice(), kZAMF_DefaultFontMaterial, 0x80,
        static_cast<blTextAlign>(2), 1, __FILE__, __LINE__);
    m_pUnknown770->ColourBl2DSprite(BlHash("send_message_btn"), BlColour_FromHexString("13D3C3"));
    m_pUnknown770->ColourBl2DSprite(BlHash("send_message_btn_down"), BlColour_FromHexString("13D3C3"));
    render->RegisterBl2DSpriteReplacement(m_pUnknown770, BlHash("send_message_text_marker"), m_pSendMessageText);
    blSingleton<blEffectManager>::Instance()->MakeButton(m_pUnknown770, BlHash("send_message_btn"),
        BlHash("send_message_btn_down"), this, &TodoHud::OnSendMessage, 0, nullptr, 0, 0,
        blEffectManager::kDefaultButtonSound);
    m_pRequestHelpText = blSceneObject::CreateAsFont(BlHash("more_info_button_2"),
        strings->GetLocalizedString("Request Help", 0x81), GetDefaultFontForDevice(), kZAMF_DefaultFontMaterial, 0x80,
        static_cast<blTextAlign>(2), 1, __FILE__, __LINE__);
    m_pUnknown770->ColourBl2DSprite(BlHash("share_quest_btn"), BlColour_FromHexString("13D3C3"));
    m_pUnknown770->ColourBl2DSprite(BlHash("share_quest_btn_down"), BlColour_FromHexString("13D3C3"));
    render->RegisterBl2DSpriteReplacement(m_pUnknown770, BlHash("share_quest_text_marker"), m_pRequestHelpText);
    blSingleton<blEffectManager>::Instance()->MakeButton(m_pUnknown770, BlHash("share_quest_btn"),
        BlHash("share_quest_btn_down"), this, &TodoHud::OnAskForHelp, 0, nullptr, 0, 0,
        blEffectManager::kDefaultButtonSound);
    m_pHelpTitle = blSceneObject::CreateAsFont(BlHash("more_info_button_3"),
        strings->GetLocalizedString("Ask for help", 0x81), GetDefaultFontForDevice(), kZAMF_DefaultFontMaterial, 0x80,
        static_cast<blTextAlign>(2), 1, __FILE__, __LINE__);
    render->RegisterBl2DSpriteReplacement(m_pUnknown770, BlHash("ask_help_text_marker"), m_pHelpTitle);
    blSingleton<blEffectManager>::Instance()->MakeButton(m_pUnknown770, BlHash("ask_help_btn"),
        BlHash("ask_help_btn_down"), this, &TodoHud::OnAskForHelp, 0, nullptr, 0, 0,
        blEffectManager::kDefaultButtonSound);
    m_pUnknown770->ColourBl2DSprite(BlHash("player_name_bg"), BlColour_FromHexString("16927C"));
    m_pUnknown770->ColourBl2DSprite(BlHash("player_level_bg"), BlColour_FromHexString("16927C"));
}

// 002a307c: the selected contact (the first one by default) is lit and shown as a character.
void TodoHud::PopulateFriendsTab(blEvent* event)
{
    SetSocialTopBar(0, "Friends");
    ZFMultiplayer* multiplayer = blSingleton<ZFMultiplayer>::Instance();
    multiplayer->RemoveEventCallback(0x1b59, this, &TodoHud::OnFriendAPIDataReady);
    m_pCarousel->RemoveEventCallback(0x384, this, &TodoHud::OnSelectContact);
    m_pCarousel->RemoveEventCallback(0x384, this, &TodoHud::OnSelectTeamPlate);
    u32 count = multiplayer->NumAvailableFriends();
    for (u32 i = 0; i < count; i++) {
        const ZFMultiplayer::SMPPlayerData* data =
            reinterpret_cast<const ZFMultiplayer::SMPPlayerData*>(multiplayer->GetAvailableFriendData(i));
        if (data == nullptr || data->available == 0)
            continue;
        SContactPlate* plate = CreateContactPlate(data, 0);
        if (m_contactCount == 50)
            break;
        m_contacts[m_contactCount++] = plate;
        bool selected;
        if (m_pSelectedContact == nullptr)
            selected = true;
        else
            selected = BlHash(m_pSelectedContact->name) == BlHash(plate->pData->name);
        if (selected) {
            m_pSelectedContact = plate->pData;
            plate->pScene->SetFade(0.0f);
            plate->pScene->ColourBl2DSprite(BlHash("player_name_bg"), BlColour_FromHexString("16927C"));
            plate->pScene->ColourBl2DSprite(BlHash("player_level_bg"), BlColour_FromHexString("16927C"));
            DisplayCharacter(m_pCharacter, static_cast<u32>(m_pSelectedContact->available),
                &m_pSelectedContact->customization,
                m_pSelectedContact->weapon);
        } else {
            plate->pScene->SetFade(0.5f);
            plate->pScene->ColourBl2DSprite(BlHash("player_name_bg"), BlColour_FromHexString("A92A57"));
            plate->pScene->ColourBl2DSprite(BlHash("player_level_bg"), BlColour_FromHexString("A92A57"));
        }
        m_pCarousel->AddItem(plate->pScene);
    }
    bool signedOut;
    if (blSingleton<blNetworkManager>::Instance()->GetFacebookID() != nullptr) {
        signedOut = false;
    } else if (blSingleton<blNetworkManager>::Instance()->GetGameCenterName() != nullptr &&
               BlStrLen(blSingleton<blNetworkManager>::Instance()->GetGameCenterName()) > 1) {
        signedOut = false;
    } else {
        signedOut = true;
    }
    if (signedOut) {
        ShowLoadingText("Sign in to connect with friends");
    } else if (count == 0) {
        const char* emptyText = PortConfig_EmptyFriendsText();
        ShowLoadingText(emptyText != nullptr ? emptyText : "Refreshing Friends ...");
        multiplayer->AddEventCallback(0x1b59, this, &TodoHud::OnFriendAPIDataReady, nullptr);
    } else {
        HideLoadingText();
        m_pCarousel->RemoveEventCallback(0x384, this, &TodoHud::OnSelectContact);
        m_pCarousel->AddEventCallback(0x384, this, &TodoHud::OnSelectContact, nullptr);
        m_pCarousel->SetParentAsHudElement(1);
        blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(m_panels[0]->GetScene(),
            BlHash("friends_box_marker"), m_pCarousel->GetContainer());
    }
}

// 002a2274
void TodoHud::ShowLoadingText(const char* text)
{
    blSceneObject* panel = m_panels[0]->GetScene();
    const char* localized = blSingleton<blStringManager>::Instance()->GetLocalizedString(text, 0x80);
    m_pLoadingText->SetVisible(1);
    m_pLoadingText->SetText(localized, 0x80, __FILE__, __LINE__);
    blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(panel, BlHash("friends_box_marker"),
        m_pLoadingText);
    m_loading = 1;
}

// 002a2410
void TodoHud::SetSocialTopBar(u32 tab, const char* title)
{
    m_pSocialTitle->SetText(blSingleton<blStringManager>::Instance()->GetLocalizedString(title, 0x20), 0x20,
        __FILE__, __LINE__);
    m_pSocialTitle->SetVisible(1);
    m_pSearchText->SetVisible(0);
    m_pUnknown230->SetVisible(0);
    blSceneObject::EBl2DAnim_State play = static_cast<blSceneObject::EBl2DAnim_State>(2);
    switch (tab) {
    case 0:
        m_pSocialTop->SetVisible(1);
        m_pSocialTitle->SetVisible(1);
        m_pSocialTop->SetAnimState(play, BlHash("sign_in_default"), 0);
        break;
    case 1:
        m_pSocialTop->SetVisible(1);
        m_pSocialTop->SetAnimState(play, BlHash("create_team"), 0);
        m_pSocialTitle->SetVisible(1);
        break;
    case 2:
        m_pSocialTop->SetVisible(1);
        m_pSocialTop->SetAnimState(play, BlHash("team_info"), 0);
        m_pSocialTitle->SetVisible(1);
        break;
    case 3:
        m_pSocialTop->SetVisible(1);
        m_pSocialTop->SetAnimState(play, BlHash("team_detail"), 0);
        m_pSocialTitle->SetVisible(1);
        break;
    case 5:
        m_pSocialTop->SetVisible(1);
        m_pSocialTop->SetAnimState(play, BlHash("search"), 0);
        m_pSocialTitle->SetVisible(1);
        m_pSearchText->SetVisible(1);
        m_pUnknown230->SetVisible(1);
        break;
    case 4:
        m_pSocialTop->SetVisible(1);
        m_pSocialTop->SetAnimState(play, BlHash("leaderboards"), 0);
        m_pSocialTitle->SetVisible(1);
        break;
    }
}

// 002a772c: a friend's plate: name, level, an invite or a more info button (unknown set: invite disabled).
TodoHud::SContactPlate* TodoHud::CreateContactPlate(const ZFMultiplayer::SMPPlayerData* data, int unknown)
{
    SContactPlate* plate = new SContactPlate;
    plate->pScene = nullptr;
    plate->pIcon = nullptr;
    plate->pData = nullptr;
    plate->pScene = blSceneObject::CreateAsBl2D("achievements_inner_frame.bl2d", kZAMF_DefaultMaterial, 0,
        GetHudSceneBatchLoaderForDevice());
    plate->pScene->SetUniqueID(plate->pScene->GetUniqueID() + m_contactCount + 1);
    plate->pScene->SetAnimState(static_cast<blSceneObject::EBl2DAnim_State>(1), BlHash("friends ambient"), 0);
    plate->pScene->ColourBl2DSprite(BlHash("task_bar_bg"), BlColour_FromHexString("4E3E8E"));
    plate->pIcon = blSceneObject::CreateAsSprite(BlHash("temp_icon"), kZAMF_UIMaterial, GetAtlasForDevice("ui.blta"));
    plate->pIcon->SetPosition(plate->pIcon->GetRealWidth() / 2.0f, plate->pIcon->GetRealHeight() / 2.0f);
    plate->pIcon->FlipY();
    blSceneObject* name = blSceneObject::CreateAsFont(BlHash("contact_title"), data->displayName,
        GetTitleFontForDevice(), kZAMF_DefaultFontMaterial, 0x80, static_cast<blTextAlign>(2), 1, __FILE__, __LINE__);
    name->SetColour(0xffffffff, 0xffffffff);
    char text[0x20];
    BlStrPrintf(__FILE__, __LINE__, text, sizeof(text), "%u", data->available);
    blSceneObject* level = blSceneObject::CreateAsFont(BlHash("contact_level"), text, GetTitleFontForDevice(),
        kZAMF_DefaultFontMaterial, 0x80, static_cast<blTextAlign>(2), 1, __FILE__, __LINE__);
    plate->pData = data;
    // faithful: the material is passed as the font
    blSceneObject* cooldown = blSceneObject::CreateAsFont(BlHash("contact_cooldown"),
        "what I type here doesn't matter.", kZAMF_DefaultFontMaterial, kZAMF_DefaultFontMaterial, 0x80,
        static_cast<blTextAlign>(2), 0, __FILE__, __LINE__);
    blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(plate->pScene,
        BlHash("friends_name_marker"), name);
    blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(plate->pScene,
        BlHash("friends_level_marker"), level);
    blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(plate->pScene,
        BlHash("allow_invite_marker"), cooldown);
    blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(plate->pScene, BlHash("icon_marker"),
        plate->pIcon);
    blSingleton<blEffectManager>::Instance()->MakeButton(plate->pScene, BlHash("large_settings_btn"),
        BlHash("large_settings_btn_down"), this, &TodoHud::OnTouchMoreContactInfo, 0, plate, 0, 0,
        blEffectManager::kDefaultButtonSound);
    blSingleton<blEffectManager>::Instance()->MakeButton(plate->pScene, BlHash("add_teamate_up"),
        BlHash("add_teamate_down"), this, &TodoHud::OnInviteToGroup, 0, plate, 0, 0,
        blEffectManager::kDefaultButtonSound);
    if (unknown == 0)
        blSingleton<blEffectManager>::Instance()->DisableButton(plate->pScene, BlHash("add_teamate_up"), 1);
    else
        blSingleton<blEffectManager>::Instance()->DisableButton(plate->pScene, BlHash("large_settings_btn"), 1);
    return plate;
}

// 002b7e34: dresses the friend preview character in a customization and its weapon (loot id), or hides the marker.
void TodoHud::DisplayCharacter(blLevelObject* object, u32 level, const CharacterBase::SCustomization* customization,
    u32 weaponID)
{
    char text[0x20];
    char name[0x100];
    CustomizationManager* customizations = blSingleton<CustomizationManager>::Instance();
    blRenderManager* render = blSingleton<blRenderManager>::Instance();
    if (object == nullptr || customization == nullptr || customization->gender == 0) {
        m_panels[0]->GetScene()->HideBl2DSprite(BlHash("friend_character_marker"));
        return;
    }
    blSceneObject* scene = object->GetSceneObject();
    scene->ClearAnimationQueue();
    if (m_pUnknown240 != nullptr) {
        zamf::SEquipmentComponent* equipment =
            static_cast<EquipmentComponent*>(m_pUnknown240->GetComponent(kEquipmentComponent_Name))->GetAttributes();
        zamf::SWeaponsComponent* weapon =
            static_cast<WeaponComponent*>(m_pUnknown240->GetComponent(kWeaponComponent_Name))->GetAttributes();
        if (weapon->unknown10 != 0) {
            blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(scene, weapon->unknown10, nullptr);
            scene->HideBl2DSprite(weapon->unknown10);
        }
        if (equipment->unknown00 != 0) {
            blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(scene, equipment->unknown00,
                nullptr);
            scene->HideBl2DSprite(equipment->unknown00);
        }
        m_pUnknown240->ClearLocked();
        m_pUnknown240->Recycle();
        m_pUnknown240 = nullptr;
        render->ClearTextureAtlas(kZAMF_TemporaryAtlas, 1);
        if (m_pUnknown23C != nullptr) {
            blSingleton<blObjectManager>::Instance()->PrepareToDelete(m_pUnknown23C);
            m_pUnknown23C = nullptr;
        }
        m_pUnknown23C = nullptr;
    }
    blObjComponent* component = object->GetComponent(kDecoratorComponent_Name);
    CharacterBase* character = component != nullptr ? static_cast<CharacterBase*>(component) : nullptr;
    customizations->ClearCustomizationsForCharacter(character, nullptr);
    BlMemZero(character->GetCustomiztions(), 0x74);
    BlStrPrintf(__FILE__, __LINE__, text, 0x20,
        blSingleton<blStringManager>::Instance()->GetLocalizedString("Level %u", 0x81), level);
    m_pPlayerLevel->SetText(text, 0x20, __FILE__, __LINE__);
    character->SetCustomization(customization);
    customizations->UpdateCustomizations(character, 0, 0);
    character->GetSceneObject()->SetVisible(1);
    if (weaponID != 0) {
        blLevelObject* loot = blSingleton<ObjectFactory>::Instance()->CreateLoot(weaponID, kZAMF_TemporaryAtlas);
        if (loot != nullptr) {
            if (!L_IsWeapon(loot)) {
                loot->Recycle();
            } else {
                zamf::SEquipmentComponent* equipment =
                    static_cast<EquipmentComponent*>(loot->GetComponent(kEquipmentComponent_Name))->GetAttributes();
                zamf::SWeaponsComponent* weapon =
                    static_cast<WeaponComponent*>(loot->GetComponent(kWeaponComponent_Name))->GetAttributes();
                if (equipment->unknown00 != 0) {
                    scene->ShowBl2DSprite(equipment->unknown00, 0);
                    blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(scene,
                        equipment->unknown00, loot->GetSceneObject());
                    loot->GetSceneObject()->SetAnimState(blSceneObject::kBl2DAnimState1, BlHash("idle"), 0);
                    if (weapon->unknown10 != 0) {
                        // the offhand half is its own bl2d, "<weapon>02".
                        BlStrCpy(name, loot->GetSceneObject()->GetBl2DInfo()->name, 0x100);
                        L_GenerateOffhandString(name);
                        blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(scene,
                            weapon->unknown10, nullptr);
                        m_pUnknown23C = blSceneObject::CreateAsBl2D(name, kZAMF_DefaultMaterial, kZAMF_SceneAtlas, 0);
                        m_pUnknown23C->EnableAutomaticReload();
                        m_pUnknown23C->SetPersistent(1);
                        m_pUnknown23C->SetVisible(1);
                        m_pUnknown23C->ColourBl2DSprite(BlHash("cm"), equipment->colour);
                        m_pUnknown23C->SetAnimState(blSceneObject::kBl2DAnimState1, BlHash("idle"), 0);
                        blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(scene,
                            weapon->unknown10, m_pUnknown23C);
                        scene->ShowBl2DSprite(weapon->unknown10, 0);
                    }
                    if (weapon->unknown18[0] != 0) {
                        scene->ClearAnimationQueue();
                        zamf::SAttackType type =
                            blSingleton<LocationManager>::Instance()->GetAttackType(weapon->unknown18[0]);
                        scene->QueueAnimation(type.unknown18, 0, 1, blSceneObject::kBl2DAnimState0, 0xffffffff);
                        scene->QueueAnimation(type.unknown18 + 1, 0, 1, blSceneObject::kBl2DAnimState0, 0xffffffff);
                        // the chainsaw has no attack loop of its own
                        if (BlHash("chainsaw_1") != type.unknown18) {
                            loot->GetSceneObject()->QueueAnimation(BlHash("attack"), 0, 1,
                                blSceneObject::kBl2DAnimState0, 0xffffffff);
                            if (m_pUnknown23C != nullptr)
                                m_pUnknown23C->QueueAnimation(BlHash("attack"), 0, 1, blSceneObject::kBl2DAnimState0,
                                    0xffffffff);
                        }
                    }
                    m_pUnknown240 = loot;
                    m_pUnknown240->SetLocked();
                }
            }
        }
    }
    m_panels[0]->GetScene()->ShowBl2DSprite(BlHash("friend_character_marker"), 0);
    if (m_pUnknown240 == nullptr) {
        scene->QueueAnimation(BlHash("fists_1"), 0, 1, blSceneObject::kBl2DAnimState0, 0xffffffff);
        scene->QueueAnimation(BlHash("fists_2"), 0, 1, blSceneObject::kBl2DAnimState0, 0xffffffff);
    }
}

// 002aea30: a touched contact plate (after the team plates) becomes the selected contact and is shown.
void TodoHud::OnSelectContact(blEvent* event)
{
    if (m_contactCount == 0 || m_pUnknown770->IsVisible(0) != 0 || m_unknown7CC == 0)
        return;
    u32 index = static_cast<L_CarouselEvent*>(event)->index;
    if (m_unknown7BC != 0) {
        // faithful: an index inside the team plates is not checked
        index = static_cast<L_CarouselEvent*>(event)->index - m_teamPlateCount;
    }
    if (index >= m_contactCount || static_cast<u32>(m_unknown7E8) == index)
        return;
    m_unknown7E8 = index;
    m_unknown7E4 = -1;
    for (u32 i = 0; i < m_teamPlateCount; i++) {
        blSingleton<blEffectManager>::Instance()->DisableButton(m_teamPlates[i].pScene, BlHash("top_btn"), 0);
        blSingleton<blEffectManager>::Instance()->DisableButton(m_teamPlates[i].pScene, BlHash("bottom_btn"), 0);
        blSingleton<blEffectManager>::Instance()->DisableButton(m_teamPlates[i].pScene, BlHash("middle_button_green"),
            0);
        blSingleton<blEffectManager>::Instance()->DisableButton(m_teamPlates[i].pScene, BlHash("middle_button_red"), 0);
        m_teamPlates[i].pScene->SetFade(0.5f);
    }
    for (u32 i = 0; i < m_contactCount; i++) {
        if (i == index) {
            m_pSelectedContact = m_contacts[i]->pData;
            m_contacts[i]->pScene->SetFade(0.0f);
            m_contacts[i]->pScene->ColourBl2DSprite(BlHash("player_name_bg"), BlColour_FromHexString("16927C"));
            m_contacts[i]->pScene->ColourBl2DSprite(BlHash("player_level_bg"), BlColour_FromHexString("16927C"));
            if (m_pSelectedContact == nullptr || m_pSelectedContact->available == 0) {
                m_panels[0]->GetScene()->HideBl2DSprite(BlHash("friend_character_marker"));
            } else {
                DisplayCharacter(m_pCharacter, static_cast<u32>(m_pSelectedContact->available),
                    &m_pSelectedContact->customization,
                    m_pSelectedContact->weapon);
            }
        } else {
            m_contacts[i]->pScene->SetFade(0.5f);
            m_contacts[i]->pScene->ColourBl2DSprite(BlHash("player_name_bg"), BlColour_FromHexString("A92A57"));
            m_contacts[i]->pScene->ColourBl2DSprite(BlHash("player_level_bg"), BlColour_FromHexString("A92A57"));
        }
    }
}

// 002abe20: a touched team plate is lit with its buttons on and its member shown (the player's own look when
// it is the player).
void TodoHud::OnSelectTeamPlate(blEvent* event)
{
    u32 index = static_cast<L_CarouselEvent*>(event)->index;
    if (m_teamPlateCount == 0 || m_unknown7CC == 0 || index >= m_teamPlateCount ||
        static_cast<u32>(m_unknown7E4) == index)
        return;
    m_unknown7E4 = index;
    m_unknown7E8 = -1;
    DPlayer* player = blSingleton<EpisodeManager>::Instance()->GetPlayer();
    CharacterBase* character = player->As<CharacterBase>(nullptr);
    u32 self = BlHash(player->GetUUID());
    u32 level = static_cast<u32>(character->GetAttributeValue(ICharacter::kAttributeLevel));
    for (u32 i = 0; i < m_contactCount; i++)
        m_contacts[i]->pScene->SetFade(0.5f);
    for (u32 i = 0; i < m_teamPlateCount; i++) {
        if (static_cast<L_CarouselEvent*>(event)->index == i) {
            m_teamPlates[i].pScene->SetFade(0.0f);
            blSingleton<blEffectManager>::Instance()->EnableButton(m_teamPlates[i].pScene, BlHash("top_btn"));
            blSingleton<blEffectManager>::Instance()->EnableButton(m_teamPlates[i].pScene, BlHash("bottom_btn"));
            blSingleton<blEffectManager>::Instance()->EnableButton(m_teamPlates[i].pScene,
                BlHash("middle_button_green"));
            blSingleton<blEffectManager>::Instance()->EnableButton(m_teamPlates[i].pScene, BlHash("middle_button_red"));
            const ZFMultiplayer::SMPPlayerData* member = reinterpret_cast<const ZFMultiplayer::SMPPlayerData*>(
                blSingleton<ZFMultiplayer>::Instance()->GetCachedPlayer(m_teamPlates[i].player));
            if (m_teamPlates[i].player == self) {
                DisplayCharacter(m_pCharacter, level, character->GetCustomiztions(), player->GetShownWeaponID());
            } else if (member == nullptr) {
                m_panels[0]->GetScene()->HideBl2DSprite(BlHash("friend_character_marker"));
            } else {
                DisplayCharacter(m_pCharacter, static_cast<u32>(member->available), &member->customization,
                    member->weapon);
            }
        } else {
            blSingleton<blEffectManager>::Instance()->DisableButton(m_teamPlates[i].pScene, BlHash("top_btn"), 0);
            blSingleton<blEffectManager>::Instance()->DisableButton(m_teamPlates[i].pScene, BlHash("bottom_btn"), 0);
            blSingleton<blEffectManager>::Instance()->DisableButton(m_teamPlates[i].pScene,
                BlHash("middle_button_green"), 0);
            blSingleton<blEffectManager>::Instance()->DisableButton(m_teamPlates[i].pScene, BlHash("middle_button_red"),
                0);
            m_teamPlates[i].pScene->SetFade(0.5f);
        }
    }
}

// 002a4034: asks for a leaderboard's rankings for the current event (0 friends, 1 players or teams, 2 the
// players around ours); a board already loaded is shown again. the answer arrives through m_apiCallback.
void TodoHud::RequestLeaderboardData(u32 board)
{
    blSceneObject* panel = m_panels[0]->GetScene();
    ZFMultiplayer* multiplayer = blSingleton<ZFMultiplayer>::Instance();
    ZFEventManager* events = blSingleton<ZFEventManager>::Instance();
    blMutableArray<const char*> players;
    SetSocialTopBar(4, "Leaderboards");
    int teamsDisabled = blSingleton<blTeamManager>::Instance()->IsTeamsDisabled();
    u32 friends = multiplayer->NumAvailableFriends();
    ZFEventManager::SEvent* event = events->GetActiveEventData();
    if (event == nullptr && (event = events->GetMostRecentEvent()) == nullptr) {
        ShowLoadingText("No event is active!");
        return;
    }
    if (m_unknown147C == 0)
        return;
    if (m_leaderboard == board && m_pCarousel->GetNumItems() != 0)
        return;
    m_pCarousel->Clear(0);
    m_leaderboard = board;
    blSingleton<blEffectManager>::Instance()->DisableButton(panel, BlHash("player_toggle_01"), 1);
    blSingleton<blEffectManager>::Instance()->DisableButton(panel, BlHash("team_toggle_01"), 1);
    char id[0x20];
    if (board == 0) {
        if (friends == 0) {
            ShowLoadingText("No friends to retrieve rankings for!");
        } else if (m_unknown1498 == 0) {
            PopulateLeaderboardTab(nullptr);
        } else {
            for (u32 i = 0; i < friends; i++) {
                SFriendData* data = blSingleton<ZFMultiplayer>::Instance()->GetAvailableFriendData(i);
                if (data != nullptr) {
                    const char* name = data->name;
                    players.PushBack(name);
                }
            }
            const char* uuid = blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetUUID();
            players.PushBack(uuid);
            ShowLoadingText("Loading Friend ranks...");
            blSingleton<blTimer>::Instance()->AddDelay(8000, this, &TodoHud::APITimeout, nullptr, 0);
            m_apiCallback = &TodoHud::OnLeaderboardAPIDataReady;
            BlStrPrintf(__FILE__, __LINE__, id, sizeof(id), "%u", event->id);
            multiplayer->AddEventCallback(0x1b58, this, m_apiCallback, nullptr);
            multiplayer->GetUUIDRankingsForEvent(id, players);
            m_unknown1484 = static_cast<u32>(BlSecondsSinceReferenceDate(0));
            m_unknown1498 = 0;
            m_unknown147C = 0;
        }
    } else if (board == 1) {
        if (teamsDisabled == 0) {
            blSingleton<blEffectManager>::Instance()->EnableButton(panel, BlHash("player_toggle_01"));
            blSingleton<blEffectManager>::Instance()->EnableButton(panel, BlHash("team_toggle_01"));
        }
        if (m_globalTeams == 0 || teamsDisabled != 0) {
            if (teamsDisabled == 0)
                panel->ShowBl2DSprite(BlHash("player_toggle_02"), 0);
            if (m_unknown149C == 0) {
                if (!(m_leaderboard == 1 && m_pCarousel->GetNumItems() != 0))
                    PopulateLeaderboardTab(nullptr);
            } else {
                ShowLoadingText("Loading leaderboard data..");
                m_apiCallback = &TodoHud::OnLeaderboardAPIDataReady;
                blSingleton<blTimer>::Instance()->AddDelay(8000, this, &TodoHud::APITimeout, nullptr, 0);
                BlStrPrintf(__FILE__, __LINE__, id, sizeof(id), "%u", event->id);
                multiplayer->AddEventCallback(0x1b58, this, m_apiCallback, nullptr);
                multiplayer->GetRankingsRange(id, "0", "20");
                m_unknown1488 = static_cast<u32>(BlSecondsSinceReferenceDate(0));
                m_unknown149C = 0;
                m_unknown147C = 0;
            }
        } else {
            panel->ShowBl2DSprite(BlHash("team_toggle_02"), 0);
            if (m_unknown14A0 == 0) {
                PopulateLeaderboardTab(nullptr);
            } else {
                ShowLoadingText("Loading team leaderboards...");
                m_apiCallback = &TodoHud::OnLeaderboardAPIGroupDataReady;
                blSingleton<blTimer>::Instance()->AddDelay(8000, this, &TodoHud::APITimeout, nullptr, 0);
                BlStrPrintf(__FILE__, __LINE__, id, sizeof(id), "%u", event->id);
                multiplayer->AddEventCallback(0x1b5b, this, m_apiCallback, nullptr);
                multiplayer->GetGroupRankings(id, "0", "20");
                m_unknown148C = static_cast<u32>(BlSecondsSinceReferenceDate(0));
                m_unknown14A0 = 0;
                m_unknown147C = 0;
            }
        }
    } else if (board == 2) {
        if (m_unknown14A4 == 0) {
            if (!(m_leaderboard == 2 && m_pCarousel->GetNumItems() != 0))
                PopulateLeaderboardTab(nullptr);
        } else {
            u32 player = BlHash(blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetUUID());
            ZFEventManager::SEventRanking* ranking = events->GetPlayerRankingForEvent(player, event->id);
            if (ranking == nullptr) {
                ShowLoadingText("Ranks are unvailable.");
                const char* uuid = blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetUUID();
                players.PushBack(uuid);
                blSingleton<blTimer>::Instance()->AddDelay(8000, this, &TodoHud::APITimeout, nullptr, 0);
                m_apiCallback = &TodoHud::OnLeaderboardAPIDataReady;
                char eventId[0x20];
                BlStrPrintf(__FILE__, __LINE__, eventId, sizeof(eventId), "%u", event->id);
                multiplayer->AddEventCallback(0x1b58, this, m_apiCallback, nullptr);
                multiplayer->GetUUIDRankingsForEvent(eventId, players);
            } else {
                u32 rank = ranking->rank;
                ShowLoadingText("Loading leaderboard data...");
                m_apiCallback = &TodoHud::OnLeaderboardAPIDataReady;
                blSingleton<blTimer>::Instance()->AddDelay(8000, this, &TodoHud::APITimeout, nullptr, 0);
                char eventId[0x20];
                BlStrPrintf(__FILE__, __LINE__, eventId, sizeof(eventId), "%u", event->id);
                BlStrPrintf(__FILE__, __LINE__, id, sizeof(id), "%u", rank < 11 ? 0 : rank - 10);
                multiplayer->AddEventCallback(0x1b58, this, m_apiCallback, nullptr);
                multiplayer->GetRankingsRange(eventId, id, "20");
                m_unknown1490 = static_cast<u32>(BlSecondsSinceReferenceDate(0));
                m_unknown14A4 = 0;
                m_unknown147C = 0;
            }
        }
    }
}

// 002a496c: fills the carousel for the tab shown: goals, achievements or progress on the todo page; friends,
// leaderboards, team or search on the social page.
void TodoHud::PopulatePage()
{
    CreateReferences();
    m_pCarousel->Clear(0);
    blSceneObject* panel = m_panels[0]->GetScene();
    blSingleton<blEffectManager>::Instance()->DisableButton(m_pSocialTop, BlHash("create_team_btn"), 1);
    blSingleton<blEffectManager>::Instance()->DisableButton(m_pSocialTop, BlHash("find_team_btn"), 1);
    blSingleton<blEffectManager>::Instance()->DisableButton(m_pSocialTop, BlHash("search_btn"), 1);
    blSingleton<blEffectManager>::Instance()->DisableButton(m_pSocialTop, BlHash("join_btn"), 1);
    blSingleton<blEffectManager>::Instance()->DisableButton(m_pSocialTop, BlHash("settings_btn"), 1);
    blSingleton<blEffectManager>::Instance()->DisableButton(panel, BlHash("player_toggle_01"), 1);
    blSingleton<blEffectManager>::Instance()->DisableButton(panel, BlHash("team_toggle_01"), 1);
    blSingleton<blEffectManager>::Instance()->HideButton(panel, BlHash("player_toggle_01"));
    blSingleton<blEffectManager>::Instance()->HideButton(panel, BlHash("team_toggle_01"));
    m_pCarousel->RemoveEventCallback(0x384, this, &TodoHud::OnSelectGoal);
    m_pCarousel->RemoveEventCallback(0x386, this, &TodoHud::OnProgressScrolled);
    u32 marker = 0; // left unset in the original when no page is open
    if (m_unknown7C8 != 0) {
        ZFQuests* quests = blSingleton<EpisodeManager>::Instance()->GetQuestManager();
        if (m_unknown7AC == 0 && m_unknown7A8 == 0 && m_unknown7B0 == 0)
            m_unknown7A8 = 1;
        if (m_unknown7A8 != 0) {
            u32 count = BlQuests_GetNumActiveTodoGroups(quests->GetQuestHandle());
            for (u32 i = 0; i < count; i++) {
                const blQuestTodoGroup* group = BlQuests_GetActiveTodoGroup(quests->GetQuestHandle(), i);
                SGoalPlate* plate = CreateGoalPlate(group);
                if (plate != nullptr) {
                    m_goalPlates[m_unknownF70++] = plate;
                    m_pCarousel->AddItem(plate->pScene);
                    plate->pScene->SetTouchable(1);
                }
            }
            panel->HideBl2DSprite(BlHash("achievements_tab_active"));
            panel->HideBl2DSprite(BlHash("progress_tab_active"));
            panel->ShowBl2DSprite(BlHash("goals_tab_active"), 0);
            m_pCarousel->AddEventCallback(0x384, this, &TodoHud::OnSelectGoal, nullptr);
        } else if (m_unknown7AC != 0) {
            u32 count = blSingleton<AchievementManager>::Instance()->GetNumAchievementsInPool();
            u32 i = 0;
            while (i < count) {
                AchievementManager::SAchievementData* data =
                    blSingleton<AchievementManager>::Instance()->GetAchievementDataByIndex(i);
                u32 have = blSingleton<AchievementManager>::Instance()->GetFlagCount(data->flag);
                u32 tier = blSingleton<AchievementManager>::Instance()->GetNumInAchievementTier(data->flag);
                // the first achievement of the tier not reached yet, else its last one
                for (u32 j = 0; j < tier; j++) {
                    data = blSingleton<AchievementManager>::Instance()->GetAchievementDataByIndex(i + j);
                    if (have <= data->target)
                        break;
                }
                i += tier;
                SAchievementPlate* plate = CreateAchievementPlate(data);
                if (plate != nullptr) {
                    m_achievementPlates[m_unknownFA4++] = plate;
                    m_pCarousel->AddItem(plate->pScene);
                }
            }
            panel->HideBl2DSprite(BlHash("goals_tab_active"));
            panel->HideBl2DSprite(BlHash("progress_tab_active"));
            panel->ShowBl2DSprite(BlHash("achievements_tab_active"), 0);
        } else if (m_unknown7B0 != 0) {
            m_pCarousel->SetEffect(static_cast<blCarousel::ESpecialEffect>(8), 0);
            m_pCarousel->SetEffect(static_cast<blCarousel::ESpecialEffect>(7), 0);
            m_pCarousel->AddEventCallback(0x386, this, &TodoHud::OnProgressScrolled, nullptr);
            m_ppUnknown11A8 = CreateProgressPlate();
            if (m_ppUnknown11A8 == nullptr) {
                m_ppUnknown11A8 = nullptr;
                return;
            }
            m_pCarousel->AddItem(*m_ppUnknown11A8);
            panel->HideBl2DSprite(BlHash("achievements_tab_active"));
            panel->HideBl2DSprite(BlHash("goals_tab_active"));
            panel->ShowBl2DSprite(BlHash("progress_tab_active"), 0);
        }
        marker = BlHash("goals_box_marker");
        m_pCarousel->AddHeight(0x14);
    } else if (m_unknown7CC != 0) {
        blSingleton<blEffectManager>::Instance()->DisableButton(m_pSocialTop, BlHash("friends_btn"), 1);
        blSingleton<blEffectManager>::Instance()->DisableButton(m_pSocialTop, BlHash("global_btn"), 1);
        blSingleton<blEffectManager>::Instance()->DisableButton(m_pSocialTop, BlHash("top_players_btn"), 1);
        // a board older than 15 seconds is asked for again
        u32 now = static_cast<u32>(BlSecondsSinceReferenceDate(0));
        if (now - m_unknown1484 > 0xf)
            m_unknown1498 = 1;
        if (now - m_unknown1488 > 0xf)
            m_unknown149C = 1;
        if (now - m_unknown148C > 0xf)
            m_unknown14A0 = 1;
        if (now - m_unknown1490 > 0xf)
            m_unknown14A4 = 1;
        if (m_unknown7B4 == 0 && m_unknown7C0 == 0 && m_unknown7BC == 0 && m_unknown7B8 == 0)
            m_unknown7B4 = 1;
        if (m_pCharacter == nullptr) {
            m_pCharacter = blSingleton<EpisodeManager>::Instance()->GetCharacterClone();
            blSceneObject* scene = m_pCharacter->GetSceneObject();
            blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(panel,
                BlHash("friend_character_marker"), scene);
            panel->HideBl2DSprite(BlHash("friend_character_marker"));
        }
        if (m_pCharacter->GetSceneObject()->IsFlippedX())
            m_pCharacter->GetSceneObject()->FlipX();
        if (m_unknown7B4 != 0) {
            PopulateFriendsTab(nullptr);
            panel->ShowBl2DSprite(BlHash("friends_tab_active"), 0);
            panel->HideBl2DSprite(BlHash("team_tab_active"));
            panel->HideBl2DSprite(BlHash("search_tab_active"));
            panel->HideBl2DSprite(BlHash("leaderboards_tab_active"));
        } else if (m_unknown7B8 != 0) {
            if (m_leaderboard == 3)
                RequestLeaderboardData(m_leaderboard);
            else
                RequestLeaderboardData(0);
            panel->HideBl2DSprite(BlHash("friends_tab_active"));
            panel->HideBl2DSprite(BlHash("team_tab_active"));
            panel->ShowBl2DSprite(BlHash("leaderboards_tab_active"), 0);
            panel->HideBl2DSprite(BlHash("search_tab_active"));
            blSingleton<blEffectManager>::Instance()->EnableButton(m_pSocialTop, BlHash("friends_btn"));
            blSingleton<blEffectManager>::Instance()->EnableButton(m_pSocialTop, BlHash("global_btn"));
            blSingleton<blEffectManager>::Instance()->EnableButton(m_pSocialTop, BlHash("top_players_btn"));
        } else if (m_unknown7BC != 0) {
            PopulateTeamTab(nullptr);
            panel->HideBl2DSprite(BlHash("friends_tab_active"));
            panel->ShowBl2DSprite(BlHash("team_tab_active"), 0);
            panel->HideBl2DSprite(BlHash("search_tab_active"));
            panel->HideBl2DSprite(BlHash("leaderboards_tab_active"));
        } else if (m_unknown7C0 != 0) {
            PopulateSearchTab();
            m_pSocialTop->RemoveEventCallback(500, this, &TodoHud::OnTeamNameFieldFocused);
            m_pSocialTop->AddEventCallback(500, this, &TodoHud::OnTeamNameFieldFocused, nullptr);
            panel->HideBl2DSprite(BlHash("friends_tab_active"));
            panel->HideBl2DSprite(BlHash("team_tab_active"));
            panel->HideBl2DSprite(BlHash("leaderboards_tab_active"));
            panel->ShowBl2DSprite(BlHash("search_tab_active"), 0);
            blSingleton<blEffectManager>::Instance()->EnableButton(m_pSocialTop, BlHash("search_btn"));
        }
        marker = BlHash("friends_box_marker");
        m_pCarousel->AddHeight(0x14);
    }
    void* web = blSingleton<blNetworkManager>::Instance()->GetWebInterface();
    if (BlWeb_RemoteConstUIntVal(web, BlHash("zamf_team_non_english_disable"), 0) != 0 &&
        BlStrCmp(BlGetDeviceLanguage(), "en") != 0) {
        panel->HideBl2DSprite(BlHash("team_tab_active"));
        panel->HideBl2DSprite(BlHash("search_tab_active"));
        panel->HideBl2DSprite(BlHash("team_tab"));
        panel->HideBl2DSprite(BlHash("search_tab"));
    }
    if (m_loading == 0) {
        m_pCarousel->EnableCarousel();
        m_pCarousel->SetParentAsHudElement(1);
        blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(panel, marker,
            m_pCarousel->GetContainer());
    }
}

// 002a562c: empties the carousel and frees every plate (goals, achievements, contacts, teams, quit).
void TodoHud::ClearPage(int keepParent)
{
    m_pCarousel->Clear(0);
    m_pCarousel->GetContainer()->RemoveAllRegisteredParents();
    if (m_pUnknown770->IsVisible(0) != 0) {
        bl2dSceneSpriteEvent back;
        back.m_sprite = BlHash("back_btn");
        OnHideMoreInfoPlate(&back);
    }
    for (u32 i = 0; i < static_cast<u32>(m_unknownF70); i++) {
        blSingleton<blEffectManager>::Instance()->RemoveButton(m_goalPlates[i]->pScene, 0xffffffff);
        if (m_goalPlates[i]->pSelectedIcon != nullptr) {
            blSingleton<blObjectManager>::Instance()->PrepareToDelete(m_goalPlates[i]->pSelectedIcon);
            m_goalPlates[i]->pSelectedIcon = nullptr;
        }
        if (m_goalPlates[i]->pIcon != nullptr) {
            blSingleton<blObjectManager>::Instance()->PrepareToDelete(m_goalPlates[i]->pIcon);
            m_goalPlates[i]->pIcon = nullptr;
        }
        if (m_goalPlates[i]->pScene != nullptr) {
            blSingleton<blObjectManager>::Instance()->PrepareToDelete(m_goalPlates[i]->pScene);
            m_goalPlates[i]->pScene = nullptr;
        }
        if (m_goalPlates[i] != nullptr) {
            delete m_goalPlates[i];
            m_goalPlates[i] = nullptr;
        }
    }
    m_unknownF70 = 0;
    for (u32 i = 0; i < static_cast<u32>(m_unknownFA4); i++) {
        blSingleton<blEffectManager>::Instance()->RemoveButton(m_achievementPlates[i]->pScene,
            BlHash("more_info_btn"));
        if (m_achievementPlates[i]->pScene != nullptr) {
            blSingleton<blObjectManager>::Instance()->PrepareToDelete(m_achievementPlates[i]->pScene);
            m_achievementPlates[i]->pScene = nullptr;
        }
        if (m_achievementPlates[i] != nullptr) {
            delete m_achievementPlates[i];
            m_achievementPlates[i] = nullptr;
        }
    }
    m_unknownFA4 = 0;
    for (u32 i = 0; i < m_contactCount; i++) {
        blSingleton<blEffectManager>::Instance()->RemoveButton(m_contacts[i]->pScene, BlHash("large_settings_btn"));
        if (m_contacts[i]->pScene != nullptr) {
            blSingleton<blObjectManager>::Instance()->PrepareToDelete(m_contacts[i]->pScene);
            m_contacts[i]->pScene = nullptr;
        }
        if (m_contacts[i] != nullptr) {
            delete m_contacts[i];
            m_contacts[i] = nullptr;
        }
    }
    m_contactCount = 0;
    for (u32 i = 0; i < m_teamPlateCount; i++) {
        if (m_teamPlates[i].pScene != nullptr) {
            blSingleton<blObjectManager>::Instance()->PrepareToDelete(m_teamPlates[i].pScene);
            m_teamPlates[i].pScene = nullptr;
        }
        BlMemZero(&m_teamPlates[i], sizeof(m_teamPlates[i]));
    }
    m_teamPlateCount = 0;
    m_unknown7E4 = -1;
    m_unknown7E8 = -1;
    if (m_ppUnknown11A8 != nullptr) {
        (*m_ppUnknown11A8)->RemoveAllEventCallbacks();
        blSingleton<blEffectManager>::Instance()->RemoveButton(*m_ppUnknown11A8, BlHash("quit_episode_btn"));
        (*m_ppUnknown11A8)->RemoveAllRegisteredParents();
        if (*m_ppUnknown11A8 != nullptr) {
            blSingleton<blObjectManager>::Instance()->PrepareToDelete(*m_ppUnknown11A8);
            *m_ppUnknown11A8 = nullptr;
        }
        if (m_ppUnknown11A8 != nullptr) {
            delete m_ppUnknown11A8;
            m_ppUnknown11A8 = nullptr;
        }
    }
    if (keepParent == 0)
        m_pCarousel->SetParentAsHudElement(0);
    m_pCarousel->RemoveEventCallback(0x384, this, &TodoHud::OnSelectGoal);
    m_pCarousel->Reset();
    m_pCarousel->SetSpaceBetweenItems(0.0f);
    m_pCarousel->SetEffect(static_cast<blCarousel::ESpecialEffect>(8), 1);
    m_pCarousel->SetEffect(static_cast<blCarousel::ESpecialEffect>(7), 1);
    m_unknown7AC = 0;
    m_unknown7A8 = 0;
    m_unknown7B0 = 0;
    m_unknown7B4 = 0;
    m_unknown7BC = 0;
    m_unknown7B8 = 0;
    m_unknown7C0 = 0;
    HideLoadingText();
}

// 002ad160
void TodoHud::OnMyTeamInfoUpdated(blEvent* event)
{
    blSingleton<blTimer>::Instance()->AddDelay(10, this, &TodoHud::ProcessTeamPlates, nullptr, 0);
    blSingleton<blTeamManager>::Instance()->RemoveEventCallback(0x1bc2, this, &TodoHud::OnMyTeamInfoUpdated);
}

// 002b2114: closes the goals or friends page and sets the sign in buttons and names for the market.
void TodoHud::HidePagesAndRefreshButtons()
{
    blSceneObject* panel = m_panels[0]->GetScene();
    if (m_unknown7C8 != 0) {
        m_unknown7C8 = 0;
        panel->ClearAnimationQueue();
        panel->QueueAnimation(s_tasksOutro, 0, 1, static_cast<blSceneObject::EBl2DAnim_State>(0), 0xffffffff);
        blSingleton<blEffectManager>::Instance()->MakeButton(panel, BlHash("goals_btn"), BlHash("goals_btn_down"), this,
            &TodoHud::OnShowGoals, 0, nullptr, 0, 0, blEffectManager::kDefaultButtonSound);
    } else if (m_unknown7CC != 0) {
        m_unknown7CC = 0;
        panel->ClearAnimationQueue();
        panel->QueueAnimation(s_friendsOutro, 0, 1, static_cast<blSceneObject::EBl2DAnim_State>(0), 0xffffffff);
        blSingleton<blEffectManager>::Instance()->MakeButton(panel, BlHash("contacts_btn"), BlHash("contacts_btn_down"),
            this, &TodoHud::OnShowContacts, 0, nullptr, 0, 0, blEffectManager::kDefaultButtonSound);
        if (m_pCharacter != nullptr) {
            CustomizationManager* customization = blSingleton<CustomizationManager>::Instance();
            blObjComponent* component = m_pCharacter->GetComponent(kDecoratorComponent_Name);
            CharacterBase* character = component != nullptr ? static_cast<CharacterBase*>(component) : nullptr;
            customization->ClearCustomizationsForCharacter(character, nullptr);
        }
    }
    blNetworkManager* network = blSingleton<blNetworkManager>::Instance();
    if (m_pUnknown770->IsVisible(0) != 0) {
        EnableCarouselItems(m_pCarousel->GetContainer(), 1.0f);
        m_pUnknown770->SetVisible(0);
    }
    if (blSingleton<blNetworkManager>::Instance()->IsLoggedInGameCenter() == 0) {
        m_pGamecenterName->SetVisible(0);
        if (BlGetCurrentMarketType() == 1) {
            if (m_pSocialTop != nullptr) {
                m_pSocialTop->ShowBl2DSprite(BlHash("amazon_normal"), 0);
                m_pSocialTop->ShowBl2DSprite(BlHash("amazon_achievements_down"), 0);
                m_pSocialTop->HideBl2DSprite(BlHash("google_plus_normal"));
                m_pSocialTop->HideBl2DSprite(BlHash("google_plus_down"));
                m_pSocialTop->HideBl2DSprite(BlHash("google_achievements_normal"));
                m_pSocialTop->HideBl2DSprite(BlHash("google_achievements_down"));
                panel->HideBl2DSprite(BlHash("google_achievement_tab"));
                panel->HideBl2DSprite(BlHash("google_achievement_tab_active"));
                blSingleton<blEffectManager>::Instance()->DisableButton(panel, BlHash("google_achievement_tab"), 1);
                blSingleton<blEffectManager>::Instance()->DisableButton(m_pSocialTop,
                    BlHash("gamecentre_sign_in_btn"), 1);
                m_pSocialTop->HideBl2DSprite(BlHash("gamecentre_sign_in_btn"));
                m_pSocialTop->HideBl2DSprite(BlHash("gamecentre_sign_in_btn_down"));
                blSingleton<blEffectManager>::Instance()->EnableButton(m_pSocialTop, BlHash("amazon_normal"));
            }
        } else if (m_pSocialTop != nullptr) {
            m_pSocialTop->HideBl2DSprite(BlHash("amazon_down"));
            m_pSocialTop->HideBl2DSprite(BlHash("amazon_normal"));
            m_pSocialTop->ShowBl2DSprite(BlHash("google_plus_normal"), 0);
            m_pSocialTop->ShowBl2DSprite(BlHash("google_plus_down"), 0);
            m_pSocialTop->HideBl2DSprite(BlHash("google_achievements_normal"));
            m_pSocialTop->HideBl2DSprite(BlHash("google_achievements_down"));
            blSingleton<blEffectManager>::Instance()->EnableButton(m_pSocialTop, BlHash("google_plus_normal"));
            panel->HideBl2DSprite(BlHash("google_achievement_tab"));
            panel->HideBl2DSprite(BlHash("google_achievement_tab_active"));
            blSingleton<blEffectManager>::Instance()->DisableButton(panel, BlHash("google_achievement_tab"), 1);
        }
    } else {
        blSingleton<blEffectManager>::Instance()->DisableButton(m_pSocialTop, BlHash("gamecentre_sign_in_btn"), 1);
        if (BlGetCurrentMarketType() == 1) {
            m_pGamecenterName->SetText(" ", 0x80, __FILE__, __LINE__);
            blSingleton<blEffectManager>::Instance()->DisableButton(m_pSocialTop, BlHash("gamecentre_sign_in_btn"),
                1);
            m_pSocialTop->HideBl2DSprite(BlHash("gamecentre_sign_in_btn"));
            m_pSocialTop->HideBl2DSprite(BlHash("gamecentre_sign_in_btn_down"));
            m_pSocialTop->HideBl2DSprite(BlHash("google_plus_normal"));
            m_pSocialTop->HideBl2DSprite(BlHash("google_plus_down"));
            m_pSocialTop->HideBl2DSprite(BlHash("google_achievements_normal"));
            m_pSocialTop->HideBl2DSprite(BlHash("google_achievements_down"));
            panel->HideBl2DSprite(BlHash("google_achievement_tab"));
            panel->HideBl2DSprite(BlHash("google_achievement_tab_active"));
            blSingleton<blEffectManager>::Instance()->DisableButton(panel, BlHash("google_achievement_tab"), 1);
        } else {
            m_pGamecenterName->SetText(network->GetGameCenterName(), 0x80, __FILE__, __LINE__);
        }
        m_pGamecenterName->SetVisible(1);
        if (BlGetCurrentMarketType() == 1) {
            m_pSocialTop->ShowBl2DSprite(BlHash("amazon_normal"), 0);
            m_pSocialTop->ShowBl2DSprite(BlHash("amazon_achievements_down"), 0);
            m_pSocialTop->HideBl2DSprite(BlHash("google_plus_normal"));
            m_pSocialTop->HideBl2DSprite(BlHash("google_plus_down"));
            m_pSocialTop->HideBl2DSprite(BlHash("google_achievements_normal"));
            m_pSocialTop->HideBl2DSprite(BlHash("google_achievements_down"));
            panel->HideBl2DSprite(BlHash("google_achievement_tab"));
            panel->HideBl2DSprite(BlHash("google_achievement_tab_active"));
            blSingleton<blEffectManager>::Instance()->DisableButton(panel, BlHash("google_achievement_tab"), 1);
            blSingleton<blEffectManager>::Instance()->EnableButton(m_pSocialTop, BlHash("amazon_normal"));
        } else {
            m_pSocialTop->HideBl2DSprite(BlHash("amazon_down"));
            m_pSocialTop->HideBl2DSprite(BlHash("amazon_normal"));
            m_pSocialTop->HideBl2DSprite(BlHash("google_plus_normal"));
            m_pSocialTop->HideBl2DSprite(BlHash("google_plus_down"));
            blSingleton<blEffectManager>::Instance()->DisableButton(m_pSocialTop, BlHash("google_plus_normal"), 1);
            panel->ShowBl2DSprite(BlHash("google_achievement_tab"), 0);
            blSingleton<blEffectManager>::Instance()->EnableButton(panel, BlHash("google_achievement_tab"));
        }
    }
    if (blSingleton<blNetworkManager>::Instance()->IsLoggedInFb() == 0) {
        L_ShowFacebookSignIn(m_pSocialTop);
        m_pFacebookName->SetVisible(0);
    } else {
        blSingleton<blEffectManager>::Instance()->DisableButton(m_pSocialTop, BlHash("facebook_sign_in_btn"), 1);
        m_pFacebookName->SetText(network->GetFacebookName(), 0x80, __FILE__, __LINE__);
        m_pFacebookName->SetVisible(1);
    }
    CollapseTouchArea();
    ClearPage(0);
}

// 002b55b8: lays out the open active plate's goal lines (a check pops for a newly completed one) and sizes
// the plate; a completed or failed goal is cleared and the plate closes a second later.
void TodoHud::RefreshOpenActive(blEvent* event)
{
    if (m_activeGoal.name == static_cast<u32>(-1))
        return;
    ZFQuests* quests = blSingleton<EpisodeManager>::Instance()->GetQuestManager();
    m_refreshQueued = 0;
    if (m_activeState == 1 || m_activeState == 0) {
        m_pUnknown2F8->SetText(blSingleton<blStringManager>::Instance()->GetLocalizedString(m_activeGoal.title, 0x80),
            0x80, __FILE__, __LINE__);
        f32 y = 75.0f;
        u32 line = 0;
        f32 firstHeight = m_activeElements[0].pUnknown4->GetRealHeight();
        for (u32 i = 0; i < m_activeGoal.numGoals && line < 5; i++) {
            blQuestTodoGoal& goal = m_activeGoal.goals[i];
            if (goal.desc == nullptr || strncasecmp(goal.desc, "[Hidden]", 8) == 0)
                continue;
            int completed = quests->IsGoalCompleted(m_activeGoal.title, i);
            char text[0x80];
            L_GenerateGoalsString(text, 0x80, goal, m_activeGoal.name);
            m_activeElements[line].pUnknown0->SetText(text, 0x80, __FILE__, __LINE__);
            f32 textHeight = blSingleton<blRenderManager>::Instance()->GetTextHeight(m_activeElements[line].pUnknown0,
                static_cast<blTextAlign>(0));
            f32 width = m_activeElements[line].pUnknown0->GetRealWidth();
            int wasChecked = m_activeElements[line].pCheck->IsVisible(0);
            m_activeElements[line].pUnknown0->SetPosition(width / 2.0f + 40.0f,
                25.0f - y - textHeight / 2.0f + firstHeight / 2.0f);
            m_activeElements[line].pUnknown4->SetPosition(22.5f, 25.0f - y);
            m_activeElements[line].pCheck->SetVisible(completed);
            m_activeElements[line].pUnknown4->SetColour(BlColour_FromHexString("F3C903"), 0xffffffff);
            m_activeElements[line].pCheck->SetColour(BlColour_FromHexString("F3C903"), 0xffffffff);
            if (m_activeState == 0 && wasChecked == 0 && completed != 0) {
                m_activeElements[line].pCheck->SetScale(0.8f, 0.8f);
                blSingleton<blTweener>::Instance()
                    ->AddTween(m_activeElements[line].pCheck, 150, static_cast<blTweener::ETweenProgress_Style>(0))
                    ->TweenScaleX(1.25f)
                    ->TweenScaleY(1.25f)
                    ->WithCallback<TodoHud>(this, &TodoHud::CheckMarkAnimPartTwo, nullptr);
            }
            y += textHeight;
            line++;
        }
        y += 10.0f;
        if (line != 5)
            m_activeElements[line].pUnknown0->SetText("", 1, __FILE__, __LINE__);
        blVec2 dims = {280.0f, y};
        blSingleton<blTweener>::Instance()->RemoveTween(m_pUnknown300);
        blSingleton<blTweener>::Instance()->RemoveTween(m_pActiveButton);
        blSingleton<blTweener>::Instance()
            ->AddTween(m_pUnknown300, 200, static_cast<blTweener::ETweenProgress_Style>(0))
            ->TweenX(265.0f)
            ->TweenY(40.0f - y);
        if (m_activeState == 1) {
            blSingleton<blTweener>::Instance()
                ->AddTween(m_pActiveButton, 200, static_cast<blTweener::ETweenProgress_Style>(0))
                ->TweenDimensions(dims)
                ->TweenX(280.0f * 0.5f)
                ->TweenY(static_cast<f32>(static_cast<f64>(-y) * 0.5 + 25.0))
                ->WithCallback<TodoHud>(this, &TodoHud::OnOpenedActive, nullptr);
        } else {
            blSingleton<blTweener>::Instance()
                ->AddTween(m_pActiveButton, 200, static_cast<blTweener::ETweenProgress_Style>(0))
                ->TweenDimensions(dims)
                ->TweenX(280.0f * 0.5f)
                ->TweenY(static_cast<f32>(static_cast<f64>(-y) * 0.5 + 25.0));
        }
        if (m_activeGoal.expirySecs == -1 || m_activeGoal.expirySecs == 0)
            m_pUnknown304->SetText("", 0x80, __FILE__, __LINE__);
        if (m_activeCompleted != 0 || m_activeFailed != 0) {
            if (m_activeFailed == 0)
                m_pActiveButton->SetColour(0xffff0000, 0xffffffff);
            else
                m_pActiveButton->SetColour(0xff0000ff, 0xffffffff);
            blSingleton<blTimer>::Instance()->RemoveDelay(this, &TodoHud::OnTimerTick, nullptr);
            m_pUnknown304->SetText("", 0x80, __FILE__, __LINE__);
            m_activeGoal.name = static_cast<u32>(-1);
            blSingleton<EpisodeManager>::Instance()->SetCurrentQuestHash(0);
            m_activeCompleted = 0;
            m_activeFailed = 0;
            blSingleton<blTimer>::Instance()->RemoveDelay(this, &TodoHud::OnCloseActive, nullptr);
            blSingleton<blTimer>::Instance()->AddDelay(1000, this, &TodoHud::OnCloseActive, nullptr, 0);
        }
        RefreshTracking();
    } else {
        if (m_activeCompleted != 0 || m_activeFailed != 0) {
            if (event != nullptr) {
                m_activeGoal.name = static_cast<u32>(-1);
                blSingleton<EpisodeManager>::Instance()->SetCurrentQuestHash(0);
            }
            m_activeCompleted = 0;
            m_activeFailed = 0;
            RefreshActiveHud();
        }
        if (m_activeState == 4)
            RefreshActiveHud();
    }
}

// 002b69f0
void TodoHud::OnCloseActive(blEvent* event)
{
    if (m_activeState != 0 && m_activeState != 2)
        return;
    if (m_activeState != 2)
        m_unknown270 = 0;
    m_activeState = 2;
    blSingleton<blTimer>::Instance()->RemoveDelay(this, &TodoHud::OnCloseActive, nullptr);
    blSingleton<blEffectManager>::Instance()->RemoveButton(m_pActiveAmbient, BlHash("ambient"));
    blSingleton<blEffectManager>::Instance()->RemoveButton(m_pActiveAmbient, BlHash("ambient"));
    blSingleton<blEffectManager>::Instance()->RemoveButton(m_pActiveButton, 0xffffffff);
    m_pActiveButton->SetTouchable(0);
    for (int i = 0; i < 5; i++) {
        m_activeElements[i].pUnknown4->SetVisible(0);
        m_activeElements[i].pUnknown0->SetVisible(0);
    }
    m_pUnknown300->SetVisible(0);
    m_pUnknown2F8->SetVisible(0);
    m_pUnknown304->SetVisible(0);
    blVec2 dims = {75.0f, 50.0f};
    blSingleton<blTweener>::Instance()
        ->AddTween(m_pActiveButton, 200, static_cast<blTweener::ETweenProgress_Style>(0))
        ->TweenDimensions(dims)
        ->TweenX(dims.x * 0.5f)
        ->TweenY(0.0f)
        ->WithCallback(this, &TodoHud::OnClosedActive, nullptr);
    m_pActive->AdjustBounds(dims.x, dims.y);
}

// 002b6c34
void TodoHud::OnClosedActive(blEvent* event)
{
    blSingleton<blEffectManager>::Instance()->RemoveButton(m_pActiveAmbient, BlHash("ambient"));
    blSingleton<blEffectManager>::Instance()->RemoveButton(m_pActiveAmbient, BlHash("ambient"));
    blSingleton<blEffectManager>::Instance()->MakeButton(m_pActiveAmbient, BlHash("ambient"), BlHash("btn down"), this,
        &TodoHud::OnOpenActive, 0, nullptr, 0, 0, blEffectManager::kDefaultButtonSound);
    m_pActiveButton->SetColour(0xffffffff, 0xffffffff);
    m_activeState = 3;
    m_pUnknown2FC->SetVisible(1);
    RefreshActiveHud();
    if (m_activeGoal.name == 0xffffffff)
        HideActive();
    else if (m_unknown270 != 0)
        OnOpenActive(nullptr);
}

// 002ad4e0: a team plate refresh; the team list event is waited on once.
void TodoHud::ProcessTeamPlates(blEvent* event)
{
    if (event->m_type == 0x1bbc)
        blSingleton<blTeamManager>::Instance()->RemoveEventCallback(0x1bbc, this, &TodoHud::ProcessTeamPlates);
    if (m_unknown7CC != 0) {
        int tab = m_unknown7C0;
        ClearPage(0);
        m_unknown7CC = 1;
        m_unknown7BC = tab == 0;
        m_unknown7C0 = tab;
        PopulatePage();
    }
}

// 002b84f8: the reward type follows the hash; an item counts once.
void TodoHud::AddPendingCollectionData(u32 id, u32 hash, u32 count, DPlayer::EPlayerReward_Type type)
{
    if (BlHash("cash") == hash) {
        type = static_cast<DPlayer::EPlayerReward_Type>(1);
    } else if (BlHash("gold") == hash) {
        type = static_cast<DPlayer::EPlayerReward_Type>(2);
    } else if (BlHash("energy") == hash) {
        type = static_cast<DPlayer::EPlayerReward_Type>(0);
    } else if (BlHash("xp") == hash) {
        type = static_cast<DPlayer::EPlayerReward_Type>(3);
    } else if (BlHash("item") == hash) {
        type = static_cast<DPlayer::EPlayerReward_Type>(4);
        count = 1;
    }
    m_save.items[m_save.count].id = id;
    m_save.items[m_save.count].type = type;
    m_save.items[m_save.count].count = count;
    m_save.count++;
}

// 002b8634
void TodoHud::RemovePendingCollectionData(u32 id)
{
    for (u32 i = 0; i < m_save.count; i++) {
        if (m_save.items[i].id == id) {
            m_save.items.RemoveAt(i);
            m_save.count--;
            i--;
        }
    }
}

// 002b86b0
void TodoHud::ClearPendingCollectables()
{
    m_save.count = 0;
}

// 002b7394
void TodoHud::APITimeout(blEvent* event)
{
    m_pLoadingText->SetText("Request timed out. Try again later!", 0x80, __FILE__, __LINE__);
    ZFMultiplayer* multiplayer = blSingleton<ZFMultiplayer>::Instance();
    blSingleton<blTimer>::Instance()->RemoveDelay(this, &TodoHud::APITimeout, nullptr);
    multiplayer->RemoveEventCallback(0x1b58, this, m_apiCallback);
    m_pendingLeaderboard = nullptr;
    m_unknown147C = 1;
    m_apiCallback = nullptr;
    m_unknown1490 = 0;
    m_unknown1488 = 0;
    m_unknown148C = 0;
    m_unknown1484 = 0;
}

// 002a87d0: the typed name goes in the search field.
void TodoHud::TeamNameKeyboardDismissed(blEvent* event)
{
    const char* text = blSingleton<blKeyboardManager>::Instance()->GetLastKeyboardText();
    blSingleton<blKeyboardManager>::Instance()->RemoveEventCallback(0x515, this, &TodoHud::TeamNameKeyboardDismissed);
    BlStrCpy(m_searchName, text, 0x14);
    SetSearchText(m_searchName);
    blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(m_pSocialTop, BlHash("input_marker"),
        m_pSearchText);
}

// 002a8a20
void TodoHud::OnGroupInviteSuccess(blEvent* event)
{
    blSingleton<blPopup>::Instance()->ShowDebugPopup("D_ Invite", "D_ Success");
    blSingleton<ZFMultiplayer>::Instance()->RemoveEventCallback(0x1bc5, this, &TodoHud::OnGroupInviteSuccess);
    blSingleton<ZFMultiplayer>::Instance()->RemoveEventCallback(0x1bc4, this, &TodoHud::OnGroupInviteFailed);
}

// 002a8abc
void TodoHud::OnGroupInviteFailed(blEvent* event)
{
    blSingleton<blPopup>::Instance()->ShowDebugPopup("D_ Invite", "D_ Failure");
    blSingleton<ZFMultiplayer>::Instance()->RemoveEventCallback(0x1bc5, this, &TodoHud::OnGroupInviteSuccess);
    blSingleton<ZFMultiplayer>::Instance()->RemoveEventCallback(0x1bc4, this, &TodoHud::OnGroupInviteFailed);
}

// 002ad0c4: the player id comes in the user data.
void TodoHud::OnKickPlayer(blEvent* event)
{
    blSingleton<blTeamManager>::Instance()->KickPlayer(static_cast<u32>(reinterpret_cast<uintptr_t>(event->m_pUserData)));
    blSingleton<blTeamManager>::Instance()->AddEventCallback(0x1bc2, this, &TodoHud::OnMyTeamInfoUpdated, nullptr);
    blSingleton<blTimer>::Instance()->AddDelay(10, this, &TodoHud::ProcessTeamPlates, nullptr, 0);
}

// 002ad1e0
void TodoHud::OnLeaveTeam(blEvent* event)
{
    blSingleton<blTeamManager>::Instance()->LeaveTeam(0);
    blSingleton<blTeamManager>::Instance()->AddEventCallback(0x1bc2, this, &TodoHud::OnMyTeamInfoUpdated, nullptr);
    blSingleton<blTimer>::Instance()->AddDelay(10, this, &TodoHud::ProcessTeamPlates, nullptr, 0);
}

// 002b0d54: shows the incoming call of m_pCallData with its caller's head; picked up by touch or after 1.5 s.
void TodoHud::ShowCall()
{
    blSceneObject* main = m_panels[0]->GetScene();
    main->ClearAnimationQueue();
    main->SetAnimState(static_cast<blSceneObject::EBl2DAnim_State>(1), s_incomingCallAmbient, 0);
    if (m_unknown7D4 == 0) {
        HidePagesAndRefreshButtons();
        main->QueueAnimation(s_incomingCallIntro, 0, 1, static_cast<blSceneObject::EBl2DAnim_State>(0), 0xffffffff);
        u32 sound = BlHash("ZAMF_CbRadio.wav");
        blSingleton<blSoundManager>::Instance()->Play(sound, 0, 0);
        blSingleton<blSoundManager>::Instance()->PlaySoundOnFinish(sound, sound, 0);
    }
    main->SetTouchable(1);
    main->RemoveEventCallback(100, this, &TodoHud::OnPickUpCall);
    main->AddEventCallback(100, this, &TodoHud::OnPickUpCall, nullptr);
    blSingleton<blTimer>::Instance()->AddDelay(1500, this, &TodoHud::OnPickUpCall, nullptr, 0);
    // the caller's name is the chat tree's second text.
    const SZFQuestsElement* data = static_cast<const SZFQuestsElement*>(m_pCallData);
    const char* caller = "Unknown";
    bool named;
    if (data == nullptr || data->pTree == nullptr || data->pTree->text2 == nullptr ||
        BlStrnLen(data->pTree->text2, 0x20) == 0)
        named = false;
    else
        named = true;
    if (named)
        caller = data->pTree->text2;
    m_pCallTitle->SetText(blSingleton<blStringManager>::Instance()->GetLocalizedString(caller, 0x81), 0x20, __FILE__,
        __LINE__);
    m_pCallDescription->SetText(blSingleton<blStringManager>::Instance()->GetLocalizedString("Incoming call:", 0x80),
        0x80, __FILE__, __LINE__);
    HidePagesAndRefreshButtons();
    main->HideBl2DSprite(s_headBigboss);
    main->HideBl2DSprite(s_headHobo);
    main->HideBl2DSprite(s_headRed);
    main->HideBl2DSprite(s_headScavenger);
    main->HideBl2DSprite(s_headScientist);
    main->HideBl2DSprite(s_headViolet);
    main->HideBl2DSprite(s_headWuss);
    main->HideBl2DSprite(s_walkieTalkie);
    main->ShowBl2DSprite(s_walkieTalkieSmall, 0);
    u32 hash = BlHash(caller);
    if (BlHash("Violet") == hash) {
        main->ShowBl2DSprite(s_headViolet, 0);
    } else if (BlHash("Blitz") == hash) {
        main->ShowBl2DSprite(s_headBigboss, 0);
    } else if (BlHash("Dr. Dexter") == hash) {
        main->ShowBl2DSprite(s_headScientist, 0);
    } else if (BlHash("Seahorse") == hash) {
        main->ShowBl2DSprite(s_headHobo, 0);
    } else if (BlHash("Red") == hash) {
        main->ShowBl2DSprite(s_headRed, 0);
    } else if (BlHash("Raider") == hash) {
        main->ShowBl2DSprite(s_headScavenger, 0);
    } else if (BlHash("Teeter") == hash) {
        main->ShowBl2DSprite(s_headWuss, 0);
    } else {
        main->HideBl2DSprite(s_walkieTalkieSmall);
        main->ShowBl2DSprite(s_walkieTalkie, 0);
    }
    m_unknown7D4 = 1;
}

// 002b332c
void TodoHud::RefreshFacebook(blEvent* event)
{
    blNetworkManager* net = blSingleton<blNetworkManager>::Instance();
    if (net->GetFacebookName() != nullptr) {
        blSingleton<blEffectManager>::Instance()->DisableButton(m_pSocialTop, BlHash("facebook_sign_in_btn"), 1);
        m_pFacebookName->SetText(net->GetFacebookName(), 0x80, __FILE__, __LINE__);
        m_pFacebookName->SetVisible(1);
    }
}

// 002b4010
void TodoHud::OnMoreInfoPlateOutroComplete(blEvent* event)
{
    event->m_pSender->RemoveEventCallback(0x12e, this, &TodoHud::OnMoreInfoPlateOutroComplete);
    EnableCarouselItems(m_pCarousel->GetContainer(), 1.0f);
    m_pUnknown770->SetVisible(0);
    m_pCarousel->EnableCarousel();
}

// 002b445c
void TodoHud::OnQuitCancel(blEvent* event)
{
    if (m_ppUnknown11A8 != nullptr && *m_ppUnknown11A8 != nullptr) {
        (*m_ppUnknown11A8)->SetTouchable(1);
        blSingleton<blEffectManager>::Instance()->EnableButton(*m_ppUnknown11A8, BlHash("quit_episode_btn"));
    }
    if (blSingleton<EpisodeManager>::Instance()->GetCurrentScene() != nullptr)
        blSingleton<EpisodeManager>::Instance()->GetCurrentScene()->SetTouchable(1);
}

// 002b788c
void TodoHud::OnTeamAPIDataReady(blEvent* event)
{
    blSingleton<blTeamManager>::Instance()->RemoveEventCallback(0x1bc2, this, &TodoHud::OnTeamAPIDataReady);
    blSingleton<blTimer>::Instance()->AddDelay(100, this, &TodoHud::ProcessTeamPlates, nullptr, 0);
}

// 002b1f14: the carousel items fade in and their buttons work (fade 0 dims them to 0.1 and disables them).
void TodoHud::EnableCarouselItems(blSceneObject* container, f32 fade)
{
    if (m_tweening != 0)
        return;
    for (blSceneNode* node = container->GetNode()->GetFirstChild(); node != nullptr; node = node->GetNextSibling()) {
        if (fade != 0.0f) {
            blSingleton<blTweener>::Instance()
                ->AddTween(node->GetObject(), 400, static_cast<blTweener::ETweenProgress_Style>(0))
                ->TweenAlpha(1.0f)
                ->WithCallback<TodoHud>(this, &TodoHud::OnTweenComplete, nullptr);
            blSingleton<blEffectManager>::Instance()->EnableButton(node->GetObject(), BlHash("more_info_btn"));
            blSingleton<blEffectManager>::Instance()->EnableButton(node->GetObject(), BlHash("large_settings_btn"));
        } else {
            blSingleton<blTweener>::Instance()
                ->AddTween(node->GetObject(), 400, static_cast<blTweener::ETweenProgress_Style>(0))
                ->TweenAlpha(0.1f)
                ->WithCallback<TodoHud>(this, &TodoHud::OnTweenComplete, nullptr);
            blSingleton<blEffectManager>::Instance()->DisableButton(node->GetObject(), BlHash("more_info_btn"), 1);
            blSingleton<blEffectManager>::Instance()->DisableButton(node->GetObject(), BlHash("large_settings_btn"), 1);
        }
    }
    m_tweening = 1;
}

// 002ad984: the check mark of the given goal shows; hidden goals have no line.
void TodoHud::CompletedGoal(const blQuestTodoGoal* goal)
{
    if (m_activeGoal.name == static_cast<u32>(-1))
        return;
    u32 line = 0;
    for (u32 i = 0; i < m_activeGoal.numGoals && static_cast<int>(line) < 5; i++) {
        const blQuestTodoGoal* g = &m_activeGoal.goals[i];
        if (g->desc == nullptr || strncasecmp(g->desc, "[Hidden]", 8) == 0)
            continue;
        m_activeElements[line].pCheck->SetVisible(g == goal);
        line++;
    }
}

// 002b4ca0: the quit button works only once the list is scrolled down far enough.
void TodoHud::OnProgressScrolled(blEvent* event)
{
    if (event->m_type != 0x386 || m_ppUnknown11A8 == nullptr || event->m_pSender == nullptr)
        return;
    if ((*m_ppUnknown11A8)->GetPosition().y > 275.0f)
        blSingleton<blEffectManager>::Instance()->EnableButton(*m_ppUnknown11A8, BlHash("quit_episode_btn"));
    else
        blSingleton<blEffectManager>::Instance()->DisableButton(*m_ppUnknown11A8, BlHash("quit_episode_btn"), 0);
}

// 002b4e50
void TodoHud::OnActiveIntroduced(blEvent* event)
{
    blVec2 dims = {75.0f, 50.0f};
    blSingleton<blTweener>::Instance()
        ->AddTween(m_pActiveButton, 125, static_cast<blTweener::ETweenProgress_Style>(0))
        ->TweenDimensions(dims)
        ->TweenX(37.5f)
        ->WithCallback<TodoHud>(this, &TodoHud::OnActiveExpanded, nullptr);
    blSingleton<blTweener>::Instance()
        ->AddTween(m_pUnknown2FC, 125, static_cast<blTweener::ETweenProgress_Style>(0))
        ->TweenX(60.0f);
}

// 002b4f10: the expanded plate becomes a button that opens it.
void TodoHud::OnActiveExpanded(blEvent* event)
{
    blVec2 dims = m_pActiveButton->GetDims();
    m_pActive->AdjustBounds(dims.x, dims.y);
    blSingleton<blEffectManager>::Instance()->RemoveButton(m_pActiveAmbient, BlHash("ambient"));
    blSingleton<blEffectManager>::Instance()->RemoveButton(m_pActiveAmbient, BlHash("ambient"));
    blSingleton<blEffectManager>::Instance()->MakeButton(m_pActiveAmbient, BlHash("ambient"), BlHash("btn down"),
        this, &TodoHud::OnOpenActive, 0, nullptr, 0, 0, blEffectManager::kDefaultButtonSound);
    m_activeState = 3;
    if (m_unknown270 != 0)
        OnOpenActive(event);
}

// 002ad698
void TodoHud::ProcessTeam(blEvent* event)
{
    if (m_unknown7CC == 0)
        return;
    blSingleton<ZFMultiplayer>::Instance()->GetCharacterSummariesWithGroup(
        m_teamData);
    m_unknown7C4 = 1;
    blSingleton<ZFMultiplayer>::Instance()->AddEventCallback(0x1b5a, this, &TodoHud::PlayerInfoAvailable, nullptr);
    blSingleton<blTimer>::Instance()->RemoveDelay(this, &TodoHud::ProcessTeamPlates, nullptr);
    blSingleton<blTimer>::Instance()->AddDelay(10, this, &TodoHud::ProcessTeamPlates, nullptr, 0);
    m_unknown7BC = 1;
}

// 002b7564
void TodoHud::LeaderBoardTeamsReady(blEvent* event)
{
    blSingleton<ZFMultiplayer>::Instance()->RemoveEventCallback(0x1bc2, this, &TodoHud::LeaderBoardTeamsReady);
    blSingleton<blTimer>::Instance()->RemoveDelay(this, &TodoHud::PopulateLeaderboardTab, nullptr);
    blSingleton<blTimer>::Instance()->AddDelay(100, this, &TodoHud::PopulateLeaderboardTab, nullptr, 0);
}

// 002b7788: the rankings go to the array of the board shown.
void TodoHud::OnLeaderboardAPIDataReady(blEvent* event)
{
    m_unknown147C = 1;
    APIDataReturned(7000);
    m_apiDone = 0;
    ZFEventManager* events = blSingleton<ZFEventManager>::Instance();
    blMutableArray<ZFEventManager::SEventRanking>* rankings = &m_rankings1430;
    if (m_leaderboard == 1)
        rankings = &m_rankings143C;
    if (m_leaderboard == 2)
        rankings = &m_rankings1454;
    rankings->RemoveAllItems();
    blMutableArray<ZFEventManager::SEventRanking>* recent = events->GetRecentRankingQueryList();
    for (u32 i = 0; i < recent->GetNumItems(); i++)
        rankings->PushBack((*recent)[i]);
    m_pendingLeaderboard = &TodoHud::PopulateLeaderboardTab;
}

// 00410654: the single entry global ranking was asked for again once.
static bool s_leaderboardRetried;

// 002a394c: fills the carousel with the shown leaderboard: players (with the first one's character) or teams.
void TodoHud::PopulateLeaderboardTab(blEvent* event)
{
    if (m_unknown7B8 == 0)
        return;
    for (u32 i = 0; i < m_teamPlateCount; i++) {
        if (m_teamPlates[i].pScene != nullptr) {
            blSingleton<blObjectManager>::Instance()->PrepareToDelete(m_teamPlates[i].pScene);
            m_teamPlates[i].pScene = nullptr;
        }
        BlMemZero(&m_teamPlates[i], sizeof(STeamPlate));
    }
    m_pCarousel->Clear(0);
    m_panels[0]->GetScene()->HideBl2DSprite(BlHash("friend_character_marker"));
    m_teamPlateCount = 0;
    ZFMultiplayer* multiplayer = blSingleton<ZFMultiplayer>::Instance();
    // unused: a cleared ranking
    ZFEventManager::SEventRanking empty;
    BlMemZero(&empty, sizeof(empty));
    m_pCarousel->SetSpaceBetweenItems(32.0f);
    u32 self = BlHash(blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetUUID());
    blMutableArray<ZFEventManager::SEventRanking>* rankings = &m_rankings1430;
    blMutableArray<ZFEventManager::SGroupRanking>* groupRankings = nullptr;
    if (m_leaderboard == 1) {
        if (m_globalTeams == 0)
            rankings = &m_rankings143C;
        else
            groupRankings = &m_groupRankings;
    }
    if (m_leaderboard == 2) {
        rankings = &m_rankings1454;
        bool retry;
        if (m_rankings1454.GetNumItems() == 1 && s_leaderboardRetried != true)
            retry = true;
        else
            retry = false;
        if (retry) {
            s_leaderboardRetried = true;
            RequestLeaderboardData(2);
            return;
        }
    }
    s_leaderboardRetried = false;
    m_pCarousel->RemoveEventCallback(0x384, this, &TodoHud::OnSelectContact);
    m_pCarousel->RemoveEventCallback(0x384, this, &TodoHud::OnSelectTeamPlate);
    if (groupRankings == nullptr) {
        u32 count = rankings->GetNumItems();
        for (u32 i = 0; i < count; i++) {
            ZFEventManager::SEventRanking ranking;
            memcpy(&ranking, &(*rankings)[i], sizeof(ranking));
            const CharacterBase::SCustomization* customization = nullptr;
            u32 level = 0;
            u32 weapon = 0;
            u32 hash;
            if (BlHash(ranking.playerID) == self) {
                bool named;
                if (blSingleton<blNetworkManager>::Instance()->GetGameCenterName() == nullptr ||
                    BlStrLen(blSingleton<blNetworkManager>::Instance()->GetGameCenterName()) == 0)
                    named = false;
                else
                    named = true;
                if (named) {
                    BlStrCpy(ranking.name, blSingleton<blNetworkManager>::Instance()->GetGameCenterName(),
                        sizeof(ranking.name));
                } else {
                    if (blSingleton<blNetworkManager>::Instance()->GetFacebookName() == nullptr ||
                        BlStrLen(blSingleton<blNetworkManager>::Instance()->GetFacebookName()) == 0)
                        named = false;
                    else
                        named = true;
                    if (named)
                        BlStrCpy(ranking.name, blSingleton<blNetworkManager>::Instance()->GetFacebookName(),
                            sizeof(ranking.name));
                    else
                        BlStrCpy(ranking.name, "You", sizeof(ranking.name));
                }
                u32 colour = BlColour_FromHexString("31F2B5");
                CharacterBase* character = blSingleton<EpisodeManager>::Instance()->GetPlayer()->As<CharacterBase>(
                    nullptr);
                level = static_cast<u32>(character->GetAttributeValue(ICharacter::kAttributeLevel));
                // an inline copy of GetCustomiztions
                customization = character->GetCustomiztions();
                weapon = blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetShownWeaponID();
                hash = self;
                STeamPlate* plate = CreateTeamPlate(5, nullptr, ranking, i, hash, colour);
                m_pCarousel->AddItem(plate->pScene);
            } else {
                u32 colour = 0xffffffff;
                hash = BlHash(ranking.playerID);
                const ZFMultiplayer::SMPPlayerData* data = multiplayer->GetFriendDataByUUIDHash(hash);
                if (data != nullptr) {
                    BlStrCpy(ranking.name, data->displayName, sizeof(ranking.name));
                    level = static_cast<u32>(data->available);
                    customization = &data->customization;
                    weapon = data->weapon;
                }
                STeamPlate* plate = CreateTeamPlate(5, nullptr, ranking, i, hash, colour);
                m_pCarousel->AddItem(plate->pScene);
            }
            if (i == 0 && customization != nullptr) {
                m_teamPlates[0].pScene->SetFade(0.0f);
                DisplayCharacter(m_pCharacter, level, customization, weapon);
            }
        }
        m_pCarousel->AddEventCallback(0x384, this, &TodoHud::OnSelectTeamPlate, nullptr);
    } else {
        u32 count = groupRankings->GetNumItems();
        for (u32 i = 0; i < count; i++) {
            ZFEventManager::SGroupRanking rank;
            memcpy(&rank, &(*groupRankings)[i], sizeof(rank));
            const ZFMultiplayer::SGroup* group = blSingleton<ZFMultiplayer>::Instance()->GetCachedGroup(rank.name);
            u32 colour = 0xffffffff;
            if (group != nullptr) {
                // only the name, score and rank are set in the original
                ZFEventManager::SEventRanking ranking;
                BlMemZero(&ranking, sizeof(ranking));
                ranking.rank = rank.rank;
                ranking.score = rank.score;
                BlStrCpy(ranking.name, rank.name, sizeof(ranking.name));
                STeamPlate* plate = CreateTeamPlate(0, group, ranking, i, 0, colour);
                m_pCarousel->AddItem(plate->pScene);
            }
        }
    }
    m_pCarousel->SetParentAsHudElement(1);
    blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(m_panels[0]->GetScene(),
        BlHash("friends_box_marker"), m_pCarousel->GetContainer());
}

// 002ad57c: one of the ten team members arrived: the plates are rebuilt.
void TodoHud::PlayerInfoAvailable(blEvent* event)
{
    const u8* player = static_cast<const u8*>(event->m_pUserData);
    if (player == nullptr)
        return;
    for (int i = 0; i < 10; i++) {
        if (BlHash(m_teamData.members[i].name) !=
            BlHash(reinterpret_cast<const char*>(player + 0x20)))
            continue;
        m_unknown7C4 = 0;
        blSingleton<ZFMultiplayer>::Instance()->RemoveEventCallback(0x1b5a, this, &TodoHud::PlayerInfoAvailable);
        blSingleton<blTimer>::Instance()->RemoveDelay(this, &TodoHud::ProcessTeamPlates, nullptr);
        blSingleton<blTimer>::Instance()->AddDelay(250, this, &TodoHud::ProcessTeamPlates, nullptr, 0);
        return;
    }
}

// 002b64b0: the active goal's time left, refreshed about every second.
void TodoHud::OnTimerTick(blEvent* event)
{
    if (m_activeGoal.expirySecs == -1 || m_activeGoal.expirySecs == 0) {
        m_pUnknown304->SetText("", 0x80, __FILE__, __LINE__);
        return;
    }
    void* quests = blSingleton<EpisodeManager>::Instance()->GetQuestManager()->GetQuestHandle();
    u32 seconds = static_cast<u32>(
        BlQuests_SecondsUntilExpiry(quests, &m_activeGoal));
    if (seconds == 0xffffffff || seconds == 0) {
        m_pUnknown304->SetText("", 0x80, __FILE__, __LINE__);
        return;
    }
    blSingleton<blTimer>::Instance()->AddDelay(999, this, &TodoHud::OnTimerTick, nullptr, 0);
    char text[0x80];
    BlSecondsDurationInFriendlySuperShort(text, 0x80, seconds);
    m_pUnknown304->SetText(text, 0x80, __FILE__, __LINE__);
}

// 002b1dfc
void TodoHud::OnHideUpdate(blEvent* event)
{
    blSceneObject* panel = m_panels[0]->GetScene();
    panel->ClearAnimationQueue();
    panel->SetAnimState(static_cast<blSceneObject::EBl2DAnim_State>(1), s_menuAmbient, 0);
    panel->QueueAnimation(s_tasksUpdateOutro, 0, 1, static_cast<blSceneObject::EBl2DAnim_State>(0), 0xffffffff);
    panel->SetTouchable(1);
    blSingleton<blEffectManager>::Instance()->RemoveButton(panel, BlHash("generic_btn"));
    m_unknown7D0 = 0;
    blSingleton<blTimer>::Instance()->RemoveDelay(this, &TodoHud::ProcessQueue, nullptr);
    blSingleton<blTimer>::Instance()->AddDelay(500, this, &TodoHud::ProcessQueue, nullptr, 0);
}

// 002ac7e4
void TodoHud::OnFindTeamSelected(blEvent* event)
{
    if (blSingleton<blTeamManager>::Instance()->IsTeamsDisabled() != 0) {
        blSingleton<blPopup>::Instance()->ShowOKPopup(
            blSingleton<blStringManager>::Instance()->GetLocalizedString("Unavailable", 0x81),
            blSingleton<blStringManager>::Instance()->GetLocalizedString("Teams are currently unavailable.", 0x81));
    } else if (blSingleton<EpisodeManager>::Instance()->IsTutorialEpisode() != 0) {
        blSingleton<blPopup>::Instance()->ShowOKPopup(
            blSingleton<blStringManager>::Instance()->GetLocalizedString("Unavailable", 0x81),
            blSingleton<blStringManager>::Instance()->GetLocalizedString(
                "You can\xe2\x80\x99t join teams yet. Keep playing!", 0x81));
    } else {
        blSingleton<ZFMultiplayer>::Instance()->AddEventCallback(0x1bbe, this, &TodoHud::OnTeamListDataAvailable,
            nullptr);
        blSingleton<ZFMultiplayer>::Instance()->RandomGroupSet(1, 9, 10);
    }
}

// 002af87c: calls go first; an update whose first shown goal is already done is skipped.
void TodoHud::ProcessQueue(blEvent* event)
{
    SQueuedItem item;
    if (m_calls.GetNumItems() != 0) {
        item = *m_calls.Peek();
    } else {
        if (m_queue.GetNumItems() == 0)
            return;
        item = *m_queue.Peek();
    }
    if (item.type == 2) {
        SZFQuestsElement* chat = const_cast<SZFQuestsElement*>(static_cast<const SZFQuestsElement*>(item.pData));
        if (blSingleton<EpisodeManager>::Instance()->GetQuestManager()->IsChatValid(chat) != 0) {
            m_pCallData = item.pData;
            ShowCall();
            m_callCallback = item.callback;
        }
        m_calls.Pop();
        return;
    }
    const blQuestTodoGroup* group = static_cast<const blQuestTodoGroup*>(item.pData);
    if (item.type == 0) {
        ShowUpdate(group, 1, 0);
    } else if (item.type == 1) {
        f32 shown = 0.0f;
        u32 i = 0;
        while (i < group->numGoals && shown < 3.0f) {
            if (strstr(group->goals[i].desc, "HIDDEN") != nullptr) {
                i++;
                continue;
            }
            void* quests = blSingleton<EpisodeManager>::Instance()->GetQuestManager()->GetQuestHandle();
            if (BlQuests_GetGoalState(quests, group, &group->goals[i]) == 2) {
                m_queue.Pop();
                ProcessQueue(nullptr);
                return;
            }
            shown = shown + 1.0f;
            break;
        }
        ShowUpdate(group, 0, 0);
    } else if (item.type == 4) {
        QueueAchievemnt(const_cast<AchievementManager::SAchievementData*>(
            static_cast<const AchievementManager::SAchievementData*>(item.pData)));
    }
    m_queue.Pop();
}

// 002ad270: the found teams; their ranks for the current event are asked for, then the plates are made.
void TodoHud::OnTeamListDataAvailable(blEvent* event)
{
    blSingleton<ZFMultiplayer>::Instance()->RemoveEventCallback(0x1bc2, this, &TodoHud::OnTeamListDataAvailable);
    blSingleton<ZFMultiplayer>::Instance()->RemoveEventCallback(0x1bc3, this, &TodoHud::OnTeamNotFound);
    blSingleton<ZFMultiplayer>::Instance()->RemoveEventCallback(0x1bbe, this, &TodoHud::OnTeamListDataAvailable);
    blSingleton<ZFMultiplayer>::Instance()->RemoveEventCallback(0x1bc1, this, &TodoHud::OnTeamListDataAvailable);
    blSingleton<ZFMultiplayer>::Instance()->RemoveEventCallback(0x1bc3, this, &TodoHud::OnTeamNotFound);
    if (event == nullptr || event->m_pUserData == nullptr)
        return;
    ZFEventManager::SEvent* current = blSingleton<ZFEventManager>::Instance()->GetActiveEventData();
    if (current == nullptr)
        current = blSingleton<ZFEventManager>::Instance()->GetMostRecentEvent();
    blMutableArray<ZFMultiplayer::SGroup>* groups =
        static_cast<blMutableArray<ZFMultiplayer::SGroup>*>(event->m_pUserData);
    m_unknown7DC = 0;
    for (u32 i = 0; i < groups->GetNumItems() && i < 64; i++) {
        // faithful: a match clears the same flag again
        if (BlHash((*groups)[i].name) == BlHash(m_searchName))
            m_unknown7DC = 0;
        if (current != nullptr) {
            char id[128];
            BlStrPrintf(__FILE__, __LINE__, id, sizeof(id), "%u", current->id);
            blSingleton<ZFMultiplayer>::Instance()->GetGroupRankForEvent((*groups)[i].name, id);
        }
    }
    // faithful: the event type is passed as the user data
    blSingleton<blTimer>::Instance()->AddDelay(10, this, &TodoHud::ProcessTeamPlates,
        reinterpret_cast<void*>(static_cast<uintptr_t>(event->m_type)), 0);
}

// 002aff1c: shows a finished achievement now when nothing else is shown, else queues it; its rewards are saved.
void TodoHud::QueueAchievemnt(AchievementManager::SAchievementData* data)
{
    blSceneObject* main = m_panels[0]->GetScene();
    if (m_unknown7D4 == 0 && m_unknown7D0 == 0) {
        RemovePendingCollectionData(data->id);
        for (u32 i = 0; i < data->numRewards; i++)
            AddPendingCollectionData(data->id, 0, data->rewards[i].amount, data->rewards[i].type);
        main->ClearAnimationQueue();
        main->SetTouchable(1);
        main->SetAnimState(static_cast<blSceneObject::EBl2DAnim_State>(1), s_tasksUpdateAmbient, 0);
        if (m_unknown7D0 == 0) {
            HidePagesAndRefreshButtons();
            main->QueueAnimation(s_tasksUpdateIntro, 0, 1, static_cast<blSceneObject::EBl2DAnim_State>(0), 0xffffffff);
        }
        blSingleton<blTimer>::Instance()->RemoveDelay(this, &TodoHud::OnHideUpdate, nullptr);
        m_pProgressBar->SetVisible(0);
        m_pProgressText->SetVisible(0);
        m_pUpdateDescription->SetVisible(0);
        main->HideBl2DSprite(BlHash("back_bar"));
        main->HideBl2DSprite(BlHash("new_goal_notice"));
        main->HideBl2DSprite(BlHash("complete_icon"));
        main->HideBl2DSprite(BlHash("pop_out_glow"));
        m_pUpdateTitle->SetText(
            blSingleton<blStringManager>::Instance()->GetLocalizedString(data->name, 0x80), 0x80, __FILE__, __LINE__);
        main->ShowBl2DSprite(BlHash("generic_btn"), 0);
        main->ShowBl2DSprite(BlHash("generic_btn_down"), 0);
        main->ShowBl2DSprite(BlHash("complete_text_marker"), 0);
        main->RemoveEventCallback(100, this, &TodoHud::OnTouchCollectAchievement);
        main->AddEventCallback(100, this, &TodoHud::OnTouchCollectAchievement, data);
        blSingleton<blTimer>::Instance()->RemoveDelay(this, &TodoHud::OnTouchCollectAchievement, nullptr);
        // collects by itself after 3 minutes
        blSingleton<blTimer>::Instance()->AddDelay(180000, this, &TodoHud::OnTouchCollectAchievement, data, 0);
        m_unknown7D0 = 1;
        m_pUnknown1C4 = blSceneObject::CreateAsSprite(data->icon, kZAMF_UIMaterial, GetAtlasForDevice("ui.blta"));
        m_pUnknown1C4->SetPosition(m_pUnknown1C4->GetRealWidth() / 2.0f, m_pUnknown1C4->GetRealHeight() / 2.0f);
        m_pUnknown1C4->FlipY();
        m_pUnknown1C4->SetPersistent(1);
        blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(main, BlHash("update_icon"),
            m_pUnknown1C4);
    } else {
        SQueuedItem item;
        item.type = 4;
        item.pData = data;
        item.callback.Clear();
        EnqueueTodoItem(item);
        for (u32 i = 0; i < data->numRewards; i++)
            AddPendingCollectionData(data->id, 0, data->rewards[i].amount, data->rewards[i].type);
    }
}

// 002b3ec0: the back button plays the plate's outro once; the outro end restores the list.
void TodoHud::OnHideMoreInfoPlate(blEvent* event)
{
    if (static_cast<bl2dSceneSpriteEvent*>(event)->m_sprite != BlHash("back_btn"))
        return;
    if (m_pUnknown770->IsAnimating(BlHash("friend outro")) != 0 || m_pUnknown770->IsAnimating(BlHash("outro")) != 0)
        return;
    if (m_unknown7CC != 0)
        m_pUnknown770->QueueAnimation(BlHash("friend outro"), 0, 1, static_cast<blSceneObject::EBl2DAnim_State>(0),
            0xffffffff);
    else if (m_unknown7AC != 0)
        m_pUnknown770->QueueAnimation(BlHash("outro"), 0, 1, static_cast<blSceneObject::EBl2DAnim_State>(0),
            0xffffffff);
    m_pUnknown770->AddEventCallback(0x12e, this, &TodoHud::OnMoreInfoPlateOutroComplete, nullptr);
}

// 002a2c60: the invited group is copied and shown on the contacts page.
void TodoHud::ShowInviteGroup(blEvent* event)
{
    m_unknown7BC = 1;
    memcpy(&m_teamData, blSingleton<ZFMultiplayer>::Instance()->GetCachedGroup(m_unknown1890), sizeof(m_teamData));
    if (m_unknown7CC == 0)
        OnShowContacts(nullptr);
    if (m_unknown7CC == 0) {
        blSingleton<blTimer>::Instance()->RemoveDelay(this, &TodoHud::InviteCallBack, nullptr);
        blSingleton<blTimer>::Instance()->AddDelay(250, this, &TodoHud::InviteCallBack, nullptr, 0);
    } else {
        ClearPage(0);
        m_unknown7CC = 1;
        m_unknown7BC = 1;
        PopulatePage();
    }
}

// the character clone of a contact is dropped with its weapon sprites (inline in SlideOutCompleteCallBack and
// ClearAll).
static void L_ReleaseCharacter(TodoHud* hud)
{
    if (hud->m_pUnknown240 == nullptr)
        return;
    blRenderManager* render = blSingleton<blRenderManager>::Instance();
    blSceneObject* object = hud->m_pCharacter->GetSceneObject();
    object->ClearAnimationQueue();
    zamf::SEquipmentComponent* equipment =
        static_cast<EquipmentComponent*>(hud->m_pUnknown240->GetComponent(kEquipmentComponent_Name))->GetAttributes();
    zamf::SWeaponsComponent* weapon =
        static_cast<WeaponComponent*>(hud->m_pUnknown240->GetComponent(kWeaponComponent_Name))->GetAttributes();
    if (weapon->unknown10 != 0) {
        blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(object, weapon->unknown10, nullptr);
        object->HideBl2DSprite(weapon->unknown10);
    }
    if (equipment->unknown00 != 0) {
        blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(object, equipment->unknown00, nullptr);
        object->HideBl2DSprite(equipment->unknown00);
    }
    hud->m_pUnknown240->ClearLocked();
    hud->m_pUnknown240->Recycle();
    hud->m_pUnknown240 = nullptr;
    render->ClearTextureAtlas(kZAMF_TemporaryAtlas, 1);
    if (hud->m_pUnknown23C != nullptr) {
        blSingleton<blObjectManager>::Instance()->PrepareToDelete(hud->m_pUnknown23C);
        hud->m_pUnknown23C = nullptr;
    }
    hud->m_pUnknown23C = nullptr;
}

// 002b180c
void TodoHud::SlideOutCompleteCallBack(blEvent* event)
{
    static_cast<blSceneObject*>(event->m_pSender)->SetVisible(0);
    m_panels[0]->GetScene()->HideBl2DSprite(BlHash("friend_character_marker"));
    L_ReleaseCharacter(this);
}

// 002b120c: the call is picked up once nothing else is on screen; retried every 1.5 s.
void TodoHud::OnPickUpCall(blEvent* event)
{
    blSingleton<blTimer>::Instance()->RemoveDelay(this, &TodoHud::OnPickUpCall, nullptr);
    blSingleton<blTimer>::Instance()->AddDelay(1500, this, &TodoHud::OnPickUpCall, nullptr, 0);
    EpisodeManager* episode = blSingleton<EpisodeManager>::Instance();
    zfChatController* chat = blSingleton<zfChatController>::Instance();
    if (chat->IsActive(1) != 0 || episode->IsEnemyTouchIgnored() != 0 || episode->IsInBetweenScenes() != 0 ||
        episode->IsInFullScreenUI() != 0)
        return;
    if (blSingleton<blPopup>::Instance()->IsActive() != 0)
        return;
    if (episode->GetPlayer()->GetSaveData()->unknownD0 == 0 || chat->IsLevelUpQueued() != 0)
        return;
    if (episode->GetCurrentScene()->GetFade() > 0.0f)
        return;
    if (blSingleton<zfCombatController>::Instance()->IsActive() != 0) {
        blSingleton<zfCombatController>::Instance()->RequestShutdown();
        return;
    }
    blSingleton<blTimer>::Instance()->RemoveDelay(this, &TodoHud::OnPickUpCall, nullptr);
    if (m_pCallData == nullptr)
        return;
    m_panels[0]->GetScene()->RemoveEventCallback(100, this, &TodoHud::OnPickUpCall);
    if (m_callCallback.Exists()) {
        blEvent call;
        call.m_pUserData = const_cast<void*>(m_pCallData);
        m_callCallback.Call(&call);
        m_pCallData = nullptr;
    } else {
        DismissCall();
    }
}

// 002a2d60: the invite popup shows once both the team (0x1bc2) and the inviter (0x1b59) data arrived.
void TodoHud::InviteCallBack(blEvent* event)
{
    ZFMultiplayer* multiplayer = blSingleton<ZFMultiplayer>::Instance();
    blStringManager* strings = blSingleton<blStringManager>::Instance();
    blPopup* popup = blSingleton<blPopup>::Instance();
    if (event != nullptr) {
        if (event->m_type == 0x1bc2) {
            const ZFMultiplayer::SGroup* group = static_cast<const ZFMultiplayer::SGroup*>(event->m_pUserData);
            bool match;
            if (group != nullptr && BlHash(group->name) == BlHash(m_unknown1890))
                match = true;
            else
                match = false;
            if (match) {
                m_unknown18B8 = 1;
                multiplayer->RemoveEventCallback(0x1bc2, this, &TodoHud::InviteCallBack);
            }
        } else if (event->m_type == 0x1b59) {
            const ZFMultiplayer::SGroup* group = static_cast<const ZFMultiplayer::SGroup*>(event->m_pUserData);
            bool match;
            if (group != nullptr &&
                (group->hash == BlHash(m_unknown1868) || BlHash(group->name) == BlHash(m_unknown1868)))
                match = true;
            else
                match = false;
            if (match) {
                m_unknown18BC = 1;
                multiplayer->RemoveEventCallback(0x1b59, this, &TodoHud::InviteCallBack);
            }
        }
    }
    if (m_unknown18BC != 0 && m_unknown18B8 != 0) {
        blPopup::PopUpInformation info;
        BlStrCpy(info.title, strings->GetLocalizedString("Team Invite", 0x81), 0x80);
        blSingleton<blStringManager>::Instance()->RemoveString(BlHash("team_name"));
        blSingleton<blStringManager>::Instance()->AddString(BlHash("team_name"), m_unknown1890, 0);
        BlStrCpy(info.text,
            strings->GetLocalizedString(
                "You have been invited to %team_name%, Press Accept to view the team now", 0x81),
            0x80);
        blPopup::SetOption1Callback(&info, this, &TodoHud::ShowInviteGroup, nullptr);
        popup->ShowPopup(static_cast<blPopup::EPopUpType>(1), &info);
    }
}

// 002a8ea8
void TodoHud::OnExpandTeamInfo(blEvent* event)
{
    if (blSingleton<blTeamManager>::Instance()->IsTeamsDisabled() != 0) {
        blSingleton<blPopup>::Instance()->ShowOKPopup(
            blSingleton<blStringManager>::Instance()->GetLocalizedString("Unavailable", 0x81),
            blSingleton<blStringManager>::Instance()->GetLocalizedString("Teams are currently unavailable.", 0x81));
    } else if (blSingleton<EpisodeManager>::Instance()->IsTutorialEpisode() != 0) {
        blSingleton<blPopup>::Instance()->ShowOKPopup(
            blSingleton<blStringManager>::Instance()->GetLocalizedString("Unavailable", 0x81),
            blSingleton<blStringManager>::Instance()->GetLocalizedString(
                "You can\xe2\x80\x99t join teams yet. Keep playing!", 0x81));
    } else {
        BlMemZero(&m_teamData, sizeof(m_teamData));
        if (event->m_pUserData != nullptr) {
            memcpy(&m_teamData, event->m_pUserData, sizeof(m_teamData));
            ProcessTeam(nullptr);
            m_unknown7B8 = 0;
            m_unknown7C0 = 0;
            m_unknown7BC = 1;
        }
    }
}

// 002b6868
void TodoHud::HideActive()
{
    if (m_activeState != 3)
        return;
    blSingleton<blTweener>::Instance()
        ->AddTween(m_pActiveButton, 125, static_cast<blTweener::ETweenProgress_Style>(0))
        ->TweenDimensions(blVec2{25.0f, 50.0f})
        ->TweenX(12.5f)
        ->WithCallback<TodoHud>(this, &TodoHud::OnActiveCollapsed, nullptr);
    blSingleton<blTweener>::Instance()
        ->AddTween(m_pUnknown2FC, 125, static_cast<blTweener::ETweenProgress_Style>(0))
        ->TweenX(0.0f);
    blSingleton<blEffectManager>::Instance()->RemoveButton(m_pActiveAmbient, BlHash("ambient"));
    blSingleton<blEffectManager>::Instance()->RemoveButton(m_pActiveAmbient, BlHash("ambient"));
    blSingleton<blEffectManager>::Instance()->RemoveButton(m_pActiveButton, 0xffffffff);
}

// 002b790c: runs what the api callbacks left for the main thread.
void TodoHud::Update()
{
    if (m_apiDone != 0 && m_pendingPopulate != nullptr) {
        (this->*m_pendingPopulate)(nullptr);
        m_pendingPopulate = nullptr;
        m_apiDone = 0;
    }
    if (m_unknown147C != 0 && m_pendingLeaderboard != nullptr) {
        (this->*m_pendingLeaderboard)(nullptr);
        m_pendingLeaderboard = nullptr;
    }
    if (m_refreshFacebook != 0) {
        RefreshFacebook(nullptr);
        m_refreshFacebook = 0;
    }
    if (m_refreshGamecenter != 0) {
        RefreshGamecenter(&m_refreshEvent);
        m_refreshGamecenter = 0;
    }
}

// 002b2cd8: the game center (amazon or google play) buttons after a sign in (0x193) or sign out (0x194).
void TodoHud::RefreshGamecenter(blNetworkEvent* event)
{
    blNetworkManager* network = blSingleton<blNetworkManager>::Instance();
    blSceneObject* panel = m_panels[0]->GetScene();
    blEffectManager* effects;
    if (event->m_type == 0x193) {
        blSingleton<blEffectManager>::Instance()->DisableButton(m_pSocialTop, BlHash("gamecentre_sign_in_btn"), 1);
        if (BlGetCurrentMarketType() == 1) {
            m_pGamecenterName->SetText(" ", 0x80, __FILE__, __LINE__);
            blSingleton<blEffectManager>::Instance()->DisableButton(m_pSocialTop, BlHash("gamecentre_sign_in_btn"),
                1);
            m_pSocialTop->HideBl2DSprite(BlHash("gamecentre_sign_in_btn"));
            m_pSocialTop->HideBl2DSprite(BlHash("gamecentre_sign_in_btn_down"));
            m_pSocialTop->HideBl2DSprite(BlHash("google_plus_normal"));
            m_pSocialTop->HideBl2DSprite(BlHash("google_plus_down"));
            m_pSocialTop->HideBl2DSprite(BlHash("google_achievements_normal"));
            m_pSocialTop->HideBl2DSprite(BlHash("google_achievements_down"));
            panel->HideBl2DSprite(BlHash("google_achievement_tab"));
            panel->HideBl2DSprite(BlHash("google_achievement_tab_active"));
            blSingleton<blEffectManager>::Instance()->DisableButton(panel, BlHash("google_achievement_tab"), 1);
        } else {
            m_pGamecenterName->SetText(network->GetGameCenterName(), 0x80, __FILE__, __LINE__);
        }
        m_pGamecenterName->SetVisible(1);
        if (BlGetCurrentMarketType() != 1) {
            m_pSocialTop->HideBl2DSprite(BlHash("amazon_down"));
            m_pSocialTop->HideBl2DSprite(BlHash("amazon_normal"));
            m_pSocialTop->HideBl2DSprite(BlHash("google_plus_normal"));
            m_pSocialTop->HideBl2DSprite(BlHash("google_plus_down"));
            blSingleton<blEffectManager>::Instance()->DisableButton(m_pSocialTop, BlHash("google_plus_normal"), 1);
            panel->ShowBl2DSprite(BlHash("google_achievement_tab"), 0);
            blSingleton<blEffectManager>::Instance()->EnableButton(panel, BlHash("google_achievement_tab"));
        }
    } else if (event->m_type == 0x194) {
        m_pGamecenterName->SetVisible(0);
        if (BlGetCurrentMarketType() == 1) {
            m_pGamecenterName->SetText(" ", 0x80, __FILE__, __LINE__);
            blSingleton<blEffectManager>::Instance()->DisableButton(m_pSocialTop, BlHash("gamecentre_sign_in_btn"),
                1);
            m_pSocialTop->HideBl2DSprite(BlHash("gamecentre_sign_in_btn"));
            m_pSocialTop->HideBl2DSprite(BlHash("gamecentre_sign_in_btn_down"));
            m_pSocialTop->HideBl2DSprite(BlHash("google_plus_normal"));
            m_pSocialTop->HideBl2DSprite(BlHash("google_plus_down"));
            m_pSocialTop->HideBl2DSprite(BlHash("google_achievements_normal"));
            m_pSocialTop->HideBl2DSprite(BlHash("google_achievements_down"));
            panel->HideBl2DSprite(BlHash("google_achievement_tab"));
            panel->HideBl2DSprite(BlHash("google_achievement_tab_active"));
            blSingleton<blEffectManager>::Instance()->DisableButton(panel, BlHash("google_achievement_tab"), 1);
        } else {
            m_pSocialTop->HideBl2DSprite(BlHash("amazon_down"));
            m_pSocialTop->HideBl2DSprite(BlHash("amazon_normal"));
            m_pSocialTop->ShowBl2DSprite(BlHash("google_plus_normal"), 0);
            m_pSocialTop->ShowBl2DSprite(BlHash("google_plus_down"), 0);
            m_pSocialTop->HideBl2DSprite(BlHash("google_achievements_normal"));
            m_pSocialTop->HideBl2DSprite(BlHash("google_achievements_down"));
            effects = blSingleton<blEffectManager>::Instance();
            effects->EnableButton(m_pSocialTop, BlHash("google_plus_normal"));
            blSingleton<blEffectManager>::Instance()->DisableButton(m_pSocialTop, BlHash("google_achievements_normal"),
                1);
            panel->HideBl2DSprite(BlHash("google_achievement_tab"));
            panel->HideBl2DSprite(BlHash("google_achievement_tab_active"));
            blSingleton<blEffectManager>::Instance()->DisableButton(panel, BlHash("google_achievement_tab"), 1);
        }
    }
}

// 002b42fc
void TodoHud::OnMenuConfirm(blEvent* event)
{
    bool dead;
    if (blSingleton<EpisodeManager>::Instance()->GetPlayer() != nullptr &&
        blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetSaveData()->unknownD0 == 0)
        dead = true;
    else
        dead = false;
    if (dead) {
        blSingleton<blPopup>::Instance()->ShowOKPopup(
            blSingleton<blStringManager>::Instance()->GetLocalizedString("Can't quit yet!", 0x81),
            blSingleton<blStringManager>::Instance()->GetLocalizedString(
                "You must revive before you can quit the episode.", 0x81));
        return;
    }
    EpisodeManager* episode = blSingleton<EpisodeManager>::Instance();
    episode->GetCurrentScene()->SetTouchable(0);
    blSingleton<zfChatController>::Instance()->InstantCloseChat();
    blSingleton<zfCombatController>::Instance()->FastDeactivate();
    episode->GetSafeHouse(episode->GetCurrentLocationHash());
    SafeHouse::HideTutorialArrows();
    OnHideGoalsOrContacts(event);
    blSingleton<blTweener>::Instance()
        ->AddTween(episode->GetCurrentScene(), 250, static_cast<blTweener::ETweenProgress_Style>(0))
        ->TweenFade(1.0f)
        ->WithCallback<TodoHud>(this, &TodoHud::OnFadeOutQuit, nullptr);
}

// 002a2960: the team icon is a background sprite with the icon on it, both tinted.
void TodoHud::SetGroupIcon(u32 icon, u32 background, u32 iconColour, u32 backgroundColour)
{
    if (m_pUnknown210 != nullptr) {
        blSingleton<blObjectManager>::Instance()->PrepareToDelete(m_pUnknown210);
        m_pUnknown210 = nullptr;
    }
    if (background == 0 || icon == 0)
        return;
    m_pUnknown210 = blSingleton<blSceneObjectManager>::Instance()->CreateSceneObject(BlHash("Group_icon_node"));
    blSceneObject* sprite =
        blSceneObject::CreateAsSprite(background, kZAMF_DefaultMaterial, GetAtlasForDevice(kZAMF_UIAtlasName));
    if (sprite == nullptr)
        return;
    sprite->FlipY();
    sprite->SetColour(backgroundColour, 0xffffffff);
    blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(
        m_pSocialTop, BlHash("team_icon_marker"), m_pUnknown210);
    m_pUnknown210->GetNode()->AddChild(sprite);
    sprite = blSceneObject::CreateAsSprite(icon, kZAMF_DefaultMaterial, GetAtlasForDevice(kZAMF_UIAtlasName));
    if (sprite != nullptr) {
        sprite->SetColour(iconColour, 0xffffffff);
        sprite->FlipY();
        m_pUnknown210->GetNode()->AddChild(sprite);
    }
}

// 002b760c: the team names of the recent group ranking are asked for once it arrives.
void TodoHud::OnLeaderboardAPIGroupDataReady(blEvent* event)
{
    if (event->m_type != 0x1b5b || event->m_pUserData != nullptr)
        return;
    m_apiDone = 0;
    ZFEventManager* events = blSingleton<ZFEventManager>::Instance();
    blMutableArray<ZFEventManager::SGroupRanking>& rankings = m_groupRankings;
    blSingleton<ZFMultiplayer>::Instance()->RemoveEventCallback(0x1b5b, this, &TodoHud::OnLeaderboardAPIGroupDataReady);
    rankings.RemoveAllItems();
    blMutableArray<const char*> names;
    blMutableArray<ZFEventManager::SGroupRanking>* recent = events->GetRecentGroupRankingQueryList();
    for (u32 i = 0; i < recent->GetNumItems(); i++) {
        rankings.PushBack((*recent)[i]);
        const char* name = (*recent)[i].name;
        names.PushBack(name);
    }
    blSingleton<ZFMultiplayer>::Instance()->GroupInfoMultiple(names);
    blSingleton<ZFMultiplayer>::Instance()->AddEventCallback(0x1bc2, this, &TodoHud::LeaderBoardTeamsReady, nullptr);
    m_unknown147C = 1;
    m_pendingLeaderboard = nullptr;
}

// 002a2adc: an invite is shown once the inviter and the group are cached (InviteCallBack).
void TodoHud::ProcessGroupInvite(const char* group, const char* inviter)
{
    if (*blSingleton<blTeamManager>::Instance()->GetTeamName() != '\0')
        return;
    m_unknown18B8 = 0;
    m_unknown18BC = 0;
    BlStrCpy(m_unknown1890, group, 0x20);
    BlStrCpy(m_unknown1868, inviter, 0x28);
    ZFMultiplayer* multiplayer = blSingleton<ZFMultiplayer>::Instance();
    if (multiplayer->GetCachedPlayer(inviter) == nullptr) {
        multiplayer->GetCharacterSummary("", inviter);
        multiplayer->AddEventCallback(0x1b59, this, &TodoHud::InviteCallBack, nullptr);
    } else {
        m_unknown18BC = 1;
    }
    multiplayer->GroupInfoSingle(group, nullptr);
    if (multiplayer->GetCachedGroup(group) == nullptr)
        multiplayer->AddEventCallback(0x1bc2, this, &TodoHud::InviteCallBack, nullptr);
    else
        m_unknown18B8 = 1;
    if (m_unknown18B8 != 0 && m_unknown18BC != 0)
        InviteCallBack(nullptr);
}

// a touch on a named 2d sprite: the touch event with the sprite's name hash after it (sender unknown, weak).
class L_SpriteTouchEvent : public blTouchEvent {
public:
    u32 m_sprite; // 0x14
};

// 002a8890
void TodoHud::OnTeamNameFieldFocused(blEvent* event)
{
    if (blSingleton<blTeamManager>::Instance()->IsTeamsDisabled() != 0) {
        blSingleton<blPopup>::Instance()->ShowOKPopup(
            blSingleton<blStringManager>::Instance()->GetLocalizedString("Unavailable", 0x81),
            blSingleton<blStringManager>::Instance()->GetLocalizedString("Teams are currently unavailable.", 0x81));
        return;
    }
    if (blSingleton<EpisodeManager>::Instance()->IsTutorialEpisode() != 0)
        return;
    blKeyboardManager* keyboard = blSingleton<blKeyboardManager>::Instance();
    bool show;
    if (static_cast<L_SpriteTouchEvent*>(event)->m_sprite == BlHash("text_field") && keyboard->IsKeyboardShowing() == 0)
        show = true;
    else
        show = false;
    if (!show)
        return;
    keyboard->AddEventCallback(0x515, this, &TodoHud::TeamNameKeyboardDismissed, nullptr);
    keyboard->ShowKeyboard(static_cast<blKeyboardType>(0), 0x14, m_searchName, nullptr);
    blKeyboardEvent focus(0x516);
    focus.m_type = 0x516;
    focus.sprite = BlHash("input_marker");
    focus.pObject = m_pSocialTop;
    focus.colour = 0xff000000;
    focus.unknownA0 = 4;
    keyboard->RaiseEvent(&focus);
}

// 002a2674: the join button shows while the team has room and the player has no team (or it is the invite).
void TodoHud::SetGroupMemeberCount(const ZFMultiplayer::SGroup* group)
{
    u32 count = 0;
    for (u32 i = 0; i < 10; i++) {
        if (group->members[i].name[0] != '\0')
            count++;
    }
    char text[0x20];
    BlStrPrintf(__FILE__, __LINE__, text, 0x20, "%u/%u", count, 10);
    m_pUnknown228->SetText(text, 0x20, __FILE__, __LINE__);
    bool full;
    if (count >= 10 ||
        (group->unknown68 != 0 && BlHash(m_unknown1890) != BlHash(group->name)) ||
        *blSingleton<blTeamManager>::Instance()->GetTeamName() != '\0')
        full = true;
    else
        full = false;
    if (full) {
        m_pSocialTop->HideBl2DSprite(BlHash("join_text_marker"));
        blSingleton<blEffectManager>::Instance()->DisableButton(m_pSocialTop, BlHash("join_btn"), 1);
    } else {
        m_pSocialTop->ShowBl2DSprite(BlHash("join_text_marker"), 0);
        blSingleton<blEffectManager>::Instance()->EnableButton(m_pSocialTop, BlHash("join_btn"));
    }
}

// 002accac: NamePlayer clears the event's type once the player has a name.
void TodoHud::OnJoinTeamSelected(blEvent* event)
{
    if (blSingleton<blTeamManager>::Instance()->IsTeamsDisabled() != 0) {
        blSingleton<blPopup>::Instance()->ShowOKPopup(
            blSingleton<blStringManager>::Instance()->GetLocalizedString("Unavailable", 0x81),
            blSingleton<blStringManager>::Instance()->GetLocalizedString("Teams are currently unavailable.", 0x81));
        return;
    }
    if (blSingleton<EpisodeManager>::Instance()->IsTutorialEpisode() != 0) {
        blSingleton<blPopup>::Instance()->ShowOKPopup(
            blSingleton<blStringManager>::Instance()->GetLocalizedString("Unavailable", 0x81),
            blSingleton<blStringManager>::Instance()->GetLocalizedString(
                "You can\xe2\x80\x99t join teams yet. Keep playing!", 0x81));
        return;
    }
    blEvent name;
    name.m_type = 1;
    NamePlayer(&name);
    if (name.m_type != 0)
        return;
    blSingleton<blTeamManager>::Instance()->AddEventCallback(0x1bc2, this, &TodoHud::OnTeamAPIDataReady, nullptr);
    if (m_teamData.unknown68 == 0) {
        blSingleton<blTeamManager>::Instance()->JoinTeam(m_teamData.name);
    } else if (BlHash(m_teamData.name) == BlHash(m_unknown1890)) {
        blSingleton<blTeamManager>::Instance()->JoinTeam(m_teamData.name);
    }
}

// 002ac918: an invalid player name opens the name popup with the keyboard; a valid one clears the asker's type
// (1 to 0) so the caller goes on.
void TodoHud::NamePlayer(blEvent* event)
{
    if (event == nullptr)
        return;
    blKeyboardManager* keyboard = blSingleton<blKeyboardManager>::Instance();
    DPlayer* player = blSingleton<EpisodeManager>::Instance()->GetPlayer();
    const char* name = player->GetName();
    if (blSingleton<EpisodeManager>::Instance()->IsNameValid(name, 0x80)) {
        if (event->m_type == 1)
            event->m_type = 0;
        return;
    }
    if (keyboard->IsKeyboardShowing() != 0)
        return;
    blStringManager* strings = blSingleton<blStringManager>::Instance();
    blPopup* popup = blSingleton<blPopup>::Instance();
    blPopup::PopUpInformation info;
    info.type = static_cast<blPopup::EPopUpType>(0x15);
    BlStrCpy(info.option1Text, strings->GetLocalizedString("Okay", 0x81), 0x80);
    BlStrCpy(info.option2Text, strings->GetLocalizedString("Decline", 0x81), 0x80);
    BlStrCpy(info.text, s_nameErrors[BlRandom_NextUInt(0, 2)], 0x204);
    BlStrCpy(info.title, strings->GetLocalizedString("Enter your name", 0x81), 0x80);
    info.pTextBuffer = reinterpret_cast<char*>(player->GetSaveData());
    blPopup::SetOption1Callback(&info, this, &TodoHud::NamePlayer, nullptr);
    popup->ShowPopup(static_cast<blPopup::EPopUpType>(0x15), &info);
    keyboard->ShowKeyboard(static_cast<blKeyboardType>(0), 0x14, name, nullptr);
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

// 002ad784: the popup's data is the creation info itself.
void TodoHud::OnCreateTeamConfirmed(blEvent* event)
{
    const STeamCreationInfo* info = static_cast<const STeamCreationInfo*>(event->m_pUserData);
    if (*blSingleton<blTeamManager>::Instance()->GetTeamName() != '\0')
        return;
    if (blSingleton<blTeamManager>::Instance()->IsTeamsBusy() != 0) {
        blSingleton<blPopup>::Instance()->ShowOKPopup(
            blSingleton<blStringManager>::Instance()->GetLocalizedString("Can't Create Group", 0x81),
            blSingleton<blStringManager>::Instance()->GetLocalizedString(
                "There was a problem creating the group.", 0x81));
        return;
    }
    if (info == nullptr)
        return;
    if (!blSingleton<EpisodeManager>::Instance()->IsNameValid(info->name, 0x14)) {
        blSingleton<blTeamManager>::Instance()->OnUnsuccessfulTeamCreation(nullptr);
        return;
    }
    BlStrCpy(m_teamCreation.name, info->name, 0x14);
    BlStrCpy(m_teamCreation.unknown18, info->unknown18, 0x80);
    BlStrCpy(m_teamCreation.unknown98, info->unknown98, 0x80);
    m_teamCreation.unknown11C = info->unknown11C;
    m_teamCreation.unknown118 = info->unknown118;
    m_teamCreation.unknown0 = info->unknown0;
    blSingleton<blTeamManager>::Instance()->AddEventCallback(0x1bbc, this, &TodoHud::OnMyTeamInfoUpdated, nullptr);
    blSingleton<blTeamManager>::Instance()->CreateTeam(&m_teamCreation);
}

// 002ac5c4: m_unknown7DC is set while a search is out.
void TodoHud::OnSearchTeamSelected(blEvent* event)
{
    blStringManager* strings = blSingleton<blStringManager>::Instance();
    if (BlStrLen(m_searchName) == 0) {
        const char* title = strings->GetLocalizedString("Enter a team name", 0x81);
        const char* text = strings->GetLocalizedString("You must provide a name to search for!", 0x81);
        blSingleton<blPopup>::Instance()->ShowOKPopup(title, text);
        return;
    }
    if (m_unknown7DC != 0)
        return;
    if (blSingleton<blTeamManager>::Instance()->IsTeamsDisabled() != 0) {
        const char* title = strings->GetLocalizedString("Unavailable", 0x81);
        const char* text = strings->GetLocalizedString("Teams are currently unavailable.", 0x81);
        blSingleton<blPopup>::Instance()->ShowOKPopup(title, text);
    } else if (blSingleton<EpisodeManager>::Instance()->IsTutorialEpisode() != 0) {
        const char* title = strings->GetLocalizedString("Unavailable", 0x81);
        const char* text = strings->GetLocalizedString("You can\xe2\x80\x99t join teams yet. Keep playing!", 0x81);
        blSingleton<blPopup>::Instance()->ShowOKPopup(title, text);
    } else {
        m_unknown7DC = 1;
        blSingleton<ZFMultiplayer>::Instance()->AddEventCallback(0x1bc2, this, &TodoHud::OnTeamListDataAvailable, nullptr);
        blSingleton<ZFMultiplayer>::Instance()->AddEventCallback(0x1bc3, this, &TodoHud::OnTeamNotFound, nullptr);
        blSingleton<ZFMultiplayer>::Instance()->GroupInfoSingle(m_searchName, nullptr);
    }
}

// 002ace58: with no cached search result the not found text shows in the loading text, else a popup.
void TodoHud::OnTeamNotFound(blEvent* event)
{
    blSingleton<ZFMultiplayer>::Instance()->RemoveEventCallback(0x1bbe, this, &TodoHud::OnTeamListDataAvailable);
    blSingleton<ZFMultiplayer>::Instance()->RemoveEventCallback(0x1bc1, this, &TodoHud::OnTeamListDataAvailable);
    blSingleton<ZFMultiplayer>::Instance()->RemoveEventCallback(0x1bc3, this, &TodoHud::OnTeamNotFound);
    blSingleton<ZFMultiplayer>::Instance()->RemoveEventCallback(0x1bc2, this, &TodoHud::OnTeamListDataAvailable);
    blSingleton<ZFMultiplayer>::Instance()->RemoveEventCallback(0x1bc3, this, &TodoHud::OnTeamNotFound);
    bool searched;
    if (event != nullptr && event->m_pUserData != nullptr &&
        BlHash(static_cast<const char*>(event->m_pUserData)) == BlHash(m_searchName))
        searched = true;
    else
        searched = false;
    if (searched)
        m_unknown7DC = 0;
    blSingleton<blStringManager>::Instance()->RemoveString(BlHash("team_name"));
    blSingleton<blStringManager>::Instance()->AddString(BlHash("team_name"), m_searchName, 0);
    if (blSingleton<ZFMultiplayer>::Instance()->GetNumCachedSearchGroups() == 0) {
        blSingleton<blStringManager>::Instance()->RemoveString(BlHash("team_name"));
        blSingleton<blStringManager>::Instance()->AddString(BlHash("team_name"), m_searchName, 0);
        ShowLoadingText(
            blSingleton<blStringManager>::Instance()->GetLocalizedString("The team %team_name% was not found", 0x81));
    } else {
        blSingleton<blPopup>::Instance()->ShowOKPopup(
            blSingleton<blStringManager>::Instance()->GetLocalizedString("Team Not Found", 0x81),
            blSingleton<blStringManager>::Instance()->GetLocalizedString(
                "%team_name% was not found, names are case sensitive and cannot contain spaces", 0x81));
    }
}

// 002afd14: a full queue makes room by running the first finished goal or achievement after the calls.
void TodoHud::EnqueueTodoItem(const SQueuedItem& item)
{
    if (m_queue.GetNumItems() < m_queue.Capacity()) {
        m_queue.Push(SQueuedItem(item));
        return;
    }
    u32 cycled = 0;
    SQueuedItem* head = m_queue.Peek();
    for (;;) {
        bool call;
        if (head == nullptr || head->type != 2 || cycled >= m_queue.Capacity())
            call = false;
        else
            call = true;
        if (!call)
            break;
        m_queue.CycleHead();
        head = m_queue.Peek();
        cycled++;
    }
    if (cycled >= m_queue.Capacity())
        return;
    if (head != nullptr && head->type == 4) {
        blTouchEvent touch;
        touch.m_pSender = nullptr;
        touch.m_type = 100;
        touch.m_pUserData = const_cast<void*>(head->pData);
        OnTouchCollectAchievement(&touch);
        m_queue.Pop();
    } else if (head != nullptr && (head->type == 1 || head->type == 0)) {
        blTouchEvent touch;
        touch.m_pSender = nullptr;
        touch.m_type = 100;
        touch.m_pUserData = const_cast<void*>(head->pData);
        OnTouchComplete(&touch);
        m_queue.Pop();
    } else {
        blSingleton<blPopup>::Instance()->ShowDebugPopup("D_ Case Unhandled",
            "D_ Unhandled queued todo item type, check whats causing this in TodoHud::EnqueueTodoItem()");
        m_queue.Pop();
    }
    m_queue.Push(SQueuedItem(item));
}

// 002b1c10: a finished goal plate pays out (rewards fly from the scene's left edge); retried every 2 s while busy.
void TodoHud::OnTouchComplete(blEvent* event)
{
    blSceneObject* main = m_panels[0]->GetScene();
    bool busy;
    if (blSingleton<zfCombatController>::Instance()->IsBusy() != 0 ||
        blSingleton<zfChatController>::Instance()->IsActive(0) != 0)
        busy = true;
    else
        busy = false;
    if (busy) {
        blSingleton<blTimer>::Instance()->RemoveDelay(this, &TodoHud::OnTouchComplete, nullptr);
        blSingleton<blTimer>::Instance()->AddDelay(2000, this, &TodoHud::OnTouchComplete, event->m_pUserData, 0);
        return;
    }
    blSingleton<blTimer>::Instance()->RemoveDelay(this, &TodoHud::OnTouchComplete, nullptr);
    OnHideUpdate(nullptr);
    blSceneObject* scene = blSingleton<EpisodeManager>::Instance()->GetCurrentScene();
    if (scene == nullptr)
        return;
    f32 half = scene->GetRealWidth() * scene->GetScaleX() * 0.5f;
    f32 x = (half - scene->blGameObject::GetPosition().x) + half;
    const blQuestTodoGroup* group = static_cast<const blQuestTodoGroup*>(event->m_pUserData);
    RemovePendingCollectionData(BlHash(group->title));
    blSingleton<EpisodeManager>::Instance()->GetQuestManager()->Reward(
        group->complete.numRewards, group->complete.rewards, x - 200.0f);
    main->RemoveEventCallback(100, this, &TodoHud::OnTouchComplete);
}

// 002b19c0: an achievement's rewards drop as loot from the player; retried every 10 s while busy.
void TodoHud::OnTouchCollectAchievement(blEvent* event)
{
    blSceneObject* main = m_panels[0]->GetScene();
    bool busy;
    if (blSingleton<zfCombatController>::Instance()->IsBusy() != 0 ||
        blSingleton<zfChatController>::Instance()->IsActive(0) != 0)
        busy = true;
    else
        busy = false;
    if (busy) {
        blSingleton<blTimer>::Instance()->RemoveDelay(this, &TodoHud::OnTouchCollectAchievement, nullptr);
        blSingleton<blTimer>::Instance()->AddDelay(10000, this, &TodoHud::OnTouchCollectAchievement, event->m_pUserData,
            0);
        return;
    }
    blSingleton<blTimer>::Instance()->RemoveDelay(this, &TodoHud::OnTouchCollectAchievement, nullptr);
    OnHideUpdate(nullptr);
    blSceneObject* scene = blSingleton<EpisodeManager>::Instance()->GetCurrentScene();
    if (scene == nullptr)
        return;
    f32 half = scene->GetRealWidth() * scene->GetScaleX() * 0.5f;
    f32 x = (half - scene->blGameObject::GetPosition().x) + half;
    AchievementManager::SAchievementData* data = static_cast<AchievementManager::SAchievementData*>(event->m_pUserData);
    RemovePendingCollectionData(data->id);
    LootManager::SLoot* loot = blSingleton<LootManager>::Instance()->CreateLootContainer(
        blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetSceneObject());
    for (u32 i = 0; i < data->numRewards; i++) {
        blSingleton<LootManager>::Instance()->AddReward(
            loot, data->rewards[i].type, data->rewards[i].amount, 1, x - 150.0f, 0);
    }
    main->RemoveEventCallback(100, this, &TodoHud::OnTouchCollectAchievement);
}

// 002b4094
void TodoHud::OnTouchQuitEpisode(blEvent* event)
{
    (*m_ppUnknown11A8)->SetTouchable(0);
    blSingleton<blEffectManager>::Instance()->DisableButton(*m_ppUnknown11A8, BlHash("quit_episode_btn"), 0);
    blStringManager* strings = blSingleton<blStringManager>::Instance();
    blPopup* popup = blSingleton<blPopup>::Instance();
    blPopup::PopUpInformation info;
    BlStrPrintf(__FILE__, __LINE__, info.text, 0x204, "%s", strings->GetString(BlHash("quit_episode_body")));
    BlStrPrintf(__FILE__, __LINE__, info.title, 0x80, "%s", strings->GetString(BlHash("quit_episode_title")));
    BlStrCpy(info.option1Text, strings->GetString(BlHash("quit_episode_button")), 0x80);
    blPopup::SetOption1Callback(&info, this, &TodoHud::OnMenuConfirm, nullptr);
    blPopup::SetOption2Callback(&info, this, &TodoHud::OnQuitCancel, nullptr);
    blPopup::SetCloseCallback(&info, this, &TodoHud::OnQuitCancel, nullptr);
    popup->ShowPopup(static_cast<blPopup::EPopUpType>(1), &info);
}

// 002afaa4: a plain message in the update slot, hidden after 3 s.
void TodoHud::ShowMessage(SMessage* message)
{
    blSceneObject* main = m_panels[0]->GetScene();
    main->ClearAnimationQueue();
    main->SetTouchable(1);
    main->SetAnimState(static_cast<blSceneObject::EBl2DAnim_State>(1), s_tasksUpdateAmbient, 0);
    if (m_unknown7D0 == 0) {
        HidePagesAndRefreshButtons();
        main->QueueAnimation(s_tasksUpdateIntro, 0, 1, static_cast<blSceneObject::EBl2DAnim_State>(0), 0xffffffff);
        main->SetTouchable(0);
    }
    blSingleton<blTimer>::Instance()->RemoveDelay(this, &TodoHud::OnHideUpdate, nullptr);
    blSingleton<blTimer>::Instance()->AddDelay(3000, this, &TodoHud::OnHideUpdate, nullptr, 0);
    m_pProgressBar->SetVisible(0);
    m_pProgressText->SetVisible(0);
    main->HideBl2DSprite(BlHash("back_bar"));
    main->HideBl2DSprite(BlHash("generic_btn"));
    main->HideBl2DSprite(BlHash("generic_btn_down"));
    main->HideBl2DSprite(BlHash("complete_text_marker"));
    main->HideBl2DSprite(BlHash("new_goal_notice"));
    main->HideBl2DSprite(BlHash("complete_icon"));
    main->HideBl2DSprite(BlHash("pop_out_glow"));
    m_pUpdateTitle->SetText(blSingleton<blStringManager>::Instance()->GetLocalizedString(message->title, 0x20), 0x20,
        __FILE__, __LINE__);
    m_pUpdateDescription->SetText(
        blSingleton<blStringManager>::Instance()->GetLocalizedString(message->text, 0x80), 0x80, __FILE__, __LINE__);
    m_pUpdateDescription->SetVisible(1);
    m_unknown7D0 = 1;
}

// 002b65f8: the lines with text show; the plate closes again at once for a completed or failed goal.
void TodoHud::OnOpenedActive(blEvent* event)
{
    for (int i = 0; i < 5; i++) {
        if (BlStrLen(m_activeElements[i].pUnknown0->GetText()) == 0)
            break;
        m_activeElements[i].pUnknown4->SetVisible(1);
        m_activeElements[i].pUnknown0->SetVisible(1);
    }
    m_pUnknown300->SetVisible(1);
    m_pUnknown2F8->SetVisible(1);
    m_pUnknown304->SetVisible(1);
    m_activeState = 0;
    blSingleton<blEffectManager>::Instance()->RemoveButton(m_pActiveAmbient, BlHash("ambient"));
    blSingleton<blEffectManager>::Instance()->RemoveButton(m_pActiveAmbient, BlHash("ambient"));
    blSingleton<blEffectManager>::Instance()->MakeButton(m_pActiveAmbient, BlHash("ambient"), BlHash("btn down"), this,
        &TodoHud::OnCloseActive, 0, nullptr, 0, 0, blEffectManager::kDefaultButtonSound);
    blSingleton<blEffectManager>::Instance()->MakeButtonColoured(m_pActiveButton, 0xffffffff, 0xffff0000, this,
        &TodoHud::OnCloseActive, 0, nullptr, blEffectManager::kDefaultButtonSound);
    m_pActiveButton->SetTouchable(1);
    blVec2 dims = m_pActiveButton->GetDims();
    m_pActive->AdjustBounds(dims.x, dims.y);
    if (m_activeCompleted != 0 || m_activeFailed != 0)
        OnCloseActive(nullptr);
}

// 002b492c: the selected friend is asked for help; the button greys out and the cooldown left is shown.
void TodoHud::OnAskForHelp(blEvent* event)
{
    blSingleton<ZFMultiplayer>::Instance()->SendNetworkMessage(1, m_pSelectedContact->uuid, 0);
    blSingleton<blEffectManager>::Instance()->DisableButton(m_pUnknown770, BlHash("ask_help_btn"), 0);
    m_pUnknown770->ColourBl2DSprite(BlHash("ask_help_btn"), 0xff666666);
    m_pUnknown770->ColourBl2DSprite(BlHash("ask_help_btn_down"), 0xff666666);
    void* cooldowns = GetApp()->GetGlobalCooldownManager();
    u32 friendHash = BlHash(m_pSelectedContact->uuid);
    if (!BlCooldownManager_DoesGroupExist(cooldowns, ZFMultiplayer::kFriendHelpRequestCooldownGroupID))
        BlCooldownManager_CreateCooldownGroup(cooldowns, ZFMultiplayer::kFriendHelpRequestCooldownGroupID, 21600000.0f);
    if (!BlCooldownManager_DoesCooldownExist(cooldowns, ZFMultiplayer::kFriendHelpRequestCooldownGroupID, friendHash))
        BlCooldownManager_RegisterCooldown(cooldowns, ZFMultiplayer::kFriendHelpRequestCooldownGroupID, friendHash,
            43200000.0f);
    int active = BlCooldownManager_ActivateCooldown(cooldowns, ZFMultiplayer::kFriendHelpRequestCooldownGroupID,
        friendHash);
    active &= BlCooldownManager_ActivateCooldown(cooldowns, ZFMultiplayer::kFriendHelpRequestCooldownGroupID, 0);
    if (active == 0)
        return;
    f32 left = BlCooldownManager_GetCooldownTimeLeft(GetApp()->GetGlobalCooldownManager(),
                   ZFMultiplayer::kFriendHelpRequestCooldownGroupID, friendHash) /
        1000.0f;
    if (left > 0.0f) {
        char duration[0x80];
        BlSecondsDurationInFriendlySuperShort(duration, sizeof(duration), static_cast<u32>(left));
        char text[0x80];
        BlStrPrintf(__FILE__, __LINE__, text, sizeof(text), "%s %s",
            blSingleton<blStringManager>::Instance()->GetLocalizedString("Available in ", 0x81), duration);
        m_pUnknown790->SetText(text, 0x80, __FILE__, __LINE__);
    } else {
        m_pUnknown790->SetText(
            blSingleton<blStringManager>::Instance()->GetLocalizedString("This friend is available to help!", 0x81),
            0x80, __FILE__, __LINE__);
    }
}

// 002ac2cc: the team creation popup, once the player has a name.
void TodoHud::OnCreateTeamSelected(blEvent* event)
{
    if (blSingleton<blTeamManager>::Instance()->IsTeamsDisabled() != 0) {
        blSingleton<blPopup>::Instance()->ShowOKPopup(
            blSingleton<blStringManager>::Instance()->GetLocalizedString("Unavailable", 0x81),
            blSingleton<blStringManager>::Instance()->GetLocalizedString("Teams are currently unavailable.", 0x81));
    } else if (blSingleton<EpisodeManager>::Instance()->IsTutorialEpisode() != 0) {
        blSingleton<blPopup>::Instance()->ShowOKPopup(
            blSingleton<blStringManager>::Instance()->GetLocalizedString("Unavailable", 0x81),
            blSingleton<blStringManager>::Instance()->GetLocalizedString(
                "You can\xe2\x80\x99t join teams yet. Keep playing!", 0x81));
    } else {
        // NamePlayer clears the type once the player is named
        blEvent named;
        named.m_type = 1;
        NamePlayer(&named);
        if (named.m_type != 0)
            return;
        blStringManager* strings = blSingleton<blStringManager>::Instance();
        blPopup* popup = blSingleton<blPopup>::Instance();
        blPopup::PopUpInformation info;
        BlMemZero(&info, sizeof(info));
        BlStrCpy(info.option1Text, strings->GetString(BlHash("inventory_button_cancel")), 0x80);
        BlStrCpy(info.option2Text, strings->GetString(BlHash("create_team_popup_create_button")), 0x80);
        blPopup::SetOption1Callback(&info, this, &TodoHud::OnCreateTeamCancelled, nullptr);
        blPopup::SetOption2Callback(&info, this, &TodoHud::OnCreateTeamConfirmed,
            blSingleton<blPopup>::Instance()->GetTeamInfoPtr());
        blPopup::SetCloseCallback(&info, this, &TodoHud::OnCreateTeamCancelled, nullptr);
        popup->ShowPopup(static_cast<blPopup::EPopUpType>(0x13), &info);
    }
}

// 002a8b58: the selected friend is invited to the team, at most once a minute.
void TodoHud::OnInviteToGroup(blEvent* event)
{
    blStringManager* strings = blSingleton<blStringManager>::Instance();
    if (blSingleton<blTeamManager>::Instance()->IsTeamsDisabled() != 0) {
        blSingleton<blPopup>::Instance()->ShowOKPopup(strings->GetLocalizedString("Unavailable", 0x81),
            strings->GetLocalizedString("Teams are currently unavailable.", 0x81));
        return;
    }
    if (blSingleton<EpisodeManager>::Instance()->IsTutorialEpisode() != 0) {
        blSingleton<blPopup>::Instance()->ShowOKPopup(strings->GetLocalizedString("Unavailable", 0x81),
            strings->GetLocalizedString("You can\xe2\x80\x99t join teams yet. Keep playing!", 0x81));
        return;
    }
    const char* player = m_pSelectedContact->uuid;
    for (u32 i = 0; i < m_inviteCount; i++) {
        if (m_invites[i].player == BlHash(player) &&
            static_cast<f64>(m_invites[i].time + 60) >= BlSecondsSinceReferenceDate(0))
            return;
    }
    blSingleton<ZFMultiplayer>::Instance()->AddEventCallback(0x1bc5, this, &TodoHud::OnGroupInviteSuccess, nullptr);
    blSingleton<ZFMultiplayer>::Instance()->AddEventCallback(0x1bc4, this, &TodoHud::OnGroupInviteFailed, nullptr);
    blSingleton<ZFMultiplayer>::Instance()->InvitePlayerToGroup(player,
        blSingleton<blTeamManager>::Instance()->GetTeamName(), blSingleton<blTeamManager>::Instance()->GetTeamToken());
    u32 i = 0;
    for (; i < m_inviteCount; i++) {
        if (m_invites[i].player == BlHash(player)) {
            m_invites[i].time = static_cast<u32>(BlSecondsSinceReferenceDate(0));
            break;
        }
    }
    if (m_inviteCount == i) {
        m_invites[i].player = BlHash(player);
        m_invites[i].time = static_cast<u32>(BlSecondsSinceReferenceDate(0));
        m_inviteCount++;
    }
    const char* title = strings->GetString(BlHash("team_invites_invite_sent_title"));
    const char* body = strings->GetString(BlHash("team_invites_invite_sent_body"));
    blSingleton<blPopup>::Instance()->ShowOKPopup(title, body);
}

// 002b4558: a text message to the selected friend: a message popup with the keyboard pointed at its text.
void TodoHud::OnSendMessage(blEvent* event)
{
    blPopup* popup = blSingleton<blPopup>::Instance();
    blStringManager* strings = blSingleton<blStringManager>::Instance();
    ZFMultiplayer* multiplayer = blSingleton<ZFMultiplayer>::Instance();
    blKeyboardManager* keyboard = blSingleton<blKeyboardManager>::Instance();
    if (m_pSelectedContact == nullptr || keyboard->IsKeyboardShowing() != 0)
        return;
    multiplayer->SetTextMessageDestination(BlHash(m_pSelectedContact->uuid));
    blPopup::PopUpInformation info;
    info.type = static_cast<blPopup::EPopUpType>(0x15);
    BlStrCpy(info.option1Text, strings->GetLocalizedString("Send", 0x81), 0x80);
    BlStrCpy(info.option2Text, strings->GetLocalizedString("Cancel", 0x81), 0x80);
    BlStrCpy(info.text, "", 0x204);
    BlStrCpy(info.title, strings->GetLocalizedString("Enter your message", 0x81), 0x80);
    // the send option passes anything but -1 (the original passes the event), cancel passes -1.
    blPopup::SetOption1Callback(&info, multiplayer, &ZFMultiplayer::KeyboardDismissed, event);
    blPopup::SetOption2Callback(&info, multiplayer, &ZFMultiplayer::KeyboardDismissed, reinterpret_cast<void*>(-1));
    popup->ShowPopup(static_cast<blPopup::EPopUpType>(0x15), &info);
    // uninitialised in the original. port: static, since the dismissed callback keeps a pointer to it (a stack
    // buffer that is gone by then in the original).
    static char text[0x80];
    text[0] = '\0';
    keyboard->ShowKeyboard(static_cast<blKeyboardType>(0), 0x80, text, info.title);
    keyboard->AddEventCallback(kBlEventKeyboardTextChanged, popup, &blPopup::KeyboardInputChanged, nullptr);
    keyboard->AddEventCallback(kBlEventKeyboardDismissed, popup, &blPopup::KeyboardDismissed, text);
    blKeyboardEvent marker(0x516);
    marker.m_type = 0x516;
    marker.sprite = BlHash("text_field_marker");
    // faithful: the popup's text buffer stands in for the marker object
    marker.pObject = reinterpret_cast<blSceneObject*>(info.text);
    marker.colour = 0xff000000;
    marker.unknownA0 = 4;
    keyboard->RaiseEvent(&marker);
}

// 002b3a34: the more info plate of a contact: its name, level and whether help can be asked (the friend's
// cooldown or the group's, the longer one shown).
void TodoHud::OnTouchMoreContactInfo(blEvent* event)
{
    SContactPlate* plate = static_cast<SContactPlate*>(event->m_pUserData);
    m_pUnknown770->SetAnimState(static_cast<blSceneObject::EBl2DAnim_State>(2), BlHash("friend ambient"), 0);
    m_pUnknown770->QueueAnimation(BlHash("friend intro"), 0, 1, static_cast<blSceneObject::EBl2DAnim_State>(0),
        0xffffffff);
    m_pUnknown770->SetVisible(1);
    m_pContactName->SetText(plate->pData->displayName, 0x20, __FILE__, __LINE__);
    char level[0x20];
    BlStrPrintf(__FILE__, __LINE__, level, sizeof(level), "%u", plate->pData->available);
    m_pContactLevel->SetText(level, 0x20, __FILE__, __LINE__);
    void* cooldowns = GetApp()->GetGlobalCooldownManager();
    u32 friendHash = BlHash(plate->pData->uuid);
    int exists = BlCooldownManager_DoesCooldownExist(cooldowns, ZFMultiplayer::kFriendHelpRequestCooldownGroupID,
        friendHash);
    int available = BlCooldownManager_IsCooldownAvailable(cooldowns, ZFMultiplayer::kFriendHelpRequestCooldownGroupID,
        friendHash);
    int cooling = BlCooldownManager_IsCooling(cooldowns, ZFMultiplayer::kFriendHelpRequestCooldownGroupID, 0);
    f32 friendLeft = BlCooldownManager_GetCooldownTimeLeft(cooldowns, ZFMultiplayer::kFriendHelpRequestCooldownGroupID,
                         friendHash) /
        1000.0f;
    f32 groupLeft =
        BlCooldownManager_GetCooldownGroupTimeLeft(cooldowns, ZFMultiplayer::kFriendHelpRequestCooldownGroupID) /
        1000.0f;
    bool canAsk = false;
    if (cooling == 0 && (exists == 0 || available != 0)) {
        blSingleton<blEffectManager>::Instance()->EnableButton(m_pUnknown770, BlHash("ask_help_btn"));
        m_pUnknown770->ColourBl2DSprite(BlHash("ask_help_btn"), BlColour_FromHexString("DBA40F"));
        m_pUnknown770->ColourBl2DSprite(BlHash("ask_help_btn_down"), BlColour_FromHexString("DBA40F"));
        canAsk = true;
    } else {
        blSingleton<blEffectManager>::Instance()->DisableButton(m_pUnknown770, BlHash("ask_help_btn"), 0);
        m_pUnknown770->ColourBl2DSprite(BlHash("ask_help_btn"), 0xff666666);
        m_pUnknown770->ColourBl2DSprite(BlHash("ask_help_btn_down"), 0xff666666);
    }
    if (canAsk) {
        m_pUnknown790->SetText(
            blSingleton<blStringManager>::Instance()->GetLocalizedString("This friend is available to help!", 0x81),
            0x80, __FILE__, __LINE__);
    } else {
        f32 left = (exists != 0 && friendLeft > groupLeft) ? friendLeft : groupLeft;
        char duration[0x80];
        BlSecondsDurationInFriendlySuperShort(duration, sizeof(duration), static_cast<u32>(left));
        char text[0x80];
        BlStrPrintf(__FILE__, __LINE__, text, sizeof(text), "%s %s",
            blSingleton<blStringManager>::Instance()->GetLocalizedString("Available in ", 0x81), duration);
        m_pUnknown790->SetText(text, 0x80, __FILE__, __LINE__);
    }
    m_pHelpTitle->SetText(blSingleton<blStringManager>::Instance()->GetLocalizedString("Ask for Help", 0x81), 0x80,
        __FILE__, __LINE__);
    EnableCarouselItems(m_pCarousel->GetContainer(), 0.0f);
    m_pCarousel->DisableCarousel(0);
}

// 002aee54: a goal plate touched: it becomes the active goal (gold) and the others go back to teal.
void TodoHud::OnSelectGoal(blEvent* event)
{
    u32 index = *reinterpret_cast<u32*>(reinterpret_cast<u8*>(event) + 0xc);
    if (m_unknownF70 == 0 || m_unknown7C8 == 0 || m_unknown7A8 == 0 || index >= static_cast<u32>(m_unknownF70))
        return;
    for (u32 i = 0; i < static_cast<u32>(m_unknownF70); i++) {
        if (index == i) {
            if (m_goalPlates[i]->pGroup->name != m_activeGoal.name) {
                BlMemCpy(&m_activeGoal, m_goalPlates[i]->pGroup, sizeof(m_activeGoal));
                blSingleton<EpisodeManager>::Instance()->SetCurrentQuestHash(m_activeGoal.name);
                if (m_activeState == 0) {
                    OnCloseActive(nullptr);
                    m_unknown270 = 1;
                }
                blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(m_goalPlates[i]->pScene,
                    BlHash("icon_marker"), nullptr);
                blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(m_goalPlates[i]->pScene,
                    BlHash("icon_marker"), m_goalPlates[i]->pSelectedIcon);
                for (u32 j = 0; j < m_goalPlates[i]->numEntries; j++) {
                    if (m_goalPlates[i]->entries[j].pCheck != nullptr)
                        m_goalPlates[i]->entries[j].pCheck->SetColour(BlColour_FromHexString("F3C903"), 0xffffffff);
                    m_goalPlates[i]->entries[j].pCheckBox->SetColour(BlColour_FromHexString("F3C903"), 0xffffffff);
                }
                m_goalPlates[i]->pScene->SetFade(0.0f);
            }
            if (m_activeState == 3)
                OnOpenActive(nullptr);
            else if (m_activeState != 0)
                m_unknown270 = 1;
        } else {
            m_goalPlates[i]->pScene->SetColour(0xffffffff, 0xffffffff);
            blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(m_goalPlates[i]->pScene,
                BlHash("icon_marker"), nullptr);
            blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(m_goalPlates[i]->pScene,
                BlHash("icon_marker"), m_goalPlates[i]->pIcon);
            for (u32 j = 0; j < m_goalPlates[i]->numEntries; j++) {
                if (m_goalPlates[i]->entries[j].pCheck != nullptr)
                    m_goalPlates[i]->entries[j].pCheck->SetColour(BlColour_FromHexString("32C2A8"), 0xffffffff);
                m_goalPlates[i]->entries[j].pCheckBox->SetColour(BlColour_FromHexString("32C2A8"), 0xffffffff);
            }
            m_goalPlates[i]->pScene->SetFade(0.5f);
        }
    }
    RefreshActiveHud();
}

// 002b33c0: the more info plate of an achievement: its name, description, icon, rewards and progress.
void TodoHud::OnTouchMoreAchievementInfo(blEvent* event)
{
    AchievementManager::SAchievementData* data = static_cast<SAchievementPlate*>(event->m_pUserData)->pData;
    m_pUnknown770->SetAnimState(static_cast<blSceneObject::EBl2DAnim_State>(2), BlHash("ambient"), 0);
    m_pUnknown770->QueueAnimation(BlHash("intro"), 0, 1, static_cast<blSceneObject::EBl2DAnim_State>(0),
        0xffffffff);
    m_pUnknown770->SetVisible(1);
    m_pAchievementName->SetText(blSingleton<blStringManager>::Instance()->GetLocalizedString(data->name, 0x81), 0x80,
        __FILE__, __LINE__);
    m_pAchievementDescription->SetText(
        blSingleton<blStringManager>::Instance()->GetLocalizedString(data->description, 0x100), 0x100, __FILE__,
        __LINE__);
    m_pAchievementIcon = blSceneObject::CreateAsSprite(data->icon, kZAMF_UIMaterial, GetAtlasForDevice("ui.blta"));
    m_pAchievementIcon->SetPosition(m_pAchievementIcon->GetRealWidth() / 2.0f,
        m_pAchievementIcon->GetRealHeight() / 2.0f);
    m_pAchievementIcon->FlipY();
    blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(m_pUnknown770,
        BlHash("achievement_icon_marker"), m_pAchievementIcon);
    char rewards[0x80];
    BlMemZero(rewards, sizeof(rewards));
    BlStrPrintf(__FILE__, __LINE__, rewards, sizeof(rewards), "");
    char line[0x80];
    BlMemZero(line, sizeof(line));
    BlStrPrintf(__FILE__, __LINE__, line, sizeof(line), "");
    for (u32 i = 0; i < data->numRewards; i++) {
        if (data->rewards[i].type == 0)
            AddRichTextIcon(rewards, sizeof(rewards), kZAMF_FontIcon_EnergyCurrency, 0);
        else if (data->rewards[i].type == 1)
            AddRichTextIcon(rewards, sizeof(rewards), kZAMF_FontIcon_Cash, 0);
        else if (data->rewards[i].type == 2)
            AddRichTextIcon(rewards, sizeof(rewards), kZAMF_FontIcon_Gold, 0);
        else if (data->rewards[i].type == 3)
            AddRichTextIcon(rewards, sizeof(rewards), kZAMF_FontIcon_XP, 0);
        BlStrPrintf(__FILE__, __LINE__, line, sizeof(line), "%s +%u", rewards, data->rewards[i].amount);
        BlStrPrintf(__FILE__, __LINE__, rewards, sizeof(rewards), "%s", line);
        BlMemZero(line, sizeof(line));
    }
    m_pAchievementRewards->SetText(rewards, 0x80, __FILE__, __LINE__);
    f32 count = static_cast<f32>(blSingleton<AchievementManager>::Instance()->GetFlagCount(data->flag));
    f32 width = count / static_cast<f32>(data->target) * L_GetUnknown312();
    m_pAchievementBar->SetWidth(BlClamp(width, 30.0f, L_GetUnknown312()));
    m_pAchievementBar->SetColour(BlColour_FromHexString("13D3C3"), 0xffffffff);
    if (static_cast<f32>(data->target) > count) {
        char percent[0x80];
        BlStrPrintf(__FILE__, __LINE__, percent, sizeof(percent), "%u%s",
            static_cast<u32>(count / static_cast<f32>(data->target) * 100.0f), "%%");
        m_pAchievementProgress->SetText(percent, 0x80, __FILE__, __LINE__);
        m_pAchievementProgress->SetPosition(blVec2{0.0f, 0.0f});
        m_pAchievementProgress->SetColour(0xffffffff, 0xffffffff);
        m_pAchievementBar->SetVisible(1);
    } else {
        m_pAchievementProgress->SetText(
            blSingleton<blStringManager>::Instance()->GetLocalizedString("COMPLETE", 0x81), 0x80, __FILE__, __LINE__);
        m_pAchievementProgress->SetPosition(-8.0f, 0.0f);
        m_pAchievementProgress->SetColour(0xff000000, 0xffffffff);
        m_pAchievementBar->SetVisible(1);
        m_pAchievementBar->SetColour(BlColour_FromHexString("f7c209"), 0xffffffff);
    }
    if (count == 0.0f)
        m_pAchievementBar->SetVisible(0);
    EnableCarouselItems(m_pCarousel->GetContainer(), 0.0f);
    m_pCarousel->DisableCarousel(0);
}

// 002b5050: a goal's line: its text with the bracketed part cut out, and the count so far for a counted goal.
void L_GenerateGoalsString(char* text, u32 size, blQuestTodoGoal& goal, u32 group)
{
    u32 command = goal.command->hash;
    BlStrPrintf(__FILE__, __LINE__, text, size, "%s",
        blSingleton<blStringManager>::Instance()->GetLocalizedString(goal.desc, 0x80));
    char head[0x80];
    BlStrCpy(head, text, 0x80);
    char* tail = nullptr;
    char* open = BlStrGetFirstCharOccurrence(head, '(');
    if (open != nullptr) {
        *open = '\0';
        tail = BlStrGetFirstCharOccurrence(open + 1, ')');
        if (tail != nullptr) {
            *tail = '\0';
            tail++;
        }
    }
    if (tail == nullptr)
        tail = const_cast<char*>("");
    char line[0x80];
    BlStrPrintf(__FILE__, __LINE__, line, sizeof(line), "%s%s", head, tail);
    char name[0x80];
    u32 count;
    u32 target;
    if (BlHash("kill") == command) {
        BlStrPrintf(__FILE__, __LINE__, name, sizeof(name), "%u%u%u%s", group, BlHash(goal.desc), goal.args[0],
            "killcount");
        count = blSingleton<EpisodeManager>::Instance()->GetQuestManager()->GetVariableValue(BlHash(name));
        target = goal.args[1];
        if (target < count)
            count = target;
        BlStrPrintf(__FILE__, __LINE__, text, size, "%s (%u/%u)", line, count, target);
    } else if (BlHash("scavenge") == command) {
        BlStrPrintf(__FILE__, __LINE__, name, sizeof(name), "%u%u%u%s", group, BlHash(goal.desc), goal.args[0],
            "scavenge");
        count = blSingleton<EpisodeManager>::Instance()->GetQuestManager()->GetVariableValue(BlHash(name));
        target = goal.args[1];
        if (target < count)
            count = target;
        BlStrPrintf(__FILE__, __LINE__, text, size, "%s (%u/%u)", line, count, target);
    } else if (BlHash("fetch") == command) {
        BlStrPrintf(__FILE__, __LINE__, name, sizeof(name), "%u%u%u%s", group, BlHash(goal.desc), goal.args[0],
            "fetch");
        count = blSingleton<EpisodeManager>::Instance()->GetQuestManager()->GetVariableValue(BlHash(name));
        target = goal.args[1];
        if (target < count)
            count = target;
        BlStrPrintf(__FILE__, __LINE__, text, size, "%s (%u/%u)", line, count, target);
    } else if (BlHash("task") == command) {
        BlStrPrintf(__FILE__, __LINE__, name, sizeof(name), "%u%u%u%u%s", group, BlHash(goal.desc), goal.args[0],
            goal.args[1], "task");
        count = blSingleton<EpisodeManager>::Instance()->GetQuestManager()->GetVariableValue(BlHash(name));
        target = goal.args[2];
        if (target < count)
            count = target;
        BlStrPrintf(__FILE__, __LINE__, text, size, "%s (%u/%u)", line, count, target);
    } else if (BlHash("survive") == command) {
        // the count is always 0 here
        count = 0;
        target = goal.args[1];
        if (target < count)
            count = target;
        BlStrPrintf(__FILE__, __LINE__, text, size, "%s (%u/%u)", line, count, goal.args[1]);
    } else {
        BlStrPrintf(__FILE__, __LINE__, text, size, "%s ", line);
    }
}

// 002a6000: a goal's plate: icon, title, up to three shown goals with check boxes in a nine patch, a progress
// bar, the time left and the rewards. the active goal's plate is highlighted, the others faded.
TodoHud::SGoalPlate* TodoHud::CreateGoalPlate(const blQuestTodoGroup* group)
{
    if (group->numGoals == 0)
        return nullptr;
    EpisodeManager* episodes = blSingleton<EpisodeManager>::Instance();
    blRenderManager* render = blSingleton<blRenderManager>::Instance();
    blStringManager* strings = blSingleton<blStringManager>::Instance();
    ZFQuests* quests = episodes->GetQuestManager();
    SGoalPlate* plate = new SGoalPlate;
    memset(plate, 0, sizeof(SGoalPlate));
    plate->pGroup = group;
    plate->pScene = blSceneObject::CreateAsBl2D("goals_inner_frame.bl2d", kZAMF_DefaultMaterial, 0,
        GetHudSceneBatchLoaderForDevice());
    plate->pScene->SetUniqueID(plate->pScene->GetUniqueID() + m_unknownF70 + 1);
    plate->pScene->ColourBl2DSprite(BlHash("task_bar_bg"), BlColour_FromHexString("4E3E8E"));
    plate->pIcon = blSceneObject::CreateAsSprite(BlHash("temp_icon"), kZAMF_UIMaterial, GetAtlasForDevice("ui.blta"));
    plate->pIcon->SetPosition(plate->pIcon->GetRealWidth() / 2.0f, plate->pIcon->GetRealHeight() / 2.0f);
    plate->pIcon->FlipY();
    plate->pIcon->SetUniqueID(group->name);
    plate->pSelectedIcon = blSceneObject::CreateAsSprite(BlHash("task_followed_icon"), kZAMF_UIMaterial,
        GetAtlasForDevice("ui.blta"));
    // faithful: placed by the other icon's size
    plate->pSelectedIcon->SetPosition(plate->pIcon->GetRealWidth() / 2.0f, plate->pIcon->GetRealHeight() / 2.0f);
    plate->pSelectedIcon->FlipY();
    plate->pSelectedIcon->SetUniqueID(group->name);
    plate->pTitle = blSceneObject::CreateAsFont(BlHash("goal_title"), strings->GetLocalizedString(group->title, 0x80),
        GetTitleFontForDevice(), kZAMF_DefaultFontMaterial, 0x80, static_cast<blTextAlign>(2), 1, __FILE__, __LINE__);
    plate->pBox = blSceneObject::CreateAsNinePatch(BlHash("goal_top_left"), BlHash("goal_top"),
        BlHash("goal_top_right"), BlHash("goal_left"), BlHash("goal_middle"), BlHash("goal_right"),
        BlHash("goal_bot_left"), BlHash("goal_bot"), BlHash("goal_bot_right"), GetAtlasForDevice("ui.blta"),
        kZAMF_UIMaterial);
    plate->pBox->SetWidth(519.0f);
    u32 doneTotal = 0;
    u32 countTotal = 0;
    f32 height = 0.0f;
    for (u32 i = 0; i < group->numGoals && plate->numEntries < 3; i++) {
        const blQuestTodoGoal& goal = group->goals[i];
        if (strstr(goal.desc, "HIDDEN") != nullptr)
            continue;
        blSceneObject* text = blSceneObject::CreateAsFont(BlHash("goal_entry") + plate->numEntries,
            strings->GetLocalizedString(goal.desc, 0x80), GetDefaultFontForDevice(), kZAMF_DefaultFontMaterial, 0x100,
            static_cast<blTextAlign>(2), 0, __FILE__, __LINE__);
        text->GetFontInfo()->align = static_cast<blTextAlign>(0);
        text->SetWidth(400.0f);
        u32 done = 0;
        u32 count;
        int value = L_GetGoalProgress(goal, group->name);
        if (value == 1) {
            count = 1;
        } else {
            count = value / 1000;
            done = value % 1000;
        }
        countTotal += count;
        blSceneObject* box = blSceneObject::CreateAsSprite(BlHash("task_check_box"), kZAMF_UIMaterial,
            GetAtlasForDevice("ui.blta"));
        plate->pBox->GetNode()->AddChild(box);
        box->SetPosition(-220.0f, 0.0f);
        box->FlipY();
        int state = BlQuests_GetGoalState(quests->GetQuestHandle(), group, &goal);
        blSceneObject* check = nullptr;
        if (state == 1) {
            doneTotal += count;
            check = blSceneObject::CreateAsSprite(BlHash("task_checkmark"), kZAMF_UIMaterial,
                GetAtlasForDevice("ui.blta"));
            plate->pBox->GetNode()->AddChild(check);
            check->SetPosition(-220.0f, 0.0f);
            check->FlipY();
        } else {
            doneTotal += done;
        }
        plate->pBox->GetNode()->AddChild(text);
        height = height + render->GetTextHeight(text, static_cast<blTextAlign>(0));
        if (plate->numEntries != 0)
            height = height + 5.0f;
        SGoalEntry& entry = plate->entries[plate->numEntries++];
        entry.pText = text;
        entry.pCheckBox = box;
        entry.pCheck = check;
    }
    u32 cash = 0;
    u32 gold = 0;
    u32 energy = 0;
    for (u32 i = 0; i < group->complete.numRewards; i++) {
        const blQuestReward& reward = group->complete.rewards[i];
        if (reward.values[0] == BlHash("cash"))
            cash = reward.values[1];
        else if (reward.values[0] == BlHash("gold"))
            gold = reward.values[1];
        else if (reward.values[0] == BlHash("energy"))
            energy = reward.values[1];
    }
    if (cash + gold + energy != 0 || (group->expirySecs != -1 && group->expirySecs != 0))
        height = height + 25.0f;
    f32 y = -height / 2.0f + 30.0f;
    for (u32 i = 0; i < plate->numEntries; i++) {
        f32 textHeight = render->GetTextHeight(plate->entries[i].pText, static_cast<blTextAlign>(0));
        plate->entries[i].pCheckBox->SetY(y);
        plate->entries[i].pText->SetY(textHeight / 2.0f - 16.0f + y);
        if (plate->entries[i].pCheck != nullptr)
            plate->entries[i].pCheck->SetY(y);
        y = y + (textHeight + 5.0f);
    }
    plate->pBar = blSceneObject::CreateAsThreePatch(BlHash("front_bar_left"), BlHash("front_bar_middle"),
        BlHash("front_bar_right"), GetAtlasForDevice("ui.blta"), kZAMF_UIMaterial);
    plate->pBar->SetAnchor(static_cast<bl2DAnchor>(3));
    plate->pBar->SetWidth(static_cast<f32>(doneTotal) / static_cast<f32>(countTotal) * L_GetUnknown312());
    plate->pBar->SetColour(BlColour_FromHexString("13D3C3"), 0xffffffff);
    if (doneTotal == 0)
        plate->pBar->SetVisible(0);
    char progress[0x20];
    BlMemZero(progress, sizeof(progress));
    BlStrPrintf(__FILE__, __LINE__, progress, sizeof(progress), "%u/%u", doneTotal, countTotal);
    plate->pProgress = blSceneObject::CreateAsFont(BlHash("goal_reward_info"), progress, GetDefaultFontForDevice(),
        kZAMF_DefaultFontMaterial, 0x80, static_cast<blTextAlign>(2), 1, __FILE__, __LINE__);
    plate->pTimer = blSceneObject::CreateAsFont(BlHash("goal_reward_info"), "6d 88hrs 60mins",
        GetDefaultFontForDevice(), kZAMF_DefaultFontMaterial, 0x80, static_cast<blTextAlign>(2), 1, __FILE__,
        __LINE__);
    plate->pTimer->SetColour(BlColour_FromHexString("62C5D6"), 0xffffffff);
    if (group->expirySecs == -1 || group->expirySecs == 0) {
        plate->pTimer->SetText("", 0x20, __FILE__, __LINE__);
    } else {
        void* handle = episodes->GetQuestManager()->GetQuestHandle();
        u32 seconds = static_cast<u32>(BlQuests_SecondsUntilExpiry(handle, group));
        char time[0x80];
        BlSecondsDurationInFriendlySuperShort(time, sizeof(time),
            static_cast<u32>(static_cast<int>(static_cast<f64>(seconds))));
        plate->pTimer->SetText(time, 0x80, __FILE__, __LINE__);
    }
    plate->pBox->GetNode()->AddChild(plate->pTimer);
    plate->pTimer->GetFontInfo()->align = static_cast<blTextAlign>(0);
    plate->pTimer->SetPosition(-125.0f, height / 2.0f - 38.0f);
    char icon[0x80];
    char rewards[0x80];
    BlStrPrintf(__FILE__, __LINE__, icon, sizeof(icon), "");
    BlStrPrintf(__FILE__, __LINE__, rewards, sizeof(rewards), "");
    if (cash != 0) {
        AddRichTextIcon(icon, sizeof(icon), kZAMF_FontIcon_Cash, 0);
        BlStrPrintf(__FILE__, __LINE__, rewards, sizeof(rewards), "%s +%u", icon, cash);
    }
    if (gold != 0) {
        AddRichTextIcon(icon, sizeof(icon), kZAMF_FontIcon_Gold, 0);
        BlStrPrintf(__FILE__, __LINE__, rewards, sizeof(rewards), " %s +%u", icon, gold);
    }
    if (energy != 0) {
        AddRichTextIcon(icon, sizeof(icon), kZAMF_FontIcon_EnergyCurrency, 0);
        BlStrPrintf(__FILE__, __LINE__, rewards, sizeof(rewards), " %s +%u", icon, energy);
    }
    BlStrCpy(icon, rewards, sizeof(icon));
    plate->pReward = blSceneObject::CreateAsFont(BlHash("goal_reward_info"), icon, GetDefaultFontForDevice(),
        kZAMF_DefaultFontMaterial, 0x80, static_cast<blTextAlign>(2), 1, __FILE__, __LINE__);
    plate->pReward->SetWidth(200.0f);
    plate->pReward->GetFontInfo()->align = static_cast<blTextAlign>(1);
    plate->pReward->SetPosition(40.0f, height / 2.0f - 38.0f);
    plate->pBox->GetNode()->AddChild(plate->pReward);
    render->RegisterBl2DSpriteReplacement(plate->pScene, BlHash("goal_title_marker"), plate->pTitle);
    render->RegisterBl2DSpriteReplacement(plate->pScene, BlHash("goals_progress_bar_marker"), plate->pBar);
    render->RegisterBl2DSpriteReplacement(plate->pScene, BlHash("completion_text_marker"), plate->pProgress);
    render->RegisterBl2DSpriteReplacement(plate->pScene, BlHash("nine_patch_marker"), plate->pBox);
    if (plate->pGroup->name == m_activeGoal.name) {
        render->RegisterBl2DSpriteReplacement(plate->pScene, BlHash("icon_marker"), plate->pSelectedIcon);
        for (u32 i = 0; i < plate->numEntries; i++) {
            if (plate->entries[i].pCheck != nullptr)
                plate->entries[i].pCheck->SetColour(BlColour_FromHexString("F3C903"), 0xffffffff);
            plate->entries[i].pCheckBox->SetColour(BlColour_FromHexString("F3C903"), 0xffffffff);
        }
        plate->pScene->SetFade(0.0f);
    } else {
        render->RegisterBl2DSpriteReplacement(plate->pScene, BlHash("icon_marker"), plate->pIcon);
        for (u32 i = 0; i < plate->numEntries; i++) {
            if (plate->entries[i].pCheck != nullptr)
                plate->entries[i].pCheck->SetColour(BlColour_FromHexString("32C2A8"), 0xffffffff);
            plate->entries[i].pCheckBox->SetColour(BlColour_FromHexString("32C2A8"), 0xffffffff);
        }
        plate->pScene->SetFade(0.5f);
    }
    plate->pBox->SetPosition(-1.0f, height / 2.0f);
    plate->pBox->SetHeight(height);
    plate->pScene->SetHeight(plate->pScene->GetHeight() + height);
    return plate;
}

// 002a70e4: an achievement's plate: icon, title, a progress bar and the percent done (or COMPLETE!).
TodoHud::SAchievementPlate* TodoHud::CreateAchievementPlate(AchievementManager::SAchievementData* data)
{
    if (data == nullptr)
        return nullptr;
    f32 count = static_cast<f32>(blSingleton<AchievementManager>::Instance()->GetFlagCount(data->flag));
    SAchievementPlate* plate = new SAchievementPlate;
    plate->pScene = nullptr;
    plate->pIcon = nullptr;
    plate->pTitle = nullptr;
    plate->pBar = nullptr;
    plate->pText = nullptr;
    plate->pData = nullptr;
    plate->pData = data;
    plate->pScene = blSceneObject::CreateAsBl2D("achievements_inner_frame.bl2d", kZAMF_DefaultMaterial, 0,
        GetHudSceneBatchLoaderForDevice());
    plate->pScene->SetUniqueID(plate->pScene->GetUniqueID() + m_unknownFA4 + 1);
    plate->pScene->ColourBl2DSprite(BlHash("task_bar_bg"), BlColour_FromHexString("4E3E8E"));
    plate->pScene->SetHeight(plate->pScene->GetHeight() + 4.0f);
    plate->pIcon = blSceneObject::CreateAsSprite(data->icon, kZAMF_UIMaterial, GetAtlasForDevice("ui.blta"));
    plate->pIcon->SetPosition(plate->pIcon->GetRealWidth() / 2.0f, plate->pIcon->GetRealHeight() / 2.0f);
    plate->pIcon->FlipY();
    plate->pTitle = blSceneObject::CreateAsFont(BlHash("goal_title"),
        blSingleton<blStringManager>::Instance()->GetLocalizedString(data->name, 0x80), GetTitleFontForDevice(),
        kZAMF_DefaultFontMaterial, 0x80, static_cast<blTextAlign>(2), 1, __FILE__, __LINE__);
    plate->pTitle->SetColour(0xffffffff, 0xffffffff);
    plate->pBar = blSceneObject::CreateAsThreePatch(BlHash("front_bar_left"), BlHash("front_bar_middle"),
        BlHash("front_bar_right"), GetAtlasForDevice("ui.blta"), kZAMF_UIMaterial);
    plate->pBar->SetWidth(BlMax(BlMin(count / static_cast<f32>(data->target), 1.0f) * L_GetUnknown312(), 30.0f));
    plate->pBar->SetAnchor(static_cast<bl2DAnchor>(3));
    plate->pBar->SetColour(BlColour_FromHexString("13D3C3"), 0xffffffff);
    if (count == 0.0f)
        plate->pBar->SetVisible(0);
    char text[0x20];
    if (static_cast<f32>(data->target) <= count) {
        BlStrPrintf(__FILE__, __LINE__, text, sizeof(text), "COMPLETE!");
        plate->pText = blSceneObject::CreateAsFont(BlHash("goal_reward_info"),
            blSingleton<blStringManager>::Instance()->GetLocalizedString(text, 0x20), GetTitleFontForDevice(),
            kZAMF_DefaultFontMaterial, 0x20, static_cast<blTextAlign>(2), 1, __FILE__, __LINE__);
        plate->pText->SetPosition(-7.0f, 0.0f);
        plate->pText->SetColour(0xff000000, 0xffffffff);
        plate->pBar->SetColour(BlColour_FromHexString("f7c209"), 0xffffffff);
    } else {
        BlStrPrintf(__FILE__, __LINE__, text, sizeof(text), "%u%s",
            static_cast<u32>(count / static_cast<f32>(data->target) * 100.0f), "%%");
        plate->pText = blSceneObject::CreateAsFont(BlHash("goal_reward_info"), text, GetDefaultFontForDevice(),
            kZAMF_DefaultFontMaterial, 0x20, static_cast<blTextAlign>(2), 1, __FILE__, __LINE__);
    }
    blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(plate->pScene,
        BlHash("achievement_title_marker"), plate->pTitle);
    blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(plate->pScene, BlHash("icon_marker"),
        plate->pIcon);
    blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(plate->pScene,
        BlHash("achievement_progress_bar_marker"), plate->pBar);
    blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(plate->pScene,
        BlHash("completion_text_marker"), plate->pText);
    blSingleton<blEffectManager>::Instance()->MakeButton(plate->pScene, BlHash("more_info_btn"),
        BlHash("more_info_btn_down"), this, &TodoHud::OnTouchMoreAchievementInfo, 0, plate, 0, 0,
        blEffectManager::kDefaultButtonSound);
    return plate;
}

// 002a7be0: the episode progress plate: deaths, quests, scavenges, kills and secrets against the score table,
// each with a bar, and the quit episode button. returns the plate (its scene first).
blSceneObject** TodoHud::CreateProgressPlate()
{
    blSceneObject** plate = new blSceneObject*;
    *plate = nullptr;
    *plate = blSceneObject::CreateAsBl2D("achievements_inner_frame.bl2d", kZAMF_DefaultMaterial, 0,
        GetHudSceneBatchLoaderForDevice());
    (*plate)->SetUniqueID((*plate)->GetUniqueID() + 1);
    (*plate)->SetAnimState(static_cast<blSceneObject::EBl2DAnim_State>(1), BlHash("default ambient"), 0);
    (*plate)->ColourBl2DSprite(BlHash("task_bar_bg"), BlColour_FromHexString("4E3E8E"));
    (*plate)->SetHeight(430.0f);
    blSceneObject* label = nullptr;
    blSceneObject* amount = nullptr;
    blSceneObject* bar = nullptr;
    EpisodeManager* episodes = blSingleton<EpisodeManager>::Instance();
    SScoringData target;
    SScoreTable table = episodes->GetScoreTable();
    memcpy(&target, &table, sizeof(target));
    SScoringData current;
    BlMemCpy(&current, episodes->GetScoringData(), sizeof(current));
    char name[0x80];
    char text[0x20];
    char marker[0x80];
    for (u32 i = 0; i <= 4; i++) {
        f32 fraction = 1.0f;
        u32 colour = BlColour_FromHexString("13D3C3");
        int complete = 0;
        switch (i) {
        case 0:
            BlStrCpy(name, "death", sizeof(name));
            label = blSceneObject::CreateAsFont(BlHash("numbers_deaths_label"),
                blSingleton<blStringManager>::Instance()->GetLocalizedString("number of deaths", 0x81),
                GetTitleFontForDevice(), kZAMF_DefaultFontMaterial, 0x80, static_cast<blTextAlign>(2), 1, __FILE__,
                __LINE__);
            BlStrPrintf(__FILE__, __LINE__, text, sizeof(text), "%u/%u", current.values[4], target.values[4]);
            amount = blSceneObject::CreateAsFont(BlHash("numbers_deaths_amount"), text, GetTitleFontForDevice(),
                kZAMF_DefaultFontMaterial, 0x80, static_cast<blTextAlign>(2), 1, __FILE__, __LINE__);
            // the bar stays full; red past the limit
            if (static_cast<f32>(current.values[4]) > static_cast<f32>(target.values[4]))
                colour = BlColour_FromHexString("E92727");
            break;
        case 1:
            BlStrCpy(name, "quest", sizeof(name));
            label = blSceneObject::CreateAsFont(BlHash("quests_completed_label"),
                blSingleton<blStringManager>::Instance()->GetLocalizedString("quests completed", 0x81),
                GetTitleFontForDevice(), kZAMF_DefaultFontMaterial, 0x80, static_cast<blTextAlign>(2), 1, __FILE__,
                __LINE__);
            BlStrPrintf(__FILE__, __LINE__, text, sizeof(text), "%u/%u", current.values[0], target.values[0]);
            amount = blSceneObject::CreateAsFont(BlHash("quests_completed_amount"), text, GetTitleFontForDevice(),
                kZAMF_DefaultFontMaterial, 0x80, static_cast<blTextAlign>(2), 1, __FILE__, __LINE__);
            fraction = static_cast<f32>(current.values[0]) / static_cast<f32>(target.values[0]);
            if (current.values[0] >= target.values[0])
                complete = 1;
            break;
        case 2:
            BlStrCpy(name, "scavenge", sizeof(name));
            label = blSceneObject::CreateAsFont(BlHash("scavenge_done_label"),
                blSingleton<blStringManager>::Instance()->GetLocalizedString("things scavenged", 0x81),
                GetTitleFontForDevice(), kZAMF_DefaultFontMaterial, 0x80, static_cast<blTextAlign>(2), 1, __FILE__,
                __LINE__);
            BlStrPrintf(__FILE__, __LINE__, text, sizeof(text), "%u/%u", current.values[1], target.values[1]);
            amount = blSceneObject::CreateAsFont(BlHash("scavenge_done_amount"), text, GetTitleFontForDevice(),
                kZAMF_DefaultFontMaterial, 0x80, static_cast<blTextAlign>(2), 1, __FILE__, __LINE__);
            fraction = static_cast<f32>(current.values[1]) / static_cast<f32>(target.values[1]);
            if (current.values[1] >= target.values[1])
                complete = 1;
            break;
        case 3:
            BlStrCpy(name, "kills", sizeof(name));
            label = blSceneObject::CreateAsFont(BlHash("zombies_killed_label"),
                blSingleton<blStringManager>::Instance()->GetLocalizedString("zombies killed", 0x81),
                GetTitleFontForDevice(), kZAMF_DefaultFontMaterial, 0x80, static_cast<blTextAlign>(2), 1, __FILE__,
                __LINE__);
            BlStrPrintf(__FILE__, __LINE__, text, sizeof(text), "%u/%u", current.values[2], target.values[2]);
            amount = blSceneObject::CreateAsFont(BlHash("zombies_killed_amount"), text, GetTitleFontForDevice(),
                kZAMF_DefaultFontMaterial, 0x80, static_cast<blTextAlign>(2), 1, __FILE__, __LINE__);
            fraction = static_cast<f32>(current.values[2]) / static_cast<f32>(target.values[2]);
            if (current.values[2] >= target.values[2])
                complete = 1;
            break;
        case 4:
            BlStrCpy(name, "secrets", sizeof(name));
            label = blSceneObject::CreateAsFont(BlHash("secrets_found_label"),
                blSingleton<blStringManager>::Instance()->GetLocalizedString("secrets located", 0x81),
                GetTitleFontForDevice(), kZAMF_DefaultFontMaterial, 0x80, static_cast<blTextAlign>(2), 1, __FILE__,
                __LINE__);
            BlStrPrintf(__FILE__, __LINE__, text, sizeof(text), "%u/%u", current.values[3], target.values[3]);
            amount = blSceneObject::CreateAsFont(BlHash("secrets_found_amount"), text, GetTitleFontForDevice(),
                kZAMF_DefaultFontMaterial, 0x80, static_cast<blTextAlign>(2), 1, __FILE__, __LINE__);
            fraction = static_cast<f32>(current.values[3]) / static_cast<f32>(target.values[3]);
            if (current.values[3] >= target.values[3])
                complete = 1;
            break;
        }
        label->SetColour(0xffffffff, 0xffffffff);
        amount->SetColour(0xffffffff, 0xffffffff);
        if (complete != 0) {
            fraction = 1.0f;
            colour = BlColour_FromHexString("f7c209");
            label->SetColour(0xff000000, 0xffffffff);
        }
        f32 width = BlMax(BlMin(fraction, 1.0f) * L_GetUnknown312(), 30.0f);
        bar = blSceneObject::CreateAsThreePatch(BlHash("front_bar_left"), BlHash("front_bar_middle"),
            BlHash("front_bar_right"), GetAtlasForDevice("ui.blta"), kZAMF_UIMaterial);
        bar->SetAnchor(static_cast<bl2DAnchor>(3));
        bar->SetColour(colour, 0xffffffff);
        bar->SetWidth(width);
        BlStrPrintf(__FILE__, __LINE__, marker, sizeof(marker), "%s_bar_marker", name);
        blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(*plate, BlHash(marker), bar);
        BlStrPrintf(__FILE__, __LINE__, marker, sizeof(marker), "%s_text_marker_1", name);
        blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(*plate, BlHash(marker), label);
        BlStrPrintf(__FILE__, __LINE__, marker, sizeof(marker), "%s_text_marker_2", name);
        blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(*plate, BlHash(marker), amount);
    }
    label = blSceneObject::CreateAsFont(BlHash("quit_episode_text"),
        blSingleton<blStringManager>::Instance()->GetLocalizedString("Quit Episode", 0x81), GetTitleFontForDevice(),
        kZAMF_DefaultFontMaterial, 0x80, static_cast<blTextAlign>(2), 1, __FILE__, __LINE__);
    blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(*plate, BlHash("quit_episode_text_marker"),
        label);
    blSingleton<blEffectManager>::Instance()->MakeButton(*plate, BlHash("quit_episode_btn"),
        BlHash("quit_episode_btn_down"), this, &TodoHud::OnTouchQuitEpisode, 0, plate, 0, 0,
        blEffectManager::kDefaultButtonSound);
    blSingleton<blEffectManager>::Instance()->DisableButton(*plate, BlHash("quit_episode_btn"), 0);
    return plate;
}

// 002a34bc: the team search tab: the teams found for the name typed (but ours), with their rank and score in
// the current event.
void TodoHud::PopulateSearchTab()
{
    if (blSingleton<blTeamManager>::Instance()->IsTeamsDisabled() != 0) {
        SetSocialTopBar(5, "Teams Unavailable");
        ShowLoadingText("Teams are currently unavailable");
        return;
    }
    void* web = blSingleton<blNetworkManager>::Instance()->GetWebInterface();
    if (BlWeb_RemoteConstUIntVal(web, BlHash("zamf_team_non_english_disable"), 0) != 0 &&
        BlStrCmp(BlGetDeviceLanguage(), "en") != 0)
        return;
    ZFEventManager::SEvent* event = blSingleton<ZFEventManager>::Instance()->GetActiveEventData();
    if (event == nullptr)
        event = blSingleton<ZFEventManager>::Instance()->GetMostRecentEvent();
    m_pCarousel->RemoveEventCallback(0x384, this, &TodoHud::OnSelectContact);
    m_pCarousel->RemoveEventCallback(0x384, this, &TodoHud::OnSelectTeamPlate);
    SetSocialTopBar(5, "Enter Team Name:");
    if (m_searchName[0] == '\0') {
        ShowLoadingText("Search for a Team by name!");
        SetSearchText("<team>");
        return;
    }
    SetSearchText(m_searchName);
    HideLoadingText();
    ZFMultiplayer* multiplayer = blSingleton<ZFMultiplayer>::Instance();
    if (multiplayer->GetNumCachedSearchGroups() == 0) {
        blSingleton<blStringManager>::Instance()->RemoveString(BlHash("team_name"));
        blSingleton<blStringManager>::Instance()->AddString(BlHash("team_name"), m_searchName, 0);
        ShowLoadingText("The team %team_name% was not found");
        return;
    }
    u32 i = multiplayer->GetNumCachedSearchGroups();
    while (static_cast<int>(--i) >= 0) {
        ZFMultiplayer::SGroup* group = &(*multiplayer->GetCachedSearchGroups())[i];
        if (BlHash(group->name) == BlHash(blSingleton<blTeamManager>::Instance()->GetTeamName()))
            continue;
        // only the score of the ranking is set in the original
        ZFEventManager::SEventRanking ranking;
        BlMemZero(&ranking, sizeof(ranking));
        ranking.score = group->score;
        STeamPlate* plate = CreateTeamPlate(0, group, ranking, i, BlHash(group->name), 0xffffffff);
        plate->pName->SetText(group->name, 0x20, __FILE__, __LINE__);
        char text[0x20];
        BlStrPrintf(__FILE__, __LINE__, text, sizeof(text), "-", group->score);
        plate->pScore->SetText(text, 0x20, __FILE__, __LINE__);
        BlStrPrintf(__FILE__, __LINE__, text, sizeof(text), "-", 0);
        plate->pRank->SetText(text, 0x20, __FILE__, __LINE__);
        plate->pScene->SetHeight(plate->pScene->GetHeight() + 20.0f);
        if (event != nullptr) {
            ZFEventManager::SGroupRanking* rank =
                blSingleton<ZFEventManager>::Instance()->GetGroupRankingForEvent(group->name, event->id);
            if (rank != nullptr) {
                BlStrPrintf(__FILE__, __LINE__, text, sizeof(text), "%u", rank->score);
                plate->pScore->SetText(text, 0x20, __FILE__, __LINE__);
                BlStrPrintf(__FILE__, __LINE__, text, sizeof(text), "%u", rank->rank);
                plate->pRank->SetText(text, 0x20, __FILE__, __LINE__);
            }
        }
        m_pCarousel->AddItem(plate->pScene);
    }
}

// a player plate's score and rank texts from the player's ranking in the event, when it has one.
static void L_SetPlayerEventRank(TodoHud::STeamPlate* plate, u32 player, const ZFEventManager::SEvent* event)
{
    char text[0x20];
    if (event == nullptr)
        return;
    ZFEventManager::SEventRanking* ranking =
        blSingleton<ZFEventManager>::Instance()->GetPlayerRankingForEvent(player, event->id);
    if (ranking == nullptr)
        return;
    BlStrPrintf(__FILE__, __LINE__, text, 0x20, "%u", ranking->score);
    plate->pScore->SetText(text, 0x20, __FILE__, __LINE__);
    BlStrPrintf(__FILE__, __LINE__, text, 0x20, "%u", ranking->rank + 1);
    plate->pRank->SetText(text, 0x20, __FILE__, __LINE__);
}

// "-" for a plate's score and rank. the extra args are faithful.
static void L_ClearPlateScore(TodoHud::STeamPlate* plate)
{
    char text[0x20];
    BlStrPrintf(__FILE__, __LINE__, text, 0x20, "-");
    plate->pScore->SetText(text, 0x20, __FILE__, __LINE__);
    BlStrPrintf(__FILE__, __LINE__, text, 0x20, "-");
    plate->pRank->SetText(text, 0x20, __FILE__, __LINE__);
}

// 002a8fe8: the team tab: the own team (leader, members, friends to invite), a looked up team (m_teamData, asked for
// again every second until it comes or 5 seconds pass), or the random teams to join when on no team.
void TodoHud::PopulateTeamTab(blEvent* event)
{
    char text[0x80];
    if (m_unknown7BC == 0)
        return;
    if (blSingleton<blTeamManager>::Instance()->IsTeamsDisabled() != 0) {
        SetSocialTopBar(1, "Teams Unavailable");
        ShowLoadingText("Teams are currently unavailable");
        return;
    }
    bool disabled;
    if (BlWeb_RemoteConstUIntVal(blSingleton<blNetworkManager>::Instance()->GetWebInterface(),
            BlHash("zamf_team_non_english_disable"), 0) == 0 ||
        BlStrCmp(BlGetDeviceLanguage(), "en") == 0)
        disabled = false;
    else
        disabled = true;
    if (disabled)
        return;
    ZFMultiplayer* multiplayer = blSingleton<ZFMultiplayer>::Instance();
    const char* teamName = blSingleton<blTeamManager>::Instance()->GetTeamName();
    u32 shownTeam = 0;
    u32 teamHash = BlHash(teamName);
    char onTeam = teamName[0];
    if (m_teamData.name[0] != '\0')
        shownTeam = BlHash(m_teamData.name);
    if (m_pUnknown224 != nullptr) {
        blSingleton<blObjectManager>::Instance()->PrepareToDelete(m_pUnknown224);
        m_pUnknown224 = nullptr;
    }
    ZFEventManager::SEvent* activeEvent = blSingleton<ZFEventManager>::Instance()->GetActiveEventData();
    if (activeEvent == nullptr)
        activeEvent = blSingleton<ZFEventManager>::Instance()->GetMostRecentEvent();
    if (activeEvent != nullptr) {
        m_pUnknown224 = blSceneObject::CreateAsSprite(BlHash(activeEvent->smallIcon), kZAMF_DefaultMaterial,
            GetAtlasForDevice("ui.blta"));
        m_pUnknown224->FlipY();
        m_pUnknown224->SetPosition(m_pUnknown224->GetWidth() / 2.0f, m_pUnknown224->GetHeight() / -2.0f);
        blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(m_pSocialTop,
            BlHash("currency_icon_marker"), m_pUnknown224);
    }
    if (onTeam != '\0' || shownTeam != 0) {
        if (onTeam != '\0' && (shownTeam == 0 || shownTeam == teamHash)) {
            // the own team
            ZFMultiplayer::SGroup* team = blSingleton<blTeamManager>::Instance()->GetTeam();
            SetSocialTopBar(2, blSingleton<blTeamManager>::Instance()->GetTeamName());
            SetGroupMemeberCount(team);
            SetGroupRank(blSingleton<blTeamManager>::Instance()->GetTeamRank());
            SetGroupScore(blSingleton<blTeamManager>::Instance()->GetTeamScore());
            if (activeEvent != nullptr) {
                ZFEventManager::SGroupRanking* rank =
                    blSingleton<ZFEventManager>::Instance()->GetGroupRankingForEvent(team->name, activeEvent->id);
                if (rank != nullptr) {
                    SetGroupRank(rank->rank);
                    SetGroupScore(rank->score);
                }
            }
            SetGroupIcon(team->iconFront, team->iconBack, team->frontColour, team->backColour);
            u32 leader = BlHash(team->owner);
            u32 self = BlHash(blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetUUID());
            ShowLoadingText("Loading teams...");
            ZFMultiplayer::SMPPlayerData* player = multiplayer->GetCachedPlayer(team->owner);
            if (player != nullptr) {
                // the ranking is not set in the original
                ZFEventManager::SEventRanking ranking;
                BlMemZero(&ranking, sizeof(ranking));
                STeamPlate* plate = CreateTeamPlate(4, team, ranking, m_teamPlateCount, BlHash(team->owner), 0xffffffff);
                if (leader == self)
                    BlStrPrintf(__FILE__, __LINE__, text, 0x80, "You (Leader)");
                else
                    BlStrPrintf(__FILE__, __LINE__, text, 0x80, "%s (Leader)", player->displayName);
                plate->pName->SetText(text, 0x80, __FILE__, __LINE__);
                L_ClearPlateScore(plate);
                L_SetPlayerEventRank(plate, BlHash(team->owner), activeEvent);
                plate->pScene->SetHeight(plate->pScene->GetHeight() + 20.0f);
                m_pCarousel->AddItem(plate->pScene);
            }
            for (u32 i = 0; i < 10; i++) {
                if (team->members[i].unknown48 == 0)
                    continue;
                ZFMultiplayer::SMPPlayerData* member = multiplayer->GetCachedPlayer(team->members[i].name);
                if (member == nullptr)
                    continue;
                if (BlHash(team->members[i].name) == BlHash(team->owner))
                    continue;
                ZFEventManager::SEventRanking ranking;
                BlMemZero(&ranking, sizeof(ranking));
                STeamPlate* plate = CreateTeamPlate(2, team, ranking, m_teamPlateCount, BlHash(member->uuid),
                    0xffffffff);
                plate->pName->SetText(member->displayName, 0x20, __FILE__, __LINE__);
                if (BlHash(member->uuid) == BlHash(blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetUUID()))
                    plate->pName->SetText("You", 0x20, __FILE__, __LINE__);
                L_ClearPlateScore(plate);
                L_SetPlayerEventRank(plate, BlHash(team->members[i].name), activeEvent);
                plate->pScene->SetHeight(plate->pScene->GetHeight() + 20.0f);
                m_pCarousel->AddItem(plate->pScene);
            }
            if (blSingleton<blTeamManager>::Instance()->CanInvitePlayers() != 0) {
                u32 count = multiplayer->NumAvailableFriends();
                for (u32 i = 0; i < count; i++) {
                    const ZFMultiplayer::SMPPlayerData* data =
                        reinterpret_cast<const ZFMultiplayer::SMPPlayerData*>(multiplayer->GetAvailableFriendData(i));
                    if (blSingleton<blTeamManager>::Instance()->CanInvitePlayer(data) == 0 || data == nullptr ||
                        data->available == 0)
                        continue;
                    SContactPlate* plate = CreateContactPlate(data, 1);
                    for (u32 j = 0; j < m_inviteCount; j++) {
                        // indexed by the friend and the result unused (faithful)
                        if (BlHash(data->name) == m_invites[i].player &&
                            static_cast<f64>(m_invites[i].time + 60) >= BlSecondsSinceReferenceDate(0)) {
                        }
                    }
                    if (m_contactCount == 50)
                        break;
                    m_contacts[m_contactCount++] = plate;
                    bool selected;
                    if (m_pSelectedContact == nullptr)
                        selected = true;
                    else
                        selected = BlHash(m_pSelectedContact->name) == BlHash(plate->pData->name);
                    if (selected) {
                        m_pSelectedContact = plate->pData;
                        plate->pScene->SetFade(0.0f);
                        plate->pScene->ColourBl2DSprite(BlHash("player_name_bg"), BlColour_FromHexString("16927C"));
                        plate->pScene->ColourBl2DSprite(BlHash("player_level_bg"), BlColour_FromHexString("16927C"));
                    } else {
                        plate->pScene->SetFade(0.5f);
                        plate->pScene->ColourBl2DSprite(BlHash("player_name_bg"), BlColour_FromHexString("A92A57"));
                        plate->pScene->ColourBl2DSprite(BlHash("player_level_bg"), BlColour_FromHexString("A92A57"));
                    }
                    m_pCarousel->AddItem(plate->pScene);
                }
            }
        } else {
            // a looked up team
            SetSocialTopBar(3, m_teamData.name);
            m_pCarousel->Clear(0);
            SetGroupMemeberCount(&m_teamData);
            SetGroupRank(0xffffffff);
            SetGroupScore(0xffffffff);
            if (activeEvent != nullptr) {
                ZFEventManager::SGroupRanking* rank =
                    blSingleton<ZFEventManager>::Instance()->GetGroupRankingForEvent(m_teamData.name, activeEvent->id);
                if (rank != nullptr) {
                    SetGroupRank(rank->rank);
                    SetGroupScore(rank->score);
                }
            }
            SetGroupIcon(m_teamData.iconFront, m_teamData.iconBack, m_teamData.frontColour, m_teamData.backColour);
            ZFMultiplayer::SMPPlayerData* player = multiplayer->GetCachedPlayer(m_teamData.owner);
            if (player == nullptr || m_unknown7C4 != 0) {
                ShowLoadingText("Loading team...");
                bool timedOut;
                if (m_unknown7E0 == 0 ||
                    !(BlSecondsSinceReferenceDate(0) - static_cast<f64>(static_cast<u32>(m_unknown7E0)) > 5.0))
                    timedOut = false;
                else
                    timedOut = true;
                if (timedOut) {
                    m_unknown7E0 = 0;
                    ShowLoadingText("Team unavailable");
                } else {
                    if (m_unknown7E0 == 0) {
                        multiplayer->GetCharacterSummary(nullptr, m_teamData.owner);
                        m_unknown7E0 = static_cast<int>(static_cast<u32>(BlSecondsSinceReferenceDate(0)));
                    }
                    blSingleton<blTimer>::Instance()->RemoveDelay(this, &TodoHud::PopulateTeamTab, nullptr);
                    blSingleton<blTimer>::Instance()->AddDelay(1000, this, &TodoHud::PopulateTeamTab, nullptr, 0);
                }
                return;
            }
            ZFEventManager::SEventRanking ranking;
            BlMemZero(&ranking, sizeof(ranking));
            STeamPlate* plate = CreateTeamPlate(4, &m_teamData, ranking, m_teamPlateCount, BlHash(player->uuid),
                0xffffffff);
            if (BlStrLen(player->displayName) < 3) {
                plate->pName->SetText("Leader", 0x20, __FILE__, __LINE__);
            } else {
                BlStrPrintf(__FILE__, __LINE__, text, 0x20, "%s (Leader)", player->displayName);
                plate->pName->SetText(text, 0x20, __FILE__, __LINE__);
            }
            L_ClearPlateScore(plate);
            L_SetPlayerEventRank(plate, BlHash(m_teamData.owner), activeEvent);
            plate->pScene->SetHeight(plate->pScene->GetHeight() + 20.0f);
            m_pCarousel->AddItem(plate->pScene);
            m_unknown7E0 = 0;
            for (u32 i = 0; i < 10; i++) {
                const ZFMultiplayer::SGroupMember& slot = m_teamData.members[i];
                if (BlHash(slot.name) == BlHash(m_teamData.owner) || slot.name[0] == '\0' || slot.unknown48 == 0)
                    continue;
                ZFMultiplayer::SMPPlayerData* member = multiplayer->GetCachedPlayer(slot.name);
                if (member == nullptr)
                    continue;
                BlMemZero(&ranking, sizeof(ranking));
                plate = CreateTeamPlate(2, &m_teamData, ranking, m_teamPlateCount, BlHash(member->uuid), 0xffffffff);
                if (BlStrLen(member->displayName) < 3)
                    plate->pName->SetText("member", 0x20, __FILE__, __LINE__);
                else
                    plate->pName->SetText(member->displayName, 0x20, __FILE__, __LINE__);
                L_ClearPlateScore(plate);
                L_SetPlayerEventRank(plate, BlHash(slot.name), activeEvent);
                plate->pScene->SetHeight(plate->pScene->GetHeight() + 20.0f);
                m_pCarousel->AddItem(plate->pScene);
            }
        }
    } else {
        // no team: the random teams to join
        SetSocialTopBar(1, "You aren't on a team!");
        m_pCarousel->Clear(0);
        blSingleton<blEffectManager>::Instance()->EnableButton(m_pSocialTop, BlHash("create_team_btn"));
        blSingleton<blEffectManager>::Instance()->EnableButton(m_pSocialTop, BlHash("find_team_btn"));
        for (u32 i = 0; i < multiplayer->GetNumCachedRandomGroups(); i++) {
            ZFMultiplayer::SGroup* group = &(*multiplayer->GetCachedRandomGroups())[i];
            ZFEventManager::SEventRanking ranking;
            BlMemZero(&ranking, sizeof(ranking));
            STeamPlate* plate = CreateTeamPlate(0, group, ranking, i, BlHash(group->name), 0xffffffff);
            plate->pName->SetText(group->name, 0x20, __FILE__, __LINE__);
            L_ClearPlateScore(plate);
            plate->pScene->SetHeight(plate->pScene->GetHeight() + 20.0f);
            if (activeEvent != nullptr) {
                ZFEventManager::SGroupRanking* rank =
                    blSingleton<ZFEventManager>::Instance()->GetGroupRankingForEvent(group->name, activeEvent->id);
                if (rank != nullptr) {
                    BlStrPrintf(__FILE__, __LINE__, text, 0x20, "%u", rank->score);
                    plate->pScore->SetText(text, 0x20, __FILE__, __LINE__);
                    BlStrPrintf(__FILE__, __LINE__, text, 0x20, "%u", rank->rank + 1);
                    plate->pRank->SetText(text, 0x20, __FILE__, __LINE__);
                }
            }
            m_pCarousel->AddItem(plate->pScene);
        }
    }
    blSceneObject* panel = m_panels[0]->GetScene();
    blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(panel, BlHash("friends_box_marker"),
        m_pCarousel->GetContainer());
    m_pCarousel->RemoveEventCallback(0x384, this, &TodoHud::OnSelectContact);
    m_pCarousel->RemoveEventCallback(0x384, this, &TodoHud::OnSelectTeamPlate);
    m_pCarousel->AddEventCallback(0x384, this, &TodoHud::OnSelectContact, nullptr);
    m_pCarousel->AddEventCallback(0x384, this, &TodoHud::OnSelectTeamPlate, nullptr);
    panel->HideBl2DSprite(BlHash("friend_character_marker"));
    blSingleton<ZFEventManager>::Instance()->GetActiveEventData();
}

// the event's currency icon in the plate's currency_icon_marker (the active event, else the most recent).
static void L_ShowEventCurrencyIcon(blSceneObject* scene, ZFEventManager* events, blRenderManager* render)
{
    ZFEventManager::SEvent* event = events->GetActiveEventData();
    if (event == nullptr)
        event = events->GetMostRecentEvent();
    if (event == nullptr)
        return;
    blSceneObject* icon =
        blSceneObject::CreateAsSprite(BlHash(event->smallIcon), kZAMF_UIMaterial, GetAtlasForDevice(kZAMF_UIAtlasName));
    icon->FlipY();
    icon->SetPosition(icon->GetWidth() * 0.5f, icon->GetHeight() * -0.5f);
    render->RegisterBl2DSpriteReplacement(scene, BlHash("currency_icon_marker"), icon);
    scene->ShowBl2DSprite(BlHash("currency_icon_marker"), 0);
}

// a text button on the plate: the text replaces textMarker, the button is made and disabled at once.
static void L_MakeTeamPlateButton(TodoHud* hud, blSceneObject* scene, blRenderManager* render, const char* text,
    u32 index, u32 textMarker, const char* up, const char* down, void (TodoHud::*method)(blEvent*), u32 name,
    void* userData, const char* file, u32 line)
{
    blSceneObject* font = blSceneObject::CreateAsFont(BlHash("teamplate:messagetext") + index, text,
        GetTitleFontForDevice(), kZAMF_DefaultFontMaterial, 0x20, static_cast<blTextAlign>(2), 0, file, line);
    scene->ShowBl2DSprite(textMarker, 0);
    blSingleton<blEffectManager>::Instance()->MakeButton(scene, BlHash(up), BlHash(down), hud, method, name, userData,
        0, 0, blEffectManager::kDefaultButtonSound);
    blSingleton<blEffectManager>::Instance()->DisableButton(scene, BlHash(up), 0);
    render->RegisterBl2DSpriteReplacement(scene, textMarker, font);
}

// 002aa798: a plate of the team tab or leaderboard. type 0 is a searched team, 1 a plain entry, 2..4 members of the
// own team (with leave/kick/message buttons), 5 a ranked player (crowns for the first three).
TodoHud::STeamPlate* TodoHud::CreateTeamPlate(u32 type, const ZFMultiplayer::SGroup* group,
    const ZFEventManager::SEventRanking& ranking, u32 index, u32 hash, u32 unknown2)
{
    char text[0x20];
    ZFEventManager* events = blSingleton<ZFEventManager>::Instance();
    blRenderManager* render = blSingleton<blRenderManager>::Instance();
    STeamPlate* plate = &m_teamPlates[m_teamPlateCount++];
    plate->pScene = blSceneObject::CreateAsBl2D("achievements_inner_frame.bl2d", kZAMF_UIMaterial, 0,
        GetHudSceneBatchLoaderForDevice());
    plate->pScene->SetUniqueID(BlHash("teamplate") + index);
    plate->player = hash;
    blSceneObject* scene = plate->pScene;
    static const char* const s_hidden[] = { "middle_button_green_down", "middle_button_green", "middle_button_red_down",
        "middle_button_red", "middle_btn_text_marker", "bottom_btn", "bottom_btn_down", "bottom_btn_text_marker",
        "top_btn", "top_btn_down", "top_btn_text_marker", "expand_btn", "expand_btn_down", "crown_rank_1",
        "crown_rank_2", "crown_rank_3", "currency_amount_marker", "team_icon_marker", "team_name_marker",
        "team_name_marker2", "currency_icon_marker", "friend_team_marker", "rank_marker" };
    for (const char* name : s_hidden)
        scene->HideBl2DSprite(BlHash(name));
    int self = BlHash(blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetUUID()) == hash;
    int leader = 0;
    if (group != nullptr)
        leader = BlHash(group->owner) == BlHash(blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetUUID());
    scene->SetFade(0.0f);
    if (self != 0)
        scene->SetAnimState(blSceneObject::kBl2DAnimState2, BlHash("personal_ambient"), 0);
    else
        scene->SetAnimState(blSceneObject::kBl2DAnimState2, BlHash("collect ambient"), 0);
    if (type == 4 || type == 3 || type == 2 || type == 5) {
        BlStrPrintf(__FILE__, __LINE__, text, 0x20, "%u", ranking.score);
        plate->pScore = blSceneObject::CreateAsFont(BlHash("teamplate:score") + index, text, GetDefaultFontForDevice(),
            kZAMF_DefaultFontMaterial, 0x20, static_cast<blTextAlign>(2), 1, __FILE__, __LINE__);
        BlStrPrintf(__FILE__, __LINE__, text, 0x20, "%u", ranking.rank + 1);
        plate->pRank = blSceneObject::CreateAsFont(BlHash("teamplate:rank") + index, text, GetDefaultFontForDevice(),
            kZAMF_DefaultFontMaterial, 0x20, static_cast<blTextAlign>(2), 1, __FILE__, __LINE__);
        plate->pName = blSceneObject::CreateAsFont(BlHash("teamplate:name") + index, ranking.name,
            GetDefaultFontForDevice(), kZAMF_DefaultFontMaterial, 0x20, static_cast<blTextAlign>(2), 1, __FILE__,
            __LINE__);
        plate->pIcon = blSceneObject::CreateAsSprite(BlHash("team_symbol_01"), kZAMF_UIMaterial,
            GetAtlasForDevice(kZAMF_UIAtlasName));
        plate->pIcon->FlipY();
        // the symbol is placed but never put in the plate
        plate->pIcon->SetPosition(plate->pIcon->GetWidth() * 0.5f, plate->pIcon->GetHeight() * -0.5f);
        render->RegisterBl2DSpriteReplacement(plate->pScene, BlHash("team_name_marker2"), plate->pName);
        render->RegisterBl2DSpriteReplacement(plate->pScene, BlHash("rank_marker"), plate->pRank);
        render->RegisterBl2DSpriteReplacement(plate->pScene, BlHash("currency_amount_marker"), plate->pScore);
        plate->pScene->ShowBl2DSprite(BlHash("team_name_marker2"), 0);
        plate->pScene->ShowBl2DSprite(BlHash("rank_marker"), 0);
        plate->pScene->ShowBl2DSprite(BlHash("currency_amount_marker"), 0);
        L_ShowEventCurrencyIcon(plate->pScene, events, render);
    }
    if (type == 3) {
        if (self != 0) {
            L_MakeTeamPlateButton(this, plate->pScene, render, "Leave", index, BlHash("middle_btn_text_marker"),
                "middle_button_red", "middle_button_red_down", &TodoHud::OnLeaveTeam, 0, nullptr, __FILE__, __LINE__);
        } else if (leader != 0) {
            L_MakeTeamPlateButton(this, plate->pScene, render, "Kick", index, BlHash("bottom_btn_text_marker"),
                "bottom_btn", "bottom_btn_down", &TodoHud::OnKickPlayer, hash,
                reinterpret_cast<void*>(static_cast<uintptr_t>(hash)), __FILE__, __LINE__);
            L_MakeTeamPlateButton(this, plate->pScene, render, "Message", index, BlHash("top_btn_text_marker"),
                "top_btn", "top_btn_down", &TodoHud::OnSendMessage, 0, nullptr, __FILE__, __LINE__);
        } else {
            L_MakeTeamPlateButton(this, plate->pScene, render, "Message", index, BlHash("middle_btn_text_marker"),
                "middle_button_green", "middle_button_green_down", &TodoHud::OnSendMessage, 0, nullptr, __FILE__,
                __LINE__);
        }
    } else if (type == 2) {
        if (self != 0) {
            L_MakeTeamPlateButton(this, plate->pScene, render, "Leave", index, BlHash("middle_btn_text_marker"),
                "middle_button_red", "middle_button_red_down", &TodoHud::OnLeaveTeam, 0, nullptr, __FILE__, __LINE__);
        } else if (leader != 0) {
            // the down sprite is the up one (faithful)
            L_MakeTeamPlateButton(this, plate->pScene, render, "Kick", index, BlHash("middle_btn_text_marker"),
                "middle_button_red", "middle_button_red", &TodoHud::OnKickPlayer, hash,
                reinterpret_cast<void*>(static_cast<uintptr_t>(hash)), __FILE__, __LINE__);
        }
    } else if (type == 4) {
        if (self != 0)
            L_MakeTeamPlateButton(this, plate->pScene, render, "Leave", index, BlHash("middle_btn_text_marker"),
                "middle_button_red", "middle_button_red_down", &TodoHud::OnLeaveTeam, 0, nullptr, __FILE__, __LINE__);
    } else if (type == 5) {
        if (ranking.rank == 1)
            plate->pScene->ShowBl2DSprite(BlHash("crown_rank_2"), 0);
        else if (ranking.rank == 0)
            plate->pScene->ShowBl2DSprite(BlHash("crown_rank_1"), 0);
        else if (ranking.rank == 2)
            plate->pScene->ShowBl2DSprite(BlHash("crown_rank_3"), 0);
    } else if (type == 0) {
        plate->pScene->SetAnimState(blSceneObject::kBl2DAnimState2, BlHash("collect ambient"), 0);
        BlStrPrintf(__FILE__, __LINE__, text, 0x20, "%u", ranking.score);
        plate->pScore = blSceneObject::CreateAsFont(BlHash("teamplate:score") + index, text, GetDefaultFontForDevice(),
            kZAMF_DefaultFontMaterial, 0x20, static_cast<blTextAlign>(2), 1, __FILE__, __LINE__);
        BlStrPrintf(__FILE__, __LINE__, text, 0x20, "%u", ranking.rank + 1);
        plate->pRank = blSceneObject::CreateAsFont(BlHash("teamplate:rank") + index, text, GetDefaultFontForDevice(),
            kZAMF_DefaultFontMaterial, 0x20, static_cast<blTextAlign>(2), 1, __FILE__, __LINE__);
        plate->pName = blSceneObject::CreateAsFont(BlHash("teamplate:name") + index, ranking.name,
            GetDefaultFontForDevice(), kZAMF_DefaultFontMaterial, 0x20, static_cast<blTextAlign>(2), 1, __FILE__,
            __LINE__);
        if (group != nullptr && group->iconBack != 0 && group->iconFront != 0) {
            plate->pIcon = blSingleton<blSceneObjectManager>::Instance()->CreateSceneObject(BlHash("Group_icon_node"));
            blSceneObject* back =
                blSceneObject::CreateAsSprite(group->iconBack, kZAMF_UIMaterial, GetAtlasForDevice(kZAMF_UIAtlasName));
            if (back != nullptr) {
                render->RegisterBl2DSpriteReplacement(plate->pScene, BlHash("team_icon_marker"), plate->pIcon);
                back->FlipY();
                back->SetColour(group->backColour, 0xffffffff);
                plate->pIcon->GetNode()->AddChild(back);
                blSceneObject* front = blSceneObject::CreateAsSprite(group->iconFront, kZAMF_UIMaterial,
                    GetAtlasForDevice(kZAMF_UIAtlasName));
                if (front != nullptr) {
                    plate->pIcon->GetNode()->AddChild(front);
                    front->SetColour(group->frontColour, 0xffffffff);
                    front->FlipY();
                }
            }
            plate->pScene->ShowBl2DSprite(BlHash("team_icon_marker"), 0);
        }
        blSingleton<blEffectManager>::Instance()->MakeButton(plate->pScene, BlHash("expand_btn"),
            BlHash("expand_btn_down"), this, &TodoHud::OnExpandTeamInfo, hash, const_cast<ZFMultiplayer::SGroup*>(group),
            0, 0, blEffectManager::kDefaultButtonSound);
        render->RegisterBl2DSpriteReplacement(plate->pScene, BlHash("team_name_marker2"), plate->pName);
        render->RegisterBl2DSpriteReplacement(plate->pScene, BlHash("rank_marker"), plate->pRank);
        render->RegisterBl2DSpriteReplacement(plate->pScene, BlHash("currency_amount_marker"), plate->pScore);
        plate->pScene->ShowBl2DSprite(BlHash("currency_amount_marker"), 0);
        plate->pScene->ShowBl2DSprite(BlHash("team_name_marker2"), 0);
        plate->pScene->ShowBl2DSprite(BlHash("rank_marker"), 0);
        L_ShowEventCurrencyIcon(plate->pScene, events, render);
    } else if (type == 1) {
        plate->pScene->SetAnimState(blSceneObject::kBl2DAnimState2, BlHash("collect ambient"), 0);
    }
    return plate;
}

// 001cb280
blRect TodoHud::GetCurrentActiveGoalBounds()
{
    return m_pActiveButton->GetBounds();
}
