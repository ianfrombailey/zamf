// the workshop state: repair, salvage and upgrade of the player's items.
#include "state_workshop.h"

#include "Decomp.h"
#include "character_base.h"
#include "customization_manager.h"
#include "decorator_player.h"
#include "default_hud.h"
#include "enemy_hud.h"
#include "event_hud.h"
#include "promo_hud.h"
#include "todo_hud.h"
#include "episode_manager.h"
#include "global.h"
#include "inventory.h"
#include "item_components.h"
#include "state_iap_new.h"
#include "zamf_quests.h"
#include "zamf_utilities.h"
#include "bloo/bl_carousel.h"
#include "bloo/bl_effectmanager.h"
#include "bloo/bl_hudmanager.h"
#include "bloo/bl_eventmanager.h"
#include "bloo/bl_objectmanager.h"
#include "bloo/bl_popup.h"
#include "bloo/bl_rendermanager.h"
#include "bloo/bl_sceneobjectmanager.h"
#include "bloo/bl_scenenode.h"
#include "bloo/bl_soundmanager.h"
#include "bloo/bl_stringmanager.h"
#include "bloo/bl_tweener.h"

// the statics of this object, set up by its static init (0028bed4, with the header statics before them).
static u32 s_boxMarker = BlHash("inventory_box_marker");       // 0041018c
static u32 s_middleMarker = BlHash("inventory_middle_marker"); // 00410190
static blGameObject* s_pScene = nullptr;                       // 00410194 (name invented)
static const f32 s_carouselHeightAdjustment = 40.0f;           // 003b94c8

// 0027f688 (and 0027f604)
WorkshopState::WorkshopState()
{
    m_pScene = nullptr;
    m_pCarousel = nullptr;
    m_pEquipIcon = nullptr;
    m_mode = kMode_Repair;
    m_pSelectedItem = nullptr;
    BlMemZero(&m_cards, sizeof(m_cards));
}

// 0027f7c4 (and 0027f71c)
WorkshopState::~WorkshopState()
{
    if (m_pEquipIcon != nullptr) {
        operator delete(m_pEquipIcon);
        m_pEquipIcon = nullptr;
    }
    if (s_pScene != nullptr) {
        blSingleton<blObjectManager>::Instance()->PrepareToDelete(s_pScene);
        s_pScene = nullptr;
    }
}

// 0027f894
void WorkshopState::Init()
{
    blSingleton<blRenderManager>::Instance()->ClearTextureAtlas(kZAMF_TemporaryAtlas, 1);
    m_pScene = blSceneObject::CreateAsBl2D("workshop_screen.bl2d", kZAMF_DefaultMaterial, kZAMF_TemporaryAtlas, 0);
    m_pScene->SetPosition(BlRect_GetCenter(BlGraphics_GetScreenRect()));
    m_pScene->FlipY();
    IGame::GetGrandParent()->GetNode()->AddChild(m_pScene);
    blSceneObject* title = blSceneObject::CreateAsFont(BlHash("WorkshopTitle"),
        blSingleton<blStringManager>::Instance()->GetString(BlHash("repair_item_shop_title")),
        GetTitleFontForDevice(), kZAMF_DefaultFontMaterial, 0x80, static_cast<blTextAlign>(2), 1, __FILE__, 0x4b);
    blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(m_pScene, BlHash("section_text_marker"),
        title);
    PrepareScene();
    m_pScene->SetFade(1.0f);
    blSingleton<blTweener>::Instance()
        ->AddTween(m_pScene, kZAMF_LocationFadeDurationMS, static_cast<blTweener::ETweenProgress_Style>(0))
        ->TweenFade(0.0f);
    blSingleton<EpisodeManager>::Instance()->SetEnteringFullScreenUI(0);
    m_unknown24 = 0;
    m_unknown28 = 0;
}

// 0027fa50
void WorkshopState::Cleanup()
{
    IGame::GetGrandParent()->RemoveEventCallback<WorkshopState>(0x65, this, &WorkshopState::ProcessInventoryTouch);
    m_pCarousel->RemoveEventCallback<WorkshopState>(0x384, this, &WorkshopState::InvCarouselItemSelected);
    ClearCurrentOptions();
    m_pSelectedItem = nullptr;
    m_pSelectedCard = nullptr;
    m_pFlippedCard = nullptr;
    if (m_pCarousel != nullptr) {
        delete m_pCarousel;
        m_pCarousel = nullptr;
    }
    if (m_pScene != nullptr) {
        blSingleton<blObjectManager>::Instance()->PrepareToDelete(m_pScene);
        m_pScene = nullptr;
    }
}

// 0027fb3c
void WorkshopState::Pause()
{
}

// 0027fb60
void WorkshopState::Resume()
{
}

// 0027fb8c
void WorkshopState::Update(IGame* game)
{
}

// 0027fbb8
blSceneObject* WorkshopState::GetMainScene() const
{
    return m_pScene;
}

// 0027fbc8
void WorkshopState::CreatePanels()
{
    BlMemZero(&m_pRepairCost, 8);
    m_pRepairCost = blSceneObject::CreateAsFont(BlHash("repair_panel_cost"), "", GetDefaultFontForDevice(),
        kZAMF_DefaultFontMaterial, 0x20, static_cast<blTextAlign>(2), 1, __FILE__, 0x83);
    blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(m_pScene, BlHash("cost_text_marker"),
        m_pRepairCost);
    m_pRepairDurability = blSceneObject::CreateAsFont(BlHash("repair_panel_durability"), "",
        GetDefaultFontForDevice(), kZAMF_DefaultFontMaterial, 0x20, static_cast<blTextAlign>(2), 1, __FILE__, 0x86);
    blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(m_pScene, BlHash("health_text_marker"),
        m_pRepairDurability);
    BlMemZero(&m_pSalvageReturn, 8);
    m_pSalvageReturn = blSceneObject::CreateAsFont(BlHash("salvage_panel_return"), "", GetDefaultFontForDevice(),
        kZAMF_DefaultFontMaterial, 0x20, static_cast<blTextAlign>(2), 0, __FILE__, 0x8e);
    blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(m_pScene, BlHash("reward_1_text"),
        m_pSalvageReturn);
    m_pSalvagePremiumReturn = blSceneObject::CreateAsFont(BlHash("salvage_panel_premium_return"), "",
        GetDefaultFontForDevice(), kZAMF_DefaultFontMaterial, 0x20, static_cast<blTextAlign>(2), 0, __FILE__, 0x91);
    blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(m_pScene, BlHash("reward_2_text"),
        m_pSalvagePremiumReturn);
}

// 0027fdf0
void WorkshopState::PrepareScene()
{
    blSingleton<blEffectManager>::Instance()->MakeButton<WorkshopState>(m_pScene, BlHash("repair_tab"), BlHash("repair_tab_up"), this,
        &WorkshopState::OnTouchRepairTab, 0, nullptr, 0, 0, blEffectManager::kDefaultButtonSound);
    blSingleton<blEffectManager>::Instance()->MakeButton<WorkshopState>(m_pScene, BlHash("salvage_tab"), BlHash("salvage_tab_up"), this,
        &WorkshopState::OnTouchSalvageTab, 0, nullptr, 0, 0, blEffectManager::kDefaultButtonSound);
    blSingleton<blEffectManager>::Instance()->MakeButton<WorkshopState>(m_pScene, BlHash("upgrade_tab"), BlHash("upgrade_tab_up"), this,
        &WorkshopState::OnTouchUpgradeTab, 0, nullptr, 0, 0, blEffectManager::kDefaultButtonSound);
    blSingleton<blEffectManager>::Instance()->MakeButton<WorkshopState>(m_pScene, BlHash("close_btn"), BlHash("close_btn_down"), this,
        &WorkshopState::OnTouchClose, 0, nullptr, 0, 0, blEffectManager::kDefaultButtonSound);
    blSingleton<blEffectManager>::Instance()->MakeButton<WorkshopState>(m_pScene, BlHash("repair_btn"), BlHash("repair_btn_down"), this,
        &WorkshopState::OnTouchRepair, 0, nullptr, 0, 0, blEffectManager::kDefaultButtonSound);
    blSingleton<blEffectManager>::Instance()->MakeButton<WorkshopState>(m_pScene, BlHash("salvage_btn"), BlHash("salvage_btn_down"), this,
        &WorkshopState::OnTouchSalvage, 0, nullptr, 0, 0, blEffectManager::kDefaultButtonSound);
    blSingleton<blEffectManager>::Instance()->MakeButton<WorkshopState>(m_pScene, BlHash("upgrade_btn"), BlHash("upgrade_btn_down"), this,
        &WorkshopState::OnTouchUpgrade, 0, nullptr, 0, 0, blEffectManager::kDefaultButtonSound);
    CreatePanels();
    SetUpCarousel();
    ProcessMode();
}

// 0028017c
void WorkshopState::SetUpCarousel()
{
    blSceneObject* container =
        blSingleton<blSceneObjectManager>::Instance()->CreateSceneObject(BlHash("inventory_container"));
    blRect bounds = m_pScene->GetSpriteBounds(s_boxMarker, kZAMF_TemporaryAtlas);
    m_pCarousel = new blCarousel(container, BlRect_GetDimensions(bounds));
    m_pCarousel->SetScrollboundsAdjustment(-s_carouselHeightAdjustment, 0.0f);
    m_pCarousel->MakeVertical(1);
    m_pCarousel->SetEffect(static_cast<blCarousel::ESpecialEffect>(5), 1);
    m_pCarousel->SetEffect(static_cast<blCarousel::ESpecialEffect>(3), 0);
    m_pCarousel->SetEffect(static_cast<blCarousel::ESpecialEffect>(0), 0);
    m_pCarousel->SetEffect(static_cast<blCarousel::ESpecialEffect>(4), 0);
    m_pCarousel->SetEffect(static_cast<blCarousel::ESpecialEffect>(2), 0);
    m_pCarousel->SetEffect(static_cast<blCarousel::ESpecialEffect>(1), 0);
    m_pCarousel->SetEffect(static_cast<blCarousel::ESpecialEffect>(7), 1);
    m_pCarousel->SetSpaceBetweenItems(8.0f);
    blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(m_pScene, s_middleMarker, container);
    m_pCarousel->AddEventCallback<WorkshopState>(0x384, this, &WorkshopState::InvCarouselItemSelected, nullptr);
}

// 002802fc
void WorkshopState::ChangeMode(u32 mode)
{
    m_mode = mode;
}

// 0028030c
void WorkshopState::OnTouchRepairTab(blEvent* event)
{
    m_mode = kMode_Repair;
    ProcessMode();
}

// 00280328
void WorkshopState::OnTouchSalvageTab(blEvent* event)
{
    m_mode = kMode_Salvage;
    ProcessMode();
}

// 00280344
void WorkshopState::OnTouchUpgradeTab(blEvent* event)
{
    m_mode = kMode_Upgrade;
    ProcessMode();
}

// 00280360
void WorkshopState::OnTouchRepair(blEvent* event)
{
    blPopup* popup = blSingleton<blPopup>::Instance();
    blPopup::PopUpInformation info;
    if (m_pSelectedItem == nullptr)
        return;
    EquipmentComponent* equipment =
        static_cast<EquipmentComponent*>(m_pSelectedItem->GetComponent(kEquipmentComponent_Name));
    f32 condition = equipment->GetAttributes()->unknown04 / equipment->GetAttributes()->unknown08;
    if (condition >= 1.0f) {
        info.type = static_cast<blPopup::EPopUpType>(0);
        L_BlStrCpy(info.title, blSingleton<blStringManager>::Instance()->GetLocalizedString("Confirm", 0x81), 0x80,
            __FILE__, 0xf7);
        L_BlStrCpy(info.text,
            blSingleton<blStringManager>::Instance()->GetLocalizedString("This item is fully repaired.", 0x81), 0x100,
            __FILE__, 0xf8);
        popup->ShowPopup(info.type, &info);
    } else if (condition > 0.75f) {
        info.type = static_cast<blPopup::EPopUpType>(1);
        L_BlStrCpy(info.title, blSingleton<blStringManager>::Instance()->GetLocalizedString("Confirm", 0x81), 0x80,
            __FILE__, 0xff);
        L_BlStrCpy(info.text,
            blSingleton<blStringManager>::Instance()->GetLocalizedString(
                "This item is in pretty good shape, would you like to repair it anyway?", 0x81),
            0x100, __FILE__, 0x100);
        blPopup::SetOption1Callback<WorkshopState>(&info, this, &WorkshopState::OnConfirmRepair, nullptr);
        popup->ShowPopup(info.type, &info);
    } else {
        OnConfirmRepair(nullptr);
    }
}

// 002805e0: the user data is the store tab.
void WorkshopState::OpenInAppStore(blEvent* event)
{
    blSingleton<IAPStateNew>::Instance()->SetTargetItems(
        static_cast<u32>(reinterpret_cast<uintptr_t>(event->m_pUserData)));
    blSingleton<EpisodeManager>::Instance()->OpenInAppStore(event);
}

// 00280618
void WorkshopState::OnConfirmRepair(blEvent* event)
{
    EquipmentComponent* equipment =
        static_cast<EquipmentComponent*>(m_pSelectedItem->GetComponent(kEquipmentComponent_Name));
    DPlayer* player = blSingleton<EpisodeManager>::Instance()->GetPlayer();
    u32 cost = (u32)((f32)equipment->GetAttributes()->unknown14 * 2.0f);
    if (player->CanSpend(1, cost) == 0) {
        // not enough: offer the store
        blPopup::PopUpInformation info;
        blSingleton<blPopup>::Instance()->SetOption1Callback<WorkshopState>(&info, this,
            &WorkshopState::OpenInAppStore, reinterpret_cast<void*>(1));
        blSingleton<blPopup>::Instance()->SetOption2Callback<WorkshopState>(&info, this,
            &WorkshopState::OpenInAppStore, reinterpret_cast<void*>(1));
        blSingleton<blPopup>::Instance()->ShowPopup(static_cast<blPopup::EPopUpType>(0xb), &info);
        return;
    }
    // a repair restores a quarter of the maximum
    zamf::SEquipmentComponent* attributes = equipment->GetAttributes();
    attributes->unknown04 = BlMin(equipment->GetAttributes()->unknown08,
        equipment->GetAttributes()->unknown04 + equipment->GetAttributes()->unknown08 / 4.0f);
    player->RecalculateBonuses();
    m_pScene->SetTouchable(0);
    m_pScene->QueueAnimation(BlHash("repair activated"), 0.0f, 1, static_cast<blSceneObject::EBl2DAnim_State>(0),
        0xffffffff);
    m_pScene->AddEventCallback<WorkshopState>(0x12e, this, &WorkshopState::OnActionComplete, nullptr);
    blSingleton<blSoundManager>::Instance()->Play(BlHash("ZAMF_Repair.wav"), 0, 1);
    for (u32 i = 0; i < m_cards.count; i++) {
        if (m_cards.cards[i].pCard == m_pSelectedCard) {
            Factory::UpdateFeature(&m_cards.cards[i], 0x8000);
            Factory::UpdateFeature(&m_cards.cards[i], 0x40);
        }
    }
    UpdatePanel();
    blSingleton<EpisodeManager>::Instance()->GetQuestManager()->ChatEventFired(BlHash("weapon_repair"));
    player->Spend(1, cost);
}

// 0028096c
void WorkshopState::OnTouchSalvage(blEvent* event)
{
    if (m_pSelectedItem == nullptr)
        return;
    m_pScene->SetTouchable(0);
    m_pScene->QueueAnimation(BlHash("salvage activated"), 0.0f, 1, static_cast<blSceneObject::EBl2DAnim_State>(0),
        0xffffffff);
    m_pScene->AddEventCallback<WorkshopState>(0x12e, this, &WorkshopState::OnActionComplete, nullptr);
    blSceneObject* marker = blSingleton<blRenderManager>::Instance()->GetBl2DSpriteSceneObject(
        m_pScene->GetUniqueID(), BlHash("item_marker"));
    marker->SetFade(0.0f);
    blSingleton<blTweener>::Instance()
        ->AddTween(marker, 500, static_cast<blTweener::ETweenProgress_Style>(0))
        ->TweenFade(1.0f);
}

// 00280a68
void WorkshopState::OnTouchUpgrade(blEvent* event)
{
    if (m_pSelectedItem != nullptr)
        m_pScene->QueueAnimation(BlHash("upgrade activated"), 0.0f, 1, static_cast<blSceneObject::EBl2DAnim_State>(0),
            0xffffffff);
}

// 00280ab4
void WorkshopState::OnActionComplete(blEvent* event)
{
    m_pScene->SetTouchable(1);
    if (m_mode == kMode_Repair) {
        m_pScene->RemoveEventCallback<WorkshopState>(0x12e, this, &WorkshopState::OnActionComplete);
    } else if (m_mode == kMode_Salvage) {
        blGameObject* marker = blSingleton<blRenderManager>::Instance()->GetBl2DSpriteSceneObject(
            m_pScene->GetUniqueID(), BlHash("item_marker"));
        if (marker != nullptr)
            blSingleton<blObjectManager>::Instance()->PrepareToDelete(marker);
        blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetInventory()->RemoveItem(m_pSelectedItem, 0xffffffff);
        ProcessMode();
    }
}

// 00280b98
void WorkshopState::OnTouchClose(blEvent* event)
{
    blSingleton<EpisodeManager>::Instance()->SetEnteringFullScreenUI(1);
    DefaultHud* defaultHud = (DefaultHud*)blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_DefaultHud);
    if (defaultHud != nullptr)
        defaultHud->SlideHudIn();
    TodoHud* todo = (TodoHud*)blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_TodoHud);
    if (todo != nullptr)
        todo->SlideHudIn();
    EventHud* eventHud = (EventHud*)blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_EventHud);
    if (eventHud != nullptr)
        eventHud->SlideIn();
    EnemyHud* enemy = (EnemyHud*)blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_EnemyHud);
    if (enemy != nullptr)
        enemy->SlideHudIn();
    PromoHud* promo = (PromoHud*)blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_PromoHud);
    if (promo != nullptr)
        promo->SlideIn();
    blSingleton<blTweener>::Instance()
        ->AddTween(m_pScene, kZAMF_LocationFadeDurationMS, static_cast<blTweener::ETweenProgress_Style>(0))
        ->TweenFade(1.0f)
        ->WithCallback(blStateManager::PopTransitionCallback, nullptr);
}

// 00280ce0
// the mode is forced to repair first (faithful: the salvage and upgrade tabs are hidden at the end).
void WorkshopState::ProcessMode()
{
    m_mode = kMode_Repair;
    u32 ambient = 0;
    if (m_mode == kMode_Salvage) {
        ambient = BlHash("salvage ambient");
        blSingleton<blEffectManager>::Instance()->EnableButton(m_pScene, BlHash("repair_tab"));
        blSingleton<blEffectManager>::Instance()->DisableButton(m_pScene, BlHash("salvage_tab"), 1);
        blSingleton<blEffectManager>::Instance()->EnableButton(m_pScene, BlHash("upgrade_tab"));
        m_pScene->ShowBl2DSprite(BlHash("salvage_tab_up"), 0);
    } else if (m_mode == kMode_Upgrade) {
        ambient = BlHash("upgrade ambient");
        blSingleton<blEffectManager>::Instance()->EnableButton(m_pScene, BlHash("repair_tab"));
        blSingleton<blEffectManager>::Instance()->EnableButton(m_pScene, BlHash("salvage_tab"));
        blSingleton<blEffectManager>::Instance()->DisableButton(m_pScene, BlHash("upgrade_tab"), 1);
        m_pScene->ShowBl2DSprite(BlHash("upgrade_tab_up"), 0);
    } else if (m_mode == kMode_Repair) {
        ambient = BlHash("repair ambient");
        blSingleton<blEffectManager>::Instance()->DisableButton(m_pScene, BlHash("repair_tab"), 1);
        blSingleton<blEffectManager>::Instance()->EnableButton(m_pScene, BlHash("salvage_tab"));
        blSingleton<blEffectManager>::Instance()->EnableButton(m_pScene, BlHash("upgrade_tab"));
        m_pScene->HideBl2DSprite(BlHash("repair_tab_up"));
        m_pScene->HideBl2DSprite(BlHash("red_health"));
        m_pScene->HideBl2DSprite(BlHash("orange_health"));
        m_pScene->HideBl2DSprite(BlHash("green_health"));
    }
    m_pScene->SetAnimState(static_cast<blSceneObject::EBl2DAnim_State>(2), ambient, 0);
    ClearCurrentOptions();
    DisplayOptionsForTab();
    UpdatePanel();
    m_pScene->HideBl2DSprite(BlHash("salvage_tab"));
    m_pScene->HideBl2DSprite(BlHash("upgrade_tab"));
}

// 00280fb0
void WorkshopState::UpdatePanel()
{
    DPlayer* player = blSingleton<EpisodeManager>::Instance()->GetPlayer();
    m_pRepairCost->SetText("", 0x20, __FILE__, 0x1c4);
    m_pRepairDurability->SetText("", 0x20, __FILE__, 0x1c5);
    m_pScene->HideBl2DSprite(BlHash("red_health"));
    m_pScene->HideBl2DSprite(BlHash("orange_health"));
    m_pScene->HideBl2DSprite(BlHash("green_health"));
    m_pSalvageReturn->SetText("", 0x20, __FILE__, 0x1cc);
    m_pSalvagePremiumReturn->SetText("", 0x20, __FILE__, 0x1cd);
    blSceneObject* icon = blSingleton<blRenderManager>::Instance()->GetBl2DSpriteSceneObject(m_pScene->GetUniqueID(),
        BlHash("item_marker"));
    if (m_pEquipIcon != nullptr) {
        operator delete(m_pEquipIcon);
        m_pEquipIcon = nullptr;
    }
    if (icon != nullptr) {
        blSingleton<blObjectManager>::Instance()->PrepareToDelete(icon);
        icon = nullptr;
    }
    // unidentified equipment cannot be selected
    if (m_pSelectedItem != nullptr && L_IsEquipment(m_pSelectedItem) &&
        !L_IsItemIdentified(m_pSelectedItem, player->GetInventory()))
        m_pSelectedItem = nullptr;
    if (m_pSelectedItem == nullptr) {
        // nothing selected: grey the action button
        const char* button = nullptr;
        const char* buttonDown = nullptr;
        if (m_mode == kMode_Salvage) {
            button = "salvage_btn";
            buttonDown = "salvage_btn_down";
        } else if (m_mode == kMode_Upgrade) {
            button = "upgrade_btn";
            buttonDown = "upgrade_btn_down";
        } else if (m_mode == kMode_Repair) {
            button = "repair_btn";
            buttonDown = "repair_btn_down";
        }
        if (button != nullptr) {
            m_pScene->ColourBl2DSprite(BlHash(button), BlColour_FromHexString("AAAAAA"));
            m_pScene->ColourBl2DSprite(BlHash(buttonDown), BlColour_FromHexString("AAAAAA"));
        }
        return;
    }
    EquipmentComponent* equipment =
        static_cast<EquipmentComponent*>(m_pSelectedItem->GetComponent(kEquipmentComponent_Name));
    char text[0x80];
    if (m_mode == kMode_Salvage) {
        u32 value = equipment->GetAttributes()->unknown14;
        BlStrPrintf(__FILE__, 0x206, text, 0x20, "+ %u", value * 100);
        m_pSalvageReturn->SetText(text, 0x20, __FILE__, 0x207);
        BlStrPrintf(__FILE__, 0x209, text, 0x20, "+ %u", value * 10);
        m_pSalvagePremiumReturn->SetText(text, 0x20, __FILE__, 0x20a);
        m_pScene->ColourBl2DSprite(BlHash("salvage_btn"), BlColour_FromHexString("13D3C3"));
        m_pScene->ColourBl2DSprite(BlHash("salvage_btn_down"), BlColour_FromHexString("13D3C3"));
    } else if (m_mode == kMode_Upgrade) {
        m_pScene->ColourBl2DSprite(BlHash("upgrade_btn"), BlColour_FromHexString("13D3C3"));
        m_pScene->ColourBl2DSprite(BlHash("upgrade_btn_down"), BlColour_FromHexString("13D3C3"));
    } else if (m_mode == kMode_Repair) {
        f32 durability = equipment->GetAttributes()->unknown04;
        f32 maximum = equipment->GetAttributes()->unknown08;
        char durabilityText[0x20];
        BlStrPrintf(__FILE__, 0x1e2, durabilityText, 0x20, "%u / %u", (u32)durability, (u32)maximum);
        m_pRepairDurability->SetText(durabilityText, 0x20, __FILE__, 0x1e3);
        u32 cost = (u32)((f32)equipment->GetAttributes()->unknown14 * 2.0f);
        if ((f64)(durability / maximum) <= 0.2) {
            m_pRepairDurability->SetColour(Factory::kCardColour_RedDurabilityText, 0xffffffff);
            m_pScene->ShowBl2DSprite(BlHash("red_health"), 0);
        } else if (durability / maximum <= 0.6666667f) {
            m_pRepairDurability->SetColour(Factory::kCardColour_YellowDurabilityText, 0xffffffff);
            m_pScene->ShowBl2DSprite(BlHash("orange_health"), 0);
        } else {
            m_pScene->ShowBl2DSprite(BlHash("green_health"), 0);
            m_pRepairDurability->SetColour(Factory::kCardColour_GreenDurabilityText, 0xffffffff);
        }
        char costText[0x80];
        BlMemZero(costText, sizeof(costText));
        AddRichTextIcon(costText, sizeof(costText), kZAMF_FontIcon_Cash, 0);
        BlStrPrintf(__FILE__, 0x1fa, text, 0x80, "%s %u", costText, cost);
        L_BlStrCpy(costText, text, 0x80, __FILE__, 0x1fb);
        m_pRepairCost->SetText(costText, 0x80, __FILE__, 0x1fc);
        m_pScene->ColourBl2DSprite(BlHash("repair_btn"), BlColour_FromHexString("13D3C3"));
        m_pScene->ColourBl2DSprite(BlHash("repair_btn_down"), BlColour_FromHexString("13D3C3"));
    }
    if (!L_IsWeapon(m_pSelectedItem)) {
        // equipment shows its card, with its customization when identified
        m_pEquipIcon = static_cast<Factory::SItemCard*>(operator new(sizeof(Factory::SItemCard)));
        memset(m_pEquipIcon, 0, sizeof(Factory::SItemCard));
        BlStrPrintf(__FILE__, 0x221, text, 0x80, "EquipIcon");
        if (L_IsEquipment(m_pSelectedItem) && L_IsItemIdentified(m_pSelectedItem, player->GetInventory())) {
            CustomizationManager::SCustomization* customization =
                blSingleton<CustomizationManager>::Instance()->GetCustomizationByID(
                    L_GetGoodsCustomization(m_pSelectedItem));
            CustomizationManager::SCustomization* opposite =
                blSingleton<CustomizationManager>::Instance()->FindOppositeGenderVersion(customization);
            if (blSingleton<EpisodeManager>::Instance()->GetPlayer()->As<CharacterBase>(nullptr)->GetGender() == 2 &&
                opposite != nullptr)
                customization = opposite;
            *m_pEquipIcon = Factory::CreateCard(text, m_pSelectedItem, 0, customization, 0x4000, this,
                &WorkshopState::InfoButton, &WorkshopState::BackButton, &WorkshopState::TrashButton);
        }
        icon = m_pEquipIcon->pCard;
        icon->SetTouchable(0);
        icon->SetRenderDepth(static_cast<blSceneObject::ERenderDepth_Level>(1));
        icon->HideBl2DSprite(BlHash("card"));
    } else {
        icon = m_pSelectedItem->GetSceneObject()->Duplicate();
        icon->SetAnimState(static_cast<blSceneObject::EBl2DAnim_State>(1), BlHash("icon"), 0);
    }
    blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(m_pScene, BlHash("item_marker"), icon);
}

// 00281970
void WorkshopState::InvCarouselItemSelected(blEvent* event)
{
    m_unknown3258 = 1;
    IGame::GetGrandParent()->AddEventCallback<WorkshopState>(0x65, this, &WorkshopState::ProcessInventoryTouch,
        nullptr);
}

// 002819c8
void WorkshopState::AddCarouselItemCard(Factory::SItemCard* card, blCarousel* carousel, blLevelObject* item)
{
    if (carousel == nullptr)
        return;
    u32 width = (u32)card->pCard->GetWidth();
    blSceneNode* last = carousel->GetContainer()->GetNode()->GetLastChild();
    f32 x = -8.0f;
    bool newColumn;
    if (last == nullptr)
        newColumn = true;
    else
        newColumn = last->GetNumChildren() % 3 == 0;
    blSceneObject* column;
    if (newColumn) {
        column = blSingleton<blSceneObjectManager>::Instance()->CreateSceneObject(0);
        x = -8.0f - (f32)width;
    } else {
        column = last->GetObject();
        if (column->GetNode()->GetNumChildren() > 1)
            x = -8.0f + (f32)width;
    }
    column->SetWidth(carousel->GetContainer()->GetWidth());
    column->SetHeight(card->pCard->GetHeight());
    card->pCard->SetPosition(x, 24.0f);
    card->pCard->AddEventCallback<WorkshopState>(0x65, this, &WorkshopState::ItemSelected_Up, nullptr);
    card->pCard->AddEventCallback<WorkshopState>(0x64, this, &WorkshopState::ItemSelected_Down, nullptr);
    card->pCard->AddEventCallback<WorkshopState>(0x1f4, this, &WorkshopState::ItemSelected_TestValid, nullptr);
    column->GetNode()->AddChild(card->pCard);
    carousel->AddItem(column);
}

// 00281c00: a touch on the info or back button of a card clears m_unknown24.
void WorkshopState::ItemSelected_TestValid(blEvent* event)
{
    u32 sprite = static_cast<bl2dSceneSpriteEvent*>(event)->m_sprite;
    if (sprite == BlHash("more_info_btn") || static_cast<bl2dSceneSpriteEvent*>(event)->m_sprite == BlHash("back_btn"))
        m_unknown24 = 0;
}

// 00281c50
void WorkshopState::ItemSelected_Up(blEvent* event)
{
    if (m_unknown28 != 0)
        return;
    if (m_unknown24 == 0) {
        m_unknown24 = 1;
    } else if (event->m_pUserData == nullptr) {
        m_pSelectedCard = nullptr;
        m_pSelectedItem = nullptr;
        m_unknown2C = 0;
        DeselectPreviousSelection(m_pCarousel);
        UpdatePanel();
    } else {
        if (m_pSelectedCard == event->m_pSender) {
            m_pSelectedItem = static_cast<blLevelObject*>(event->m_pUserData);
            Factory::HighlightCard(m_pSelectedCard, BlColour_FromHexString("D95181"), 2);
            SetUpConfirmationButton(m_pSelectedCard, static_cast<EWorkshop_Mode>(m_mode));
        } else {
            DeselectPreviousSelection(m_pCarousel);
        }
        UpdatePanel();
    }
}

// 00281d10
void WorkshopState::ItemSelected_Down(blEvent* event)
{
    if (m_unknown28 != 0)
        return;
    blGameObject* card = event->m_pSender;
    void* item = event->m_pUserData;
    if (m_pFlippedCard != nullptr && m_pFlippedCard != card) {
        // a touch on another card turns the flipped one back
        blEvent flipEvent;
        flipEvent.m_pUserData = m_pFlippedCard;
        FlipCard_First(&flipEvent);
        m_unknown2C = 0;
        DeselectPreviousSelection(m_pCarousel);
        IGame::GetGrandParent()->RemoveEventCallback<WorkshopState>(0x65, this,
            &WorkshopState::ProcessInventoryTouch);
    }
    if (item == nullptr) {
        m_pSelectedCard = nullptr;
        m_pSelectedItem = nullptr;
        m_unknown2C = 0;
    } else if (m_flipping == 0) {
        if (m_pSelectedCard != card)
            m_unknown2C = 0;
        m_pSelectedCard = static_cast<blSceneObject*>(card);
    }
}

// 00281dec
void WorkshopState::ProcessInventoryTouch(blEvent* event)
{
    blSceneObject* parent = IGame::GetGrandParent();
    if (m_unknown28 != 0) {
        parent->RemoveEventCallback<WorkshopState>(0x65, this, &WorkshopState::ProcessInventoryTouch);
        return;
    }
    if (m_pSelectedItem == nullptr) {
        DeselectPreviousSelection(m_pCarousel);
        UpdatePanel();
        parent->RemoveEventCallback<WorkshopState>(0x65, this, &WorkshopState::ProcessInventoryTouch);
        return;
    }
    if (m_flipping != 0) {
        parent->RemoveEventCallback<WorkshopState>(0x65, this, &WorkshopState::ProcessInventoryTouch);
        return;
    }
    DeselectPreviousSelection(m_pCarousel);
    if (m_unknown2C == 0) {
        m_unknown2C++;
        if (m_pSelectedCard == nullptr) {
            m_unknown2C = 0;
            m_pSelectedCard = nullptr;
            m_pSelectedItem = nullptr;
            UpdatePanel();
            parent->RemoveEventCallback<WorkshopState>(0x65, this, &WorkshopState::ProcessInventoryTouch);
            return;
        }
        Factory::HighlightCard(m_pSelectedCard, BlColour_FromHexString("D95181"), 2);
        SetUpConfirmationButton(m_pSelectedCard, static_cast<EWorkshop_Mode>(m_mode));
    } else {
        // a second touch deselects
        m_unknown2C = 0;
        m_pSelectedCard = nullptr;
        m_pSelectedItem = nullptr;
        UpdatePanel();
    }
    parent->RemoveEventCallback<WorkshopState>(0x65, this, &WorkshopState::ProcessInventoryTouch);
}

// 00281f90
void WorkshopState::FlipCard_First(blEvent* event)
{
    blSceneObject* card = static_cast<blSceneObject*>(event->m_pUserData);
    card->SetTouchable(0);
    blSceneObject* flipped = m_pFlippedCard;
    u32 animation = card->GetBl2DInfo()->animation;
    if (animation == Bl2DScene_GetAnimationIndexFromId(card->GetBl2DInfo()->pScene, BlHash("card_back"))) {
        blSingleton<blEffectManager>::Instance()->EnableButton(card, BlHash("more_info_btn"));
        blSingleton<blEffectManager>::Instance()->DisableButton(card, BlHash("back_btn"), 1);
    } else {
        blSingleton<blEffectManager>::Instance()->EnableButton(card, BlHash("back_btn"));
        blSingleton<blEffectManager>::Instance()->DisableButton(card, BlHash("more_info_btn"), 1);
    }
    if (m_pFlippedCard != nullptr) {
        // turn the flipped card back first
        blSingleton<blTweener>::Instance()
            ->AddTween(m_pFlippedCard, 100, static_cast<blTweener::ETweenProgress_Style>(0))
            ->TweenScaleX(0.025f)
            ->WithCallback<WorkshopState>(this, &WorkshopState::FlipCard_Second, m_pFlippedCard);
        m_pFlippedCard = nullptr;
        if (flipped == card)
            return;
    }
    blSingleton<blTweener>::Instance()
        ->AddTween(card, 100, static_cast<blTweener::ETweenProgress_Style>(0))
        ->TweenScaleX(0.025f)
        ->WithCallback<WorkshopState>(this, &WorkshopState::FlipCard_Second, card);
}

// 00282150
void WorkshopState::DeselectPreviousSelection(blCarousel* carousel)
{
    if (carousel == nullptr)
        return;
    u32 count = carousel->GetNumItems();
    blSceneNode* item = carousel->GetContainer()->GetNode()->GetFirstChild();
    for (u32 i = 0; i < count; i++) {
        for (blSceneNode* node = item->GetFirstChild(); node != nullptr; node = node->GetNextSibling())
            Factory::UnhighlightCard(node->GetObject());
        item = item->GetNextSibling();
    }
}

// 002821f4
void WorkshopState::SetUpConfirmationButton(blSceneObject* card, EWorkshop_Mode mode)
{
}

// 00282200
void WorkshopState::FlipCard_Second(blEvent* event)
{
    blSceneObject* card = static_cast<blSceneObject*>(event->m_pUserData);
    u32 animation = card->GetBl2DInfo()->animation;
    if (animation == Bl2DScene_GetAnimationIndexFromId(card->GetBl2DInfo()->pScene, BlHash("card_back"))) {
        card->GetBl2DInfo()->animation = m_flippedAnimation;
        m_pFlippedCard = nullptr;
        blSingleton<blEffectManager>::Instance()->EnableButton(card, BlHash("more_info_btn"));
        blSingleton<blEffectManager>::Instance()->DisableButton(card, BlHash("back_btn"), 1);
        card->ShowBl2DSprite(BlHash("default_item_marker"), 0);
    } else {
        m_flippedAnimation = card->GetBl2DInfo()->animation;
        m_pFlippedCard = card;
        card->SetAnimState(static_cast<blSceneObject::EBl2DAnim_State>(2), BlHash("card_back"), 0);
        blSingleton<blEffectManager>::Instance()->EnableButton(card, BlHash("back_btn"));
        blSingleton<blEffectManager>::Instance()->DisableButton(card, BlHash("more_info_btn"), 1);
        card->HideBl2DSprite(BlHash("default_item_marker"));
    }
    blSingleton<blTweener>::Instance()
        ->AddTween(card, 100, static_cast<blTweener::ETweenProgress_Style>(0))
        ->TweenScaleX(1.0f)
        ->WithCallback<WorkshopState>(this, &WorkshopState::FlipCard_Final, card);
}

// 002823c4
void WorkshopState::FlipCard_Final(blEvent* event)
{
    static_cast<blGameObject*>(event->m_pUserData)->SetTouchable(1);
    m_flipping = 0;
}

// 00282510
void WorkshopState::CleanupCarouselCards(blCarousel* carousel)
{
    if (carousel == nullptr)
        return;
    u32 count = carousel->GetNumItems();
    blSceneNode* item = carousel->GetContainer()->GetNode()->GetFirstChild();
    for (u32 i = 0; i < count; i++) {
        blSceneNode* node = item->GetFirstChild();
        while (node != nullptr) {
            blSceneObject* card = node->GetObject();
            blSingleton<blEffectManager>::Instance()->RemoveButton(card, BlHash("more_info_btn"));
            blSingleton<blEffectManager>::Instance()->RemoveButton(card, BlHash("back_btn"));
            card->RemoveEventCallback<WorkshopState>(0x65, this, &WorkshopState::ItemSelected_Up);
            card->RemoveEventCallback<WorkshopState>(0x64, this, &WorkshopState::ItemSelected_Down);
            node = node->GetNextSibling();
            if (card != nullptr)
                blSingleton<blObjectManager>::Instance()->PrepareToDelete(card);
        }
        item = item->GetNextSibling();
    }
}

// 002823e8: the items a tab lists: identified weapons and equipment for repair, weapons for the other tabs.
static void L_BuildItemList(WorkshopState::EWorkshop_Mode mode, Inventory* inventory, InventoryState::SItemList* list)
{
    if (inventory == nullptr || list == nullptr)
        return;
    u32 count = 0;
    list->count = 0;
    for (u32 i = 0; i < inventory->NumItems(); i++) {
        bool add = true;
        blLevelObject* item = inventory->GetItemAtIndex(i);
        if (item == nullptr)
            continue;
        if (mode == WorkshopState::kMode_Repair)
            add = (item->HasComponent(kWeaponComponent_Name) || item->HasComponent(kEquipmentComponent_Name)) &&
                L_IsItemIdentified(item, inventory) != 0;
        else if (mode >= 0 && mode < 3)
            add = item->HasComponent(kWeaponComponent_Name) != 0;
        if (add) {
            list->items[count] = item;
            count++;
            list->count++;
        }
    }
}

// 00282670
void WorkshopState::ClearCurrentOptions()
{
    CleanupCarouselCards(m_pCarousel);
    for (u32 i = 0; i < m_cards.count; i++)
        Factory::DestroyCard(&m_cards.cards[i]);
    m_cards.count = 0;
    if (m_pCarousel != nullptr)
        m_pCarousel->Clear(1);
    m_unknown3258 = 0;
    m_unknown2C = 0;
    m_pSelectedItem = nullptr;
    m_pSelectedCard = nullptr;
    m_pFlippedCard = nullptr;
    m_flipping = 0;
}

// 0028270c
void WorkshopState::DisplayOptionsForTab()
{
    DPlayer* player = blSingleton<EpisodeManager>::Instance()->GetPlayer();
    if (player == nullptr)
        return;
    if (player != nullptr)
        L_BuildItemList(static_cast<EWorkshop_Mode>(m_mode), player->GetInventory(), &m_items);
    char name[0x80];
    for (u32 i = 0; i < m_items.count; i++) {
        BlStrPrintf(__FILE__, 0x43f, name, sizeof(name), "inv_item_card_%u", i);
        Factory::SItemCard* card = &m_cards.cards[m_cards.count];
        if (m_mode == kMode_Repair) {
            if (L_IsEquipment(m_items.items[i]) && L_IsItemIdentified(m_items.items[i], player->GetInventory())) {
                // the equipment shows its customization, the opposite gender version for a female player
                u32 id = L_GetGoodsCustomization(m_items.items[i]);
                CustomizationManager::SCustomization* customization =
                    blSingleton<CustomizationManager>::Instance()->GetCustomizationByID(id);
                CustomizationManager::SCustomization* opposite =
                    blSingleton<CustomizationManager>::Instance()->FindOppositeGenderVersion(customization);
                if (blSingleton<EpisodeManager>::Instance()->GetPlayer()->As<CharacterBase>(nullptr)->GetGender() ==
                        2 &&
                    opposite != nullptr)
                    customization = opposite;
                *card = Factory::CreateCard(name, m_items.items[i], 0, customization, 0xd3ca, this,
                    &WorkshopState::InfoButton, &WorkshopState::BackButton, &WorkshopState::TrashButton);
                m_cards.count++;
            } else {
                u32 features = 0x93ea;
                if (L_IsWeapon(m_items.items[i]))
                    features |= 0x100000;
                *card = Factory::CreateCard(name, m_items.items[i], player->GetInventory(), 1, features, this,
                    &WorkshopState::InfoButton, &WorkshopState::BackButton, &WorkshopState::TrashButton, 0);
                m_cards.count++;
            }
        } else if (m_mode == kMode_Salvage) {
            // equipped items cannot be salvaged
            if (player->IsEquipped(m_items.items[i]) != 0)
                continue;
            *card = Factory::CreateCard(name, m_items.items[i], player->GetInventory(), 1, 0x13ea, this,
                &WorkshopState::InfoButton, &WorkshopState::BackButton, &WorkshopState::TrashButton, 0);
            m_cards.count++;
        } else if (m_mode == kMode_Upgrade) {
            *card = Factory::CreateCard(name, m_items.items[i], player->GetInventory(), 1, 0x13ea, this,
                &WorkshopState::InfoButton, &WorkshopState::BackButton, &WorkshopState::TrashButton, 0);
            m_cards.count++;
        }
        if (player->EquipRequirements(card->pObject) != 0)
            Factory::SwitchMode(card, 1);
        else if (card->item.equipment04 == 0 && L_IsWeapon(m_items.items[i]))
            Factory::SwitchMode(card, 2);
        AddCarouselItemCard(card, m_pCarousel, m_items.items[i]);
    }
    u32 capacity = player->GetInventory()->GetCapacity();
    u32 used = player->GetInventory()->NumItems();
    u32 empty = capacity - used;
    if (capacity < empty || capacity < used) {
        m_pCarousel->AddHeight(0x32);
        HighlightSelections();
        return;
    }
    for (u32 i = 0; i < empty; i++) {
        BlStrPrintf(__FILE__, 0x48a, name, sizeof(name), "empty_item_card_%u", i);
        if (m_cards.count >= 64)
            break;
        Factory::SItemCard* card = &m_cards.cards[m_cards.count];
        *card = Factory::CreateCard(name, nullptr, nullptr, 0, 0, nullptr, nullptr, nullptr, nullptr, 0);
        AddCarouselItemCard(card, m_pCarousel, nullptr);
        Factory::SwitchMode(card, 4);
        m_cards.count++;
    }
    m_pCarousel->AddHeight(0x32);
    HighlightSelections();
}

// 00282eb0
void WorkshopState::HighlightSelections()
{
    for (u32 i = 0; i < m_cards.count; i++) {
        for (u32 j = 0; j < m_selections.GetNumItems(); j++) {
            InventoryState::SCardSelection* selection = &m_selections[j];
            if (m_cards.cards[i].pObject == selection->pItem) {
                ConfigureCardHighlight(m_cards.cards[i].pCard, selection->slot);
                break;
            }
        }
    }
}

// 00282f74
void WorkshopState::ConfigureCardHighlight(blSceneObject* card, u32 kind)
{
    DPlayer* player = blSingleton<EpisodeManager>::Instance()->GetPlayer();
    u32 slot = kind;
    if (kind == 2) {
        if (player->GetEquippedItem((DPlayer::EPlayerEquip_Type)0) == m_pSelectedItem ||
            player->GetEquippedItem((DPlayer::EPlayerEquip_Type)2) == m_pSelectedItem)
            slot = 0;
        else if (player->GetEquippedItem((DPlayer::EPlayerEquip_Type)1) == m_pSelectedItem ||
            player->GetEquippedItem((DPlayer::EPlayerEquip_Type)3) == m_pSelectedItem)
            slot = 1;
    }
    Factory::HighlightCard(card, BlColour_FromHexString("D95181"), slot);
}

// 00283034
void WorkshopState::TrashButton(blEvent* event)
{
    blPopup* popup = blSingleton<blPopup>::Instance();
    blPopup::PopUpInformation info;
    blLevelObject* item = static_cast<blLevelObject*>(event->m_pUserData);
    m_unknown3258 = 0;
    m_pSelectedCard = nullptr;
    m_pSelectedItem = nullptr;
    m_unknown2C = 0;
    IGame::GetGrandParent()->RemoveEventCallback<WorkshopState>(0x65, this, &WorkshopState::ProcessInventoryTouch);
    if (blSingleton<EpisodeManager>::Instance()->GetPlayer()->IsEquipped(item) != 0) {
        popup->ShowOKPopup(blSingleton<blStringManager>::Instance()->GetLocalizedString("Cannot discard", 0x81),
            blSingleton<blStringManager>::Instance()->GetLocalizedString(
                "You must first unequip this item if you want to discard it", 0x81));
    } else if (blSingleton<EpisodeManager>::Instance()->GetQuestManager()->IsFetchTarget(item) != 0) {
        popup->ShowOKPopup(blSingleton<blStringManager>::Instance()->GetLocalizedString("Cannot discard", 0x81),
            blSingleton<blStringManager>::Instance()->GetLocalizedString("This item is needed for a quest.", 0x81));
    } else {
        popup->SetOption1Callback<WorkshopState>(&info, this, &WorkshopState::TrashItem, item);
        L_BlStrCpy(info.title, blSingleton<blStringManager>::Instance()->GetLocalizedString("Delete item?", 0x81), 0x20, __FILE__, 0x4ec);
        L_BlStrCpy(info.text,
            blSingleton<blStringManager>::Instance()->GetLocalizedString(
                "This will permanently delete the item. Are you sure?", 0x81),
            0x100, __FILE__, 0x4ed);
        blSingleton<blPopup>::Instance()->ShowPopup(static_cast<blPopup::EPopUpType>(1), &info);
    }
}

// 002832c4
void WorkshopState::InfoButton(blEvent* event)
{
    m_flipping = 1;
    void* card = event->m_pUserData;
    m_unknown3258 = 0;
    m_pSelectedCard = nullptr;
    m_pSelectedItem = nullptr;
    IGame::GetGrandParent()->RemoveEventCallback<WorkshopState>(0x65, this, &WorkshopState::ProcessInventoryTouch);
    blEvent flipEvent;
    flipEvent.m_pUserData = card;
    FlipCard_First(&flipEvent);
}

// 00283348
void WorkshopState::BackButton(blEvent* event)
{
    m_flipping = 1;
    void* card = event->m_pUserData;
    m_unknown3258 = 0;
    m_pSelectedCard = nullptr;
    m_pSelectedItem = nullptr;
    IGame::GetGrandParent()->RemoveEventCallback<WorkshopState>(0x65, this, &WorkshopState::ProcessInventoryTouch);
    blEvent flipEvent;
    flipEvent.m_pUserData = card;
    FlipCard_First(&flipEvent);
}

// 002833cc
void WorkshopState::TrashItem(blEvent* event)
{
    DPlayer* player = blSingleton<EpisodeManager>::Instance()->GetPlayer();
    Inventory* inventory = player->GetInventory();
    blLevelObject* item = static_cast<blLevelObject*>(event->m_pUserData);
    player->UnEquipItem(item, 4);
    inventory->RemoveItem(item, 0xffffffff);
    item->Recycle();
    m_unknown3258 = 0;
    m_pSelectedItem = nullptr;
    m_pSelectedCard = nullptr;
    m_unknown2C = 0;
    ProcessMode();
}

// 00283468
int WorkshopState::HandleBackKey()
{
    OnTouchClose(nullptr);
    return 1;
}
