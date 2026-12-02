#include "state_iap_new.h"
#include "PortConfig.h"
#include "Decomp.h"
#include "adcolony.h"
#include "bl_2dscene.h"
#include "bl_func.h"
#include "bl_graphics.h"
#include "bl_permdata.h"
#include "bl_playhaven.h"
#include "bl_chartboost.h"
#include "bl_tapjoyconnect.h"
#include "bl_web.h"
#include "bloo/bl_app.h"
#include "bloo/bl_effectmanager.h"
#include "bloo/bl_gameobject.h"
#include "bloo/bl_eventmanager.h"
#include "bloo/bl_hudmanager.h"
#include "bloo/bl_networkmanager.h"
#include "bloo/bl_objectmanager.h"
#include "bloo/bl_popup.h"
#include "bloo/bl_rendermanager.h"
#include "bloo/bl_scenenode.h"
#include "bloo/bl_sceneobject.h"
#include "bloo/bl_stringmanager.h"
#include "bloo/bl_timer.h"
#include "bloo/bl_tweener.h"
#include "decorator_player.h"
#include "default_hud.h"
#include "enemy_hud.h"
#include "episode_manager.h"
#include "event_hud.h"
#include "global.h"
#include "promo_hud.h"
#include "todo_hud.h"
#include "zamf_adcolony.h"
#include "zamf_dialogs.h"
#include "zamf_quests.h"
#include "zamf_utilities.h"
#include "zf_combatcontroller.h"

const char* kTapjoyCurrencyId_Gold = "gold";
const char* kTapjoyCurrencyId_Cash = "cash";

const char* IAPStateNew::pCashFmt = "iap_cash_%u";
const char* IAPStateNew::pGoldFmt = "iap_gold_%u";
const char* IAPStateNew::pEnergyFmt = "iap_energy_%u";
const char* IAPStateNew::pTitleMarkerFmt = "card%u_title_marker";
const char* IAPStateNew::pPriceMarkerFmt = "card%u_price_marker";
const char* IAPStateNew::pBgMarkerFmt = "card_bg%u";
const char* IAPStateNew::kResourceNames[1] = {"iap.bl2d"};

// the class statics, set up by this object's static init (0023bf70, _INIT_53 0023c450) after the header statics.
u32 IAPStateNew::kIAPTab_Gold = BlHash("tab_gold");
u32 IAPStateNew::kIAPTab_Cash = BlHash("tab_cash");
u32 IAPStateNew::kIAPTab_Energy = BlHash("tab_energy");
u32 IAPStateNew::kIAPTab_Gold_Up = BlHash("tab_gold_up");
u32 IAPStateNew::kIAPTab_Cash_Up = BlHash("tab_cash_up");
u32 IAPStateNew::kIAPTab_Energy_Up = BlHash("tab_energy_up");

// 003af538
static const blVec2 s_zeroVec2 = {0.0f, 0.0f};

// 002377e0 (00237758 base object)
IAPStateNew::IAPStateNew()
{
    m_refreshing = 0;
    m_busy = 0;
    m_purchasing = 0;
    m_tryPending = 0;
    m_trySucceeded = 0;
    m_purchasePending = 0;
    m_targetItems = 3;
    m_tab = 3;
    m_productCount = 0;
    m_waitTime = 0.0f;
}

// 002378c4 (0023787c base object)
IAPStateNew::~IAPStateNew() {}

// 00237934 (00237918 thunk): opens dimmed (clear on the energy tab), refreshes the products and reads the bonus
// tuning. the MOTD delay is added and removed at once (faithful).
void IAPStateNew::Init()
{
    LoadResources();
    InitializeScenes();
    RegisterTouchEvents();
    InitializeIAPProducts();
    m_tab = 3;
    m_waitTime = 0.0f;
    m_purchasing = 0;
    m_tryPending = 0;
    m_trySucceeded = 0;
    m_refreshing = 0;
    m_unavailable = 0;
    m_selectedIndex = (u32)-1;
    blSceneObject* scene = m_scenes[0];
    scene->SetFade(0.0f);
    // port: earn-only, so the store only sells energy for gold
    if (!PortConfig_RealMoneyStore())
        m_targetItems = 2;
    if (m_targetItems == 2 || m_targetItems == kIAPTab_Energy) {
        blSingleton<blTweener>::Instance()
            ->AddTween(scene, kZAMF_LocationFadeDurationMS, (blTweener::ETweenProgress_Style)0)
            ->TweenFade(0.0f);
    } else {
        blSingleton<blTweener>::Instance()
            ->AddTween(scene, kZAMF_LocationFadeDurationMS, (blTweener::ETweenProgress_Style)0)
            ->TweenFade(0.75f);
    }
    RefreshProducts();
    DefaultHud* hud = (DefaultHud*)blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_DefaultHud);
    hud->Disable(3, 0);
    hud->Disable(2, 0);
    hud->Disable(0, 0);
    hud->Disable(1, 0);
    blSingleton<EpisodeManager>::Instance()->ChooseAmbientAudio(1, 0);
    blSingleton<EpisodeManager>::Instance()->SetEnteringFullScreenUI(0);
    if (blSingleton<EpisodeManager>::Instance()->IsPlayHavenActive()) {
        void* playHaven = BlGetPlayHavenInstance();
        DPlayer* player = blSingleton<EpisodeManager>::Instance()->GetPlayer();
        BlPlayHaven_RequestContentForPlacement(playHaven,
            player->HasMadeDecentPurchase() == 0 ? "bank_launch" : "bank_launch_paid");
    }
    if (blSingleton<blTimer>::Instance()->HasPersistentDelay(BlHash("store_motd")) == 0) {
        OnShowMOTD(nullptr);
    } else {
        u32 delay = BlWeb_RemoteConstUIntVal(blSingleton<blNetworkManager>::Instance()->GetWebInterface(),
            BlHash("store_motd_delay"), 86400);
        blSingleton<blTimer>::Instance()->AddPersistentDelay(BlHash("store_motd"), delay, this,
            &IAPStateNew::OnShowMOTD, 0);
        blSingleton<blTimer>::Instance()->RemoveDelay(this, &IAPStateNew::OnShowMOTD,
            (void*)(uintptr_t)BlHash("store_motd"));
    }
    m_hardBonusFactor = BlWeb_RemoteConstFloatVal(blSingleton<blNetworkManager>::Instance()->GetWebInterface(),
        BlHash("hard_bonus_factor"), 1.0f);
    m_softBonusFactor = BlWeb_RemoteConstFloatVal(blSingleton<blNetworkManager>::Instance()->GetWebInterface(),
        BlHash("soft_bonus_factor"), 1.0f);
    m_hardBonusDifference = (u32)BlWeb_RemoteConstFloatVal(
        blSingleton<blNetworkManager>::Instance()->GetWebInterface(), BlHash("hard_bonus_difference"), 0.0f);
    m_softBonusDifference = (u32)BlWeb_RemoteConstFloatVal(
        blSingleton<blNetworkManager>::Instance()->GetWebInterface(), BlHash("soft_bonus_difference"), 0.0f);
    AdColony_PrepareVideos(nullptr);
}

// 00237ce4: the server's store message ("0" for none), as a store popup (dialog 1) or an OK popup, again after the
// server's delay (the delay is removed right after it is added; faithful).
void IAPStateNew::OnShowMOTD(blEvent* event)
{
    const char* message =
        BlWeb_RemoteConstStringVal(blSingleton<blNetworkManager>::Instance()->GetWebInterface(), BlHash("store_motd"), "0");
    const char* title = BlWeb_RemoteConstStringVal(blSingleton<blNetworkManager>::Instance()->GetWebInterface(),
        BlHash("store_motd_title"), "Message of the Day");
    if (BlHash(message) == BlHash("0"))
        return;
    u32 dialog = BlWeb_RemoteConstUIntVal(blSingleton<blNetworkManager>::Instance()->GetWebInterface(),
        BlHash("store_motd_dialog"), 0);
    u32 delay = BlWeb_RemoteConstUIntVal(blSingleton<blNetworkManager>::Instance()->GetWebInterface(),
        BlHash("store_motd_delay"), 86400);
    if (dialog == 1) {
        blPopup::PopUpInformation info;
        L_BlStrCpy(info.title, blSingleton<blStringManager>::Instance()->GetLocalizedString(title, 0x80), 0x80,
            __FILE__, __LINE__);
        L_BlStrCpy(info.text, blSingleton<blStringManager>::Instance()->GetLocalizedString(message, 0x204), 0x204,
            __FILE__, __LINE__);
        L_BlStrCpy(info.option1Text, blSingleton<blStringManager>::Instance()->GetLocalizedString("Cash", 0x81), 0x80,
            __FILE__, __LINE__);
        L_BlStrCpy(info.option2Text, blSingleton<blStringManager>::Instance()->GetLocalizedString("Gold", 0x81), 0x80,
            __FILE__, __LINE__);
        info.currency1 = BlHash("gold");
        info.cost1 = 0;
        info.currency2 = BlHash("cash");
        info.cost2 = 0;
        blPopup::SetOption1Callback(&info, this, &IAPStateNew::OnOpenIAPCash, nullptr);
        blPopup::SetOption2Callback(&info, this, &IAPStateNew::OnOpenIAPGold, nullptr);
        blSingleton<blPopup>::Instance()->ShowPopup((blPopup::EPopUpType)3, &info);
    } else {
        blSingleton<blPopup>::Instance()->ShowOKPopup(
            blSingleton<blStringManager>::Instance()->GetLocalizedString(title, 0x81),
            blSingleton<blStringManager>::Instance()->GetLocalizedString(message, 0x81));
    }
    blSingleton<blTimer>::Instance()->AddPersistentDelay(BlHash("store_motd"), delay, this, &IAPStateNew::OnShowMOTD,
        0);
    blSingleton<blTimer>::Instance()->RemoveDelay(this, &IAPStateNew::OnShowMOTD,
        (void*)(uintptr_t)BlHash("store_motd"));
}

// 00238148
void IAPStateNew::OnOpenIAPCash(blEvent* event)
{
    DefaultHud* hud = (DefaultHud*)blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_DefaultHud);
    blEvent open;
    open.m_pUserData = (void*)1;
    hud->OpenStore(&open);
}

// 00238194
void IAPStateNew::OnOpenIAPGold(blEvent* event)
{
    DefaultHud* hud = (DefaultHud*)blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_DefaultHud);
    blEvent open;
    open.m_pUserData = nullptr;
    hud->OpenStore(&open);
}

// 002381fc (002381e0 thunk): runs the pending purchase callback and tears the store down.
void IAPStateNew::Cleanup()
{
    blSingleton<EpisodeManager>::Instance()->OnPurchaseAnimComplete(nullptr);
    blSingleton<blIapManager>::Instance()->StopWaitingOnPurchase();
    if (m_purchasePending != 0 && m_purchaseCallback.Exists()) {
        blEvent event;
        m_purchaseCallback.Call(&event);
    }
    m_purchasePending = 0;
    m_purchaseCallback.Clear();
    m_waitTime = 0.0f;
    m_busy = 0;
    m_tryPending = 0;
    m_purchasing = 0;
    m_trySucceeded = 0;
    m_refreshing = 0;
    m_unavailable = 0;
    m_tab = 3;
    blEffectManager* effects = blSingleton<blEffectManager>::Instance();
    effects->RemoveButton(m_scenes[0], BlHash("close_btn"));
    effects->RemoveButton(m_scenes[0], kIAPTab_Cash);
    effects->RemoveButton(m_scenes[0], kIAPTab_Energy);
    effects->RemoveButton(m_scenes[0], kIAPTab_Gold);
    for (u32 i = 0; i < 8; i++)
        HideIAPProduct(i);
    if (m_pBusyText != nullptr) {
        blSingleton<blObjectManager>::Instance()->PrepareToDelete(m_pBusyText);
        m_pBusyText = nullptr;
    }
    for (u32 i = 0; i < 1; i++) {
        if (m_scenes[i] != nullptr) {
            blSingleton<blObjectManager>::Instance()->PrepareToDelete(m_scenes[i]);
            m_scenes[i] = nullptr;
        }
    }
    blSingleton<blRenderManager>::Instance()->ClearTextureAtlas(kZAMF_TemporaryAtlas, 1);
    blSingleton<zfCombatController>::Instance()->ReturnFromStore();
}

// 00238468 (0023844c thunk)
void IAPStateNew::Pause() {}

// 0023848c (00238470 thunk)
void IAPStateNew::Resume() {}

// 00238494
void IAPStateNew::ShowPurchaseAnim(blEvent* event)
{
    blSingleton<EpisodeManager>::Instance()->PurchaseAnim(blSingleton<blEventManager>::Instance()->GetLastTouchPos());
}

// 002384e8 (002384c4 thunk): waits for the product list (giving up after 10), then for a running purchase. a
// bought cash or gold pack is scaled by the server bonus and added to the bought totals.
void IAPStateNew::Update(IGame* game)
{
    blSceneObject* scene = m_scenes[0];
    if (m_unavailable == 0 && !blSingleton<blIapManager>::Instance()->IsIAPError())
        m_unavailable = 0;
    else
        m_unavailable = 1;
    if (m_tapjoyShown != 0 && !BlTapjoyConnect_IsVisible(BlGetTapjoyInstance()))
        m_tapjoyShown = 0;
    if (m_unavailable != 0) {
        m_busy = 0;
        if (m_tab != 2)
            m_pUnavailableText->SetVisible(1);
        if (m_targetItems == 1)
            SwitchToTab(1, 1);
        else if (m_targetItems == 0)
            SwitchToTab(0, 1);
        else if (m_targetItems == 2)
            SwitchToTab(2, 1);
        HideBusyWait();
        return;
    }
    if (m_busy == 0) {
        if (m_targetItems == 2) {
            SwitchToTab(m_targetItems, 0);
        } else if (m_unavailable == 0 && m_targetItems != 3 && m_refreshing == 0) {
            if (RefreshProducts() != 0)
                m_busy = 1;
        } else if (m_targetItems != 3) {
            SwitchToTab(m_targetItems, 0);
        }
        return;
    }
    if (m_purchasing == 0) {
        if (!blSingleton<blIapManager>::Instance()->IsReadyForIAP()) {
            m_waitTime = (f32)((f64)m_waitTime + 0.033);
            if (m_waitTime > 10.0f) {
                blSingleton<blPopup>::Instance()->ShowOKPopup(
                    blSingleton<blStringManager>::Instance()->GetLocalizedString("Error", 0x81),
                    blSingleton<blStringManager>::Instance()->GetLocalizedString(
                        "Could not retrieve IAP purchases. Please check your network settings and try again.", 0x81));
                blSingleton<blIapManager>::Instance()->StopWaitingOnPurchase();
                m_busy = 0;
                m_unavailable = 1;
                m_waitTime = 0.0f;
                HideBusyWait();
            }
        } else {
            if (m_targetItems == 1)
                SwitchToTab(1, 1);
            else if (m_targetItems == 0)
                SwitchToTab(0, 1);
            else if (m_targetItems == 2)
                SwitchToTab(2, 1);
            m_busy = 0;
            HideBusyWait();
        }
        return;
    }
    if (m_tryPending != 0 || m_pSelected == nullptr)
        return;
    u32 rewardType = m_pSelected->rewardType;
    u32 amount = m_pSelected->rewardAmount;
    if (m_trySucceeded == 0) {
        m_purchasing = 0;
        m_trySucceeded = 0;
        m_tryPending = 0;
        if (BlGetCurrentMarketType() != 1) {
            blSingleton<blPopup>::Instance()->ShowOKPopup(
                blSingleton<blStringManager>::Instance()->GetString(BlHash("failed_iap_title")),
                blSingleton<blStringManager>::Instance()->GetString(BlHash("failed_iap_body")));
        }
        if (blSingleton<EpisodeManager>::Instance()->IsPlayHavenActive()) {
            void* playHaven = BlGetPlayHavenInstance();
            DPlayer* player = blSingleton<EpisodeManager>::Instance()->GetPlayer();
            BlPlayHaven_RequestContentForPlacement(playHaven,
                player->HasMadeDecentPurchase() == 0 ? "iap_cancelled_in_store" : "iap_cancelled_in_store_paid");
        }
        blChartboost_cacheInterstitialIAPCancelledInStore();
        blChartboost_showInterstitialIAPCancelledInStore();
    } else {
        m_purchasing = 0;
        m_busy = 0;
        m_trySucceeded = 0;
        if (rewardType == BlHash("cash"))
            amount = (u32)((f32)amount * m_softBonusFactor + (f32)m_softBonusDifference);
        else if (rewardType == BlHash("gold"))
            amount = (u32)((f32)amount * m_hardBonusFactor + (f32)m_hardBonusDifference);
        char text[0x100];
        BlStrPrintf(__FILE__, __LINE__, text, 0x100, "%s\n%d ",
            blSingleton<blStringManager>::Instance()->GetLocalizedString("You have successfully purchased ", 0x81),
            amount);
        if (rewardType == BlHash("cash"))
            AddRichTextIcon(text, 0x100, kZAMF_FontIcon_Cash, 0);
        else
            AddRichTextIcon(text, 0x100, kZAMF_FontIcon_Gold, 0);
        if (BlGetCurrentMarketType() != 1) {
            blPopup::PopUpInformation info;
            L_BlStrCpy(info.title, blSingleton<blStringManager>::Instance()->GetLocalizedString("Sale Complete", 0x81),
                0x80, __FILE__, __LINE__);
            L_BlStrCpy(info.text, text, 0x204, __FILE__, __LINE__);
            blPopup::SetCloseCallback(&info, this, &IAPStateNew::ShowPurchaseAnim, nullptr);
            blPopup::SetOption1Callback(&info, this, &IAPStateNew::ShowPurchaseAnim, nullptr);
            blSingleton<blPopup>::Instance()->ShowPopup((blPopup::EPopUpType)0, &info);
        }
        if (rewardType == BlHash("cash")) {
            blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetSaveData()->boughtCash += amount;
            BlPermData_SetUInt(BlHash("boughtCash"),
                blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetSaveData()->boughtCash);
        } else if (rewardType == BlHash("gold")) {
            blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetSaveData()->boughtSkulls += amount;
            BlPermData_SetUInt(BlHash("boughtGold"),
                blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetSaveData()->boughtSkulls);
        }
        // the card's sprite name is built and never used.
        char sprite[0x80];
        BlStrPrintf(__FILE__, __LINE__, sprite, 0x80, pBgMarkerFmt, m_selectedIndex + 1);
        if (m_tab == 1)
            BlStrPrintf(__FILE__, __LINE__, sprite, 0x80, pCashFmt, m_selectedIndex + 1);
        else if (m_tab == 0)
            BlStrPrintf(__FILE__, __LINE__, sprite, 0x80, pGoldFmt, m_selectedIndex + 1);
        else if (m_tab == 2)
            BlStrPrintf(__FILE__, __LINE__, sprite, 0x80, pEnergyFmt, m_selectedIndex + 1);
        blSingleton<EpisodeManager>::Instance()->ForceSave();
    }
    HideBusyWait();
    blSingleton<blTweener>::Instance()
        ->AddTween(scene, kZAMF_LocationFadeDurationMS, (blTweener::ETweenProgress_Style)0)
        ->TweenFade(0.0f);
}

// 00238dd0 (00238db0 thunk)
blSceneObject* IAPStateNew::GetMainScene() const
{
    return const_cast<blGuardedArray<blSceneObject*, 1>&>(m_scenes)[0];
}

// 00238df0
void IAPStateNew::LoadResources()
{
    for (u32 i = 0; i < 1; i++) {
        m_scenes[i] = blSceneObject::CreateAsBl2D(kResourceNames[i], kZAMF_DefaultMaterial, kZAMF_TemporaryAtlas,
            GetHudSceneBatchLoaderForDevice());
    }
}

// 00238e70
void IAPStateNew::RegisterTouchEvents() {}

// 00238e78
void IAPStateNew::UnregisterTouchEvents() {}

// 00238e80: the title and price texts of the eight cards, as replacements for the card markers.
void IAPStateNew::InitializeIAPProducts()
{
    blRenderManager* render = blSingleton<blRenderManager>::Instance();
    m_productCount = 0;
    for (u32 i = 0; i < 8; i++) {
        SIAPProduct& product = m_products[i];
        char marker[0x80];
        BlStrPrintf(__FILE__, __LINE__, marker, 0x80, pTitleMarkerFmt, i + 1);
        m_products[i].pTitle = blSceneObject::CreateAsFont(BlHash(marker),
            blSingleton<blStringManager>::Instance()->GetLocalizedString("IAP PRODUCT", 0x81), GetTitleFontForDevice(),
            kZAMF_DefaultFontMaterial, 0x80, (blTextAlign)2, 1, __FILE__, __LINE__);
        render->RegisterBl2DSpriteReplacement(m_scenes[0], BlHash(marker), product.pTitle);
        BlStrPrintf(__FILE__, __LINE__, marker, 0x80, pPriceMarkerFmt, i + 1);
        m_products[i].pPrice = blSceneObject::CreateAsFont(BlHash(marker), "xxx", GetDefaultFontForDevice(),
            kZAMF_DefaultFontMaterial, 0x20, (blTextAlign)2, 1, __FILE__, __LINE__);
        render->RegisterBl2DSpriteReplacement(m_scenes[0], BlHash(marker), product.pPrice);
        m_products[i].shown = 0;
        HideIAPProduct(i);
    }
}

// 002390ac: the store scene in the screen centre, its close and tab buttons, the unavailable, busy and title texts.
void IAPStateNew::InitializeScenes()
{
    blEffectManager* effects = blSingleton<blEffectManager>::Instance();
    blSceneNode* node = IGame::GetGrandParent()->GetNode();
    blVec2 centre = BlRect_GetCenter(BlGraphics_GetScreenRect());
    blSceneObject* scene = m_scenes[0];
    scene->SetRenderDepth((blSceneObject::ERenderDepth_Level)1);
    scene->SetTouchable(1);
    scene->SetPosition(centre);
    scene->FlipY();
    node->AddChild(scene);
    effects->MakeButton(m_scenes[0], BlHash("close_btn_up"), BlHash("close_btn_down"), this, &IAPStateNew::Close, 0,
        nullptr, 0, 0, blEffectManager::kDefaultButtonSound);
    if (PortConfig_RealMoneyStore()) {
        effects->MakeButton(m_scenes[0], kIAPTab_Gold, kIAPTab_Gold_Up, this, &IAPStateNew::SpriteTouchDown,
            kIAPTab_Gold, (void*)(uintptr_t)kIAPTab_Gold, 0, 0, blEffectManager::kDefaultButtonSound);
        effects->MakeButton(m_scenes[0], kIAPTab_Cash, kIAPTab_Cash_Up, this, &IAPStateNew::SpriteTouchDown,
            kIAPTab_Cash, (void*)(uintptr_t)kIAPTab_Cash, 0, 0, blEffectManager::kDefaultButtonSound);
    } else {
        // port: the gold and cash tabs are the real money store
        scene->HideBl2DSprite(kIAPTab_Gold);
        scene->HideBl2DSprite(kIAPTab_Gold_Up);
        scene->HideBl2DSprite(kIAPTab_Cash);
        scene->HideBl2DSprite(kIAPTab_Cash_Up);
    }
    effects->MakeButton(m_scenes[0], kIAPTab_Energy, kIAPTab_Energy_Up, this, &IAPStateNew::SpriteTouchDown,
        kIAPTab_Energy, (void*)(uintptr_t)kIAPTab_Energy, 0, 0, blEffectManager::kDefaultButtonSound);
    m_pUnavailableText = blSceneObject::CreateAsFont(BlHash("unavailable_text"),
        blSingleton<blStringManager>::Instance()->GetLocalizedString(
            "In-game purchases are currently unavailable. If you would like to make purchases, ensure you are "
            "connected to a network and try visiting this screen again.",
            0x204),
        GetDefaultFontForDevice(), kZAMF_DefaultFontMaterial, 0x204, (blTextAlign)2, 0, __FILE__, __LINE__);
    m_pUnavailableText->SetVisible(0);
    m_pUnavailableText->SetPosition(s_zeroVec2);
    m_pUnavailableText->SetWidth(600.0f);
    m_scenes[0]->GetNode()->AddChild(m_pUnavailableText);
    m_pBusyText = blSceneObject::CreateAsFont(BlHash("busy_wait_iap"),
        blSingleton<blStringManager>::Instance()->GetLocalizedString("Refreshing Items...", 0x81),
        GetTitleFontForDevice(), kZAMF_DefaultFontMaterial, 0x80, (blTextAlign)2, 0, __FILE__, __LINE__);
    m_pBusyText->SetVisible(0);
    m_pBusyText->SetPosition(centre);
    m_pBusyText->SetWidth(350.0f);
    node->AddChild(m_pBusyText);
    m_pTitle = blSceneObject::CreateAsFont(BlHash("iap_title"), "", GetDefaultFontForDevice(),
        kZAMF_DefaultFontMaterial, 0x20, (blTextAlign)2, 1, __FILE__, __LINE__);
    blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(scene, BlHash("section_text_marker"),
        m_pTitle);
}

// 0023955c
void IAPStateNew::ShowBusyWait()
{
    blSingleton<blTweener>::Instance()
        ->AddTween(m_scenes[0], kZAMF_LocationFadeDurationMS, (blTweener::ETweenProgress_Style)0)
        ->TweenFade(0.75f);
    m_pBusyText->SetVisible(1);
}

// 002395c0
void IAPStateNew::HideBusyWait()
{
    blSingleton<blTweener>::Instance()
        ->AddTween(m_scenes[0], kZAMF_LocationFadeDurationMS, (blTweener::ETweenProgress_Style)0)
        ->TweenFade(0.0f);
    m_pBusyText->SetVisible(0);
}

// 00239624: starts a product query; returns 1 when the busy wait went up.
int IAPStateNew::RefreshProducts()
{
    for (u32 i = 0; i < 8; i++)
        HideIAPProduct(i);
    blIapManager* iap = blSingleton<blIapManager>::Instance();
    blStringManager* strings = blSingleton<blStringManager>::Instance();
    blErrorCode error = iap->RefreshIAP();
    if (m_refreshing != 0 || m_targetItems == 2 || iap->IsIAPError() == true)
        return 0;
    if (error == 0 || error == 0x17) {
        m_refreshing = 1;
        m_busy = 1;
        ShowBusyWait();
        return 1;
    }
    blSingleton<blPopup>::Instance()->ShowOKPopup(strings->GetLocalizedString("IAP Unavailable", 0x81),
        strings->GetLocalizedString("In app purchases are currently not available, please check your network and "
                                    "system settings if you wish to make purchases",
            0x81));
    m_unavailable = 1;
    return 0;
}

// 00239714: fills the cards with the products of a type, by reward amount (free ones last). the amounts of gold
// and cash include the server bonus; English adds the unit. when the store is unavailable only energy and free
// products are shown.
void IAPStateNew::ShowProducts(u32 rewardType)
{
    u32 energy = BlHash("energy");
    for (u32 i = 0; i < 8; i++)
        HideIAPProduct(i);
    blMutableArray<bloo::blIAPProduct>* list = blSingleton<blIapManager>::Instance()->GetList(rewardType);
    if (energy == rewardType)
        list = blSingleton<blIapManager>::Instance()->GetEnergy();
    u32 count = list->GetNumItems();
    blMutableArray<bloo::blIAPProduct> sorted;
    for (u32 i = 0; i < count; i++)
        sorted.PushBack((*list)[i]);
    blGuardedArray<u32, 8> order;
    for (u32 i = 0; i < count; i++) {
        u32 smallest = 0;
        for (u32 j = 0; j < count; j++) {
            if (sorted[j].rewardAmount == 0)
                sorted[j].rewardAmount = 0xfffffffe;
            if (sorted[j].rewardAmount < sorted[smallest].rewardAmount)
                smallest = j;
        }
        order[i] = smallest;
        sorted[smallest].rewardAmount = 0xffffffff;
    }
    for (u32 i = 0; i < count; i++) {
        bloo::blIAPProduct item = (*list)[order[i]];
        SIAPProduct& product = m_products[i];
        product.product = item;
        char price[0x80];
        L_BlStrCpy(price, product.product.price, 0x80, __FILE__, __LINE__);
        if (BlHash("energy") == rewardType)
            AddRichTextIcon(price, 0x80, kZAMF_FontIcon_Gold, 0);
        if (m_unavailable != 0 && energy != rewardType && product.product.rewardAmount != 0)
            continue;
        if (product.product.rewardAmount == 0) {
            product.pTitle->SetText("", 0x20, __FILE__, __LINE__);
        } else {
            char title[0x80];
            if (BlHash(BlGetDeviceLanguage()) == BlHash("en")) {
                if (BlHash("gold") == rewardType) {
                    u32 amount = (u32)((f32)product.product.rewardAmount * m_hardBonusFactor);
                    BlStrPrintf(__FILE__, __LINE__, title, 0x80, "%u %s", amount + m_hardBonusDifference,
                        blSingleton<blStringManager>::Instance()->GetLocalizedString("Skulls", 0x81));
                } else if (BlHash("energy") == rewardType) {
                    BlStrPrintf(__FILE__, __LINE__, title, 0x80, "%u %s", product.product.rewardAmount,
                        blSingleton<blStringManager>::Instance()->GetLocalizedString("Energy", 0x81));
                } else if (BlHash("cash") == rewardType) {
                    u32 amount = (u32)((f32)product.product.rewardAmount * m_softBonusFactor);
                    BlStrPrintf(__FILE__, __LINE__, title, 0x80, "%u %s", amount + m_softBonusDifference,
                        blSingleton<blStringManager>::Instance()->GetLocalizedString("Cash", 0x81));
                } else {
                    BlStrPrintf(__FILE__, __LINE__, title, 0x80, "%u %s", product.product.rewardAmount,
                        blSingleton<blStringManager>::Instance()->GetLocalizedString("Ponies", 0x81));
                }
            } else if (BlHash("gold") == rewardType) {
                u32 amount = (u32)((f32)product.product.rewardAmount * m_hardBonusFactor);
                BlStrPrintf(__FILE__, __LINE__, title, 0x80, "%u", amount + m_hardBonusDifference);
            } else if (BlHash("energy") == rewardType) {
                BlStrPrintf(__FILE__, __LINE__, title, 0x80, "%u", product.product.rewardAmount);
            } else if (BlHash("cash") == rewardType) {
                u32 amount = (u32)((f32)product.product.rewardAmount * m_softBonusFactor);
                BlStrPrintf(__FILE__, __LINE__, title, 0x80, "%u", amount + m_softBonusDifference);
            } else {
                BlStrPrintf(__FILE__, __LINE__, title, 0x80, "%u", product.product.rewardAmount);
            }
            product.pTitle->SetText(title, 0x20, __FILE__, __LINE__);
        }
        product.pPrice->SetText(price, 0x20, __FILE__, __LINE__);
        ShowIAPProduct(i, 0);
    }
    m_productCount = count;
    for (u32 i = m_productCount; i < 8; i++)
        HideIAPProduct(i);
}

// 00239dc0
void IAPStateNew::ShowGoldItems()
{
    ShowProducts(BlHash("gold"));
}

// 00239de4
void IAPStateNew::ShowCashItems()
{
    ShowProducts(BlHash("cash"));
}

// 00239e08
void IAPStateNew::ShowEnergyItems()
{
    ShowProducts(BlHash("energy"));
}

// 00239e2c: hides a card and drops its button.
void IAPStateNew::HideIAPProduct(u32 index)
{
    blSceneObject* scene = m_scenes[0];
    m_products[index].shown = 0;
    char sprite[0x80];
    BlStrPrintf(__FILE__, __LINE__, sprite, 0x80, pBgMarkerFmt, index + 1);
    blSingleton<blEffectManager>::Instance()->RemoveButton(m_scenes[0], BlHash(sprite));
    scene->HideBl2DSprite(BlHash(sprite));
    BlStrPrintf(__FILE__, __LINE__, sprite, 0x80, pTitleMarkerFmt, index + 1);
    scene->HideBl2DSprite(BlHash(sprite));
    BlStrPrintf(__FILE__, __LINE__, sprite, 0x80, pPriceMarkerFmt, index + 1);
    scene->HideBl2DSprite(BlHash(sprite));
    BlStrPrintf(__FILE__, __LINE__, sprite, 0x80, pGoldFmt, index + 1);
    scene->HideBl2DSprite(BlHash(sprite));
    BlStrPrintf(__FILE__, __LINE__, sprite, 0x80, pCashFmt, index + 1);
    scene->HideBl2DSprite(BlHash(sprite));
    BlStrPrintf(__FILE__, __LINE__, sprite, 0x80, pEnergyFmt, index + 1);
    scene->HideBl2DSprite(BlHash(sprite));
}

// 0023a04c: shows a card as a button (user data = the index) with the current tab's icon.
void IAPStateNew::ShowIAPProduct(u32 index, int iconOnly)
{
    blSceneObject* scene = m_scenes[0];
    m_products[index].shown = 1;
    char sprite[0x80];
    BlStrPrintf(__FILE__, __LINE__, sprite, 0x80, pBgMarkerFmt, index + 1);
    blSingleton<blEffectManager>::Instance()->MakeButton(m_scenes[0], BlHash(sprite), BlHash(sprite), this,
        &IAPStateNew::SelectedIAPProduct, 0, (void*)(uintptr_t)index, 0, 0, blEffectManager::kDefaultButtonSound);
    scene->ShowBl2DSprite(BlHash(sprite), 0);
    if (iconOnly == 0) {
        BlStrPrintf(__FILE__, __LINE__, sprite, 0x80, pTitleMarkerFmt, index + 1);
        scene->ShowBl2DSprite(BlHash(sprite), 0);
        BlStrPrintf(__FILE__, __LINE__, sprite, 0x80, pPriceMarkerFmt, index + 1);
        scene->ShowBl2DSprite(BlHash(sprite), 0);
    }
    if (m_tab == 1)
        BlStrPrintf(__FILE__, __LINE__, sprite, 0x80, pCashFmt, index + 1);
    else if (m_tab == 0)
        BlStrPrintf(__FILE__, __LINE__, sprite, 0x80, pGoldFmt, index + 1);
    else if (m_tab == 2)
        BlStrPrintf(__FILE__, __LINE__, sprite, 0x80, pEnergyFmt, index + 1);
    scene->ShowBl2DSprite(BlHash(sprite), 0);
}

// 0023a2c8
void IAPStateNew::SwitchToTab(u32 tab, int force)
{
    if (!PortConfig_RealMoneyStore())
        tab = 2;
    if (force == 0 && m_tab == tab)
        return;
    m_productCount = 0;
    m_waitTime = 0.0f;
    blSceneObject* scene = m_scenes[0];
    scene->HideBl2DSprite(kIAPTab_Gold_Up);
    scene->HideBl2DSprite(kIAPTab_Cash_Up);
    scene->HideBl2DSprite(kIAPTab_Energy_Up);
    m_tab = tab;
    m_targetItems = 3;
    blEffectManager* effects = blSingleton<blEffectManager>::Instance();
    if (PortConfig_RealMoneyStore()) {
        effects->EnableButton(m_scenes[0], kIAPTab_Gold);
        effects->EnableButton(m_scenes[0], kIAPTab_Cash);
    }
    effects->EnableButton(m_scenes[0], kIAPTab_Energy);
    if (tab == 0) {
        effects->DisableButton(m_scenes[0], kIAPTab_Gold, 1);
        m_pTitle->SetText(blSingleton<blStringManager>::Instance()->GetLocalizedString("Get More Gold", 0x81), 0x80,
            __FILE__, __LINE__);
        scene->ShowBl2DSprite(kIAPTab_Gold_Up, 0);
        ShowGoldItems();
    } else if (tab == 1) {
        effects->DisableButton(m_scenes[0], kIAPTab_Cash, 1);
        m_pTitle->SetText(blSingleton<blStringManager>::Instance()->GetLocalizedString("Get More Cash", 0x81), 0x80,
            __FILE__, __LINE__);
        scene->ShowBl2DSprite(kIAPTab_Cash_Up, 0);
        ShowCashItems();
    } else if (tab == 2) {
        effects->DisableButton(m_scenes[0], kIAPTab_Energy, 1);
        m_pTitle->SetText(blSingleton<blStringManager>::Instance()->GetLocalizedString("Get More Energy", 0x81), 0x80,
            __FILE__, __LINE__);
        scene->ShowBl2DSprite(kIAPTab_Energy_Up, 0);
        ShowEnergyItems();
    } else {
        for (u32 i = 0; i < 8; i++)
            HideIAPProduct(i);
    }
    if (m_unavailable == 0 || m_tab == 2)
        m_pUnavailableText->SetVisible(0);
    else
        m_pUnavailableText->SetVisible(1);
}

// 0023a5c0
void IAPStateNew::SetTargetItems(u32 tab)
{
    m_targetItems = tab;
}

// 0023a5d0: energy is bought with gold through a spend dialog; a free product offers a video or tapjoy; the rest
// starts a store purchase behind the busy wait.
void IAPStateNew::SelectedIAPProduct(blEvent* event)
{
    if (m_purchasing != 0 && m_tryPending != 0)
        return;
    blPopup::PopUpInformation info;
    u32 index = (u32)(uintptr_t)event->m_pUserData;
    if (index >= m_productCount)
        return;
    m_selectedIndex = index;
    m_pSelected = &m_products[index].product;
    blSceneObject* scene = m_scenes[0];
    if (m_tab == 2) {
        LogPlayerStatsEvent("IAP_Selected", "ProductID", kBlFlurryValString, m_pSelected->id, "RewardType",
            kBlFlurryValString, "energy", "RewardAmount", kBlFlurryValInt, &m_pSelected->rewardAmount);
        u32 price = (u32)atoi(m_pSelected->price);
        blSingleton<ZamfDialogs>::Instance()->ShowSpendDialog(0, price,
            blSingleton<blStringManager>::Instance()->GetLocalizedString("Spend %s to purchase energy?", 0x81),
            nullptr, this, &IAPStateNew::PurchaseEnergyCallback, &IAPStateNew::DummyCallback,
            (void*)(uintptr_t)price);
        return;
    }
    if (m_pSelected->rewardAmount != 0) {
        LogPlayerStatsEvent("IAP_Selected", "ProductID", kBlFlurryValString, m_pSelected->id, "RewardType",
            kBlFlurryValString, m_pSelected->rewardType == BlHash("cash") ? " cash" : " gold", "RewardAmount",
            kBlFlurryValInt, &m_pSelected->rewardAmount);
        blSingleton<blTweener>::Instance()
            ->AddTween(scene, kZAMF_LocationFadeDurationMS, (blTweener::ETweenProgress_Style)0)
            ->TweenFade(0.75f);
        m_pBusyText->SetText(blSingleton<blStringManager>::Instance()->GetLocalizedString("Please Wait...", 0x81), 0x80,
            __FILE__, __LINE__);
        m_pBusyText->SetVisible(1);
        m_busy = 1;
        blSingleton<blIapManager>::Instance()->TryPurchase(*m_pSelected, &m_tryPending, &m_trySucceeded);
        m_purchasing = 1;
        m_waitTime = 0.0f;
        return;
    }
    LogPlayerGoalEvent("IAP_Free_Selected", nullptr, kBlFlurryValInt, nullptr);
    if (!blSingleton<ZamfAdColony>::Instance()->IsVideoAvailable(m_pSelected->rewardType)) {
        if (m_pSelected->rewardType == BlHash("cash"))
            ShowTapJoyCash(nullptr);
        else if (m_pSelected->rewardType == BlHash("gold"))
            ShowTapJoyGold(nullptr);
        return;
    }
    L_BlStrCpy(info.option1Text, blSingleton<blStringManager>::Instance()->GetLocalizedString("[Other Offers]", 0x81),
        0x80, __FILE__, __LINE__);
    L_BlStrCpy(info.option2Text, blSingleton<blStringManager>::Instance()->GetLocalizedString("[Video Offer]", 0x81),
        0x80, __FILE__, __LINE__);
    if (m_pSelected->rewardType == BlHash("cash")) {
        L_BlStrCpy(info.title, blSingleton<blStringManager>::Instance()->GetLocalizedString("Get Free Cash", 0x81), 0x80,
            __FILE__, __LINE__);
        L_BlStrCpy(info.text,
            blSingleton<blStringManager>::Instance()->GetLocalizedString(
                "You can get free cash by watching a short video or by completing other free offers.", 0x81),
            0x204, __FILE__, __LINE__);
        blPopup::SetOption1Callback(&info, this, &IAPStateNew::ShowTapJoyCash, nullptr);
        blPopup::SetOption2Callback(&info, blSingleton<ZamfAdColony>::Instance(), &ZamfAdColony::PlayCashVideo,
            nullptr);
    } else {
        if (m_pSelected->rewardType != BlHash("gold"))
            return;
        L_BlStrCpy(info.title, blSingleton<blStringManager>::Instance()->GetLocalizedString("Get Free Skulls", 0x81),
            0x80, __FILE__, __LINE__);
        L_BlStrCpy(info.text,
            blSingleton<blStringManager>::Instance()->GetLocalizedString(
                "You can get free skulls by watching a short video or by completing other free offers.", 0x81),
            0x204, __FILE__, __LINE__);
        blPopup::SetOption1Callback(&info, this, &IAPStateNew::ShowTapJoyGold, nullptr);
        blPopup::SetOption2Callback(&info, blSingleton<ZamfAdColony>::Instance(), &ZamfAdColony::PlayGoldVideo,
            nullptr);
    }
    blSingleton<blPopup>::Instance()->ShowPopup((blPopup::EPopUpType)1, &info);
}

// 0023aca4
void IAPStateNew::ShowTapJoyGold(blEvent* event)
{
    BlTapjoyConnect_ShowOffers(BlGetTapjoyInstance(), 0, 0, kTapjoyCurrencyId_Gold);
    m_tapjoyShown = 1;
}

// 0023ace0
void IAPStateNew::ShowTapJoyCash(blEvent* event)
{
    BlTapjoyConnect_ShowOffers(BlGetTapjoyInstance(), 0, 0, kTapjoyCurrencyId_Cash);
    m_tapjoyShown = 1;
}

// 0023ad1c: a tab press sets the target tab, which Update switches to.
void IAPStateNew::SpriteTouchDown(blEvent* event)
{
    u32 tab = (u32)(uintptr_t)event->m_pUserData;
    if (tab == kIAPTab_Gold)
        m_targetItems = 0;
    else if (tab == kIAPTab_Cash)
        m_targetItems = 1;
    else if (tab == kIAPTab_Energy)
        m_targetItems = 2;
}

// 0023ad7c
void IAPStateNew::SpriteTouchUp(blEvent* event) {}

// 0023ad88: fades out into the state pop and slides the huds back in.
void IAPStateNew::Close(blEvent* event)
{
    blSingleton<blPopup>::Instance()->HidePopup();
    blSceneObject* scene = m_scenes[0];
    blSingleton<EpisodeManager>::Instance()->SetEnteringFullScreenUI(1);
    blSingleton<blTweener>::Instance()
        ->AddTween(scene, kZAMF_LocationFadeDurationMS, (blTweener::ETweenProgress_Style)0)
        ->TweenFade(1.0f)
        ->WithCallback(blStateManager::PopTransitionCallback, nullptr);
    DefaultHud* defaultHud = (DefaultHud*)blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_DefaultHud);
    if (defaultHud != nullptr)
        defaultHud->SlideHudIn();
    TodoHud* todoHud = (TodoHud*)blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_TodoHud);
    if (todoHud != nullptr)
        todoHud->SlideHudIn();
    EventHud* eventHud = (EventHud*)blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_EventHud);
    if (eventHud != nullptr)
        eventHud->SlideIn();
    EnemyHud* enemyHud = (EnemyHud*)blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_EnemyHud);
    if (enemyHud != nullptr)
        enemyHud->SlideHudIn();
    PromoHud* promoHud = (PromoHud*)blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_PromoHud);
    if (promoHud != nullptr)
        promoHud->SlideIn();
}

// 0023aef0: energy for gold (the spend dialog's data is the price).
void IAPStateNew::PurchaseEnergyCallback(blEvent* event)
{
    DPlayer* player = blSingleton<EpisodeManager>::Instance()->GetPlayer();
    u32 price = (u32)(uintptr_t)event->m_pUserData;
    if (player->CanSpend(0, price) == 0) {
        blSingleton<ZamfDialogs>::Instance()->ShowNotEnoughDialog(0, price);
        return;
    }
    LogPlayerGoalEvent("IAP_EnergyPurchased", "ProductID", kBlFlurryValString, m_pSelected->id);
    player->ModifyAttribute(ICharacter::kAttributeEnergy, m_pSelected->rewardAmount, 1);
    player->Spend(0, price);
    blSingleton<EpisodeManager>::Instance()->GetQuestManager()->ChatEventFired(BlHash("energy buy"));
    blSingleton<EpisodeManager>::Instance()->ForceSave();
    blSingleton<EpisodeManager>::Instance()->PurchaseAnim(blSingleton<blEventManager>::Instance()->GetLastTouchPos());
}

// 0023afec
void IAPStateNew::DummyCallback(blEvent* event) {}

// 0023b018 (0023aff8 thunk)
int IAPStateNew::HandleBackKey()
{
    Close(nullptr);
    return 1;
}
