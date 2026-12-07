// the chat hud: the conversation plate with its text, next page icon and options.
#include "chat_hud.h"
#include "Decomp.h"
#include "bl_fontrenderer.h"
#include "episode_manager.h"
#include "bl_commandbuffer.h"
#include "global.h"
#include "hud_element_types.h"
#include "location_manager.h"
#include "zamf_quests.h"
#include "zamf_utilities.h"
#include "zf_chatcontroller.h"
#include "bloo/bl_effectmanager.h"
#include "bloo/bl_hudelements.h"
#include "bloo/bl_objectmanager.h"
#include "bloo/bl_rendermanager.h"
#include "bloo/bl_scenenode.h"
#include "bloo/bl_stringmanager.h"
#include "decorator_player.h"
#include "bloo/bl_sceneobject.h"
#include "bloo/bl_sceneobjectmanager.h"
#include "bloo/bl_tweener.h"

#include <utility>

// 003fe838
static const char* s_dummyText = "Dummy";
// 0040e14c / 0040e150 (static init 0016178c, after zamf_utilities.h's statics).
static u32 s_attackIconMarker = BlHash("attack_icon_marker");
static u32 s_buttonTapSound = BlHash("ZAMF_GenericButtonTap.wav");
// 0040e154: the target's last x.
static f32 s_lastTargetX;

// 0015dc9c
ChatHud::ChatHud(blSceneObject* target)
{
    m_pTarget = nullptr;
    SetID(kZAMF_ChatHud);
    blSceneObject* node = blSingleton<blSceneObjectManager>::Instance()->CreateSceneObject(BlHash("chat_hud_node"));
    node->SetRenderDepth((blSceneObject::ERenderDepth_Level)0);
    node->FlipY();
    SetParent(node);
    for (int i = 0; i < 5; i++) {
        m_optionTexts[i] = new char[0x80];
        m_optionCosts[i] = new char[0x80];
        BlStrCpy(m_optionTexts[i], s_dummyText, 0x80);
        BlStrCpy(m_optionCosts[i], "1", 0x80);
    }
    m_text = new char[0x204];
    m_name = new char[0x80];
    // port: left unset in the original (fresh android memory is zero); the text element prints m_text each frame.
    m_text[0] = '\0';
    m_name[0] = '\0';
}

// 0015de04
ChatHud::~ChatHud()
{
    if (m_pParent != nullptr) {
        blSingleton<blObjectManager>::Instance()->PrepareToDelete(m_pParent);
        m_pParent = nullptr;
    }
    for (int i = 0; i < 5; i++) {
        if (m_optionTexts[i] != nullptr) {
            delete[] m_optionTexts[i];
            m_optionTexts[i] = nullptr;
        }
        if (m_optionCosts[i] != nullptr) {
            delete[] m_optionCosts[i];
            m_optionCosts[i] = nullptr;
        }
    }
    // the name buffer is not freed, as in the original.
    if (m_text != nullptr) {
        delete[] m_text;
        m_text = nullptr;
    }
    blSceneObject* objects[4] = {m_pRadioBubble, m_pBubble, m_pBubbleAlt, m_pNextPage};
    (void)objects;
    if (m_pRadioBubble != nullptr) {
        blSingleton<blObjectManager>::Instance()->PrepareToDelete(m_pRadioBubble);
        m_pRadioBubble = nullptr;
    }
    if (m_pBubble != nullptr) {
        blSingleton<blObjectManager>::Instance()->PrepareToDelete(m_pBubble);
        m_pBubble = nullptr;
    }
    if (m_pBubbleAlt != nullptr) {
        blSingleton<blObjectManager>::Instance()->PrepareToDelete(m_pBubbleAlt);
        m_pBubbleAlt = nullptr;
    }
    if (m_pNextPage != nullptr) {
        blSingleton<blObjectManager>::Instance()->PrepareToDelete(m_pNextPage);
        m_pNextPage = nullptr;
    }
    for (int i = 4; i >= 0; i--) {
        if (m_ownedPlates[i] != nullptr) {
            blSingleton<blObjectManager>::Instance()->PrepareToDelete(m_ownedPlates[i]);
            m_ownedPlates[i] = nullptr;
        }
    }
}

// 0015e00c
void ChatHud::Init()
{
    char name[0x80];
    CWrappedButtonElement* button;
    // the option plates, last first.
    for (int i = 4; i >= 0; i--) {
        blSceneObject* plate = blSceneObject::CreateAsBl2D("chat_bar.bl2d", kZAMF_DefaultMaterial, 0,
            GetHudSceneBatchLoaderForDevice());
        m_ownedPlates[i] = plate;
        plate->ForceToMainRenderer();
        BlStrPrintf(__FILE__, __LINE__, name, sizeof(name), "chat_hud_option_plate%u", i + 1);
        plate->SetUniqueID(BlHash(name));
        plate->SetAnimState((blSceneObject::EBl2DAnim_State)1, BlHash("chat"), 0);
        plate->ColourBl2DSprite(BlHash("button_normal"), 0xffab5291);
        plate->ColourBl2DSprite(BlHash("button_down"), 0xffab5291);
        plate->HideBl2DSprite(s_attackIconMarker);
        plate->SetTouchable(1);
        BlStrPrintf(__FILE__, __LINE__, name, sizeof(name), "chat_option%u", i + 1);
        button = blSingleton<blHudElementFactory>::Instance()->NewWrappedButtonElement(name, plate,
            BlHash("button_down"), BlHash("button_normal"), 1, 0, s_buttonTapSound);
        button->AttachButtonCallback(this, &ChatHud::OnButtonTouch, nullptr);
        AddElement(button);
        BlStrPrintf(__FILE__, __LINE__, name, sizeof(name), "chat_hud_button_text%u", i + 1);
        blSceneObject* text = blSceneObject::CreateAsFont(BlHash(name), "", GetDefaultFontForDevice(),
            kZAMF_DefaultFontMaterial, 0x80, static_cast<blTextAlign>(2), 1, __FILE__, __LINE__);
        text->SetColour(0xffffffff, 0xffffffff);
        text->SetTouchable(0);
        BlStrPrintf(__FILE__, __LINE__, name, sizeof(name), "chat_hud_button_elem%u", i + 1);
        CObservingHudElement<char*>* textElement =
            blSingleton<blHudElementFactory>::Instance()->NewCharTextElement(name, text);
        AddElement(textElement, button);
        textElement->SetMarkerPosition(BlHash("textmarker_task"));
        textElement->SetObservedData(&m_optionTexts[i]);
        BlStrPrintf(__FILE__, __LINE__, name, sizeof(name), "chat_hud_button_cost%u", i + 1);
        blSceneObject* cost = blSceneObject::CreateAsFont(BlHash(name), "", GetDefaultFontForDevice(),
            kZAMF_DefaultFontMaterial, 0x80, static_cast<blTextAlign>(2), 1, __FILE__, __LINE__);
        cost->SetColour(0xff946c4f, 0xffffffff);
        cost->SetTouchable(0);
        CObservingHudElement<char*>* costElement =
            blSingleton<blHudElementFactory>::Instance()->NewCharTextElement(name, cost);
        AddElement(costElement, button);
        costElement->SetObservedData(&m_optionCosts[i]);
        costElement->SetMarkerPosition(BlHash("textmarker_cost"));
        m_plates[i] = plate;
    }
    m_pRadioBubble = blSceneObject::CreateAsNinePatch(BlHash("convbubble_topleft"), BlHash("convbubble_top"),
        BlHash("convbubble_topright"), BlHash("convbubble_left"), BlHash("convbubble_middle"),
        BlHash("convbubble_right"), BlHash("convbubble_bottomleft"), BlHash("convbubble_bottom"),
        BlHash("convbubble_pointer_phone"),
        GetAtlasForDevice(kZAMF_UIAtlasName), kZAMF_UIMaterial);
    m_pRadioBubble->SetUniqueID(BlHash("radio_bubble"));
    m_pRadioBubble->SetWidth(94.0f);
    m_pRadioBubble->SetHeight(103.0f);
    m_pRadioBubble->SetPosition(80.0f, -140.0f);
    m_pRadioBubble->ForceToMainRenderer();
    button = blSingleton<blHudElementFactory>::Instance()->NewWrappedButtonElement("radio_bubble_elem", m_pRadioBubble,
        0xffffffff, 0xffffffff, 0, 1, 0);
    button->AttachButtonCallback(this, &ChatHud::OnNextPageTouch, nullptr);
    AddElement(button);
    m_pRadioBubble->SetRenderDepth((blSceneObject::ERenderDepth_Level)2);
    m_pRadioBubble->SetVisible(0);
    m_pBubble = blSceneObject::CreateAsNinePatch(BlHash("convbubble_topleft"), BlHash("convbubble_top"),
        BlHash("convbubble_topright"), BlHash("convbubble_left"), BlHash("convbubble_middle"),
        BlHash("convbubble_right"), BlHash("convbubble_pointer_bottomleft"), BlHash("convbubble_bottom"),
        BlHash("convbubble_bottomright"),
        GetAtlasForDevice(kZAMF_UIAtlasName), kZAMF_UIMaterial);
    m_pBubble->SetUniqueID(BlHash("chat_bubble"));
    m_pBubble->SetWidth(94.0f);
    m_pBubble->SetHeight(103.0f);
    m_pBubble->SetPosition(80.0f, -140.0f);
    m_pBubble->ForceToMainRenderer();
    button = blSingleton<blHudElementFactory>::Instance()->NewWrappedButtonElement("chat_bubble_elem", m_pBubble,
        0xffffffff, 0xffffffff, 0, 1, 0);
    button->AttachButtonCallback(this, &ChatHud::OnNextPageTouch, nullptr);
    AddElement(button);
    m_pBubble->SetRenderDepth((blSceneObject::ERenderDepth_Level)2);
    m_pBubble->SetVisible(0);
    m_pBubbleAlt = blSceneObject::CreateAsNinePatch(BlHash("convbubble_topleft"), BlHash("convbubble_top"),
        BlHash("convbubble_topright"), BlHash("convbubble_left"), BlHash("convbubble_middle"),
        BlHash("convbubble_right"), BlHash("convbubble_bottomleft"), BlHash("convbubble_bottom"),
        BlHash("convbubble_pointer_bottom"),
        GetAtlasForDevice(kZAMF_UIAtlasName), kZAMF_UIMaterial);
    m_pBubbleAlt->SetUniqueID(BlHash("chat_bubble_alt"));
    m_pBubbleAlt->SetWidth(94.0f);
    m_pBubbleAlt->SetHeight(103.0f);
    m_pBubbleAlt->SetPosition(80.0f, -140.0f);
    m_pBubbleAlt->ForceToMainRenderer();
    button = blSingleton<blHudElementFactory>::Instance()->NewWrappedButtonElement("chat_bubble_elem_alt", m_pBubbleAlt,
        0xffffffff, 0xffffffff, 0, 1, 0);
    button->AttachButtonCallback(this, &ChatHud::OnNextPageTouch, nullptr);
    AddElement(button);
    m_pBubbleAlt->SetRenderDepth((blSceneObject::ERenderDepth_Level)2);
    m_pBubbleAlt->SetVisible(0);
    m_pNameBar = blSceneObject::CreateAsThreePatch(BlHash("bar_name_left"), BlHash("bar_name_mid"),
        BlHash("bar_name_right"), GetAtlasForDevice(kZAMF_UIAtlasName), kZAMF_UIMaterial);
    m_pNameBar->SetPosition(80.0f - 35.0f, -140.0f);
    m_pNameBar->FlipY();
    CHudElement* nameBar = blSingleton<blHudElementFactory>::Instance()->NewHUDElement("name_bar_elem", m_pNameBar);
    AddElement(nameBar);
    nameBar->Hide();
    m_pNameBar->ForceToMainRenderer();
    m_pNameBar->SetRenderDepth((blSceneObject::ERenderDepth_Level)2);
    m_pNameBar->SetPosition(0.0f, -28.0f);
    m_pNameBar->SetAlpha(0.0f);
    m_pNameBar->SetTouchable(0);
    m_pNameBar->SetColour(BlColour_FromHexString("554499"), 0xffffffff);
    m_pNameBar->SetWidth(260.0f);
    if (BlGetDeviceType() == 7)
        m_pNameBar->SetScale(1.0f, 2.0f);
    m_pNameText = blSceneObject::CreateAsFont(BlHash("name_text"), "", GetTitleFontForDevice(),
        kZAMF_DefaultFontMaterial, 0x100, static_cast<blTextAlign>(0), 1, __FILE__, __LINE__);
    CObservingHudElement<char*>* nameElement =
        blSingleton<blHudElementFactory>::Instance()->NewCharTextElement("name_text_elem", m_pNameText);
    AddElement(nameElement);
    nameElement->SetObservedData(&m_name);
    m_pNameText->SetColour(0xffffffff, 0xffffffff);
    m_pNameText->SetWidth(200.0f);
    m_pNameText->SetTouchable(0);
    m_pNameText->SetPosition(0.0f, 0.0f);
    m_pNameText->SetAlpha(0.0f);
    m_pNameText->ForceToMainRenderer();
    m_pNameText->SetRenderDepth((blSceneObject::ERenderDepth_Level)2);
    m_pNextPage = blSceneObject::CreateAsSprite(BlHash("next_page_task_btn"), kZAMF_UIMaterial,
        GetAtlasForDevice(kZAMF_UIAtlasName));
    m_pNextPage->SetPosition(0.0f, 0.0f);
    button = blSingleton<blHudElementFactory>::Instance()->NewWrappedButtonElement("chat_nextpage_elem", m_pNextPage,
        BlColour_FromHexString("554499"), BlColour_FromHexString("554499"), 0, 1, 0);
    button->AttachButtonCallback(this, &ChatHud::OnNextPageTouch, nullptr);
    AddElement(button);
    button->Hide();
    m_pNextPage->ForceToMainRenderer();
    m_pNextPage->SetRenderDepth((blSceneObject::ERenderDepth_Level)2);
    m_pText = blSceneObject::CreateAsFont(BlHash("chat_text"), "", GetDefaultFontForDevice(),
        kZAMF_DefaultFontMaterial, 0x100, static_cast<blTextAlign>(0), 0, __FILE__, __LINE__);
    CObservingHudElement<char*>* textElement =
        blSingleton<blHudElementFactory>::Instance()->NewCharTextElement("chat_text_elem", m_pText);
    AddElement(textElement);
    textElement->SetObservedData(&m_text);
    m_pText->SetColour(0xff000000, 0xffffffff);
    m_pText->SetWidth(430.0f);
    m_pText->SetTouchable(0);
    m_pText->SetPosition(0.0f, 0.0f);
    m_pText->SetAlpha(0.0f);
    m_pText->ForceToMainRenderer();
    m_pText->SetRenderDepth((blSceneObject::ERenderDepth_Level)2);
    m_fading = 0;
    m_rolling = 0;
    m_optionCount = 0;
}


// the plate size for a text height (clamped to 140..235), scaled by the zoom, and where the plate, text and name
// go for it.
static void L_PlateLayout(f32 height, int direction, blVec2& dims, blVec2& centre, blVec2& name)
{
    const f32 zoom = 1.25f;
    if (height < 140.0f)
        height = 140.0f;
    if (height > 235.0f)
        height = 235.0f;
    dims.x = zoom * 396.0f;
    dims.y = height * zoom;
    centre.x = (f32)((f64)direction * ((f64)(dims.x - 94.0f) * 0.5));
    centre.y = (dims.y - 103.0f) * 0.5f;
    name = centre;
    name.y = name.y + (dims.y / 2.0f - 28.0f);
    name.x = name.x - 4.0f;
}

// 0015ee28
void ChatHud::UpdatePosition()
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

// 0015f0c8
void ChatHud::Clear()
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
    m_unknown148 = 0;
}

// 0015f148
void ChatHud::SetTarget(blSceneObject* target, blSceneObject* bubble, int facing, int radio)
{
    if (target == nullptr && m_pTarget == nullptr)
        return;
    // put the plain chat bubble back in the working slot.
    if (m_pBubble->GetUniqueID() == BlHash("radio_bubble"))
        std::swap(m_pBubble, m_pRadioBubble);
    else if (m_pBubble->GetUniqueID() == BlHash("chat_bubble_alt"))
        std::swap(m_pBubble, m_pBubbleAlt);
    m_pBubble->SetWidth(94.0f);
    m_pBubble->SetHeight(103.0f);
    m_pText->SetAlpha(0.0f);
    m_pNameBar->SetAlpha(0.0f);
    m_pNameText->SetAlpha(0.0f);
    m_pNextPage->SetVisible(0);
    m_pTargetBubble = bubble;
    m_radio = radio;
    m_pTarget = target;
    m_pRadioBubble->SetVisible(0);
    m_pBubble->SetVisible(0);
    m_pBubbleAlt->SetVisible(0);
    m_pText->SetText("", 0x20, __FILE__, __LINE__);
    m_pText->SetVisible(1);
    m_direction = facing != 0 ? 1 : -1;
    blSceneObject* player = blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetSceneObject();
    if (m_pTarget->IsParent(player) != 0)
        m_direction = blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetSceneObject()->IsFlippedX();
    m_pTarget->GetNode()->AddChild(m_pParent);
    m_pParent->SetVisible(1);
    if (radio != 0) {
        std::swap(m_pBubble, m_pRadioBubble);
    } else {
        bool alt;
        if (facing != 0 && m_pBubble->GetUniqueID() == BlHash("chat_bubble_alt"))
            alt = true;
        else if (facing == 0 && m_pBubble->GetUniqueID() == BlHash("chat_bubble"))
            alt = true;
        else
            alt = false;
        if (alt) {
            std::swap(m_pBubble, m_pBubbleAlt);
            m_pBubbleAlt->SetVisible(0);
        }
    }
    if (m_pTarget->IsParent(blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetSceneObject()) == 0) {
        if (facing == 0 && !m_pParent->IsFlippedX())
            m_pParent->FlipX();
        else if (facing != 0 && m_pParent->IsFlippedX())
            m_pParent->FlipX();
    } else {
        // the player: face the way the player faces.
        if (blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetSceneObject()->IsFlippedX() &&
            !m_pParent->IsFlippedX())
            m_pParent->FlipX();
        if (!blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetSceneObject()->IsFlippedX() &&
            m_pParent->IsFlippedX())
            m_pParent->FlipX();
        m_direction = blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetSceneObject()->IsFlippedX() ? 1 : -1;
    }
    if (m_radio == 0) {
        const char* name = L_GetItemTypeName((blLevelObject*)m_pTarget->GetLevelObject());
        BlStrCpy(m_name, blSingleton<blStringManager>::Instance()->GetLocalizedString(name, 0x81), 0x80);
    } else {
        if (!m_pParent->IsFlippedX())
            m_pParent->FlipX();
        m_pParent->SetPosition(60.0f, -200.0f);
        const char* caller = blSingleton<zfChatController>::Instance()->GetCallerId();
        BlStrCpy(m_name, blSingleton<blStringManager>::Instance()->GetLocalizedString(caller, 0x81), 0x80);
    }
}

// 0015f5f4
void ChatHud::SetOptions(u32 count, blGuardedArray<const char*, 5>& texts, blGuardedArray<blQuestReqs, 5>& costs,
    blGuardedArray<blQuestOutcome, 5>& outcomes)
{
    char name[0x80];
    char cost[0x80];
    char line[0x80];
    if (m_radio != 0) {
        blSingleton<blTweener>::Instance()
            ->AddTween(m_pParent, 0xfa, (blTweener::ETweenProgress_Style)0)
            ->TweenY(-150.0f - (f32)count * 50.0f);
    }
    if (count == 0) {
        blSingleton<zfChatController>::Instance()->OnChatEnd(nullptr);
        return;
    }
    LocationManager* locations = blSingleton<LocationManager>::Instance();
    for (u32 i = 0; i < count; i++) {
        BlStrPrintf(__FILE__, __LINE__, name, sizeof(name), "chat_option%u", i + 1);
        CHudElement* element = GetElement(BlHash(name));
        BlStrCpy(m_optionTexts[i], texts[i], 0x80);
        BlStrPrintf(__FILE__, __LINE__, cost, sizeof(cost), "");
        blQuestReqs& reqs = costs[i];
        BlMemCpy(&m_outcomes[i], &outcomes[i], sizeof(blQuestOutcome));
        for (u32 j = 0; j < reqs.count; j++) {
            const blQuestReq* req = &reqs.reqs[j];
            if (req->min == 0)
                continue;
            u32 amount = req->min;
            if (req->var == BlHash("energy")) {
                AddRichTextIcon(cost, sizeof(cost), kZAMF_FontIcon_EnergyCurrency, 0);
            } else if (req->var == BlHash("gold")) {
                AddRichTextIcon(cost, sizeof(cost), kZAMF_FontIcon_Gold, 0);
            } else if (req->var == BlHash("cash")) {
                AddRichTextIcon(cost, sizeof(cost), kZAMF_FontIcon_Cash, 0);
            } else if (req->var == BlHash("item")) {
                // an item cost holds the loot id in min and the count in max.
                u32 metatype = locations->GetLootMetatype(req->min);
                u32 icon = 0;
                if (metatype == kMetatype_Equipment)
                    icon = locations->GetEquipmentInfo(req->min).values[0];
                else if (metatype == kMetatype_Item)
                    icon = locations->GetItemInfo(req->min).values[0];
                else if (metatype == kMetatype_Weapon)
                    icon = locations->GetWeaponInfo(req->min).values[0];
                AddRichTextIcon(cost, sizeof(cost), icon, 0);
                amount = req->max;
            }
            BlStrPrintf(__FILE__, __LINE__, line, sizeof(line), "%s %u", cost, amount);
            BlStrCpy(cost, line, sizeof(cost));
        }
        BlStrCpy(m_optionCosts[i], cost, 0x80);
        element->SetPosition(m_pBubble->GetPosition());
    }
    m_optionCount = count;
}

// 0015fa30
void ChatHud::SetText(const char* text)
{
    m_pText->SetText(text, 0x204, __FILE__, __LINE__);
    BlStrCpy(m_text, m_pText->GetText(), 0x204);
    f32 height = blSingleton<blRenderManager>::Instance()->GetTextHeight(m_pText, (blTextAlign)0) + 87.0f;
    blVec2 dims;
    blVec2 centre;
    blVec2 name;
    m_pText->SetVisible(0);
    m_pText->SetAlpha(0.0f);
    L_PlateLayout(height, m_direction, dims, centre, name);
    blSingleton<blTweener>::Instance()
        ->AddTween(m_pBubble, 0xfa, (blTweener::ETweenProgress_Style)4)
        ->TweenDimensions(dims)
        ->TweenX(centre.x)
        ->TweenY(centre.y);
    blSingleton<blTweener>::Instance()
        ->AddTween(m_pText, 0xfa, (blTweener::ETweenProgress_Style)4)
        ->TweenX(centre.x)
        ->TweenY(centre.y);
    blSingleton<blTweener>::Instance()
        ->AddTween(m_pNameBar, 0xfa, (blTweener::ETweenProgress_Style)4)
        ->TweenX(name.x)
        ->TweenY(name.y);
    blSingleton<blTweener>::Instance()
        ->AddTween(m_pNameText, 0xfa, (blTweener::ETweenProgress_Style)4)
        ->TweenX(name.x)
        ->TweenY(name.y);
}

// 0015fd30
void ChatHud::OnFlashNextPageIcon(blEvent* event)
{
    m_pNextPage->SetAlpha(1.0f);
    blSingleton<blTweener>::Instance()
        ->AddTween(m_pNextPage, 600, (blTweener::ETweenProgress_Style)0)
        ->TweenAlpha(0.0f)
        ->SetEffect((blTweener::ETweenEffect_Type)1)
        ->WithCallback(this, &ChatHud::OnFlashNextPageIcon, nullptr);
}

// 0015fdb8
void ChatHud::OnNextPageTouch(blEvent* event)
{
    if (m_fading == 0 && m_rolling == 0) {
        blSingleton<zfChatController>::Instance()->PrepNextPage();
        FadeOut();
    }
}

// 0015fdec
void ChatHud::OnButtonTouch(blEvent* event)
{
    char text[0x80];
    blSceneObject* touched = static_cast<blSceneObject*>(static_cast<blCustomButtonEvent*>(event)->m_pObject);
    if (touched == nullptr || m_rolling != 0)
        return;
    for (u32 i = 0; i < 4; i++) {
        BlStrPrintf(__FILE__, __LINE__, text, sizeof(text), "chat_option%u", i + 1);
        if (touched != GetElement(BlHash(text))->GetScene())
            continue;
        blSingleton<zfChatController>::Instance()->SetChatOption(i);
        RollIn();
        FadeOut();
        ZFQuests* quests = blSingleton<EpisodeManager>::Instance()->GetQuestManager();
        quests->Reward(m_outcomes[i].numRewards, m_outcomes[i].rewards, touched->GetWorldPos(1).x);
    }
}

// 0015ff2c
void ChatHud::HideOptions()
{
    char text[0x80];
    for (u32 i = 0; i < 5; i++) {
        BlStrPrintf(__FILE__, __LINE__, text, sizeof(text), "chat_option%u", i + 1);
        GetElement(BlHash(text))->Hide();
    }
}

// 0015ffc4
void ChatHud::HideBubbles()
{
    m_pBubble->SetVisible(0);
    m_pRadioBubble->SetVisible(0);
    m_pBubbleAlt->SetVisible(0);
    if (m_pTargetBubble != nullptr)
        m_pTargetBubble->SetVisible(0);
}

// 00160008
void ChatHud::OpenPlate(const char* text)
{
    if (m_pTarget == nullptr)
        return;
    if (m_pTargetBubble != nullptr && m_pTargetBubble != m_pBubble) {
        GetParentObj()->SetPosition(m_pTargetBubble->blGameObject::GetPosition());
        m_pBubble->SetPosition(0.0f, 0.0f);
    }
    f32 zoom = 1.25f;
    if (m_radio != 0)
        zoom = 1.0f;
    static_cast<blSceneObject*>(GetParentObj())->SetScale(1.0f / zoom, 1.0f / zoom);
    m_pText->SetTouchable(0);
    m_pBubble->SetWidth(94.0f);
    m_pBubble->SetHeight(103.0f);
    m_pText->SetAlpha(0.0f);
    m_pNameBar->SetAlpha(0.0f);
    m_pNameText->SetAlpha(0.0f);
    m_rolling = 0;
    m_pBubble->SetVisible(1);
    m_pText->SetText(text, 0x204, __FILE__, __LINE__);
    BlStrCpy(m_text, m_pText->GetText(), 0x204);
    f32 height = blSingleton<blRenderManager>::Instance()->GetTextHeight(m_pText, kBlTextAlignCenter);
    m_pNextPage->SetVisible(0);
    height = height + 80.0f;
    blVec2 dims;
    blVec2 centre;
    blVec2 name;
    L_PlateLayout(height, m_direction, dims, centre, name);
    m_pNameBar->SetWidth(dims.x - 57.0f);
    m_pNameText->SetWidth(dims.x - 87.0f);
    blSingleton<blTweener>::Instance()
        ->AddTween(m_pBubble, 0x15e, (blTweener::ETweenProgress_Style)4)
        ->WithCallback(this, &ChatHud::OnOpenPlate, nullptr)
        ->TweenDimensions(dims)
        ->TweenX(centre.x)
        ->TweenY(centre.y);
    blSingleton<blTweener>::Instance()
        ->AddTween(m_pText, 0x15e, (blTweener::ETweenProgress_Style)4)
        ->TweenX(centre.x)
        ->TweenY(centre.y);
    blSingleton<blTweener>::Instance()
        ->AddTween(m_pNameBar, 0x15e, (blTweener::ETweenProgress_Style)4)
        ->TweenX(name.x)
        ->TweenY(name.y);
    blSingleton<blTweener>::Instance()
        ->AddTween(m_pNameText, 0x15e, (blTweener::ETweenProgress_Style)4)
        ->TweenX(name.x)
        ->TweenY(name.y);
    GetElement(BlHash("chat_nextpage_elem"))->Hide();
    blVec2 next;
    next.y = 15.0f;
    if (m_direction == 1)
        next.x = 400.0f;
    else
        next.x = -5.0f;
    if (m_radio != 0)
        next.x = -10.0f;
    m_pNextPage->SetPosition(next);
}

// 00160510
void ChatHud::ClosePlate()
{
    blVec2 closed = {94.0f, 103.0f};
    m_pNameBar->SetAlpha(0.0f);
    m_pNameText->SetAlpha(0.0f);
    blSingleton<blTweener>::Instance()
        ->AddTween(m_pBubble, 0x15e, (blTweener::ETweenProgress_Style)4)
        ->WithCallback(this, &ChatHud::OnClosePlate, nullptr)
        ->TweenDimensions(closed)
        ->TweenX(0.0f)
        ->TweenY(0.0f);
    GetElement(BlHash("chat_nextpage_elem"))->Hide();
    m_pText->SetVisible(0);
    HideOptions();
}

// 00160604
void ChatHud::CustomRollOutCallback(blEvent* event)
{
    f32 progress = static_cast<blTweenEvent*>(event)->m_progress;
    blSceneObject* sender = static_cast<blSceneObject*>(event->m_pSender);
    for (u32 i = 0; i < m_optionCount; i++) {
        if (m_plates[i] != sender)
            continue;
        sender->SetVisible(1);
        f32 x = BlSin((f32)(i + 1) * 0.628318548f * progress + 0.628318548f) * 100.0f;
        f32 y = (((f32)i + 1.0f) * -65.0f - 10.0f) * progress;
        x = x * (f32)m_direction;
        x = x + (m_direction == 1 ? -140.0f : -0.0f);
        x = x + m_pBubble->blGameObject::GetPosition().x;
        y = y + (m_rollY - 20.0f);
        sender->SetX(x);
        sender->SetY(y);
    }
}

// 00160790
void ChatHud::CustomRollInCallback(blEvent* event)
{
    f32 progress = static_cast<blTweenEvent*>(event)->m_progress;
    blSceneObject* sender = static_cast<blSceneObject*>(event->m_pSender);
    for (u32 i = 0; i < m_optionCount; i++) {
        if (m_plates[i] != sender)
            continue;
        f32 x = BlSin((1.0f - progress) * ((f32)(i + 1) * 0.628318548f) + 0.628318548f) * 100.0f;
        f32 y = (1.0f - progress) * (((f32)i + 1.0f) * -65.0f - 10.0f);
        x = x * (f32)m_direction;
        x = x + (m_direction == 1 ? -140.0f : -0.0f);
        x = x + m_pBubble->blGameObject::GetPosition().x;
        y = y + (m_rollY - 20.0f);
        sender->SetX(x);
        sender->SetY(y);
    }
}

// 0016092c
void ChatHud::RollOut()
{
    if (m_rolling != 0)
        return;
    if (m_optionCount == 0) {
        OnRollOut(nullptr);
        return;
    }
    m_rolling = 1;
    blVec2 unused = {0.0f, 0.0f};
    u32 i;
    for (i = 0; i < m_optionCount - 1; i++) {
        blSingleton<blTweener>::Instance()
            ->AddTween(m_plates[i], 500, (blTweener::ETweenProgress_Style)4)
            ->TweenCustom(this, &ChatHud::CustomRollOutCallback, unused, unused, nullptr);
    }
    blSingleton<blTweener>::Instance()
        ->AddTween(m_plates[i], 500, (blTweener::ETweenProgress_Style)4)
        ->TweenCustom(this, &ChatHud::CustomRollOutCallback, unused, unused, nullptr)
        ->WithCallback(this, &ChatHud::OnRollOut, nullptr);
    m_rollY = 50.0f;
}

// 00160aa4
void ChatHud::RollIn()
{
    if (m_rolling != 0)
        return;
    m_rolling = 1;
    blVec2 unused = {0.0f, 0.0f};
    u32 i;
    for (i = 0; i < m_optionCount - 1; i++) {
        blSingleton<blTweener>::Instance()
            ->AddTween(m_plates[i], 500, (blTweener::ETweenProgress_Style)4)
            ->TweenCustom(this, &ChatHud::CustomRollInCallback, unused, unused, nullptr);
    }
    blSingleton<blTweener>::Instance()
        ->AddTween(m_plates[i], 500, (blTweener::ETweenProgress_Style)4)
        ->TweenCustom(this, &ChatHud::CustomRollInCallback, unused, unused, nullptr)
        ->WithCallback(this, &ChatHud::OnRollIn, nullptr);
}

// 00160bf8
void ChatHud::FadeOut()
{
    m_pText->SetVisible(1);
    m_fading = 1;
    blSingleton<blTweener>::Instance()
        ->AddTween(m_pText, 0xa6, (blTweener::ETweenProgress_Style)0)
        ->WithCallback(this, &ChatHud::OnFadeOut, nullptr)
        ->TweenAlpha(0.0f);
}

// 00160c70
void ChatHud::FadeIn()
{
    m_pText->SetVisible(1);
    m_fading = 1;
    blSingleton<blTweener>::Instance()
        ->AddTween(m_pText, 0xfa, (blTweener::ETweenProgress_Style)0)
        ->WithCallback(this, &ChatHud::OnFadeIn, nullptr)
        ->TweenAlpha(1.0f);
}

// 00160ce8
void ChatHud::OnFadeOut(blEvent* event)
{
    m_fading = 0;
    zfChatController* chat = blSingleton<zfChatController>::Instance();
    chat->OnTextFadedOut(nullptr);
}

// 00160d0c
void ChatHud::OnFadeIn(blEvent* event)
{
    m_fading = 0;
    blSingleton<zfChatController>::Instance()->OnTextFadedIn(nullptr);
}

// 00160d30
void ChatHud::OnOpenPlate(blEvent* event)
{
    blSingleton<blTweener>::Instance()->AddTween(m_pNameBar, 0xfa, (blTweener::ETweenProgress_Style)0)->TweenAlpha(1.0f);
    blSingleton<blTweener>::Instance()->AddTween(m_pNameText, 0xfa, (blTweener::ETweenProgress_Style)0)->TweenAlpha(1.0f);
    blSingleton<zfChatController>::Instance()->OnBubbleOpened(nullptr);
}

// 00160da0
void ChatHud::OnClosePlate(blEvent* event)
{
    blSingleton<zfChatController>::Instance()->OnChatEnd(nullptr);
    m_pTargetBubble = nullptr;
}

// 00160dc4
void ChatHud::OnRollOut(blEvent* event)
{
    m_rolling = 0;
}

// 00160dd4
void ChatHud::OnRollIn(blEvent* event)
{
    m_rolling = 0;
    HideOptions();
    blSingleton<zfChatController>::Instance()->OnChatSelected(nullptr);
}

// 00160e00: does nothing.
void ChatHud::SetNub(int)
{
}

// 002de8bc
void ChatHud::DisableNextPage()
{
    static_cast<CWrappedButtonElement*>(GetElement(BlHash("chat_bubble_elem")))->Disable(0);
    static_cast<CWrappedButtonElement*>(GetElement(BlHash("chat_bubble_elem_alt")))->Disable(0);
    static_cast<CWrappedButtonElement*>(GetElement(BlHash("radio_bubble_elem")))->Disable(0);
    static_cast<CWrappedButtonElement*>(GetElement(BlHash("chat_nextpage_elem")))->Disable(1);
    m_pBubble->SetTouchable(0);
    m_pBubbleAlt->SetVisible(0);
    m_pRadioBubble->SetVisible(0);
    blSingleton<blTweener>::Instance()->RemoveTween(m_pNextPage);
}

// 002de990
void ChatHud::EnableNextPage()
{
    static_cast<CWrappedButtonElement*>(GetElement(BlHash("chat_bubble_elem")))->Enable();
    static_cast<CWrappedButtonElement*>(GetElement(BlHash("chat_bubble_elem_alt")))->Enable();
    static_cast<CWrappedButtonElement*>(GetElement(BlHash("radio_bubble_elem")))->Enable();
    static_cast<CWrappedButtonElement*>(GetElement(BlHash("chat_nextpage_elem")))->Enable();
    m_pBubbleAlt->SetVisible(0);
    m_pRadioBubble->SetVisible(0);
    m_pBubble->SetTouchable(1);
    OnFlashNextPageIcon(nullptr);
}
