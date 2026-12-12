// the inventory state: the player's inventory and the merchant shop.
#include "state_inventory.h"

#include "Decomp.h"
#include "decorator_merchant.h"
#include "decorator_player.h"
#include "episode_manager.h"
#include "inventory.h"
#include "state_customization.h"
#include "state_player_stats.h"
#include "bloo/bl_popup.h"
#include "bloo/bl_rendermanager.h"
#include "bloo/bl_scenenode.h"
#include "bloo/bl_tweener.h"
#include "bloo/bl_app.h"
#include "zamf_quests.h"
#include "zf_eventmanager.h"
#include "bl_sessionm.h"
#include "bloo/bl_eventmanager.h"
#include "bloo/bl_soundmanager.h"
#include "loot_manager.h"
#include "bloo/bl_sceneobjectmanager.h"
#include "bloo/bl_timer.h"
#include "zombie_game.h"
#include "bloo/bl_effectmanager.h"
#include "zamf_dialogs.h"
#include "zf_combatcontroller.h"
#include "bloo/bl_carousel.h"
#include "object_factory.h"
#include "bl_web.h"
#include "bl_playhaven.h"
#include "bloo/bl_hudmanager.h"
#include "default_hud.h"
#include "enemy_hud.h"
#include "event_hud.h"
#include "promo_hud.h"
#include "todo_hud.h"
#include "zamf_utilities.h"

// the class statics, set up by this object's static init (00253694, with the header statics before them).
u32 InventoryState::kConfirmButtonColour_Buy = BlColour_FromHexString("38C4B2");
u32 InventoryState::kConfirmButtonColour_Sell = BlColour_FromHexString("C22C5B");
u32 InventoryState::kConfirmButtonColour_Use = BlColour_FromHexString("A00A8E");
u32 InventoryState::kColour_WeaponA = BlColour_FromHexString("0ABABC");
u32 InventoryState::kColour_WeaponB = BlColour_FromHexString("D95181");
u32 InventoryState::kColour_EquipmentA = BlColour_FromHexString("0ABABC");
u32 InventoryState::kColour_EquipmentB = BlColour_FromHexString("D95181");
u32 InventoryState::kTabName_WeaponA = BlHash("tab_weapons_a");
u32 InventoryState::kTabName_EquipmentA = BlHash("tab_equipment_a");
u32 InventoryState::kTabName_Consumables = BlHash("tab_consumable");
u32 InventoryState::kTabName_WeaponA_Up = BlHash("tab_weapons_a_up");
u32 InventoryState::kTabName_EquipmentA_Up = BlHash("tab_equipment_a_up");
u32 InventoryState::kTabName_Consumables_Up = BlHash("tab_consumable_up");
u32 InventoryState::kTabName_MerchantWeapon = BlHash("merchant_weapon_tab");
u32 InventoryState::kTabName_MerchantEquipment = BlHash("merchant_equipment_tab");
u32 InventoryState::kTabName_MerchantConsumables = BlHash("merchant_consumables_tab");
u32 InventoryState::kTabName_Weapons = BlHash("tab_weapons");
u32 InventoryState::kTabName_Weapons_Up = BlHash("tab_weapons_up");
u32 InventoryState::kTabName_Equipment = BlHash("tab_accessories");
u32 InventoryState::kTabName_Equipment_Up = BlHash("tab_accessories_up");
u32 InventoryState::kShopCrop_Marker = BlHash("shop_crop_marker");
u32 InventoryState::kShopCenter_Marker = BlHash("shop_middle_marker");
u32 InventoryState::kInventoryCrop_Marker = BlHash("inventory_crop_marker");
u32 InventoryState::kInventoryCenter_Marker = BlHash("inventory_middle_marker");
// 003fe9cc: the card animations by slot (used by the customization state).
const char* InventoryState::kCardAnimationFrames[17] = {"ambient", "accessory_back", "accessory_belt",
    "accessory_body", "accessory_head", "body", "head", "feet", "hair", "hands", "legs", "mouth", "nose", "weapons",
    "ammo", "card_back", "blank_item_slot"};
// 003fe9bc: the scenes of m_scenes (0 is picked by LoadResources).
const char* kResourceNames[3] = {"", "new_item_card.bl2d", "buy_sell_btn.bl2d"};
static u32 s_equipSlot = BlHash("Inventory_EquipSlot"); // 0040fc68
static u32 s_emptySlot = BlHash("Inventory_EmptySlot"); // 0040fc6c
static u32 s_buySlot = BlHash("Inventory_BuySlot");     // 0040fc70

// 0023eb44: qsort order of the cards: the equip slot first, then the active tab's metatype, weapons, equipment,
// items, with buy slots and empty slots last.
static int L_SortInventory(const void* a, const void* b)
{
    u32 typeA = static_cast<const InventoryState::Factory::SItemCard*>(a)->metatype;
    u32 typeB = static_cast<const InventoryState::Factory::SItemCard*>(b)->metatype;
    u32 active = blSingleton<InventoryState>::Instance()->GetActiveTabMetatype();
    int order = 0;
    if (typeA == s_equipSlot)
        order = -10000;
    else if (typeB == s_equipSlot)
        order = 10000;
    if (typeA == active && typeB != active)
        order -= 1000;
    else if (typeB == active && typeA != active)
        order += 1000;
    if (typeA == kMetatype_Weapon && typeB != kMetatype_Weapon)
        order -= 400;
    else if (typeA != kMetatype_Weapon && typeB == kMetatype_Weapon)
        order += 400;
    if (typeA == kMetatype_Equipment && typeB != kMetatype_Equipment)
        order -= 300;
    else if (typeA != kMetatype_Equipment && typeB == kMetatype_Equipment)
        order += 300;
    if (typeA == kMetatype_Item && typeB != kMetatype_Item)
        order -= 200;
    else if (typeA != kMetatype_Item && typeB == kMetatype_Item)
        order += 200;
    if (typeA == s_buySlot)
        order += 100;
    else if (typeB == s_buySlot)
        order -= 100;
    if (typeA == s_emptySlot)
        order += 10;
    else if (typeB == s_emptySlot)
        order -= 10;
    return order;
}

// 0023ee40 (and 0023ed20)
InventoryState::InventoryState()
{
    m_merchantUnknown = 0;
    m_pMerchant = nullptr;
    m_unknown641C = 0;
    m_pCarousel6420 = nullptr;
    m_tab = 5;
    m_flippedCount = 0;
    m_pSelected = nullptr;
    m_pSelectedItem = nullptr;
    m_pItemCard = nullptr;
    m_targetTab = 0;
    m_unknown668C = 0;
    m_flipping = 0;
    m_unknown6694 = 1;
    m_unknown6698 = 0;
    m_flippedCount = 0;
    BlMemZero(&m_inventoryCards, sizeof(m_inventoryCards));
    BlMemZero(&m_merchantCards, sizeof(m_merchantCards));
}

// 0023ef74 (and 0023efc4)
InventoryState::~InventoryState()
{
}

// 0023eb30
u32 InventoryState::GetActiveTabMetatype()
{
    return m_activeTabMetatype;
}

// 0023f038 (and 0023f01c)
void InventoryState::Init()
{
    EpisodeManager* episode = blSingleton<EpisodeManager>::Instance();
    m_playerFlipped = 0;
    m_merchantFlipped = 0;
    LoadResources();
    InitializeScenes();
    CreateCarousels();
    RegisterTouchEvents();
    if (m_pMerchant == nullptr && m_merchantUnknown == 0) {
        if (m_unknown641C != 0) {
            m_unknown6638 = 3;
        } else {
            m_unknown6638 = 2;
            episode->CheckTutorialFlag(2);
        }
        SwitchToTab(m_targetTab, 0);
    } else {
        m_unknown6638 = 1;
        if (m_merchantUnknown != 0) {
            blLevelObject* object = blSingleton<ObjectFactory>::Instance()->Create(kMetatype_NPC, BlHash("premium"),
                kZAMF_DefaultMaterial, kZAMF_TemporaryAtlas, BlHash("premium merchant"), 0, 0);
            blObjComponent* component = object->GetComponent(kDecoratorComponent_Name);
            CharacterBase* character = component == nullptr ? nullptr : static_cast<CharacterBase*>(component);
            blSingleton<ObjectFactory>::Instance();
            DMerchant* merchant = ObjectFactory::ConvertNPCToMerchant(character,
                blSingleton<EpisodeManager>::Instance()->GetPremiumManifest(), BlHash("premium merchant"), 1);
            blSingleton<InventoryState>::Instance()->SetMerchant(merchant, 1);
            episode->CheckTutorialFlag(0x10);
        }
        if (m_targetTab == 0)
            m_targetTab = 3;
        if (m_targetTab == 1)
            m_targetTab = 4;
        SwitchToTab(m_targetTab, 0);
        ColourMerchantShop(m_pMerchant->GetName());
        blEvent event;
        switch (m_targetTab) {
        case 0:
        case 3:
            event.m_pUserData = reinterpret_cast<void*>(static_cast<uintptr_t>(kMetatype_Weapon));
            break;
        case 1:
        case 4:
            event.m_pUserData = reinterpret_cast<void*>(static_cast<uintptr_t>(kMetatype_Equipment));
            break;
        case 2:
            event.m_pUserData = reinterpret_cast<void*>(static_cast<uintptr_t>(kMetatype_Item));
            break;
        }
        OnSwitchMerchantTab(&event);
        episode->GetQuestManager()->ReleaseCurrentChats();
    }
    m_maxHealth = episode->GetPlayer()->GetAttributeValue(ICharacter::kAttributeMaxHealth);
    m_unknown66A4 = episode->GetPlayer()->GetAttributeValue(ICharacter::kAttributeMaxEnergy);
    episode->ChooseAmbientAudio(1, 0);
    UpdateCountDown(nullptr);
    if (m_merchantUnknown != 0 && blSingleton<EpisodeManager>::Instance()->IsPlayHavenActive()) {
        BlPlayHaven_RequestContentForPlacement(BlGetPlayHavenInstance(),
            blSingleton<EpisodeManager>::Instance()->GetPlayer()->HasMadeDecentPurchase() ? "store_launch_paid"
                                                                                          : "store_launch");
    }
    SPlayerSaveData* save = episode->GetPlayer()->GetSaveData();
    if (save != nullptr && save->numNewCustomizations != 0) {
        blRenderManager* render = blSingleton<blRenderManager>::Instance();
        render->RegisterBl2DSpriteReplacement(m_scenes[0], BlHash("customize_notice_yellow"), m_pNotification);
        m_scenes[0]->ShowBl2DSprite(BlHash("customize_notice_yellow"), 0);
    }
    m_scenes[0]->SetFade(1.0f);
    blSingleton<blTweener>::Instance()
        ->AddTween(m_scenes[0], kZAMF_LocationFadeDurationMS, static_cast<blTweener::ETweenProgress_Style>(0))
        ->TweenFade(0.0f);
    blSingleton<EpisodeManager>::Instance()->SetEnteringFullScreenUI(0);
    episode->GetPlayer()->AddEventCallback<InventoryState>(0x1459, this, &InventoryState::RefreshTab, nullptr);
}

// 0023f4d0 (and 0023f4b4)
void InventoryState::Cleanup()
{
    DeselectPreviousSelection(m_pCarousel6424);
    DeselectPreviousSelection(m_pCarousel6420);
    blEffectManager* effects = blSingleton<blEffectManager>::Instance();
    blRenderManager* render = blSingleton<blRenderManager>::Instance();
    blSceneObject* scene = m_scenes[0];
    CharacterBase* player = blSingleton<EpisodeManager>::Instance()->GetPlayer()->As<CharacterBase>(nullptr);
    blSingleton<EpisodeManager>::Instance()->GetPlayer()->RemoveEventCallback<InventoryState>(0x1459, this,
        &InventoryState::RefreshTab);
    if (m_unknown66C8 != 0)
        player->SetFacing(0);
    m_items8.count = 0;
    m_items10C.count = 0;
    if (m_pMerchant == nullptr) {
        blSceneObject* playerScene = player->GetSceneObject();
        render->UnregisterBl2DSpriteReplacement(scene->GetUniqueID(), player->GetSceneObject()->GetUniqueID());
        playerScene->RemoveConstraint(scene->GetUniqueID());
        effects->RemoveButton(scene, BlHash("customize_character_btn"));
        effects->RemoveButton(scene, BlHash("stats_btn"));
        effects->RemoveButton(scene, BlHash("unlock_btn"));
    } else {
        blSceneObject* playerScene = player->GetSceneObject();
        blSceneObject* merchantScene =
            reinterpret_cast<ICharacter*>(m_pMerchant)->As<CharacterBase>(nullptr)->GetSceneObject();
        playerScene->RemoveConstraint(scene->GetUniqueID());
        merchantScene->RemoveConstraint(scene->GetUniqueID());
        render->UnregisterBl2DSpriteReplacement(m_scenes[0]->GetUniqueID(),
            m_pCarousel6420->GetContainer()->GetUniqueID());
        render->UnregisterBl2DSpriteReplacement(m_scenes[0]->GetUniqueID(), BlHash("sell_corner_marker"));
        if (m_merchantUnknown == 0)
            render->UnregisterBl2DSpriteReplacement(m_scenes[0]->GetUniqueID(), BlHash("buy_corner_marker"));
        if (m_merchantFlipped != 0) {
            m_merchantFlipped = 0;
            merchantScene->FlipX();
            blSingleton<EpisodeManager>::Instance()->RefreshNPCs();
        }
        if (m_playerFlipped != 0) {
            m_playerFlipped = 0;
            playerScene->FlipX();
        }
    }
    effects->RemoveButton(scene, BlHash("close_btn"));
    effects->RemoveButton(scene, BlHash("merchant_tab_weapons"));
    effects->RemoveButton(scene, BlHash("merchant_tab_accessories"));
    effects->RemoveButton(scene, BlHash("merchant_tab_consumable"));
    effects->RemoveButton(scene, BlHash("tab_weapons"));
    effects->RemoveButton(scene, BlHash("tab_accessories"));
    effects->RemoveButton(scene, BlHash("tab_consumable"));
    effects->RemoveButton(scene, BlHash("tab_weapons_a"));
    effects->RemoveButton(scene, BlHash("tab_equipment_a"));
    render->UnregisterBl2DSpriteReplacement(m_scenes[0]->GetUniqueID(), m_pCarousel6424->GetContainer()->GetUniqueID());
    render->UnregisterBl2DSpriteReplacement(m_scenes[0]->GetUniqueID(), m_pNotification->GetUniqueID());
    if (m_pNotification != nullptr) {
        blSingleton<blObjectManager>::Instance()->PrepareToDelete(m_pNotification);
        m_pNotification = nullptr;
    }
    ClearCurrentOptions();
    ClearMerchantOptions();
    blSingleton<blTimer>::Instance()->RemoveDelay<InventoryState>(this);
    scene->RemoveEventCallback<InventoryState>(0x1f4, this, &InventoryState::SpriteTouchDown);
    scene->RemoveEventCallback<InventoryState>(0x1f5, this, &InventoryState::SpriteTouchUp);
    if (m_pCarousel6420 != nullptr) {
        m_pCarousel6420->RemoveEventCallback<InventoryState>(0x384, this, &InventoryState::ShopCarouselItemSelected);
        m_pCarousel6420->RemoveEventCallback<InventoryState>(0x386, this, &InventoryState::CarouselScrolled);
        m_pCarousel6424->RemoveEventCallback<InventoryState>(0x386, this, &InventoryState::CarouselScrolled);
    }
    m_pCarousel6424->RemoveEventCallback<InventoryState>(0x384, this, &InventoryState::InvCarouselItemSelected);
    if (m_pCarousel6424 != nullptr) {
        delete m_pCarousel6424;
        m_pCarousel6424 = nullptr;
    }
    if (m_pCarousel6420 != nullptr) {
        delete m_pCarousel6420;
        m_pCarousel6420 = nullptr;
    }
    for (u32 i = 0; i < 3; i++) {
        if (m_scenes[i] != nullptr) {
            blSingleton<blObjectManager>::Instance()->PrepareToDelete(m_scenes[i]);
            m_scenes[i] = nullptr;
        }
    }
    if (m_merchantUnknown != 0) {
        m_pMerchant->CleanMerchant();
        reinterpret_cast<ICharacter*>(m_pMerchant)->As<CharacterBase>(nullptr)->GetLevelObject()->Recycle();
    }
    m_pMerchant = nullptr;
    m_unknown641C = 0;
    m_pItemCard = nullptr;
    blSingleton<zfCombatController>::Instance()->ReturnFromStore();
    m_tab = 5;
    blSingleton<blRenderManager>::Instance()->ClearTextureAtlas(kZAMF_TemporaryAtlas, 1);
    m_merchantUnknown = 0;
    m_targetTab = 0;
}

// the merchant shop colours (inlined four times in ColourMerchantShop). name invented.
static void L_ColourShop(blSceneObject* scene, const char* frame, const char* background, const char* tab)
{
    scene->ColourBl2DSprite(BlHash("frame_merchant"), BlColour_FromHexString(frame));
    scene->ColourBl2DSprite(BlHash("shop_colour_bg"), BlColour_FromHexString(background));
    scene->ColourBl2DSprite(BlHash("info_bar_merchant"), BlColour_FromHexString(background));
    scene->ColourBl2DSprite(BlHash("merchant_tab_weapons_up_bg"), BlColour_FromHexString(frame));
    scene->ColourBl2DSprite(BlHash("merchant_tab_accessories_up_bg"), BlColour_FromHexString(frame));
    scene->ColourBl2DSprite(BlHash("merchant_tab_consumable_up_bg"), BlColour_FromHexString(frame));
    scene->ColourBl2DSprite(BlHash("merchant_tab_weapons_bg"), BlColour_FromHexString(tab));
    scene->ColourBl2DSprite(BlHash("merchant_tab_accessories_bg"), BlColour_FromHexString(tab));
    scene->ColourBl2DSprite(BlHash("merchant_tab_consumable_bg"), BlColour_FromHexString(tab));
}

// 0023fd54
void InventoryState::ColourMerchantShop(u32 name)
{
    blSceneObject* scene = m_scenes[0];
    if (BlHash("Violet") == name)
        L_ColourShop(scene, "f476e7", "43285a", "9d70b5");
    else if (BlHash("Raider") == name)
        L_ColourShop(scene, "47f8cc", "086059", "269c92");
    else if (BlHash("Blitz") == name)
        L_ColourShop(scene, "75a6ff", "1c4185", "3e68b6");
    else
        L_ColourShop(scene, "75a6ff", "1c4185", "3e68b6");
}

// 00240ec0
void InventoryState::InitializeScenes()
{
    blEffectManager* effects = blSingleton<blEffectManager>::Instance();
    blSceneNode* node = IGame::GetGrandParent()->GetNode();
    CharacterBase* player = blSingleton<EpisodeManager>::Instance()->GetPlayer()->As<CharacterBase>(nullptr);
    blRenderManager* render = blSingleton<blRenderManager>::Instance();
    m_unknown66C8 = player->GetSceneObject()->IsFlippedX() == 0;
    player->SetFacing(1);
    blVec2 centre = BlRect_GetCenter(BlGraphics_GetScreenRect());
    blSceneObject* scene = m_scenes[0];
    scene->SetRenderDepth(static_cast<blSceneObject::ERenderDepth_Level>(1));
    scene->SetTouchable(1);
    scene->SetPosition(centre);
    scene->FlipY();
    node->AddChild(scene);
    m_pCountDownText = blSceneObject::CreateAsFont(BlHash("CountdownText"), "XX:XX", GetDefaultFontForDevice(),
        kZAMF_DefaultFontMaterial, 0x20, static_cast<blTextAlign>(2), 1, __FILE__, 0x2b1);
    blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(scene, BlHash("item_refresh_timer"),
        m_pCountDownText);
    effects->MakeButton<InventoryState>(scene, BlHash("close_btn_up"), BlHash("close_btn_down"), this,
        &InventoryState::CloseEvent, 0, nullptr, 0, 0, blEffectManager::kDefaultButtonSound);
    if (m_pMerchant == nullptr && m_merchantUnknown == 0) {
        blSceneObject* playerScene = player->GetSceneObject();
        render->RegisterBl2DSpriteReplacement(scene, BlHash("idle_character_marker"), playerScene);
        playerScene->AddConstraint(scene->GetUniqueID(), 1);
        playerScene->SetSubFade(0.0f);
        playerScene->ClearAnimationQueue();
        effects->MakeButton<InventoryState>(scene, BlHash("customize_character_btn"),
            BlHash("customize_character_btn_down"), this, &InventoryState::Customize, 0, nullptr, 0, 0,
            blEffectManager::kDefaultButtonSound);
        effects->MakeButton<InventoryState>(scene, BlHash("stats_btn"), BlHash("stats_btn_down"), this,
            &InventoryState::Stats, 0, nullptr, 0, 0, blEffectManager::kDefaultButtonSound);
        Inventory* inventory = blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetInventory();
        u32 capacity = inventory->GetSoftCapacity();
        u32 maxCapacity = Inventory::GetMaxSoftCapacity();
        effects->MakeButton<InventoryState>(scene, BlHash("add_inventory_btn"), BlHash("add_inventory_btn_down"),
            this, &InventoryState::UnlockInventorySlotPrompt, 0, nullptr, 0, 0, blEffectManager::kDefaultButtonSound);
        HandleAddButton(capacity < maxCapacity);
    } else {
        blSingleton<blTimer>::Instance()->AddDelay<InventoryState>(100, this, &InventoryState::SetFacing, nullptr, 0);
        m_scenes[0]->HideBl2DSprite(BlHash("weapons_shop_notice_yellow"));
        m_scenes[0]->HideBl2DSprite(BlHash("equipment_shop_notice_yellow"));
        m_scenes[0]->HideBl2DSprite(BlHash("consumable_shop_notice_yellow"));
    }
    m_pSectionText = blSceneObject::CreateAsFont(BlHash("tab_section_text"), "", GetDefaultFontForDevice(),
        kZAMF_DefaultFontMaterial, 0x20, static_cast<blTextAlign>(2), 1, __FILE__, 0x2d6);
    m_pSlotCounterText = blSceneObject::CreateAsFont(BlHash("slot_counter_text"), "", GetDefaultFontForDevice(),
        kZAMF_DefaultFontMaterial, 0x20, static_cast<blTextAlign>(2), 1, __FILE__, 0x2d7);
    m_pSlotTotalText = blSceneObject::CreateAsFont(BlHash("slot_counter_total_text"), "", GetDefaultFontForDevice(),
        kZAMF_DefaultFontMaterial, 0x20, static_cast<blTextAlign>(2), 1, __FILE__, 0x2d8);
    m_pMerchantSectionText = blSceneObject::CreateAsFont(BlHash("tab_section_text_2"), "",
        GetDefaultFontForDevice(), kZAMF_DefaultFontMaterial, 0x20, static_cast<blTextAlign>(2), 1, __FILE__, 0x2d9);
    render->RegisterBl2DSpriteReplacement(scene, BlHash("section_text_marker"), m_pSectionText);
    render->RegisterBl2DSpriteReplacement(scene, BlHash("merchant_section_text_marker"), m_pMerchantSectionText);
    render->RegisterBl2DSpriteReplacement(scene, BlHash("bagslot_text_marker"), m_pSlotCounterText);
    render->RegisterBl2DSpriteReplacement(scene, BlHash("total_text_marker"), m_pSlotTotalText);
    blSingleton<blEffectManager>::Instance()->MakeButton<InventoryState>(scene, BlHash("merchant_tab_weapons"),
        BlHash("merchant_tab_weapons_up"), this, &InventoryState::OnSwitchMerchantTab, 0,
        reinterpret_cast<void*>(static_cast<uintptr_t>(kMetatype_Weapon)), 0, 0, blEffectManager::kDefaultButtonSound);
    blSingleton<blEffectManager>::Instance()->MakeButton<InventoryState>(scene, BlHash("merchant_tab_accessories"),
        BlHash("merchant_tab_accessories_up"), this, &InventoryState::OnSwitchMerchantTab, 0,
        reinterpret_cast<void*>(static_cast<uintptr_t>(kMetatype_Equipment)), 0, 0,
        blEffectManager::kDefaultButtonSound);
    blSingleton<blEffectManager>::Instance()->MakeButton<InventoryState>(scene, BlHash("merchant_tab_consumable"),
        BlHash("merchant_tab_consumable_up"), this, &InventoryState::OnSwitchMerchantTab, 0,
        reinterpret_cast<void*>(static_cast<uintptr_t>(kMetatype_Item)), 0, 0, blEffectManager::kDefaultButtonSound);
    blSingleton<blEffectManager>::Instance()->MakeButton<InventoryState>(scene, BlHash("tab_weapons"),
        BlHash("tab_weapons_up"), this, &InventoryState::SpriteTouchUp, 0,
        reinterpret_cast<void*>(static_cast<uintptr_t>(kTabName_Weapons)), 0, 0, blEffectManager::kDefaultButtonSound);
    blSingleton<blEffectManager>::Instance()->MakeButton<InventoryState>(scene, BlHash("tab_accessories"),
        BlHash("tab_accessories_up"), this, &InventoryState::SpriteTouchUp, 0,
        reinterpret_cast<void*>(static_cast<uintptr_t>(kTabName_Equipment)), 0, 0,
        blEffectManager::kDefaultButtonSound);
    blSingleton<blEffectManager>::Instance()->MakeButton<InventoryState>(scene, BlHash("tab_consumable"),
        BlHash("tab_consumable_up"), this, &InventoryState::SpriteTouchUp, 0,
        reinterpret_cast<void*>(static_cast<uintptr_t>(kTabName_Consumables)), 0, 0,
        blEffectManager::kDefaultButtonSound);
    blSingleton<blEffectManager>::Instance()->MakeButton<InventoryState>(scene, BlHash("tab_weapons_a"),
        BlHash("tab_weapons_a_up"), this, &InventoryState::SpriteTouchUp, 0,
        reinterpret_cast<void*>(static_cast<uintptr_t>(kTabName_WeaponA)), 0, 0, blEffectManager::kDefaultButtonSound);
    blSingleton<blEffectManager>::Instance()->MakeButton<InventoryState>(scene, BlHash("tab_equipment_a"),
        BlHash("tab_equipment_a_up"), this, &InventoryState::SpriteTouchUp, 0,
        reinterpret_cast<void*>(static_cast<uintptr_t>(kTabName_EquipmentA)), 0, 0,
        blEffectManager::kDefaultButtonSound);
}

// the carousel setup (inlined twice in CreateCarousels). name invented.
static blCarousel* L_CreateCarousel(blSceneObject* scene, const char* container, u32 cropMarker, u32 centreMarker)
{
    blSceneObject* object = blSingleton<blSceneObjectManager>::Instance()->CreateSceneObject(BlHash(container));
    blRect bounds = scene->GetSpriteBounds(cropMarker, kZAMF_TemporaryAtlas);
    blCarousel* carousel = new blCarousel(object, BlRect_GetDimensions(bounds));
    carousel->SetScrollboundsAdjustment(-InventoryState::kCarousel_VerticalHeightAdjustment, 0.0f);
    carousel->MakeVertical(1);
    carousel->SetEffect(static_cast<blCarousel::ESpecialEffect>(5), 1);
    carousel->SetEffect(static_cast<blCarousel::ESpecialEffect>(3), 0);
    carousel->SetEffect(static_cast<blCarousel::ESpecialEffect>(0), 0);
    carousel->SetEffect(static_cast<blCarousel::ESpecialEffect>(4), 0);
    carousel->SetEffect(static_cast<blCarousel::ESpecialEffect>(2), 0);
    carousel->SetEffect(static_cast<blCarousel::ESpecialEffect>(1), 0);
    carousel->SetEffect(static_cast<blCarousel::ESpecialEffect>(7), 1);
    carousel->SetSpaceBetweenItems(10.0f);
    carousel->SetScrollThreshold(15.0f);
    blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(scene, centreMarker, object);
    scene->HideBl2DSprite(cropMarker);
    return carousel;
}

// 003afd00
const f32 InventoryState::kCarousel_VerticalHeightAdjustment = 45.0f;

// 00241f9c
void InventoryState::CreateCarousels()
{
    blSceneObject* scene = m_scenes[0];
    m_cardsPerColumn = 3;
    if (m_pMerchant != nullptr || m_merchantUnknown != 0) {
        m_cardsPerColumn = 2;
        m_pCarousel6420 = L_CreateCarousel(scene, "shop_container", kShopCrop_Marker, kShopCenter_Marker);
    }
    m_pCarousel6424 = L_CreateCarousel(scene, "inventory_container", kInventoryCrop_Marker, kInventoryCenter_Marker);
}

// 00245ea0: the buy-a-slot popup, with a cash and/or a gold option by the next slot's cost (user data 1 pays cash).
void InventoryState::UnlockInventorySlotPrompt(blEvent* event)
{
    char cashText[0x80];
    char goldText[0x80];
    blPopup* popup = blSingleton<blPopup>::Instance();
    blStringManager* strings = blSingleton<blStringManager>::Instance();
    zamf::SSlotCost cost = blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetInventory()->GetInventorySlotCost();
    blPopup::PopUpInformation info;
    BlStrCpy(info.text, strings->GetString(BlHash("inventory_slot_body")), 0x204);
    BlStrCpy(info.title, strings->GetString(BlHash("inventory_slot_title")), 0x80);
    // printed and never used
    BlStrPrintf(__FILE__, __LINE__, cashText, 0x80, "%u", cost.values[0]);
    BlStrPrintf(__FILE__, __LINE__, goldText, 0x80, "%u", cost.values[1]);
    blPopup::EPopUpType type;
    if (cost.values[1] == 0 && cost.values[0] != 0) {
        type = static_cast<blPopup::EPopUpType>(2);
        info.cost1 = cost.values[0];
        info.currency1 = BlHash("cash");
        BlStrCpy(info.option1Text, strings->GetString(BlHash("inventory_button")), 0x80);
        BlStrCpy(info.option2Text, strings->GetString(BlHash("inventory_button_cancel")), 0x80);
        popup->SetOption1Callback<InventoryState>(&info, this, &InventoryState::ConfirmSlotPurchase,
            reinterpret_cast<void*>(1));
    } else if (cost.values[0] == 0 && cost.values[1] != 0) {
        type = static_cast<blPopup::EPopUpType>(2);
        info.cost1 = cost.values[1];
        info.currency1 = BlHash("gold");
        BlStrCpy(info.option1Text, strings->GetString(BlHash("inventory_button_cancel")), 0x80);
        BlStrCpy(info.option2Text, strings->GetString(BlHash("inventory_button")), 0x80);
        popup->SetOption2Callback<InventoryState>(&info, this, &InventoryState::ConfirmSlotPurchase, nullptr);
    } else {
        type = static_cast<blPopup::EPopUpType>(3);
        info.cost1 = cost.values[0];
        info.currency1 = BlHash("cash");
        info.cost2 = cost.values[1];
        info.currency2 = BlHash("gold");
        BlStrCpy(info.option1Text, strings->GetString(BlHash("inventory_button")), 0x80);
        BlStrCpy(info.option2Text, strings->GetString(BlHash("inventory_button")), 0x80);
        popup->SetOption1Callback<InventoryState>(&info, this, &InventoryState::ConfirmSlotPurchase,
            reinterpret_cast<void*>(1));
        popup->SetOption2Callback<InventoryState>(&info, this, &InventoryState::ConfirmSlotPurchase, nullptr);
    }
    popup->SetCloseCallback<InventoryState>(&info, this, &InventoryState::DummyCallback, nullptr);
    popup->ShowPopup(type, &info);
}

// 0023fc3c
void InventoryState::Pause()
{
    m_scenes[0]->SetVisible(0);
    m_scenes[0]->SetTouchable(0);
}

// 0023fc9c
void InventoryState::Resume()
{
    m_scenes[0]->SetVisible(1);
    m_scenes[0]->SetTouchable(1);
}

// 0023fd04
void InventoryState::Update(IGame* game)
{
}

// 0023fd30
blSceneObject* InventoryState::GetMainScene() const
{
    return const_cast<InventoryState*>(this)->m_scenes[0];
}

// 002422c4
void InventoryState::SetMerchant(DMerchant* merchant, int unknown)
{
    m_pMerchant = merchant;
    m_merchantUnknown = unknown;
    if (m_pMerchant != nullptr)
        m_pMerchant->RefreshMerchant(m_merchantUnknown);
}

// 00244a10
void InventoryState::DenyUnlockEquipmentSlot(blEvent* event)
{
}

// 00245da4
void InventoryState::SpriteTouchDown(blEvent* event)
{
}

// 00246650: warns first when the new equipment lowers the max health or energy below the current values.
void InventoryState::CloseEvent(blEvent* event)
{
    DPlayer* player = blSingleton<EpisodeManager>::Instance()->GetPlayer();
    u32 maxHealth = player->GetAttributeValue(ICharacter::kAttributeMaxHealth);
    u32 health = player->GetAttributeValue(ICharacter::kAttributeHealth);
    u32 maxEnergy = player->GetAttributeValue(ICharacter::kAttributeMaxEnergy);
    u32 energy = player->GetAttributeValue(ICharacter::kAttributeEnergy);
    bool loseEnergy = false;
    bool loseHealth = false;
    if (maxEnergy < m_unknown66A4) {
        if (m_unknown66A4 < energy || energy <= maxEnergy)
            loseEnergy = false;
        else
            loseEnergy = true;
    }
    if (maxHealth < m_maxHealth && maxHealth < health)
        loseHealth = true;
    if (loseHealth || loseEnergy) {
        blPopup::PopUpInformation info;
        L_BlStrCpy(info.option1Text, blSingleton<blStringManager>::Instance()->GetLocalizedString("Accept", 0x81), 0x80,
            __FILE__, 0x914);
        L_BlStrCpy(info.option2Text, blSingleton<blStringManager>::Instance()->GetLocalizedString("Cancel", 0x81), 0x80,
            __FILE__, 0x915);
        L_BlStrCpy(info.title, blSingleton<blStringManager>::Instance()->GetLocalizedString("Uh OH!", 0x81), 0x80,
            __FILE__, 0x916);
        blSingleton<blPopup>::Instance()->SetOption1Callback<InventoryState>(&info, this,
            &InventoryState::ApplyNewEquipmentStatsAndClose, nullptr);
        BlStrPrintf(__FILE__, 0x919, info.text, 0x204, blSingleton<blStringManager>::Instance()->GetLocalizedString(
            "Your change of equipment means that you will lose", 0x81));
        char line[0x100];
        if (loseHealth) {
            const char* format = blSingleton<blStringManager>::Instance()->GetLocalizedString(" %u Health %s\n", 0x81);
            const char* conjunction =
                loseEnergy ? blSingleton<blStringManager>::Instance()->GetLocalizedString("and ", 0x81) : "";
            BlStrPrintf(__FILE__, 0x91c, line, sizeof(line), format, health - maxHealth, conjunction);
            BlStrCat(info.text, line, 0x204);
        }
        if (loseEnergy) {
            BlStrPrintf(__FILE__, 0x921, line, sizeof(line),
                blSingleton<blStringManager>::Instance()->GetLocalizedString(" %u Energy\n", 0x81), energy - maxEnergy);
            BlStrCat(info.text, line, 0x204);
        }
        blSingleton<blPopup>::Instance()->ShowPopup(static_cast<blPopup::EPopUpType>(1), &info);
    } else {
        blSingleton<EpisodeManager>::Instance()->SetEnteringFullScreenUI(1);
        blSceneObject* scene = m_scenes[0];
        blSingleton<blTweener>::Instance()
            ->AddTween(scene, kZAMF_LocationFadeDurationMS, static_cast<blTweener::ETweenProgress_Style>(0))
            ->TweenFade(1.0f)
            ->WithCallback(&blStateManager::PopTransitionCallback, nullptr);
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
    }
}

// 00247530
void InventoryState::FlipCard_Final(blEvent* event)
{
    static_cast<blGameObject*>(event->m_pUserData)->SetTouchable(1);
    m_flipping = 0;
}

// 002477b4
int InventoryState::SelectingDisabledItem(blLevelObject* object)
{
    return 0;
}

// 0024a700
void InventoryState::DummyCallback(blEvent* event)
{
}

// 0024a72c
int InventoryState::HandleBackKey()
{
    CloseEvent(nullptr);
    return 1;
}

// 002457f4: highlights the cards of the selected items (inventory cards of the active tab, then merchant cards).
void InventoryState::HighlightSelections()
{
    for (u32 i = 0; i < m_inventoryCards.count; i++) {
        for (u32 j = 0; j < m_selections.GetNumItems(); j++) {
            SCardSelection* selection = &m_selections[j];
            blLevelObject* item = selection->pItem;
            if (item == nullptr)
                continue;
            if (item->GetMetatype() == GetActiveTabMetatype() && m_inventoryCards.cards[i].pObject == item) {
                ConfigureCardHighlight(m_inventoryCards.cards[i].pCard, selection->slot);
                break;
            }
        }
    }
    for (u32 i = 0; i < m_merchantCards.count; i++) {
        for (u32 j = 0; j < m_selections.GetNumItems(); j++) {
            SCardSelection* selection = &m_selections[j];
            blLevelObject* item = selection->pItem;
            if (item != nullptr && m_merchantCards.cards[i].pObject == item) {
                ConfigureCardHighlight(m_merchantCards.cards[i].pCard, selection->slot);
                break;
            }
        }
    }
}

// 002459a4: selects the equipped items of the tab's kind (weapons on tabs 0/3, equipment on 1/4).
void InventoryState::PreselectItems(blCarousel* carousel)
{
    if (carousel == nullptr)
        return;
    for (u32 i = 0; i < m_selections.GetNumItems(); i++) {
        if (m_selections[i].pItem == nullptr)
            m_selections.RemoveAllItems();
    }
    DPlayer* player = blSingleton<EpisodeManager>::Instance()->GetPlayer();
    blLevelObject* weaponA = player->GetEquippedItem((DPlayer::EPlayerEquip_Type)0);
    blLevelObject* weaponB = player->GetEquippedItem((DPlayer::EPlayerEquip_Type)1);
    blLevelObject* equipmentA = player->GetEquippedItem((DPlayer::EPlayerEquip_Type)2);
    blLevelObject* equipmentB = player->GetEquippedItem((DPlayer::EPlayerEquip_Type)3);
    SCardSelection selection;
    if (m_tab == 0 || m_tab == 3) {
        if (weaponA != nullptr) {
            selection.slot = 0;
            selection.pItem = weaponA;
            m_selections.PushBack(selection);
        }
        if (weaponB != nullptr) {
            selection.slot = 1;
            selection.pItem = weaponB;
            m_selections.PushBack(selection);
        }
    } else if (m_tab == 1 || m_tab == 4) {
        if (equipmentA != nullptr) {
            selection.slot = 0;
            selection.pItem = equipmentA;
            m_selections.PushBack(selection);
        }
        if (equipmentB != nullptr) {
            selection.slot = 1;
            selection.pItem = equipmentB;
            m_selections.PushBack(selection);
        }
    }
}

// 00245b14: unhighlights every card of the carousel and forgets the selections.
void InventoryState::DeselectPreviousSelection(blCarousel* carousel)
{
    blRenderManager* render = blSingleton<blRenderManager>::Instance();
    if (carousel == nullptr)
        return;
    u32 count = carousel->GetNumItems();
    blSceneNode* item = carousel->GetContainer()->GetNode()->GetFirstChild();
    for (u32 i = 0; i < count; i++) {
        for (blSceneNode* node = item->GetFirstChild(); node != nullptr; node = node->GetNextSibling()) {
            blSceneObject* card = node->GetObject();
            Factory::UnhighlightCard(card);
            render->UnregisterBl2DSpriteReplacement(card->GetUniqueID(), m_scenes[2]->GetUniqueID());
        }
        item = item->GetNextSibling();
    }
    m_selections.Free();
}

// 00247558
void InventoryState::CarouselScrolled(blEvent* event)
{
    blCarousel* carousel = static_cast<blCarousel*>(event->m_pUserData);
    DeselectPreviousSelection(carousel);
    PreselectItems(carousel);
    HighlightSelections();
    m_pSelected = nullptr;
    if (!blSingleton<blPopup>::Instance()->IsActive())
        m_pSelectedItem = nullptr;
    m_unknown6698 = 0;
}

// 002475c8
void InventoryState::ShopCarouselItemSelected(blEvent* event)
{
    m_unknown6694 = 1;
    IGame::GetGrandParent()->AddEventCallback<InventoryState>(0x65, this, &InventoryState::ProcessMerchantTouch,
        nullptr);
}

// 00247620: the first touch after a merchant card was picked selects it (and sets up its confirm button), the
// second confirms.
void InventoryState::ProcessMerchantTouch(blEvent* event)
{
    IGame::GetGrandParent()->RemoveEventCallback<InventoryState>(0x65, this, &InventoryState::ProcessMerchantTouch);
    if (m_unknown668C != 0 || m_flipping != 0 || m_unknown6694 == 0)
        return;
    DeselectPreviousSelection(m_pCarousel6424);
    DeselectPreviousSelection(m_pCarousel6420);
    if (m_unknown6688 == 0 && m_unknown6684 != 0) {
        m_unknown6684 = 0;
        m_pSelected = nullptr;
        m_pSelectedItem = nullptr;
        return;
    }
    m_unknown6638 = 0;
    if (m_unknown6698 == 0) {
        m_unknown6698++;
        m_unknown6688 = 1;
        m_unknown6684 = 0;
        if (m_pSelected != nullptr) {
            SCardSelection selection;
            selection.slot = 2;
            selection.pItem = m_pSelectedItem;
            m_selections.PushBack(selection);
            SetUpConfirmationButton(static_cast<blSceneObject*>(m_pSelected), m_unknown6638);
        }
    } else {
        m_unknown6698 = 0;
        ConfirmButton(nullptr);
    }
    PreselectItems(m_pCarousel6424);
    HighlightSelections();
}

// 002477c4
void InventoryState::InvCarouselItemSelected(blEvent* event)
{
    m_unknown6694 = 1;
    IGame::GetGrandParent()->AddEventCallback<InventoryState>(0x65, this, &InventoryState::ProcessInventoryTouch,
        nullptr);
}

// 0024781c: the touch up after an inventory card was picked: sets the confirm mode (1 sell, 2 use, 3 merchant tab,
// 4 identify), then the first touch selects the card (equipment is equipped or swapped at once), the second
// confirms. the callback removes itself on every path.
void InventoryState::ProcessInventoryTouch(blEvent* event)
{
    blSceneObject* parent = IGame::GetGrandParent();
    DPlayer* player = blSingleton<EpisodeManager>::Instance()->GetPlayer();
    auto stop = [&]() {
        parent->RemoveEventCallback<InventoryState>(0x65, this, &InventoryState::ProcessInventoryTouch);
    };
    if (m_unknown668C != 0 || m_pSelectedItem == nullptr) {
        stop();
        return;
    }
    if (m_pMerchant == nullptr && m_merchantUnknown == 0) {
        if (m_unknown641C != 0)
            m_unknown6638 = 3;
        else if (L_IsItemIdentified(m_pSelectedItem, player->GetInventory()) != 0)
            m_unknown6638 = 2;
        else
            m_unknown6638 = 4;
    } else {
        if (m_merchantUnknown != 0) {
            stop();
            return;
        }
        m_unknown6638 = 1;
    }
    if (SelectingDisabledItem(m_pSelectedItem) != 0 || m_pSelectedItem == nullptr ||
        m_pSelectedItem->GetMetatype() != GetActiveTabMetatype() || m_flipping != 0) {
        stop();
        return;
    }
    DeselectPreviousSelection(m_pCarousel6424);
    DeselectPreviousSelection(m_pCarousel6420);
    if (m_unknown6684 == 0 && m_unknown6688 != 0) {
        m_unknown6688 = 0;
        m_pSelected = nullptr;
        m_pSelectedItem = nullptr;
        stop();
        return;
    }
    if (m_unknown6698 != 0) {
        m_unknown6698 = 0;
        ConfirmButton(nullptr);
    } else {
        m_unknown6698++;
        m_unknown6684 = 1;
        m_unknown6688 = 0;
        if (m_pSelected != nullptr && (m_unknown6638 == 1 || m_unknown6638 == 4)) {
            CardFactory<InventoryState>::HighlightCard(static_cast<blSceneObject*>(m_pSelected),
                GetColourForCurrentTab(2), 2);
            SetUpConfirmationButton(static_cast<blSceneObject*>(m_pSelected), m_unknown6638);
        } else if (m_pSelected != nullptr && m_unknown6638 == 3) {
            CardFactory<InventoryState>::HighlightCard(static_cast<blSceneObject*>(m_pSelected),
                GetColourForCurrentTab(2), 2);
            SetUpConfirmationButton(static_cast<blSceneObject*>(m_pSelected), m_unknown6638);
        } else if (m_pSelected == nullptr || m_unknown6638 != 2) {
            m_unknown6698 = 0;
            m_pSelected = nullptr;
            m_pSelectedItem = nullptr;
            stop();
            return;
        } else {
            bool selected = false;
            if (m_tab == 2) {
                // a usable item with a bonus waits for the confirm button
                bool bonus = L_HasBonusValue4(m_pSelectedItem) || L_HasBonus(m_pSelectedItem);
                if (bonus)
                    SetUpConfirmationButton(static_cast<blSceneObject*>(m_pSelected), m_unknown6638);
                else
                    m_unknown6698 = 0;
                selected = true;
            } else {
                blLevelObject* first = nullptr;
                blLevelObject* second = nullptr;
                if (m_tab == 1) {
                    first = player->GetEquippedItem(static_cast<DPlayer::EPlayerEquip_Type>(2));
                    second = player->GetEquippedItem(static_cast<DPlayer::EPlayerEquip_Type>(3));
                } else if (m_tab == 0) {
                    first = player->GetEquippedItem(static_cast<DPlayer::EPlayerEquip_Type>(0));
                    second = player->GetEquippedItem(static_cast<DPlayer::EPlayerEquip_Type>(1));
                }
                if (m_pSelectedItem == first || m_pSelectedItem == second) {
                    UnEquipItem(nullptr);
                    m_unknown6698 = 0;
                    m_pSelected = nullptr;
                    m_pSelectedItem = nullptr;
                } else if (first == nullptr || second == nullptr) {
                    EquipItem(nullptr);
                    m_unknown6698 = 0;
                    selected = true;
                } else {
                    UnEquipItem(nullptr);
                    if (m_pSelectedItem == first || m_pSelectedItem == second) {
                        m_unknown6698 = 0;
                        m_pSelected = nullptr;
                        m_pSelectedItem = nullptr;
                    } else {
                        EquipItem(nullptr);
                        m_unknown6698 = 0;
                    }
                }
            }
            if (selected) {
                SCardSelection selection = { m_pSelectedItem, 2 };
                m_selections.PushBack(selection);
            }
        }
    }
    PreselectItems(m_pCarousel6424);
    HighlightSelections();
    stop();
}

// 00248bbc
void InventoryState::OnObjectRefDestroyed(blEvent* event)
{
    if (blSingleton<blStateManager>::Instance()->CurrentState() == static_cast<blGameState*>(this)) {
        blSceneObject* object = static_cast<blSceneObject*>(event->m_pUserData);
        blRenderManagerEvent reload(0x5dd, kZAMF_SceneAtlas);
        object->Reload(&reload);
    }
}

// 0024a3ac
void InventoryState::Customize(blEvent* event)
{
    blSceneObject* scene = m_scenes[0];
    blGameState* state = blSingleton<CustomizationState>::Instance();
    blSingleton<blTweener>::Instance()
        ->AddTween(scene, kZAMF_LocationFadeDurationMS, static_cast<blTweener::ETweenProgress_Style>(0))
        ->TweenFade(1.0f)
        ->WithCallback(&blStateManager::ChangeTransitionCallback, state);
}

// 0024a574
void InventoryState::Stats(blEvent* event)
{
    blSceneObject* scene = m_scenes[0];
    blGameState* state = blSingleton<PlayerStatusState>::Instance();
    blSingleton<blTweener>::Instance()
        ->AddTween(scene, kZAMF_LocationFadeDurationMS, static_cast<blTweener::ETweenProgress_Style>(0))
        ->TweenFade(1.0f)
        ->WithCallback(&blStateManager::ChangeTransitionCallback, state);
}

// 0024a5f4
void InventoryState::IdentifyScaleEffect(blEvent* event)
{
    blSceneObject* card = static_cast<blSceneObject*>(event->m_pUserData);
    blSingleton<blTweener>::Instance()
        ->AddTween(card, 100, static_cast<blTweener::ETweenProgress_Style>(0))
        ->TweenScaleX(1.0f)
        ->TweenScaleY(1.0f)
        ->WithCallback<InventoryState>(this, &InventoryState::IdentifyScaleFinished, card);
    m_pIdentifyItem = nullptr;
}

// 0024a67c
void InventoryState::IdentifyScaleFinished(blEvent* event)
{
    blSceneObject* card = static_cast<blSceneObject*>(event->m_pUserData);
    blSceneObject* effect = blSceneObject::CreateAsParticleEmitter("identify_effect", BlHash("identify_burst"),
        kZAMF_TemporaryAtlas, kZAMF_DefaultMaterial);
    if (effect != nullptr) {
        card->GetNode()->AddChild(effect);
        effect->SetRenderDepth(static_cast<blSceneObject::ERenderDepth_Level>(3));
        effect->StartParticleEffect();
    }
}

// shows or hides a tab's unseen-item notice (inlined three times in SwitchToTab). name invented.
static void L_ShowUnseenNotice(blSceneObject* scene, int unseen, const char* sprite)
{
    if (unseen)
        scene->ShowBl2DSprite(BlHash(sprite), 0);
    else
        scene->HideBl2DSprite(BlHash(sprite));
}

// 00242444: force switches even to the current tab.
void InventoryState::SwitchToTab(u32 tab, int force)
{
    blStringManager* strings = blSingleton<blStringManager>::Instance();
    if (force == 0 && m_tab == tab)
        return;
    if (m_pItemCard != nullptr && force == 0) {
        RefreshTab(nullptr);
        return;
    }
    if (tab == 2 && m_unknown6638 == 3) {
        blSingleton<blPopup>::Instance()->ShowOKPopup(strings->GetString(BlHash("repair_item_title_no")),
            strings->GetString(BlHash("repair_item_body_no")));
        return;
    }
    blSceneObject* scene = m_scenes[0];
    scene->ShowBl2DSprite(kTabName_Consumables, 0);
    scene->HideBl2DSprite(kTabName_Consumables_Up);
    scene->HideBl2DSprite(kTabName_WeaponA_Up);
    scene->HideBl2DSprite(kTabName_EquipmentA_Up);
    if (m_pMerchant != nullptr || m_merchantUnknown != 0) {
        scene->ShowBl2DSprite(kTabName_Weapons, 0);
        scene->ShowBl2DSprite(kTabName_Equipment, 0);
        scene->HideBl2DSprite(kTabName_Weapons_Up);
        scene->HideBl2DSprite(kTabName_Equipment_Up);
    }
    DeselectPreviousSelection(m_pCarousel6424);
    DeselectPreviousSelection(m_pCarousel6420);
    ClearCurrentOptions();
    blSingleton<blEffectManager>::Instance()->EnableButton(scene, kTabName_WeaponA);
    blSingleton<blEffectManager>::Instance()->EnableButton(scene, kTabName_Consumables);
    blSingleton<blEffectManager>::Instance()->EnableButton(scene, kTabName_EquipmentA);
    blSingleton<blEffectManager>::Instance()->EnableButton(scene, kTabName_Equipment);
    blSingleton<blEffectManager>::Instance()->EnableButton(scene, kTabName_Weapons);
    if (tab == 0) {
        blSingleton<blEffectManager>::Instance()->DisableButton(scene, kTabName_WeaponA, 1);
        m_activeTabMetatype = kMetatype_Weapon;
        scene->SetAnimState(static_cast<blSceneObject::EBl2DAnim_State>(2), BlHash("ambient"), 0);
        scene->ShowBl2DSprite(kTabName_WeaponA_Up, 0);
    } else if (tab == 1) {
        blSingleton<blEffectManager>::Instance()->DisableButton(scene, kTabName_EquipmentA, 1);
        m_activeTabMetatype = kMetatype_Equipment;
        scene->ShowBl2DSprite(kTabName_EquipmentA_Up, 0);
        scene->SetAnimState(static_cast<blSceneObject::EBl2DAnim_State>(2), BlHash("ambient"), 0);
    } else if (tab == 2) {
        blSingleton<blEffectManager>::Instance()->DisableButton(scene, kTabName_Consumables, 1);
        m_activeTabMetatype = kMetatype_Item;
        scene->ShowBl2DSprite(kTabName_Consumables_Up, 0);
        scene->SetAnimState(static_cast<blSceneObject::EBl2DAnim_State>(2), BlHash("ambient"), 0);
    } else if (tab == 3) {
        blSingleton<blEffectManager>::Instance()->DisableButton(scene, kTabName_Weapons, 1);
        m_activeTabMetatype = kMetatype_Weapon;
        scene->ShowBl2DSprite(kTabName_Weapons_Up, 0);
    } else if (tab == 4) {
        blSingleton<blEffectManager>::Instance()->DisableButton(scene, kTabName_Equipment, 1);
        m_activeTabMetatype = kMetatype_Equipment;
        scene->ShowBl2DSprite(kTabName_Equipment_Up, 0);
    }
    m_tab = tab;
    L_ShowUnseenNotice(m_scenes[0], CheckItemListForUnseen(kMetatype_Item,
        blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetInventory()), "consumable_notice_yellow");
    L_ShowUnseenNotice(m_scenes[0], CheckItemListForUnseen(kMetatype_Weapon,
        blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetInventory()), "weapons_notice_yellow");
    L_ShowUnseenNotice(m_scenes[0], CheckItemListForUnseen(kMetatype_Equipment,
        blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetInventory()), "equipment_notice_yellow");
    DisplayOptionsForTab(tab);
    UpdateSectionText();
    PreselectItems(m_pCarousel6424);
    HighlightSelections();
}

// 00242a3c
void InventoryState::UpdateSectionText()
{
    switch (m_tab) {
    case 0:
        m_pSectionText->SetText(blSingleton<blStringManager>::Instance()->GetLocalizedString("Weapons", 0x81), 0x20,
            __FILE__, 0x433);
        break;
    case 1:
        m_pSectionText->SetText(blSingleton<blStringManager>::Instance()->GetLocalizedString("Equipment", 0x81), 0x20,
            __FILE__, 0x436);
        break;
    case 2:
        m_pSectionText->SetText(blSingleton<blStringManager>::Instance()->GetLocalizedString("Supplies", 0x81), 0x20,
            __FILE__, 0x439);
        break;
    case 3:
        m_pSectionText->SetText(blSingleton<blStringManager>::Instance()->GetLocalizedString("Weapons", 0x81), 0x20,
            __FILE__, 0x43c);
        break;
    case 4:
        m_pSectionText->SetText(blSingleton<blStringManager>::Instance()->GetLocalizedString("Equipment", 0x81), 0x20,
            __FILE__, 0x43f);
        break;
    default:
        m_pSectionText->SetText("", 0x20, __FILE__, 0x442);
        break;
    }
    Inventory* inventory = blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetInventory();
    u32 capacity = inventory->GetCapacity();
    u32 count = inventory->NumItems();
    char text[0x20];
    BlStrPrintf(__FILE__, 0x44d, text, sizeof(text),
        blSingleton<blStringManager>::Instance()->GetLocalizedString("%u/%u", 0x81), count, capacity);
    m_pSlotCounterText->SetText(text, 0x20, __FILE__, 0x44e);
    BlMemZero(text, sizeof(text));
    // the "Total" string has no format, the capacity argument is unused
    BlStrPrintf(__FILE__, 0x451, text, sizeof(text),
        blSingleton<blStringManager>::Instance()->GetLocalizedString("Total", 0x81), capacity);
    m_pSlotTotalText->SetText(text, 0x20, __FILE__, 0x452);
}

// 00242de8
void InventoryState::DisplayOptionsForTab(u32 tab)
{
    DPlayer* player = blSingleton<EpisodeManager>::Instance()->GetPlayer();
    if (player == nullptr)
        return;
    BuildItemList(m_activeTabMetatype, player->GetInventory(), &m_items10C, m_unknown641C == 0);

    // an equipment tab with its second slot still locked gets an unlock card first
    u32 slotLocked = 1;
    u32 slot = 0;
    if (m_pMerchant == nullptr && (m_tab == 0 || m_tab == 1) && m_merchantUnknown == 0) {
        if (m_tab == 0) {
            slotLocked = !player->IsEquipmentSlotUnlocked(1);
            slot = 1;
        } else if (m_tab == 1) {
            slotLocked = !player->IsEquipmentSlotUnlocked(3);
            slot = 3;
        }
        if (slotLocked) {
            Factory::SItemCard* card = &m_inventoryCards.cards[m_inventoryCards.count];
            *card = Factory::CreateCard("unlock_slot_card", nullptr, player->GetInventory(), 0, 0x40000, this,
                nullptr, nullptr, &InventoryState::UnlockEquipmentPrompt, slot);
            card->metatype = s_equipSlot;
            Factory::SwitchMode(card, 4);
            m_inventoryCards.count++;
        }
    }

    Inventory* inventory = player->GetInventory();
    u32 capacity = inventory->GetCapacity();
    u32 used = inventory->NumItems();
    int empty = capacity - used;
    u32 softCapacity = inventory->GetSoftCapacity();
    u32 maxSoftCapacity = Inventory::GetMaxSoftCapacity();
    int canBuySlot = softCapacity < maxSoftCapacity && m_pMerchant == nullptr && m_merchantUnknown == 0 ? 1 : 0;
    HandleAddButton(canBuySlot);

    // the customization of the equipment, its opposite gender version for a female player
    auto customizationFor = [](blLevelObject* object) {
        CustomizationManager::SCustomization* customization =
            blSingleton<CustomizationManager>::Instance()->GetCustomizationByID(L_GetGoodsCustomization(object));
        CustomizationManager::SCustomization* opposite =
            blSingleton<CustomizationManager>::Instance()->FindOppositeGenderVersion(customization);
        if (blSingleton<EpisodeManager>::Instance()->GetPlayer()->As<CharacterBase>(nullptr)->GetGender() == 2 &&
            opposite != nullptr)
            customization = opposite;
        return customization;
    };

    char name[0x80];
    for (u32 i = 0; i < m_items10C.count; i++) {
        BlStrPrintf(__FILE__, 0x4a6, name, sizeof(name), "inv_item_card_%u", i);
        Factory::SItemCard* card = &m_inventoryCards.cards[m_inventoryCards.count];
        blLevelObject* item = m_items10C.items[i];
        if (m_unknown641C == 0) {
            if (m_pMerchant == nullptr && m_merchantUnknown == 0) {
                if (item->GetMetatype() == kMetatype_Equipment) {
                    u32 identified = L_IsItemIdentified(item, player->GetInventory());
                    bool unseen = L_IsItemUnseen(item, player->GetInventory());
                    if (!identified) {
                        *card = Factory::CreateCard(name, item, player->GetInventory(), 1, 0x2820, this,
                            &InventoryState::InfoButton, &InventoryState::BackButton, &InventoryState::TrashButton, 0);
                        L_MarkItemSeen(item, player->GetInventory());
                    } else {
                        u32 features = 0x57c2;
                        if (unseen) {
                            features |= 0x800;
                            L_MarkItemSeen(item, player->GetInventory());
                        }
                        *card = Factory::CreateCard(name, item, 1, customizationFor(item), features, this,
                            &InventoryState::InfoButton, &InventoryState::BackButton, &InventoryState::TrashButton);
                        // the item just identified grows in
                        if (m_pIdentifyItem == item) {
                            blSingleton<blTweener>::Instance()->AddTween(card->pCard, 0xfa, blTweener::kTweenProgressLinear)
                                ->SetProgressStyle(static_cast<blTweener::ETweenProgress_Style>(1))
                                ->TweenScaleX(1.2f)
                                ->TweenScaleY(1.2f)
                                ->WithCallback(this, &InventoryState::IdentifyScaleEffect, card->pCard);
                        }
                    }
                } else {
                    u32 features = 0x35ee;
                    if (L_IsItemUnseen(item, player->GetInventory())) {
                        L_MarkItemSeen(item, player->GetInventory());
                        features |= 0x800;
                    }
                    if (L_IsWeapon(item))
                        features |= 0x100200;
                    else
                        features &= ~4u;
                    *card = Factory::CreateCard(name, item, player->GetInventory(), 1, features, this,
                        &InventoryState::InfoButton, &InventoryState::BackButton, &InventoryState::TrashButton, 0);
                }
                m_inventoryCards.count++;
            } else {
                if (item->GetMetatype() == kMetatype_Equipment) {
                    u32 identified = L_IsItemIdentified(item, player->GetInventory());
                    if (!identified)
                        *card = Factory::CreateCard(name, item, player->GetInventory(), 1, 0x820, this,
                            &InventoryState::InfoButton, &InventoryState::BackButton, &InventoryState::TrashButton, 0);
                    else
                        *card = Factory::CreateCard(name, item, 1, customizationFor(item), 0x77de, this,
                            &InventoryState::InfoButton, &InventoryState::BackButton, &InventoryState::TrashButton);
                } else {
                    u32 features = 0x35fe;
                    if (L_IsItemUnseen(item, player->GetInventory())) {
                        L_MarkItemSeen(item, player->GetInventory());
                        features |= 0x800;
                    }
                    if (L_IsStackable(item))
                        features = (features & ~0x10u) | 0x80000;
                    if (L_IsWeapon(item))
                        features |= 0x100200;
                    *card = Factory::CreateCard(name, item, player->GetInventory(), 1, features, this,
                        &InventoryState::InfoButton, &InventoryState::BackButton, &InventoryState::TrashButton, 0);
                }
                m_inventoryCards.count++;
            }
        } else {
            if (item->GetMetatype() == kMetatype_Equipment)
                *card = Factory::CreateCard(name, item, 0, customizationFor(item), 0xf2ce, this,
                    &InventoryState::InfoButton, &InventoryState::BackButton, &InventoryState::TrashButton);
            else
                *card = Factory::CreateCard(name, item, player->GetInventory(), 1, 0xb2ee, this,
                    &InventoryState::InfoButton, &InventoryState::BackButton, &InventoryState::TrashButton, 0);
            m_inventoryCards.count++;
        }

        if (tab == 2) {
            if ((m_pMerchant != nullptr || m_merchantUnknown != 0) && L_IsQuestItem(card->pObject))
                Factory::SwitchMode(card, 3);
        } else {
            if (player->EquipRequirements(card->pObject) == 0) {
                if (card->item.equipment04 == 0 && L_IsWeapon(m_items10C.items[i]))
                    Factory::SwitchMode(card, 2);
                else if ((m_pMerchant != nullptr || m_merchantUnknown != 0) && player->IsEquipped(card->pObject))
                    Factory::SwitchMode(card, 3);
            } else {
                Factory::SwitchMode(card, 1);
            }
            if (SelectingDisabledItem(m_items10C.items[i]))
                Factory::SwitchMode(card, 3);
        }
    }

    for (int i = 0; i < empty; i++) {
        BlStrPrintf(__FILE__, 0x556, name, sizeof(name), "empty_item_card_%u", i);
        if (m_inventoryCards.count >= 0x40)
            break;
        Factory::SItemCard* card = &m_inventoryCards.cards[m_inventoryCards.count];
        *card = Factory::CreateCard(name, nullptr, nullptr, 0, 0, nullptr, nullptr, nullptr, nullptr, 0);
        Factory::SwitchMode(card, 4);
        card->metatype = s_emptySlot;
        m_inventoryCards.count++;
    }

    if (canBuySlot) {
        Factory::SItemCard* card = &m_inventoryCards.cards[m_inventoryCards.count];
        *card = Factory::CreateCard("buy_slot_card", nullptr, player->GetInventory(), 0, 0x10000, this,
            nullptr, nullptr, &InventoryState::UnlockInventorySlotPrompt, 0);
        Factory::SwitchMode(card, 4);
        card->metatype = s_buySlot;
        m_inventoryCards.count++;
    }

    BlQSort(&m_inventoryCards.cards[0], m_inventoryCards.count, sizeof(Factory::SItemCard), L_SortInventory);
    for (u32 i = 0; i < m_inventoryCards.count; i++) {
        Factory::SItemCard* card = &m_inventoryCards.cards[i];
        AddCarouselItemCard(card, m_pCarousel6424, card->pObject, card->item.unknown68);
        if (card->metatype != s_buySlot && card->metatype != s_emptySlot && card->metatype != s_equipSlot &&
            card->metatype != GetActiveTabMetatype())
            Factory::SwitchMode(card, 6);
    }
    if (m_inventoryCards.count / m_cardsPerColumn > 2)
        m_pCarousel6424->AddHeight(0x28);
    HighlightSelections();
}

// 00244b14
void InventoryState::UnlockEquipmentPrompt(blEvent* event)
{
    blStringManager* strings = blSingleton<blStringManager>::Instance();
    m_unlockSlot = static_cast<u32>(reinterpret_cast<uintptr_t>(event->m_pUserData));
    blPopup::PopUpInformation info;
    if (m_unlockSlot == 1) {
        zamf::SSlotCost cost = blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetEquipmentSlotCosts(1);
        m_slotCostType = 1;
        m_slotCostAmount = cost.values[0];
        info.cost1 = cost.values[0];
        info.currency1 = BlHash("cash");
        BlStrCpy(info.option2Text, strings->GetString(BlHash("equipment_slot_button")), 0x80);
        blSingleton<blPopup>::Instance()->SetOption2Callback<InventoryState>(&info, this,
            &InventoryState::ConfirmUnlockEquipmentSlot, event->m_pUserData);
        BlStrCpy(info.text, strings->GetString(BlHash("equipment_slot_1_body")), 0x204);
        BlStrCpy(info.title, strings->GetString(BlHash("equipment_slot_title")), 0x80);
    } else if (m_unlockSlot == 3) {
        zamf::SSlotCost cost = blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetEquipmentSlotCosts(3);
        m_slotCostType = 0;
        m_slotCostAmount = cost.values[1];
        info.cost1 = cost.values[1];
        info.currency1 = BlHash("gold");
        BlStrCpy(info.option2Text, strings->GetString(BlHash("equipment_slot_button")), 0x80);
        blSingleton<blPopup>::Instance()->SetOption2Callback<InventoryState>(&info, this,
            &InventoryState::ConfirmUnlockEquipmentSlot, event->m_pUserData);
        BlStrCpy(info.text, strings->GetString(BlHash("equipment_slot_2_body")), 0x204);
        BlStrCpy(info.title, strings->GetString(BlHash("equipment_slot_title")), 0x80);
    }
    blSingleton<blPopup>::Instance()->ShowPopup(static_cast<blPopup::EPopUpType>(2), &info);
}

// 00244ef4
InventoryState::Factory::SItemCard* InventoryState::FindItemCard(blSceneObject* card)
{
    // the loops test the count, not the index (faithful): a card that is not found reads past the list
    for (u32 i = 0; m_inventoryCards.count != 0; i++) {
        Factory::SItemCard* item = &m_inventoryCards.cards[i];
        if (item->pCard == card)
            return item;
    }
    for (u32 i = 0; m_merchantCards.count != 0; i++) {
        Factory::SItemCard* item = &m_merchantCards.cards[i];
        if (item->pCard == card)
            return item;
    }
    return nullptr;
}

// 00246b1c
void InventoryState::TrashItem(blEvent* event)
{
    DPlayer* player = blSingleton<EpisodeManager>::Instance()->GetPlayer();
    Inventory* inventory = player->GetInventory();
    blLevelObject* item = static_cast<blLevelObject*>(event->m_pUserData);
    player->UnEquipItem(item, 4);
    inventory->RemoveItem(item, 0xffffffff);
    item->Recycle();
    m_unknown6694 = 0;
    m_pSelectedItem = nullptr;
    m_pSelected = nullptr;
    m_unknown6698 = 0;
    SwitchToTab(m_tab, 1);
}

// 00247068
void InventoryState::OnCardDestroyed(blEvent* event)
{
    if (event->m_type != 1)
        return;
    blSceneObject* card = static_cast<blSceneObject*>(event->m_pSender);
    for (int i = 0; i < m_flippedCount; i++) {
        if (m_flipped[i].card == card) {
            card->GetBl2DInfo()->animation = m_flipped[i].animation;
            m_flipped.RemoveAt(i);
            m_flippedCount--;
            break;
        }
    }
}

// 00246ee8
void InventoryState::InfoButton(blEvent* event)
{
    m_flipping = 1;
    void* card = event->m_pUserData;
    m_unknown6694 = 0;
    m_pSelected = nullptr;
    m_pSelectedItem = nullptr;
    blSceneObject* parent = IGame::GetGrandParent();
    parent->RemoveEventCallback<InventoryState>(0x65, this, &InventoryState::ProcessMerchantTouch);
    parent->RemoveEventCallback<InventoryState>(0x65, this, &InventoryState::ProcessInventoryTouch);
    blEvent flip;
    flip.m_pUserData = card;
    FlipCard_First(&flip);
}

// 00246fa8
void InventoryState::BackButton(blEvent* event)
{
    m_flipping = 1;
    void* card = event->m_pUserData;
    m_unknown6694 = 0;
    m_pSelected = nullptr;
    m_pSelectedItem = nullptr;
    blSceneObject* parent = IGame::GetGrandParent();
    parent->RemoveEventCallback<InventoryState>(0x65, this, &InventoryState::ProcessMerchantTouch);
    parent->RemoveEventCallback<InventoryState>(0x65, this, &InventoryState::ProcessInventoryTouch);
    blEvent flip;
    flip.m_pUserData = card;
    FlipCard_First(&flip);
}

// 00247118: shrinks the card to its edge, showing the button of the side that comes up next.
void InventoryState::FlipCard_First(blEvent* event)
{
    blSceneObject* card = static_cast<blSceneObject*>(event->m_pUserData);
    card->SetTouchable(0);
    u32 animation = card->GetBl2DInfo()->animation;
    if (animation == Bl2DScene_GetAnimationIndexFromId(card->GetBl2DInfo()->pScene, BlHash("card_back"))) {
        blSingleton<blEffectManager>::Instance()->EnableButton(card, BlHash("more_info_btn"));
        blSingleton<blEffectManager>::Instance()->DisableButton(card, BlHash("back_btn"), 1);
    } else {
        blSingleton<blEffectManager>::Instance()->EnableButton(card, BlHash("back_btn"));
        blSingleton<blEffectManager>::Instance()->DisableButton(card, BlHash("more_info_btn"), 1);
    }
    blSingleton<blTweener>::Instance()
        ->AddTween(card, 100, static_cast<blTweener::ETweenProgress_Style>(0))
        ->TweenScaleX(0.025f)
        ->WithCallback<InventoryState>(this, &InventoryState::FlipCard_Second, card);
}

// 00247f0c
void InventoryState::ItemSelected_Down(blEvent* event)
{
    if (m_unknown668C != 0)
        return;
    blGameObject* sender = event->m_pSender;
    if (event->m_pUserData == nullptr) {
        m_pSelected = nullptr;
        if (!blSingleton<blPopup>::Instance()->IsActive())
            m_pSelectedItem = nullptr;
        m_unknown6698 = 0;
    } else if (m_flipping == 0) {
        if (m_pSelected != sender)
            m_unknown6698 = 0;
        m_pSelected = sender;
    }
}

// 002453f4
bool InventoryState::CheckItemListForUnseen(u32 metatype, Inventory* inventory)
{
    bool unseen = false;
    if (inventory == nullptr)
        return unseen;
    for (u32 i = 0; !unseen && i < inventory->NumItems(); i++) {
        blLevelObject* item = inventory->GetItemAtIndex(i);
        if (item->GetMetatype() == metatype)
            unseen = inventory->GetItemData(item)->unknown18 == 0;
    }
    return unseen;
}

// 002494b0
void InventoryState::RestoreCarousels(blEvent* event)
{
    if (m_pCarousel6420 != nullptr)
        m_pCarousel6420->EnableCarousel();
    if (m_pCarousel6424 != nullptr)
        m_pCarousel6424->EnableCarousel();
}

// 002491dc
void InventoryState::EquipItem(blEvent* event)
{
    RestoreCarousels(nullptr);
    DPlayer* player = blSingleton<EpisodeManager>::Instance()->GetPlayer();
    blLevelObject* item = m_pSelectedItem;
    if (m_tab == 0) {
        if (player->GetEquippedItem(static_cast<DPlayer::EPlayerEquip_Type>(0)) == nullptr)
            player->EquipItem(item, 0);
        else if (!player->IsEquipmentSlotUnlocked(1))
            player->EquipItem(item, 0);
        else
            player->EquipItem(item, 1);
    } else if (m_tab == 1) {
        if (player->GetEquippedItem(static_cast<DPlayer::EPlayerEquip_Type>(2)) == nullptr)
            player->EquipItem(item, 2);
        else if (!player->IsEquipmentSlotUnlocked(3))
            player->EquipItem(item, 2);
        else
            player->EquipItem(item, 3);
    }
}

// 00247e04
void InventoryState::ItemSelected_Up(blEvent* event)
{
    if (m_unknown668C != 0)
        return;
    blSceneObject* card = static_cast<blSceneObject*>(event->m_pSender);
    blLevelObject* item = static_cast<blLevelObject*>(event->m_pUserData);
    if (item == nullptr) {
        m_pSelected = nullptr;
        m_pSelectedItem = nullptr;
        m_unknown6698 = 0;
        return;
    }
    bool flip = false;
    if (m_pSelected == card) {
        u32 animation = card->GetBl2DInfo()->animation;
        if (animation == Bl2DScene_GetAnimationIndexFromId(card->GetBl2DInfo()->pScene,
                             BlHash(Factory::kCardAnimations[15])))
            flip = true;
    }
    if (flip) {
        blEvent flipEvent;
        flipEvent.m_pUserData = card;
        FlipCard_First(&flipEvent);
        m_pSelected = nullptr;
        m_pSelectedItem = nullptr;
        m_unknown6698 = 0;
    } else if (m_pSelected == card && m_unknown6698 != 0) {
        m_pSelectedItem = item;
    } else {
        m_pSelectedItem = item;
    }
}

// 0024507c: kind 2 follows the tab (equipment colour on tab 1), kind 1 is the second colour.
u32 InventoryState::GetColourForCurrentTab(u32 kind)
{
    if (kind == 2) {
        switch (m_tab) {
        case 0:
            return kColour_WeaponA;
        case 1:
            return kColour_EquipmentA;
        default:
            return kColour_WeaponA;
        }
    }
    if (kind == 0)
        return kColour_WeaponA;
    if (kind == 1)
        return kColour_WeaponB;
    return kColour_WeaponA;
}

// 00246594: clamps health and energy to the new maximums.
void InventoryState::ApplyNewEquipmentStatsAndClose(blEvent* event)
{
    DPlayer* player = blSingleton<EpisodeManager>::Instance()->GetPlayer();
    u32 maxHealth = player->GetAttributeValue(ICharacter::kAttributeMaxHealth);
    u32 health = player->GetAttributeValue(ICharacter::kAttributeHealth);
    u32 maxEnergy = player->GetAttributeValue(ICharacter::kAttributeMaxEnergy);
    u32 energy = player->GetAttributeValue(ICharacter::kAttributeEnergy);
    if (maxHealth < health)
        player->SetAttribute(ICharacter::kAttributeHealth, maxHealth);
    if (maxEnergy < energy && energy <= m_unknown66A4)
        player->SetAttribute(ICharacter::kAttributeEnergy, maxEnergy);
    CloseEvent(event);
}

// 0024549c: the inventory's items of the metatype (all of them when all is set).
void InventoryState::BuildItemList(u32 metatype, Inventory* inventory, SItemList* list, int all)
{
    if (inventory == nullptr || list == nullptr)
        return;
    list->count = 0;
    u32 count = 0;
    for (u32 i = 0; i < inventory->NumItems(); i++) {
        blLevelObject* item = inventory->GetItemAtIndex(i);
        if (item->GetMetatype() == metatype || all != 0) {
            list->items[count] = inventory->GetItemAtIndex(i);
            list->count++;
            count++;
        }
    }
}

// 002493e4
void InventoryState::UseItem(blEvent* event)
{
    RestoreCarousels(nullptr);
    blLevelObject* item = m_pSelectedItem;
    if (item == nullptr)
        return;
    if (item->HasComponent(kGoodsComponent_Name)) {
        zamf::SGoodsComponent* goods = static_cast<GoodsComponent*>(item->GetComponent(kGoodsComponent_Name))->GetAttributes();
        LogPlayerGoalEvent("Inventory_Use", "ItemName", kBlFlurryValString, goods->description);
    }
    blSingleton<EpisodeManager>::Instance()->GetPlayer()->UseItem(item);
    SwitchToTab(m_tab, 1);
}

// 00242d14: disable 0 shows the empty bag slot and hides the add button.
void InventoryState::HandleAddButton(int disable)
{
    blEffectManager* effects = blSingleton<blEffectManager>::Instance();
    if (disable == 0) {
        m_scenes[0]->ShowBl2DSprite(BlHash("bag_slot_bg_default"), 0);
        effects->DisableButton(m_scenes[0], BlHash("add_inventory_btn"), 1);
    } else {
        m_scenes[0]->HideBl2DSprite(BlHash("bag_slot_bg_default"));
        effects->EnableButton(m_scenes[0], BlHash("add_inventory_btn"));
    }
}

// 00244a1c: buys the second weapon (1) or equipment (3) slot, the slot number in the event's user data.
void InventoryState::ConfirmUnlockEquipmentSlot(blEvent* event)
{
    DPlayer* player = blSingleton<EpisodeManager>::Instance()->GetPlayer();
    u32 slot = (u32)(uintptr_t)event->m_pUserData;
    if (player->CanSpend(m_slotCostType, m_slotCostAmount) == 0) {
        blSingleton<ZamfDialogs>::Instance()->ShowNotEnoughDialog(m_slotCostType, m_slotCostAmount);
        return;
    }
    player->Spend(m_slotCostType, m_slotCostAmount);
    if (slot == 3) {
        LogPlayerGoalEvent("Inventory_EquipB_Buy", nullptr, kBlFlurryValInt, nullptr);
        player->UnlockEquipmentSlot(3);
    } else if (slot == 1) {
        LogPlayerGoalEvent("Inventory_WeapB_Buy", nullptr, kBlFlurryValInt, nullptr);
        player->UnlockEquipmentSlot(1);
    }
    GetApp()->FlagDirty();
    SwitchToTab(m_tab, 1);
}

// 00245db0: a tab button: switches unless that tab is already up.
void InventoryState::SpriteTouchUp(blEvent* event)
{
    u32 name = (u32)(uintptr_t)event->m_pUserData;
    if (name == kTabName_WeaponA && m_tab != 0)
        SwitchToTab(0, 0);
    else if (name == kTabName_EquipmentA && m_tab != 1)
        SwitchToTab(1, 0);
    else if (name == kTabName_Consumables && m_tab != 2)
        SwitchToTab(2, 0);
    else if (name == kTabName_Weapons && m_tab != 3)
        SwitchToTab(3, 0);
    else if (name == kTabName_Equipment && m_tab != 4)
        SwitchToTab(4, 0);
}

// 002450f0: frees the cards in the carousel's container (children of each item node) and their buttons.
void InventoryState::CleanupCarouselCards(blCarousel* carousel)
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
            card->RemoveEventCallback<InventoryState>(0x65, this, &InventoryState::ItemSelected_Up);
            card->RemoveEventCallback<InventoryState>(0x64, this, &InventoryState::ItemSelected_Down);
            node = node->GetNextSibling();
            if (card != nullptr)
                blSingleton<blObjectManager>::Instance()->PrepareToDelete(card);
        }
        item = item->GetNextSibling();
    }
}

// 00245250
void InventoryState::ClearMerchantOptions()
{
    CleanupCarouselCards(m_pCarousel6420);
    for (u32 i = 0; i < m_merchantCards.count; i++)
        Factory::DestroyCard(&m_merchantCards.cards[i]);
    m_merchantCards.count = 0;
    if (m_pCarousel6420 != nullptr)
        m_pCarousel6420->Clear(1);
    m_unknown6684 = 0;
    m_unknown6688 = 0;
    m_unknown6694 = 0;
    m_unknown6698 = 0;
    m_pSelectedItem = nullptr;
    m_pSelected = nullptr;
    m_flipping = 0;
}

// 00245324
void InventoryState::ClearCurrentOptions()
{
    CleanupCarouselCards(m_pCarousel6424);
    for (u32 i = 0; i < m_inventoryCards.count; i++)
        Factory::DestroyCard(&m_inventoryCards.cards[i]);
    m_inventoryCards.count = 0;
    if (m_pCarousel6424 != nullptr)
        m_pCarousel6424->Clear(1);
    m_unknown6684 = 0;
    m_unknown6688 = 0;
    m_unknown6694 = 0;
    m_unknown6698 = 0;
    m_pSelectedItem = nullptr;
    m_pSelected = nullptr;
    m_flipping = 0;
}

// 00244f8c: kind 2 (an equippable card) becomes slot 0 or 1 when the selected item is equipped in slot 0/2 or 1/3
// and no merchant is up.
void InventoryState::ConfigureCardHighlight(blSceneObject* card, u32 kind)
{
    DPlayer* player = blSingleton<EpisodeManager>::Instance()->GetPlayer();
    if (kind == 2) {
        if (m_pMerchant == nullptr && m_merchantUnknown == 0 &&
            (player->GetEquippedItem((DPlayer::EPlayerEquip_Type)0) == m_pSelectedItem ||
                player->GetEquippedItem((DPlayer::EPlayerEquip_Type)2) == m_pSelectedItem))
            kind = 0;
        else if (m_pMerchant == nullptr && m_merchantUnknown == 0 &&
            (player->GetEquippedItem((DPlayer::EPlayerEquip_Type)1) == m_pSelectedItem ||
                player->GetEquippedItem((DPlayer::EPlayerEquip_Type)3) == m_pSelectedItem))
            kind = 1;
    }
    Factory::HighlightCard(card, GetColourForCurrentTab(kind), kind);
}

// 00241dc4: carousel events 0x384 (item selected) and 0x386 (scrolled).
void InventoryState::RegisterTouchEvents()
{
    if (m_pCarousel6420 != nullptr) {
        m_pCarousel6420->AddEventCallback<InventoryState>(0x384, this, &InventoryState::ShopCarouselItemSelected,
            nullptr);
        m_pCarousel6420->AddEventCallback<InventoryState>(0x386, this, &InventoryState::CarouselScrolled,
            m_pCarousel6420);
        m_pCarousel6424->AddEventCallback<InventoryState>(0x386, this, &InventoryState::CarouselScrolled,
            m_pCarousel6424);
    }
    m_pCarousel6424->AddEventCallback<InventoryState>(0x384, this, &InventoryState::InvCarouselItemSelected, nullptr);
}

// 00241ebc
void InventoryState::UnregisterTouchEvents()
{
    if (m_pCarousel6420 != nullptr) {
        m_pCarousel6420->RemoveEventCallback<InventoryState>(0x384, this, &InventoryState::ShopCarouselItemSelected);
        m_pCarousel6420->RemoveEventCallback<InventoryState>(0x386, this, &InventoryState::CarouselScrolled);
        m_pCarousel6424->RemoveEventCallback<InventoryState>(0x386, this, &InventoryState::CarouselScrolled);
    }
    m_pCarousel6424->RemoveEventCallback<InventoryState>(0x384, this, &InventoryState::InvCarouselItemSelected);
}

// 0024a42c: event 0x1459 only refreshes the cards' 0x40 feature and the highlights; anything else closes the open
// item card and rebuilds the tab.
void InventoryState::RefreshTab(blEvent* event)
{
    if (event != nullptr && event->m_type == 0x1459) {
        for (u32 i = 0; i < m_inventoryCards.count; i++) {
            Factory::SItemCard* card = &m_inventoryCards.cards[i];
            if (Factory::TestFeature(card, 0x40))
                Factory::UpdateFeature(card, 0x40);
        }
        DeselectPreviousSelection(m_pCarousel6424);
        PreselectItems(m_pCarousel6424);
        HighlightSelections();
        return;
    }
    if (m_pItemCard == nullptr)
        return;
    CleanUpItemCard(m_pItemCard);
    m_pSelected = nullptr;
    if (blSingleton<blPopup>::Instance()->IsActive() == 0)
        m_pSelectedItem = nullptr;
    m_pItemCard = nullptr;
    m_unknown668C = 0;
    SwitchToTab(m_tab, 1);
    blEvent tab;
    tab.m_pUserData = (void*)(uintptr_t)m_merchantTab;
    OnSwitchMerchantTab(&tab);
}

// 002448a8: destroys the card (from either list) and deletes its scene object.
void InventoryState::CleanUpItemCard(blSceneObject* card)
{
    blRenderManager* render = blSingleton<blRenderManager>::Instance();
    for (u32 i = 0; i < m_inventoryCards.count; i++) {
        Factory::SItemCard* item = &m_inventoryCards.cards[i];
        if (item->pCard == card) {
            Factory::DestroyCard(item);
            m_inventoryCards.cards.RemoveAt(i);
            m_inventoryCards.count--;
            break;
        }
    }
    for (u32 i = 0; i < m_merchantCards.count; i++) {
        Factory::SItemCard* item = &m_merchantCards.cards[i];
        if (item->pCard == card) {
            Factory::DestroyCard(item);
            m_merchantCards.cards.RemoveAt(i);
            m_merchantCards.count--;
            break;
        }
    }
    render->UnregisterBl2DSpriteReplacement(card->GetUniqueID(), m_scenes[2]->GetUniqueID());
    if (card != nullptr)
        blSingleton<blObjectManager>::Instance()->PrepareToDelete(card);
    m_unknown668C = 0;
}

// 00246bb8: the user data is the card's item.
void InventoryState::TrashButton(blEvent* event)
{
    blStringManager* strings = blSingleton<blStringManager>::Instance();
    blLevelObject* item = static_cast<blLevelObject*>(event->m_pUserData);
    m_unknown6694 = 0;
    m_pSelected = nullptr;
    m_pSelectedItem = nullptr;
    m_unknown6698 = 0;
    blSceneObject* parent = IGame::GetGrandParent();
    parent->RemoveEventCallback<InventoryState>(0x65, this, &InventoryState::ProcessMerchantTouch);
    parent->RemoveEventCallback<InventoryState>(0x65, this, &InventoryState::ProcessInventoryTouch);
    blPopup* popup = blSingleton<blPopup>::Instance();
    blPopup::PopUpInformation info;
    if (blSingleton<EpisodeManager>::Instance()->GetPlayer()->IsEquipped(item)) {
        popup->ShowOKPopup(strings->GetString(BlHash("delete_item_equiped_title")),
            strings->GetString(BlHash("delete_item_equiped_failed")));
    } else if (blSingleton<EpisodeManager>::Instance()->GetQuestManager()->IsFetchTarget(item)) {
        popup->ShowOKPopup(strings->GetString(BlHash("delete_item_title_failed")),
            strings->GetString(BlHash("delete_item_quest")));
    } else {
        popup->SetOption1Callback<InventoryState>(&info, this, &InventoryState::TrashItem, item);
        L_BlStrCpy(info.title, strings->GetString(BlHash("delete_item_title")), 0x80, __FILE__, 0x985);
        L_BlStrCpy(info.text, strings->GetString(BlHash("delete_item_body")), 0x204, __FILE__, 0x986);
        L_BlStrCpy(info.option1Text, strings->GetString(BlHash("delete_item_button")), 0x80, __FILE__, 0x987);
        blSingleton<blPopup>::Instance()->ShowPopup(static_cast<blPopup::EPopUpType>(1), &info);
    }
}

// 0024045c: the event's user data is the metatype of the merchant tab.
void InventoryState::OnSwitchMerchantTab(blEvent* event)
{
    blSceneObject* scene = m_scenes[0];
    u32 metatype = static_cast<u32>(reinterpret_cast<uintptr_t>(event->m_pUserData));
    scene->HideBl2DSprite(BlHash("merchant_tab_weapons_up_bg"));
    scene->HideBl2DSprite(BlHash("merchant_tab_accessories_up_bg"));
    scene->HideBl2DSprite(BlHash("merchant_tab_consumable_up_bg"));
    scene->HideBl2DSprite(BlHash("merchant_tab_weapons_up"));
    scene->HideBl2DSprite(BlHash("merchant_tab_accessories_up"));
    scene->HideBl2DSprite(BlHash("merchant_tab_consumable_up"));
    blSingleton<blEffectManager>::Instance()->EnableButton(scene, BlHash("merchant_tab_accessories"));
    blSingleton<blEffectManager>::Instance()->EnableButton(scene, BlHash("merchant_tab_consumable"));
    blSingleton<blEffectManager>::Instance()->EnableButton(scene, BlHash("merchant_tab_weapons"));
    if (metatype == kMetatype_Weapon) {
        blSingleton<blEffectManager>::Instance()->DisableButton(scene, BlHash("merchant_tab_weapons"), 1);
        m_pMerchantSectionText->SetText(
            blSingleton<blStringManager>::Instance()->GetLocalizedString("Weapons for Sale", 0x81), 0x20, __FILE__,
            0x210);
        scene->ShowBl2DSprite(BlHash("merchant_tab_weapons_up_bg"), 0);
        scene->ShowBl2DSprite(BlHash("merchant_tab_weapons_up"), 0);
    } else if (metatype == kMetatype_Equipment) {
        blSingleton<blEffectManager>::Instance()->DisableButton(scene, BlHash("merchant_tab_accessories"), 1);
        m_pMerchantSectionText->SetText(
            blSingleton<blStringManager>::Instance()->GetLocalizedString("Equipment for Sale", 0x81), 0x20, __FILE__,
            0x217);
        scene->ShowBl2DSprite(BlHash("merchant_tab_accessories_up_bg"), 0);
        scene->ShowBl2DSprite(BlHash("merchant_tab_accessories_up"), 0);
    } else if (metatype == kMetatype_Item) {
        blSingleton<blEffectManager>::Instance()->DisableButton(scene, BlHash("merchant_tab_consumable"), 1);
        m_pMerchantSectionText->SetText(
            blSingleton<blStringManager>::Instance()->GetLocalizedString("Items for Sale", 0x81), 0x20, __FILE__,
            0x21e);
        scene->ShowBl2DSprite(BlHash("merchant_tab_consumable_up_bg"), 0);
        scene->ShowBl2DSprite(BlHash("merchant_tab_consumable_up"), 0);
    }
    m_merchantTab = metatype;
    if (m_pMerchant != nullptr) {
        L_ShowUnseenNotice(m_scenes[0], CheckItemListForUnseen(kMetatype_Item, m_pMerchant->GetInventory()),
            "consumable_shop_notice_yellow");
        L_ShowUnseenNotice(m_scenes[0], CheckItemListForUnseen(kMetatype_Weapon, m_pMerchant->GetInventory()),
            "weapons_shop_notice_yellow");
        L_ShowUnseenNotice(m_scenes[0], CheckItemListForUnseen(kMetatype_Equipment, m_pMerchant->GetInventory()),
            "equipment_shop_notice_yellow");
    }
    ClearMerchantOptions();
    CharacterBase* player = blSingleton<EpisodeManager>::Instance()->GetPlayer()->As<CharacterBase>(nullptr);
    if (m_pMerchant != nullptr)
        BuildItemList(static_cast<u32>(reinterpret_cast<uintptr_t>(event->m_pUserData)), m_pMerchant->GetInventory(),
            &m_items8, 0);
    for (u32 i = 0; i < m_items8.count && i < 0x18; i++) {
        char name[0x80];
        BlStrPrintf(__FILE__, 0x246, name, sizeof(name), "shop_item_card_%u", i);
        if (m_pMerchant == nullptr)
            continue;
        Factory::SItemCard* card = &m_merchantCards.cards[m_merchantCards.count];
        if (m_items8.items[i]->GetMetatype() == kMetatype_Equipment) {
            u32 id = L_GetGoodsCustomization(m_items8.items[i]);
            CustomizationManager::SCustomization* customization =
                blSingleton<CustomizationManager>::Instance()->GetCustomizationByID(id);
            CustomizationManager::SCustomization* opposite =
                blSingleton<CustomizationManager>::Instance()->FindOppositeGenderVersion(customization);
            if (blSingleton<EpisodeManager>::Instance()->GetPlayer()->As<CharacterBase>(nullptr)->GetGender() == 2 &&
                opposite != nullptr)
                customization = opposite;
            if (customization != nullptr) {
                u32 features = 0x739e;
                int unseen = L_IsItemUnseen(m_items8.items[i], m_pMerchant->GetInventory());
                if (m_merchantUnknown != 0)
                    features |= 0x20000;
                if (unseen) {
                    features |= 0x800;
                    L_MarkItemSeen(m_items8.items[i], m_pMerchant->GetInventory());
                }
                *card = Factory::CreateCard(name, m_items8.items[i], 0, customization, features, this,
                    &InventoryState::InfoButton, &InventoryState::BackButton, &InventoryState::TrashButton);
            }
        } else {
            u32 features = 0x31be;
            if (m_merchantUnknown != 0 && L_HasGoodsPrice(m_items8.items[i]))
                features |= 0x20000;
            if (L_IsStackable(m_items8.items[i]))
                features = (features & ~0x10u) | 0x80000;
            if (L_IsWeapon(m_items8.items[i]))
                features |= 0x100200;
            int unseen = L_IsItemUnseen(m_items8.items[i], m_pMerchant->GetInventory());
            if (unseen) {
                features |= 0x800;
                L_MarkItemSeen(m_items8.items[i], m_pMerchant->GetInventory());
            }
            *card = Factory::CreateCard(name, m_items8.items[i], m_pMerchant->GetInventory(), 0, features, this,
                &InventoryState::InfoButton, &InventoryState::BackButton, &InventoryState::TrashButton, 4);
        }
        m_merchantCards.count++;
        if (static_cast<u32>(player->GetAttributeValue(ICharacter::kAttributeLevel)) < card->item.equipment14)
            Factory::SwitchMode(card, 1);
        AddCarouselItemCard(card, m_pCarousel6420, m_items8.items[i], 4);
    }
    m_pCarousel6420->AddHeight(0x28);
    if (m_pMerchant == nullptr)
        PreselectItems(m_pCarousel6424);
}

// 00247264: at the edge: a back side card goes back to its saved animation, a front side card is remembered and
// shows its back; then the card grows back.
void InventoryState::FlipCard_Second(blEvent* event)
{
    blSceneObject* card = static_cast<blSceneObject*>(event->m_pUserData);
    u32 animation = card->GetBl2DInfo()->animation;
    if (animation == Bl2DScene_GetAnimationIndexFromId(card->GetBl2DInfo()->pScene, BlHash("card_back"))) {
        for (int i = 0; i < m_flippedCount; i++) {
            if (m_flipped[i].card == card) {
                card->RemoveEventCallback<InventoryState>(1, this, &InventoryState::OnCardDestroyed);
                card->GetBl2DInfo()->animation = m_flipped[i].animation;
                m_flipped.RemoveAt(i);
                m_flippedCount--;
                break;
            }
        }
        blSingleton<blEffectManager>::Instance()->EnableButton(card, BlHash("more_info_btn"));
        blSingleton<blEffectManager>::Instance()->DisableButton(card, BlHash("back_btn"), 1);
        card->ShowBl2DSprite(BlHash("default_item_marker"), 0);
    } else {
        m_flipped[m_flippedCount].card = card;
        u32 index = m_flippedCount++;
        m_flipped[index].animation = card->GetBl2DInfo()->animation;
        card->AddEventCallback<InventoryState>(1, this, &InventoryState::OnCardDestroyed, nullptr);
        card->SetAnimState(static_cast<blSceneObject::EBl2DAnim_State>(2), BlHash("card_back"), 0);
        blSingleton<blEffectManager>::Instance()->EnableButton(card, BlHash("back_btn"));
        blSingleton<blEffectManager>::Instance()->DisableButton(card, BlHash("more_info_btn"), 1);
        card->HideBl2DSprite(BlHash("default_item_marker"));
    }
    blSingleton<blTweener>::Instance()
        ->AddTween(card, 100, static_cast<blTweener::ETweenProgress_Style>(0))
        ->TweenScaleX(1.0f)
        ->WithCallback<InventoryState>(this, &InventoryState::FlipCard_Final, card);
}

// 00242300: shows the time to the merchant's next restock (every GetRestockTime hours since the first launch) and
// runs again in 10 s, or every second for the last 6 minutes.
void InventoryState::UpdateCountDown(blEvent* event)
{
    if (m_pMerchant == nullptr && m_merchantUnknown == 0)
        return;
    u32 hours = m_pMerchant->GetRestockTime();
    f64 now = BlSecondsSinceReferenceDate(0);
    int elapsed = (int)(now - (f64)blSingleton<EpisodeManager>::Instance()->GetFirstLaunchTime());
    u32 left = hours * 3600 - elapsed % (int)(hours * 3600);
    char text[32];
    BlSecondsDurationInFriendlyReallyShort(text, 32, left);
    m_pCountDownText->SetText(text, 32, __FILE__, 952);
    blSingleton<blTimer>::Instance()->AddDelay<InventoryState>((int)left > 360 ? 10000 : 999, this,
        &InventoryState::UpdateCountDown, nullptr, 0);
}

// 0024645c: buys one more inventory slot with gold (user data 0) or cash (1).
void InventoryState::ConfirmSlotPurchase(blEvent* event)
{
    DPlayer* player = blSingleton<EpisodeManager>::Instance()->GetPlayer();
    Inventory* inventory = player->GetInventory();
    zamf::SSlotCost cost = inventory->GetInventorySlotCost();
    u32 type = (u32)(uintptr_t)event->m_pUserData;
    u32 amount;
    if (type == 0)
        amount = cost.values[1];
    else if (type == 1)
        amount = cost.values[0];
    else
        return;
    if (player->CanSpend(type, amount) == 0) {
        blSingleton<ZamfDialogs>::Instance()->ShowNotEnoughDialog(type, amount);
        return;
    }
    player->Spend(type, amount);
    u32 capacity = inventory->GetCapacity();
    u32 size = capacity + 1;
    player->GetInventory()->ExpandToSize(size);
    if (type == 0)
        LogPlayerGoalEvent("Inventory_Slot_Buy_Gold", "Slot ID/#", kBlFlurryValInt, &size);
    else if (type == 1)
        LogPlayerGoalEvent("Inventory_Slot_Buy_Cash", "Slot ID/#", kBlFlurryValInt, &size);
    blSingleton<EpisodeManager>::Instance()->ForceSave();
    SwitchToTab(m_tab, 1);
}

// shows one of the confirm button's texts and colours the button (inlined five times). name invented.
static void L_ShowConfirmText(blSceneObject* button, int open, int use, int sell, int buy, u32 colour)
{
    const char* texts[4][2] = {
        {"open_text", "open_text_down"}, {"use_text", "use_text_down"}, {"sell_text", "sell_text_down"},
        {"buy_text", "buy_text_down"}};
    int shown[4] = {open, use, sell, buy};
    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 2; j++) {
            if (shown[i])
                button->ShowBl2DSprite(BlHash(texts[i][j]), 0);
            else
                button->HideBl2DSprite(BlHash(texts[i][j]));
        }
    }
    button->ColourBl2DSprite(BlHash("btn_base"), colour);
    button->ColourBl2DSprite(BlHash("base_btn_down"), colour);
}

// 00244230: kind 0 and 3 buy, 1 sell, 2 use, 4 open.
void InventoryState::SetUpConfirmationButton(blSceneObject* card, u32 kind)
{
    blSceneObject* button = m_scenes[2];
    switch (kind) {
    case 0:
        L_ShowConfirmText(button, 0, 0, 0, 1, kConfirmButtonColour_Buy);
        break;
    case 1:
        L_ShowConfirmText(button, 0, 0, 1, 0, kConfirmButtonColour_Sell);
        break;
    case 2:
        L_ShowConfirmText(button, 0, 1, 0, 0, kConfirmButtonColour_Use);
        break;
    case 3:
        L_ShowConfirmText(button, 0, 0, 0, 1, kConfirmButtonColour_Buy);
        break;
    case 4:
        L_ShowConfirmText(button, 1, 0, 0, 0, kConfirmButtonColour_Use);
        break;
    }
    button->ClearAnimationQueue();
    button->SetAnimState(static_cast<blSceneObject::EBl2DAnim_State>(2), BlHash("ambient"), 0);
    button->QueueAnimation(BlHash("intro anim"), 0.0f, 1, static_cast<blSceneObject::EBl2DAnim_State>(0), 0xffffffff);
    blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(card, BlHash("buy_sell_btn_marker"),
        button);
}

// 00247fa8: the confirm button acts by the screen mode (m_unknown6638).
void InventoryState::ConfirmButton(blEvent* event)
{
    if (blSingleton<blPopup>::Instance()->IsActive())
        return;
    blStringManager* strings = blSingleton<blStringManager>::Instance();
    blPopup* popup = blSingleton<blPopup>::Instance();
    blPopup::PopUpInformation info;
    if (m_unknown6638 == 1) {
        if (m_pMerchant == nullptr || m_pSelectedItem == nullptr || m_pSelected == nullptr)
            return;
        if (blSingleton<EpisodeManager>::Instance()->GetPlayer()->IsEquipped(m_pSelectedItem)) {
            blSingleton<blPopup>::Instance()->ShowOKPopup(strings->GetString(BlHash("sell_item_title_failed")),
                strings->GetString(BlHash("sell_item_body_equipped")));
        } else if (L_IsItemIdentified(m_pSelectedItem,
                       blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetInventory())) {
            if (!L_HasGoodsPrice(m_pSelectedItem)) {
                blEvent sell;
                sell.m_pUserData = m_pSelectedItem;
                SellItem(&sell);
            } else {
                popup->SetOption1Callback<InventoryState>(&info, this, &InventoryState::SellItem, m_pSelectedItem);
                L_BlStrCpy(info.title, strings->GetString(BlHash("sell_item_title")), 0x80, __FILE__, 0xbd8);
                L_BlStrCpy(info.text, strings->GetString(BlHash("sell_item_body_premium")), 0x204, __FILE__, 0xbd9);
                L_BlStrCpy(info.option1Text, strings->GetString(BlHash("sell_item_button")), 0x80, __FILE__, 0xbda);
                blSingleton<blPopup>::Instance()->ShowPopup(static_cast<blPopup::EPopUpType>(1), &info);
            }
        }
    } else if (m_unknown6638 == 0) {
        if (m_pSelectedItem != nullptr && m_pSelected != nullptr) {
            blEvent purchase;
            purchase.m_pUserData = m_pSelectedItem;
            if (!L_HasGoodsPrice(m_pSelectedItem))
                PurchaseItem(&purchase);
            else
                Confirm_PurchaseItem(&purchase);
        }
    } else if (m_unknown6638 == 4) {
        blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetInventory()->Identify(m_pSelectedItem);
        m_pIdentifyItem = m_pSelectedItem;
        SwitchToTab(m_tab, 1);
    } else if (m_unknown6638 != 0) {
        blEvent use;
        use.m_pUserData = m_pSelectedItem;
        if (m_tab == 2)
            Confirm_UseItem(&use);
        else
            EquipItem(&use);
    }
}

// 002483d0
void InventoryState::PurchaseItem(blEvent* event)
{
    char text[0x80];
    RestoreCarousels(nullptr);
    DPlayer* player = blSingleton<EpisodeManager>::Instance()->GetPlayer();
    blStringManager* strings = blSingleton<blStringManager>::Instance();
    if (m_pSelected == nullptr || m_pSelectedItem == nullptr)
        return;
    blLevelObject* item = m_pSelectedItem;
    GoodsComponent* goods = static_cast<GoodsComponent*>(item->GetComponent(kGoodsComponent_Name));
    u32 currency = 3;
    u32 price = 0;
    void* data = event->m_pUserData;
    // gold unless the item has no gold price or the event asks for cash
    if (L_HasGoodsPrice(item) && data == nullptr) {
        currency = 0;
        price = L_GetGoods14(item);
    } else {
        currency = 1;
        price = L_GetGoods0C(item);
    }
    u32 count = 1;
    Inventory* inventory = player->GetInventory();
    Inventory* merchant = m_pMerchant->GetInventory();
    if (m_pSelectedItem->HasComponent(kItemComponent_Name) != 0) {
        zamf::SItemComponent* attributes =
            static_cast<ItemComponent*>(m_pSelectedItem->GetComponent(kItemComponent_Name))->GetAttributes();
        if (attributes->unknown00 != 0) {
            count = attributes->unknown08;
            if (merchant->GetItemData(m_pSelectedItem)->count < attributes->unknown08)
                count = merchant->GetItemData(m_pSelectedItem)->count;
            if (count < attributes->unknown08)
                price = BlFloatCeiling(static_cast<f32>(price) *
                    (static_cast<f32>(count) / static_cast<f32>(attributes->unknown08)));
        }
    }
    if (player->CanSpend(currency, price) == 0) {
        blSingleton<ZamfDialogs>::Instance()->ShowNotEnoughDialog(currency, price);
        return;
    }

    int full = 0;
    blVec2 position = static_cast<blSceneObject*>(m_pSelected)->GetFinalPosition();
    int notify = (m_merchantUnknown == 0 || count > 1) ? 0 : 1;
    if (inventory->CanAddItem(item, count, notify) == 0) {
        full = 1;
    } else {
        m_pSelected->RemoveEventCallback<InventoryState>(0x65, this, &InventoryState::ItemSelected_Up);
        m_pSelected->RemoveEventCallback<InventoryState>(0x64, this, &InventoryState::ItemSelected_Down);
        blSingleton<blSoundManager>::Instance()->Play(BlHash("ZAMF_Purchase.wav"), 0, 0);
        player->Spend(currency, price);
        if (currency == 0) {
            blSingleton<EpisodeManager>::Instance()->PurchaseAnim(
                blSingleton<blEventManager>::Instance()->GetLastTouchPos());
            LogPlayerStatsEvent("Merc_BuyItem_Gold", "GoldCost", kBlFlurryValInt, &price, "ItemName",
                kBlFlurryValString, goods->GetAttributes()->description, nullptr, kBlFlurryValInt, nullptr);
            blSingleton<AchievementManager>::Instance()->RaiseFlag(BlHash("purchase_item_gold_cost"));
        } else {
            LogPlayerStatsEvent("Merc_BuyItem_Cash", "CashCost", kBlFlurryValInt, &price, "ItemName",
                kBlFlurryValString, goods->GetAttributes()->description, nullptr, kBlFlurryValInt, nullptr);
        }
        blSingleton<AchievementManager>::Instance()->RaiseFlag(BlHash("buy_vendor"));
        if (m_merchantUnknown == 0 || currency == 1) {
            if (merchant->TransferItem(inventory, item, count, m_merchantUnknown) == 0)
                full = 1;
            else
                TweenCardToCorner(static_cast<blSceneObject*>(m_pSelected), BlHash("sell_corner_marker"));
        } else {
            // a copy goes into the inventory; the card follows the original until it is destroyed
            blSceneObject* scene = item->GetSceneObject();
            item = L_CloneItem(item);
            scene->AddEventCallback<InventoryState>(2, this, &InventoryState::OnObjectRefDestroyed,
                item->GetSceneObject());
            if (inventory->AddItem(item, count, m_merchantUnknown) == 0) {
                scene->RemoveEventCallback<InventoryState>(2, this, &InventoryState::OnObjectRefDestroyed);
                full = 1;
            } else {
                inventory->Identify(item);
                L_MarkItemSeen(item, inventory);
                TweenCardToCorner(static_cast<blSceneObject*>(m_pSelected), BlHash("sell_corner_marker"));
            }
        }
        bool weapon = false;
        bool equipment = false;
        bool other = false;
        if (item != nullptr) {
            weapon = L_IsWeapon(item);
            equipment = L_IsEquipment(item);
            other = !weapon && !equipment;
        }
        if (weapon)
            m_tab = 3;
        else if (equipment)
            m_tab = 4;
        else if (other)
            m_tab = 2;
    }

    if (full == 0) {
        BlStrPrintf(__FILE__, 0xcb7, text, 0x80, "-%d", price);
        blSingleton<blEffectManager>::Instance()->AddTextHalo(text, position, 0xff000000);
        position.x -= 2.0f;
        position.y -= 2.0f;
        if (currency == 1)
            blSingleton<blEffectManager>::Instance()->AddTextHalo(text, position, BlColour_FromHexString("00d760"));
        else
            blSingleton<blEffectManager>::Instance()->AddTextHalo(text, position, BlColour_FromHexString("ffc600"));
        blSingleton<EpisodeManager>::Instance()->ForceSave();
        if (item->HasComponent(kWeaponComponent_Name) == 0) {
            if (item->HasComponent(kEquipmentComponent_Name) != 0) {
                GoodsComponent* itemGoods = static_cast<GoodsComponent*>(item->GetComponent(kGoodsComponent_Name));
                blSingleton<AchievementManager>::Instance()->RaiseFlag(itemGoods->GetAttributes()->unknown00[2]);
                blSingleton<AchievementManager>::Instance()->RaiseFlag(BlHash("collect_equipment"));
            }
        } else {
            blSingleton<AchievementManager>::Instance()->RaiseFlag(item->GetType());
            blSingleton<AchievementManager>::Instance()->RaiseFlag(BlHash("collect_weapon"));
            f32 progress = static_cast<f32>(
                blSingleton<AchievementManager>::Instance()->GetFlagCount(BlHash("collect_weapon"))) / 100.0f;
            blSingleton<AchievementManager>::Instance()->SetGCAchievementProgress("ZAMF_WEAPON", progress);
        }
    } else {
        blSingleton<blPopup>::Instance()->ShowOKPopup(strings->GetString(BlHash("inventory_full_title")),
            strings->GetString(BlHash("inventory_full_body")));
    }
}

// 002494f0: the buy popup for the selected merchant item with its stats and price (types 5..10 by weapon, equipment
// or item, the even ones when it costs cash and gold); option 1 buys with cash (user data 1), option 2 with gold.
void InventoryState::Confirm_PurchaseItem(blEvent* event)
{
    blPopup* popup = blSingleton<blPopup>::Instance();
    blPopup::PopUpInformation info;
    info.unknown4 = reinterpret_cast<uintptr_t>(m_pSelectedItem);
    info.type = static_cast<blPopup::EPopUpType>(0x17);
    zamf::SGoodsComponent* goods =
        static_cast<GoodsComponent*>(m_pSelectedItem->GetComponent(kGoodsComponent_Name))->GetAttributes();
    bool both = false;
    if (goods->unknown14 != 0 && goods->unknown0C != 0) {
        info.currency2 = BlHash("gold");
        info.cost2 = static_cast<int>(goods->unknown14);
        info.currency1 = BlHash("cash");
        info.cost1 = static_cast<int>(goods->unknown0C);
        both = true;
    } else if (goods->unknown14 != 0) {
        info.currency1 = BlHash("gold");
        info.cost1 = static_cast<int>(goods->unknown14);
    } else if (goods->unknown0C != 0) {
        info.currency1 = BlHash("cash");
        info.cost1 = static_cast<int>(goods->unknown0C);
    }
    zamf::SBonusComponent* bonuses =
        static_cast<BonusesComponent*>(m_pSelectedItem->GetComponent(kBonusesComponent_Name))->GetAttributes();
    if (m_pSelectedItem->HasComponent(kWeaponComponent_Name) != 0) {
        zamf::SWeaponsComponent* weapon =
            static_cast<WeaponComponent*>(m_pSelectedItem->GetComponent(kWeaponComponent_Name))->GetAttributes();
        u32 weaponID = weapon->unknown00;
        zamf::SEquipmentComponent* equipment =
            static_cast<EquipmentComponent*>(m_pSelectedItem->GetComponent(kEquipmentComponent_Name))->GetAttributes();
        info.bonusAttack = bonuses->values[1];
        info.bonusHealth = bonuses->values[0];
        info.bonusLuck = bonuses->values[3];
        info.bonusEnergy = bonuses->values[4];
        info.unknown3B4 = equipment->unknown2C;
        info.unknown3B0 = weaponID;
        info.type = static_cast<blPopup::EPopUpType>(both ? 6 : 5);
    } else if (m_pSelectedItem->HasComponent(kEquipmentComponent_Name) != 0) {
        zamf::SEquipmentComponent* equipment =
            static_cast<EquipmentComponent*>(m_pSelectedItem->GetComponent(kEquipmentComponent_Name))->GetAttributes();
        info.bonusAttack = bonuses->values[1];
        info.bonusHealth = bonuses->values[0];
        info.bonusLuck = bonuses->values[3];
        info.bonusEnergy = bonuses->values[4];
        info.unknown3B4 = equipment->unknown2C;
        info.type = static_cast<blPopup::EPopUpType>(both ? 8 : 7);
    } else if (m_pSelectedItem->HasComponent(kItemComponent_Name) != 0) {
        zamf::SItemComponent* item =
            static_cast<ItemComponent*>(m_pSelectedItem->GetComponent(kItemComponent_Name))->GetAttributes();
        info.unknown3B8 = 1;
        if (item->unknown00 != 0)
            info.unknown3B8 = m_pMerchant->GetInventory()->GetItemData(m_pSelectedItem)->count;
        info.unknown3BC = item->unknown08;
        if (m_merchantUnknown != 0 && item->unknown00 != 0)
            info.unknown3B8 = info.unknown3BC;
        if (info.unknown3BC < info.unknown3B8)
            info.unknown3B8 = info.unknown3BC;
        info.type = static_cast<blPopup::EPopUpType>(both ? 10 : 9);
    }
    popup->SetCloseCallback<InventoryState>(&info, this, &InventoryState::RestoreCarousels, nullptr);
    popup->SetOption1Callback<InventoryState>(&info, this, &InventoryState::PurchaseItem, reinterpret_cast<void*>(1));
    popup->SetOption2Callback<InventoryState>(&info, this, &InventoryState::PurchaseItem, nullptr);
    popup->ShowPopup(info.type, &info);
    if (m_pCarousel6420 != nullptr)
        m_pCarousel6420->DisableCarousel(1);
    if (m_pCarousel6424 != nullptr)
        m_pCarousel6424->DisableCarousel(1);
}

// 00245c08: moves the card under the root, then shrinks it into the centre of the scene's sprite (raised by the
// scene's height); RefreshTab runs at the end.
void InventoryState::TweenCardToCorner(blSceneObject* card, u32 sprite)
{
    blVec2 position = card->GetPosition();
    blSceneObject* root = IGame::GetGrandParent();
    blSceneObject* scene = m_scenes[0];
    card->GetNode()->GetParentNode()->RemoveChild(card);
    root->GetNode()->AddChild(card);
    card->FlipY();
    card->SetPosition(position);
    blRect bounds = m_scenes[0]->GetSpriteBounds(sprite, kZAMF_TemporaryAtlas);
    blVec2 centre = BlRect_GetCenter(bounds);
    centre.y = scene->GetHeight() + centre.y;
    m_unknown668C = 1;
    m_pItemCard = card;
    m_pSelected = nullptr;
    m_pSelectedItem = nullptr;
    blSingleton<blTweener>::Instance()
        ->AddTween(card, 500, static_cast<blTweener::ETweenProgress_Style>(0))
        ->TweenScaleY(0.2f)
        ->TweenScaleX(0.2f)
        ->TweenX(centre.x)
        ->TweenY(centre.y)
        ->WithCallback<InventoryState>(this, &InventoryState::RefreshTab, nullptr);
}

// 00241c50
void InventoryState::LoadResources()
{
    blSingleton<blRenderManager>::Instance()->ClearTextureAtlas(kZAMF_TemporaryAtlas, 1);
    for (u32 i = 0; i < 3; i++) {
        const char* name = kResourceNames[i];
        if (i == 0) {
            const char* menu;
            if (m_pMerchant == nullptr && m_merchantUnknown == 0)
                menu = "inventory_menu.bl2d";
            else
                menu = "shop_menu.bl2d";
            m_scenes[0] = blSceneObject::CreateAsBl2D(menu, kZAMF_DefaultMaterial, kZAMF_TemporaryAtlas, 0);
        } else {
            m_scenes[i] = blSceneObject::CreateAsBl2D(name, kZAMF_DefaultMaterial, kZAMF_TemporaryAtlas,
                GetHudSceneBatchLoaderForDevice());
        }
        m_scenes[i]->SetPersistent(1);
        m_scenes[i]->SetAnimState(static_cast<blSceneObject::EBl2DAnim_State>(2), 0xffffffff, 0);
    }
    m_pNotification = blSceneObject::CreateAsBl2D("notification_bounce.bl2d", kZAMF_DefaultMaterial, 0,
        GetHudSceneBatchLoaderForDevice());
}

// 00249b54
void InventoryState::Confirm_SellItem(blEvent* event)
{
    blStringManager* strings = blSingleton<blStringManager>::Instance();
    blPopup* popup = blSingleton<blPopup>::Instance();
    blPopup::PopUpInformation info;
    popup->SetCloseCallback<InventoryState>(&info, this, &InventoryState::RestoreCarousels, nullptr);
    popup->SetOption1Callback<InventoryState>(&info, this, &InventoryState::SellItem, m_pSelectedItem);
    L_BlStrCpy(info.title, strings->GetString(BlHash("sell_item_title")), 0x80, __FILE__, 0xe69);
    L_BlStrCpy(info.text, strings->GetString(BlHash("sell_item_body_premium")), 0x204, __FILE__, 0xe6a);
    blSingleton<blPopup>::Instance()->ShowPopup(static_cast<blPopup::EPopUpType>(1), &info);
    if (m_pCarousel6420 != nullptr)
        m_pCarousel6420->DisableCarousel(1);
    if (m_pCarousel6424 != nullptr)
        m_pCarousel6424->DisableCarousel(1);
}

// 00249d28
void InventoryState::Confirm_EquipItem(blEvent* event)
{
    blStringManager* strings = blSingleton<blStringManager>::Instance();
    blPopup* popup = blSingleton<blPopup>::Instance();
    blPopup::PopUpInformation info;
    popup->SetCloseCallback<InventoryState>(&info, this, &InventoryState::RestoreCarousels, nullptr);
    popup->SetOption1Callback<InventoryState>(&info, this, &InventoryState::EquipItem, nullptr);
    L_BlStrCpy(info.title, strings->GetString(BlHash("equip_item_title")), 0x80, __FILE__, 0xe82);
    L_BlStrCpy(info.text, strings->GetString(BlHash("equip_item_body")), 0x204, __FILE__, 0xe83);
    blSingleton<blPopup>::Instance()->ShowPopup(static_cast<blPopup::EPopUpType>(1), &info);
    if (m_pCarousel6420 != nullptr)
        m_pCarousel6420->DisableCarousel(1);
    if (m_pCarousel6424 != nullptr)
        m_pCarousel6424->DisableCarousel(1);
}

// 00249ef4
void InventoryState::Confirm_UnEquipItem(blEvent* event)
{
    blStringManager* strings = blSingleton<blStringManager>::Instance();
    blPopup* popup = blSingleton<blPopup>::Instance();
    blPopup::PopUpInformation info;
    popup->SetCloseCallback<InventoryState>(&info, this, &InventoryState::RestoreCarousels, nullptr);
    popup->SetOption1Callback<InventoryState>(&info, this, &InventoryState::UnEquipItem, nullptr);
    L_BlStrCpy(info.title, strings->GetString(BlHash("unequip_item_title")), 0x80, __FILE__, 0xe99);
    L_BlStrCpy(info.text, strings->GetString(BlHash("unequip_item_body")), 0x204, __FILE__, 0xe9a);
    blSingleton<blPopup>::Instance()->ShowPopup(static_cast<blPopup::EPopUpType>(1), &info);
    if (m_pCarousel6420 != nullptr)
        m_pCarousel6420->DisableCarousel(1);
    if (m_pCarousel6424 != nullptr)
        m_pCarousel6424->DisableCarousel(1);
}

// 0024a0c0: puts the item's description in the "item_description" string for the popup text.
void InventoryState::Confirm_UseItem(blEvent* event)
{
    blStringManager* strings = blSingleton<blStringManager>::Instance();
    blPopup* popup = blSingleton<blPopup>::Instance();
    blPopup::PopUpInformation info;
    if (m_pSelectedItem == nullptr)
        return;
    zamf::SGoodsComponent* goods = L_GetGoodsAttributes(m_pSelectedItem);
    if (goods != nullptr) {
        char description[0x80];
        L_BlStrCpy(description, blSingleton<blStringManager>::Instance()->GetLocalizedString(goods->description, 0x81),
            0x80, __FILE__, 0xeb6);
        UnescapePercents(description, 0x80);
        strings->RemoveString(BlHash("item_description"));
        strings->AddString(BlHash("item_description"), description, 0);
    }
    L_BlStrCpy(info.title, strings->GetString(BlHash("use_item_title")), 0x80, __FILE__, 0xec3);
    L_BlStrCpy(info.text, strings->GetString(BlHash("use_item_body")), 0x204, __FILE__, 0xec4);
    L_BlStrCpy(info.option1Text, strings->GetString(BlHash("use_item_button")), 0x80, __FILE__, 0xec5);
    popup->SetCloseCallback<InventoryState>(&info, this, &InventoryState::RestoreCarousels, nullptr);
    popup->SetOption2Callback<InventoryState>(&info, this, &InventoryState::RestoreCarousels, nullptr);
    popup->SetOption1Callback<InventoryState>(&info, this, &InventoryState::UseItem, nullptr);
    popup->ShowPopup(static_cast<blPopup::EPopUpType>(1), &info);
    if (m_pCarousel6420 != nullptr)
        m_pCarousel6420->DisableCarousel(1);
    if (m_pCarousel6424 != nullptr)
        m_pCarousel6424->DisableCarousel(1);
}

// 00248c2c: sells the event's item to the merchant for its goods price (scaled by the stack left or the durability),
// with the achievement progress, the "+price" halo and the card tween; a quest's fetch target is refused.
void InventoryState::SellItem(blEvent* event)
{
    char text[0x80];
    RestoreCarousels(nullptr);
    DPlayer* player = blSingleton<EpisodeManager>::Instance()->GetPlayer();
    blStringManager* strings = blSingleton<blStringManager>::Instance();
    if (m_pSelected == nullptr || m_pSelectedItem == nullptr || m_pMerchant == nullptr || player == nullptr)
        return;
    blLevelObject* item = static_cast<blLevelObject*>(event->m_pUserData);
    if (blSingleton<EpisodeManager>::Instance()->GetQuestManager()->IsFetchTarget(item) != 0) {
        blSingleton<blPopup>::Instance()->ShowOKPopup(strings->GetString(BlHash("sell_item_title_failed")),
            strings->GetString(BlHash("sell_item_body_quest")));
        return;
    }
    GoodsComponent* goods = static_cast<GoodsComponent*>(item->GetComponent(kGoodsComponent_Name));
    blVec2 position = static_cast<blSceneObject*>(m_pSelected)->GetFinalPosition();
    blSingleton<AchievementManager>::Instance()->RaiseFlag(BlHash("sell_vendor"));
    f32 progress =
        static_cast<f32>(blSingleton<AchievementManager>::Instance()->GetFlagCount(BlHash("sell_vendor"))) / 25.0f;
    blSingleton<AchievementManager>::Instance()->SetGCAchievementProgress("ZAMF_BARTER", progress);
    bool barter;
    if (blSingleton<AchievementManager>::Instance()->GetFlagCount(BlHash("sell_vendor")) == 0 ||
        blSingleton<AchievementManager>::Instance()->GetFlagCount(BlHash("sell_vendor")) % 25 != 0)
        barter = false;
    else
        barter = true;
    if (barter)
        BlSessionM_LogAction("ZAMF_BARTER");
    m_pSelected->RemoveEventCallback<InventoryState>(0x65, this, &InventoryState::ItemSelected_Up);
    m_pSelected->RemoveEventCallback<InventoryState>(0x64, this, &InventoryState::ItemSelected_Down);
    if (m_tab != 2)
        player->UnEquipItem(item, 4);
    u32 count = 1;
    u32 price = goods->GetAttributes()->unknown10;
    Inventory* inventory = player->GetInventory();
    Inventory* merchant = m_pMerchant->GetInventory();
    if (m_pSelectedItem->HasComponent(kItemComponent_Name) == 0) {
        if (m_pSelectedItem->HasComponent(kEquipmentComponent_Name) != 0) {
            // worn equipment sells by its durability, at least a fifth of the price
            EquipmentComponent* equipment =
                static_cast<EquipmentComponent*>(m_pSelectedItem->GetComponent(kEquipmentComponent_Name));
            f32 scale = BlMax(0.2f, equipment->GetAttributes()->unknown04 / equipment->GetAttributes()->unknown08);
            price = static_cast<u32>(static_cast<f32>(price) * scale);
        }
    } else {
        zamf::SItemComponent* attributes =
            static_cast<ItemComponent*>(m_pSelectedItem->GetComponent(kItemComponent_Name))->GetAttributes();
        if (attributes->unknown00 != 0) {
            count = attributes->unknown08;
            Inventory::SInventoryItem* data = inventory->GetItemData(m_pSelectedItem);
            if (data != nullptr && data->count < attributes->unknown08)
                count = data->count;
            if (count < attributes->unknown08)
                price = BlFloatCeiling(static_cast<f32>(price) *
                    (static_cast<f32>(count) / static_cast<f32>(attributes->unknown08)));
        }
    }
    blSingleton<blSoundManager>::Instance()->Play(BlHash("ZAMF_Purchase.wav"), 0, 0);
    player->Reward(DPlayer::kPlayerRewardCash, price, nullptr);
    BlStrPrintf(__FILE__, __LINE__, text, 0x80, "+%u", price);
    blSingleton<blEffectManager>::Instance()->AddTextHalo(text, position, 0xff000000);
    blVec2 shadow = { position.x - 2.0f, position.y - 2.0f };
    blSingleton<blEffectManager>::Instance()->AddTextHalo(text, shadow, BlColour_FromHexString("00d760"));
    int stack = (m_merchantUnknown != 0 || L_IsStackable(item)) ? 1 : 0;
    if (inventory->TransferItem(merchant, item, count, stack) == 0) {
        item->ClearLocked();
        inventory->RemoveItem(item, count);
        TweenCardToCorner(static_cast<blSceneObject*>(m_pSelected), BlHash("buy_corner_marker"));
        blSingleton<blObjectManager>::Instance()->Recycle(item);
    } else {
        TweenCardToCorner(static_cast<blSceneObject*>(m_pSelected), BlHash("buy_corner_marker"));
    }
    blSingleton<EpisodeManager>::Instance()->ForceSave();
}

// 002492dc: unequips the selected item from whichever slot of the tab holds it.
void InventoryState::UnEquipItem(blEvent* event)
{
    RestoreCarousels(nullptr);
    blLevelObject* item = m_pSelectedItem;
    if (item == nullptr)
        return;
    DPlayer* player = blSingleton<EpisodeManager>::Instance()->GetPlayer();
    if (m_tab == 0) {
        if (player->GetEquippedItem((DPlayer::EPlayerEquip_Type)0) == item)
            player->UnEquipItem(item, 0);
        else if (player->GetEquippedItem((DPlayer::EPlayerEquip_Type)1) == item)
            player->UnEquipItem(item, 1);
    } else if (m_tab == 1) {
        if (player->GetEquippedItem((DPlayer::EPlayerEquip_Type)2) == item)
            player->UnEquipItem(item, 2);
        else if (player->GetEquippedItem((DPlayer::EPlayerEquip_Type)3) == item)
            player->UnEquipItem(item, 3);
    }
}

// 002419c4: puts the player (in the sell corner) and the merchant (in the buy corner) on animated backgrounds,
// both facing the same way.
void InventoryState::SetFacing(blEvent* event)
{
    blSceneObject* player = blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetSceneObject();
    if (player == nullptr)
        return;
    blSceneObject* scene = m_scenes[0];
    blRenderManager* render = blSingleton<blRenderManager>::Instance();
    blSceneObject* background = blSceneObject::CreateAsBl2D("ranged_attack_anim2.bl2d", kZAMF_DefaultMaterial,
        kZAMF_TemporaryAtlas, GetHudSceneBatchLoaderForDevice());
    background->SetUniqueID(BlHash("player background"));
    background->FlipX();
    background->SetAnimState(static_cast<blSceneObject::EBl2DAnim_State>(1), BlHash("ambient"), 0);
    background->SetRenderDepth(static_cast<blSceneObject::ERenderDepth_Level>(1));
    render->RegisterBl2DSpriteReplacement(scene, BlHash("sell_corner_marker"), background);
    render->RegisterBl2DSpriteReplacement(background, BlHash("character_marker"), player);
    player->AddConstraint(background->GetUniqueID(), 1);
    player->SetSubFade(0.0f);
    if (!player->IsFlippedX()) {
        m_playerFlipped = 1;
        player->FlipX();
    }
    // the merchant decorator is a character (DMerchant's base is not declared yet)
    blSceneObject* merchant =
        reinterpret_cast<ICharacter*>(m_pMerchant)->As<CharacterBase>(nullptr)->GetSceneObject();
    background = blSceneObject::CreateAsBl2D("ranged_attack_anim2.bl2d", kZAMF_DefaultMaterial,
        kZAMF_TemporaryAtlas, GetHudSceneBatchLoaderForDevice());
    background->SetUniqueID(BlHash("merchant background"));
    background->SetAnimState(static_cast<blSceneObject::EBl2DAnim_State>(1), BlHash("ambient"), 0);
    background->SetRenderDepth(static_cast<blSceneObject::ERenderDepth_Level>(1));
    render->RegisterBl2DSpriteReplacement(scene, BlHash("buy_corner_marker"), background);
    render->RegisterBl2DSpriteReplacement(background, BlHash("character_marker"), merchant);
    if (!merchant->IsFlippedX()) {
        m_merchantFlipped = 1;
        merchant->FlipX();
    }
    merchant->AddConstraint(background->GetUniqueID(), 1);
    merchant->SetSubFade(0.0f);
}

// 00245560: stacks the card into the carousel's last column, or a new one when that is full.
void InventoryState::AddCarouselItemCard(Factory::SItemCard* card, blCarousel* carousel, blLevelObject* item,
    u32 unknown)
{
    if (carousel == nullptr)
        return;
    u32 width = (u32)card->pCard->GetWidth();
    f32 x = 0.0f;
    blSceneNode* last = carousel->GetContainer()->GetNode()->GetLastChild();
    bool newColumn;
    if (last == nullptr)
        newColumn = true;
    else
        newColumn = last->GetNumChildren() % m_cardsPerColumn == 0;
    blSceneObject* column;
    if (newColumn) {
        column = blSingleton<blSceneObjectManager>::Instance()->CreateSceneObject(0);
        if (m_pCarousel6420 == nullptr)
            x = 0.0f - (f32)(width + 5);
        else
            x = 0.0f - ((f32)width * 0.5f + 5.0f);
    } else {
        column = last->GetObject();
        if (m_pCarousel6420 == nullptr) {
            if (column->GetNode()->GetNumChildren() > 1)
                x = 0.0f + (f32)(width + 5);
        } else {
            x = 0.0f + ((f32)width * 0.5f + 5.0f);
        }
    }
    column->SetWidth(carousel->GetContainer()->GetWidth());
    column->SetHeight(card->pCard->GetHeight());
    card->pCard->SetPosition(x, 15.0f);
    card->pCard->AddEventCallback<InventoryState>(0x65, this, &InventoryState::ItemSelected_Up, item);
    card->pCard->AddEventCallback<InventoryState>(0x64, this, &InventoryState::ItemSelected_Down, item);
    column->GetNode()->AddChild(card->pCard);
    carousel->AddItem(column);
}
