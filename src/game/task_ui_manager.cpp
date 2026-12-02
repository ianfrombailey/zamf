#include "task_ui_manager.h"
#include "Decomp.h"
#include "bl_commandbuffer.h"
#include "bl_fontrenderer.h"
#include "bl_func.h"
#include "decorator_player.h"
#include "episode_manager.h"
#include "global.h"
#include "task_manager.h"
#include "zamf_dialogs.h"
#include "zamf_utilities.h"
#include "zf_chatcontroller.h"
#include "zf_combatcontroller.h"
#include "zf_taskmanager.h"
#include "bloo/bl_eventmanager.h"
#include "bloo/bl_objectmanager.h"
#include "bloo/bl_rendermanager.h"
#include "bloo/bl_sceneobject.h"
#include "bloo/bl_soundmanager.h"
#include "bloo/bl_stringmanager.h"
#include "bloo/bl_timer.h"
#include "bloo/bl_tweener.h"

// a closed bar is 541 wide; it stretches to fit long task text.
static const f32 kClosedBarWidth = 541.0f;
// 003bb52c
static const f32 kBarBoundsWidth[2] = {130.0f, 180.0f};

// 002989c0: how fast long task text scrolls open (the tween's x step).
static u32 L_GetTextScrollRate()
{
    return BlGetDeviceType() == 7 ? 0x4f : 0x9e;
}

// 002989d8: the smallest progress bar width.
static f32 L_GetMinProgressWidth()
{
    return BlGetDeviceType() == 7 ? 50.0f : 40.0f;
}

// 002989f8 / 00298a10 are STaskUI's constructor and destructor (inline in the header).

// 00298aa4
TaskUIManager::TaskUIManager()
{
    m_count = 0;
    m_pTemplate = nullptr;
    m_processing = 0;
    m_pTemplate =
        blSceneObject::CreateAsBl2D("task_tab_anim.bl2d", kZAMF_DefaultMaterial, 0, GetHudSceneBatchLoaderForDevice());
    m_processing = 0;
}

// 00298b3c
TaskUIManager::~TaskUIManager()
{
    for (u32 i = 0; i < m_count; i++) {
        if (m_tasks[i].pProgressBar != nullptr) {
            blSingleton<blObjectManager>::Instance()->PrepareToDelete(m_tasks[i].pProgressBar);
            m_tasks[i].pProgressBar = nullptr;
        }
        if (m_tasks[i].pBar != nullptr) {
            blSingleton<blObjectManager>::Instance()->PrepareToDelete(m_tasks[i].pBar);
            m_tasks[i].pBar = nullptr;
        }
    }
    m_count = 0;
    if (m_pTemplate != nullptr) {
        blSingleton<blObjectManager>::Instance()->PrepareToDelete(m_pTemplate);
        m_pTemplate = nullptr;
    }
}

// 00298c6c: the bar's touch bounds when closed.
static void L_SetClosedBounds(blSceneObject* bar)
{
    bar->AdjustBounds(-310.0f, 0.0f);
    bar->OffsetBounds(blVec2{0.0f, 0.0f});
}

// 00298cb4: the bar's touch bounds when open.
static void L_SetOpenBounds(blSceneObject* bar)
{
    bar->AdjustBounds(-kBarBoundsWidth[0], 0.0f);
    bar->OffsetBounds(blVec2{110.0f, 0.0f});
}

// 00298d00: builds a task's bar: icon by task type, text, progress bar and energy cost; placed on the task's
// parent object (or loot object, or the scene).
static blSceneObject* L_CreateTaskBar(STaskSettings* settings)
{
    blSceneObject* bar =
        blSceneObject::CreateAsBl2D("task_tab_anim.bl2d", kZAMF_DefaultMaterial, 0, GetHudSceneBatchLoaderForDevice());
    bar->SetUniqueID(BlHash("task_bar_ui") + settings->name + (u32)(uintptr_t)bar);
    L_SetClosedBounds(bar);
    bar->SetPosition(65.0f, 0.0f);

    blSceneObject* parent = blSingleton<ZFTaskManager>::Instance()->GetParentObject(settings->name);
    if (parent == nullptr) {
        parent = blSingleton<EpisodeManager>::Instance()->GetLootObject(settings->name);
        if (parent == nullptr)
            parent = blSingleton<EpisodeManager>::Instance()->GetCurrentScene();
        else
            settings->icon = BlHash("ui_marker");
    }
    bar->SetRenderDepth((blSceneObject::ERenderDepth_Level)2);
    bar->SetPersistent(1);
    bar->ForceToMainRenderer();
    blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(parent, settings->icon, bar);
    bar->ColourBl2DSprite(BlHash("generic_btn"), BlColour_FromHexString("35c3a8"));
    bar->ColourBl2DSprite(BlHash("generic_btn_down"), BlColour_FromHexString("35c3a8"));
    bar->ColourBl2DSprite(BlHash("backbar"), BlColour_FromHexString("35c3a8"));
    bar->HideBl2DSprite(BlHash("generic_btn_down"));

    blSceneObject* icon = nullptr;
    if (settings->type == kZAMF_TaskLooting || settings->type == kZAMF_TaskDeathLoot)
        icon = blSceneObject::CreateAsSprite(BlHash("scavenge_icon"), kZAMF_UIMaterial, GetAtlasForDevice("ui.blta"));
    else if (settings->type == kZAMF_TaskFortification)
        icon = blSceneObject::CreateAsSprite(BlHash("fortify_icon"), kZAMF_UIMaterial, GetAtlasForDevice("ui.blta"));
    else if (settings->type == kZAMF_TaskMedkitVendor || settings->type == kZAMF_TaskRepairMedkitVendor)
        icon = blSceneObject::CreateAsSprite(BlHash("fortify_icon"), kZAMF_UIMaterial, GetAtlasForDevice("ui.blta"));
    else if (settings->type == kZAMF_TaskRepairWeaponStation)
        icon = blSceneObject::CreateAsSprite(BlHash("fortify_icon"), kZAMF_UIMaterial, GetAtlasForDevice("ui.blta"));
    else if (settings->type == kZAMF_TaskOpenWeaponStation)
        icon = blSceneObject::CreateAsSprite(BlHash("fortify_icon"), kZAMF_UIMaterial, GetAtlasForDevice("ui.blta"));
    else if (settings->type == kZAMF_TaskPlacing)
        icon = blSceneObject::CreateAsSprite(BlHash("place_object_icon"), kZAMF_UIMaterial,
            GetAtlasForDevice("ui.blta"));
    else if (settings->type == kZAMF_TaskScripted)
        icon = blSceneObject::CreateAsSprite(BlHash("fortify_icon"), kZAMF_UIMaterial, GetAtlasForDevice("ui.blta"));
    // no null check: an unknown task type crashes here in the original too.
    icon->FlipY();
    f32 x = BlAbs(icon->GetWidth() / 2.0f);
    icon->SetPosition(x, BlAbs(icon->GetHeight() / 2.0f));
    blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(bar, BlHash("task_icon_marker"), icon);

    const char* text = blSingleton<blStringManager>::Instance()->GetLocalizedString(settings->text, 0x80);
    blSceneObject* label = blSceneObject::CreateAsFont(settings->name, text, GetDefaultFontForDevice(),
        kZAMF_DefaultFontMaterial, 0x80, kBlTextAlignCenter, 1, __FILE__, __LINE__);
    if (BlGetDeviceType() != 7)
        label->SetWidth(350.0f);
    blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(bar, BlHash("action_text_marker"), label);

    blSceneObject* progress = blSceneObject::CreateAsThreePatch(BlHash("progress_bar_left"),
        BlHash("progress_bar_middle"), BlHash("progress_bar_right"), GetAtlasForDevice("ui.blta"), kZAMF_UIMaterial);
    progress->SetAnchor((bl2DAnchor)3);
    progress->SetTouchable(0);
    progress->SetColour(BlColour_FromHexString("35c3a8"), (u32)-1);
    bar->HideBl2DSprite(BlHash("progress_bar_marker"));
    blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(bar, BlHash("progress_bar_marker"),
        progress);

    char cost[0x80];
    char line[0x80];
    if (settings->energyCost != 0) {
        BlMemZero(cost, sizeof(cost));
        AddRichTextIcon(cost, sizeof(cost), kZAMF_FontIcon_EnergyCurrency, 0);
        BlStrPrintf(__FILE__, __LINE__, line, sizeof(line), "%s %u", cost, settings->energyCost);
        BlStrCpy(cost, line, sizeof(cost));
    }
    // the cost text is left unset when the task is free.
    blSceneObject* costText = blSceneObject::CreateAsFont(BlHash("task_cost_text"), cost, GetDefaultFontForDevice(),
        kZAMF_DefaultFontMaterial, 0x80, kBlTextAlignRight, 1, __FILE__, __LINE__);
    costText->SetColour(0xff000000, (u32)-1);
    blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(bar, BlHash("rewards_text_marker"),
        costText);
    bar->SetVisible(0);
    return bar;
}

// 0029940c
void TaskUIManager::Reset()
{
    blSingleton<blTimer>::Instance()->RemoveDelay(this);
    while (m_count != 0)
        Remove((*m_tasks[0].tasks.Peek())->name);
    m_count = 0;
}

// 00299468: a task with no bar yet gets one; touching it opens the bar.
void TaskUIManager::Add(STaskDefinition* task)
{
    if (GetTaskUI(task->name) != nullptr)
        return;
    STaskUI ui;
    ui.tasks.Push(task);
    ui.pBar = L_CreateTaskBar(task);
    ui.pProgressBar = blSingleton<blRenderManager>::Instance()->GetBl2DSpriteSceneObject(ui.pBar->GetUniqueID(),
        BlHash("progress_bar_marker"));
    ui.pBar->AddEventCallback(kBlEventTouchDown, this, &TaskUIManager::OnOpenTask, nullptr);
    m_tasks[m_count++] = ui;
}

// 00299564: drops the task from its bar; the bar goes with its last task.
void TaskUIManager::Remove(u32 uid)
{
    for (u32 i = 0; i < m_count; i++) {
        if (m_tasks[i].tasks.GetNumItems() == 0)
            continue;
        if ((*m_tasks[i].tasks.Peek())->name != uid)
            continue;
        m_tasks[i].tasks.Pop();
        m_tasks[i].pBar->RemoveAllEventCallbacks();
        if (m_tasks[i].tasks.GetNumItems() == 0) {
            blSingleton<blTimer>::Instance()->RemoveDelay(m_tasks[i].pBar);
            blSingleton<blTweener>::Instance()->RemoveTween(m_tasks[i].pBar);
            if (m_tasks[i].pBar != nullptr) {
                blSingleton<blObjectManager>::Instance()->PrepareToDelete(m_tasks[i].pBar);
                m_tasks[i].pBar = nullptr;
            }
            m_tasks.RemoveAt(i);
            m_count--;
            return;
        }
        m_tasks[i].pBar->AddEventCallback(kBlEventTouchDown, this, &TaskUIManager::OnOpenTask, nullptr);
        return;
    }
}

// 00299728
void TaskUIManager::RemoveAll()
{
    while (m_count != 0)
        Remove((*m_tasks[0].tasks.Peek())->name);
}

// 0029976c
void TaskUIManager::Show(u32 uid)
{
    GetTaskUI(uid)->pBar->SetVisible(1);
}

// 00299794
void TaskUIManager::Hide(u32 uid)
{
    GetTaskUI(uid)->pBar->SetVisible(0);
}

// 002997bc
void TaskUIManager::ShowAll()
{
    for (u32 i = 0; i < m_count; i++)
        m_tasks[i].pBar->SetVisible(1);
}

// 00299800
void TaskUIManager::HideAll()
{
    for (u32 i = 0; i < m_count; i++)
        m_tasks[i].pBar->SetVisible(0);
}

// 00299844
blVec2 TaskUIManager::GetTaskPosition(u32 uid)
{
    return GetTaskUI(uid)->pBar->GetPosition();
}

// 0029987c
int TaskUIManager::IsTaskActive(u32 uid)
{
    STaskUI* ui = GetTaskUI(uid);
    if (ui == nullptr)
        return 0;
    return blSingleton<blTweener>::Instance()->IsTweening(ui->pProgressBar);
}

// 002998bc: placed on a parent.
int TaskUIManager::IsTaskAvailable(u32 uid)
{
    STaskUI* ui = GetTaskUI(uid);
    if (ui == nullptr)
        return 0;
    return ui->pBar->GetNumRegisteredParents();
}

static bool L_IsBusy()
{
    if (blSingleton<zfChatController>::Instance()->IsActive(0) == 0 &&
        blSingleton<zfCombatController>::Instance()->IsActive() == 0)
        return false;
    return true;
}

// 002998f0: the first touch opens the bar (it closes itself after five seconds); long text scrolls it wider.
void TaskUIManager::OnOpenTask(blEvent* event)
{
    if (L_IsBusy())
        return;
    m_processing = 1;
    STaskUI* ui = GetTaskUIByObject(event->m_pSender);
    ui->pBar->SetAnimState(blSceneObject::kBl2DAnimState1, BlHash("right active ambient"), 0);
    ui->pBar->QueueAnimation(BlHash("stretch right"), 0.0f, 1, blSceneObject::kBl2DAnimState0, (u32)-1);
    ui->pBar->RemoveEventCallback(kBlEventTouchDown, this, &TaskUIManager::OnOpenTask);
    ui->pBar->AddEventCallback(0x12e, this, &TaskUIManager::OnOpenComplete, nullptr);
    blSingleton<blTimer>::Instance()->AddDelay(5000, this, &TaskUIManager::OnCloseTask, ui->pBar, 0);

    blSceneObject* label = blSingleton<blRenderManager>::Instance()->GetBl2DSpriteSceneObject(
        ui->pBar->GetUniqueID(), BlHash("action_text_marker"));
    f32 width = label->GetWidth();
    label->SetWidth(width * 3.0f);
    f32 textWidth = blSingleton<blRenderManager>::Instance()->GetTextWidth(label, kBlTextAlignCenter);
    label->SetWidth(width);
    if (textWidth > 100.0f) {
        blTweener::blTweenObject* tween = blSingleton<blTweener>::Instance()->AddTween(ui->pBar, 100,
            (blTweener::ETweenProgress_Style)0);
        blVec2 to = {(textWidth - 100.0f) / (f32)L_GetTextScrollRate(), textWidth - 100.0f};
        tween->TweenCustom(this, &TaskUIManager::OnProgressExtenderBar, blVec2{0.0f, 0.0f}, to, ui->pBar);
    }
}

// 00299b80
void TaskUIManager::OnOpenComplete(blEvent* event)
{
    if (L_IsBusy())
        return;
    m_processing = 0;
    STaskUI* ui = GetTaskUIByObject(event->m_pSender);
    ui->pBar->RemoveEventCallback(0x12e, this, &TaskUIManager::OnOpenComplete);
    ui->pBar->AddEventCallback(kBlEventTouchDown, this, &TaskUIManager::OnProgressTask, nullptr);
    L_SetOpenBounds(ui->pBar);
}

// 00299c4c: widens the open bar and scrolls the text with it.
void TaskUIManager::OnProgressExtenderBar(blEvent* event)
{
    blTweenEvent* tween = static_cast<blTweenEvent*>(event);
    blSceneObject* bar = static_cast<blSceneObject*>(event->m_pUserData);
    if (bar == nullptr)
        return;
    blGameObject* label = blSingleton<blRenderManager>::Instance()->GetBl2DSpriteSceneObject(bar->GetUniqueID(),
        BlHash("action_text_marker"));
    label->SetX(tween->m_to.x * tween->m_progress);
    bar->SetWidth(tween->m_to.y * tween->m_progress + kClosedBarWidth);
}

// 00299ce4: a touch on the open bar spends energy for one step (or asks for more energy).
void TaskUIManager::OnProgressTask(blEvent* event)
{
    if (L_IsBusy())
        return;
    STaskUI* ui = GetTaskUIByObject(event->m_pSender);
    ui->pBar->RemoveEventCallback(kBlEventTouchDown, this, &TaskUIManager::OnProgressTask);
    DPlayer* player = blSingleton<EpisodeManager>::Instance()->GetPlayer();
    STaskDefinition* task = *ui->tasks.Peek();
    if ((u32)player->GetAttributeValue(ICharacter::kAttributeEnergy) < task->energyCost) {
        blSingleton<ZamfDialogs>::Instance()->ShowNotEnoughDialog(2, task->energyCost);
        return;
    }
    m_processing = 1;
    blSingleton<blSoundManager>::Instance()->Play(BlHash("ZAMF_Scavenge.wav"), 0, 1);
    ui->pBar->HideBl2DSprite(BlHash("generic_btn"));
    ui->pBar->ShowBl2DSprite(BlHash("progress_bar_marker"), 0);
    blSingleton<blTweener>::Instance()
        ->AddTween(ui->pProgressBar, 1000, (blTweener::ETweenProgress_Style)0)
        ->TweenCustom(this, &TaskUIManager::OnUpdateTaskProgress, blVec2{0.0f, 0.0f}, blVec2{0.0f, 0.0f}, nullptr)
        ->WithCallback(this, &TaskUIManager::OnProgressComplete, nullptr);
    blSingleton<blTimer>::Instance()->RemoveDelay(this, &TaskUIManager::OnCloseTask, ui->pBar);
    blSingleton<blTimer>::Instance()->AddDelay(5000, this, &TaskUIManager::OnCloseTask, ui->pBar, 0);
}

// 00299f2c: fills the progress bar across one step.
void TaskUIManager::OnUpdateTaskProgress(blEvent* event)
{
    blGameObject* sender = event->m_pSender;
    STaskUI* ui = GetTaskUIByObject(sender);
    STaskDefinition* task = *ui->tasks.Peek();
    f32 done = (f32)task->progress / BlMax((f32)task->steps, 1.0f);
    f32 extra = 0.0f;
    if (ui->pBar->GetWidth() > kClosedBarWidth)
        extra = ui->pBar->GetWidth() - kClosedBarWidth;
    f32 step = (extra + 180.0f) / BlMax((f32)task->steps, 1.0f);
    f32 width = (extra + 180.0f) * done + static_cast<blTweenEvent*>(event)->m_progress * step;
    sender->SetWidth(BlMax(width, L_GetMinProgressWidth()));
}

// 0029a074: a step done: spend the energy and finish the task step; the bar closes after the last one.
void TaskUIManager::OnProgressComplete(blEvent* event)
{
    if (blSingleton<EpisodeManager>::Instance()->IsInBetweenScenes() ||
        blSingleton<EpisodeManager>::Instance()->IsInFullScreenUI()) {
        m_processing = 0;
        return;
    }
    STaskUI* ui = GetTaskUIByObject(event->m_pSender);
    STaskDefinition* task = *ui->tasks.Peek();
    m_processing = 0;
    DPlayer* player = blSingleton<EpisodeManager>::Instance()->GetPlayer();
    if (player->CanSpend(2, task->energyCost) == 0) {
        blSingleton<blTimer>::Instance()->AddDelay(0, this, &TaskUIManager::OnCloseTask, ui->pBar, 0);
        return;
    }
    player->Spend(2, task->energyCost);
    if (task->progress + 1 < (u32)task->steps) {
        ui->pBar->RemoveEventCallback(kBlEventTouchDown, this, &TaskUIManager::OnProgressTask);
        ui->pBar->AddEventCallback(kBlEventTouchDown, this, &TaskUIManager::OnProgressTask, nullptr);
    } else {
        blSingleton<blTimer>::Instance()->RemoveDelay(this, &TaskUIManager::OnCloseTask, ui->pBar);
        ui->pBar->SetAnimState(blSceneObject::kBl2DAnimState1, BlHash("tab ambient"), 0);
        ui->pBar->QueueAnimation(BlHash("stretch reverse right"), 0.0f, 1, blSceneObject::kBl2DAnimState0, (u32)-1);
        ui->pBar->ShowBl2DSprite(BlHash("generic_btn"), 0);
        ui->pBar->HideBl2DSprite(BlHash("progress_bar_marker"));
        ui->pBar->AddEventCallback(0x12e, this, &TaskUIManager::OnReadyToRemove, nullptr);
    }
    TaskManager_FinishTask(blSingleton<ZFTaskManager>::Instance()->GetHandle(), task->name);
}

// 0029a2e8
void TaskUIManager::OnReadyToRemove(blEvent* event)
{
    STaskUI* ui = GetTaskUIByObject(event->m_pSender);
    Remove((*ui->tasks.Peek())->name);
}

// 0029a324: the open bar closes back to a button.
void TaskUIManager::OnCloseTask(blEvent* event)
{
    blSceneObject* bar = static_cast<blSceneObject*>(event->m_pUserData);
    if (bar == nullptr || bar->GetBl2DInfo()->animation == 0)
        return;
    bar->RemoveEventCallback(kBlEventTouchDown, this, &TaskUIManager::OnProgressTask);
    bar->RemoveEventCallback(kBlEventTouchDown, this, &TaskUIManager::OnProgressTask);
    bar->SetAnimState(blSceneObject::kBl2DAnimState1, BlHash("tab ambient"), 0);
    bar->QueueAnimation(BlHash("stretch reverse right"), 0.0f, 1, blSceneObject::kBl2DAnimState0, (u32)-1);
    bar->ShowBl2DSprite(BlHash("generic_btn"), 0);
    bar->HideBl2DSprite(BlHash("progress_bar_marker"));
    if (bar->GetWidth() > kClosedBarWidth) {
        blTweener::blTweenObject* tween =
            blSingleton<blTweener>::Instance()->AddTween(bar, 100, (blTweener::ETweenProgress_Style)0);
        tween->TweenCustom(this, &TaskUIManager::OnProgressExtenderBarClose, blVec2{bar->GetWidth(), 0.0f},
            blVec2{0.0f, 0.0f}, bar);
    } else {
        bar->SetWidth(kClosedBarWidth);
    }
    bar->AddEventCallback(0x12e, this, &TaskUIManager::OnCloseComplete, nullptr);
}

// 0029a528
void TaskUIManager::OnProgressExtenderBarClose(blEvent* event)
{
    blTweenEvent* tween = static_cast<blTweenEvent*>(event);
    blGameObject* bar = static_cast<blGameObject*>(event->m_pUserData);
    if (bar == nullptr)
        return;
    bar->SetWidth((tween->m_from.x - kClosedBarWidth) * (1.0f - tween->m_progress) + kClosedBarWidth);
}

// 0029a58c
void TaskUIManager::OnCloseComplete(blEvent* event)
{
    STaskUI* ui = GetTaskUIByObject(event->m_pSender);
    ui->pBar->RemoveEventCallback(0x12e, this, &TaskUIManager::OnCloseComplete);
    ui->pBar->AddEventCallback(kBlEventTouchDown, this, &TaskUIManager::OnOpenTask, nullptr);
    L_SetClosedBounds(ui->pBar);
}

// 0029a61c
TaskUIManager::STaskUI* TaskUIManager::GetTaskUI(u32 uid)
{
    for (u32 i = 0; i < m_count; i++) {
        if (m_tasks[i].tasks.GetNumItems() != 0 && (*m_tasks[i].tasks.Peek())->name == uid)
            return &m_tasks[i];
    }
    return nullptr;
}

// 0029a6a8
TaskUIManager::STaskUI* TaskUIManager::GetTaskUIByObject(blGameObject* object)
{
    u32 i = 0;
    while (true) {
        if (i >= m_count)
            return nullptr;
        bool match;
        if (m_tasks[i].pBar == object || m_tasks[i].pProgressBar == object)
            match = true;
        else
            match = false;
        if (match)
            break;
        i++;
    }
    return &m_tasks[i];
}
