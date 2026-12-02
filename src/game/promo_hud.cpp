// the promo hud: the sliding panel that shows the active promo's items.
#include "promo_hud.h"

#include "Decomp.h"
#include "bl_sessionm.h"
#include "episode_manager.h"
#include "event_hud.h"
#include "decorator_player.h"
#include "global.h"
#include "loot_manager.h"
#include "hud_element_types.h"
#include "state_iap_new.h"
#include "zf_chatcontroller.h"
#include "zf_promo_manager.h"
#include "zamf_utilities.h"
#include "bloo/bl_effectmanager.h"
#include "bloo/bl_eventmanager.h"
#include "bloo/bl_hudelements.h"
#include "bloo/bl_popup.h"
#include "bloo/bl_sceneobject.h"
#include "bloo/bl_tweener.h"

// the statics of this object, set up by its static init (00205aa0, with the header statics before them).
u32 PromoHud::kPromoPanelAnimation_Open = BlHash("open_anim");
u32 PromoHud::kPromoPanelAnimation_Close = BlHash("close_anim");
u32 PromoHud::kPromoPanelAnimation_OpenPromo = BlHash("promo");
u32 PromoHud::kPromoPanelAnimation_OpenIdle1 = BlHash("promo1");
u32 PromoHud::kPromoPanelAnimation_OpenIdle2 = BlHash("promo2");
u32 PromoHud::kPromoPanelAnimation_ClosedIdle = BlHash("ambient_compressed");
u32 PromoHud::kPromoItemType_Skulls = BlHash("skulls");
u32 PromoHud::kPromoItemType_Cash = BlHash("cash");
u32 PromoHud::kPromoItemType_Energy = BlHash("energy");
u32 PromoHud::kPromoItemType_Clothing = BlHash("clothing");
u32 PromoHud::kPromoItemType_Item = BlHash("item");
u32 PromoHud::kPromoPurchaseType_Skulls = BlHash("skulls");
u32 PromoHud::kPromoPurchaseType_Cash = BlHash("cash");
u32 PromoHud::kPromoPurchaseType_IAP = BlHash("iap");

// 00201be0: the touch area's size change when collapsed (no device makes a difference).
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

// 00201c2c: the touch area's offset when collapsed.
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

// 00201c78 (and 00201dd0 for the deleting destructor below)
PromoHud::PromoHud()
{
    m_unknown218 = 0;
    m_state = kStateHidden;
    m_inPosition.x = 0.0f;
    m_inPosition.y = 0.0f;
    m_outPosition.x = 0.0f;
    m_outPosition.y = 0.0f;
    m_slideOffset = 0.0f;
    m_elapsed = 0.0f;
    SetID(kZAMF_PromoHud);
    BlMemZero(&m_elements, sizeof(m_elements));
    BlMemZero(m_unknown1F8, 0x10);
    BlMemZero(&m_timers, sizeof(m_timers));
    BlMemZero(&m_texts, sizeof(m_texts));
}

// 00201d70 (and 00201dd0)
PromoHud::~PromoHud()
{
}

// 00201df0: listens to the event hud expanding and collapsing.
void PromoHud::AddCallbacks(Hud* hud)
{
    if (hud != nullptr) {
        EventHud* eventHud = static_cast<EventHud*>(hud);
        eventHud->AddEventCallback<PromoHud>(1700, this, &PromoHud::OnEventHudExpanded, nullptr);
        eventHud->AddEventCallback<PromoHud>(1701, this, &PromoHud::OnEventHudCollapsed, nullptr);
    }
}

// 00201e7c
void PromoHud::OnEventHudExpanded(blEvent* event)
{
    if (m_state == kStateOpenOne || m_state == kStateOpenTwo)
        Toggle(nullptr);
    SlideDown(225.0f);
}

// 00201ebc
void PromoHud::OnEventHudCollapsed(blEvent* event)
{
    SlideUp();
}

// 00201fb0
void PromoHud::TouchUp(blEvent* event)
{
    EpisodeManager* episodes = blSingleton<EpisodeManager>::Instance();
    if (episodes->IsInBetweenScenes() != 0)
        return;
    if (blSingleton<EpisodeManager>::Instance()->IsEnteringFullScreenUI())
        return;
    if (blSingleton<EpisodeManager>::Instance()->IsInFullScreenUI() != 0)
        return;
    if (blSingleton<zfChatController>::Instance()->IsLevelUpQueued() == 0 &&
        static_cast<bl2dSceneSpriteEvent*>(event)->m_sprite == BlHash("promo_marker")) {
        SlideOut();
        m_touched = 1;
    }
}

// 0020205c: the user data is the store tab.
void PromoHud::OpenInAppStore(blEvent* event)
{
    u32 tab = static_cast<u32>(reinterpret_cast<uintptr_t>(event->m_pUserData));
    blSingleton<IAPStateNew>::Instance()->SetTargetItems(tab);
    blSingleton<EpisodeManager>::Instance()->OpenInAppStore(event);
}

// 00202d10
void PromoHud::ExpandTouchArea()
{
    blSceneObject* scene = m_elements[0]->GetScene();
    scene->AdjustBounds(75.0f, 50.0f);
    blVec2 offset = {-100.0f, -50.0f};
    scene->OffsetBounds(offset);
    if (m_visible != 0) {
        blHudEvent event(0x6a7, this);
        RaiseEvent(&event);
    }
}

// 00202d9c
void PromoHud::CollapseTouchArea()
{
    blSceneObject* scene = m_elements[0]->GetScene();
    f32 x = L_CollapsedBoundsAdjustment().x;
    scene->AdjustBounds(x, L_CollapsedBoundsAdjustment().y);
    scene->OffsetBounds(L_CollapsedBoundsOffset());
    if (m_visible != 0) {
        blHudEvent event(0x6a5, this);
        RaiseEvent(&event);
    }
}

// 00202e28
void PromoHud::SlideComplete(blEvent* event)
{
    if (m_touched != 0)
        m_touched = 0;
}

// 00202e48
void PromoHud::MoveUp()
{
    blSceneObject* scene = m_elements[0]->GetScene();
    blTweener* tweener = blSingleton<blTweener>::Instance();
    blVec2 position = {0.0f, 0.0f};
    position.y = m_origin.y;
    tweener->AddTween(scene, 200, static_cast<blTweener::ETweenProgress_Style>(0))->TweenY(position.y);
}

// 00202eb4
void PromoHud::MoveDown()
{
    blTweener* tweener = blSingleton<blTweener>::Instance();
    blVec2 position = {0.0f, 0.0f};
    position.y = m_origin.y + 200.0f;
    tweener->AddTween(m_elements[0]->GetScene(), 200, static_cast<blTweener::ETweenProgress_Style>(0))
        ->TweenY(position.y);
}

// 00203b08: faithful: the amount only sets the offset, the tween always goes 225 up.
void PromoHud::SlideDown(f32 amount)
{
    blTweener* tweener = blSingleton<blTweener>::Instance();
    blSceneObject* scene = m_elements[0]->GetScene();
    blVec2 position = scene->GetPosition();
    m_slideOffset = amount - 40.0f;
    tweener->AddTween(scene, 200, static_cast<blTweener::ETweenProgress_Style>(0))->TweenY(m_origin.y - 225.0f);
}

// 00203b94
void PromoHud::SlideUp()
{
    blTweener* tweener = blSingleton<blTweener>::Instance();
    blSceneObject* scene = m_elements[0]->GetScene();
    blVec2 position = scene->GetPosition();
    tweener->AddTween(scene, 200, static_cast<blTweener::ETweenProgress_Style>(0))->TweenY(m_origin.y);
    m_slideOffset = 0.0f;
}

// 002051a0
u32 PromoHud::GetNumItems()
{
    PromoManager::SPromoDesc* promo = blSingleton<PromoManager>::Instance()->GetActivePromo();
    if (promo == nullptr)
        return 0;
    return promo->numItems;
}

// 002051d0
bool PromoHud::HasPromo()
{
    return blSingleton<PromoManager>::Instance()->GetActivePromo() != nullptr;
}

// 00201ed0
void PromoHud::Init()
{
    m_state = kStateClosed;
    CreateMainPanel();
    CreateButtons();
    CollapseTouchArea();
    blSceneObject* scene = m_elements[0]->GetScene();
    m_outPosition = scene->GetPosition();
    m_inPosition = m_outPosition;
    m_outPosition.x = m_outPosition.x + (scene->GetWidth() + 60.0f);
    m_timers[0]->UseDescriptiveFormat(1);
    SlideOut();
}

// 00202094: gives the player promo item 1 or 2 and counts the purchase.
int PromoHud::AwardItem(u32 index)
{
    PromoManager::SPromoDesc* promo = blSingleton<PromoManager>::Instance()->GetActivePromo();
    if (promo == nullptr)
        return 0;
    LootManager* loot = blSingleton<LootManager>::Instance();
    DPlayer* player = blSingleton<EpisodeManager>::Instance()->GetPlayer();
    EpisodeManager* episodes = blSingleton<EpisodeManager>::Instance();
    u32 amount = 0;
    u32 type = 0;
    u32 item = 0;
    u32 variable = 0;
    if (index == 1) {
        amount = promo->items[0].amount;
        type = promo->items[0].type;
        item = promo->items[0].item;
        variable = promo->items[0].variable;
    } else if (index == 2) {
        amount = promo->items[1].amount;
        type = promo->items[1].type;
        item = promo->items[1].item;
        variable = promo->items[1].variable;
    }
    if (type != 0) {
        if (type == kPromoItemType_Cash) {
            player->Reward(DPlayer::kPlayerRewardCash, amount, nullptr);
        } else if (type == kPromoItemType_Skulls) {
            player->Reward(DPlayer::kPlayerRewardGold, amount, nullptr);
        } else if (type == kPromoItemType_Energy) {
            player->Reward(DPlayer::kPlayerRewardEnergy, amount, nullptr);
        } else {
            if (type != kPromoItemType_Item)
                return 0;
            LootManager::SLoot* container = loot->CreateLootContainer(player->GetSceneObject());
            blVec2 position = player->GetSceneObject()->GetWorldPos(1);
            loot->AddLootItem(container, item, amount, 1, 1, position.x, 0);
        }
        episodes->SetVariable(variable, episodes->GetVariable(variable) + 1, 0);
    }
    return 1;
}

// 00202250: the purchase popup's yes: the user data is the item (1, 2, else both).
void PromoHud::BuyItemCB(blEvent* event)
{
    PromoManager::SPromoDesc* promo = blSingleton<PromoManager>::Instance()->GetActivePromo();
    if (promo == nullptr)
        return;
    DPlayer* player = blSingleton<EpisodeManager>::Instance()->GetPlayer();
    int choice = static_cast<int>(reinterpret_cast<intptr_t>(event->m_pUserData));
    if (choice == 1) {
        if (AwardItem(1))
            player->Spend(0, promo->items[0].price);
    } else if (choice == 2) {
        // faithful: awards item 1 for the second item.
        if (AwardItem(1))
            player->Spend(0, promo->items[1].price);
    } else {
        if (AwardItem(1) && AwardItem(2))
            player->Spend(0, promo->bundlePrice);
    }
    UpdatePromo();
}

// 00202338: buys promo item 1, 2 or (any other user data) both. cash buys at once, gold asks first; short of
// either opens the store.
void PromoHud::BuyItem(blEvent* event)
{
    PromoManager::SPromoDesc* promo = blSingleton<PromoManager>::Instance()->GetActivePromo();
    if (promo == nullptr)
        return;
    int choice = static_cast<int>(reinterpret_cast<intptr_t>(event->m_pUserData));
    DPlayer* player = blSingleton<EpisodeManager>::Instance()->GetPlayer();
    u32 purchaseType;
    u32 price;
    if (choice == 1) {
        purchaseType = promo->items[0].purchaseType;
        price = promo->items[0].price;
    } else if (choice == 2) {
        purchaseType = promo->items[1].purchaseType;
        price = promo->items[1].price;
    } else {
        purchaseType = promo->bundlePurchaseType;
        price = promo->bundlePrice;
    }
    if (purchaseType == kPromoPurchaseType_Cash) {
        if (player->CanSpend(1, price) == 0) {
            blPopup::PopUpInformation info;
            blSingleton<blPopup>::Instance()->SetOption1Callback<PromoHud>(&info, this, &PromoHud::OpenInAppStore,
                reinterpret_cast<void*>(1));
            blSingleton<blPopup>::Instance()->SetOption2Callback<PromoHud>(&info, this, &PromoHud::OpenInAppStore,
                reinterpret_cast<void*>(1));
            blSingleton<blPopup>::Instance()->ShowPopup(static_cast<blPopup::EPopUpType>(0xb), &info);
        } else {
            player->Spend(1, price);
            if (choice == 1) {
                AwardItem(1);
            } else if (choice == 2) {
                AwardItem(2);
            } else {
                AwardItem(1);
                AwardItem(2);
            }
        }
    } else if (purchaseType == kPromoPurchaseType_Skulls) {
        if (player->CanSpend(0, price) == 0) {
            blPopup::PopUpInformation info;
            blSingleton<blPopup>::Instance()->SetOption1Callback<PromoHud>(&info, this, &PromoHud::OpenInAppStore,
                nullptr);
            blSingleton<blPopup>::Instance()->SetOption2Callback<PromoHud>(&info, this, &PromoHud::OpenInAppStore,
                nullptr);
            blSingleton<blPopup>::Instance()->ShowPopup(static_cast<blPopup::EPopUpType>(0xc), &info);
        } else {
            blPopup* popup = blSingleton<blPopup>::Instance();
            blPopup::PopUpInformation info;
            L_BlStrCpy(info.title, "Buying", 0x80, __FILE__, __LINE__);
            L_BlStrCpy(info.text, "Would you like to purchase this deal?", 0x204, __FILE__, __LINE__);
            L_BlStrCpy(info.option2Text, "Yes", 0x20, __FILE__, __LINE__);
            info.currency1 = BlHash("gold");
            info.cost1 = price;
            popup->SetOption2Callback<PromoHud>(&info, this, &PromoHud::BuyItemCB,
                reinterpret_cast<void*>(static_cast<intptr_t>(choice)));
            popup->ShowPopup(static_cast<blPopup::EPopUpType>(2), &info);
        }
    }
    UpdatePromo();
}

// 00202774: opens a closed panel and closes an open one.
void PromoHud::Toggle(blEvent* event)
{
    blSceneObject* scene = m_elements[0]->GetScene();
    u32 state = m_state;
    if (state == kStateOpening)
        return;
    if (state < kStateClosing) {
        m_state = kStateClosing;
        scene->SetAnimState(static_cast<blSceneObject::EBl2DAnim_State>(3), kPromoPanelAnimation_Close, 0);
        scene->AddEventCallback<PromoHud>(300, this, &PromoHud::ToggleComplete, nullptr);
        CollapseTouchArea();
    } else if (state == kStateClosed) {
        m_state = kStateOpening;
        scene->SetAnimState(static_cast<blSceneObject::EBl2DAnim_State>(3), kPromoPanelAnimation_Open, 0);
        scene->AddEventCallback<PromoHud>(300, this, &PromoHud::ToggleComplete, nullptr);
        ExpandTouchArea();
    }
}

// 0020286c: the open or close animation finished: shows the buttons for the promo's items.
void PromoHud::ToggleComplete(blEvent* event)
{
    blEffectManager* effects = blSingleton<blEffectManager>::Instance();
    blSceneObject* scene = m_elements[0]->GetScene();
    scene->RemoveEventCallback<PromoHud>(300, this, &PromoHud::ToggleComplete);
    if (m_state == kStateOpening) {
        PromoManager::SPromoDesc* promo = blSingleton<PromoManager>::Instance()->GetActivePromo();
        if (promo == nullptr) {
            m_state = kStateOpenOne;
            SlideOut();
            return;
        }
        effects->DisableButton(scene, BlHash("promo_btn"), 1);
        effects->EnableButton(scene, BlHash("close_btn"));
        if (promo->numItems == 1) {
            effects->EnableButton(scene, BlHash("btn_1"));
            effects->ShowButton(scene, BlHash("btn_1"));
            scene->ShowBl2DSprite(BlHash("currency_bg_1"), 0);
            effects->DisableButton(scene, BlHash("btn_2"), 1);
            effects->DisableButton(scene, BlHash("btn_3"), 1);
            effects->HideButton(scene, BlHash("btn_2"));
            effects->HideButton(scene, BlHash("btn_3"));
            scene->SetAnimState(blSceneObject::kBl2DAnimState2, kPromoPanelAnimation_OpenIdle1, 0);
            m_state = kStateOpenOne;
        } else if (promo->numItems == 2) {
            if (promo->bundled == 0) {
                // two items sold one by one.
                effects->EnableButton(scene, BlHash("btn_1"));
                effects->EnableButton(scene, BlHash("btn_2"));
                effects->ShowButton(scene, BlHash("btn_1"));
                effects->ShowButton(scene, BlHash("btn_2"));
                scene->ShowBl2DSprite(BlHash("currency_bg_1"), 0);
                scene->ShowBl2DSprite(BlHash("currency_bg_2"), 0);
                effects->DisableButton(scene, BlHash("btn_3"), 1);
                effects->HideButton(scene, BlHash("btn_3"));
                scene->HideBl2DSprite(BlHash("currency_bg_3"));
            } else {
                // two items sold as a bundle.
                effects->EnableButton(scene, BlHash("btn_3"));
                effects->ShowButton(scene, BlHash("btn_3"));
                scene->ShowBl2DSprite(BlHash("currency_bg_3"), 0);
                effects->DisableButton(scene, BlHash("btn_1"), 1);
                effects->DisableButton(scene, BlHash("btn_2"), 1);
                effects->HideButton(scene, BlHash("btn_1"));
                effects->HideButton(scene, BlHash("btn_2"));
                scene->HideBl2DSprite(BlHash("currency_bg_1"));
                scene->HideBl2DSprite(BlHash("currency_bg_2"));
            }
            scene->SetAnimState(blSceneObject::kBl2DAnimState2, kPromoPanelAnimation_OpenIdle2, 0);
            m_state = kStateOpenTwo;
        }
        UpdatePromo();
    } else if (m_state == kStateClosing) {
        m_state = kStateClosed;
        scene->SetAnimState(blSceneObject::kBl2DAnimState2, kPromoPanelAnimation_ClosedIdle, 0);
        effects->EnableButton(scene, BlHash("promo_btn"));
        effects->DisableButton(scene, BlHash("close_btn"), 1);
    }
}

// 00202f34: slides the panel off to the right, closing it first.
void PromoHud::SlideOut()
{
    blTweener* tweener = blSingleton<blTweener>::Instance();
    blSceneObject* scene = m_elements[0]->GetScene();
    if (m_state == kStateOpenOne || m_state == kStateOpenTwo)
        Toggle(nullptr);
    blVec2 position = m_outPosition;
    tweener->AddTween(scene, 250, static_cast<blTweener::ETweenProgress_Style>(4))
        ->TweenX(position.x)
        ->WithCallback<PromoHud>(this, &PromoHud::SlideComplete, nullptr);
}

// 00202fe8: fills the panel's texts and markers from the active promo, sliding it out once nothing is left to buy.
void PromoHud::UpdatePromo()
{
    PromoManager::SPromoDesc* promo = blSingleton<PromoManager>::Instance()->GetActivePromo();
    if (promo == nullptr)
        return;
    blSceneObject* scene = m_elements[0]->GetScene();
    EpisodeManager* episodes = blSingleton<EpisodeManager>::Instance();
    blEffectManager* effects = blSingleton<blEffectManager>::Instance();
    blRenderManager* render = blSingleton<blRenderManager>::Instance();
    bool soldOut = false;
    char text1[128];
    char text2[128];
    char sale[128];
    scene->ShowBl2DSprite(BlHash("btn_1_text"), 0);
    if (promo->numItems == 1) {
        text2[0] = '\0';
        if (static_cast<u32>(episodes->GetVariable(promo->items[0].variable)) < promo->items[0].maximum) {
            BlStrPrintf(__FILE__, __LINE__, text2, 0x80, "%u", promo->items[0].price);
            if (promo->items[0].purchaseType == kPromoPurchaseType_Cash)
                AddRichTextIcon(text2, 0x80, kZAMF_FontIcon_Cash, 1);
            else if (promo->items[0].purchaseType == kPromoPurchaseType_Skulls)
                AddRichTextIcon(text2, 0x80, kZAMF_FontIcon_Gold, 1);
            soldOut = false;
        } else {
            effects->DisableButton(scene, BlHash("btn_1"), 1);
            scene->HideBl2DSprite(BlHash("currency_bg_1"));
            scene->HideBl2DSprite(BlHash("btn_1_text"));
            soldOut = true;
        }
        m_texts[6]->SetText(text2);
        blSceneObject* marker = blSceneObject::CreateAsSprite(promo->items[0].icon, kZAMF_UIMaterial,
            GetAtlasForDevice(kZAMF_UIAtlasName));
        render->RegisterBl2DSpriteReplacement(scene, BlHash("promo_item1_marker"), marker);
        marker->FlipY();
        marker->SetPosition(marker->GetWidth() / 2.0f, marker->GetHeight() / -2.0f);
    } else if (promo->bundled == 0) {
        text1[0] = '\0';
        text2[0] = '\0';
        if (static_cast<u32>(episodes->GetVariable(promo->items[0].variable)) < promo->items[0].maximum) {
            BlStrPrintf(__FILE__, __LINE__, text1, 0x80, "%u", promo->items[0].price);
            if (promo->items[0].purchaseType == kPromoPurchaseType_Cash)
                AddRichTextIcon(text1, 0x80, kZAMF_FontIcon_Cash, 1);
            else if (promo->items[0].purchaseType == kPromoPurchaseType_Skulls)
                AddRichTextIcon(text1, 0x80, kZAMF_FontIcon_Gold, 1);
        } else {
            effects->DisableButton(scene, BlHash("btn_1"), 1);
            scene->HideBl2DSprite(BlHash("currency_bg_1"));
            scene->HideBl2DSprite(BlHash("btn_1_text"));
        }
        // faithful: item 2 is checked against item 1's maximum.
        if (static_cast<u32>(episodes->GetVariable(promo->items[1].variable)) < promo->items[0].maximum) {
            BlStrPrintf(__FILE__, __LINE__, text2, 0x80, "%u", promo->items[1].price);
            if (promo->items[1].purchaseType == kPromoPurchaseType_Cash)
                AddRichTextIcon(text2, 0x80, kZAMF_FontIcon_Cash, 1);
            else if (promo->items[1].purchaseType == kPromoPurchaseType_Skulls)
                AddRichTextIcon(text2, 0x80, kZAMF_FontIcon_Gold, 1);
            soldOut = false;
        } else {
            effects->DisableButton(scene, BlHash("btn_2"), 1);
            scene->HideBl2DSprite(BlHash("currency_bg_2"));
            scene->HideBl2DSprite(BlHash("btn_2_text"));
            soldOut = true;
        }
        m_texts[6]->SetText(text1);
        m_texts[10]->SetText(text2);
        blSceneObject* marker = blSceneObject::CreateAsSprite(promo->items[0].icon, kZAMF_UIMaterial,
            GetAtlasForDevice(kZAMF_UIAtlasName));
        render->RegisterBl2DSpriteReplacement(scene, BlHash("promo_item1_marker"), marker);
        marker = blSceneObject::CreateAsSprite(promo->items[1].icon, kZAMF_UIMaterial,
            GetAtlasForDevice(kZAMF_UIAtlasName));
        render->RegisterBl2DSpriteReplacement(scene, BlHash("promo_item2_marker"), marker);
    } else {
        text2[0] = '\0';
        scene->HideBl2DSprite(BlHash("btn_1_text"));
        scene->HideBl2DSprite(BlHash("btn_2_text"));
        bool done;
        if (static_cast<u32>(episodes->GetVariable(promo->items[0].variable)) < promo->items[0].maximum &&
            static_cast<u32>(episodes->GetVariable(promo->items[1].variable)) < promo->items[1].maximum)
            done = false;
        else
            done = true;
        if (done) {
            effects->DisableButton(scene, BlHash("btn_3"), 1);
            scene->HideBl2DSprite(BlHash("currency_bg_3"));
            scene->HideBl2DSprite(BlHash("btn_3_text"));
            soldOut = true;
        } else {
            BlStrPrintf(__FILE__, __LINE__, text2, 0x80, "%u", promo->bundlePrice);
            if (promo->bundlePurchaseType == kPromoPurchaseType_Cash)
                AddRichTextIcon(text2, 0x80, kZAMF_FontIcon_Cash, 1);
            else if (promo->bundlePurchaseType == kPromoPurchaseType_Skulls)
                AddRichTextIcon(text2, 0x80, kZAMF_FontIcon_Gold, 1);
        }
        m_texts[12]->SetText(text2);
        blSceneObject* marker = blSceneObject::CreateAsSprite(promo->items[0].icon, kZAMF_UIMaterial,
            GetAtlasForDevice(kZAMF_UIAtlasName));
        render->RegisterBl2DSpriteReplacement(scene, BlHash("promo_item1_marker"), marker);
        marker = blSceneObject::CreateAsSprite(promo->items[1].icon, kZAMF_UIMaterial,
            GetAtlasForDevice(kZAMF_UIAtlasName));
        render->RegisterBl2DSpriteReplacement(scene, BlHash("promo_item2_marker"), marker);
    }
    if (soldOut) {
        if (m_state != kStateClosed)
            Toggle(nullptr);
        SlideOut();
    }
    m_texts[0]->SetText(promo->title);
    m_texts[1]->SetText(promo->subtitle);
    if (promo->items[0].discount != 0)
        BlStrPrintf(__FILE__, __LINE__, sale, 0x80, "%u%%\noff", promo->items[0].discount);
    else
        BlStrPrintf(__FILE__, __LINE__, sale, 0x80, "Sale");
    m_texts[3]->SetText(sale);
    if (promo->items[1].discount != 0)
        BlStrPrintf(__FILE__, __LINE__, sale, 0x80, "%u%%\noff", promo->items[1].discount);
    else
        BlStrPrintf(__FILE__, __LINE__, sale, 0x80, "Sale");
    m_texts[7]->SetText(sale);
}

// 00203904: whether the promo still has something to buy.
int PromoHud::TestPromo()
{
    PromoManager::SPromoDesc* promo = blSingleton<PromoManager>::Instance()->GetActivePromo();
    if (promo == nullptr)
        return 0;
    EpisodeManager* episodes = blSingleton<EpisodeManager>::Instance();
    bool soldOut = false;
    if (promo->numItems == 1) {
        soldOut = (u32)episodes->GetVariable(promo->items[0].variable) >= promo->items[0].maximum;
    } else if (promo->bundled == 0) {
        // faithful: the second item is checked against the first one's maximum, and wins.
        soldOut = (u32)episodes->GetVariable(promo->items[0].variable) >= promo->items[0].maximum;
        soldOut = (u32)episodes->GetVariable(promo->items[1].variable) >= promo->items[0].maximum;
    } else {
        if ((u32)episodes->GetVariable(promo->items[0].variable) >= promo->items[0].maximum ||
            (u32)episodes->GetVariable(promo->items[1].variable) >= promo->items[1].maximum)
            soldOut = true;
    }
    return !soldOut;
}

// 00203a44: slides the panel on screen when there is a promo.
void PromoHud::SlideIn()
{
    blTweener* tweener = blSingleton<blTweener>::Instance();
    blSceneObject* scene = m_elements[0]->GetScene();
    blVec2 position = m_inPosition;
    if (TestPromo() == 0)
        return;
    tweener->AddTween(scene, 250, static_cast<blTweener::ETweenProgress_Style>(4))
        ->TweenX(position.x)
        ->WithCallback<PromoHud>(this, &PromoHud::SlideComplete, nullptr);
    if (Visible())
        BlSessionM_ShowButton(0);
}

// 00203c08: loads the panel and makes its texts.
void PromoHud::CreateMainPanel()
{
    blHudElementFactory* factory = blSingleton<blHudElementFactory>::Instance();
    char text[128];
    blSceneObject* panel = blSceneObject::CreateAsBl2D("promo_hud.bl2d", kZAMF_UIMaterial, 0,
        GetHudSceneBatchLoaderForDevice());
    m_elements[0] = factory->NewHUDElement("promo_hud:panel", panel);
    blSceneObject* font;
    font = blSceneObject::CreateAsFont(BlHash("promo_hud:timer"), "", GetDefaultFontForDevice(), kZAMF_DefaultFontMaterial, 0x20,
        static_cast<blTextAlign>(2), 0, __FILE__, __LINE__);
    m_timers[0] = static_cast<CCounterHudElement<u32>*>(factory->NewCounterElement("promo_hud:timer", font));
    font = blSceneObject::CreateAsFont(BlHash("promo_hud:titletext"), "Limited time!", GetDefaultFontForDevice(), kZAMF_DefaultFontMaterial, 0x20,
        static_cast<blTextAlign>(2), 0, __FILE__, __LINE__);
    m_texts[2] = static_cast<CTextHudElement<char*>*>(factory->NewCharTextElement("promo_hud:specialtext", font));
    PromoManager::SPromoDesc* promo = blSingleton<PromoManager>::Instance()->GetActivePromo();
    if (promo == nullptr) {
        font = blSceneObject::CreateAsFont(BlHash("promo_hud:titletext"), "", GetDefaultFontForDevice(), kZAMF_DefaultFontMaterial, 0x20,
            static_cast<blTextAlign>(2), 0, __FILE__, __LINE__);
        m_texts[0] = static_cast<CTextHudElement<char*>*>(factory->NewCharTextElement("promo_hud:titletext", font));
        font = blSceneObject::CreateAsFont(BlHash("promo_hud:msgtext"), "", GetDefaultFontForDevice(), kZAMF_DefaultFontMaterial, 0x20,
            static_cast<blTextAlign>(2), 0, __FILE__, __LINE__);
        m_texts[1] = static_cast<CTextHudElement<char*>*>(factory->NewCharTextElement("promo_hud:msgtext", font));
        font = blSceneObject::CreateAsFont(BlHash("promo_hud:item1discount"), "", GetDefaultFontForDevice(), kZAMF_DefaultFontMaterial, 0x20,
            static_cast<blTextAlign>(2), 0, __FILE__, __LINE__);
        m_texts[3] = static_cast<CTextHudElement<char*>*>(factory->NewCharTextElement("promo_hud:item1discount", font));
        font = blSceneObject::CreateAsFont(BlHash("promo_hud:item1offertext"), "", GetDefaultFontForDevice(), kZAMF_DefaultFontMaterial, 0x20,
            static_cast<blTextAlign>(2), 0, __FILE__, __LINE__);
        m_texts[4] = static_cast<CTextHudElement<char*>*>(factory->NewCharTextElement("promo_hud:item1offertext", font));
        font = blSceneObject::CreateAsFont(BlHash("promo_hud:item2offertext"), "", GetDefaultFontForDevice(), kZAMF_DefaultFontMaterial, 0x20,
            static_cast<blTextAlign>(2), 0, __FILE__, __LINE__);
        m_texts[8] = static_cast<CTextHudElement<char*>*>(factory->NewCharTextElement("promo_hud:item2offertext", font));
        font = blSceneObject::CreateAsFont(BlHash("promo_hud:item2discount"), "", GetDefaultFontForDevice(), kZAMF_DefaultFontMaterial, 0x20,
            static_cast<blTextAlign>(2), 0, __FILE__, __LINE__);
        m_texts[7] = static_cast<CTextHudElement<char*>*>(factory->NewCharTextElement("promo_hud:item2discount", font));
    } else {
        font = blSceneObject::CreateAsFont(BlHash("promo_hud:titletext"), promo->title, GetDefaultFontForDevice(), kZAMF_DefaultFontMaterial, 0x20,
            static_cast<blTextAlign>(2), 0, __FILE__, __LINE__);
        m_texts[0] = static_cast<CTextHudElement<char*>*>(factory->NewCharTextElement("promo_hud:titletext", font));
        font = blSceneObject::CreateAsFont(BlHash("promo_hud:msgtext"), promo->subtitle, GetDefaultFontForDevice(), kZAMF_DefaultFontMaterial, 0x20,
            static_cast<blTextAlign>(2), 0, __FILE__, __LINE__);
        m_texts[1] = static_cast<CTextHudElement<char*>*>(factory->NewCharTextElement("promo_hud:msgtext", font));
        if (promo->items[0].discount != 0)
            BlStrPrintf(__FILE__, __LINE__, text, 0x80, "%u%%\noff", promo->items[0].discount);
        else
            BlStrPrintf(__FILE__, __LINE__, text, 0x80, "Sale");
        font = blSceneObject::CreateAsFont(BlHash("promo_hud:item1discount"), text, GetDefaultFontForDevice(), kZAMF_DefaultFontMaterial, 0x20,
            static_cast<blTextAlign>(2), 0, __FILE__, __LINE__);
        m_texts[3] = static_cast<CTextHudElement<char*>*>(factory->NewCharTextElement("promo_hud:item1discount", font));
        font = blSceneObject::CreateAsFont(BlHash("promo_hud:item1offertext"), "", GetDefaultFontForDevice(), kZAMF_DefaultFontMaterial, 0x20,
            static_cast<blTextAlign>(2), 0, __FILE__, __LINE__);
        m_texts[4] = static_cast<CTextHudElement<char*>*>(factory->NewCharTextElement("promo_hud:item1offertext", font));
        font = blSceneObject::CreateAsFont(BlHash("promo_hud:item2offertext"), "", GetDefaultFontForDevice(), kZAMF_DefaultFontMaterial, 0x20,
            static_cast<blTextAlign>(2), 0, __FILE__, __LINE__);
        m_texts[8] = static_cast<CTextHudElement<char*>*>(factory->NewCharTextElement("promo_hud:item2offertext", font));
        if (promo->items[1].discount != 0)
            BlStrPrintf(__FILE__, __LINE__, text, 0x80, "%u%%\noff", promo->items[1].discount);
        else
            BlStrPrintf(__FILE__, __LINE__, text, 0x80, "Sale");
        font = blSceneObject::CreateAsFont(BlHash("promo_hud:item2discount"), text, GetDefaultFontForDevice(), kZAMF_DefaultFontMaterial, 0x20,
            static_cast<blTextAlign>(2), 0, __FILE__, __LINE__);
        m_texts[7] = static_cast<CTextHudElement<char*>*>(factory->NewCharTextElement("promo_hud:item2discount", font));
    }
    BlStrPrintf(__FILE__, __LINE__, text, 0x80, "Buy");
    font = blSceneObject::CreateAsFont(BlHash("promo_hud:item1buybuttontext"), text, GetDefaultFontForDevice(), kZAMF_DefaultFontMaterial, 0x20,
        static_cast<blTextAlign>(2), 0, __FILE__, __LINE__);
    m_texts[5] = static_cast<CTextHudElement<char*>*>(factory->NewCharTextElement("promo_hud:item1buybuttontext", font));
    font = blSceneObject::CreateAsFont(BlHash("promo_hud:item1costtext"), "", GetDefaultFontForDevice(), kZAMF_DefaultFontMaterial, 0x20,
        static_cast<blTextAlign>(2), 0, __FILE__, __LINE__);
    m_texts[6] = static_cast<CTextHudElement<char*>*>(factory->NewCharTextElement("promo_hud:item1costtext", font));
    BlStrPrintf(__FILE__, __LINE__, text, 0x80, "Buy");
    font = blSceneObject::CreateAsFont(BlHash("promo_hud:item2buybuttontext"), text, GetDefaultFontForDevice(), kZAMF_DefaultFontMaterial, 0x20,
        static_cast<blTextAlign>(2), 0, __FILE__, __LINE__);
    m_texts[9] = static_cast<CTextHudElement<char*>*>(factory->NewCharTextElement("promo_hud:item2buybuttontext", font));
    font = blSceneObject::CreateAsFont(BlHash("promo_hud:item2costtext"), "", GetDefaultFontForDevice(), kZAMF_DefaultFontMaterial, 0x20,
        static_cast<blTextAlign>(2), 0, __FILE__, __LINE__);
    m_texts[10] = static_cast<CTextHudElement<char*>*>(factory->NewCharTextElement("promo_hud:item2costtext", font));
    BlStrPrintf(__FILE__, __LINE__, text, 0x80, "Buy");
    font = blSceneObject::CreateAsFont(BlHash("promo_hud:item3buybuttontext"), text, GetDefaultFontForDevice(), kZAMF_DefaultFontMaterial, 0x20,
        static_cast<blTextAlign>(2), 0, __FILE__, __LINE__);
    m_texts[11] = static_cast<CTextHudElement<char*>*>(factory->NewCharTextElement("promo_hud:item3buybuttontext", font));
    font = blSceneObject::CreateAsFont(BlHash("promo_hud:item3costtext"), "", GetDefaultFontForDevice(), kZAMF_DefaultFontMaterial, 0x20,
        static_cast<blTextAlign>(2), 0, __FILE__, __LINE__);
    m_texts[12] = static_cast<CTextHudElement<char*>*>(factory->NewCharTextElement("promo_hud:item3costtext", font));
    m_origin.x = static_cast<f32>(BlGraphics_GetScreenWidth()) - panel->GetWidth() * 0.5f;
    m_origin.y = static_cast<f32>(static_cast<f64>(static_cast<f32>(BlGraphics_GetScreenHeight()) * 0.75f) -
        static_cast<f64>(panel->GetHeight()) * 0.5 + 20.0);
    AddElement(m_elements[0]);
    AddElement(m_timers[0], m_elements[0]);
    AddElement(m_texts[0], m_elements[0]);
    AddElement(m_texts[1], m_elements[0]);
    AddElement(m_texts[2], m_elements[0]);
    AddElement(m_texts[4], m_elements[0]);
    AddElement(m_texts[3], m_elements[0]);
    AddElement(m_texts[5], m_elements[0]);
    AddElement(m_texts[6], m_elements[0]);
    AddElement(m_texts[8], m_elements[0]);
    AddElement(m_texts[7], m_elements[0]);
    AddElement(m_texts[9], m_elements[0]);
    AddElement(m_texts[10], m_elements[0]);
    AddElement(m_texts[11], m_elements[0]);
    AddElement(m_texts[12], m_elements[0]);
    m_elements[0]->SetPosition(m_origin);
    m_timers[0]->SetMarkerPosition(BlHash("time_text_marker"));
    m_timers[0]->SetObservedData(nullptr);
    m_texts[0]->SetMarkerPosition(BlHash("promo_text1_marker"));
    m_texts[1]->SetMarkerPosition(BlHash("promo_text2_marker"));
    m_texts[2]->SetMarkerPosition(BlHash("limited_time_text_marker"));
    m_texts[3]->SetMarkerPosition(BlHash("discount_number1_marker"));
    m_texts[5]->SetMarkerPosition(BlHash("btn_1_text"));
    m_texts[6]->SetMarkerPosition(BlHash("btn_1_currency_text"));
    m_texts[7]->SetMarkerPosition(BlHash("discount_number2_marker"));
    m_texts[9]->SetMarkerPosition(BlHash("btn_2_text"));
    m_texts[10]->SetMarkerPosition(BlHash("btn_2_currency_text"));
    m_texts[11]->SetMarkerPosition(BlHash("btn_3_text"));
    m_texts[12]->SetMarkerPosition(BlHash("btn_3_currency_text"));
    panel->HideBl2DSprite(BlHash("progress_bar_crop"));
}

// 00204dd8: the buttons' user data is the item to buy (3 for both).
void PromoHud::CreateButtons()
{
    blEffectManager* effects = blSingleton<blEffectManager>::Instance();
    blSceneObject* scene = m_elements[0]->GetScene();
    effects->MakeButton<PromoHud>(scene, BlHash("promo_btn"), BlHash("promo_btn_down"), this, &PromoHud::Toggle, 0,
        nullptr, 0, 0, blEffectManager::kDefaultButtonSound);
    effects->MakeButton<PromoHud>(scene, BlHash("close_btn"), BlHash("close_btn_down"), this, &PromoHud::Toggle, 0,
        nullptr, 0, 0, blEffectManager::kDefaultButtonSound);
    effects->MakeButton<PromoHud>(scene, BlHash("btn_1"), BlHash("btn_1_down"), this, &PromoHud::BuyItem, 0,
        reinterpret_cast<void*>(1), 0, 0, blEffectManager::kDefaultButtonSound);
    effects->MakeButton<PromoHud>(scene, BlHash("btn_2"), BlHash("btn_2_down"), this, &PromoHud::BuyItem, 0,
        reinterpret_cast<void*>(2), 0, 0, blEffectManager::kDefaultButtonSound);
    effects->MakeButton<PromoHud>(scene, BlHash("btn_3"), BlHash("btn_3_down"), this, &PromoHud::BuyItem, 0,
        reinterpret_cast<void*>(3), 0, 0, blEffectManager::kDefaultButtonSound);
}

// 0020504c: the time left on the panel; slides a closed panel out once the promo ended.
void PromoHud::UpdatePromoTimer(f32 elapsed)
{
    PromoManager::SPromoDesc* promo = blSingleton<PromoManager>::Instance()->GetActivePromo();
    if (promo == nullptr)
        return;
    m_elapsed = m_elapsed + elapsed;
    u32 now = BlSecondsSince1970(0);
    u32 left = 0;
    if (promo->startTime < now && now < promo->endTime)
        left = promo->endTime - now;
    char text[0x80];
    BlMemZero(text, 0x80);
    BlSecondsDurationInFriendlyReallyShort(text, 0x20, left);
    m_timers[0]->SetObservedData(nullptr);
    m_timers[0]->SetText(text);
    blTweener* tweener = blSingleton<blTweener>::Instance();
    blSceneObject* scene = m_elements[0]->GetScene();
    if (promo->endTime < now && m_state == kStateClosed && tweener->IsTweening(scene) == 0)
        SlideOut();
}
