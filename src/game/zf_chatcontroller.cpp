// the chat controller: zooms onto an npc (or the radio), runs the chat bubbles through the chat hud and hands
// option choices to the quests.
#include "zf_chatcontroller.h"
#include "Decomp.h"
#include "bl_2dscene.h"
#include "bl_graphics.h"
#include "character_base.h"
#include "chat_hud.h"
#include "decorator_player.h"
#include "default_hud.h"
#include "enemy_hud.h"
#include "episode_manager.h"
#include "event_hud.h"
#include "global.h"
#include "pet.h"
#include "promo_hud.h"
#include "repair_hud.h"
#include "task_ui_manager.h"
#include "todo_hud.h"
#include "zamf_quests.h"
#include "zf_combatcontroller.h"
#include "zombie_game.h"
#include "bloo/bl_app.h"
#include "bloo/bl_effectmanager.h"
#include "bloo/bl_hudmanager.h"
#include "bloo/bl_levelobject.h"
#include "bloo/bl_objectmanager.h"
#include "bloo/bl_popup.h"
#include "bloo/bl_rendermanager.h"
#include "bloo/bl_scenenode.h"
#include "bloo/bl_sceneobject.h"
#include "bloo/bl_sceneobjectmanager.h"
#include "bloo/bl_soundmanager.h"
#include "bloo/bl_stringmanager.h"
#include "bloo/bl_timer.h"
#include "bloo/bl_tweener.h"

// the chat zooms the scene by this much.
static const f32 kChatZoom = 1.25f;

// 002e10e0
zfChatController::zfChatController()
{
    m_playerArrived = 0;
    m_zoomed = 0;
    m_hasMoreChat = 0;
    m_unknown0C = 0;
    m_nextPagePending = 0;
    m_closing = 0;
    m_showOptions = 0;
    m_refreshPending = 0;
    m_reprocess = 0;
    m_needsReloadScene = 0;
    m_stateSwitched = 0;
    m_levelUpQueued = 0;
    m_enteringStore = 0;
    m_selectedOption = -1;
    m_savedScenePos[0] = 0.0f;
    m_savedScenePos[1] = 0.0f;
    m_active = 0;
    m_pHud = nullptr;
    m_pPlayer = nullptr;
    m_pQuests = nullptr;
    m_pNPC = nullptr;
    m_pElement = nullptr;
    m_pRadioTarget = nullptr;
}

// 002e1188
zfChatController::~zfChatController()
{
    TearDown();
}

// 002e11b4: the chat hud and a full screen, invisible touch target for radio chats.
void zfChatController::Init()
{
    m_active = 0;
    m_pHud = new ChatHud(nullptr);
    blSingleton<blHudManager>::Instance()->InitializeHUD(m_pHud);
    m_unknown0C = 0;
    m_nextPagePending = 0;
    m_closing = 0;
    m_showOptions = 0;
    m_refreshPending = 0;
    m_hasMoreChat = 0;
    m_playerArrived = 0;
    m_zoomed = 0;
    m_stateSwitched = 0;
    m_enteringStore = 0;
    m_levelUpQueued = 0;
    m_pRadioTarget = blSingleton<blSceneObjectManager>::Instance()->CreateSceneObject(0x1395);
    m_pRadioTarget->FlipX();
    m_pRadioTarget->FlipY();
    m_pRadioTarget->SetTouchable(1);
    GetApp();
    IGame::GetGrandParent()->GetNode()->AddChild(m_pRadioTarget);
    m_pRadioTarget->SetPosition((f32)BlGraphics_GetScreenWidth(), 0.0f);
    m_pRadioTarget->SetVisible(1);
    m_pRadioTarget->SetRenderDepth((blSceneObject::ERenderDepth_Level)3);
    m_pRadioTarget->SetTouchable(1);
    m_pRadioTarget->SetHeight(1000.0f);
    m_pRadioTarget->SetWidth(1000.0f);
    m_pRadioTarget->SetTouchable(0);
}

// 002e1314
void zfChatController::TearDown()
{
    m_pPlayer = nullptr;
    m_pQuests = nullptr;
    m_pNPC = nullptr;
    if (m_pRadioTarget != nullptr) {
        blSingleton<blObjectManager>::Instance()->PrepareToDelete(m_pRadioTarget);
        m_pRadioTarget = nullptr;
    }
}

// 002e1354
void zfChatController::SetQuests(ZFQuests* quests)
{
    m_pQuests = quests;
}

// 002e1364
void zfChatController::SetPlayer(DPlayer* player)
{
    m_pPlayer = player;
}

// 002e1374
void zfChatController::SetNPC(blLevelObject* npc)
{
    m_pNPC = npc;
}

// 002e1384: a shown radio call counts as a chat unless ignoreCalls.
int zfChatController::IsActive(int ignoreCalls)
{
    int call = 0;
    TodoHud* todo = static_cast<TodoHud*>(blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_TodoHud));
    if (todo != nullptr && ignoreCalls == 0)
        call = todo->IsShowingCall();
    if (m_active == 0 && call == 0)
        return 0;
    return 1;
}

// 002e13e8
blLevelObject* zfChatController::GetActiveChatNPC()
{
    return m_pNPC;
}

// 002e13f8: zooms so the bubble's sprite lands at a fixed screen x; the bubble keeps its size.
void zfChatController::ZoomIn(blSceneObject* target, int onPlayer)
{
    if (blSingleton<zfCombatController>::Instance()->IsActive() != 0)
        return;
    Pet* pet = blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetActivePet();
    if (pet != nullptr && pet->GetSceneObject()->IsParent(target) == 0)
        pet->HideChatBubble();
    DefaultHud* defaultHud = static_cast<DefaultHud*>(blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_DefaultHud));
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
    blTweener* tweener = blSingleton<blTweener>::Instance();
    blSceneObject* npc = target;
    blSceneObject* scene = blSingleton<EpisodeManager>::Instance()->GetCurrentScene();
    blSceneObject* player = m_pPlayer->GetSceneObject();
    bl2DScene* scene2D = scene->GetBl2DInfo()->pScene;
    f32 screenWidth = (f32)BlGraphics_GetScreenWidth();
    f32 sceneWidth = scene->GetRealWidth();
    f32 zoom = kChatZoom;
    f32 targetX = target->GetWorldPos(1).x;
    f32 playerX = player->GetWorldPos(1).x;
    if (player == target) {
        if (onPlayer == 0)
            m_facing = player->IsFlippedX() == 0;
        else
            m_facing = player->IsFlippedX();
    } else if (target->IsParent(player) == 0) {
        m_facing = playerX < targetX;
    } else {
        m_facing = player->IsFlippedX();
    }

    u32 sprite = 0;
    blSceneObject** entry = nullptr;
    blHashTable<blSceneObject*, 4>* table =
        blSingleton<blRenderManager>::Instance()->GetBl2DSpriteReplacementTable(scene->GetUniqueID());
    do {
        sprite = 0;
        if (!table->IterationHasNext(entry))
            break;
        entry = table->IterationNext(entry, &sprite);
    } while (*entry != npc);
    bl2DSceneFrame* frame = Bl2DScene_GetNodeFrameByName(scene->GetBl2DInfo()->pScene, sprite, nullptr, 0);
    f32 x = frame->transform.tx - scene->blGameObject::GetPosition().x + npc->blGameObject::GetPosition().x;
    x = x + (zoom - 1.0f) * x;
    x = (f32)((f64)x - (f64)((zoom - 1.0f) * sceneWidth) * 0.5);
    f32 scrollX = scene->blGameObject::GetPosition().x;
    f32 wanted;
    if (m_facing == 0)
        wanted = 500.0f;
    else
        wanted = screenWidth - 710.0f;

    f32 savedOffset = scene2D->offsetX;
    f32 savedScale = scene2D->scale;
    scene2D->scale = zoom;
    scene2D->offsetX = scrollX;
    f32 shown = Bl2DScene_CalcParallaxPos(scene2D, x, frame->unknown2C) + scrollX;
    while (!BlFloatEqu(wanted, shown, 2.0f)) {
        scrollX = scrollX + (wanted - shown);
        scene2D->offsetX = scrollX;
        shown = Bl2DScene_CalcParallaxPos(scene2D, x, frame->unknown2C) + scrollX;
    }
    scene2D->offsetX = savedOffset;
    scene2D->scale = savedScale;

    f32 offsetY = 35.0f;
    u32 device = BlGetDeviceType();
    if ((device == 1 || device == 2 || device == 3) && player != target)
        offsetY = -35.0f;
    f32 y = (f32)((f64)BlGraphics_GetScreenHeight() * 0.5 + (f64)offsetY);
    scrollX = BlMax(blSingleton<EpisodeManager>::Instance()->GetMinScroll() * zoom -
                        (f32)BlGraphics_GetScreenWidth() * (zoom - 1.0f),
        scrollX);
    scrollX = BlMin(blSingleton<EpisodeManager>::Instance()->GetMaxScroll() * zoom, scrollX);
    blVec2 saved = scene->GetPosition();
    m_savedScenePos[0] = saved.x;
    m_savedScenePos[1] = saved.y;
    tweener->RemoveTween(scene);
    blSingleton<EpisodeManager>::Instance()->GetCurrentScene()->DisableClipping();
    tweener->AddTween(scene, 500, (blTweener::ETweenProgress_Style)4)
        ->WithCallback(this, &zfChatController::OnZoomedIn, nullptr)
        ->TweenScaleX(zoom)
        ->TweenScaleY(zoom)
        ->TweenY(y)
        ->TweenX(scrollX);
    tweener->AddTween(m_pElement->pBubble, 500, (blTweener::ETweenProgress_Style)4)
        ->TweenScaleX(1.0f / zoom)
        ->TweenScaleY(1.0f / zoom);
}

// 002e1a48
void zfChatController::ZoomOut()
{
    blTweener* tweener = blSingleton<blTweener>::Instance();
    blSceneObject* scene = blSingleton<EpisodeManager>::Instance()->GetCurrentScene();
    f32 scale = scene->GetScaleX();
    scene->DisableClipping();
    tweener->AddTween(scene, 500, (blTweener::ETweenProgress_Style)4)
        ->TweenScaleX(1.0f)
        ->TweenScaleY(1.0f)
        ->TweenY(scene->GetRealHeight() / 2.0f)
        ->TweenX(m_savedScenePos[0])
        ->WithCallback(this, &zfChatController::OnZoomedOut, nullptr);
    // a scene deleted mid tween ends the zoom too.
    scene->AddEventCallback(1, this, &zfChatController::OnZoomedOut, nullptr);
    if (m_pElement != nullptr && m_pElement->pBubble != nullptr) {
        tweener->AddTween(m_pElement->pBubble, 500, (blTweener::ETweenProgress_Style)4)
            ->TweenScaleX(1.0f)
            ->TweenScaleY(1.0f);
        m_pElement->pBubble->SetScale(1.0f / scale, 1.0f / scale);
    }
    if (m_enteringStore == 0) {
        DefaultHud* defaultHud =
            static_cast<DefaultHud*>(blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_DefaultHud));
        if (defaultHud != nullptr)
            defaultHud->SlideHudIn();
        TodoHud* todo = static_cast<TodoHud*>(blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_TodoHud));
        if (todo != nullptr)
            todo->SlideHudIn();
        Hud* eventHud = blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_EventHud);
        bool shown;
        if (eventHud == nullptr || eventHud->Visible() == 0)
            shown = false;
        else
            shown = true;
        if (shown)
            static_cast<EventHud*>(eventHud)->SlideIn();
        EnemyHud* enemy = static_cast<EnemyHud*>(blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_EnemyHud));
        if (enemy != nullptr)
            enemy->SlideHudIn();
        PromoHud* promo = static_cast<PromoHud*>(blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_PromoHud));
        if (promo != nullptr)
            promo->SlideIn();
    } else {
        DefaultHud* defaultHud =
            static_cast<DefaultHud*>(blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_DefaultHud));
        if (defaultHud != nullptr)
            defaultHud->SlideTopIn();
    }
}

// 002e1ce0
void zfChatController::OnZoomedIn(blEvent* event)
{
    m_zoomed = 1;
    if (m_playerArrived != 0)
        OnPlayerArrived(event);
    m_pHud->SetTarget(m_pNPC->GetSceneObject(), m_pElement->pBubble, m_facing, 0);
    m_pHud->Show();
    m_pHud->DisableNextPage();
    m_pHud->HideOptions();
    m_pHud->HideBubbles();
    m_pHud->SetNub(0);
    blSingleton<blTimer>::Instance()->AddDelay(10, this, &zfChatController::OpenPlateHack, nullptr, 0);
}

// 002e1db0: event type 1 is the scene going away, which skips the restore.
void zfChatController::OnZoomedOut(blEvent* event)
{
    m_zoomed = 0;
    if (event->m_type == 1)
        return;
    blSingleton<EpisodeManager>::Instance()->GetCurrentScene()->RemoveEventCallback(1, this,
        &zfChatController::OnZoomedOut);
    Pet* pet = blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetActivePet();
    if (pet != nullptr)
        pet->ShowChatBubble();
    DefaultHud* defaultHud = static_cast<DefaultHud*>(blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_DefaultHud));
    if (m_stateSwitched == 0) {
        defaultHud->Enable(7);
    } else {
        m_stateSwitched = 0;
        defaultHud->Enable(2);
        defaultHud->Enable(0);
        defaultHud->Enable(3);
        defaultHud->Enable(1);
    }
}

// 002e1e98: the touched npc (or its bubble) starts a chat when nothing else is going on.
void zfChatController::OnNPCTouched(blEvent* event)
{
    if (IsActive(0) != 0 || m_zoomed != 0)
        return;
    if (blSingleton<EpisodeManager>::Instance()->IsEnemyTouchIgnored() != 0)
        return;
    if (blSingleton<EpisodeManager>::Instance()->IsInBetweenScenes() != 0)
        return;
    if (blSingleton<blPopup>::Instance()->IsActive() != 0)
        return;
    if (blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetSaveData()->unknownD0 == 0)
        return;
    if (static_cast<TodoHud*>(blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_TodoHud))->IsOpen() != 0)
        return;
    RepairHud* repair = static_cast<RepairHud*>(blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_RepairHud));
    bool repairing;
    if (repair == nullptr || repair->IsActive() == 0)
        repairing = false;
    else
        repairing = true;
    if (repairing)
        return;
    if (blSingleton<TaskUIManager>::Instance()->IsProcessing() != 0)
        return;
    if (blSingleton<EpisodeManager>::Instance()->IsInFullScreenUI() != 0)
        return;
    if (m_levelUpQueued != 0)
        return;
    m_unknown0C = 0;
    m_nextPagePending = 0;
    m_closing = 0;
    m_showOptions = 0;
    m_refreshPending = 0;
    m_reprocess = 0;
    m_pElement = static_cast<SZFQuestsElement*>(event->m_pUserData);
    if (m_pElement == nullptr || m_pElement->pBubble == nullptr)
        return;
    blSceneObject* touched = static_cast<blSceneObject*>(event->m_pSender);
    if (touched->GetRenderStyle() == 5)
        touched = touched->GetNode()->GetParentNode()->GetObject();
    SetPlayer(blSingleton<EpisodeManager>::Instance()->GetPlayer());
    SetQuests(blSingleton<EpisodeManager>::Instance()->GetQuestManager());
    SetNPC(static_cast<blLevelObject*>(touched->GetLevelObject()));
    blSingleton<blEffectManager>::Instance()->DisableButton(touched, (u32)-1, 0);
    blSingleton<blEffectManager>::Instance()->DisableButton(m_pElement->pBubble, m_pElement->pBubble->GetColour(), 0);
    blSingleton<blTweener>::Instance()->RemoveTween(m_pElement->pBubble);
    blSingleton<blTweener>::Instance()
        ->AddTween(m_pElement->pBubble, 0x1c2, (blTweener::ETweenProgress_Style)0)
        ->TweenY(-156.0f);
    bool onPlayer;
    if (touched->GetNode()->GetParentNode() != nullptr &&
        touched->GetNode()->GetParentNode()->GetObject() == m_pPlayer->GetSceneObject())
        onPlayer = false;
    else
        onPlayer = true;
    // the bubble of an npc not held by the player slides back to its x.
    if (onPlayer)
        blSingleton<blTweener>::Instance()
            ->AddTween(m_pElement->pBubble, 0x1c2, (blTweener::ETweenProgress_Style)0)
            ->TweenX(110.0f);
    StartChat();
}

// 002e2200
void zfChatController::OnRadioChatTouched(SZFQuestsElement* element)
{
    if (IsActive(1) != 0)
        return;
    if (blSingleton<EpisodeManager>::Instance()->IsEnemyTouchIgnored() != 0 ||
        blSingleton<EpisodeManager>::Instance()->IsInBetweenScenes() != 0 ||
        blSingleton<blPopup>::Instance()->IsActive() != 0 ||
        blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetSaveData()->unknownD0 == 0 ||
        blSingleton<EpisodeManager>::Instance()->IsInFullScreenUI() != 0 ||
        blSingleton<EpisodeManager>::Instance()->IsEnteringFullScreenUI() || m_levelUpQueued != 0)
        return;
    RepairHud* repair = static_cast<RepairHud*>(blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_RepairHud));
    bool repairing;
    if (repair == nullptr || repair->IsActive() == 0)
        repairing = false;
    else
        repairing = true;
    if (repairing)
        return;
    m_unknown0C = 0;
    m_nextPagePending = 0;
    m_closing = 0;
    m_showOptions = 0;
    m_refreshPending = 0;
    m_reprocess = 0;
    m_pElement = element;
    m_pNPC = nullptr;
    m_pHud->SetTarget(m_pRadioTarget, nullptr, 0, 1);
    m_pRadioTarget->SetTouchable(1);
    SetPlayer(blSingleton<EpisodeManager>::Instance()->GetPlayer());
    SetQuests(blSingleton<EpisodeManager>::Instance()->GetQuestManager());
    StartRadioChat();
}

// 002e23c4
void zfChatController::Refresh()
{
    if (IsActive(0) != 0)
        OnBubbleOpened(nullptr);
}

// 002e23f4: zooms in and walks the player over (an npc the player holds, the pet, barks instead).
void zfChatController::StartChat()
{
    GetApp();
    if (!ZombieGame::InGameplayState())
        return;
    if (blSingleton<zfCombatController>::Instance()->IsActive() != 0 || m_pNPC == nullptr || m_pPlayer == nullptr ||
        m_pQuests == nullptr || IsActive(0) != 0)
        return;
    m_enteringStore = 0;
    m_active = 1;
    if (m_pNPC->GetSceneObject()->IsParent(m_pPlayer->GetSceneObject()) == 0) {
        ZoomIn(m_pNPC->GetSceneObject(), 0);
    } else {
        blSingleton<blSoundManager>::Instance()->Play(BlHash("ZAMF_DogBark3.wav"), 0, 0);
        ZoomIn(m_pPlayer->GetSceneObject(), 1);
    }
    DPlayer* player = m_pPlayer;
    blSceneObject* npc = m_pNPC->GetSceneObject();
    int held = m_pNPC->GetSceneObject()->IsParent(m_pPlayer->GetSceneObject());
    if (player->As<CharacterBase>(nullptr)->CheckRange(npc, held == 0) == 0) {
        OnPlayerArrived(nullptr);
    } else {
        m_pPlayer->RunToTarget(m_pNPC->GetSceneObject());
        m_pPlayer->GetSceneObject()->AddEventCallback(0x12e, this, &zfChatController::OnPlayerArrived, nullptr);
    }
}

// 002e25c0: a radio chat opens the plate at once over the hidden touch target.
void zfChatController::StartRadioChat()
{
    if (blSingleton<zfCombatController>::Instance()->IsActive() != 0 || IsActive(1) != 0)
        return;
    m_enteringStore = 0;
    m_active = 1;
    m_pElement->pBubble->SetVisible(0);
    m_pHud->Show();
    m_pHud->DisableNextPage();
    m_pHud->HideOptions();
    m_pHud->HideBubbles();
    m_pHud->SetNub(0);
    blMat2x3 flip = {-1.0f, 0.0f, 0.0f, -1.0f, 0.0f, 0.0f};
    m_pRadioTarget->SetTransform(flip);
    f32 width = (f32)BlGraphics_GetScreenWidth();
    f32 height = (f32)BlGraphics_GetScreenHeight();
    m_pRadioTarget->SetPosition(width, height * 0.0f);
    m_pRadioTarget->SetVisible(1);
    m_pRadioTarget->SetRenderDepth((blSceneObject::ERenderDepth_Level)3);
    m_pRadioTarget->SetTouchable(1);
    m_pRadioTarget->SetHeight(1000.0f);
    m_pRadioTarget->SetWidth(1000.0f);
    m_pRadioTarget->SetFade(0.0f);
    if (m_pElement->pTree != nullptr && m_pElement->showingText == 1) {
        m_pElement->showingText = 0;
        m_pHud->OpenPlate(m_pElement->pages[m_pElement->page]);
    }
}

// 002e2794: opens the plate a frame after the zoom ends.
void zfChatController::OpenPlateHack(blEvent*)
{
    m_pHud->OpenPlate(m_pElement->pages[m_pElement->page]);
    m_pElement->pBubble->SetVisible(0);
    if (m_pElement->pTree != nullptr && m_pElement->showingText == 1)
        m_pElement->showingText = 0;
}

// 002e2804
void zfChatController::OnPlayerArrived(blEvent*)
{
    if (m_active == 0)
        return;
    m_playerArrived = 1;
    if (m_zoomed != 0)
        m_pPlayer->GetSceneObject()->RemoveEventCallback(0x12e, this, &zfChatController::OnPlayerArrived);
}

// 002e286c
void zfChatController::OnTextFadedOut(blEvent* event)
{
    if (m_nextPagePending != 0) {
        OnNextPage(event);
        m_nextPagePending = 0;
    }
    if (m_refreshPending != 0) {
        Refresh();
        m_refreshPending = 0;
    }
}

// 002e28a8
void zfChatController::OnTextFadedIn(blEvent*)
{
    if (m_showOptions != 0 && m_closing == 0) {
        m_pHud->RollOut();
        m_showOptions = 0;
    }
    if (m_pElement->page != m_pElement->lastPage)
        m_pHud->EnableNextPage();
}

// the options of the element's tree for the chat hud.
static void L_SetOptions(ChatHud* hud, SZFQuestsElement* element)
{
    blGuardedArray<const char*, 5> texts;
    blGuardedArray<blQuestReqs, 5> costs;
    blGuardedArray<blQuestOutcome, 5> outcomes;
    for (u32 i = 0; i < element->numOptions; i++) {
        texts[i] = blSingleton<blStringManager>::Instance()->GetLocalizedString(element->options[i]->text, 0x81);
        costs[i] = element->options[i]->reqs;
        outcomes[i] = element->options[i]->outcome;
    }
    hud->SetOptions(element->numOptions, texts, costs, outcomes);
}

// 002e28f8
void zfChatController::OnBubbleOpened(blEvent*)
{
    if (m_closing != 0)
        return;
    m_pHud->SetText(m_pElement->pages[m_pElement->page]);
    if (m_pElement->lastPage == 0) {
        m_pHud->DisableNextPage();
        L_SetOptions(m_pHud, m_pElement);
        m_showOptions = 1;
    }
    m_pHud->FadeIn();
    m_pElement->pBubble->SetVisible(0);
}

// 002e2a44
void zfChatController::OnNextPage(blEvent*)
{
    if (m_pElement->showingText == 0 && m_pElement->page < m_pElement->lastPage)
        m_pElement->page++;
    m_pHud->SetText(m_pElement->pages[m_pElement->page]);
    if (m_pElement->page == m_pElement->lastPage) {
        m_pHud->DisableNextPage();
        L_SetOptions(m_pHud, m_pElement);
        m_showOptions = 1;
    }
    m_pHud->FadeIn();
}

// 002e2bb0
void zfChatController::OnChatSelected(blEvent*)
{
    if (m_pElement != nullptr)
        m_pQuests->ChatOptSelected(m_pElement, (u32)(uintptr_t)&m_pElement->options[m_selectedOption]);
    if (m_pElement == nullptr || m_pElement->pNext == nullptr) {
        CloseChat();
    } else {
        m_refreshPending = 1;
        m_pHud->FadeOut();
    }
}

// 002e2c1c: ends the chat now: the scene snaps back.
void zfChatController::InstantCloseChat()
{
    if (IsActive(0) == 0)
        return;
    blSceneObject* scene = blSingleton<EpisodeManager>::Instance()->GetCurrentScene();
    scene->SetScale(1.0f, 1.0f);
    scene->SetPosition(m_savedScenePos[0], (f32)(BlGraphics_GetScreenHeight() >> 1));
    if (m_zoomed == 0 || m_enteringStore != 0) {
        if (m_enteringStore != 0) {
            DefaultHud* defaultHud =
                static_cast<DefaultHud*>(blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_DefaultHud));
            if (defaultHud != nullptr)
                defaultHud->SlideTopIn();
        }
    } else {
        DefaultHud* defaultHud =
            static_cast<DefaultHud*>(blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_DefaultHud));
        if (defaultHud != nullptr)
            defaultHud->SlideHudIn();
        TodoHud* todo = static_cast<TodoHud*>(blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_TodoHud));
        if (todo != nullptr)
            todo->SlideHudIn();
        EventHud* eventHud = static_cast<EventHud*>(blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_EventHud));
        if (eventHud != nullptr)
            eventHud->SlideIn();
        PromoHud* promo = static_cast<PromoHud*>(blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_PromoHud));
        if (promo != nullptr)
            promo->SlideIn();
    }
    m_zoomed = 0;
    OnChatEnd(nullptr);
}

// 002e2d94
void zfChatController::CloseChat()
{
    if (m_closing == 0 && m_active != 0) {
        m_pHud->DisableNextPage();
        m_closing = 1;
        m_pHud->ClosePlate();
    }
}

// 002e2dd0: the chat counts as a talk; the npc and bubble become touchable again when the chat goes on.
void zfChatController::OnChatEnd(blEvent*)
{
    bool restore = false;
    if (m_pQuests != nullptr && m_pElement != nullptr) {
        m_pQuests->EntityChatted(m_pElement->npc, m_pElement->location);
        restore = m_pElement->pNext != nullptr || m_hasMoreChat != 0;
    }
    if (restore) {
        if (m_pElement->pBubble != nullptr)
            m_pElement->pBubble->SetVisible(1);
        m_hasMoreChat = 0;
        if (m_pNPC != nullptr)
            blSingleton<blEffectManager>::Instance()->EnableButton(m_pNPC->GetSceneObject(), (u32)-1);
        if (m_pElement != nullptr && m_pElement->pBubble != nullptr)
            blSingleton<blEffectManager>::Instance()->EnableButton(m_pElement->pBubble,
                m_pElement->pBubble->GetColour());
    }
    m_pHud->DisableNextPage();
    m_pHud->HideOptions();
    m_pHud->HideBubbles();
    m_pHud->Hide();
    m_pHud->Clear();
    if (m_reprocess == 0) {
        if (m_needsReloadScene == 0) {
            blSingleton<EpisodeManager>::Instance()->RefreshLocation();
        } else {
            blSingleton<EpisodeManager>::Instance()->SetInBetweenScenes();
            blSingleton<blTweener>::Instance()
                ->AddTween(blSingleton<EpisodeManager>::Instance()->GetCurrentScene(), 0xfa,
                    (blTweener::ETweenProgress_Style)0)
                ->TweenFade(1.0f)
                ->WithCallback(blSingleton<EpisodeManager>::Instance(), &EpisodeManager::ReloadAfterDelay, nullptr);
            m_needsReloadScene = 0;
        }
    } else {
        blSingleton<EpisodeManager>::Instance()->ReprocessLocation();
        m_reprocess = 0;
    }
    if (m_zoomed == 0) {
        TodoHud* todo = static_cast<TodoHud*>(blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_TodoHud));
        if (todo != nullptr)
            todo->DismissCall();
    } else {
        ZoomOut();
    }
    m_pElement = nullptr;
    m_active = 0;
    m_playerArrived = 0;
    m_pPlayer = nullptr;
    m_pQuests = nullptr;
    m_pRadioTarget->SetTouchable(0);
}

// 0015b5e8
const char* zfChatController::GetCallerId()
{
    return m_pElement->pTree->text2;
}

// 001ab094
int zfChatController::IsLevelUpQueued()
{
    return m_levelUpQueued;
}
