// the enemy hud: the enemy plate, the combat options, the belt and the quick time button.
#include "enemy_hud.h"

#include "Decomp.h"
#include "bl_commandbuffer.h"
#include "bl_func.h"
#include "bl_graphics.h"
#include "bl_web.h"
#include "bloo/bl_networkmanager.h"
#include "character_base.h"
#include "customization_manager.h"
#include "decorator_enemy.h"
#include "decorator_player.h"
#include "episode_manager.h"
#include "global.h"
#include "hud_element_types.h"
#include "inventory.h"
#include "item_components.h"
#include "location_manager.h"
#include "object_factory.h"
#include "state_iap_new.h"
#include "zamf_utilities.h"
#include "zf_combatcontroller.h"
#include "bloo/bl_app.h"
#include "bloo/bl_effectmanager.h"
#include "bloo/bl_eventmanager.h"
#include "bloo/bl_levelobject.h"
#include "bloo/bl_objectmanager.h"
#include "bloo/bl_popup.h"
#include "bloo/bl_rendermanager.h"
#include "bloo/bl_scenenode.h"
#include "bloo/bl_sceneobject.h"
#include "bloo/bl_sceneobjectmanager.h"
#include "bloo/bl_soundmanager.h"
#include "bloo/bl_stringmanager.h"
#include "bloo/bl_tweener.h"

// 003fe878: the label every combat option starts with.
static const char* s_dummyLabel = "Dummy";

// recycles a clone's level object, or deletes the scene object when it has none.
static void L_RecycleClone(blSceneObject*& object, bool clearLocked)
{
    if (object != nullptr && object->GetLevelObject() != nullptr) {
        blLevelObject* level = static_cast<blLevelObject*>(object->GetLevelObject());
        if (clearLocked)
            level->ClearLocked();
        static_cast<blLevelObject*>(object->GetLevelObject())->Recycle();
        object = nullptr;
    } else if (object != nullptr) {
        blSingleton<blObjectManager>::Instance()->PrepareToDelete(object);
        object = nullptr;
    }
}

// 0019f154
EnemyHud::EnemyHud()
{
    m_pEnemy = nullptr;
    m_unknown20 = 0;
    m_unknown24 = 0;
    m_pWeakIcon1 = nullptr;
    m_pWeakIcon2 = nullptr;
    m_beltCount = 0;
    SetID(kZAMF_EnemyHud);
    blSceneObject* node = blSingleton<blSceneObjectManager>::Instance()->CreateSceneObject(BlHash("enemy_hud_node"));
    node->SetRenderDepth(blSceneObject::kRenderDepthInherit);
    node->FlipY();
    SetParent(node);
    for (u32 i = 0; i < 5; i++) {
        m_labels[i] = new char[0x80];
        m_values[i] = new char[0x80];
        m_unknownD4[i] = new char[0x20];
        m_unknownD4[i][0] = '\0'; // port: unset in the original
        BlStrCpy(m_labels[i], s_dummyLabel, 0x80);
        BlStrCpy(m_values[i], "1", 0x80);
    }
    m_unknown110 = new char[0x80];
    // port: unset in the original (fresh android memory is zero); the quick time text prints it each frame.
    m_unknown110[0] = '\0';
    for (u32 i = 0; i < 5; i++)
        m_effects[i] = nullptr;
    m_pOptions = nullptr;
    m_unknown5C = nullptr;
    for (u32 i = 0; i < 4; i++)
        m_clones[i] = nullptr;
    m_pBubbleClone = nullptr;
    m_pBubbleObject = nullptr;
    m_beltOpen = 0;
    m_unknown54 = 0;
    m_luckyQTE = 0;
}

// 0019f350 (deleting destructor 0019f690)
EnemyHud::~EnemyHud()
{
    UnloadEfx();
    L_RecycleClone(m_clones[0], true);
    L_RecycleClone(m_clones[1], true);
    L_RecycleClone(m_clones[2], false);
    L_RecycleClone(m_clones[3], false);
    if (m_pOptions != nullptr) {
        blSingleton<blObjectManager>::Instance()->PrepareToDelete(m_pOptions);
        m_pOptions = nullptr;
    }
    if (m_pParent != nullptr) {
        blSingleton<blObjectManager>::Instance()->PrepareToDelete(m_pParent);
        m_pParent = nullptr;
    }
    for (u32 i = 0; i < 5; i++) {
        if (m_labels[i] != nullptr) {
            delete[] m_labels[i];
            m_labels[i] = nullptr;
        }
        if (m_values[i] != nullptr) {
            delete[] m_values[i];
            m_values[i] = nullptr;
        }
    }
    if (m_unknown110 != nullptr) {
        delete[] m_unknown110;
        m_unknown110 = nullptr;
    }
    if (m_pBubble != nullptr) {
        blSingleton<blObjectManager>::Instance()->PrepareToDelete(m_pBubble);
        m_pBubble = nullptr;
    }
    for (int i = 4; i >= 0; i--) {
        if (m_unknownFC[i] != nullptr) {
            blSingleton<blObjectManager>::Instance()->PrepareToDelete(m_unknownFC[i]);
            m_unknownFC[i] = nullptr;
        }
    }
}

// 0019f904
void EnemyHud::ClearEnemy(DEnemy* enemy)
{
    if (enemy != nullptr && m_pEnemy != enemy)
        return;
    blRect bounds = m_pPlate->GetSpriteBounds(BlHash("enemy_health_crop_marker"), GetHudSceneBatchLoaderForDevice());
    static_cast<CProgressBarHudElement<int>*>(GetElement(BlHash("enemy_hud_health_bar")))
        ->SetUpProgress(static_cast<bloo::CProgressBarHudElement::EProgress_Style>(0), bounds, nullptr, 0);
    static_cast<CObservingHudElement<char*>*>(GetElement(BlHash("enemy_hud_desc_text")))->SetObservedData(nullptr);
    static_cast<CObservingHudElement<int>*>(GetElement(BlHash("enemy_hud_lvl_text")))->SetObservedData(nullptr);
    static_cast<CObservingHudElement<int>*>(GetElement(BlHash("enemy_hud_current_health_text")))
        ->SetObservedData(nullptr);
    m_pEnemy = nullptr;
}

// 0019fa0c
void EnemyHud::Clear()
{
    HideBubble();
    if (m_rolling != 0) {
        for (u32 i = 0; i < m_beltCount; i++)
            blSingleton<blTweener>::Instance()->RemoveTween(m_belt[i]);
    }
    if (m_pParent->GetNode()->GetParentNode() != nullptr) {
        m_pParent->GetNode()->GetParentNode()->RemoveChild(m_pParent);
        IGame::GetGrandParent()->GetNode()->RemoveChild(m_pBubble);
    }
    m_pPlate->ClearAnimationQueue();
    blSingleton<blTweener>::Instance()->RemoveTween(m_pPlate);
    m_pPlate->RemoveAllEventCallbacks();
    CleanUpBelt();
    CloseBelt();
    m_beltCount = 0;
    m_luckyQTE = 0;
}

// 0040e7d4 / 0040e7d8: the marker the option icon replaces, the button sound.
static u32 s_attackIconMarker = BlHash("attack_icon_marker");
static u32 s_buttonTapSound = BlHash("ZAMF_GenericButtonTap.wav");

// 003a19e0: a read-only 120 the health bar observes as its value and maximum.
static const int kScrollSpeedMax = 120;

// 001a0d40: builds the quick time button, the combat options (cancel last), the enemy plate, the bubble, the belt
// and its buttons, icons and counts.
void EnemyHud::Init()
{
    char name[0x80];
    m_defensive = 0;
    m_luckyQTE = 0;
    blRenderManager* renderer = blSingleton<blRenderManager>::Instance();

    m_pQuickTime = blSceneObject::CreateAsBl2D("critical_hit_btn.bl2d", kZAMF_DefaultMaterial, 0,
        GetHudSceneBatchLoaderForDevice());
    CHudElement* quickTime =
        blSingleton<blHudElementFactory>::Instance()->NewHUDElement("enemy_hud_quicktime", m_pQuickTime);
    blSceneObject* quickTimeName = blSceneObject::CreateAsFont(BlHash("QTE_Name"), "", GetTitleFontForDevice(),
        kZAMF_DefaultFontMaterial, 0x80, static_cast<blTextAlign>(2), 3, __FILE__, __LINE__);
    CObservingHudElement<char*>* quickTimeText =
        blSingleton<blHudElementFactory>::Instance()->NewCharTextElement("enemy_hud_quicktime_name", quickTimeName);
    blSceneObject::s_zamfTimeExcludeList->SetItem(BlHash("critical_hit_btn.bl2d"), BlHash("critical_hit_btn.bl2d"));
    renderer->RegisterBl2DSpriteReplacement(m_pQuickTime, BlHash("main_text_bg"), quickTimeName);
    quickTimeText->SetObservedData(&m_unknown110);
    AddElement(quickTimeText, quickTime);
    AddElement(quickTime);
    quickTime->Hide();

    // the cancel option is the fifth plate.
    int i = 4;
    BlStrPrintf(__FILE__, __LINE__, name, 0x80, "enemy_hud_attack_plate%u", 5);
    blSceneObject* plate = blSceneObject::CreateAsBl2D("chat_bar.bl2d", kZAMF_DefaultMaterial, 0,
        GetHudSceneBatchLoaderForDevice());
    plate->ForceToMainRenderer();
    plate->SetRenderDepth(static_cast<blSceneObject::ERenderDepth_Level>(0));
    plate->SetUniqueID(BlHash(name));
    m_unknownFC[i] = plate;
    plate->ColourBl2DSprite(BlHash("button_normal"), BlColour_FromHexString("8f0a33"));
    plate->ColourBl2DSprite(BlHash("button_down"), BlColour_FromHexString("8f0a33"));
    plate->SetTouchable(1);
    CWrappedButtonElement* cancel = blSingleton<blHudElementFactory>::Instance()->NewWrappedButtonElement(
        "enemy_hud_cancel", plate, BlHash("button_down"), BlHash("button_normal"), 1, 0,
        blEffectManager::kDefaultButtonSound);
    cancel->AttachButtonCallback(this, &EnemyHud::OnCancelTouch, nullptr);
    AddElement(cancel);
    BlStrPrintf(__FILE__, __LINE__, name, 0x80, "enemy_hud_cancel_text");
    blSceneObject* cancelText = blSceneObject::CreateAsFont(BlHash(name), "", GetDefaultFontForDevice(),
        kZAMF_DefaultFontMaterial, 0x80, static_cast<blTextAlign>(2), 1, __FILE__, __LINE__);
    cancelText->SetColour(0xffffffff, 0xffffffff);
    cancelText->SetTouchable(0);
    BlStrPrintf(__FILE__, __LINE__, name, 0x80, "enemy_hud_cancel_elem");
    CObservingHudElement<char*>* cancelElement =
        blSingleton<blHudElementFactory>::Instance()->NewCharTextElement(name, cancelText);
    AddElement(cancelElement, cancel);
    cancelElement->SetObservedData(&m_labels[i]);
    L_BlStrCpy(m_labels[i], blSingleton<blStringManager>::Instance()->GetLocalizedString("Cancel", 0x81), 0x80,
        __FILE__, __LINE__);
    cancelElement->SetMarkerPosition(BlHash("textmarker_task"));
    cancelText->SetTouchable(0);
    blSceneObject* cancelIcon = blSceneObject::CreateAsSprite(BlHash("attack_icon_cancel"), kZAMF_UIMaterial,
        GetAtlasForDevice(kZAMF_UIAtlasName));
    cancelIcon->FlipY();
    blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(plate, s_attackIconMarker, cancelIcon);
    f32 x = cancelIcon->GetWidth() / 2.0f;
    cancelIcon->SetPosition(x, -cancelIcon->GetHeight() / 2.0f);

    for (i = 3; i >= 0; i--) {
        plate = blSceneObject::CreateAsBl2D("chat_bar.bl2d", kZAMF_DefaultMaterial, 0,
            GetHudSceneBatchLoaderForDevice());
        m_unknownFC[i] = plate;
        BlStrPrintf(__FILE__, __LINE__, name, 0x80, "enemy_hud_attack_plate%u", i + 1);
        plate->ForceToMainRenderer();
        plate->SetRenderDepth(static_cast<blSceneObject::ERenderDepth_Level>(0));
        plate->SetUniqueID(BlHash(name));
        plate->ColourBl2DSprite(BlHash("button_normal"), 0xffab5291);
        plate->ColourBl2DSprite(BlHash("button_down"), 0xffab5291);
        plate->SetTouchable(1);
        BlStrPrintf(__FILE__, __LINE__, name, 0x80, "combat_option%u", i + 1);
        CWrappedButtonElement* button = blSingleton<blHudElementFactory>::Instance()->NewWrappedButtonElement(name,
            plate, BlHash("button_down"), BlHash("button_normal"), 1, 0, s_buttonTapSound);
        button->AttachButtonCallback(this, &EnemyHud::OnButtonTouch, nullptr);
        AddElement(button);
        BlStrPrintf(__FILE__, __LINE__, name, 0x80, "enemy_hud_button_text%u", i + 1);
        blSceneObject* label = blSceneObject::CreateAsFont(BlHash(name), "", GetDefaultFontForDevice(),
            kZAMF_DefaultFontMaterial, 0x80, static_cast<blTextAlign>(2), 1, __FILE__, __LINE__);
        label->SetColour(0xffffffff, 0xffffffff);
        label->SetTouchable(0);
        BlStrPrintf(__FILE__, __LINE__, name, 0x80, "enemy_hud_button_elem%u", i + 1);
        CObservingHudElement<char*>* labelElement =
            blSingleton<blHudElementFactory>::Instance()->NewCharTextElement(name, label);
        AddElement(labelElement, button);
        labelElement->SetMarkerPosition(BlHash("textmarker_task"));
        labelElement->SetObservedData(&m_labels[i]);
        BlStrPrintf(__FILE__, __LINE__, name, 0x80, "enemy_hud_button_cost%u", i + 1);
        blSceneObject* cost = blSceneObject::CreateAsFont(BlHash(name), "", GetDefaultFontForDevice(),
            kZAMF_DefaultFontMaterial, 0x80, static_cast<blTextAlign>(2), 1, __FILE__, __LINE__);
        cost->SetColour(0xff946c4f, 0xffffffff);
        cost->SetTouchable(0);
        CObservingHudElement<char*>* costElement =
            blSingleton<blHudElementFactory>::Instance()->NewCharTextElement(name, cost);
        AddElement(costElement, button);
        costElement->SetObservedData(&m_values[i]);
        costElement->SetMarkerPosition(BlHash("textmarker_cost"));
    }

    m_pPlate = blSceneObject::CreateAsBl2D("attack_task_bar.bl2d", kZAMF_DefaultMaterial, 0,
        GetHudSceneBatchLoaderForDevice());
    m_pPlate->ForceToMainRenderer();
    m_pPlate->SetRenderDepth(static_cast<blSceneObject::ERenderDepth_Level>(0));
    m_pPlate->ColourBl2DSprite(BlHash("arrow_up1"), BlColour_FromHexString("b0e9b0"));
    m_pPlate->ColourBl2DSprite(BlHash("arrow_up2"), BlColour_FromHexString("b0e9b0"));
    m_pPlate->ColourBl2DSprite(BlHash("arrow_up3"), BlColour_FromHexString("b0e9b0"));
    m_pPlate->ColourBl2DSprite(BlHash("arrow_up4"), BlColour_FromHexString("b0e9b0"));
    m_pPlate->ColourBl2DSprite(BlHash("arrow_down1"), BlColour_FromHexString("ff3838"));
    m_pPlate->ColourBl2DSprite(BlHash("arrow_down2"), BlColour_FromHexString("ff3838"));
    m_pPlate->ColourBl2DSprite(BlHash("arrow_down3"), BlColour_FromHexString("ff3838"));
    m_pPlate->ColourBl2DSprite(BlHash("arrow_down4"), BlColour_FromHexString("ff3838"));
    CHudElement* bar = blSingleton<blHudElementFactory>::Instance()->NewHUDElement("enemy_info_bar", m_pPlate);
    AddElement(bar);
    blSceneObject* level = blSceneObject::CreateAsFont(BlHash("enemy_hud_lvl_text"), "", GetTitleFontForDevice(),
        kZAMF_DefaultFontMaterial, 0x20, static_cast<blTextAlign>(2), 1, __FILE__, __LINE__);
    CHudElement* levelElement =
        blSingleton<blHudElementFactory>::Instance()->NewIntElement("enemy_hud_lvl_text", level);
    AddElement(levelElement, bar);
    levelElement->SetMarkerPosition(BlHash("enemy_level_marker"));
    level->SetColour(0xff4dff0d, 0xffffffff);
    blSceneObject* desc = blSceneObject::CreateAsFont(BlHash("enemy_hud_desc_text"), "", GetTitleFontForDevice(),
        kZAMF_DefaultFontMaterial, 0x20, static_cast<blTextAlign>(2), 1, __FILE__, __LINE__);
    CHudElement* descElement =
        blSingleton<blHudElementFactory>::Instance()->NewCharTextElement("enemy_hud_desc_text", desc);
    AddElement(descElement, bar);
    descElement->SetMarkerPosition(BlHash("enemy_title_marker"));
    desc->SetColour(0xff946c4f, 0xffffffff);
    blSceneObject* health = blSceneObject::CreateAsFont(BlHash("enemy_hud_current_health_text"), "",
        GetDefaultFontForDevice(), kZAMF_DefaultFontMaterial, 0x20, static_cast<blTextAlign>(2), 1, __FILE__,
        __LINE__);
    CHudElement* healthElement =
        blSingleton<blHudElementFactory>::Instance()->NewIntElement("enemy_hud_current_health_text", health);
    AddElement(healthElement, bar);
    healthElement->SetMarkerPosition(BlHash("enemy_health_number_marker"));
    health->SetColour(0xffffffff, 0xffffffff);
    blSceneObject* liquid = blSceneObject::CreateAsBl2D("liquid_bars_animation.bl2d", kZAMF_DefaultMaterial, 0,
        GetHudSceneBatchLoaderForDevice());
    CHudElement* healthBar =
        blSingleton<blHudElementFactory>::Instance()->NewProgressIntElement("enemy_hud_health_bar", liquid);
    AddElement(healthBar, bar);
    healthBar->SetMarkerPosition(BlHash("enemy_health_marker"));
    healthBar->Hide();
    liquid->ColourBl2DSprite(BlHash("liquid_middle"), BlColour_FromHexString("49CA5F"));
    liquid->ColourBl2DSprite(BlHash("liquid_right_cap"), BlColour_FromHexString("49CA5F"));
    liquid->ColourBl2DSprite(BlHash("liquid_rim"), BlColour_FromHexString("91E5A0"));
    liquid->ColourBl2DSprite(BlHash("liquid_ripple"), BlColour_FromHexString("91E5A0"));
    liquid->ColourBl2DSprite(BlHash("bubbles"), BlColour_FromHexString("91E5A0"));
    m_pPlate->HideBl2DSprite(BlHash("enemy_health_crop_marker"));
    m_pPlate->SetAnimState(static_cast<blSceneObject::EBl2DAnim_State>(1), BlHash("ambient"), 0);
    blRect bounds = m_pPlate->GetSpriteBounds(BlHash("enemy_health_crop_marker"), GetHudSceneBatchLoaderForDevice());
    static_cast<CProgressBarHudElement<int>*>(GetElement(BlHash("enemy_hud_health_bar")))
        ->SetUpProgress(static_cast<bloo::CProgressBarHudElement::EProgress_Style>(0), bounds,
            const_cast<int*>(&kScrollSpeedMax), kScrollSpeedMax);
    m_pSplatter = blSceneObject::CreateAsBl2D("enemy_health_animation.bl2d", kZAMF_DefaultMaterial, 0,
        GetHudSceneBatchLoaderForDevice());
    blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(m_pPlate, BlHash("splatter_marker"),
        m_pSplatter);
    m_pPlate->HideBl2DSprite(BlHash("splatter_marker"));

    m_pBubble = blSceneObject::CreateAsBl2D("ranged_attack_anim2.bl2d", kZAMF_DefaultMaterial, 0,
        GetHudSceneBatchLoaderForDevice());
    m_pBubble->SetTouchable(0);
    m_pBubble->SetVisible(0);
    m_pBubble->SetAnimState(static_cast<blSceneObject::EBl2DAnim_State>(1), BlHash("ambient"), 0);
    m_pBubble->SetRenderDepth(static_cast<blSceneObject::ERenderDepth_Level>(1));
    m_pBubble->FlipY();
    m_rolling = 0;

    m_pOptions = blSceneObject::CreateAsBl2D("hot_bar_3_panel.bl2d", kZAMF_DefaultMaterial, 0,
        GetHudSceneBatchLoaderForDevice());
    m_pOptions->SetPersistent(1);
    m_pOptions->SetAnimState(static_cast<blSceneObject::EBl2DAnim_State>(1), BlHash("bar_closed"), 0);
    m_pOptions->ForceToMainRenderer();
    m_pOptions->SetRenderDepth(static_cast<blSceneObject::ERenderDepth_Level>(2));
    m_pOptions->SetTouchable(1);
    x = -m_pOptions->GetRealWidth() / 2.0f;
    m_pOptions->SetPosition(x, m_pOptions->GetRealHeight() / 2.0f);
    m_pOptions->FlipY();
    blVec2 offset = {0.0f, 0.0f};
    offset.x = 0.0f - m_pOptions->GetWidth() / 2.0f;
    m_pOptions->AdjustBounds(-m_pOptions->GetWidth() * 0.75f, 0.0f);
    m_pOptions->OffsetBounds(offset);
    GetApp();
    IGame::GetGrandParent()->GetNode()->AddChild(m_pOptions);
    static const char* const kHidden[] = {"get_health_glow", "get_energy_glow", "get_ammo_glow", "get_ammo_2_glow",
        "get_health_frame_highlight", "get_energy_frame_highlight", "get_ammo_frame_highlight",
        "get_ammo_2_frame_highlight", "get_repair_frame_highlight", "get_health_text", "get_energy_text",
        "get_ammo_text", "get_ammo_2_text", "get_repair_text", "get_health_marker", "get_energy_marker",
        "get_ammo_marker", "get_ammo_2_marker", "get_repair_marker"};
    for (const char* sprite : kHidden)
        m_pOptions->HideBl2DSprite(BlHash(sprite));

    // the belt buttons pass their number (1 health ... 5 repair) as user data.
    static const char* const kBelt[][2] = {{"health_glow", "health_down"}, {"energy_glow", "energy_down"},
        {"ammo_glow", "ammo_down"}, {"ammo_2_glow", "ammo_2_down"}, {"repair_glow", "repair_down"}};
    for (u32 b = 0; b < 5; b++) {
        blSingleton<blEffectManager>::Instance()->MakeButton(m_pOptions, BlHash(kBelt[b][0]), BlHash(kBelt[b][1]),
            this, &EnemyHud::OnTouchBeltButton, BlHash(kBelt[b][1]), reinterpret_cast<void*>(uintptr_t(b + 1)), 0, 0,
            blEffectManager::kDefaultButtonSound);
    }
    static const char* const kToggle[][2] = {{"expand_bag", "expand_bag_down"},
        {"expand_arrow", "expand_arrow_down"}, {"collapse_arrow", "collapse_arrow_down"},
        {"collapse_bag", "collapse_bag_down"}};
    for (u32 b = 0; b < 4; b++) {
        blSingleton<blEffectManager>::Instance()->MakeButton(m_pOptions, BlHash(kToggle[b][0]),
            BlHash(kToggle[b][1]), this, &EnemyHud::OnToggleBelt, 0, nullptr, 0, 0,
            blEffectManager::kDefaultButtonSound);
    }

    m_unknown5C = blSceneObject::CreateAsSprite(BlHash("repair_wrench"), kZAMF_DefaultMaterial,
        GetAtlasForDevice(kZAMF_UIAtlasName));
    m_unknown5C->SetRenderDepth(static_cast<blSceneObject::ERenderDepth_Level>(3));
    m_unknown5C->FlipY();
    x = m_unknown5C->GetRealWidth() / 2.0f;
    m_unknown5C->SetPosition(x, m_unknown5C->GetRealHeight() / 2.0f);
    m_unknown5C->SetPersistent(1);
    renderer->RegisterBl2DSpriteReplacement(m_pOptions, BlHash("repair_marker"), m_unknown5C);
    m_pRepairText = blSceneObject::CreateAsFont(BlHash("repair_text"),
        blSingleton<blStringManager>::Instance()->GetLocalizedString("REPAIR", 0x81), GetDefaultFontForDevice(),
        kZAMF_DefaultFontMaterial, 0x20, static_cast<blTextAlign>(2), 0, __FILE__, __LINE__);
    static const char* const kTexts[] = {"health_text", "energy_text", "ammo1text", "ammo2text"};
    for (u32 t = 0; t < 4; t++) {
        m_beltTexts[t] = blSceneObject::CreateAsFont(BlHash(kTexts[t]),
            blSingleton<blStringManager>::Instance()->GetLocalizedString("GET", 0x81), GetDefaultFontForDevice(),
            kZAMF_DefaultFontMaterial, 0x20, static_cast<blTextAlign>(2), 0, __FILE__, __LINE__);
    }
    renderer->RegisterBl2DSpriteReplacement(m_pOptions, BlHash("get_health_text"), m_beltTexts[0]);
    renderer->RegisterBl2DSpriteReplacement(m_pOptions, BlHash("get_energy_text"), m_beltTexts[1]);
    renderer->RegisterBl2DSpriteReplacement(m_pOptions, BlHash("get_ammo_text"), m_beltTexts[2]);
    renderer->RegisterBl2DSpriteReplacement(m_pOptions, BlHash("get_ammo_2_text"), m_beltTexts[3]);
    renderer->RegisterBl2DSpriteReplacement(m_pOptions, BlHash("repair_text"), m_pRepairText);
    renderer->RegisterBl2DSpriteReplacement(m_pOptions, BlHash("health_text"), m_beltTexts[0]);
    renderer->RegisterBl2DSpriteReplacement(m_pOptions, BlHash("energy_text"), m_beltTexts[1]);
    renderer->RegisterBl2DSpriteReplacement(m_pOptions, BlHash("ammo_text"), m_beltTexts[2]);
    renderer->RegisterBl2DSpriteReplacement(m_pOptions, BlHash("ammo_2_text"), m_beltTexts[3]);
    renderer->RegisterBl2DSpriteReplacement(m_pOptions, BlHash("repair_text"), m_pRepairText);
    for (u32 e = 0; e < 5; e++)
        m_effects[e] = nullptr;
}


// 001a2a0c
void EnemyHud::ChangeToFlee()
{
    u32 option = 4;
    BlStrCpy(m_labels[option], blSingleton<blStringManager>::Instance()->GetLocalizedString("Flee", 0x81), 0x80);
}

// 001a2a5c
void EnemyHud::ChangeToCancel()
{
    u32 option = 4;
    BlStrCpy(m_labels[option], blSingleton<blStringManager>::Instance()->GetLocalizedString("Cancel", 0x81), 0x80);
}

// 001a2aac
int EnemyHud::HandleBackKey()
{
    if (m_rolling != 0)
        return 0;
    if (blSingleton<zfCombatController>::Instance()->IsInStore() != 0)
        return 0;
    return blSingleton<zfCombatController>::Instance()->HandleBackKey();
}

// 001a2af0
void EnemyHud::OnCancelTouch(blEvent* event)
{
    if (m_rolling == 0 && blSingleton<zfCombatController>::Instance()->IsInStore() == 0)
        blSingleton<zfCombatController>::Instance()->OnCancelPressed(event);
}

// 001a2b38
void EnemyHud::OnButtonTouch(blEvent* event)
{
    blCustomButtonEvent* button = static_cast<blCustomButtonEvent*>(event);
    if (button->m_pObject == nullptr || m_rolling != 0)
        return;
    if (blSingleton<zfCombatController>::Instance()->IsInStore() != 0)
        return;
    blSingleton<blSoundManager>::Instance()->Play(BlHash("ZAMF_CombatButton.wav"), 0, 0);
    for (u32 i = 0; i < 4; i++) {
        char name[0x80];
        BlStrPrintf(__FILE__, __LINE__, name, 0x80, "combat_option%u", i + 1);
        CHudElement* element = GetElement(BlHash(name));
        if (button->m_pObject == element->GetScene()) {
            blEvent attack;
            attack.m_pUserData = &i;
            blSingleton<zfCombatController>::Instance()->OnPlayerAttack(&attack);
            m_unknown54 = 0;
        }
    }
}

// 001a4da0
void EnemyHud::SlideHudOut()
{
    if (blSingleton<zfCombatController>::Instance()->IsActive() != 0) {
        blSingleton<blTweener>::Instance()
            ->AddTween(m_pOptions, 250, static_cast<blTweener::ETweenProgress_Style>(0))
            ->TweenY(-m_pOptions->GetRealHeight() / 2.0f);
    }
}

// 001a4e0c
void EnemyHud::SlideHudIn()
{
    if (blSingleton<EpisodeManager>::Instance()->IsTutorialEpisode() == 0) {
        blSingleton<blTweener>::Instance()
            ->AddTween(m_pOptions, 250, static_cast<blTweener::ETweenProgress_Style>(0))
            ->TweenY(m_pOptions->GetRealHeight() / 2.0f);
    }
}

// 001a66ec
void EnemyHud::StoreReturn(blEvent* event)
{
    blSingleton<zfCombatController>::Instance()->ReturnFromStore();
}

// 001a6704
void EnemyHud::ResetTouchQA(blEvent* event)
{
    m_touchQA = 0;
    IGame::GetGrandParent()->RemoveEventCallback(0x65, this, &EnemyHud::ResetTouchQA);
    m_pQuickTime->HideBl2DSprite(BlHash("critical_btn_middle_down"));
    m_pQuickTime->HideBl2DSprite(BlHash("critical_btn_down"));
    m_pQuickTime->ShowBl2DSprite(BlHash("critical_btn"), 0);
}

// 001a7e0c
void EnemyHud::RefreshClone()
{
    if (m_pBubble->IsVisible(0) != 0) {
        blLevelObject* clone = blSingleton<EpisodeManager>::Instance()->GetCharacterClone();
        CloneCharacter(clone);
        clone->GetSceneObject()->SetPosition(0.0f, 0.0f);
    }
}

// 001a8128
void EnemyHud::OnShowBubble(blEvent* event)
{
    m_pBubble->SetAnimState(blSceneObject::kBl2DAnimState1, BlHash("ambient"), 1);
    m_pBubble->RemoveEventCallback(300, this, &EnemyHud::OnShowBubble);
    blSceneObject* clone = blSingleton<EpisodeManager>::Instance()->GetCharacterClone()->GetSceneObject();
    clone->SetVisible(1);
    clone->SetPosition(0.0f, 0.0f);
}

// 001a81c4
void EnemyHud::OnHideBubble(blEvent* event)
{
    blSingleton<EpisodeManager>::Instance()->GetCharacterClone()->GetSceneObject();
    m_pBubble->RemoveEventCallback(300, this, &EnemyHud::OnHideBubble);
    m_pBubble->SetVisible(0);
    blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(m_pBubble, BlHash("character_marker"),
        nullptr);
}

// 001a87f8
void EnemyHud::DisableQuickTime()
{
    m_pQuickTime->RemoveEventCallback(100, this, &EnemyHud::OnTouchQA);
    m_pQuickTime->RemoveEventCallback(0x65, this, &EnemyHud::OnTouchQA);
    m_touchQA = 0;
}

// 001a8d60
void EnemyHud::OnDamageComplete(blEvent* event)
{
    m_pPlate->HideBl2DSprite(BlHash("splatter_marker"));
    m_pSplatter->RemoveEventCallback(302, this, &EnemyHud::OnDamageComplete);
}

// 001a9810
void EnemyHud::OnRollOut(blEvent* event)
{
    m_rolling = 0;
}

// 001a9820
void EnemyHud::OnRollIn(blEvent* event)
{
    m_rolling = 0;
    HideOptions();
    blSingleton<zfCombatController>::Instance()->OnHudCollapsed(event);
}

// 001a8010
void EnemyHud::HideBubble()
{
    if (m_pBubble->IsVisible(0) == 0)
        return;
    m_pBubble->SetAnimState(blSceneObject::kBl2DAnimState0, BlHash("pop out"), 1);
    m_pBubble->AddEventCallback(300, this, &EnemyHud::OnHideBubble, nullptr);
    if (m_pBubbleObject != nullptr) {
        blSingleton<blObjectManager>::Instance()->PrepareToDelete(m_pBubbleObject);
        m_pBubbleObject = nullptr;
    }
    if (m_pBubbleClone != nullptr) {
        m_pBubbleClone->ClearLocked();
        m_pBubbleClone->Recycle();
        m_pBubbleClone = nullptr;
    }
    blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetSceneObject()->RemoveEventCallback(301, this,
        &EnemyHud::ShadowPlayerAnim);
}

// 001a2c5c
void EnemyHud::CleanUpBelt()
{
    L_RecycleClone(m_clones[0], true);
    L_RecycleClone(m_clones[1], true);
    L_RecycleClone(m_clones[2], false);
    L_RecycleClone(m_clones[3], false);
}

// 001a4868
void EnemyHud::CloseBelt()
{
    if (m_beltOpen != 0) {
        blVec2 offset = {0.0f, 0.0f};
        offset.x = offset.x - m_pOptions->GetWidth() / 2.0f;
        m_pOptions->AdjustBounds(-m_pOptions->GetWidth() * 0.75f, 0.0f);
        m_pOptions->OffsetBounds(offset);
        m_pOptions->SetAnimState(blSceneObject::kBl2DAnimState1, BlHash("bar_closed"), 0);
        if (m_beltSize == 1)
            m_pOptions->QueueAnimation(BlHash("4_bar_closing_anim"), 0, 1, blSceneObject::kBl2DAnimState0, 0xffffffff);
        else if (m_beltSize == 2)
            m_pOptions->QueueAnimation(BlHash("5_bar_closing_anim"), 0, 1, blSceneObject::kBl2DAnimState0, 0xffffffff);
        else
            m_pOptions->QueueAnimation(BlHash("3_bar_closing_anim"), 0, 1, blSceneObject::kBl2DAnimState0, 0xffffffff);
        m_beltOpen = 0;
    }
    blSingleton<blTweener>::Instance()
        ->AddTween(m_pOptions, 250, static_cast<blTweener::ETweenProgress_Style>(0))
        ->TweenX(-m_pOptions->GetRealWidth());
    m_pOptions->SetAnimState(static_cast<blSceneObject::EBl2DAnim_State>(3), BlHash("bar_closed"), 0);
}

// 001a67a8
void EnemyHud::OnTouchQA(blEvent* event)
{
    m_pQuickTime->HideBl2DSprite(BlHash("critical_btn_middle_down"));
    m_pQuickTime->HideBl2DSprite(BlHash("critical_btn_down"));
    m_pQuickTime->ShowBl2DSprite(BlHash("critical_btn"), 0);
    if (event->m_type == 100) {
        m_touchQA = 1;
        IGame::GetGrandParent()->AddEventCallback(0x65, this, &EnemyHud::ResetTouchQA, nullptr);
        m_pQuickTime->ShowBl2DSprite(BlHash("critical_btn_middle_down"), 0);
        m_pQuickTime->ShowBl2DSprite(BlHash("critical_btn_down"), 0);
        m_pQuickTime->HideBl2DSprite(BlHash("critical_btn"));
    } else if (event->m_type == 0x65) {
        if (m_touchQA == 1)
            blSingleton<zfCombatController>::Instance()->OnPlayerTouchQTE(event);
        IGame::GetGrandParent()->RemoveEventCallback(0x65, this, &EnemyHud::ResetTouchQA);
    }
}

// 001a72d8
void EnemyHud::HideOptions()
{
    char name[0x80];
    for (u32 i = 0; i < 4; i++) {
        BlStrPrintf(__FILE__, __LINE__, name, 0x80, "combat_option%u", i + 1);
        GetElement(BlHash(name))->Hide();
    }
    BlStrPrintf(__FILE__, __LINE__, name, 0x80, "enemy_hud_cancel");
    GetElement(BlHash(name))->Hide();
}

// 001a7974: the bubble clone copies the player's animation and shows its weapon. bite and electric are only hidden.
void EnemyHud::ShadowPlayerAnim(blEvent* event)
{
    if (event == nullptr || event->m_type != 301)
        return;
    blAnimationEvent* anim = static_cast<blAnimationEvent*>(event);
    blSceneObject* clone = blSingleton<EpisodeManager>::Instance()->GetCharacterClone()->GetSceneObject();
    clone->SetAnimState(blSceneObject::kBl2DAnimState0, anim->m_animation, 0);
    clone->HideBl2DSprite(BlHash("bite"));
    clone->HideBl2DSprite(BlHash("swipe"));
    clone->HideBl2DSprite(BlHash("fists"));
    clone->HideBl2DSprite(BlHash("melee"));
    clone->HideBl2DSprite(BlHash("critical"));
    clone->HideBl2DSprite(BlHash("grenade"));
    clone->HideBl2DSprite(BlHash("handgun"));
    clone->HideBl2DSprite(BlHash("shotgun"));
    clone->HideBl2DSprite(BlHash("crossbow"));
    clone->HideBl2DSprite(BlHash("machinegun"));
    clone->HideBl2DSprite(BlHash("flamethrower"));
    clone->HideBl2DSprite(BlHash("electric"));
    clone->HideBl2DSprite(BlHash("chainsaw"));
    if (anim->m_animation == BlHash("bite_1") || anim->m_animation == BlHash("bigbite_1")) {
    } else if (anim->m_animation == BlHash("swipe_1") || anim->m_animation == BlHash("bigswipe_1")
        || anim->m_animation == BlHash("critical_attack_1")) {
        clone->ShowBl2DSprite(BlHash("swipe"), 0);
    } else if (anim->m_animation == BlHash("fists_1")) {
        clone->ShowBl2DSprite(BlHash("fists"), 0);
    } else if (anim->m_animation == BlHash("melee01_1")) {
        clone->ShowBl2DSprite(BlHash("melee"), 0);
    } else if (anim->m_animation == BlHash("crossbow_1")) {
        clone->ShowBl2DSprite(BlHash("crossbow"), 0);
    } else if (anim->m_animation == BlHash("grenade_1")) {
        clone->ShowBl2DSprite(BlHash("grenade"), 0);
    } else if (anim->m_animation == BlHash("handgun_1")) {
        clone->ShowBl2DSprite(BlHash("handgun"), 0);
    } else if (anim->m_animation == BlHash("machine_1")) {
        clone->ShowBl2DSprite(BlHash("machinegun"), 0);
    } else if (anim->m_animation == BlHash("shotgun_1")) {
        clone->ShowBl2DSprite(BlHash("shotgun"), 0);
    } else if (anim->m_animation == BlHash("chainsaw_1")) {
        clone->ShowBl2DSprite(BlHash("chainsaw"), 0);
    } else if (anim->m_animation == BlHash("flamethrower_1")) {
        clone->ShowBl2DSprite(BlHash("flamethrower"), 0);
    }
    clone->SetPosition(0.0f, 0.0f);
}

// 0019ca3c
u32 DPlayer::GetShownWeaponID()
{
    if (m_pShownWeapon == nullptr)
        return 0;
    return m_pShownWeapon->GetLootID();
}

// 0019c9cc
blSceneObject* DPlayer::GetOffhandWeapon()
{
    if (m_pShownWeapon == m_weaponSlots[0])
        return m_offhandWeapons[0];
    if (m_pShownWeapon == m_weaponSlots[1])
        return m_offhandWeapons[1];
    return nullptr;
}

// hides a weapon slot's sprites on the clone.
static void L_HideWeaponSprites(DPlayer* player, u32 slot, blSceneObject* object, blRenderManager* render)
{
    if (player->GetEquippedWeapon(slot) == nullptr)
        return;
    zamf::SEquipmentComponent* equipment = static_cast<EquipmentComponent*>(
        player->GetEquippedWeapon(slot)->GetComponent(kEquipmentComponent_Name))->GetAttributes();
    zamf::SWeaponsComponent* weapon = static_cast<WeaponComponent*>(
        player->GetEquippedWeapon(slot)->GetComponent(kWeaponComponent_Name))->GetAttributes();
    if (weapon->unknown10 != 0) {
        render->RegisterBl2DSpriteReplacement(object, weapon->unknown10, nullptr);
        object->HideBl2DSprite(weapon->unknown10);
    }
    if (equipment->unknown00 != 0) {
        render->RegisterBl2DSpriteReplacement(object, equipment->unknown00, nullptr);
        object->HideBl2DSprite(equipment->unknown00);
    }
}

// 001a73b8: dresses the clone like the player, with the shown weapon (and its offhand) in hand.
void EnemyHud::CloneCharacter(blLevelObject* clone)
{
    DPlayer* player = blSingleton<EpisodeManager>::Instance()->GetPlayer();
    CustomizationManager* customization = blSingleton<CustomizationManager>::Instance();
    blRenderManager* render = blSingleton<blRenderManager>::Instance();
    CharacterBase::SCustomization* look = player->As<CharacterBase>(nullptr)->GetCustomiztions();
    u32 weaponID = player->GetShownWeaponID();
    if (clone == nullptr || look == nullptr || reinterpret_cast<u32*>(look)[1] == 0)
        return;
    blSceneObject* object = clone->GetSceneObject();
    if (m_pBubbleClone != nullptr) {
        m_pBubbleClone->ClearLocked();
        m_pBubbleClone->Recycle();
        m_pBubbleClone = nullptr;
    }
    render->CleanUpBl2DSpriteReplacement(object->GetUniqueID());
    L_HideWeaponSprites(player, 0, object, render);
    L_HideWeaponSprites(player, 1, object, render);
    blObjComponent* component = clone->GetComponent(kDecoratorComponent_Name);
    CharacterBase* character = component != nullptr ? static_cast<CharacterBase*>(component) : nullptr;
    customization->ClearCustomizationsForCharacter(character, nullptr);
    BlMemZero(character->GetCustomiztions(), 0x74);
    character->SetCustomization(look);
    customization->UpdateCustomizations(character, 0, 0);
    character->GetSceneObject()->SetVisible(1);
    if (weaponID == 0)
        return;
    blLevelObject* shown = player->GetShownWeapon();
    if (shown == nullptr || !L_IsWeapon(shown))
        return;
    m_pBubbleClone = blSingleton<ObjectFactory>::Instance()->CreateLoot(weaponID, 0);
    if (m_pBubbleClone == nullptr || m_pBubbleClone->GetSceneObject() == nullptr)
        return;
    zamf::SEquipmentComponent* equipment =
        static_cast<EquipmentComponent*>(shown->GetComponent(kEquipmentComponent_Name))->GetAttributes();
    zamf::SWeaponsComponent* weapon =
        static_cast<WeaponComponent*>(shown->GetComponent(kWeaponComponent_Name))->GetAttributes();
    if (equipment->unknown00 == 0)
        return;
    object->ShowBl2DSprite(equipment->unknown00, 0);
    render->RegisterBl2DSpriteReplacement(object, equipment->unknown00, m_pBubbleClone->GetSceneObject());
    m_pBubbleClone->GetSceneObject()->SetAnimState(blSceneObject::kBl2DAnimState1, BlHash("idle"), 0);
    if (weapon->unknown10 == 0)
        return;
    char name[0x100];
    BlStrCpy(name, m_pBubbleClone->GetSceneObject()->GetBl2DInfo()->name, 0x100);
    L_GenerateOffhandString(name);
    blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(object, weapon->unknown10, nullptr);
    if (m_pBubbleObject != nullptr && m_pBubbleObject != nullptr) {
        blSingleton<blObjectManager>::Instance()->PrepareToDelete(m_pBubbleObject);
        m_pBubbleObject = nullptr;
    }
    m_pBubbleObject = blSceneObject::CreateAsBl2D(name, kZAMF_DefaultMaterial, kZAMF_SceneAtlas, 0);
    m_pBubbleObject->EnableAutomaticReload();
    m_pBubbleObject->SetPersistent(1);
    m_pBubbleObject->SetVisible(1);
    m_pBubbleObject->ColourBl2DSprite(BlHash("cm"), equipment->colour);
    m_pBubbleObject->SetAnimState(blSceneObject::kBl2DAnimState1, BlHash("idle"), 0);
    blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(object, weapon->unknown10,
        m_pBubbleObject);
    object->ShowBl2DSprite(weapon->unknown10, 0);
    // the offhand scene replaces it at once
    render->RegisterBl2DSpriteReplacement(object, weapon->unknown10, nullptr);
    blSceneObject* offhand = player->GetOffhandWeapon();
    offhand->SetAnimState(blSceneObject::kBl2DAnimState1, BlHash("idle"), 0);
    render->RegisterBl2DSpriteReplacement(object, weapon->unknown10, offhand);
    object->ShowBl2DSprite(weapon->unknown10, 0);
}

// makes one effect scene once.
static blSceneObject* L_CreateEfx(const char* name)
{
    blSceneObject* efx = blSceneObject::CreateAsBl2D(name, kZAMF_DefaultMaterial, kZAMF_TemporaryAtlas, 0);
    efx->EnableAutomaticReload();
    efx->SetPersistent(1);
    return efx;
}

// 001a984c: the generic effect, then one per element of the equipped weapons.
void EnemyHud::LoadEfx()
{
    DPlayer* player = blSingleton<EpisodeManager>::Instance()->GetPlayer();
    if (player == nullptr)
        return;
    bool havePoison = m_effects[1] != nullptr;
    bool haveElectric = m_effects[2] != nullptr;
    bool haveFire = m_effects[3] != nullptr;
    bool haveFrost = m_effects[4] != nullptr;
    if (m_effects[0] == nullptr)
        m_effects[0] = L_CreateEfx("efx_generic.bl2d");
    for (u32 i = 0; i < 2; i++) {
        blLevelObject* weapon = player->GetEquippedWeapon(i);
        if (weapon == nullptr)
            continue;
        WeaponComponent* component = static_cast<WeaponComponent*>(weapon->GetComponent(kWeaponComponent_Name));
        zamf::SWeaponsComponent* attributes = component == nullptr ? nullptr : component->GetAttributes();
        if (attributes == nullptr)
            continue;
        if (attributes->unknown14 == BlHash("poison") && !havePoison) {
            m_effects[1] = L_CreateEfx("efx_poison.bl2d");
            havePoison = true;
        } else if (attributes->unknown14 == BlHash("electric") && !haveElectric) {
            m_effects[2] = L_CreateEfx("efx_electric.bl2d");
            haveElectric = true;
        } else if (attributes->unknown14 == BlHash("fire") && !haveFire) {
            m_effects[3] = L_CreateEfx("efx_fire.bl2d");
            haveFire = true;
        } else if (attributes->unknown14 == BlHash("frost") && !haveFrost) {
            m_effects[4] = L_CreateEfx("efx_ice.bl2d");
            haveFrost = true;
        }
    }
}

// 001a9b34
void EnemyHud::UnloadEfx()
{
    for (u32 i = 0; i < 5; i++) {
        if (m_effects[i] != nullptr && m_effects[i] != nullptr) {
            blSingleton<blObjectManager>::Instance()->PrepareToDelete(m_effects[i]);
            m_effects[i] = nullptr;
        }
    }
    for (u32 i = 0; i < 5; i++)
        m_effects[i] = nullptr;
}

// 001a9c60
blSceneObject* EnemyHud::GetEffect(u32 type)
{
    if (BlHash("normal") == type || type == 0)
        return m_effects[0];
    if (BlHash("poison") == type)
        return m_effects[1];
    if (BlHash("electric") == type)
        return m_effects[2];
    if (BlHash("fire") == type)
        return m_effects[3];
    if (BlHash("frost") == type)
        return m_effects[4];
    return nullptr;
}

// 001a8c04
void EnemyHud::OnDamage()
{
    if (blSingleton<zfCombatController>::Instance()->IsActive() == 0)
        return;
    blVec2 position = GetElement(BlHash("enemy_hud_health_bar"))->GetScene()->GetPosition();
    m_pPlate->ShowBl2DSprite(BlHash("splatter_marker"), 0);
    position.x = position.x + 100.0f;
    m_pSplatter->ClearAnimationQueue();
    m_pPlate->ShowBl2DSprite(BlHash("splatter_marker"), 0);
    m_pSplatter->SetPosition(position);
    m_pSplatter->QueueAnimation(BlHash("health animation"), 0, 2, blSceneObject::kBl2DAnimState0, 0xffffffff);
    m_pSplatter->AddEventCallback(302, this, &EnemyHud::OnDamageComplete, nullptr);
    m_pPlate->SetAnimState(static_cast<blSceneObject::EBl2DAnim_State>(3), BlHash("damaged"), 1);
}

// 001a96d4
void EnemyHud::OnOpenPlate(blEvent* event)
{
    m_pPlate->RemoveEventCallback(300, this, &EnemyHud::OnOpenPlate);
    m_pPlate->SetAnimState(blSceneObject::kBl2DAnimState2, BlHash("damaged"), 0);
    blSingleton<zfCombatController>::Instance()->OnHudReady(event);
    ShowElement(BlHash("enemy_hud_health_bar"));
    GetElement(BlHash("enemy_hud_health_bar"))->Update();
}

// 001a9788
void EnemyHud::OnClosePlate(blEvent* event)
{
    GetElement(BlHash("enemy_info_bar"))->GetScene()->RemoveEventCallback(300, this, &EnemyHud::OnClosePlate);
    blSingleton<zfCombatController>::Instance()->OnHudClear(event);
    blSingleton<EpisodeManager>::Instance()->ChooseAmbientAudio(0, 0);
}

// 001a8dc0
void EnemyHud::OpenPlate()
{
    m_rolling = 0;
    ShowElement(BlHash("enemy_info_bar"));
    HideElement(BlHash("enemy_hud_health_bar"));
    blSceneObject* bar = GetElement(BlHash("enemy_info_bar"))->GetScene();
    bar->SetAnimState(static_cast<blSceneObject::EBl2DAnim_State>(3), BlHash("pop up"), 1);
    bar->AddEventCallback(300, this, &EnemyHud::OnOpenPlate, nullptr);
    blVec2 offset = {0.0f, 0.0f};
    offset.x = offset.x - m_pOptions->GetWidth() / 2.0f;
    m_pOptions->AdjustBounds(-m_pOptions->GetWidth() * 0.75f, 0.0f);
    m_pOptions->OffsetBounds(offset);
    bool disabled;
    if (BlWeb_RemoteConstUIntVal(blSingleton<blNetworkManager>::Instance()->GetWebInterface(),
            BlHash("action_pouch_disable"), 0) != 0) {
        disabled = true;
    } else if (BlWeb_RemoteConstUIntVal(blSingleton<blNetworkManager>::Instance()->GetWebInterface(),
                   BlHash("action_pouch_non_english_disable"), 0) != 0
        && BlStrCmp(BlGetDeviceLanguage(), "en") != 0) {
        disabled = true;
    } else {
        disabled = false;
    }
    if (!disabled && blSingleton<EpisodeManager>::Instance()->IsTutorialEpisode() == 0) {
        blSingleton<blTweener>::Instance()
            ->AddTween(m_pOptions, 250, static_cast<blTweener::ETweenProgress_Style>(0))
            ->TweenX(m_pOptions->GetRealWidth() / 2.0f);
        m_pOptions->SetAnimState(static_cast<blSceneObject::EBl2DAnim_State>(3), BlHash("bar_closed"), 0);
        m_beltOpen = 0;
    }
}

// 001a9020
void EnemyHud::ClosePlate()
{
    ShowElement(BlHash("enemy_info_bar"));
    blSceneObject* bar = GetElement(BlHash("enemy_info_bar"))->GetScene();
    m_pSplatter->ClearAnimationQueue();
    m_pSplatter->RemoveEventCallback(302, this, &EnemyHud::OnDamageComplete);
    m_pPlate->HideBl2DSprite(BlHash("splatter_marker"));
    bar->SetAnimState(static_cast<blSceneObject::EBl2DAnim_State>(3), BlHash("disappear anim"), 1);
    bar->AddEventCallback(300, this, &EnemyHud::OnClosePlate, nullptr);
    blSingleton<blTweener>::Instance()
        ->AddTween(m_pOptions, 250, static_cast<blTweener::ETweenProgress_Style>(0))
        ->TweenX(-m_pOptions->GetRealWidth());
    m_pOptions->SetAnimState(static_cast<blSceneObject::EBl2DAnim_State>(3), BlHash("bar_closed"), 0);
    m_beltOpen = 0;
}

// 001a7e68
void EnemyHud::ShowBubble()
{
    if (m_pBubble->IsVisible(0) != 0)
        return;
    blLevelObject* clone = blSingleton<EpisodeManager>::Instance()->GetCharacterClone();
    CloneCharacter(clone);
    blSceneObject* object = clone->GetSceneObject();
    blSceneObject* player = blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetSceneObject();
    object->SetPosition(0.0f, 0.0f);
    object->ClearAnimationQueue();
    blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(m_pBubble, BlHash("character_marker"),
        object);
    m_pBubble->SetVisible(1);
    object->SetVisible(1);
    player->AddEventCallback(301, this, &EnemyHud::ShadowPlayerAnim, nullptr);
    m_pBubble->SetAnimState(blSceneObject::kBl2DAnimState0, BlHash("pop in"), 1);
    m_pBubble->AddEventCallback(300, this, &EnemyHud::OnShowBubble, nullptr);
    // the clone faces the same way as the bubble
    if (m_pBubble->IsFlippedX() && !object->IsFlippedX())
        object->FlipX();
    else if (!m_pBubble->IsFlippedX() && !object->IsFlippedX())
        object->FlipX();
}

// 001a8258: unknown attacks leave the colour unset.
static u32 L_GetColourForAttackID(u32 id)
{
    u32 colour;
    if (BlHash("extra_damage") == id)
        colour = BlColour_FromHexString("c947ff");
    else if (BlHash("double_hit") == id)
        colour = BlColour_FromHexString("ff4ca9");
    else if (BlHash("triple_hit") == id)
        colour = BlColour_FromHexString("ff4ca9");
    else if (BlHash("insta_kill") == id)
        colour = BlColour_FromHexString("e51b33");
    else if (BlHash("critical_hit") == id)
        colour = BlColour_FromHexString("f35c20");
    else if (BlHash("dodge") == id)
        colour = BlColour_FromHexString("2d6ff4");
    else if (BlHash("block") == id)
        colour = BlColour_FromHexString("2db9f4");
    else if (BlHash("reflect") == id)
        colour = BlColour_FromHexString("0dd5b6");
    else if (BlHash("break_shield") == id)
        colour = BlColour_FromHexString("ffffff");
    else if (BlHash("penetrate") == id)
        colour = BlColour_FromHexString("000000");
    else if (BlHash("stagger") == id)
        colour = BlColour_FromHexString("aaaaaa");
    else
        colour = 0;
    return colour;
}

// 003fe870 / 003fe874: the quick time button pulse, 1 is white.
static f32 s_megamanBlend = 1.0f;
static f32 s_megamanStep = 0.2f;

// 001a84a0: pulses the critical button between the attack colour and white.
void EnemyHud::Megaman(blEvent* event)
{
    u32 colour = L_GetColourForAttackID(m_attackID);
    if (GetElement(BlHash("enemy_hud_quicktime")) == nullptr)
        return;
    if (s_megamanBlend >= 1.0f)
        s_megamanStep = -0.2f;
    else if (s_megamanBlend <= 0.0f)
        s_megamanStep = 0.2f;
    s_megamanBlend = s_megamanBlend + s_megamanStep;
    if (s_megamanBlend > 1.0f)
        s_megamanBlend = 1.0f;
    if (s_megamanBlend < 0.0f)
        s_megamanBlend = 0.0f;
    u32 t = static_cast<u32>(s_megamanBlend * 255.0f);
    u32 blend = ((((colour & 0xff00) * (0xff - t) + t * 0xff00) >> 8) & 0xff00) |
                ((((colour & 0xff00ff) * (0xff - t) + t * 0xff00ff) >> 8) & 0xff00ff) | 0xff000000;
    m_pQuickTime->ColourBl2DSprite(BlHash("critical_btn"), blend);
    m_pQuickTime->ColourBl2DSprite(BlHash("critical_btn_middle_down"), blend);
}

// 001a86ac
void EnemyHud::StartQuickTime()
{
    CHudElement* element = GetElement(BlHash("enemy_hud_quicktime"));
    element->Show();
    blSceneObject* scene = element->GetScene();
    scene->SetAnimState(blSceneObject::kBl2DAnimState0, BlHash("intro"), 1);
    scene->AddEventCallback(300, this, &EnemyHud::QuickTimeRunTicks, nullptr);
    m_touchQA = 0;
    scene->ShowBl2DSprite(BlHash("luck_bonus"), 0);
    m_pQuickTime->HideBl2DSprite(BlHash("critical_btn_middle_down"));
    m_pQuickTime->HideBl2DSprite(BlHash("critical_btn_down"));
    if (m_defensive == 0)
        blSingleton<blSoundManager>::Instance()->Play(BlHash("ZAMF_QuickTimeStart.wav"), 0, 0);
    else
        blSingleton<blSoundManager>::Instance()->Play(BlHash("ZAMF_DefensiveQT.wav"), 0, 0);
}

// 001a8870: after the intro the ticks run from a frame set by the quick time length.
void EnemyHud::QuickTimeRunTicks(blEvent* event)
{
    CHudElement* element = GetElement(BlHash("enemy_hud_quicktime"));
    element->Show();
    blSceneObject* scene = element->GetScene();
    scene->RemoveEventCallback(300, this, &EnemyHud::QuickTimeRunTicks);
    m_pQuickTime->AddEventCallback(100, this, &EnemyHud::OnTouchQA, nullptr);
    m_pQuickTime->AddEventCallback(0x65, this, &EnemyHud::OnTouchQA, nullptr);
    f32 start = static_cast<f32>(1.0 - static_cast<f64>(m_quickTime) / 2.0);
    scene->ClearAnimationQueue();
    scene->SetAnimState(blSceneObject::kBl2DAnimState0, BlHash("ambient"), 1);
    scene->GetBl2DInfo()->frame = static_cast<u32>(start * 61.0f);
    scene->AddEventCallback(300, blSingleton<zfCombatController>::Instance(),
        &zfCombatController::OnQuickTimeExpire, nullptr);
    scene->AddEventCallback(303, this, &EnemyHud::Megaman, nullptr);
}

// 001a8a48
void EnemyHud::EndQuickTime(blEvent* event)
{
    CHudElement* element = GetElement(BlHash("enemy_hud_quicktime"));
    element->Hide();
    element->GetScene()->RemoveEventCallback(300, this, &EnemyHud::QuickTimeRunTicks);
    element->GetScene()->AddEventCallback(303, this, &EnemyHud::Megaman, nullptr);
}

// 001a8af8
void EnemyHud::SetQuickTime(zamf::SQuickAction* action, int offensive)
{
    m_quickTime = action->time;
    BlStrCpy(m_unknown110, blSingleton<blStringManager>::Instance()->GetLocalizedString(action->description, 0x80),
        0x80);
    m_attackID = action->attackID;
    u32 colour = L_GetColourForAttackID(m_attackID);
    m_pQuickTime->ColourBl2DSprite(BlHash("tick"), colour);
    m_pQuickTime->ColourBl2DSprite(BlHash("critical_btn"), colour);
    m_pQuickTime->ColourBl2DSprite(BlHash("critical_btn_middle_down"), colour);
    m_pQuickTime->ColourBl2DSprite(BlHash("streak_effect"), colour);
    m_defensive = (offensive == 0);
}

// 001a9174: the belt buttons fan out on an arc.
void EnemyHud::CustomRollOutCallback(blEvent* event)
{
    f32 progress = static_cast<blTweenEvent*>(event)->m_progress;
    blGameObject* sender = static_cast<blGameObject*>(event->m_pSender);
    for (u32 i = 0; i < m_beltCount; i++) {
        if (m_belt[i] != sender)
            continue;
        f32 x = progress * -100.0f +
                BlSin((static_cast<f32>(i + 1) * 0.314159214f + 0.785398006f) * progress) * 160.0f;
        f32 y = ((static_cast<f32>(i) + 1.0f) * -65.0f - 15.0f) * progress;
        sender->SetX(x * static_cast<f32>(m_rollDirection));
        sender->SetY(y);
    }
}

// 001a92ac
void EnemyHud::CustomRollInCallback(blEvent* event)
{
    f32 progress = static_cast<blTweenEvent*>(event)->m_progress;
    blGameObject* sender = static_cast<blGameObject*>(event->m_pSender);
    for (u32 i = 0; i < m_beltCount; i++) {
        if (m_belt[i] != sender)
            continue;
        f32 x = (1.0f - progress) * -100.0f +
                BlSin((1.0f - progress) * (static_cast<f32>(i + 1) * 0.314159214f + 0.785398006f)) * 160.0f;
        f32 y = (1.0f - progress) * ((static_cast<f32>(i) + 1.0f) * -65.0f - 15.0f);
        sender->SetX(x * static_cast<f32>(m_rollDirection));
        sender->SetY(y);
    }
}

// 001a9408
void EnemyHud::RollOut()
{
    if (m_rolling != 0)
        return;
    m_rolling = 1;
    // the original passes an uninitialised vector for both ends; the custom callback ignores them.
    blVec2 unused = {0.0f, 0.0f};
    u32 i;
    for (i = 0; i < m_beltCount - 1; i++) {
        blSceneObject* button = m_belt[i];
        blTweener::blTweenObject* tween =
            blSingleton<blTweener>::Instance()->AddTween(button, 500, static_cast<blTweener::ETweenProgress_Style>(4));
        tween->TweenCustom(this, &EnemyHud::CustomRollOutCallback, unused, unused, nullptr);
        button->SetVisible(1);
    }
    blSceneObject* button = m_belt[i];
    blTweener::blTweenObject* tween =
        blSingleton<blTweener>::Instance()->AddTween(button, 500, static_cast<blTweener::ETweenProgress_Style>(4));
    tween->TweenCustom(this, &EnemyHud::CustomRollOutCallback, unused, unused, nullptr)
        ->WithCallback(this, &EnemyHud::OnRollOut, nullptr);
    button->SetVisible(1);
    PopulateBeltInfo();
}

// 001a957c
void EnemyHud::RollIn()
{
    if (m_rolling != 0)
        return;
    m_rolling = 1;
    blVec2 unused = {0.0f, 0.0f};
    u32 i;
    for (i = 0; i < m_beltCount - 1; i++) {
        blTweener::blTweenObject* tween = blSingleton<blTweener>::Instance()->AddTween(m_belt[i], 500,
            static_cast<blTweener::ETweenProgress_Style>(4));
        tween->TweenCustom(this, &EnemyHud::CustomRollInCallback, unused, unused, nullptr);
    }
    blTweener::blTweenObject* tween =
        blSingleton<blTweener>::Instance()->AddTween(m_belt[i], 500, static_cast<blTweener::ETweenProgress_Style>(4));
    tween->TweenCustom(this, &EnemyHud::CustomRollInCallback, unused, unused, nullptr)
        ->WithCallback(this, &EnemyHud::OnRollIn, nullptr);
}

// an ammo icon of types 1 to 7 named after the ammo loot, null for others.
static blSceneObject* L_CreateAmmoIcon(u32 type)
{
    const char* icon;
    const char* ammo;
    switch (type) {
    case 1:
        icon = "ammo_smallbullet";
        ammo = "pistol bullet";
        break;
    case 2:
        icon = "ammo_largebullet";
        ammo = "rifle bullet";
        break;
    case 3:
        icon = "ammo_shotgunshell";
        ammo = "shotgun shell";
        break;
    case 4:
        icon = "ammo_gas";
        ammo = "flamethrower ammo";
        break;
    case 5:
        icon = "ammo_battery";
        ammo = "battery ammo";
        break;
    case 6:
        icon = "ammo_arrow";
        ammo = "arrow ammo";
        break;
    case 7:
        icon = "ammo_rocket";
        ammo = "rocket ammo";
        break;
    default:
        return nullptr;
    }
    blSceneObject* sprite =
        blSceneObject::CreateAsSprite(BlHash(icon), kZAMF_DefaultMaterial, GetAtlasForDevice(kZAMF_ItemsAtlasName));
    sprite->SetUniqueID(BlHash(ammo));
    return sprite;
}

// places a belt icon: centred, y down for the items (flip), y up for the ammo.
static void L_PlaceBeltIcon(blSceneObject* icon, bool flipY, f32 height)
{
    f32 x = icon->GetWidth() / 2.0f;
    f32 y = flipY ? -icon->GetHeight() / 2.0f : icon->GetHeight() / 2.0f;
    icon->SetPosition(x, y);
    icon->SetAutoScale(1);
    blVec2 dims = {90.0f, height};
    icon->SetAutoScaleDims(dims);
}

// 001a2dfc: rebuilds the belt icons and counts: health and energy items, the ammo of the two weapons, repair.
void EnemyHud::PopulateBeltInfo()
{
    char text[0x100];
    DPlayer* player = blSingleton<EpisodeManager>::Instance()->GetPlayer();
    L_RecycleClone(m_clones[0], true);
    L_RecycleClone(m_clones[1], true);
    L_RecycleClone(m_clones[2], false);
    L_RecycleClone(m_clones[3], false);
    m_beltWeapons[0] = nullptr;
    m_beltWeapons[1] = nullptr;
    int ammoWeapons = 0;
    blLevelObject* weapon0 = player->GetEquippedWeapon(0);
    blLevelObject* weapon1 = player->GetEquippedWeapon(1);
    m_pOptions->HideBl2DSprite(BlHash("get_health_glow"));
    m_pOptions->HideBl2DSprite(BlHash("get_energy_glow"));
    m_pOptions->HideBl2DSprite(BlHash("get_ammo_glow"));
    m_pOptions->HideBl2DSprite(BlHash("get_ammo_2_glow"));
    m_pOptions->HideBl2DSprite(BlHash("get_health_frame_highlight"));
    m_pOptions->HideBl2DSprite(BlHash("get_energy_frame_highlight"));
    m_pOptions->HideBl2DSprite(BlHash("get_ammo_frame_highlight"));
    m_pOptions->HideBl2DSprite(BlHash("get_ammo_2_frame_highlight"));
    m_pOptions->HideBl2DSprite(BlHash("get_repair_frame_highlight"));
    m_pOptions->HideBl2DSprite(BlHash("health_marker"));
    m_pOptions->HideBl2DSprite(BlHash("energy_marker"));
    m_pOptions->HideBl2DSprite(BlHash("ammo_marker"));
    m_pOptions->HideBl2DSprite(BlHash("ammo_2_marker"));
    m_pOptions->HideBl2DSprite(BlHash("get_health_marker"));
    m_pOptions->HideBl2DSprite(BlHash("get_energy_marker"));
    m_pOptions->HideBl2DSprite(BlHash("get_ammo_marker"));
    m_pOptions->HideBl2DSprite(BlHash("get_ammo_2_marker"));
    WeaponComponent* component0 = nullptr;
    WeaponComponent* component1 = nullptr;
    blSceneObject* ammoIcon0 = nullptr;
    blSceneObject* ammoIcon1 = nullptr;
    if (weapon0 != nullptr) {
        component0 =
            static_cast<WeaponComponent*>(player->GetEquippedWeapon(0)->GetComponent(kWeaponComponent_Name));
        if (component0->m_ammoType != 0) {
            ammoWeapons = 1;
            ammoIcon0 = L_CreateAmmoIcon(component0->m_ammoType);
        }
    }
    if (weapon1 != nullptr) {
        component1 =
            static_cast<WeaponComponent*>(player->GetEquippedWeapon(1)->GetComponent(kWeaponComponent_Name));
        if (component1->m_ammoType != 0) {
            ammoWeapons++;
            ammoIcon1 = L_CreateAmmoIcon(component1->m_ammoType);
        }
    }
    bool worn;
    if (player->GetShownWeapon() == nullptr)
        worn = true;
    else if (player->GetInventory()->GetItemData(player->GetShownWeapon())->durability < 10.0f)
        worn = true;
    else
        worn = false;
    if (worn)
        m_unknown5C->SetFade(0.5f);
    else
        m_unknown5C->SetFade(0.0f);

    blMutableArray<DPlayer::SBasicItemInfo>* items = &player->GetHealthItems();
    for (u32 i = 0; i < items->GetNumItems(); i++) {
        if ((*items)[i].count == 0)
            continue;
        blLevelObject* loot = blSingleton<ObjectFactory>::Instance()->CreateLoot((*items)[i].lootID, 0);
        if (loot != nullptr) {
            m_clones[1] = loot == nullptr ? nullptr : loot->GetSceneObject();
            L_PlaceBeltIcon(m_clones[1], true, 75.0f);
            loot->SetLocked();
        }
        BlStrPrintf(__FILE__, __LINE__, text, 0x20, "%u", (*items)[i].count);
        m_beltTexts[0]->SetText(text, 0x20, __FILE__, __LINE__);
        break;
    }
    items = &player->GetEnergyItems();
    for (u32 i = 0; i < items->GetNumItems(); i++) {
        if ((*items)[i].count == 0)
            continue;
        blLevelObject* loot = blSingleton<ObjectFactory>::Instance()->CreateLoot((*items)[i].lootID, 0);
        if (loot != nullptr) {
            m_clones[0] = loot == nullptr ? nullptr : loot->GetSceneObject();
            if (m_clones[0] != nullptr)
                L_PlaceBeltIcon(m_clones[0], true, 75.0f);
            loot->SetLocked();
        }
        BlStrPrintf(__FILE__, __LINE__, text, 0x20, "%u", (*items)[i].count);
        m_beltTexts[1]->SetText(text, 0x20, __FILE__, __LINE__);
        break;
    }

    items = &player->GetAmmoItems();
    m_clones[2] = nullptr;
    m_clones[3] = nullptr;
    m_beltSize = ammoWeapons;
    u32 healthMarker = BlHash("health_marker");
    u32 energyMarker = BlHash("energy_marker");
    u32 ammoMarker = BlHash("ammo_marker");
    u32 ammo2Marker = BlHash("ammo_2_marker");
    if (ammoWeapons == 2) {
        m_clones[2] = ammoIcon0;
        f32 x = m_clones[2]->GetWidth() / 2.0f;
        m_clones[2]->SetPosition(x, m_clones[2]->GetHeight() / 2.0f);
        m_beltWeapons[0] = weapon0;
        m_clones[2]->SetAutoScale(1);
        blVec2 dims = {90.0f, 50.0f};
        m_clones[2]->SetAutoScaleDims(dims);
        m_clones[3] = ammoIcon1;
        x = m_clones[3]->GetWidth() / 2.0f;
        m_clones[3]->SetPosition(x, m_clones[3]->GetHeight() / 2.0f);
        m_beltWeapons[1] = weapon1;
        m_clones[3]->SetAutoScale(1);
        m_clones[3]->SetAutoScaleDims(dims);
        for (u32 i = 0; i < items->GetNumItems(); i++) {
            if ((*items)[i].type == component0->m_ammoType) {
                if ((*items)[i].count != 0 || player->GetInventory()->GetItemData(weapon0)->ammo != 0) {
                    BlStrPrintf(__FILE__, __LINE__, text, 0x20, "%u/%u",
                        player->GetInventory()->GetItemData(weapon0)->ammo, (*items)[i].count);
                    m_beltTexts[2]->SetText(text, 0x20, __FILE__, __LINE__);
                } else {
                    BlStrPrintf(__FILE__, __LINE__, text, 0x20,
                        blSingleton<blStringManager>::Instance()->GetLocalizedString("GET", 0x81));
                    ammoMarker = BlHash("get_ammo_marker");
                    m_pOptions->ShowBl2DSprite(BlHash("get_ammo_glow"), 0);
                    m_pOptions->ShowBl2DSprite(BlHash("get_ammo_frame_highlight"), 0);
                    m_beltTexts[2]->SetText(text, 0x20, __FILE__, __LINE__);
                }
            }
            if ((*items)[i].type == component1->m_ammoType) {
                if ((*items)[i].count != 0 || player->GetInventory()->GetItemData(weapon1)->ammo != 0) {
                    BlStrPrintf(__FILE__, __LINE__, text, 0x20, "%u/%u",
                        player->GetInventory()->GetItemData(weapon1)->ammo, (*items)[i].count);
                    m_beltTexts[3]->SetText(text, 0x20, __FILE__, __LINE__);
                } else {
                    BlStrPrintf(__FILE__, __LINE__, text, 0x20,
                        blSingleton<blStringManager>::Instance()->GetLocalizedString("GET", 0x81));
                    ammo2Marker = BlHash("get_ammo_2_marker");
                    m_pOptions->ShowBl2DSprite(BlHash("get_ammo_2_glow"), 0);
                    m_pOptions->ShowBl2DSprite(BlHash("get_ammo_2_frame_highlight"), 0);
                    m_beltTexts[3]->SetText(text, 0x20, __FILE__, __LINE__);
                }
            }
        }
    } else if (ammoWeapons == 1 && ammoIcon0 != nullptr) {
        m_clones[2] = ammoIcon0;
        m_beltWeapons[0] = weapon0;
        m_clones[2]->SetAutoScale(1);
        f32 x = m_clones[2]->GetWidth() / 2.0f;
        m_clones[2]->SetPosition(x, m_clones[2]->GetHeight() / 2.0f);
        blVec2 dims = {90.0f, 50.0f};
        m_clones[2]->SetAutoScaleDims(dims);
        for (u32 i = 0; i < items->GetNumItems(); i++) {
            if ((*items)[i].type != component0->m_ammoType)
                continue;
            if ((*items)[i].count != 0 || player->GetInventory()->GetItemData(weapon0)->ammo != 0) {
                BlStrPrintf(__FILE__, __LINE__, text, 0x20, "%u/%u",
                    player->GetInventory()->GetItemData(weapon0)->ammo, (*items)[i].count);
                m_beltTexts[2]->SetText(blSingleton<blStringManager>::Instance()->GetLocalizedString(text, 0x20), 0x20,
                    __FILE__, __LINE__);
            } else {
                BlStrPrintf(__FILE__, __LINE__, text, 0x20,
                    blSingleton<blStringManager>::Instance()->GetLocalizedString("GET", 0x81));
                ammoMarker = BlHash("get_ammo_marker");
                m_pOptions->ShowBl2DSprite(BlHash("get_ammo_glow"), 0);
                m_pOptions->ShowBl2DSprite(BlHash("get_ammo_frame_highlight"), 0);
                m_beltTexts[2]->SetText(text, 0x20, __FILE__, __LINE__);
            }
            break;
        }
    } else if (ammoWeapons == 1) {
        m_clones[2] = ammoIcon1;
        m_beltWeapons[0] = weapon1;
        f32 x = m_clones[2]->GetWidth() / 2.0f;
        m_clones[2]->SetPosition(x, m_clones[2]->GetHeight() / 2.0f);
        m_clones[2]->SetAutoScale(1);
        blVec2 dims = {90.0f, 50.0f};
        m_clones[2]->SetAutoScaleDims(dims);
        for (u32 i = 0; i < items->GetNumItems(); i++) {
            if ((*items)[i].type != component1->m_ammoType)
                continue;
            if ((*items)[i].count != 0 || player->GetInventory()->GetItemData(weapon1)->ammo != 0) {
                BlStrPrintf(__FILE__, __LINE__, text, 0x20, "%u/%u",
                    player->GetInventory()->GetItemData(weapon1)->ammo, (*items)[i].count);
                m_beltTexts[2]->SetText(text, 0x20, __FILE__, __LINE__);
            } else {
                BlStrPrintf(__FILE__, __LINE__, text, 0x20, "GET");
                ammoMarker = BlHash("get_ammo_marker");
                m_pOptions->ShowBl2DSprite(BlHash("get_ammo_glow"), 0);
                m_pOptions->ShowBl2DSprite(BlHash("get_ammo_frame_highlight"), 0);
                m_beltTexts[2]->SetText(text, 0x20, __FILE__, __LINE__);
            }
            break;
        }
    } else {
        m_beltSize = 0;
    }

    if (m_clones[1] == nullptr) {
        m_clones[1] = blSceneObject::CreateAsSprite(BlHash("health_heart"), kZAMF_DefaultMaterial,
            GetAtlasForDevice(kZAMF_UIAtlasName));
        f32 x = m_clones[1]->GetWidth() / 2.0f;
        m_clones[1]->SetPosition(x, -m_clones[1]->GetHeight() / 2.0f);
        m_clones[1]->FlipY();
        healthMarker = BlHash("get_health_marker");
        m_pOptions->ShowBl2DSprite(BlHash("get_health_glow"), 0);
        m_pOptions->ShowBl2DSprite(BlHash("get_health_frame_highlight"), 0);
        m_beltTexts[0]->SetText(blSingleton<blStringManager>::Instance()->GetLocalizedString("GET", 0x81), 0x20,
            __FILE__, __LINE__);
        bool poor;
        if (m_clones[1] == nullptr || *blSingleton<EpisodeManager>::Instance()->GetCurrentGold() > 4)
            poor = false;
        else
            poor = true;
        if (poor)
            m_clones[1]->SetFade(0.5f);
    }
    if (m_clones[0] == nullptr) {
        m_clones[0] = blSceneObject::CreateAsSprite(BlHash("energy_icon_large"), kZAMF_DefaultMaterial,
            GetAtlasForDevice(kZAMF_UIAtlasName));
        f32 x = m_clones[0]->GetWidth() / 2.0f;
        m_clones[0]->SetPosition(x, -m_clones[0]->GetHeight() / 2.0f);
        m_clones[0]->FlipY();
        // the original shows the health marker here.
        m_pOptions->ShowBl2DSprite(healthMarker, 0);
        energyMarker = BlHash("get_energy_marker");
        m_pOptions->ShowBl2DSprite(BlHash("get_energy_glow"), 0);
        m_pOptions->ShowBl2DSprite(BlHash("get_energy_frame_highlight"), 0);
        m_beltTexts[1]->SetText(blSingleton<blStringManager>::Instance()->GetLocalizedString("GET", 0x81), 0x20,
            __FILE__, __LINE__);
    }
    if (m_clones[1] != nullptr) {
        blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(m_pOptions, healthMarker, m_clones[1]);
        m_pOptions->ShowBl2DSprite(healthMarker, 0);
        m_clones[1]->SetRenderDepth(static_cast<blSceneObject::ERenderDepth_Level>(3));
    }
    if (m_clones[0] != nullptr) {
        m_clones[0]->SetRenderDepth(static_cast<blSceneObject::ERenderDepth_Level>(3));
        blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(m_pOptions, energyMarker, m_clones[0]);
        m_pOptions->ShowBl2DSprite(energyMarker, 0);
    }
    if (m_clones[2] != nullptr) {
        m_clones[2]->SetRenderDepth(static_cast<blSceneObject::ERenderDepth_Level>(3));
        blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(m_pOptions, ammoMarker, m_clones[2]);
        m_pOptions->ShowBl2DSprite(ammoMarker, 0);
    }
    if (m_clones[3] != nullptr) {
        // the original sets the first ammo icon's depth again.
        m_clones[2]->SetRenderDepth(static_cast<blSceneObject::ERenderDepth_Level>(3));
        blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(m_pOptions, ammo2Marker, m_clones[3]);
        m_pOptions->ShowBl2DSprite(ammo2Marker, 0);
    }
    if (player->GetShownWeapon() == nullptr)
        worn = true;
    else if (player->GetInventory()->GetItemData(player->GetShownWeapon())->durability < 10.0f)
        worn = true;
    else
        worn = false;
    if (worn) {
        m_unknown5C->SetFade(0.5f);
    } else if (m_unknown5C != nullptr) {
        blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(m_pOptions, BlHash("repair_marker"),
            m_unknown5C);
        m_pOptions->ShowBl2DSprite(BlHash("repair_marker"), 0);
    }
}

// 001a4a30: the tutorial check is empty in the original.
void EnemyHud::OnToggleBelt(blEvent* event)
{
    blSingleton<EpisodeManager>::Instance()->IsTutorialEpisode();
    bool disabled;
    if (BlWeb_RemoteConstUIntVal(blSingleton<blNetworkManager>::Instance()->GetWebInterface(),
            BlHash("action_pouch_disable"), 0) != 0) {
        disabled = true;
    } else if (BlWeb_RemoteConstUIntVal(blSingleton<blNetworkManager>::Instance()->GetWebInterface(),
                   BlHash("action_pouch_non_english_disable"), 0) != 0
        && BlStrCmp(BlGetDeviceLanguage(), "en") != 0) {
        disabled = true;
    } else {
        disabled = false;
    }
    if (disabled || m_pOptions->IsAnimationQueued())
        return;
    if (m_beltOpen == 0) {
        // 0039c884
        static const blVec2 s_zero = {0.0f, 0.0f};
        m_pOptions->AdjustBounds(0.0f, 0.0f);
        m_pOptions->OffsetBounds(s_zero);
        PopulateBeltInfo();
        if (m_beltSize == 1) {
            m_pOptions->SetAnimState(blSceneObject::kBl2DAnimState1, BlHash("4_bar_get_item_bounce_anim"), 0);
            m_pOptions->QueueAnimation(BlHash("4_bar_expand_anim"), 0, 1, blSceneObject::kBl2DAnimState0, 0xffffffff);
        } else if (m_beltSize == 2) {
            m_pOptions->SetAnimState(blSceneObject::kBl2DAnimState1, BlHash("5_bar_get_item_bounce_anim"), 0);
            m_pOptions->QueueAnimation(BlHash("5_bar_expand_anim"), 0, 1, blSceneObject::kBl2DAnimState0, 0xffffffff);
        } else {
            m_pOptions->SetAnimState(blSceneObject::kBl2DAnimState1, BlHash("3_bar_get_item_bounce_anim"), 0);
            m_pOptions->QueueAnimation(BlHash("3_bar_expand_anim"), 0, 1, blSceneObject::kBl2DAnimState0, 0xffffffff);
        }
        m_beltOpen = 1;
    } else {
        blVec2 offset = {0.0f, 0.0f};
        offset.x = offset.x - m_pOptions->GetWidth() / 2.0f;
        m_pOptions->AdjustBounds(-m_pOptions->GetWidth() * 0.75f, 0.0f);
        m_pOptions->OffsetBounds(offset);
        m_pOptions->SetAnimState(blSceneObject::kBl2DAnimState1, BlHash("bar_closed"), 0);
        if (m_beltSize == 1)
            m_pOptions->QueueAnimation(BlHash("4_bar_closing_anim"), 0, 1, blSceneObject::kBl2DAnimState0, 0xffffffff);
        else if (m_beltSize == 2)
            m_pOptions->QueueAnimation(BlHash("5_bar_closing_anim"), 0, 1, blSceneObject::kBl2DAnimState0, 0xffffffff);
        else
            m_pOptions->QueueAnimation(BlHash("3_bar_closing_anim"), 0, 1, blSceneObject::kBl2DAnimState0, 0xffffffff);
        m_beltOpen = 0;
    }
}

// 001a4e6c: the belt buttons: 1 health, 2 the store item, 3 and 4 ammo, 5 repair. a used item may stagger the
// enemy once the belt was used before.
void EnemyHud::OnTouchBeltButton(blEvent* event)
{
    if (blSingleton<zfCombatController>::Instance()->IsActive() == 0)
        return;
    if (blSingleton<zfCombatController>::Instance()->IsBusy() != 0)
        return;
    if (blSingleton<EpisodeManager>::Instance()->IsTutorialEpisode() != 0)
        return;
    bool disabled;
    if (BlWeb_RemoteConstUIntVal(blSingleton<blNetworkManager>::Instance()->GetWebInterface(),
            BlHash("action_pouch_disable"), 0) != 0) {
        disabled = true;
    } else if (BlWeb_RemoteConstUIntVal(blSingleton<blNetworkManager>::Instance()->GetWebInterface(),
                   BlHash("action_pouch_non_english_disable"), 0) != 0
        && BlStrCmp(BlGetDeviceLanguage(), "en") != 0) {
        disabled = true;
    } else {
        disabled = false;
    }
    if (disabled)
        return;
    DPlayer* player = blSingleton<EpisodeManager>::Instance()->GetPlayer();
    uintptr_t button = reinterpret_cast<uintptr_t>(event->m_pUserData);
    if (player == nullptr) {
        PopulateBeltInfo();
        return;
    }
    if (button == 2) {
        if (m_clones[0] != nullptr) {
            if (m_clones[0]->GetLevelObject() == nullptr) {
                blEvent storeEvent;
                storeEvent.m_pUserData = reinterpret_cast<void*>(2);
                blSingleton<IAPStateNew>::Instance()->SetPurchaseCallback(0, 0, this, &EnemyHud::StoreReturn,
                    nullptr);
                blSingleton<EpisodeManager>::Instance()->OpenInAppStore(&storeEvent);
                blSingleton<zfCombatController>::Instance()->EnterStore();
            } else {
                blLevelObject* item = static_cast<blLevelObject*>(
                    player->GetInventory()->GetItemWithID(static_cast<blLevelObject*>(m_clones[0]->GetLevelObject())->GetLootID(), 0));
                if (player->UseItem(item) != 0) {
                    if (m_unknown54 != 0 && BlRandom_NextUInt(0, 99) < 0x5a)
                        m_pEnemy->Stagger();
                    blSingleton<zfCombatController>::Instance()->PerformAction();
                    player->GetSceneObject()->AddEventCallback(302, blSingleton<zfCombatController>::Instance(),
                        &zfCombatController::OnPlayerAttackEnd, nullptr);
                    m_unknown54 = 1;
                }
            }
        }
    } else if (button == 1) {
        u32 maxHealth = player->GetAttributeValue(ICharacter::kAttributeMaxHealth);
        bool needed;
        if (m_clones[1] == nullptr || maxHealth <= static_cast<u32>(player->GetAttributeValue(
                                                      ICharacter::kAttributeHealth)))
            needed = false;
        else
            needed = true;
        if (needed) {
            if (m_clones[1]->GetLevelObject() == nullptr) {
                u32 cost = blSingleton<EpisodeManager>::Instance()->GetConfigTable().values[0x484 / 4];
                blPopup::PopUpInformation info;
                BlStrPrintf(__FILE__, __LINE__, info.title, 0x80,
                    blSingleton<blStringManager>::Instance()->GetLocalizedString("Restore Full Health!", 0x81));
                BlStrPrintf(__FILE__, __LINE__, info.text, 0x100,
                    blSingleton<blStringManager>::Instance()->GetLocalizedString(
                        "Would you like to restore to full health for %u gold?", 0x81),
                    cost);
                info.currency1 = BlHash("gold");
                info.cost1 = cost;
                blPopup::SetOption1Callback(&info, this, &EnemyHud::TryBuyHealth, nullptr);
                blPopup::SetOption2Callback(&info, this, &EnemyHud::TryBuyHealth, nullptr);
                blSingleton<blPopup>::Instance()->ShowPopup(static_cast<blPopup::EPopUpType>(2), &info);
            } else {
                blLevelObject* item = static_cast<blLevelObject*>(
                    player->GetInventory()->GetItemWithID(static_cast<blLevelObject*>(m_clones[1]->GetLevelObject())->GetLootID(), 0));
                if (player->UseItem(item) != 0) {
                    if (m_unknown54 != 0 && BlRandom_NextUInt(0, 99) < 0x5a)
                        m_pEnemy->Stagger();
                    blSingleton<zfCombatController>::Instance()->PerformAction();
                    player->GetSceneObject()->AddEventCallback(302, blSingleton<zfCombatController>::Instance(),
                        &zfCombatController::OnPlayerAttackEnd, nullptr);
                    m_unknown54 = 1;
                }
            }
        } else if (maxHealth <= static_cast<u32>(player->GetAttributeValue(ICharacter::kAttributeHealth))) {
            blSingleton<blPopup>::Instance()->ShowOKPopup(
                blSingleton<blStringManager>::Instance()->GetLocalizedString("Full Health", 0x81),
                blSingleton<blStringManager>::Instance()->GetLocalizedString("You don't need health right now!", 0x81));
        }
    } else if (button == 3 || button == 4) {
        // the two ammo slots differ in their config words, the item name (raw for 3, localized for 4) and the
        // option order.
        int slot = button - 3;
        blSceneObject* icon = m_clones[2 + slot];
        if (icon != nullptr) {
            u32 id = icon->GetUniqueID();
            if (player->GetInventory()->GetItemWithID(id, 0) == nullptr) {
                u32 cost = blSingleton<EpisodeManager>::Instance()->GetConfigTable().values[0x488 / 4];
                u32 amount = blSingleton<EpisodeManager>::Instance()->GetConfigTable().values[0x48c / 4];
                if (blSingleton<LocationManager>::Instance()->GetItemInfo(id).rest[0] == 7) {
                    cost = blSingleton<EpisodeManager>::Instance()->GetConfigTable().values[0x498 / 4];
                    amount = blSingleton<EpisodeManager>::Instance()->GetConfigTable().values[0x49c / 4];
                }
                const char* weaponName = L_GetItemTypeName(m_beltWeapons[slot]);
                blPopup::PopUpInformation info;
                BlStrPrintf(__FILE__, __LINE__, info.title, 0x80,
                    blSingleton<blStringManager>::Instance()->GetLocalizedString("Get Ammo!", 0x81));
                const char* format = blSingleton<blStringManager>::Instance()->GetLocalizedString(
                    "Would you like to purchase %u %s for %u gold and Refill your %s?", 0x81);
                if (slot == 0) {
                    zamf::SItem item = blSingleton<LocationManager>::Instance()->GetItemInfo(id);
                    BlStrPrintf(__FILE__, __LINE__, info.text, 0x100, format, amount, item.name, cost,
                        blSingleton<blStringManager>::Instance()->GetLocalizedString(weaponName, 0x81));
                } else {
                    zamf::SItem item = blSingleton<LocationManager>::Instance()->GetItemInfo(id);
                    const char* itemName = blSingleton<blStringManager>::Instance()->GetLocalizedString(item.name, 0x81);
                    BlStrPrintf(__FILE__, __LINE__, info.text, 0x100, format, amount, itemName, cost,
                        blSingleton<blStringManager>::Instance()->GetLocalizedString(weaponName, 0x81));
                }
                info.currency1 = BlHash("gold");
                info.cost1 = cost;
                m_ammoItem = id;
                m_pAmmoWeapon = m_beltWeapons[slot];
                if (slot == 0) {
                    blPopup::SetOption1Callback(&info, this, &EnemyHud::TryBuyAmmo, nullptr);
                    blPopup::SetOption2Callback(&info, this, &EnemyHud::TryBuyAmmo, nullptr);
                } else {
                    blPopup::SetOption2Callback(&info, this, &EnemyHud::TryBuyAmmo, nullptr);
                    blPopup::SetOption1Callback(&info, this, &EnemyHud::TryBuyAmmo, nullptr);
                }
                blSingleton<blPopup>::Instance()->ShowPopup(static_cast<blPopup::EPopUpType>(2), &info);
            } else if (player->ReloadWeapon(m_beltWeapons[slot]) != 0) {
                blSingleton<zfCombatController>::Instance()->PerformAction();
                player->GetSceneObject()->AddEventCallback(302, blSingleton<zfCombatController>::Instance(),
                    &zfCombatController::OnPlayerAttackEnd, nullptr);
            }
        }
    } else if (button == 5) {
        m_unknown5C->SetFade(0.0f);
        bool worn;
        if (player->GetShownWeapon() == nullptr)
            worn = true;
        else if (player->GetInventory()->GetItemData(player->GetShownWeapon())->durability < 5.0f)
            worn = true;
        else
            worn = false;
        if (worn) {
            m_unknown5C->SetFade(0.5f);
            return;
        }
        if (player->GetShownWeapon() != nullptr) {
            const char* weaponName = L_GetItemTypeName(player->GetShownWeapon());
            u32 halfCost = blSingleton<EpisodeManager>::Instance()->GetConfigTable().values[0x490 / 4];
            u32 fullCost = blSingleton<EpisodeManager>::Instance()->GetConfigTable().values[0x494 / 4];
            f32 durability = player->GetInventory()->GetItemData(player->GetShownWeapon())->durability;
            u32 cost = durability < static_cast<f32>(player->GetInventory()->GetItemData(
                                         player->GetShownWeapon())->maxDurability >> 1)
                ? halfCost
                : fullCost;
            blPopup::PopUpInformation info;
            BlStrPrintf(__FILE__, __LINE__, info.title, 0x80,
                blSingleton<blStringManager>::Instance()->GetLocalizedString("Repair Weapon!", 0x81));
            BlStrPrintf(__FILE__, __LINE__, info.text, 0x100,
                blSingleton<blStringManager>::Instance()->GetLocalizedString(
                    "Would you like to fully repair %s for %u gold", 0x81),
                blSingleton<blStringManager>::Instance()->GetLocalizedString(weaponName, 0x81), cost);
            info.currency1 = BlHash("gold");
            info.cost1 = cost;
            blPopup::SetOption2Callback(&info, player, &DPlayer::TryRepairPurchase, nullptr);
            blPopup::SetOption1Callback(&info, player, &DPlayer::TryRepairPurchase, nullptr);
            blSingleton<blPopup>::Instance()->ShowPopup(static_cast<blPopup::EPopUpType>(2), &info);
        }
    }
    PopulateBeltInfo();
}

// 001a5f0c: refills the player's health for gold.
void EnemyHud::TryBuyHealth(blEvent* event)
{
    DPlayer* player = blSingleton<EpisodeManager>::Instance()->GetPlayer();
    if (player == nullptr)
        return;
    u32 cost = blSingleton<EpisodeManager>::Instance()->GetConfigTable().values[0x484 / 4];
    if (player->CanSpend(0, cost) != 0) {
        player->ModifyAttribute(ICharacter::kAttributeHealth, player->GetAttributeValue(ICharacter::kAttributeMaxHealth),
            0);
        player->GetSceneObject()->QueueAnimation(BlHash("heal"), 0, 1, blSceneObject::kBl2DAnimState0, 0xffffffff);
        player->Spend(0, cost);
        return;
    }
    blPopup::PopUpInformation info;
    BlStrPrintf(__FILE__, __LINE__, info.text, 0x204,
        blSingleton<blStringManager>::Instance()->GetString(BlHash("not_enough_currency_body")),
        blSingleton<blStringManager>::Instance()->GetLocalizedString("gold", 0x81));
    BlStrCpy(info.title, blSingleton<blStringManager>::Instance()->GetString(BlHash("not_enough_currency_title")), 0x80);
    blSingleton<IAPStateNew>::Instance()->SetPurchaseCallback(0, 0, this, &EnemyHud::Dummy, nullptr);
    blPopup::SetOption1Callback(&info, blSingleton<EpisodeManager>::Instance(), &EpisodeManager::OpenInAppStore,
        nullptr);
    blPopup::SetOption2Callback(&info, blSingleton<EpisodeManager>::Instance(), &EpisodeManager::OpenInAppStore,
        nullptr);
    blSingleton<blPopup>::Instance()->ShowPopup(static_cast<blPopup::EPopUpType>(0xc), &info);
}

// 001a61f8: buys a clip for the belt's weapon and reloads it; a reload costs the enemy a stagger.
void EnemyHud::TryBuyAmmo(blEvent* event)
{
    DPlayer* player = blSingleton<EpisodeManager>::Instance()->GetPlayer();
    if (player == nullptr)
        return;
    u32 cost = blSingleton<EpisodeManager>::Instance()->GetConfigTable().values[0x488 / 4];
    u32 amount = blSingleton<EpisodeManager>::Instance()->GetConfigTable().values[0x48c / 4];
    zamf::SItem item = blSingleton<LocationManager>::Instance()->GetItemInfo(m_ammoItem);
    if (item.rest[0] == 7) {
        cost = blSingleton<EpisodeManager>::Instance()->GetConfigTable().values[0x498 / 4];
        amount = blSingleton<EpisodeManager>::Instance()->GetConfigTable().values[0x49c / 4];
    }
    if (player->CanSpend(0, cost) == 0) {
        blPopup::PopUpInformation info;
        BlStrPrintf(__FILE__, __LINE__, info.text, 0x204,
            blSingleton<blStringManager>::Instance()->GetString(BlHash("not_enough_currency_body")),
            blSingleton<blStringManager>::Instance()->GetLocalizedString("gold", 0x81));
        BlStrCpy(info.title, blSingleton<blStringManager>::Instance()->GetString(BlHash("not_enough_currency_title")),
            0x80);
        blSingleton<IAPStateNew>::Instance()->SetPurchaseCallback(0, 0, this, &EnemyHud::Dummy, nullptr);
        blPopup::SetOption1Callback(&info, blSingleton<EpisodeManager>::Instance(), &EpisodeManager::OpenInAppStore,
            nullptr);
        blPopup::SetOption2Callback(&info, blSingleton<EpisodeManager>::Instance(), &EpisodeManager::OpenInAppStore,
            nullptr);
        blSingleton<blPopup>::Instance()->ShowPopup(static_cast<blPopup::EPopUpType>(0xc), &info);
        return;
    }
    Inventory::SInventoryItem* data = player->GetInventory()->GetItemData(m_pAmmoWeapon);
    if (data == nullptr)
        return;
    blLevelObject* loot = blSingleton<ObjectFactory>::Instance()->CreateLoot(m_ammoItem, 0);
    if (loot == nullptr)
        return;
    blSingleton<LocationManager>::Instance()->GetWeaponInfo(data->id);
    if (player->GetInventory()->AddItem(loot, amount, 1) == 0) {
        blSingleton<blPopup>::Instance()->ShowOKPopup(
            blSingleton<blStringManager>::Instance()->GetString(BlHash("inventory_full_title")),
            blSingleton<blStringManager>::Instance()->GetString(BlHash("inventory_full_body")));
    } else {
        player->Spend(0, cost);
        int offhand = player->GetEquippedWeapon(0) != m_pAmmoWeapon;
        if (player->ReloadWeapon(static_cast<DPlayer::EPlayerEquip_Type>(offhand)) != 0) {
            m_pEnemy->Stagger();
            blSingleton<zfCombatController>::Instance()->PerformAction();
            player->GetSceneObject()->AddEventCallback(302, blSingleton<zfCombatController>::Instance(),
                &zfCombatController::OnPlayerAttackEnd, nullptr);
        }
    }
    PopulateBeltInfo();
}

// 0040e7dc: the enemy's last x.
static f32 s_lastEnemyX;

// 0019f6b0: follows the enemy; while it stands still and its root motion moves, the hud stays put.
void EnemyHud::UpdatePosition()
{
    if (m_pEnemy == nullptr)
        return;
    CharacterBase* character = m_pEnemy->As<CharacterBase>(nullptr);
    blVec2 pos = character->GetSceneObject()->GetWorldPos(1);
    blSceneObject* object = character->GetSceneObject();
    blGameObject* parent = m_pParent->GetNode()->GetParentNode()->GetObject();
    f32 rootOffset = object->GetLinearRootMotionOffset();
    if (!BlFloatEqu(pos.x, s_lastEnemyX, 1.0f)) {
        pos = character->GetSceneObject()->GetWorldPos(1);
        if (!BlFloatEqu(pos.x, s_lastEnemyX, 1.0f)) {
            s_lastEnemyX = pos.x;
            if (BlFloatEqu(rootOffset, 0.0f, 10.0f))
                return;
        }
    }
    pos.x = pos.x + rootOffset;
    blVec2 offset = {0.0f, 170.0f};
    offset.x = static_cast<f32>(m_rollDirection) * 175.0f;
    blVec2 hud;
    hud.x = pos.x - parent->GetRealWidth() * 0.5f + offset.x;
    hud.y = parent->GetRealHeight() * 0.5f - pos.y - offset.y;
    m_pParent->SetPosition(hud.x, hud.y);
    m_pQuickTime->SetPosition(static_cast<f32>(-m_rollDirection * m_defensive * 366) - offset.x,
        -(offset.y + 105.0f));
}

// one weakness icon: an unknown element returns false (the original leaves the loop).
static bool L_MakeWeakIcon(blSceneObject*& icon, u32 type)
{
    const char* sprite;
    const char* colour;
    if (type == BlHash("fire")) {
        sprite = "attack_icon_flame_wep";
        colour = "ff7a38";
    } else if (type == BlHash("electric")) {
        sprite = "attack_icon_electrical_wep";
        colour = "70e9ff";
    } else if (type == BlHash("poison")) {
        sprite = "attack_icon_poison_wep";
        colour = "43e9b0";
    } else if (type == BlHash("frost")) {
        sprite = "attack_icon_ice_wep";
        colour = "ffffffff";
    } else if (type == BlHash("normal")) {
        sprite = "attack_icon_melee_wep";
        colour = "ffea00";
    } else {
        return false;
    }
    icon = blSceneObject::CreateAsSprite(BlHash(sprite), kZAMF_UIMaterial, GetAtlasForDevice(kZAMF_UIAtlasName));
    icon->SetColour(BlColour_FromHexString(colour), 0xffffffff);
    return true;
}

// 0019fb18: a null enemy clears the plate. right is the side the enemy stands on.
void EnemyHud::SetEnemy(DEnemy* enemy, int right)
{
    if (enemy == nullptr && m_pEnemy == nullptr)
        return;
    m_pEnemy = enemy;
    if (m_pEnemy == nullptr) {
        blRect bounds =
            m_pPlate->GetSpriteBounds(BlHash("enemy_health_crop_marker"), GetHudSceneBatchLoaderForDevice());
        static_cast<CProgressBarHudElement<int>*>(GetElement(BlHash("enemy_hud_health_bar")))
            ->SetUpProgress(static_cast<bloo::CProgressBarHudElement::EProgress_Style>(0), bounds, nullptr, 0);
        static_cast<CObservingHudElement<char*>*>(GetElement(BlHash("enemy_hud_desc_text")))->SetObservedData(nullptr);
        static_cast<CObservingHudElement<int>*>(GetElement(BlHash("enemy_hud_lvl_text")))->SetObservedData(nullptr);
        static_cast<CObservingHudElement<int>*>(GetElement(BlHash("enemy_hud_current_health_text")))
            ->SetObservedData(nullptr);
        return;
    }
    m_rollDirection = right == 0 ? -1 : 1;
    CharacterBase* character = m_pEnemy->As<CharacterBase>(nullptr);
    blSingleton<EpisodeManager>::Instance()->GetCurrentScene()->GetNode()->AddChild(m_pParent);
    IGame::GetGrandParent()->GetNode()->AddChild(m_pBubble);
    blVec2 pos = character->GetSceneObject()->GetWorldPos(0);
    blSceneObject* object = character->GetSceneObject();
    blGameObject* parent = m_pParent->GetNode()->GetParentNode()->GetObject();
    m_unknown54 = 0;
    if (m_pEnemy->GetEnemyDefinition()->bossRegen == 0) {
        m_pPlate->ShowBl2DSprite(BlHash("normal_plate"), 0);
        m_pPlate->HideBl2DSprite(BlHash("boss_plate"));
    } else {
        m_pPlate->HideBl2DSprite(BlHash("normal_plate"));
        m_pPlate->ShowBl2DSprite(BlHash("boss_plate"), 0);
        blSingleton<EpisodeManager>::Instance()->ChooseAmbientAudio(0, 1);
    }
    pos.x = pos.x - parent->GetRealWidth() / 2.0f;
    pos.y = pos.y - parent->GetRealHeight() / 2.0f;

    blVec2 bubble = {0.0f, 0.0f};
    bubble.y = bubble.y + m_pBubble->GetRealHeight() / 2.0f;
    bubble.x = bubble.x + m_pBubble->GetRealWidth() / 2.0f;
    if (right == 0) {
        if (!m_pBubble->IsFlippedX())
            m_pBubble->FlipX();
        bubble.x = bubble.x + static_cast<f32>(BlGraphics_GetScreenWidth());
        bubble.x = bubble.x - m_pBubble->GetRealWidth();
    } else {
        if (m_pBubble->IsFlippedX())
            m_pBubble->FlipX();
    }
    m_pBubble->SetPosition(bubble.x, bubble.y);

    pos.x = pos.x - object->GetRealWidth() * 1.5f;
    pos.y = pos.y + object->GetRealHeight() / 4.0f;
    if (m_rollDirection == -1)
        pos.x = static_cast<f32>(static_cast<f64>(pos.x) - static_cast<f64>(object->GetRealWidth()) * 1.5);
    pos.x = pos.x + object->GetLinearRootMotionOffset();
    m_pParent->SetPosition(pos.x, pos.y);
    m_pParent->SetRenderDepth(static_cast<blSceneObject::ERenderDepth_Level>(1));
    m_pBubble->SetVisible(0);
    m_pBubble->SetAnimState(blSceneObject::kBl2DAnimState0, BlHash("pop in"), 1);
    m_pBubble->RemoveEventCallback(300, this, &EnemyHud::OnShowBubble);
    m_pBubble->RemoveEventCallback(300, this, &EnemyHud::OnHideBubble);
    m_pPlate->HideBl2DSprite(BlHash("damage_type_marker"));
    m_pPlate->HideBl2DSprite(BlHash("damage_type_marker2"));
    m_pPlate->HideBl2DSprite(BlHash("arrow_up1"));
    m_pPlate->HideBl2DSprite(BlHash("arrow_up2"));
    m_pPlate->HideBl2DSprite(BlHash("arrow_up3"));
    m_pPlate->HideBl2DSprite(BlHash("arrow_up4"));
    m_pPlate->HideBl2DSprite(BlHash("arrow_down1"));
    m_pPlate->HideBl2DSprite(BlHash("arrow_down2"));
    m_pPlate->HideBl2DSprite(BlHash("arrow_down3"));
    m_pPlate->HideBl2DSprite(BlHash("arrow_down4"));
    m_pPlate->HideBl2DSprite(BlHash("damage_type_bg"));
    m_pPlate->HideBl2DSprite(BlHash("damage_type_bg2"));

    DEnemy::SEnemyDefinition* definition = enemy->GetEnemyDefinition();
    bool second = false;
    for (u32 i = 0; i < 5; i++) {
        DEnemy::SWeakness& weakness = definition->weaknesses[i];
        if (weakness.type == 0)
            continue;
        if (!second) {
            if (m_pWeakIcon1 != nullptr && m_pWeakIcon1 != nullptr) {
                blSingleton<blObjectManager>::Instance()->PrepareToDelete(m_pWeakIcon1);
                m_pWeakIcon1 = nullptr;
            }
            if (!L_MakeWeakIcon(m_pWeakIcon1, weakness.type))
                break;
            second = true;
            m_pPlate->ShowBl2DSprite(BlHash("damage_type_marker"), 0);
            m_pPlate->ShowBl2DSprite(BlHash("damage_type_bg"), 0);
            m_pWeakIcon1->FlipY();
            m_pWeakIcon1->SetPosition(m_pWeakIcon1->GetWidth() / 2.0f, m_pWeakIcon1->GetHeight() / -2.0f);
            blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(m_pPlate,
                BlHash("damage_type_marker"), m_pWeakIcon1);
            if (static_cast<f64>(weakness.multiplier) >= 1.6)
                m_pPlate->ShowBl2DSprite(BlHash("arrow_up3"), 0);
            else if (weakness.multiplier >= 1.0f)
                m_pPlate->ShowBl2DSprite(BlHash("arrow_up1"), 0);
            else if (static_cast<f64>(weakness.multiplier) > 0.7)
                m_pPlate->ShowBl2DSprite(BlHash("arrow_down1"), 0);
            else
                m_pPlate->ShowBl2DSprite(BlHash("arrow_down3"), 0);
        } else {
            if (m_pWeakIcon2 != nullptr && m_pWeakIcon2 != nullptr) {
                blSingleton<blObjectManager>::Instance()->PrepareToDelete(m_pWeakIcon2);
                m_pWeakIcon2 = nullptr;
            }
            if (!L_MakeWeakIcon(m_pWeakIcon2, weakness.type))
                break;
            m_pPlate->ShowBl2DSprite(BlHash("damage_type_marker2"), 0);
            m_pPlate->ShowBl2DSprite(BlHash("damage_type_bg2"), 0);
            m_pWeakIcon2->FlipY();
            // placed by the first icon's size
            m_pWeakIcon2->SetPosition(m_pWeakIcon1->GetWidth() / 2.0f, m_pWeakIcon1->GetHeight() / -2.0f);
            blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(m_pPlate,
                BlHash("damage_type_marker2"), m_pWeakIcon2);
            if (static_cast<f64>(weakness.multiplier) >= 1.55)
                m_pPlate->ShowBl2DSprite(BlHash("arrow_up4"), 0);
            else if (weakness.multiplier >= 1.0f)
                m_pPlate->ShowBl2DSprite(BlHash("arrow_up2"), 0);
            else if (weakness.multiplier > 0.75f)
                m_pPlate->ShowBl2DSprite(BlHash("arrow_down2"), 0);
            else
                m_pPlate->ShowBl2DSprite(BlHash("arrow_down4"), 0);
        }
    }

    m_pPlate->SetAnimState(blSceneObject::kBl2DAnimState1, BlHash("ambient"), 0);
    blRect bounds = m_pPlate->GetSpriteBounds(BlHash("enemy_health_crop_marker"), GetHudSceneBatchLoaderForDevice());
    static_cast<CProgressBarHudElement<int>*>(GetElement(BlHash("enemy_hud_health_bar")))
        ->SetUpProgress(static_cast<bloo::CProgressBarHudElement::EProgress_Style>(0), bounds,
            character->GetAttributeValuePtr(ICharacter::kAttributeHealth),
            character->GetAttributeValue(ICharacter::kAttributeMaxHealth));
    CObservingHudElement<int>* level = static_cast<CObservingHudElement<int>*>(GetElement(BlHash("enemy_hud_lvl_text")));
    level->SetObservedData(character->GetAttributeValuePtr(ICharacter::kAttributeLevel));
    CObservingHudElement<char*>* name =
        static_cast<CObservingHudElement<char*>*>(GetElement(BlHash("enemy_hud_desc_text")));
    name->SetObservedData(m_pEnemy->GetNamePtr());
    static_cast<CObservingHudElement<int>*>(GetElement(BlHash("enemy_hud_current_health_text")))
        ->SetObservedData(character->GetAttributeValuePtr(ICharacter::kAttributeHealth));
    int playerLevel = blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetAttributeValue(ICharacter::kAttributeLevel);
    int enemyLevel = character->GetAttributeValue(ICharacter::kAttributeLevel);
    u32 colour;
    if (enemyLevel - playerLevel >= 2)
        colour = BlColour_FromHexString("b8236c");
    else if (enemyLevel - playerLevel < 0)
        colour = BlColour_FromHexString("7692ac");
    else
        colour = BlColour_FromHexString("0097cf");
    m_pPlate->ColourBl2DSprite(BlHash("level_bg"), colour);
    level->GetScene()->SetColour(0xffffffff, 0xffffffff);
    name->GetScene()->SetColour(colour, 0xffffffff);
}

// the ammo font icon of types 1 to 7, 0 for others.
static u32 L_GetAmmoFontIcon(u32 type)
{
    switch (type) {
    case 1:
        return kZAMF_FontIcon_Pistol;
    case 2:
        return kZAMF_FontIcon_Assault;
    case 3:
        return kZAMF_FontIcon_Shotgun;
    case 4:
        return kZAMF_FontIcon_Gas;
    case 5:
        return kZAMF_FontIcon_EnergyAmmo;
    case 6:
        return kZAMF_FontIcon_Arrow;
    case 7:
        return kZAMF_FontIcon_Rocket;
    default:
        return 0;
    }
}

// 001a6904: fills the combat option buttons (colour, icon, label and cost) and the belt; cancel is last.
void EnemyHud::UpdateCombatOptions(const blGuardedArray<zamf::SAttackType, 5>& attacks, const u32& count,
    const blGuardedArray<zamf::EAmmo_Type, 5>& ammo, const blGuardedArray<DPlayer::EPlayerEquip_Type, 5>& slots)
{
    m_beltCount = 0;
    DPlayer* player = blSingleton<EpisodeManager>::Instance()->GetPlayer();
    blSceneObject* scene = blSingleton<EpisodeManager>::Instance()->GetCurrentScene();
    GetParentObj()->SetScale(1.0f / scene->GetScaleX(), 1.0f / scene->GetScaleY());
    char name[0x80];
    for (u32 i = 0; i < 4; i++) {
        BlStrPrintf(__FILE__, __LINE__, name, 0x80, "combat_option%u", i + 1);
        GetElement(BlHash(name))->Hide();
    }
    for (u32 i = 0; i < count; i++) {
        BlStrPrintf(__FILE__, __LINE__, name, 0x80, "combat_option%u", i + 1);
        CHudElement* element = GetElement(BlHash(name));
        blSceneObject* button = element->GetScene();
        m_belt[m_beltCount++] = button;
        u32 colour;
        if (slots[i] == 0)
            colour = kZAMF_AttackOneColor;
        else if (slots[i] == 1)
            colour = kZAMF_AttackTwoColor;
        else if (attacks[i].id == s_actionEnergy)
            colour = BlColour_FromHexString("419cc2");
        else
            colour = 0xffab5291;
        button->ColourBl2DSprite(BlHash("button_normal"), colour);
        button->ColourBl2DSprite(BlHash("button_down"), colour);
        const zamf::SAttackType& attack = attacks[i];
        u32 energyCost = attack.energyCost;
        u32 ammoCost = attack.ammoCost;
        u32 goldCost = attack.goldCost;
        BlStrCpy(m_labels[i], blSingleton<blStringManager>::Instance()->GetLocalizedString(attack.description, 0x81),
            0x80);
        BlStrCpy(m_unknownD4[i], "", 0x20);
        blSceneObject* icon = nullptr;
        if (player->GetEquippedItem(slots[i]) == nullptr) {
            if (slots[i] != 4)
                icon = blSceneObject::CreateAsSprite(kZAMF_FontIcon_Unarmed, kZAMF_UIMaterial,
                    GetAtlasForDevice(kZAMF_UIAtlasName));
        } else {
            blLevelObject* item = player->GetEquippedItem(slots[i]);
            if (item != nullptr) {
                zamf::SGoodsComponent* goods =
                    static_cast<GoodsComponent*>(item->GetComponent(kGoodsComponent_Name))->GetAttributes();
                if (attacks[i].id == s_actionAmmo || attacks[i].id == s_actionReload) {
                    u32 font = L_GetAmmoFontIcon(ammo[i]);
                    if (font != 0)
                        icon = blSceneObject::CreateAsSprite(font, kZAMF_UIMaterial,
                            GetAtlasForDevice(kZAMF_UIAtlasName));
                } else {
                    icon = blSceneObject::CreateAsSprite(goods->unknown00[2], kZAMF_UIMaterial,
                        GetAtlasForDevice(kZAMF_UIAtlasName));
                }
            }
        }
        if (icon != nullptr) {
            icon->FlipY();
            blGameObject* old = blSingleton<blRenderManager>::Instance()->GetBl2DSpriteSceneObject(button->GetUniqueID(),
                s_attackIconMarker);
            if (old != nullptr)
                blSingleton<blObjectManager>::Instance()->PrepareToDelete(old);
            blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(button, s_attackIconMarker, nullptr);
            blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(button, s_attackIconMarker, icon);
            icon->SetPosition(icon->GetWidth() / 2.0f, -icon->GetHeight() / 2.0f);
        }
        char text[0x80];
        char line[0x80];
        BlStrPrintf(__FILE__, __LINE__, text, 0x80, "");
        if (energyCost != 0) {
            AddRichTextIcon(text, 0x80, kZAMF_FontIcon_EnergyCurrency, 0);
            BlStrPrintf(__FILE__, __LINE__, line, 0x80, "%s%u", text, energyCost);
            BlStrCpy(text, line, 0x80);
        }
        if (goldCost != 0) {
            AddRichTextIcon(text, 0x80, kZAMF_FontIcon_Gold, 0);
            BlStrPrintf(__FILE__, __LINE__, line, 0x80, "%s%u", text, goldCost);
            BlStrCpy(text, line, 0x80);
        }
        if (ammo[i] != 0 && ammoCost != 0) {
            u32 font = L_GetAmmoFontIcon(ammo[i]);
            if (font != 0)
                AddRichTextIcon(text, 0x80, font, 0);
            BlStrPrintf(__FILE__, __LINE__, line, 0x80, "%s%u", text, ammoCost);
            BlStrCpy(text, line, 0x80);
        }
        BlStrCpy(m_values[i], text, 0x80);
        element->Show();
    }
    CHudElement* cancel = GetElement(BlHash("enemy_hud_cancel"));
    cancel->Show();
    m_belt[m_beltCount++] = cancel->GetScene();
}
