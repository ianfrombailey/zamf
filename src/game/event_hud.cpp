#include "event_hud.h"
#include "Decomp.h"
#include "bl_colour.h"
#include "bl_func.h"
#include "bl_graphics.h"
#include "bl_permdata.h"
#include "bl_sessionm.h"
#include "bloo/bl_buffermanager.h"
#include "bloo/bl_effectmanager.h"
#include "bloo/bl_eventmanager.h"
#include "bloo/bl_gameobject.h"
#include "bloo/bl_hudelements.h"
#include "bloo/bl_hudmanager.h"
#include "bloo/bl_objectmanager.h"
#include "bloo/bl_popup.h"
#include "bloo/bl_rendermanager.h"
#include "bloo/bl_scenenode.h"
#include "bloo/bl_sceneobject.h"
#include "bloo/bl_stringmanager.h"
#include "bloo/bl_timer.h"
#include "bloo/bl_tweener.h"
#include "decorator_player.h"
#include "episode_manager.h"
#include "global.h"
#include "hud_element_types.h"
#include "promo_hud.h"
#include "state_event.h"
#include "todo_hud.h"
#include "zamf_utilities.h"
#include "zf_chatcontroller.h"

// the class statics, set up by this object's static init (001d12a8, _INIT_32 001d1b60) after the header statics.
u32 EventHud::kEventPanelAnimation_Open = BlHash("open_anim");
u32 EventHud::kEventPanelAnimation_Close = BlHash("close_anim");
u32 EventHud::kEventPanelAnimation_OpenPromo = BlHash("promo");
u32 EventHud::kEventPanelAnimation_OpenIdle = BlHash("ambient_uncompressed");
u32 EventHud::kEventPanelAnimation_ClosedIdle = BlHash("ambient_compressed");

// 001cd93c: the collapsed panel's bounds adjustment (the device check has no effect). promo_hud.cpp has a copy.
static blVec2 L_CollapsedBoundsAdjustment()
{
    blVec2 adjustment = {0.0f, 0.0f};
    adjustment.x = -60.0f;
    adjustment.y = -95.0f;
    u32 device = BlGetDeviceType();
    if (device <= 7 && ((1 << device) & 0xb0) != 0) {
    }
    return adjustment;
}

// 001cd988
static blVec2 L_CollapsedBoundsOffset()
{
    blVec2 offset = {0.0f, 0.0f};
    offset.x = 50.0f;
    offset.y = 85.0f;
    u32 device = BlGetDeviceType();
    if (device <= 7 && ((1 << device) & 0xb0) != 0) {
    }
    return offset;
}

// 001cd9d4 (and 001cdc80 for the deleting destructor)
EventHud::EventHud()
{
    m_pNoReward = nullptr;
    m_pPromoImage = nullptr;
    m_state = kStateNone;
    m_eventId = 0;
    m_rank = 0;
    m_score = 0;
    m_remaining = 0;
    m_nextScore = 0;
    m_inPosition.x = 0.0f;
    m_inPosition.y = 0.0f;
    m_outPosition.x = 0.0f;
    m_outPosition.y = 0.0f;
    m_slideOffset = 0.0f;
    m_timer = 0.0f;
    m_promoVisible = 0;
    m_unknown224 = 0;
    m_hideOnSlide = 0;
    m_iconsSet = 0;
    m_showTime = 0;
    m_noRewardShown = 0;
    SetID(kZAMF_EventHud);
    BlMemZero(&m_elements, sizeof(m_elements));
    BlMemZero(&m_buttons, sizeof(m_buttons));
    BlMemZero(&m_counters, sizeof(m_counters));
    BlMemZero(&m_texts, sizeof(m_texts));
    BlMemZero(&m_bars, sizeof(m_bars));
    BlMemZero(&m_nextReward, sizeof(m_nextReward));
}

// 001cdb60: the no-reward sprite is only deleted while it is on nothing.
EventHud::~EventHud()
{
    blSingleton<blTimer>::Instance()->RemoveDelay(this);
    ZFEventManager* events = blSingleton<ZFEventManager>::Instance();
    events->CleanDisplayedItemData((ZFEventManager::SDisplayedItemData*)events->GetDisplayedItemData());
    if (m_noRewardShown != 0)
        return;
    if (m_pNoReward != nullptr &&
        (m_pNoReward->GetNumRegisteredParents() != 0 || m_pNoReward->GetNode()->GetParentNode() != nullptr))
        return;
    if (m_pNoReward != nullptr) {
        blSingleton<blObjectManager>::Instance()->PrepareToDelete(m_pNoReward);
        m_pNoReward = nullptr;
    }
}

// 001cdca0
void EventHud::Init()
{
    m_state = kStateClosed;
    m_score = 0;
    m_rank = 0;
    m_nextScore = 0;
    m_remaining = 0;
    m_promoVisible = 0;
    m_hideOnSlide = 0;
    m_iconsSet = 0;
    CreateMainPanel();
    CreateButtons();
    CollapseTouchArea();
    blSceneObject* scene = m_elements[0]->GetScene();
    m_outPosition = scene->GetPosition();
    m_inPosition = m_outPosition;
    m_outPosition.x = m_outPosition.x + (scene->GetWidth() + 60.0f);
    m_counters[0]->UseDescriptiveFormat(1);
    scene->AddEventCallback(0x67, this, &EventHud::Toggle, nullptr);
    f32 half = 0.5f;
    m_pNoReward = blSceneObject::CreateAsSprite(BlHash("achievement_general"), kZAMF_UIMaterial,
        GetAtlasForDevice(kZAMF_UIAtlasName));
    m_pNoReward->FlipY();
    m_pNoReward->SetPosition(m_pNoReward->GetWidth() * half, -m_pNoReward->GetHeight() * half);
    SlideOut();
}

// 001cdec4: opens the event screen on the hud's event, retrying every 0.5 s (only from the timer) while the game
// is busy.
void EventHud::MoreInfo(blEvent* event)
{
    bool busy;
    if (blSingleton<EpisodeManager>::Instance()->IsInBetweenScenes() != 0 ||
        blSingleton<EpisodeManager>::Instance()->IsEnteringFullScreenUI()) {
        busy = true;
    } else {
        int full = blSingleton<EpisodeManager>::Instance()->IsInFullScreenUI();
        int levelUp = blSingleton<zfChatController>::Instance()->IsLevelUpQueued();
        int dead = blSingleton<EpisodeManager>::Instance()->GetPlayer()->IsAlive() == 0;
        int popup = blSingleton<blPopup>::Instance()->IsActive();
        busy = ((full | levelUp | dead | popup) != 0);
    }
    if (busy) {
        if (event->m_type == 800)
            blSingleton<blTimer>::Instance()->AddDelay(500, this, &EventHud::MoreInfo, nullptr, 0);
        return;
    }
    if (m_state == kStateOpen)
        Toggle(nullptr);
    blSingleton<EpisodeManager>::Instance()->SetEnteringFullScreenUI(1);
    blSingleton<EpisodeManager>::Instance()->EnterFullScreenUI();
    blSingleton<EventState>::Instance()->SetEvent(m_eventId);
    ZFEventManager* events = blSingleton<ZFEventManager>::Instance();
    events->DisplayEventPosterByID(m_eventId);
    if (events->GetActiveEventData() == nullptr) {
        ZFEventManager::SEvent* data = events->GetEventByID(m_eventId);
        LogPlayerGoalEvent("Event_Viewed", "EventName", kBlFlurryValString, data->name);
    }
    BlPermData_SetUInt(m_eventId, 1);
}

// 001ce064
void EventHud::TouchUp(blEvent* event)
{
    if (blSingleton<EpisodeManager>::Instance()->IsInBetweenScenes() != 0)
        return;
    if (blSingleton<EpisodeManager>::Instance()->IsEnteringFullScreenUI())
        return;
    if (blSingleton<EpisodeManager>::Instance()->IsInFullScreenUI() != 0)
        return;
    if (blSingleton<zfChatController>::Instance()->IsLevelUpQueued() == 0 &&
        static_cast<bl2dSceneSpriteEvent*>(event)->m_sprite == BlHash("promo_marker_hitbox"))
        MoreInfo(event);
}

// 001ce108: open closes (the rank counts again), closed opens (the rank shows "n of total").
void EventHud::Toggle(blEvent* event)
{
    blSceneObject* scene = m_elements[0]->GetScene();
    ZFEventManager* events = blSingleton<ZFEventManager>::Instance();
    if (m_state == kStateOpen) {
        m_state = kStateClosing;
        scene->SetAnimState((blSceneObject::EBl2DAnim_State)3, kEventPanelAnimation_Close, 0);
        scene->AddEventCallback(300, this, &EventHud::ToggleComplete, nullptr);
        m_counters[1]->SetObservedData(&m_rank);
        blSingleton<blTimer>::Instance()->RemoveDelay(this, &EventHud::UpdateTimeUntilEvent, nullptr);
        blSingleton<blTimer>::Instance()->AddDelay(100, this, &EventHud::UpdateTimeUntilEvent, nullptr, 0);
        CollapseTouchArea();
    } else if (m_state == kStateClosed) {
        m_state = kStateOpening;
        blSingleton<EpisodeManager>::Instance();
        if (!events->IsAnEventActive())
            scene->SetAnimState((blSceneObject::EBl2DAnim_State)3, kEventPanelAnimation_OpenPromo, 0);
        else
            scene->SetAnimState((blSceneObject::EBl2DAnim_State)3, kEventPanelAnimation_Open, 0);
        scene->AddEventCallback(300, this, &EventHud::ToggleComplete, nullptr);
        m_counters[0]->UseDescriptiveFormat(0);
        char text[0x20];
        BlStrPrintf(__FILE__, __LINE__, text, 0x20, "%u of %u", m_rank,
            blSingleton<ZFEventManager>::Instance()->GetTotalRankings(m_eventId));
        m_counters[1]->SetObservedData(nullptr);
        m_counters[1]->SetText(blSingleton<blStringManager>::Instance()->GetLocalizedString(text, 0x81));
        ExpandTouchArea();
    }
}

// 001ce38c: the promo timer shows the time until the event starts, every 0.1 s until it starts.
void EventHud::UpdateTimeUntilEvent(blEvent* event)
{
    ZFEventManager::SEvent* data = blSingleton<ZFEventManager>::Instance()->GetEventByID(m_eventId);
    if (data == nullptr) {
        m_texts[2]->Hide();
        m_texts[2]->SetText("");
        m_counters[0]->Show();
        m_counters[0]->SetMarkerPosition(BlHash("current_currency_marker"));
        return;
    }
    u32 left = blSingleton<ZFEventManager>::Instance()->TimeUntilEvent(*data);
    if (left == 0) {
        m_counters[0]->Show();
        m_counters[0]->SetMarkerPosition(BlHash("current_currency_marker"));
        return;
    }
    char text[0x80];
    BlSecondsDurationInFriendlySuperShort(text, 0x80, left);
    m_counters[0]->Hide();
    m_texts[2]->Show();
    m_texts[2]->SetText(text);
    m_texts[2]->SetMarkerPosition(BlHash("current_currency_marker"));
    blSingleton<blTimer>::Instance()->RemoveDelay(this, &EventHud::UpdateTimeUntilEvent, nullptr);
    blSingleton<blTimer>::Instance()->AddDelay(100, this, &EventHud::UpdateTimeUntilEvent, nullptr, 0);
}

// 001ce5c4
void EventHud::ToggleComplete(blEvent* event)
{
    ZFEventManager* events = blSingleton<ZFEventManager>::Instance();
    blSceneObject* scene = m_elements[0]->GetScene();
    scene->RemoveEventCallback(300, this, &EventHud::ToggleComplete);
    if (m_state == kStateOpening) {
        if (!events->IsAnEventActive()) {
            m_buttons[1]->Disable(1);
            scene->SetAnimState((blSceneObject::EBl2DAnim_State)2, kEventPanelAnimation_OpenPromo, 0);
        } else {
            m_buttons[1]->Enable();
            scene->SetAnimState((blSceneObject::EBl2DAnim_State)2, kEventPanelAnimation_OpenIdle, 0);
        }
        m_state = kStateOpen;
    } else if (m_state == kStateClosing) {
        m_state = kStateClosed;
        scene->SetAnimState((blSceneObject::EBl2DAnim_State)2, kEventPanelAnimation_ClosedIdle, 0);
    }
}

// 001ce6e0: the expanded bounds change nothing on any device (both zero).
void EventHud::ExpandTouchArea()
{
    blSceneObject* scene = m_elements[0]->GetScene();
    scene->AdjustBounds(0.0f, 0.0f);
    blVec2 offset = {0.0f, 0.0f};
    scene->OffsetBounds(offset);
    if (m_visible != 0) {
        blHudEvent hudEvent(0x6a4, this);
        RaiseEvent(&hudEvent);
    }
}

// 001ce760
void EventHud::CollapseTouchArea()
{
    blSceneObject* scene = m_elements[0]->GetScene();
    f32 x = L_CollapsedBoundsAdjustment().x;
    scene->AdjustBounds(x, L_CollapsedBoundsAdjustment().y);
    scene->OffsetBounds(L_CollapsedBoundsOffset());
    if (m_visible != 0) {
        blHudEvent hudEvent(0x6a5, this);
        RaiseEvent(&hudEvent);
    }
}

// 001ce7ec: listens to the promo hud collapsing and expanding.
void EventHud::AddCallbacks(Hud* hud)
{
    if (hud != nullptr) {
        blEventHandler<16>* handler = static_cast<PromoHud*>(hud);
        handler->AddEventCallback<EventHud>(0x6a5, this, &EventHud::OnPromoHudCollapsed, nullptr);
        handler->AddEventCallback<EventHud>(0x6a7, this, &EventHud::OnPromoHudExpanded, nullptr);
    }
}

// 001ce878
void EventHud::OnPromoHudExpanded(blEvent* event)
{
    if (m_state == kStateOpen)
        Toggle(nullptr);
}

// 001ce89c: checks the screen state and does nothing with it.
void EventHud::OnPromoHudCollapsed(blEvent* event)
{
    EpisodeManager* episodes = blSingleton<EpisodeManager>::Instance();
    if (!episodes->IsEnteringFullScreenUI() && episodes->IsInBetweenScenes() == 0)
        episodes->IsInFullScreenUI();
}

// 001ce8d4
void EventHud::SlideComplete(blEvent* event)
{
    if (m_hideOnSlide != 0) {
        Hide();
        m_hideOnSlide = 0;
    }
    blSingleton<blTimer>::Instance()->RemoveDelay(this, &EventHud::UpdateTimeUntilEvent, nullptr);
    blSingleton<blTimer>::Instance()->AddDelay(100, this, &EventHud::UpdateTimeUntilEvent, nullptr, 0);
}

// 001ce970
void EventHud::MoveUp()
{
    blSceneObject* scene = m_elements[0]->GetScene();
    blTweener* tweener = blSingleton<blTweener>::Instance();
    blVec2 position = {0.0f, 0.0f};
    position.y = (f32)BlGraphics_GetScreenHeight() * 0.85f - 80.0f;
    tweener->AddTween(scene, 200, (blTweener::ETweenProgress_Style)0)->TweenY(position.y);
}

// 001cea00
void EventHud::MoveDown()
{
    blTweener* tweener = blSingleton<blTweener>::Instance();
    blVec2 position = {0.0f, 0.0f};
    position.y = m_origin.y;
    tweener->AddTween(m_elements[0]->GetScene(), 200, (blTweener::ETweenProgress_Style)0)->TweenY(position.y);
}

// 001cea70: only with a promo image.
void EventHud::SlideOut()
{
    if (m_pPromoImage == nullptr)
        return;
    blTweener* tweener = blSingleton<blTweener>::Instance();
    blSceneObject* scene = m_elements[0]->GetScene();
    if (m_state == kStateOpen)
        Toggle(nullptr);
    CollapseTouchArea();
    blVec2 position = m_outPosition;
    tweener->AddTween(scene, 250, (blTweener::ETweenProgress_Style)4)
        ->TweenX(position.x)
        ->WithCallback(this, &EventHud::SlideComplete, nullptr);
}

// 001ceb30
int EventHud::IsPromoVisible()
{
    return Visible() != 0 && m_promoVisible != 0;
}

// 001ceb5c: puts an event's promo image on the panel and slides it in; the event screen opens after 0.5 s the
// first time, and while the event runs in state 1.
void EventHud::ShowEventPromo(u32 id)
{
    if (blSingleton<EpisodeManager>::Instance()->IsEnteringFullScreenUI() ||
        blSingleton<blPopup>::Instance()->IsActive() ||
        blSingleton<EpisodeManager>::Instance()->IsInBetweenScenes() != 0)
        return;
    ZFEventManager* events = blSingleton<ZFEventManager>::Instance();
    ZFEventManager::SEvent* data = events->GetEventByID(id);
    if (data == nullptr) {
        blSingleton<blPopup>::Instance()->ShowDebugPopup("D_ ERROR", "D_ Event for the provided ID not found.");
        return;
    }
    SetEventColour(data->colour);
    blSceneObject* scene = m_elements[0]->GetScene();
    scene->SetAnimState((blSceneObject::EBl2DAnim_State)2, kEventPanelAnimation_ClosedIdle, 0);
    blRenderManager* render = blSingleton<blRenderManager>::Instance();
    char name[0x80];
    GetSceneResourceForDevice(name, 0x80, data->promo.image);
    if (render->LoadSpriteIntoAtlas(name, (blPixelFormat)5, GetAtlasForDevice(kZAMF_UIAtlasName),
            blSingleton<blBufferManager>::Instance()->GetPrimaryLoadBuffer(), 0) != 0)
        return;
    if (m_pPromoImage != nullptr) {
        blSingleton<blObjectManager>::Instance()->PrepareToDelete(m_pPromoImage);
        m_pPromoImage = nullptr;
    }
    m_pPromoImage =
        blSceneObject::CreateAsSprite(BlHash(name), kZAMF_UIMaterial, GetAtlasForDevice(kZAMF_UIAtlasName));
    if (m_pPromoImage == nullptr) {
        blSingleton<blPopup>::Instance()->ShowDebugPopup("D_ Didn't find promo image", "D_ Couldn't load the promo image - is it named correctly?");
        return;
    }
    render->RegisterBl2DSpriteReplacement(scene, BlHash("promo_marker"), m_pPromoImage);
    if (BlGetDeviceType() == 7)
        m_pPromoImage->AdjustBounds(m_pPromoImage->GetWidth() / 2.5f, m_pPromoImage->GetHeight() / 1.5f);
    const ZFEventManager::SPlayerEventState* state = events->GetPlayerEventState(id);
    if (BlPermData_GetUInt(state->id) == 0) {
        blSingleton<blTimer>::Instance()->AddDelay(500, this, &EventHud::MoreInfo, nullptr, 0);
    } else if (state->state == 1 && events->IsEventRunning(*data)) {
        blSingleton<blTimer>::Instance()->AddDelay(500, this, &EventHud::MoreInfo, nullptr, 0);
    }
    m_eventId = id;
    m_promoVisible = 1;
    m_state = kStateClosed;
    m_buttons[2]->Disable(1);
    SetEventIcons(data->smallIcon, data->mediumIcon, data->largeIcon);
    SlideIn();
}

// 001cef00
void EventHud::HideEventPromo()
{
    m_buttons[2]->Enable();
    m_counters[0]->SetObservedData(&m_score);
    blSceneObject* scene = m_elements[0]->GetScene();
    scene->ShowBl2DSprite(BlHash("progress_bar_marker"), 0);
    scene->SetAnimState((blSceneObject::EBl2DAnim_State)2, kEventPanelAnimation_ClosedIdle, 0);
    m_promoVisible = 0;
    m_state = kStateClosed;
    CollapseTouchArea();
}

// 001cefb8: below the todo hud's active goal.
blVec2 EventHud::GetEventHUDPosition()
{
    TodoHud* todo = (TodoHud*)blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_TodoHud);
    blRect bounds = todo->GetCurrentActiveGoalBounds();
    blVec2 position = {0.0f, 0.0f};
    position.x = 0.0f;
    position.y = bounds.min.y;
    return position;
}

// 001cf024
void EventHud::SlideIn()
{
    blTweener* tweener = blSingleton<blTweener>::Instance();
    blSceneObject* scene = m_elements[0]->GetScene();
    if (m_state == kStateOpen || m_state == kStateOpening)
        ExpandTouchArea();
    tweener->AddTween(scene, 250, (blTweener::ETweenProgress_Style)4)
        ->TweenX(m_inPosition.x)
        ->WithCallback(this, &EventHud::SlideComplete, nullptr);
    if (Visible() != 0)
        BlSessionM_ShowButton(0);
}

// 001cf0f0
void EventHud::SlideDown(f32 amount)
{
    blTweener* tweener = blSingleton<blTweener>::Instance();
    blSceneObject* scene = m_elements[0]->GetScene();
    blVec2 position = scene->GetPosition();
    m_slideOffset = amount - 40.0f;
    tweener->AddTween(scene, 200, (blTweener::ETweenProgress_Style)0)->TweenY(position.y - m_slideOffset);
}

// 001cf17c
void EventHud::SlideUp()
{
    blTweener* tweener = blSingleton<blTweener>::Instance();
    blSceneObject* scene = m_elements[0]->GetScene();
    blVec2 position = scene->GetPosition();
    tweener->AddTween(scene, 200, (blTweener::ETweenProgress_Style)0)->TweenY(position.y + m_slideOffset);
    m_slideOffset = 0.0f;
}

// 001cf200: the panel and its texts, placed on the right, 85% down the screen.
void EventHud::CreateMainPanel()
{
    blHudElementFactory* factory = blSingleton<blHudElementFactory>::Instance();
    blStringManager* strings = blSingleton<blStringManager>::Instance();
    blSceneObject* panel =
        blSceneObject::CreateAsBl2D("event_hud.bl2d", kZAMF_UIMaterial, 0, GetHudSceneBatchLoaderForDevice());
    m_elements[0] = factory->NewHUDElement("event_hud:panel", panel);
    blSceneObject* text = blSceneObject::CreateAsFont(BlHash("event_hud:score"), "", GetDefaultFontForDevice(),
        kZAMF_DefaultFontMaterial, 0x20, (blTextAlign)2, 0, __FILE__, __LINE__);
    m_counters[0] = (CCounterHudElement<u32>*)factory->NewCounterElement("event_hud:score", text);
    text = blSceneObject::CreateAsFont(BlHash("event_hud:rank"), "", GetDefaultFontForDevice(),
        kZAMF_DefaultFontMaterial, 0x20, (blTextAlign)2, 0, __FILE__, __LINE__);
    m_counters[1] = (CCounterHudElement<u32>*)factory->NewCounterElement("event_hud:rank", text);
    text = blSceneObject::CreateAsFont(BlHash("event_hud:nextreward"), "", GetDefaultFontForDevice(),
        kZAMF_DefaultFontMaterial, 0x20, (blTextAlign)2, 0, __FILE__, __LINE__);
    m_nextReward[0] = (CTextHudElement<u32>*)factory->NewUIntElement("event_hud:nextrewardscore", text);
    text = blSceneObject::CreateAsFont(BlHash("event_hud:rewardtext"),
        strings->GetLocalizedString(strings->GetString(BlHash("event_hud_rewardtext")), 0x81),
        GetDefaultFontForDevice(), kZAMF_DefaultFontMaterial, 0x20, (blTextAlign)2, 0, __FILE__, __LINE__);
    m_texts[0] = (CTextHudElement<char*>*)factory->NewCharTextElement("event_hud:rewardtext", text);
    text = blSceneObject::CreateAsFont(BlHash("event_hud:itemwindowtext"), "", GetDefaultFontForDevice(),
        kZAMF_DefaultFontMaterial, 0x20, (blTextAlign)2, 0, __FILE__, __LINE__);
    m_texts[1] = (CTextHudElement<char*>*)factory->NewCharTextElement("event_hud:itemwindowtext", text);
    text = blSceneObject::CreateAsFont(BlHash("event_hud:promotimer"), "", GetDefaultFontForDevice(),
        kZAMF_DefaultFontMaterial, 0x20, (blTextAlign)2, 0, __FILE__, __LINE__);
    m_texts[2] = (CTextHudElement<char*>*)factory->NewCharTextElement("event_hud:promotimer", text);
    blSceneObject* bar = blSceneObject::CreateAsBl2D("liquid_bars_animation.bl2d", kZAMF_UIMaterial, 0,
        GetHudSceneBatchLoaderForDevice());
    m_bars[0] = (CProgressBarHudElement<u32>*)factory->NewProgressElement("event_hud:scorebar", bar);
    m_origin.x = (f32)BlGraphics_GetScreenWidth() - panel->GetWidth() * 0.5f;
    m_origin.y = (f32)((f64)((f32)BlGraphics_GetScreenHeight() * 0.85f) - (f64)panel->GetHeight() * 0.5 + 40.0);
    AddElement(m_elements[0]);
    AddElement(m_counters[0], m_elements[0]);
    AddElement(m_counters[1], m_elements[0]);
    AddElement(m_nextReward[0], m_elements[0]);
    AddElement(m_texts[0], m_elements[0]);
    AddElement(m_texts[1], m_elements[0]);
    AddElement(m_texts[2], m_elements[0]);
    AddElement(m_bars[0], m_elements[0]);
    m_elements[0]->SetPosition(m_origin);
    m_counters[0]->SetMarkerPosition(BlHash("current_currency_marker"));
    m_counters[0]->SetObservedData(&m_score);
    m_counters[1]->SetMarkerPosition(BlHash("rank_text_marker"));
    m_counters[1]->SetObservedData(&m_rank);
    m_nextReward[0]->SetMarkerPosition(BlHash("next_lvl_currency_marker"));
    m_nextReward[0]->SetObservedData(&m_remaining);
    m_texts[0]->SetMarkerPosition(BlHash("reward_text_marker"));
    m_texts[2]->SetMarkerPosition(BlHash("current_currency_marker"));
    m_texts[1]->SetMarkerPosition(BlHash("item_description_marker"));
    m_bars[0]->SetMarkerPosition(BlHash("progress_bar_marker"));
    panel->HideBl2DSprite(BlHash("progress_bar_crop"));
    UpdateEventProgress();
}

// 001cfa28: the event and toggle buttons toggle the panel, more info opens the event screen.
void EventHud::CreateButtons()
{
    blHudElementFactory* factory = blSingleton<blHudElementFactory>::Instance();
    blSceneObject* scene = m_elements[0]->GetScene();
    m_buttons[0] = factory->NewWrappedButtonElement("event_hud:eventbutton", scene, BlHash("event_btn_down"),
        BlHash("event_btn"), 0, 0, blEffectManager::kDefaultButtonSound);
    AddElementRaw(m_buttons[0]);
    m_buttons[0]->AttachButtonCallback(this, &EventHud::Toggle, nullptr);
    m_buttons[1] = factory->NewWrappedButtonElement("event_hud:moreinfobutton", scene, BlHash("more_info_btn_down"),
        BlHash("more_info_btn"), 0, 0, blEffectManager::kDefaultButtonSound);
    AddElementRaw(m_buttons[1]);
    m_buttons[1]->AttachButtonCallback(this, &EventHud::MoreInfo, nullptr);
    m_buttons[2] = factory->NewWrappedButtonElement("event_hud:togglebutton", scene, BlHash("compress_arrow"),
        BlHash("compress_arrow"), 0, 0, blEffectManager::kDefaultButtonSound);
    AddElementRaw(m_buttons[2]);
    m_buttons[2]->AttachButtonCallback(this, &EventHud::Toggle, nullptr);
    scene->AddEventCallback(0x1f5, this, &EventHud::TouchUp, nullptr);
}

// 001cfcbc: rank, score and the next progress reward of the hud's event for this player.
void EventHud::UpdateToLatestEventProgress(int rewarded, int pending)
{
    ZFEventManager* events = blSingleton<ZFEventManager>::Instance();
    DPlayer* player = blSingleton<EpisodeManager>::Instance()->GetPlayer();
    const char* uuid = player->GetUUID();
    ZFEventManager::SEventRanking* ranking =
        blSingleton<ZFEventManager>::Instance()->GetPlayerRankingForEvent(BlHash(uuid), m_eventId);
    const ZFEventManager::SPlayerEventState* state = events->GetPlayerEventState(m_eventId);
    if (m_eventId == 0)
        return;
    if (ranking == nullptr)
        SetRank(0);
    else
        SetRank(ranking->rank + 1);
    if (state == nullptr)
        return;
    SetScore(state->score);
    const ZFEventManager::SProgressReward* reward = events->GetProgressRewardsForScore(m_eventId, state->score);
    if (reward == nullptr) {
        SetRemainingScore(99999999);
        SetEventReward(nullptr, 0);
    } else {
        ZFEventManager::SEventReward* first = reward->pRewards;
        SetRemainingScore(reward->score);
        if (pending == 0)
            SetEventReward(first, rewarded);
    }
}

// 001cfddc
void EventHud::UpdateEventProgress()
{
    blSceneObject* scene = m_elements[0]->GetScene();
    blRect bounds = scene->GetSpriteBounds(BlHash("progress_bar_crop"), GetHudSceneBatchLoaderForDevice());
    m_bars[0]->SetUpProgress((bloo::CProgressBarHudElement::EProgress_Style)0, bounds, &m_score, m_nextScore);
}

// 001cfe64
void EventHud::SetActiveEvent(u32 id)
{
    ZFEventManager* events = blSingleton<ZFEventManager>::Instance();
    if (!events->IsEventIDRegistered(id))
        return;
    m_eventId = id;
    ZFEventManager::SEvent* data = events->GetActiveEventData();
    HideEventPromo();
    if (data == nullptr) {
        Hide();
    } else {
        SetEventColour(data->colour);
        SetEventIcons(data->smallIcon, data->mediumIcon, data->largeIcon);
        UpdateToLatestEventProgress(0, 0);
    }
}

// 001cfef8: the reward's card on the item marker with its count, or the no-reward sprite when none is left.
void EventHud::SetEventReward(ZFEventManager::SEventReward* reward, int next)
{
    blSceneObject* scene = m_elements[0]->GetScene();
    ZFEventManager* events = blSingleton<ZFEventManager>::Instance();
    blRenderManager* render = blSingleton<blRenderManager>::Instance();
    const ZFEventManager::SPlayerEventState* state = events->GetPlayerEventState(m_eventId);
    char text[0x20];
    BlMemZero(text, 0x20);
    if (reward == nullptr) {
        blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(scene, BlHash("item_marker"),
            m_pNoReward);
        scene->ShowBl2DSprite(BlHash("item_marker"), 0);
        m_noRewardShown = 1;
        return;
    }
    ZFEventManager::SDisplayedItemData* shown = (ZFEventManager::SDisplayedItemData*)events->GetDisplayedItemData();
    if (shown->pObject != nullptr)
        render->UnregisterBl2DSpriteReplacement(scene->GetUniqueID(), shown->pObject->GetUniqueID());
    u32 tier = state->tier;
    if (next != 0)
        tier = tier + 1;
    blSceneObject* card = events->GetFirstProgressRewardSceneObject(tier);
    ZFEventManager::SDisplayedItemData* data = (ZFEventManager::SDisplayedItemData*)events->GetDisplayedItemData();
    if (data == nullptr)
        return;
    if (data->unknown0 == 0)
        L_BlStrCpy(text, "", 0x20, __FILE__, __LINE__);
    else
        BlStrPrintf(__FILE__, __LINE__, text, 0x20, "%u", data->unknown0);
    m_texts[1]->SetText(text);
    if (card != nullptr) {
        blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(scene, BlHash("item_marker"), card);
        scene->ShowBl2DSprite(BlHash("item_marker"), 0);
        if (m_pNoReward != card)
            m_noRewardShown = 0;
    }
}

// 001d0110: 0 is "Updating..."; open shows "n of total" (total shortened), closed counts the rank.
void EventHud::SetRank(u32 rank)
{
    if (rank == 0) {
        m_counters[1]->SetObservedData(nullptr);
        m_counters[1]->SetText(blSingleton<blStringManager>::Instance()->GetLocalizedString("Updating...", 0x81));
        return;
    }
    m_rank = rank;
    if (m_state == kStateClosed || m_state == kStateClosing) {
        m_counters[1]->SetObservedData(&m_rank);
        return;
    }
    char total[0x20];
    char text[0x20];
    BlIntToDescriptiveShort(total, 0x20, blSingleton<ZFEventManager>::Instance()->GetTotalRankings(m_eventId));
    BlStrPrintf(__FILE__, __LINE__, text, 0x20, "%u of %s", m_rank, total);
    m_counters[1]->SetObservedData(nullptr);
    m_counters[1]->SetText(blSingleton<blStringManager>::Instance()->GetLocalizedString(text, 0x81));
}

// 001d0288
void EventHud::SetScore(u32 score)
{
    m_score = score;
}

// 001d029c: 99999999 means the top reward is reached.
void EventHud::SetRemainingScore(u32 score)
{
    if (score == 99999999) {
        m_nextScore = m_score;
        m_nextReward[0]->SetObservedData(nullptr);
        m_nextReward[0]->SetText(blSingleton<blStringManager>::Instance()->GetLocalizedString("Top Tier!", 0x81));
    } else {
        m_remaining = score - m_score;
        m_nextScore = score;
    }
    UpdateEventProgress();
}

// 001d0340: the panel and the score bar in the event colour, the bar's highlights lighter.
void EventHud::SetEventColour(u32 colour)
{
    blSceneObject* scene = m_elements[0]->GetScene();
    scene->ColourBl2DSprite(BlHash("event_colourize"), colour);
    u32 light = BlColour_Lighten(colour, 0.2f);
    blSceneObject* bar = m_bars[0]->GetScene();
    bar->ColourBl2DSprite(BlHash("liquid_middle"), colour);
    bar->ColourBl2DSprite(BlHash("liquid_right_cap"), colour);
    bar->ColourBl2DSprite(BlHash("liquid_rim"), light);
    bar->ColourBl2DSprite(BlHash("liquid_ripple"), light);
    bar->ColourBl2DSprite(BlHash("bubbles"), light);
}

// 001d0458: once only.
void EventHud::SetEventIcons(const char* small, const char* medium, const char* large)
{
    blRenderManager* render = blSingleton<blRenderManager>::Instance();
    blSceneObject* scene = m_elements[0]->GetScene();
    if (scene == nullptr || m_iconsSet != 0)
        return;
    const char* icons[3] = {small, medium, large};
    const char* markers[3] = {"small_icon_marker", "medium_icon_marker", "large_icon_marker"};
    for (u32 i = 0; i < 3; i++) {
        if (icons[i] == nullptr)
            continue;
        blSceneObject* icon = blSceneObject::CreateAsSprite(BlHash(icons[i]), kZAMF_UIMaterial,
            GetAtlasForDevice(kZAMF_UIAtlasName));
        if (icon == nullptr)
            continue;
        icon->FlipY();
        icon->SetPosition(icon->GetWidth() * 0.5f, -icon->GetHeight() * 0.5f);
        render->RegisterBl2DSpriteReplacement(scene, BlHash(markers[i]), icon);
    }
    m_iconsSet = 1;
}

// 001d06c0: in an event's last day the score counter swaps with the time left every 5 s.
void EventHud::UpdateEventTimer(f32 elapsed)
{
    ZFEventManager* events = blSingleton<ZFEventManager>::Instance();
    ZFEventManager::SEvent* data = events->GetActiveEventData();
    if (!events->IsAnEventActive())
        return;
    u32 left = events->EventTimeRemaining(*data);
    char text[0x20];
    L_BlStrCpy(text, "", 0x20, __FILE__, __LINE__);
    if (left < 86400)
        m_timer = m_timer + elapsed;
    else
        m_showTime = 0;
    if (m_showTime == 0) {
        m_counters[0]->SetObservedData(&m_score);
    } else {
        BlSecondsDurationInFriendlyReallyShort(text, 0x20, left);
        m_counters[0]->SetObservedData(nullptr);
        m_counters[0]->SetText(text);
    }
    if (m_timer >= 5000.0f) {
        m_showTime = m_showTime == 0;
        m_timer = 0.0f;
    }
}

// 001d0844
int EventHud::HandleBackKey()
{
    if (m_state == kStateOpen && m_promoVisible == 0) {
        Toggle(nullptr);
        return 1;
    }
    return 0;
}
