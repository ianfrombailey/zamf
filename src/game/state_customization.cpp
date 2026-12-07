#include "state_customization.h"
#include "Decomp.h"
#include "decorator_player.h"
#include "bl_sessionm.h"
#include "zamf_dialogs.h"
#include "achievement_manager.h"
#include "default_hud.h"
#include "enemy_hud.h"
#include "episode_manager.h"
#include "event_hud.h"
#include "global.h"
#include "promo_hud.h"
#include "state_inventory.h"
#include "state_mainmenu.h"
#include "state_player_stats.h"
#include "bl_2dscene.h"
#include "bloo/bl_eventmanager.h"
#include "todo_hud.h"
#include "zamf_utilities.h"
#include "zombie_game.h"
#include "bl_commandbuffer.h"
#include "bl_func.h"
#include "bl_graphics.h"
#include "bloo/bl_networkmanager.h"
#include "bl_web.h"
#include "bl_colour.h"
#include "bloo/bl_carousel.h"
#include "bloo/bl_effectmanager.h"
#include "bloo/bl_hudmanager.h"
#include "bloo/bl_objectmanager.h"
#include "bloo/bl_popup.h"
#include "bloo/bl_rendermanager.h"
#include "bloo/bl_scenenode.h"
#include "bloo/bl_sceneobject.h"
#include "bloo/bl_sceneobjectmanager.h"
#include "bloo/bl_stringmanager.h"
#include "bloo/bl_timer.h"
#include "bloo/bl_tweener.h"

// the class statics, set up by this object's static init (002241bc, _INIT_48 00224db0), after the header statics.
u32 CustomizationState::kConfirmButtonColour_Buy = BlColour_FromHexString("38C4B2");
u32 CustomizationState::kCharacter_Marker = BlHash("idle_character_marker");
u32 CustomizationState::kItemBox_Marker = BlHash("inventory_box_marker");
u32 CustomizationState::kColourBox_Marker = BlHash("carousel_crop_box");
u32 CustomizationState::kSkinColourBox_Marker = BlHash("skin_colour_carousel_marker");
u32 CustomizationState::kHairColourBox_Marker = BlHash("hair_colour_carousel_marker");
u32 CustomizationState::kEyeColourBox_Marker = BlHash("eye_colour_carousel_marker");
u32 CustomizationState::kTabName_Shirts = BlHash("tab_shirts");
u32 CustomizationState::kTabName_Shirts_Up = BlHash("tab_shirts_up");
u32 CustomizationState::kTabName_Pants = BlHash("tab_pants");
u32 CustomizationState::kTabName_Pants_Up = BlHash("tab_pants_up");
u32 CustomizationState::kTabName_Shoes = BlHash("tab_shoes");
u32 CustomizationState::kTabName_Shoes_Up = BlHash("tab_shoes_up");
u32 CustomizationState::kTabName_Hair = BlHash("tab_hair");
u32 CustomizationState::kTabName_Hair_Up = BlHash("tab_hair_up");
u32 CustomizationState::kTabName_Face = BlHash("tab_face");
u32 CustomizationState::kTabName_Face_Up = BlHash("tab_face_up");
u32 CustomizationState::kTabNotification_Shirts = BlHash("shirts_notice_yellow");
u32 CustomizationState::kTabNotification_Pants = BlHash("pants_notice_yellow");
u32 CustomizationState::kTabNotification_Shoes = BlHash("shoes_notice_yellow");
u32 CustomizationState::kTabNotification_Hair = BlHash("hair_notice_yellow");
u32 CustomizationState::kTabNotification_Face = BlHash("face_notice_yellow");
u32 CustomizationState::kColour_Customization = BlColour_FromHexString("D95181");
static u32 s_skinColourButton = BlHash("skin_colour_btn");             // 0040f7bc
static u32 s_skinColourCircle = BlHash("skin_colour_circle");          // 0040f7c0
static u32 s_skinColourButtonDown = BlHash("skin_colour_btn_down");    // 0040f7c4
static u32 s_skinColourCircleDown = BlHash("skin_colour_circle_down"); // 0040f7c8
static u32 s_skinIconDown = BlHash("skin_icon_down");                  // 0040f7cc
static u32 s_eyeColourButton = BlHash("eye_colour_btn");               // 0040f7d0
static u32 s_eyeColourCircle = BlHash("eye_colour_circle");            // 0040f7d4
static u32 s_eyeColourButtonDown = BlHash("eye_colour_btn_down");      // 0040f7d8
static u32 s_eyeColourCircleDown = BlHash("eye_colour_circle_down");   // 0040f7dc
static u32 s_eyeIconDown = BlHash("eye_icon_down");                    // 0040f7e0
static u32 s_hairColourButton = BlHash("hair_colour_btn");             // 0040f7e4
static u32 s_hairColourCircle = BlHash("hair_colour_circle");          // 0040f7e8
static u32 s_hairColourButtonDown = BlHash("hair_colour_btn_down");    // 0040f7ec
static u32 s_hairColourCircleDown = BlHash("hair_colour_circle_down"); // 0040f7f0
static u32 s_hairIconDown = BlHash("hair_icon_down");                  // 0040f7f4
u32 CustomizationState::AnimStateHash[16] = {
    BlHash("ambient"),
    BlHash("eye colours outro"),
    BlHash("eye colours intro"),
    BlHash("eye colours ambient"),
    BlHash("skin colours outro"),
    BlHash("skin colours intro"),
    BlHash("skin colours ambient"),
    BlHash("hair colours outro"),
    BlHash("hair colours intro"),
    BlHash("hair colours ambient"),
    BlHash("skin/eye colour btn outro"),
    BlHash("skin/eye colour btn intro"),
    BlHash("skin/eye colour btn ambient"),
    BlHash("hair colour btn outro"),
    BlHash("hair colour btn intro"),
    BlHash("hair colour btn ambient"),
};
const char* CustomizationState::kResourceNames[4] = {"cosmetic_menu.bl2d", "colour_circle.bl2d",
    "new_item_card.bl2d", "buy_sell_btn.bl2d"};
const char* CustomizationState::kColourModulation_Hair = "ebebeb";
const char* CustomizationState::kColourModulation_Skin = "f5c2ae";
const char* CustomizationState::kColourModulation_Eyes = "a3a3a3";

// 002151a0 (00215148 base object)
CustomizationState::CustomizationState()
{
    m_unknown664C = 0;
    BlMemZero(&m_cards, sizeof(m_cards));
}

// 0021523c (00215208 base object)
CustomizationState::~CustomizationState() {}

// 00215278
void CustomizationState::RegisterTouchEvents()
{
    blSceneObject* scene = m_scenes[0];
    IGame::GetGrandParent()->AddEventCallback(0x65, this, &CustomizationState::TouchUp, nullptr);
    scene->AddEventCallback(500, this, &CustomizationState::TouchSpriteDown, nullptr);
    scene->AddEventCallback(0x1f5, this, &CustomizationState::TouchSpriteUp, nullptr);
    m_pItems->AddEventCallback(900, this, &CustomizationState::CarouselItemSelected, nullptr);
    m_pEyeColours->AddEventCallback(900, this, &CustomizationState::CarouselColourSelected, nullptr);
    m_pSkinColours->AddEventCallback(900, this, &CustomizationState::CarouselColourSelected, nullptr);
    m_pHairColours->AddEventCallback(900, this, &CustomizationState::CarouselColourSelected, nullptr);
}

// 0021540c
void CustomizationState::LoadResources()
{
    blSingleton<blRenderManager>::Instance()->ClearTextureAtlas(kZAMF_TemporaryAtlas, 1);
    for (u32 i = 0; i < 4; i++) {
        m_scenes[i] = blSceneObject::CreateAsBl2D(kResourceNames[i], kZAMF_DefaultMaterial, kZAMF_TemporaryAtlas,
            GetHudSceneBatchLoaderForDevice());
        m_scenes[i]->SetAnimState((blSceneObject::EBl2DAnim_State)2, (u32)-1, 0);
    }
    m_scenes[3]->SetPersistent(1);
}

// 00216c34
void CustomizationState::OnOpenIAPCash(blEvent* event)
{
    DefaultHud* hud = (DefaultHud*)blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_DefaultHud);
    blEvent open;
    open.m_pUserData = (void*)1;
    hud->OpenStore(&open);
}

// 00216c80
void CustomizationState::OnOpenIAPGold(blEvent* event)
{
    DefaultHud* hud = (DefaultHud*)blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_DefaultHud);
    blEvent open;
    open.m_pUserData = nullptr;
    hud->OpenStore(&open);
}

// 0021736c (00217350 thunk)
void CustomizationState::Resume() {}

// 00217390 (00217374 thunk)
void CustomizationState::Pause() {}

// 002173bc (00217398 thunk)
void CustomizationState::Update(IGame* game) {}

// 002173e8 (002173c8 thunk)
blSceneObject* CustomizationState::GetMainScene() const
{
    return const_cast<blGuardedArray<blSceneObject*, 4>&>(m_scenes)[0];
}

// 00217604: a release ends the colour buttons' down look; a finished intro moves on to that menu's ambient.
void CustomizationState::TouchUp(blEvent* event)
{
    blSceneObject* scene = m_scenes[0];
    scene->ShowBl2DSprite(s_hairColourButton, 0);
    scene->HideBl2DSprite(s_hairColourButtonDown);
    scene->ShowBl2DSprite(s_hairColourCircle, 0);
    scene->HideBl2DSprite(s_hairColourCircleDown);
    scene->ShowBl2DSprite(s_skinColourButton, 0);
    scene->HideBl2DSprite(s_skinColourButtonDown);
    scene->ShowBl2DSprite(s_skinColourCircle, 0);
    scene->HideBl2DSprite(s_skinColourCircleDown);
    scene->ShowBl2DSprite(s_eyeColourButton, 0);
    scene->HideBl2DSprite(s_eyeColourButtonDown);
    scene->ShowBl2DSprite(s_eyeColourCircle, 0);
    scene->HideBl2DSprite(s_eyeColourCircleDown);
    if (m_targetAnimState != m_animState || (m_animState != 9 && m_animState != 6 && m_animState != 3))
        return;
    if (m_touchedColour != 0) {
        m_touchedColour = 0;
        return;
    }
    if (m_animState == 9) {
        m_targetAnimState = 0xf;
        m_pHairColours->DisableCarousel(0);
    }
    if (m_animState == 6) {
        m_targetAnimState = 0xc;
        m_pSkinColours->DisableCarousel(0);
    }
    if (m_animState == 3) {
        m_targetAnimState = 0xc;
        m_pEyeColours->DisableCarousel(0);
    }
    scene->ClearAnimationQueue();
    m_pItems->EnableCarousel();
    HandleAnimTransitions(nullptr);
}

// 0021780c
void CustomizationState::TouchDown(blEvent* event) {}

// 00218c48
void CustomizationState::UpdateCurrentAnim(blEvent* event)
{
    for (u32 i = 0; i < 16; i++) {
        if (static_cast<blAnimationEvent*>(event)->m_animation == AnimStateHash[i])
            m_animState = i;
    }
}

// 00218c9c: drops the carousel cards and their sprite replacements.
void CustomizationState::CleanUpCurrentOptions()
{
    u32 count = m_pItems->GetNumItems();
    blSceneNode* item = m_pItems->GetContainer()->GetNode()->GetFirstChild();
    if (m_pSelectedCard != nullptr)
        blSingleton<blRenderManager>::Instance()->UnregisterBl2DSpriteReplacement(m_pSelectedCard->GetUniqueID(),
            m_scenes[3]->GetUniqueID());
    for (u32 i = 0; i < count; i++) {
        for (blSceneNode* child = item->GetFirstChild(); child != nullptr; child = child->GetNextSibling()) {
            child->GetObject()->RemoveEventCallback(0x65, this, &CustomizationState::ItemSelected);
            blSingleton<blRenderManager>::Instance()->CleanUpBl2DSpriteReplacement(child->GetObject()->GetUniqueID());
        }
        item = item->GetNextSibling();
    }
    for (u32 i = 0; i < m_cards.count; i++)
        Factory::DestroyCard(&m_cards.cards[i]);
    m_cards.count = 0;
    m_pItems->Clear(1);
}

// 00218e2c: lists the tab's customizations (purchased and level ones shown unless on the first run) and selects one.
void CustomizationState::DisplayCarouselOptions(u32 tab, u32 selected)
{
    CustomizationManager* customizations = blSingleton<CustomizationManager>::Instance();
    CharacterBase* player = blSingleton<EpisodeManager>::Instance()->GetPlayer()->As<CharacterBase>(nullptr);
    customizations->ResetCustomizationList();
    m_cards.count = 0;
    m_pairCount = 0;
    u32 filter = 0x83;
    if (GetApp()->HasEnteredGameplay() || blSingleton<EpisodeManager>::Instance()->GetIsFirstTimeLaunch(1))
        filter = 0x80;
    u32 slot = 0;
    switch (tab) {
    case 0:
        slot = 4;
        break;
    case 1:
        slot = 6;
        break;
    case 2:
        m_pList = customizations->AppendToCustomizationList(player, 5, filter);
        slot = 7;
        break;
    case 3:
        slot = 1;
        break;
    case 4:
        m_pList = customizations->AppendToCustomizationList(player, 0, filter);
        m_pList = customizations->AppendToCustomizationList(player, 2, filter);
        slot = 3;
        break;
    }
    m_pList = customizations->AppendToCustomizationList(player, slot, filter);
    AddItemsToCarousel();
    m_pItems->SetSelectedItemIndex(selected);
}

// 0021ba9c
void CustomizationState::DummyCallback(blEvent* event) {}

// 0021bac8 (0021baa8 thunk)
int CustomizationState::HandleBackKey()
{
    Close(0);
    return 1;
}

// one carousel's effects (the four carousels repeat these inline; the item one ends with 7 on, the colour ones
// with 6 off).
static void L_SetCarouselEffects(blCarousel* carousel, int last, int lastOn)
{
    carousel->MakeVertical(1);
    carousel->SetEffect((blCarousel::ESpecialEffect)5, 1);
    carousel->SetEffect((blCarousel::ESpecialEffect)3, 0);
    carousel->SetEffect((blCarousel::ESpecialEffect)0, 0);
    carousel->SetEffect((blCarousel::ESpecialEffect)4, 0);
    carousel->SetEffect((blCarousel::ESpecialEffect)2, 0);
    carousel->SetEffect((blCarousel::ESpecialEffect)1, 0);
    carousel->SetEffect((blCarousel::ESpecialEffect)last, lastOn);
}

// 00215508 (002154ec thunk): builds the wardrobe: the player on the menu, the item and colour carousels, the buttons,
// the colour buttons in the player's colours, then the first tab.
void CustomizationState::Init()
{
    LoadResources();
    blRenderManager* render = blSingleton<blRenderManager>::Instance();
    m_pList = nullptr;
    blVec2 anchor;
    BlGetAnchorPointInRect(BlGraphics_GetScreenRect(), (bl2DAnchor)4, anchor);
    CharacterBase* player = blSingleton<EpisodeManager>::Instance()->GetPlayer()->As<CharacterBase>(nullptr);
    blSceneObject* playerScene = player->GetSceneObject();
    playerScene->AddConstraint(m_scenes[0]->GetUniqueID(), 1);
    playerScene->SetSubFade(0.0f);
    m_playerFlipped = player->GetSceneObject()->IsFlippedX() == 0;
    player->SetFacing(1);
    player->GetSceneObject()->ClearAnimationQueue();
    for (u32 i = 0; i < 5; i++)
        m_unknown6638[i] = 0;
    if (!playerScene->IsFlippedX())
        playerScene->FlipX();
    blSceneNode* node = IGame::GetGrandParent()->GetNode();
    blSceneObject* scene = m_scenes[0];
    scene->SetTouchable(1);
    scene->SetRenderDepth((blSceneObject::ERenderDepth_Level)1);
    scene->SetPosition(anchor);
    scene->FlipY();
    scene->SetFade(1.0f);
    node->AddChild(scene);
    blSceneObject* itemBox = blSingleton<blSceneObjectManager>::Instance()->CreateSceneObject(kItemBox_Marker);
    itemBox->SetTouchable(1);
    blRect bounds = scene->GetSpriteBounds(kItemBox_Marker, kZAMF_TemporaryAtlas);
    m_pItems = new blCarousel(itemBox, BlRect_GetDimensions(bounds));
    L_SetCarouselEffects(m_pItems, 7, 1);
    blSceneObject* hairBox = blSingleton<blSceneObjectManager>::Instance()->CreateSceneObject(kHairColourBox_Marker);
    hairBox->SetTouchable(1);
    scene->SetAnimState(blSceneObject::kBl2DAnimState0, BlHash("hair colours ambient"), 1);
    bounds = scene->GetSpriteBounds(kColourBox_Marker, kZAMF_TemporaryAtlas);
    m_pHairColours = new blCarousel(hairBox, BlRect_GetDimensions(bounds));
    L_SetCarouselEffects(m_pHairColours, 6, 0);
    m_pHairColours->DisableCarousel(0);
    blSceneObject* skinBox = blSingleton<blSceneObjectManager>::Instance()->CreateSceneObject(kSkinColourBox_Marker);
    skinBox->SetTouchable(1);
    scene->SetAnimState(blSceneObject::kBl2DAnimState0, BlHash("skin colours ambient"), 1);
    bounds = scene->GetSpriteBounds(kColourBox_Marker, kZAMF_TemporaryAtlas);
    m_pSkinColours = new blCarousel(skinBox, BlRect_GetDimensions(bounds));
    L_SetCarouselEffects(m_pSkinColours, 6, 0);
    m_pSkinColours->DisableCarousel(0);
    blSceneObject* eyeBox = blSingleton<blSceneObjectManager>::Instance()->CreateSceneObject(kEyeColourBox_Marker);
    eyeBox->SetTouchable(1);
    scene->SetAnimState(blSceneObject::kBl2DAnimState0, BlHash("eye colours ambient"), 0);
    bounds = scene->GetSpriteBounds(kColourBox_Marker, kZAMF_TemporaryAtlas);
    m_pEyeColours = new blCarousel(eyeBox, BlRect_GetDimensions(bounds));
    L_SetCarouselEffects(m_pEyeColours, 6, 0);
    m_pEyeColours->DisableCarousel(0);
    AddColoursToCarousel(1, m_pHairColours);
    AddColoursToCarousel(2, m_pEyeColours);
    AddColoursToCarousel(0, m_pSkinColours);
    m_selectedColour = (u32)-1;
    m_selectedItem = (u32)-1;
    m_pairCount = 0;
    m_confirming = 0;
    render->RegisterBl2DSpriteReplacement(scene, kCharacter_Marker, playerScene);
    render->RegisterBl2DSpriteReplacement(scene, BlHash("inventory_middle_marker"), itemBox);
    render->RegisterBl2DSpriteReplacement(scene, kHairColourBox_Marker, hairBox);
    render->RegisterBl2DSpriteReplacement(scene, kSkinColourBox_Marker, skinBox);
    render->RegisterBl2DSpriteReplacement(scene, kEyeColourBox_Marker, eyeBox);
    scene->HideBl2DSprite(kItemBox_Marker);
    scene->HideBl2DSprite(kColourBox_Marker);
    blEffectManager* effects = blSingleton<blEffectManager>::Instance();
    effects->MakeButton(scene, BlHash("inventory_btn"), BlHash("inventory_btn_down"), this,
        &CustomizationState::InventoryButton, 0, nullptr, 0, 0, blEffectManager::kDefaultButtonSound);
    effects->MakeButton(scene, BlHash("stats_btn"), BlHash("stats_btn_down"), this, &CustomizationState::StatsButton, 0,
        nullptr, 0, 0, blEffectManager::kDefaultButtonSound);
    effects->MakeButton(scene, BlHash("close_btn_up"), BlHash("close_btn_down"), this, &CustomizationState::CloseEvent,
        0, nullptr, 0, 0, blEffectManager::kDefaultButtonSound);
    effects->MakeButton(scene, kTabName_Face, kTabName_Face_Up, this, &CustomizationState::TouchTab, kTabName_Face,
        (void*)(uintptr_t)kTabName_Face, 0, 0, blEffectManager::kDefaultButtonSound);
    effects->MakeButton(scene, kTabName_Hair, kTabName_Hair_Up, this, &CustomizationState::TouchTab, kTabName_Hair,
        (void*)(uintptr_t)kTabName_Hair, 0, 0, blEffectManager::kDefaultButtonSound);
    effects->MakeButton(scene, kTabName_Pants, kTabName_Pants_Up, this, &CustomizationState::TouchTab, kTabName_Pants,
        (void*)(uintptr_t)kTabName_Pants, 0, 0, blEffectManager::kDefaultButtonSound);
    effects->MakeButton(scene, kTabName_Shirts, kTabName_Shirts_Up, this, &CustomizationState::TouchTab, kTabName_Shirts,
        (void*)(uintptr_t)kTabName_Shirts, 0, 0, blEffectManager::kDefaultButtonSound);
    effects->MakeButton(scene, kTabName_Shoes, kTabName_Shoes_Up, this, &CustomizationState::TouchTab, kTabName_Shoes,
        (void*)(uintptr_t)kTabName_Shoes, 0, 0, blEffectManager::kDefaultButtonSound);
    m_pTitle = blSceneObject::CreateAsFont(BlHash("title_customization"),
        blSingleton<blStringManager>::Instance()->GetLocalizedString("Shirts", 0x81), GetDefaultFontForDevice(),
        kZAMF_DefaultFontMaterial, 0x20, (blTextAlign)2, 1, __FILE__, __LINE__);
    blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(scene, BlHash("section_text_marker"), m_pTitle);
    blSingleton<blEffectManager>::Instance()->MakeButton(scene, BlHash("back_btn"), BlHash("back_btn_down"), this,
        &CustomizationState::CloseEvent, 0, nullptr, 0, 0, blEffectManager::kDefaultButtonSound);
    if (GetApp()->HasEnteredGameplay()) {
        scene->HideBl2DSprite(BlHash("play_text"));
        scene->HideBl2DSprite(BlHash("play_btn"));
        scene->HideBl2DSprite(BlHash("play_btn_down"));
    } else {
        scene->HideBl2DSprite(BlHash("customize_btn_inactive"));
        blSingleton<blEffectManager>::Instance()->MakeButton(scene, BlHash("play_btn"), BlHash("play_btn_down"), this,
            &CustomizationState::CloseEvent, 0, (void*)1, 0, 0, blEffectManager::kDefaultButtonSound);
    }
    if (blSingleton<EpisodeManager>::Instance()->GetCurrentScene() == nullptr) {
        blSingleton<blEffectManager>::Instance()->DisableButton(scene, BlHash("inventory_btn"), 1);
        blSingleton<blEffectManager>::Instance()->DisableButton(scene, BlHash("stats_btn"), 1);
    }
    blSingleton<blEffectManager>::Instance()->DisableButton(scene, BlHash("back_btn"), 1);
    u32 hair = player->GetHairColour();
    u32 skin = player->GetSkinColour();
    u32 eyes = player->GetEyeColour();
    m_scenes[0]->ColourBl2DSprite(s_hairColourCircle,
        BlColour_Modulate(hair, BlColour_FromHexString(kColourModulation_Hair)));
    m_scenes[0]->ColourBl2DSprite(s_hairColourCircleDown,
        BlColour_Modulate(hair, BlColour_FromHexString(kColourModulation_Hair)));
    m_scenes[0]->ColourBl2DSprite(s_skinColourCircle,
        BlColour_Modulate(skin, BlColour_FromHexString(kColourModulation_Skin)));
    m_scenes[0]->ColourBl2DSprite(s_skinColourCircleDown,
        BlColour_Modulate(skin, BlColour_FromHexString(kColourModulation_Skin)));
    m_scenes[0]->ColourBl2DSprite(s_eyeColourCircle,
        BlColour_Modulate(eyes, BlColour_FromHexString(kColourModulation_Eyes)));
    m_scenes[0]->ColourBl2DSprite(s_eyeColourCircleDown,
        BlColour_Modulate(eyes, BlColour_FromHexString(kColourModulation_Eyes)));
    RegisterTouchEvents();
    for (u32 i = 0; i < 5; i++)
        m_newCounts[i] = 0;
    ComputeNewItems();
    m_tab = 5;
    m_unknown424 = 5;
    m_animState = 0;
    m_targetAnimState = 0;
    scene->SetAnimState(blSceneObject::kBl2DAnimState1, AnimStateHash[0], 1);
    SwitchToTab(0, 0);
    m_pSelectedCard = nullptr;
    m_pPreviousCard = nullptr;
    if (GetApp()->HasEnteredGameplay() && blSingleton<EpisodeManager>::Instance()->GetCurrentScene() != nullptr) {
        DefaultHud* hud = (DefaultHud*)blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_DefaultHud);
        if (hud != nullptr)
            hud->SlideTopIn();
    } else if (!GetApp()->HasEnteredGameplay() && blSingleton<EpisodeManager>::Instance()->GetIsFirstTimeLaunch(1)) {
        DefaultHud* hud = (DefaultHud*)blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_DefaultHud);
        if (hud != nullptr) {
            hud->Refresh();
            hud->SlideTopIn();
            hud->Disable(3, 0);
            hud->Disable(2, 0);
            hud->Disable(0, 0);
            hud->Disable(1, 0);
        }
    }
    blSingleton<blTweener>::Instance()
        ->AddTween(scene, kZAMF_LocationFadeDurationMS, (blTweener::ETweenProgress_Style)0)
        ->TweenFade(0.0f);
    if (blSingleton<blTimer>::Instance()->HasPersistentDelay(BlHash("wardrobe_motd")) == 0) {
        OnShowMOTD(nullptr);
    } else {
        u32 delay = BlWeb_RemoteConstUIntVal(blSingleton<blNetworkManager>::Instance()->GetWebInterface(),
            BlHash("wardrobe_motd_delay"), 86400);
        blSingleton<blTimer>::Instance()->AddPersistentDelay(BlHash("wardrobe_motd"), delay, this,
            &CustomizationState::OnShowMOTD, 0);
        blSingleton<blTimer>::Instance()->RemoveDelay(this, &CustomizationState::OnShowMOTD,
            (void*)(uintptr_t)BlHash("wardrobe_motd"));
    }
    BlMemZero(&m_original, 0x74);
    BlMemCpy(&m_original, &player->m_pData->customization, 0x74);
    scene->HideBl2DSprite(BlHash("catch_phrase_bubble"));
    scene->HideBl2DSprite(BlHash("catch_phrase_bubble_down"));
}

// 002167c0: the server's wardrobe message ("0" for none), as a store popup (dialog 1) or an OK popup, again after
// the server's delay (the delay is removed right after it is added; faithful).
void CustomizationState::OnShowMOTD(blEvent* event)
{
    const char* message =
        BlWeb_RemoteConstStringVal(blSingleton<blNetworkManager>::Instance()->GetWebInterface(), BlHash("wardrobe_motd"), "0");
    const char* title = BlWeb_RemoteConstStringVal(blSingleton<blNetworkManager>::Instance()->GetWebInterface(),
        BlHash("wardrobe_motd_title"), "Message of the Day");
    if (BlHash(message) == BlHash("0"))
        return;
    u32 dialog = BlWeb_RemoteConstUIntVal(blSingleton<blNetworkManager>::Instance()->GetWebInterface(),
        BlHash("wardrobe_motd_dialog"), 0);
    u32 delay = BlWeb_RemoteConstUIntVal(blSingleton<blNetworkManager>::Instance()->GetWebInterface(),
        BlHash("wardrobe_motd_delay"), 86400);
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
        blPopup::SetOption1Callback(&info, this, &CustomizationState::OnOpenIAPCash, nullptr);
        blPopup::SetOption2Callback(&info, this, &CustomizationState::OnOpenIAPGold, nullptr);
        blSingleton<blPopup>::Instance()->ShowPopup((blPopup::EPopUpType)3, &info);
    } else {
        blSingleton<blPopup>::Instance()->ShowOKPopup(
            blSingleton<blStringManager>::Instance()->GetLocalizedString(title, 0x80),
            blSingleton<blStringManager>::Instance()->GetLocalizedString(message, 0x204));
    }
    blSingleton<blTimer>::Instance()->AddPersistentDelay(BlHash("wardrobe_motd"), delay, this,
        &CustomizationState::OnShowMOTD, 0);
    blSingleton<blTimer>::Instance()->RemoveDelay(this, &CustomizationState::OnShowMOTD,
        (void*)(uintptr_t)BlHash("wardrobe_motd"));
}

// 00216ce8 (00216ccc thunk): reverts unbought changes, gives the player back, and tears the menu down.
void CustomizationState::Cleanup()
{
    CheckCustomization();
    BlMemZero(&m_original, 0x74);
    blSceneObject* scene = m_scenes[0];
    blRenderManager* render = blSingleton<blRenderManager>::Instance();
    CharacterBase* player = blSingleton<EpisodeManager>::Instance()->GetPlayer()->As<CharacterBase>(nullptr);
    blSceneObject* playerScene = player->GetSceneObject();
    if (m_playerFlipped != 0)
        player->SetFacing(0);
    blSingleton<EpisodeManager>::Instance()->GetPlayer()->RecalculateBonuses();
    m_pItems->DisableCarousel(0);
    m_pHairColours->DisableCarousel(0);
    m_pSkinColours->DisableCarousel(0);
    m_pEyeColours->DisableCarousel(0);
    render->UnregisterBl2DSpriteReplacement(scene->GetUniqueID(), playerScene->GetUniqueID());
    render->UnregisterBl2DSpriteReplacement(scene->GetUniqueID(), m_pItems->GetContainer()->GetUniqueID());
    render->UnregisterBl2DSpriteReplacement(scene->GetUniqueID(), m_pHairColours->GetContainer()->GetUniqueID());
    render->UnregisterBl2DSpriteReplacement(scene->GetUniqueID(), m_pSkinColours->GetContainer()->GetUniqueID());
    render->UnregisterBl2DSpriteReplacement(scene->GetUniqueID(), m_pEyeColours->GetContainer()->GetUniqueID());
    blSingleton<blEffectManager>::Instance()->RemoveButton(scene, BlHash("inventory_btn"));
    blSingleton<blEffectManager>::Instance()->RemoveButton(scene, BlHash("stats_btn"));
    blSingleton<blEffectManager>::Instance()->RemoveButton(scene, BlHash("close_btn"));
    blSingleton<blEffectManager>::Instance()->RemoveButton(scene, BlHash("play_btn"));
    blSingleton<blEffectManager>::Instance()->RemoveButton(scene, BlHash("back_btn"));
    blSingleton<blEffectManager>::Instance()->RemoveButton(scene, kTabName_Face);
    blSingleton<blEffectManager>::Instance()->RemoveButton(scene, kTabName_Hair);
    blSingleton<blEffectManager>::Instance()->RemoveButton(scene, kTabName_Pants);
    blSingleton<blEffectManager>::Instance()->RemoveButton(scene, kTabName_Shirts);
    blSingleton<blEffectManager>::Instance()->RemoveButton(scene, kTabName_Shoes);
    blSingleton<blEffectManager>::Instance()->RemoveButton(scene, BlHash("skin_colour_btn"));
    blSingleton<blEffectManager>::Instance()->RemoveButton(scene, BlHash("hair_colour_btn"));
    blSingleton<blEffectManager>::Instance()->RemoveButton(scene, BlHash("eye_colour_btn"));
    IGame::GetGrandParent()->RemoveEventCallback(0x65, this, &CustomizationState::TouchUp);
    scene->RemoveEventCallback(500, this, &CustomizationState::TouchSpriteDown);
    scene->RemoveEventCallback(0x1f5, this, &CustomizationState::TouchSpriteUp);
    m_pItems->RemoveEventCallback(900, this, &CustomizationState::CarouselItemSelected);
    m_pEyeColours->RemoveEventCallback(900, this, &CustomizationState::CarouselColourSelected);
    m_pHairColours->RemoveEventCallback(900, this, &CustomizationState::CarouselColourSelected);
    m_pSkinColours->RemoveEventCallback(900, this, &CustomizationState::CarouselColourSelected);
    CleanUpCurrentOptions();
    m_pEyeColours->Clear(1);
    m_pHairColours->Clear(1);
    m_pSkinColours->Clear(1);
    if (m_pItems != nullptr) {
        delete m_pItems;
        m_pItems = nullptr;
    }
    if (m_pEyeColours != nullptr) {
        delete m_pEyeColours;
        m_pEyeColours = nullptr;
    }
    if (m_pHairColours != nullptr) {
        delete m_pHairColours;
        m_pHairColours = nullptr;
    }
    if (m_pSkinColours != nullptr) {
        delete m_pSkinColours;
        m_pSkinColours = nullptr;
    }
    m_scenes[3]->SetPersistent(0);
    for (u32 i = 0; i < 4; i++) {
        if (m_scenes[i] != nullptr) {
            blSingleton<blObjectManager>::Instance()->PrepareToDelete(m_scenes[i]);
            m_scenes[i] = nullptr;
        }
    }
    if (m_unknown664C != 0)
        playerScene->FlipY();
    blSingleton<blRenderManager>::Instance()->ClearTextureAtlas(kZAMF_TemporaryAtlas, 1);
}

// 0021740c: the close/back/play buttons: fade the menu out and pop back, bringing the huds back (or, on the first
// run, keeping them out of the way).
void CustomizationState::CloseEvent(blEvent* event)
{
    blSingleton<blPopup>::Instance()->HidePopup();
    blSingleton<EpisodeManager>::Instance()->SetEnteringFullScreenUI(1);
    blSingleton<blTweener>::Instance()
        ->AddTween(m_scenes[0], 250, (blTweener::ETweenProgress_Style)0)
        ->TweenFade(1.0f)
        ->WithCallback(&blStateManager::PopTransitionCallback, nullptr);
    if (GetApp()->HasEnteredGameplay()) {
        DefaultHud* defaultHud = (DefaultHud*)blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_DefaultHud);
        if (defaultHud != nullptr)
            defaultHud->SlideHudIn();
        TodoHud* todoHud = (TodoHud*)blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_TodoHud);
        if (todoHud != nullptr)
            todoHud->SlideHudIn();
        EnemyHud* enemyHud = (EnemyHud*)blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_EnemyHud);
        if (enemyHud != nullptr)
            enemyHud->SlideHudIn();
        EventHud* eventHud = (EventHud*)blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_EventHud);
        if (eventHud != nullptr)
            eventHud->SlideIn();
        PromoHud* promoHud = (PromoHud*)blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_PromoHud);
        if (promoHud != nullptr)
            promoHud->SlideIn();
    } else if (blSingleton<EpisodeManager>::Instance()->GetIsFirstTimeLaunch(1)) {
        DefaultHud* defaultHud = (DefaultHud*)blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_DefaultHud);
        if (defaultHud != nullptr) {
            defaultHud->SlideHudOut(0);
            defaultHud->Enable(1);
        }
        EnemyHud* enemyHud = (EnemyHud*)blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_EnemyHud);
        if (enemyHud != nullptr)
            enemyHud->SlideHudOut();
    }
}

// 00217818: shows the tab (or redraws it when forced): resets the tab buttons and colour buttons, sets the title and
// the menu animation, then refills the carousel at the tab's remembered position.
void CustomizationState::SwitchToTab(u32 tab, int force)
{
    if (force == 0 && m_tab == tab)
        return;
    blSceneObject* scene = m_scenes[0];
    scene->ShowBl2DSprite(kTabName_Shirts, 0);
    scene->ShowBl2DSprite(kTabName_Pants, 0);
    scene->ShowBl2DSprite(kTabName_Shoes, 0);
    scene->ShowBl2DSprite(kTabName_Hair, 0);
    scene->ShowBl2DSprite(kTabName_Face, 0);
    scene->ShowBl2DSprite(s_skinColourCircle, 0);
    scene->ShowBl2DSprite(s_eyeColourCircle, 0);
    scene->ShowBl2DSprite(s_hairColourCircle, 0);
    scene->ShowBl2DSprite(s_skinColourButton, 0);
    scene->ShowBl2DSprite(s_eyeColourButton, 0);
    scene->ShowBl2DSprite(s_hairColourButton, 0);
    scene->HideBl2DSprite(kTabName_Shirts_Up);
    scene->HideBl2DSprite(kTabName_Pants_Up);
    scene->HideBl2DSprite(kTabName_Shoes_Up);
    scene->HideBl2DSprite(kTabName_Hair_Up);
    scene->HideBl2DSprite(kTabName_Face_Up);
    scene->HideBl2DSprite(s_skinColourCircleDown);
    scene->HideBl2DSprite(s_eyeColourCircleDown);
    scene->HideBl2DSprite(s_hairColourCircleDown);
    scene->HideBl2DSprite(s_skinColourButtonDown);
    scene->HideBl2DSprite(s_eyeColourButtonDown);
    scene->HideBl2DSprite(s_hairColourButtonDown);
    scene->ShowBl2DSprite(kTabNotification_Shirts, 0);
    scene->ShowBl2DSprite(kTabNotification_Pants, 0);
    scene->ShowBl2DSprite(kTabNotification_Shoes, 0);
    scene->ShowBl2DSprite(kTabNotification_Hair, 0);
    scene->ShowBl2DSprite(kTabNotification_Face, 0);
    blEffectManager* effects = blSingleton<blEffectManager>::Instance();
    effects->EnableButton(scene, kTabName_Face);
    effects->EnableButton(scene, kTabName_Hair);
    effects->EnableButton(scene, kTabName_Pants);
    effects->EnableButton(scene, kTabName_Shirts);
    effects->EnableButton(scene, kTabName_Shoes);
    scene->GetBl2DInfo()->frame = 0;
    m_unknown424 = m_tab;
    DeselectPreviousSelection();
    m_pSkinColours->DisableCarousel(0);
    m_pEyeColours->DisableCarousel(0);
    m_pHairColours->DisableCarousel(0);
    m_pSelectedCard = nullptr;
    m_pPreviousCard = nullptr;
    m_selectedItem = (u32)-1;
    m_selectedColour = (u32)-1;
    m_confirming = 0;
    blStringManager* strings = blSingleton<blStringManager>::Instance();
    switch (tab) {
    case 0:
        effects->DisableButton(kTabName_Shirts, 0);
        scene->ShowBl2DSprite(kTabName_Shirts_Up, 0);
        scene->HideBl2DSprite(kTabName_Shirts);
        m_targetAnimState = 0;
        m_pTitle->SetText(strings->GetLocalizedString("Shirts", 0x81), 0x20, __FILE__, __LINE__);
        break;
    case 1:
        effects->DisableButton(kTabName_Pants, 0);
        scene->ShowBl2DSprite(kTabName_Pants_Up, 0);
        scene->HideBl2DSprite(kTabName_Pants);
        m_targetAnimState = 0;
        m_pTitle->SetText(strings->GetLocalizedString("Pants", 0x81), 0x20, __FILE__, __LINE__);
        break;
    case 2:
        effects->DisableButton(kTabName_Shoes, 0);
        scene->ShowBl2DSprite(kTabName_Shoes_Up, 0);
        scene->HideBl2DSprite(kTabName_Shoes);
        m_targetAnimState = 0;
        m_pTitle->SetText(strings->GetLocalizedString("Shoes", 0x81), 0x20, __FILE__, __LINE__);
        break;
    case 3:
        effects->DisableButton(kTabName_Hair, 0);
        scene->ShowBl2DSprite(kTabName_Hair_Up, 0);
        scene->HideBl2DSprite(kTabName_Hair);
        m_targetAnimState = 0xf;
        m_pTitle->SetText(strings->GetLocalizedString("Hair and Hats", 0x81), 0x20, __FILE__, __LINE__);
        break;
    case 4:
        effects->DisableButton(kTabName_Face, 0);
        scene->ShowBl2DSprite(kTabName_Face_Up, 0);
        scene->HideBl2DSprite(kTabName_Face);
        m_targetAnimState = 0xc;
        m_pTitle->SetText(strings->GetLocalizedString("Face", 0x81), 0x20, __FILE__, __LINE__);
        break;
    }
    u32 selected = m_unknown6638[tab];
    CleanUpCurrentOptions();
    HandleAnimTransitions(nullptr);
    m_tab = tab;
    DisplayCarouselOptions(tab, selected);
    HighlightCustomizationOptions();
    m_pItems->EnableCarousel();
    m_newCounts[m_tab] = 0;
}

// the next animation (AnimStateHash index) from each current state towards a target, -1 for none. the original has
// one switch per target (0, 3, 6, 9, 12, 15); other targets queue nothing.
static const int s_transitions[16][16] = {
    {-1, 12, 1, 1, 12, 4, 4, 15, 7, 7, 0, 10, 10, 0, 13, 13},          // 0
    {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
    {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
    {11, 2, 3, -1, 2, 4, 4, -1, -1, -1, 11, 12, 2, -1, -1, -1},          // 3
    {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
    {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
    {11, 5, 1, 1, 5, 6, -1, -1, -1, -1, 11, 12, 5, -1, -1, -1},          // 6
    {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
    {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
    {14, -1, -1, -1, -1, -1, -1, 8, 9, -1, -1, -1, -1, 14, 8, 8},        // 9
    {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
    {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
    {11, 12, 1, 1, 12, 4, 4, 15, 7, 7, 11, 12, -1, 11, 13, 13},          // 12
    {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
    {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
    {14, 12, 1, 1, 10, 4, 4, 15, 7, 7, 14, 10, 10, 14, 15, -1},          // 15
};

// 00217ee4: steps the colour menu animation one animation towards the target, called again at each animation's end
// (null starts a step, trimming the queue).
void CustomizationState::HandleAnimTransitions(blEvent* event)
{
    blSceneObject* scene = m_scenes[0];
    scene->RemoveEventCallback(0x12c, this, &CustomizationState::HandleAnimTransitions);
    scene->RemoveEventCallback(0x12f, this, &CustomizationState::UpdateCurrentAnim);
    if (event == nullptr) {
        scene->TrimAnimationQueue();
    } else if (event->m_type == 300) {
        // a search whose result is not used.
        for (u32 i = 0; i < 16; i++) {
            if (static_cast<blAnimationEvent*>(event)->m_animation == AnimStateHash[i])
                break;
        }
    }
    if (m_animState == m_targetAnimState) {
        scene->ClearAnimationQueue();
        scene->SetAnimState(blSceneObject::kBl2DAnimState1, AnimStateHash[m_targetAnimState], 0);
        return;
    }
    if (m_targetAnimState < 16 && m_animState < 16) {
        int next = s_transitions[m_targetAnimState][m_animState];
        if (next >= 0) {
            if (m_targetAnimState == 12 && m_animState == 1)
                scene->SetAnimState(blSceneObject::kBl2DAnimState1, AnimStateHash[12], 1);
            scene->QueueAnimation(AnimStateHash[next], 0.0f, 1, blSceneObject::kBl2DAnimState0, (u32)-1);
            // the last step into a colour page turns its carousel on.
            if (m_targetAnimState == 9 && m_animState == 8)
                m_pHairColours->EnableCarousel();
            else if (m_targetAnimState == 3 && m_animState == 2)
                m_pEyeColours->EnableCarousel();
            else if (m_targetAnimState == 6 && m_animState == 5)
                m_pSkinColours->EnableCarousel();
        }
    }
    scene->AddEventCallback(0x12c, this, &CustomizationState::HandleAnimTransitions, nullptr);
    scene->AddEventCallback(0x12f, this, &CustomizationState::UpdateCurrentAnim, nullptr);
}

// 00218f78: takes the player back off the menu and pops the state (play queues the main menu's start).
void CustomizationState::Close(int play)
{
    CharacterBase* player = blSingleton<EpisodeManager>::Instance()->GetPlayer()->As<CharacterBase>(nullptr);
    blSceneObject* scene = m_scenes[0];
    blSingleton<blRenderManager>::Instance()->UnregisterBl2DSpriteReplacement(scene->GetUniqueID(),
        player->GetSceneObject()->GetUniqueID());
    m_pItems->DisableCarousel(0);
    if (blSingleton<EpisodeManager>::Instance()->IsGameActive()) {
        DefaultHud* defaultHud = (DefaultHud*)blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_DefaultHud);
        if (defaultHud != nullptr)
            defaultHud->SlideHudIn();
        TodoHud* todoHud = (TodoHud*)blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_TodoHud);
        if (todoHud != nullptr)
            todoHud->SlideHudIn();
        EventHud* eventHud = (EventHud*)blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_EventHud);
        if (eventHud != nullptr)
            eventHud->SlideIn();
        PromoHud* promoHud = (PromoHud*)blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_PromoHud);
        if (promoHud != nullptr)
            promoHud->SlideIn();
    }
    blSingleton<blEffectManager>::Instance()->RemoveButton(scene, BlHash("inventory_btn"));
    blSingleton<blEffectManager>::Instance()->RemoveButton(scene, BlHash("stats_btn"));
    blSingleton<blEffectManager>::Instance()->RemoveButton(scene, BlHash("close_btn_up"));
    blSingleton<blTweener>::Instance()
        ->AddTween(scene, 250, (blTweener::ETweenProgress_Style)0)
        ->TweenFade(1.0f)
        ->WithCallback(&blStateManager::PopTransitionCallback, nullptr);
    if (play != 0)
        blSingleton<MainMenuState>::Instance()->QueueStart();
}

// 00219190: the tab buttons pass their tab name as the user data.
void CustomizationState::TouchTab(blEvent* event)
{
    u32 tab = (u32)(uintptr_t)event->m_pUserData;
    if (tab == 0)
        return;
    if (tab == kTabName_Hair)
        SwitchToTab(3, 0);
    else if (tab == kTabName_Face)
        SwitchToTab(4, 0);
    else if (tab == kTabName_Shirts)
        SwitchToTab(0, 0);
    else if (tab == kTabName_Pants)
        SwitchToTab(1, 0);
    else if (tab == kTabName_Shoes)
        SwitchToTab(2, 0);
}

// 00219248: the colour buttons' down look, while a menu is up or its button shows.
void CustomizationState::TouchSpriteDown(blEvent* event)
{
    blSceneObject* scene = m_scenes[0];
    u32 sprite = static_cast<bl2dSceneSpriteEvent*>(event)->m_sprite;
    if ((m_animState != 0xc && m_animState != 0xf && m_animState != 3 && m_animState != 6 && m_animState != 9) ||
        sprite == 0)
        return;
    if (sprite == s_hairColourButton) {
        scene->ShowBl2DSprite(s_hairColourButtonDown, 0);
        scene->HideBl2DSprite(s_hairColourButton);
        scene->ShowBl2DSprite(s_hairColourCircleDown, 0);
        scene->HideBl2DSprite(s_hairColourCircle);
    } else if (sprite == s_skinColourButton) {
        scene->ShowBl2DSprite(s_skinColourButtonDown, 0);
        scene->HideBl2DSprite(s_skinColourButton);
        scene->ShowBl2DSprite(s_skinColourCircleDown, 0);
        scene->HideBl2DSprite(s_skinColourCircle);
    } else if (sprite == s_eyeColourButton) {
        scene->ShowBl2DSprite(s_eyeColourButtonDown, 0);
        scene->HideBl2DSprite(s_eyeColourButton);
        scene->ShowBl2DSprite(s_eyeColourCircleDown, 0);
        scene->HideBl2DSprite(s_eyeColourCircle);
    }
}

// 002193f0: a tap on the open card's back flips it; a colour button opens or closes its menu.
void CustomizationState::TouchSpriteUp(blEvent* event)
{
    blSceneObject* scene = m_scenes[0];
    u32 sprite = static_cast<bl2dSceneSpriteEvent*>(event)->m_sprite;
    if (sprite == 0) {
        blSceneObject* card = (blSceneObject*)event->m_pSender;
        if (m_pSelectedCard == card &&
            card->GetBl2DInfo()->animation ==
                Bl2DScene_GetAnimationIndexFromId(card->GetBl2DInfo()->pScene,
                    BlHash(InventoryState::kCardAnimationFrames[15]))) {
            blEvent flip;
            flip.m_pUserData = card;
            FlipCard_First(&flip);
            m_pSelectedCard = nullptr;
            m_confirming = 0;
        }
    } else {
        if (sprite == s_hairColourButtonDown) {
            if (m_animState == 9) {
                m_targetAnimState = 0xf;
                m_pItems->EnableCarousel();
                m_pHairColours->DisableCarousel(0);
            } else {
                m_targetAnimState = 9;
                m_pItems->DisableCarousel(1);
            }
        } else if (sprite == s_skinColourButtonDown) {
            if (m_animState == 6) {
                m_targetAnimState = 0xc;
                m_pItems->EnableCarousel();
                m_pSkinColours->DisableCarousel(0);
            } else {
                m_targetAnimState = 6;
                m_pItems->DisableCarousel(1);
                m_pEyeColours->DisableCarousel(0);
            }
        } else if (sprite == s_eyeColourButtonDown) {
            if (m_animState == 3) {
                m_targetAnimState = 0xc;
                m_pItems->EnableCarousel();
                m_pEyeColours->DisableCarousel(0);
            } else {
                m_targetAnimState = 3;
                m_pItems->DisableCarousel(1);
                m_pSkinColours->DisableCarousel(0);
            }
        }
        if (m_targetAnimState != m_animState) {
            scene->ClearAnimationQueue();
            HandleAnimTransitions(nullptr);
        }
    }
}

// 0021961c: a destroyed flipped card gets its animation back and leaves the list.
void CustomizationState::OnCardDestroyed(blEvent* event)
{
    if (event->m_type != 1)
        return;
    blSceneObject* card = (blSceneObject*)event->m_pSender;
    for (int i = 0; i < (int)m_flippedCount; i++) {
        if (m_flipped[i].card == card) {
            card->GetBl2DInfo()->animation = m_flipped[i].animation;
            m_flipped.RemoveAt(i);
            m_flippedCount--;
            break;
        }
    }
}

// 002196bc: the first half of a card flip (squash to 0.025 wide); the card is the user data.
void CustomizationState::FlipCard_First(blEvent* event)
{
    blSceneObject* card = (blSceneObject*)event->m_pUserData;
    card->SetTouchable(0);
    if (card->GetBl2DInfo()->animation ==
        Bl2DScene_GetAnimationIndexFromId(card->GetBl2DInfo()->pScene, BlHash("card_back"))) {
        blSingleton<blEffectManager>::Instance()->EnableButton(card, BlHash("more_info_btn"));
        blSingleton<blEffectManager>::Instance()->DisableButton(card, BlHash("back_btn"), 1);
    } else {
        blSingleton<blEffectManager>::Instance()->EnableButton(card, BlHash("back_btn"));
        blSingleton<blEffectManager>::Instance()->DisableButton(card, BlHash("more_info_btn"), 1);
    }
    blSingleton<blTweener>::Instance()
        ->AddTween(card, 100, (blTweener::ETweenProgress_Style)0)
        ->TweenScaleX(0.025f)
        ->WithCallback(this, &CustomizationState::FlipCard_Second, card);
}

// 00219808: swaps the card between its face and its back, then grows it back.
void CustomizationState::FlipCard_Second(blEvent* event)
{
    blSceneObject* card = (blSceneObject*)event->m_pUserData;
    if (card->GetBl2DInfo()->animation ==
        Bl2DScene_GetAnimationIndexFromId(card->GetBl2DInfo()->pScene, BlHash("card_back"))) {
        for (int i = 0; i < (int)m_flippedCount; i++) {
            if (m_flipped[i].card == card) {
                card->RemoveEventCallback(1, this, &CustomizationState::OnCardDestroyed);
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
        u32 index = m_flippedCount;
        m_flipped[m_flippedCount++].card = card;
        m_flipped[index].animation = card->GetBl2DInfo()->animation;
        card->AddEventCallback(1, this, &CustomizationState::OnCardDestroyed, nullptr);
        card->SetAnimState(blSceneObject::kBl2DAnimState2, BlHash("card_back"), 0);
        blSingleton<blEffectManager>::Instance()->EnableButton(card, BlHash("back_btn"));
        blSingleton<blEffectManager>::Instance()->DisableButton(card, BlHash("more_info_btn"), 1);
        card->HideBl2DSprite(BlHash("default_item_marker"));
    }
    blSingleton<blTweener>::Instance()
        ->AddTween(card, 100, (blTweener::ETweenProgress_Style)0)
        ->TweenScaleX(1.0f)
        ->WithCallback(this, &CustomizationState::FlipCard_Final, card);
}

// 00219ac0
void CustomizationState::FlipCard_Final(blEvent* event)
{
    ((blSceneObject*)event->m_pUserData)->SetTouchable(1);
}

// 00219adc: a colour carousel pick (the open menu says which colour).
void CustomizationState::CarouselColourSelected(blEvent* event)
{
    int index = (int)m_selectedColour;
    if (index < 0)
        return;
    CustomizationManager* customizations = blSingleton<CustomizationManager>::Instance();
    DeselectPreviousSelection();
    u32 kind = 0;
    if (m_targetAnimState == 6)
        kind = 0;
    else if (m_targetAnimState == 9)
        kind = 1;
    else if (m_targetAnimState == 3)
        kind = 2;
    UpdateColourOption(kind, customizations->GetCustomizationColour(kind, index));
    GetApp()->FlagDirty();
    m_pSelectedCard->ShowBl2DSprite(BlHash("colour_selection_glow"), 0);
}

// 00219b94: the next release on the screen is the item pick.
void CustomizationState::CarouselItemSelected(blEvent* event)
{
    IGame::GetGrandParent()->AddEventCallback(0x65, this, &CustomizationState::ProcessCustomizationTouch, nullptr);
}

// 00219be0: the release after an item pick: an owned one is worn; a new one is tried on, and a second tap buys it
// (free at once, else after a gold popup).
void CustomizationState::ProcessCustomizationTouch(blEvent* event)
{
    blStringManager* strings = blSingleton<blStringManager>::Instance();
    blPopup* popup = blSingleton<blPopup>::Instance();
    blPopup::PopUpInformation info;
    if ((int)m_selectedItem >= 0) {
        CustomizationManager::SCustomization* customization = m_pList->items[m_selectedItem];
        if (m_confirming == 0) {
            if (CustomizationManager::IsCustomizationPurchasedByID(customization->id) == 0) {
                DeselectPreviousSelection();
                SelectCustomization(customization->slot, customization->part, customization->id);
                SetUpConfirmationButton(m_pSelectedCard);
                Factory::HighlightCard(m_pSelectedCard, kConfirmButtonColour_Buy, 2);
                m_confirming++;
            } else {
                DeselectPreviousSelection();
                SelectCustomization(customization->slot, customization->part, customization->id);
                HighlightCustomizationOptions();
            }
        } else if (customization->unknown24 == 0) {
            PurchaseCustomization(event);
        } else {
            info.type = (blPopup::EPopUpType)2;
            L_BlStrCpy(info.option1Text, strings->GetString(BlHash("purchase_option_unlock")), 0x80, __FILE__,
                __LINE__);
            L_BlStrCpy(info.option2Text, strings->GetString(BlHash("purchase_option_unlock")), 0x80, __FILE__,
                __LINE__);
            L_BlStrCpy(info.text, strings->GetString(BlHash("purchase_customization_body")), 0x204, __FILE__, __LINE__);
            L_BlStrCpy(info.title, strings->GetString(BlHash("purchase_customization_title")), 0x80, __FILE__,
                __LINE__);
            info.cost1 = customization->unknown24;
            info.currency1 = BlHash("gold");
            info.cost2 = customization->unknown24;
            info.currency2 = BlHash("gold");
            blPopup::SetOption1Callback(&info, this, &CustomizationState::PurchaseCustomization, nullptr);
            blPopup::SetOption2Callback(&info, this, &CustomizationState::PurchaseCustomization, nullptr);
            popup->ShowPopup((blPopup::EPopUpType)2, &info);
        }
    }
    IGame::GetGrandParent()->RemoveEventCallback(0x65, this, &CustomizationState::ProcessCustomizationTouch);
}

// 00219f90: highlights the cards of what the player wears.
void CustomizationState::HighlightCustomizationOptions()
{
    CharacterBase* player = blSingleton<EpisodeManager>::Instance()->GetPlayer()->As<CharacterBase>(nullptr);
    for (u32 i = 0; i < m_pairCount; i++) {
        CustomizationManager::SCustomization* customization = m_pairs[i].pCustomization;
        blSceneObject* card = m_pairs[i].pCard;
        if (blSingleton<CustomizationManager>::Instance()->HasCustomization(player, customization) != 0)
            Factory::HighlightCard(card, kColour_Customization, 2);
    }
}

// 0021a048: kind 0 skin, 1 hair (the cards are recoloured too), 2 eyes.
void CustomizationState::UpdateColourOption(u32 kind, u32 colour)
{
    CharacterBase* player = blSingleton<EpisodeManager>::Instance()->GetPlayer()->As<CharacterBase>(nullptr);
    if (kind == 1) {
        m_scenes[0]->ColourBl2DSprite(s_hairColourCircle,
            BlColour_Modulate(colour, BlColour_FromHexString(kColourModulation_Hair)));
        m_scenes[0]->ColourBl2DSprite(s_hairColourCircleDown,
            BlColour_Modulate(colour, BlColour_FromHexString(kColourModulation_Hair)));
        player->SetHairColour(colour);
        for (u32 i = 0; i < m_pairCount; i++) {
            for (u32 j = 0; j < m_cards.count; j++) {
                if (m_cards.cards[j].pCard == m_pairs[i].pCard)
                    Factory::UpdateCust(&m_cards.cards[j], m_pairs[i].pCustomization);
            }
        }
    } else if (kind == 0) {
        m_scenes[0]->ColourBl2DSprite(s_skinColourCircle,
            BlColour_Modulate(colour, BlColour_FromHexString(kColourModulation_Skin)));
        m_scenes[0]->ColourBl2DSprite(s_skinColourCircleDown,
            BlColour_Modulate(colour, BlColour_FromHexString(kColourModulation_Skin)));
        player->SetSkinColour(colour);
    } else if (kind == 2) {
        m_scenes[0]->ColourBl2DSprite(s_eyeColourCircle,
            BlColour_Modulate(colour, BlColour_FromHexString(kColourModulation_Eyes)));
        m_scenes[0]->ColourBl2DSprite(s_eyeColourCircleDown,
            BlColour_Modulate(colour, BlColour_FromHexString(kColourModulation_Eyes)));
        player->SetEyeColour(colour);
    }
}

// 0021a2fc: slots changed to something not bought go back to the original (slot 5 is just emptied).
void CustomizationState::CheckCustomization()
{
    CustomizationManager* customizations = blSingleton<CustomizationManager>::Instance();
    CharacterBase* player = blSingleton<EpisodeManager>::Instance()->GetPlayer()->As<CharacterBase>(nullptr);
    for (int i = 0; i < 12; i++) {
        u32 current = player->m_pData->customization.customizations[i];
        u32 original = m_original.customizations[i];
        if (current == original || CustomizationManager::IsCustomizationPurchasedByID(current) != 0)
            continue;
        u32 slot = BlHash(customizations->GetSlotNameFromIndex(i));
        if (i == 5) {
            player->m_pData->customization.customizations[5] = BlHash("none");
            customizations->HidePartsForSlot(player->GetSceneObject(), slot, 0);
        } else if (customizations->Customize(player, slot, original, 0, original) == 0 &&
                   (u32)BlHash("none") == original) {
            customizations->HidePartsForSlot(player->GetSceneObject(), slot, 0);
        }
    }
    customizations->UpdateCustomizations(player, 0, 0);
    GetApp()->FlagDirty();
}

// 0021a488
void CustomizationState::SelectCustomization(u32 slot, u32 part, u32 id)
{
    CustomizationManager* customizations = blSingleton<CustomizationManager>::Instance();
    CharacterBase* player = blSingleton<EpisodeManager>::Instance()->GetPlayer()->As<CharacterBase>(nullptr);
    if (customizations->Customize(player, slot, part, 0, id) != 0) {
        customizations->UpdateCustomizations(player, slot, id);
        GetApp()->FlagDirty();
    }
}

// 0021a4f8: a carousel card tap (the user data is the item's index); a new card cancels a pending purchase.
void CustomizationState::ItemSelected(blEvent* event)
{
    if (m_pItems->IsEnabled() == 0) {
        m_selectedItem = (u32)-1;
        return;
    }
    m_pPreviousCard = m_pSelectedCard;
    m_pSelectedCard = (blSceneObject*)event->m_pSender;
    m_selectedItem = (u32)(uintptr_t)event->m_pUserData;
    m_touchedColour = 1;
    if (m_pPreviousCard == nullptr || m_pPreviousCard != m_pSelectedCard) {
        m_confirming = 0;
        DeselectPreviousSelection();
        HighlightCustomizationOptions();
    }
}

// 0021a598
void CustomizationState::ColourSelected(blEvent* event)
{
    m_pPreviousCard = m_pSelectedCard;
    m_pSelectedCard = (blSceneObject*)event->m_pSender;
    m_selectedColour = (u32)(uintptr_t)event->m_pUserData;
    m_touchedColour = 1;
}

// 0021a5d8: fills a colour carousel with rows of colour circles (one a row for skin, two otherwise); a circle tap
// selects its colour index.
void CustomizationState::AddColoursToCarousel(u32 kind, blCarousel* carousel)
{
    u32 perRow = kind == 0 ? 1 : 2;
    CustomizationManager* customizations = blSingleton<CustomizationManager>::Instance();
    u32 count = customizations->GetNumberCustomizationColours(kind);
    u32 rows = count / perRow;
    if (count != 0 && perRow != 0)
        rows++;
    carousel->SetSpaceBetweenItems(4.0f);
    blRect bounds = m_scenes[0]->GetSpriteBounds(kColourBox_Marker, kZAMF_TemporaryAtlas);
    blVec2 size = BlRect_GetDimensions(bounds);
    u32 index = 0;
    for (u32 row = 0; row < rows; row++) {
        char name[32];
        BlStrPrintf(__FILE__, __LINE__, name, 0x20, "%s%u", "row_container_", row);
        blSceneObject* container = blSingleton<blSceneObjectManager>::Instance()->CreateSceneObject(BlHash(name));
        for (u32 left = perRow; left != 0 && index < count; left--) {
            blSceneObject* circle = blSceneObject::CreateAsBl2D(kResourceNames[1], kZAMF_DefaultMaterial,
                kZAMF_TemporaryAtlas, GetHudSceneBatchLoaderForDevice());
            circle->EnableEventConsumption();
            circle->SetUniqueID(BlHash("my_colored_target") + index);
            f32 width = circle->GetWidth();
            f32 height = circle->GetHeight();
            blVec2 position = {0.0f, 0.0f};
            blVec2 offset = {0.0f, 0.0f};
            offset.x = size.x * -0.5f + width * 0.5f;
            if (perRow == 1)
                offset.x = offset.x + 20.0f;
            offset.x = offset.x + ((f32)(perRow - left) * 10.0f + 52.0f);
            offset.y = offset.y + 42.0f;
            if (left == perRow) {
                container->SetWidth(size.x);
                container->SetHeight(height);
            }
            position.x = (f32)(perRow - left) * width;
            position.x = position.x + offset.x;
            position.y = position.y + offset.y;
            circle->SetPosition(position);
            u32 colour = customizations->GetCustomizationColour(kind, index);
            if (kind == 1)
                colour = BlColour_Modulate(colour, BlColour_FromHexString(kColourModulation_Hair));
            else if (kind == 0)
                colour = BlColour_Modulate(colour, BlColour_FromHexString(kColourModulation_Skin));
            else if (kind == 2)
                colour = BlColour_Modulate(colour, BlColour_FromHexString(kColourModulation_Eyes));
            circle->HideBl2DSprite(BlHash("colour_selection_glow"));
            circle->ColourBl2DSprite(BlHash("colour_circle"), colour);
            container->GetNode()->AddChild(circle);
            circle->AddEventCallback(0x65, this, &CustomizationState::ColourSelected, (void*)(uintptr_t)index);
            circle->AdjustBounds(5.0f, 3.0f);
            index++;
        }
        carousel->AddItem(container);
    }
}

// 0021a9fc: rows of three cards for the listed customizations (new ones lose their new mark here; locked ones show
// as level locked); tabs with nothing new lose their notice.
void CustomizationState::AddItemsToCarousel()
{
    DPlayer* player = blSingleton<EpisodeManager>::Instance()->GetPlayer();
    u32 level = player->GetAttributeValue(ICharacter::kAttributeLevel);
    u32 rows = m_pList->count / 3;
    f32 width = 0.0f;
    f32 height = 0.0f;
    if (m_pList->count % 3 != 0)
        rows++;
    m_pItems->SetSpaceBetweenItems(4.0f);
    blRect bounds = m_scenes[0]->GetSpriteBounds(kItemBox_Marker, kZAMF_TemporaryAtlas);
    blVec2 size = BlRect_GetDimensions(bounds);
    int anyNew = 0;
    u32 index = 0;
    blSingleton<CustomizationManager>::Instance();
    u32 stamp = BlGetTimeInMs(1);
    for (u32 row = 0; row < rows; row++) {
        char name[32];
        BlStrPrintf(__FILE__, __LINE__, name, 0x20, "%s%u", "row_container_", row);
        blSceneObject* container = blSingleton<blSceneObjectManager>::Instance()->CreateSceneObject(BlHash(name));
        for (u32 left = 3; left != 0 && index < m_pList->count; left--) {
            CustomizationManager::SCustomization* customization = m_pList->items[index];
            char cardName[128];
            BlStrPrintf(__FILE__, __LINE__, cardName, 0x80, "customization_%u_card_%u_%u", customization->id, index,
                stamp);
            u32 features = 0;
            u32 mode = 0;
            Factory::SItemCard* card = &m_cards.cards[m_cards.count];
            int purchased = CustomizationManager::IsCustomizationPurchasedByID(customization->id);
            u32 seen = CustomizationManager::IsCustomizationNewByID(customization->id) == 0;
            if (seen == 0)
                CustomizationManager::ClearCustomizationNewByID(customization->id);
            if (seen != 0 && purchased != 0) {
                features = 0x4382;
            } else if (seen == 0 && purchased != 0) {
                features = 0x4b82;
                anyNew = 1;
            } else if (seen != 0 && purchased == 0) {
                features = 0x6392;
                mode = level < customization->unknown1C ? 1 : 0;
            } else {
                features = 0x6b92;
                anyNew = 1;
                mode = level < customization->unknown1C ? 1 : 0;
            }
            Factory::SItemCard created = Factory::CreateCard(cardName, nullptr, 0, customization, features, this,
                &CustomizationState::FlipCard_First, &CustomizationState::FlipCard_First, nullptr);
            memcpy(card, &created, sizeof(Factory::SItemCard));
            m_cards.count++;
            Factory::SwitchMode(card, mode);
            m_pairs[m_pairCount].pCustomization = customization;
            m_pairs[m_pairCount].pCard = card->pCard;
            m_pairCount++;
            width = card->pCard->GetWidth();
            height = card->pCard->GetHeight();
            blVec2 position = {0.0f, 0.0f};
            blVec2 offset = {0.0f, 0.0f};
            offset.x = size.x * -0.5f + width * 0.5f;
            offset.x = offset.x + ((f32)(3 - left) * 8.0f + 12.0f);
            offset.y = offset.y + 24.0f;
            if (left == 3) {
                container->SetWidth(size.x);
                container->SetHeight(height);
            }
            position.x = (f32)(3 - left) * width;
            position.x = position.x + offset.x;
            position.y = position.y + offset.y;
            card->pCard->SetPosition(position);
            container->GetNode()->AddChild(card->pCard);
            card->pCard->AddEventCallback(0x65, this, &CustomizationState::ItemSelected, (void*)(uintptr_t)index);
            card->pCard->DisableEventConsumption();
            index++;
        }
        m_pItems->AddItem(container);
    }
    (void)anyNew;
    if (m_cards.count / 3 > 2)
        m_pItems->AddHeight(50);
    blSceneObject* scene = m_scenes[0];
    for (u32 tab = 0; tab < 5; tab++) {
        if (m_newCounts[tab] != 0)
            continue;
        switch (tab) {
        case 0:
            scene->HideBl2DSprite(kTabNotification_Shirts);
            break;
        case 1:
            scene->HideBl2DSprite(kTabNotification_Pants);
            break;
        case 2:
            scene->HideBl2DSprite(kTabNotification_Shoes);
            break;
        case 3:
            scene->HideBl2DSprite(kTabNotification_Hair);
            break;
        case 4:
            scene->HideBl2DSprite(kTabNotification_Face);
            break;
        }
    }
}

// drops the menu buttons and fades the menu out into another state (the two buttons repeat this inline).
static void L_LeaveFor(blSceneObject* scene, void* state)
{
    blSingleton<blEffectManager>::Instance()->RemoveButton(scene, BlHash("inventory_btn"));
    blSingleton<blEffectManager>::Instance()->RemoveButton(scene, BlHash("stats_btn"));
    blSingleton<blEffectManager>::Instance()->RemoveButton(scene, BlHash("close_btn_up"));
    blSingleton<blTweener>::Instance()
        ->AddTween(scene, 250, (blTweener::ETweenProgress_Style)0)
        ->TweenFade(1.0f)
        ->WithCallback(&blStateManager::ChangeTransitionCallback, state);
}

// 0021b064
void CustomizationState::InventoryButton(blEvent* event)
{
    L_LeaveFor(m_scenes[0], blSingleton<InventoryState>::Instance());
}

// 0021b17c
void CustomizationState::StatsButton(blEvent* event)
{
    L_LeaveFor(m_scenes[0], blSingleton<PlayerStatusState>::Instance());
}

// 0021b294: clears the highlight (or the colour glow) of the enabled carousel's entries.
void CustomizationState::DeselectPreviousSelection()
{
    blCarousel* carousel = nullptr;
    if (m_pSkinColours->IsEnabled())
        carousel = m_pSkinColours;
    else if (m_pHairColours->IsEnabled())
        carousel = m_pHairColours;
    else if (m_pEyeColours->IsEnabled())
        carousel = m_pEyeColours;
    else if (m_pItems->IsEnabled())
        carousel = m_pItems;
    if (carousel == nullptr)
        return;
    u32 count = carousel->GetNumItems();
    blSceneNode* item = carousel->GetContainer()->GetNode()->GetFirstChild();
    for (u32 i = 0; i < count; i++) {
        for (blSceneNode* child = item->GetFirstChild(); child != nullptr; child = child->GetNextSibling()) {
            if (m_pItems == carousel)
                Factory::UnhighlightCard(child->GetObject());
            else
                child->GetObject()->HideBl2DSprite(BlHash("colour_selection_glow"));
            blSingleton<blRenderManager>::Instance()->UnregisterBl2DSpriteReplacement(
                child->GetObject()->GetUniqueID(), m_scenes[3]->GetUniqueID());
        }
        item = item->GetNextSibling();
    }
}

// 0021b444: the buy button on the card.
void CustomizationState::SetUpConfirmationButton(blSceneObject* object)
{
    blSceneObject* button = m_scenes[3];
    button->HideBl2DSprite(BlHash("use_text"));
    button->HideBl2DSprite(BlHash("use_text_down"));
    button->HideBl2DSprite(BlHash("sell_text"));
    button->HideBl2DSprite(BlHash("sell_text_down"));
    button->HideBl2DSprite(BlHash("open_text"));
    button->HideBl2DSprite(BlHash("open_text_down"));
    button->ShowBl2DSprite(BlHash("buy_text"), 0);
    button->ShowBl2DSprite(BlHash("buy_text_down"), 0);
    button->ColourBl2DSprite(BlHash("btn_base"), kConfirmButtonColour_Buy);
    button->ColourBl2DSprite(BlHash("base_btn_down"), kConfirmButtonColour_Buy);
    button->ClearAnimationQueue();
    button->SetAnimState(blSceneObject::kBl2DAnimState2, BlHash("ambient"), 0);
    button->QueueAnimation(BlHash("intro anim"), 0.0f, 1, blSceneObject::kBl2DAnimState0, (u32)-1);
    blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(object, BlHash("buy_sell_btn_marker"),
        button);
}

// 0021b60c: buys the selected customization (gold when it has a gold price, else cash) and wears it.
void CustomizationState::PurchaseCustomization(blEvent* event)
{
    blStringManager* strings = blSingleton<blStringManager>::Instance();
    DPlayer* player = blSingleton<EpisodeManager>::Instance()->GetPlayer();
    CustomizationManager* customizations = blSingleton<CustomizationManager>::Instance();
    CharacterBase* base = player->As<CharacterBase>(nullptr);
    u32 index = m_selectedItem;
    if ((int)index >= 0) {
        CustomizationManager::SCustomization* customization = m_pList->items[index];
        if (customization != nullptr) {
            if ((u32)player->GetAttributeValue(ICharacter::kAttributeLevel) < customization->unknown1C) {
                blSingleton<blPopup>::Instance()->ShowOKPopup(
                    strings->GetString(BlHash("purchase_customization_title_locked")),
                    strings->GetString(BlHash("purchase_customization_body_locked")));
            } else {
                u32 cost = customization->unknown20;
                if (customization->unknown24 != 0)
                    cost = customization->unknown24;
                u32 currency = customization->unknown24 == 0;
                if (player->CanSpend(currency, cost) == 0) {
                    blSingleton<ZamfDialogs>::Instance()->ShowNotEnoughDialog(currency, cost);
                } else if (!CustomizationManager::MarkCustomizationPurchasedByID(customization->id)) {
                    blSingleton<blPopup>::Instance()->ShowDebugPopup("D_ Already Purchased",
                        "D_ This customization has already been entered in to the list of purchased customizations.");
                } else {
                    player->Spend(currency, cost);
                    blSingleton<AchievementManager>::Instance()->RaiseFlag(BlHash("collect_cust"));
                    blSingleton<AchievementManager>::Instance()->SetGCAchievementProgress("ZAMF_LOOK", 1.0f);
                    BlSessionM_LogAction("ZAMF_LOOK");
                    if (customizations->Customize(base, customization->slot, customization->part, 0,
                            customization->id) != 0) {
                        customizations->UpdateCustomizations(base, customization->slot, customization->id);
                        GetApp()->FlagDirty();
                    }
                    if (currency == 1)
                        LogPlayerStatsEvent("Custom_BuyItem_Cash", "ItemID", (BlFlurryValType)1, customization,
                            "CashCost", (BlFlurryValType)1, &cost, nullptr, (BlFlurryValType)1, nullptr);
                    else if (currency == 0)
                        LogPlayerStatsEvent("Custom_BuyItem_Gold", "ItemID", (BlFlurryValType)1, customization,
                            "GoldCost", (BlFlurryValType)1, &cost, nullptr, (BlFlurryValType)1, nullptr);
                    blSingleton<EpisodeManager>::Instance()->ForceSave();
                }
            }
        }
    }
    SwitchToTab(m_tab, 1);
    m_confirming = 0;
}

// 0021b8ec: marks the tabs that hold a new customization.
void CustomizationState::ComputeNewItems()
{
    CustomizationManager* customizations = blSingleton<CustomizationManager>::Instance();
    CharacterBase* player = blSingleton<EpisodeManager>::Instance()->GetPlayer()->As<CharacterBase>(nullptr);
    customizations->ResetCustomizationList();
    u32 filter = 0x83;
    if (GetApp()->HasEnteredGameplay() || blSingleton<EpisodeManager>::Instance()->GetIsFirstTimeLaunch(1))
        filter = 0x80;
    for (u32 tab = 0; tab <= 4; tab++) {
        customizations->ResetCustomizationList();
        u32 slot = 0;
        switch (tab) {
        case 0:
            slot = 4;
            break;
        case 1:
            slot = 6;
            break;
        case 2:
            slot = 7;
            break;
        case 3:
            slot = 1;
            break;
        case 4:
            m_pList = customizations->AppendToCustomizationList(player, 0, filter);
            m_pList = customizations->AppendToCustomizationList(player, 2, filter);
            slot = 3;
            break;
        }
        m_pList = customizations->AppendToCustomizationList(player, slot, filter);
        if (m_pList->count == 0) {
            m_newCounts[tab] = 0;
        } else {
            for (u32 i = 0; i < m_pList->count; i++) {
                if (CustomizationManager::IsCustomizationNewByID(m_pList->items[i]->id) != 0)
                    m_newCounts[tab] = 1;
            }
        }
    }
}
