// the safe house repair hud: four option plates (repair, upgrade, scrap, cancel) that fan out by the target.
#include "repair_hud.h"
#include "Decomp.h"
#include "bl_fontrenderer.h"
#include "default_hud.h"
#include "enemy_hud.h"
#include "episode_manager.h"
#include "event_hud.h"
#include "global.h"
#include "promo_hud.h"
#include "state_workshop.h"
#include "todo_hud.h"
#include "zamf_utilities.h"
#include "zf_chatcontroller.h"
#include "zf_combatcontroller.h"
#include "bloo/bl_effectmanager.h"
#include "bloo/bl_hudelements.h"
#include "bloo/bl_hudmanager.h"
#include "bloo/bl_objectmanager.h"
#include "bloo/bl_scenenode.h"
#include "bloo/bl_sceneobject.h"
#include "bloo/bl_sceneobjectmanager.h"
#include "bloo/bl_statemanager.h"
#include "bloo/bl_stringmanager.h"
#include "bloo/bl_tweener.h"

// 0040f540 (static init 00209c30, after zamf_utilities.h's statics).
static u32 s_attackIconMarker = BlHash("attack_icon_marker");
// 0040f544: the target's last x.
static f32 s_lastTargetX;

// 00208704
RepairHud::RepairHud(blSceneObject*)
{
    m_pTarget = nullptr;
    SetID(kZAMF_RepairHud);
    blSceneObject* node = blSingleton<blSceneObjectManager>::Instance()->CreateSceneObject(BlHash("repair_hud_node"));
    node->SetRenderDepth((blSceneObject::ERenderDepth_Level)0);
    node->FlipY();
    SetParent(node);
    m_open = 0;
}

// 002087a4
RepairHud::~RepairHud()
{
    if (m_pParent != nullptr) {
        blSingleton<blObjectManager>::Instance()->PrepareToDelete(m_pParent);
        m_pParent = nullptr;
    }
    for (int i = 3; i >= 0; i--) {
        if (m_owned[i] != nullptr) {
            blSingleton<blObjectManager>::Instance()->PrepareToDelete(m_owned[i]);
            m_owned[i] = nullptr;
        }
    }
}

// 00208880: the plates are built last to first; the cancel plate is purple.
void RepairHud::Init()
{
    char text[0x80];
    blStringManager* strings = blSingleton<blStringManager>::Instance();
    const char* labels[4];
    labels[0] = strings->GetLocalizedString("Repair", 0x81);
    labels[1] = blSingleton<blStringManager>::Instance()->GetLocalizedString("Upgrade", 0x81);
    labels[2] = blSingleton<blStringManager>::Instance()->GetLocalizedString("Scrap", 0x81);
    labels[3] = blSingleton<blStringManager>::Instance()->GetLocalizedString("Cancel", 0x81);
    for (int i = 3; i >= 0; i--) {
        blSceneObject* plate =
            blSceneObject::CreateAsBl2D("chat_bar.bl2d", kZAMF_DefaultMaterial, 0, GetHudSceneBatchLoaderForDevice());
        m_owned[i] = plate;
        plate->ForceToMainRenderer();
        BlStrPrintf(__FILE__, __LINE__, text, sizeof(text), "repair_hud_option_plate%u", i + 1);
        plate->SetUniqueID(BlHash(text));
        plate->ColourBl2DSprite(BlHash("button_normal"), 0xffab5291);
        plate->ColourBl2DSprite(BlHash("button_down"), 0xffab5291);
        plate->HideBl2DSprite(s_attackIconMarker);
        plate->SetTouchable(1);
        BlStrPrintf(__FILE__, __LINE__, text, sizeof(text), "repair_option%u", i + 1);
        CWrappedButtonElement* button = blSingleton<blHudElementFactory>::Instance()->NewWrappedButtonElement(text,
            plate, BlHash("button_down"), BlHash("button_normal"), 1, 0, blEffectManager::kDefaultButtonSound);
        button->AttachButtonCallback(this, &RepairHud::OnButtonTouch, nullptr);
        AddElement(button);
        BlStrPrintf(__FILE__, __LINE__, text, sizeof(text), "repair_hud_button_text%u", i + 1);
        blSceneObject* label = blSceneObject::CreateAsFont(BlHash(text), labels[i], GetDefaultFontForDevice(),
            kZAMF_DefaultFontMaterial, 0x80, kBlTextAlignCenter, 1, __FILE__, __LINE__);
        label->SetColour(0xffffffff, (u32)-1);
        label->SetTouchable(0);
        BlStrPrintf(__FILE__, __LINE__, text, sizeof(text), "repair_hud_button_elem%u", i + 1);
        CHudElement* element = (CHudElement*)blSingleton<blHudElementFactory>::Instance()->NewCharTextElement(text,
            label);
        AddElement(element, button);
        element->SetMarkerPosition(BlHash("textmarker_task"));
        m_plates[i] = plate;
    }
    m_plates[3]->ColourBl2DSprite(BlHash("button_normal"), 0xff7c3bd4);
    m_plates[3]->ColourBl2DSprite(BlHash("button_down"), 0xff2b0aa3);
    m_unknown1C = 0;
    m_rolling = 0;
    m_open = 0;
    m_count = 4;
}

// 00208c68: beside the target, on the side it faces.
void RepairHud::UpdatePosition()
{
    blVec2 pos = m_pTarget->GetWorldPos(1);
    if (!BlFloatEqu(pos.x, s_lastTargetX, 1.0f))
        s_lastTargetX = pos.x;
    blSceneObject* target = m_pTarget;
    blGameObject* parent = m_pParent->GetNode()->GetParentNode()->GetObject();
    pos.x = pos.x + target->GetLinearRootMotionOffset();
    blVec2 offset;
    offset.x = (f32)m_direction * (target->GetRealWidth() - 25.0f);
    offset.y = target->GetRealHeight() * 0.5f - 25.0f;
    blVec2 hud;
    if (!target->IsSubRendered(0)) {
        hud.x = pos.x - parent->GetRealWidth() * 0.5f + offset.x;
        hud.y = parent->GetRealHeight() * 0.5f - pos.y - offset.y;
    } else {
        hud.x = (f32)((f64)pos.x - (f64)BlAbs(parent->GetWidth()) * 0.5 + (f64)offset.x);
        hud.y = (f32)((f64)BlAbs(parent->GetHeight()) * 0.5 - (f64)pos.y - (f64)offset.y);
    }
    m_pParent->SetPosition(hud.x, hud.y);
}

// 00208f08
void RepairHud::Clear()
{
    bool none;
    if (m_pParent == nullptr || m_pParent->GetNode() == nullptr)
        none = true;
    else
        none = false;
    if (none)
        return;
    if (m_pParent->GetNode()->GetParentNode() != nullptr)
        m_pParent->GetNode()->GetParentNode()->RemoveChild(m_pParent);
    m_pParent->SetVisible(0);
    m_open = 0;
}

// 00208f88: hangs the hud on the target; show 0 puts it on the left (flipped).
void RepairHud::SetTarget(blSceneObject* target, int show)
{
    if (target == nullptr && m_pTarget == nullptr)
        return;
    m_pTarget = target;
    m_direction = show == 0 ? -1 : 1;
    m_pTarget->GetNode()->AddChild(m_pParent);
    m_pParent->SetVisible(1);
    blSceneObject* object = m_pTarget;
    bool flip;
    if (show == 0 && !m_pParent->IsFlippedX())
        flip = true;
    else
        flip = false;
    if (flip) {
        m_pParent->FlipX();
    } else {
        bool unflip;
        if (show == 0 || !m_pParent->IsFlippedX())
            unflip = false;
        else
            unflip = true;
        if (unflip)
            m_pParent->FlipX();
    }
    f32 x = 150.0f + 5.0f;
    f32 y = 0.0f - 15.0f;
    m_pParent->SetPosition(x + object->GetLinearRootMotionOffset(), y);
    m_open = 0;
}

// 002090cc
void RepairHud::OnCancelTouch(blEvent*)
{
}

// 002090d8: repair, upgrade or scrap opens the workshop in that mode; cancel only rolls in.
void RepairHud::OnButtonTouch(blEvent* event)
{
    char text[0x80];
    blSceneObject* touched = static_cast<blSceneObject*>(static_cast<blCustomButtonEvent*>(event)->m_pObject);
    if (touched == nullptr || m_rolling != 0)
        return;
    for (u32 i = 0; i < 4; i++) {
        BlStrPrintf(__FILE__, __LINE__, text, sizeof(text), "repair_option%u", i + 1);
        if (touched != GetElement(BlHash(text))->GetScene())
            continue;
        RollIn();
        if (i == 0)
            blSingleton<WorkshopState>::Instance()->ChangeMode(0);
        else if (i == 1)
            blSingleton<WorkshopState>::Instance()->ChangeMode(2);
        else if (i == 2)
            blSingleton<WorkshopState>::Instance()->ChangeMode(1);
        if (i == 3)
            continue;
        EpisodeManager* episodes = blSingleton<EpisodeManager>::Instance();
        if (episodes->IsInBetweenScenes() || blSingleton<EpisodeManager>::Instance()->IsInFullScreenUI() ||
            blSingleton<EpisodeManager>::Instance()->IsEnteringFullScreenUI() ||
            blSingleton<zfCombatController>::Instance()->IsActive() != 0 ||
            blSingleton<zfChatController>::Instance()->IsActive(0) != 0)
            break;
        blSingleton<EpisodeManager>::Instance()->EnterFullScreenUI();
        blSingleton<EpisodeManager>::Instance()->SetEnteringFullScreenUI(1);
        DefaultHud* defaultHud = static_cast<DefaultHud*>(blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_DefaultHud));
        if (defaultHud != nullptr)
            defaultHud->SlideHudOut(1);
        TodoHud* todo = static_cast<TodoHud*>(blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_TodoHud));
        if (todo != nullptr)
            todo->SlideHudOut();
        EventHud* eventHud = static_cast<EventHud*>(blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_EventHud));
        if (eventHud != nullptr)
            eventHud->SlideOut();
        EnemyHud* enemy = static_cast<EnemyHud*>(blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_EnemyHud));
        if (enemy != nullptr)
            enemy->SlideHudOut();
        PromoHud* promo = static_cast<PromoHud*>(blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_PromoHud));
        if (promo != nullptr)
            promo->SlideOut();
        WorkshopState* workshop = blSingleton<WorkshopState>::Instance();
        blSingleton<blTweener>::Instance()
            ->AddTween(blSingleton<EpisodeManager>::Instance()->GetCurrentScene(), 500,
                (blTweener::ETweenProgress_Style)0)
            ->TweenFade(1.0f)
            ->WithCallback(&blStateManager::PushTransitionCallback, static_cast<blGameState*>(workshop));
    }
}

// 002093cc
void RepairHud::HideOptions()
{
    char text[0x80];
    for (u32 i = 0; i < 4; i++) {
        BlStrPrintf(__FILE__, __LINE__, text, sizeof(text), "repair_option%u", i + 1);
        GetElement(BlHash(text))->Hide();
    }
}

// 00209464: the plates fan out on an arc.
void RepairHud::CustomRollOutCallback(blEvent* event)
{
    f32 progress = static_cast<blTweenEvent*>(event)->m_progress;
    blSceneObject* sender = static_cast<blSceneObject*>(event->m_pSender);
    for (u32 i = 0; i < m_count; i++) {
        if (m_plates[i] != sender)
            continue;
        sender->SetVisible(1);
        f32 x = progress * -100.0f +
                BlSin(((f32)(i + 1) * 0.314159214f + 0.785398006f) * progress) * 160.0f;
        f32 y = (((f32)i + 1.0f) * -65.0f - 15.0f) * progress;
        sender->SetX(x * (f32)m_direction);
        sender->SetY(y + m_yOffset);
    }
}

// 002095b4
void RepairHud::CustomRollInCallback(blEvent* event)
{
    f32 progress = static_cast<blTweenEvent*>(event)->m_progress;
    blSceneObject* sender = static_cast<blSceneObject*>(event->m_pSender);
    for (u32 i = 0; i < m_count; i++) {
        if (m_plates[i] != sender)
            continue;
        f32 x = (1.0f - progress) * -100.0f +
                BlSin((1.0f - progress) * ((f32)(i + 1) * 0.314159214f + 0.785398006f)) * 160.0f;
        f32 y = (1.0f - progress) * (((f32)i + 1.0f) * -65.0f - 15.0f);
        sender->SetX(x * (f32)m_direction);
        sender->SetY(y + m_yOffset);
    }
}

// 0020971c
void RepairHud::RollOut()
{
    if (m_rolling != 0)
        return;
    if (m_count == 0) {
        OnRollOut(nullptr);
        return;
    }
    m_rolling = 1;
    // the original passes an uninitialised vector for both ends; the custom callback ignores them.
    blVec2 unused = {0.0f, 0.0f};
    u32 i;
    for (i = 0; i < m_count - 1; i++) {
        blSingleton<blTweener>::Instance()
            ->AddTween(m_plates[i], 500, (blTweener::ETweenProgress_Style)4)
            ->TweenCustom(this, &RepairHud::CustomRollOutCallback, unused, unused, nullptr);
    }
    blSingleton<blTweener>::Instance()
        ->AddTween(m_plates[i], 500, (blTweener::ETweenProgress_Style)4)
        ->TweenCustom(this, &RepairHud::CustomRollOutCallback, unused, unused, nullptr)
        ->WithCallback(this, &RepairHud::OnRollOut, nullptr);
    m_yOffset = 50.0f;
    m_open = 1;
}

// 00209894
void RepairHud::RollIn()
{
    if (m_rolling != 0)
        return;
    m_rolling = 1;
    blVec2 unused = {0.0f, 0.0f};
    u32 i;
    for (i = 0; i < m_count - 1; i++) {
        blSingleton<blTweener>::Instance()
            ->AddTween(m_plates[i], 500, (blTweener::ETweenProgress_Style)4)
            ->TweenCustom(this, &RepairHud::CustomRollInCallback, unused, unused, nullptr);
    }
    blSingleton<blTweener>::Instance()
        ->AddTween(m_plates[i], 500, (blTweener::ETweenProgress_Style)4)
        ->TweenCustom(this, &RepairHud::CustomRollInCallback, unused, unused, nullptr)
        ->WithCallback(this, &RepairHud::OnRollIn, nullptr);
}

// 002099e8
void RepairHud::OnRollOut(blEvent*)
{
    m_rolling = 0;
}

// 002099f8
void RepairHud::OnRollIn(blEvent*)
{
    m_rolling = 0;
    HideOptions();
    m_open = 0;
}
