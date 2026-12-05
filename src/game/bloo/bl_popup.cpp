#include "bl_popup.h"
#include "PortConfig.h"

#include "bl_eventmanager.h"
#include "bl_scenenode.h"
#include "bl_graphics.h"
#include "global.h"
#include "bl_colour.h"
#include "bl_commandbuffer.h"
#include "bl_soundmanager.h"
#include "bl_app.h"
#include "bl_stringmanager.h"
#include "bl_effectmanager.h"
#include "bl_func.h"
#include "bl_keyboardmanager.h"
#include "bl_tweener.h"
#include "bl_levelobject.h"
#include "bl_objectmanager.h"
#include "bl_rendermanager.h"
#include "bl_sceneobject.h"

#include <cstring>

// 003ff894, set by the static init 000e5a54 (_INIT_7).
u32 blPopup::kTeamColours[10] = {BlColour_FromHexString("FFFFFF"), BlColour_FromHexString("4a4d59"),
    BlColour_FromHexString("e80b54"), BlColour_FromHexString("b145e9"), BlColour_FromHexString("0e87e4"),
    BlColour_FromHexString("00ff00"), BlColour_FromHexString("ffd200"), BlColour_FromHexString("ff5a00"),
    BlColour_FromHexString("ff19ab"), BlColour_FromHexString("00ffff")};
// 003fe0d0
const char* blPopup::kTeamFGIcons[10] = {"team_symbol_01", "team_symbol_02", "team_symbol_03", "team_symbol_04",
    "team_symbol_05", "team_symbol_06", "team_symbol_07", "team_symbol_08", "team_symbol_9", "team_symbol_10"};
// 003fe0a8
const char* blPopup::kTeamBGIcons[10] = {"team_shield_01", "team_shield_02", "team_shield_03", "team_shield_04",
    "team_shield_05", "team_shield_06", "team_shield_07", "team_shield_08", "team_shield_09", "team_shield_10"};

// 000c7884
blPopup::PopUpInformation::PopUpInformation()
{
    memset(static_cast<void*>(this), 0, sizeof(*this));
}

// 000c790c
blPopup::PopUpInformation::~PopUpInformation()
{
}

// 000dce6c: the whole popup starts zeroed.
blPopup::blPopup()
{
    memset(static_cast<void*>(this), 0, sizeof(*this));
    m_queue.Clear();
}

// 000dcecc
blPopup::~blPopup()
{
    TearDown();
}

// 000d86fc: nothing in this build.
void blPopup::ShowDebugPopup(const char*, const char*)
{
}

// 000e040c
void blPopup::ShowPopup(EPopUpType type, const PopUpInformation* info)
{
    if (info == nullptr)
        return;
    PopUpInformation copy(*info);
    copy.type = type;
    QueuePopup(&copy);
}

// 000e40a0: dropped when ten are waiting.
void blPopup::QueuePopup(PopUpInformation* info)
{
    if (info == nullptr || m_queue.GetNumItems() >= 10)
        return;
    PopUpInformation copy(*info);
    m_queue.Push(copy);
}

// 000e4148
void blPopup::ClearPopupQueue()
{
    if (IsActive() != 0)
        OnClosePressed(nullptr);
    m_queue.Clear();
}

// 000dee0c
int blPopup::IsActive()
{
    if (m_pPopup->IsVisible(0) == 0 && m_queue.Peek() == nullptr)
        return 0;
    return 1;
}

// 000e3fc8: drops the shown popup from the queue.
void blPopup::HidePopup()
{
    if (m_pPopup == nullptr) {
        blEventManager::Instance()->PopExclusivetouch();
        return;
    }
    m_pPopup->SetTouchable(0);
    if (m_pPopup->IsVisible(0) == 0)
        return;
    m_pPopup->SetVisible(0);
    if (m_queue.GetNumItems() != 0) {
        m_queue.Pop();
        m_pCurrent = nullptr;
    }
    blEventManager::Instance()->PopExclusivetouch();
}

// 000e4180: shows the queue head once the last one is gone.
void blPopup::Update()
{
    PopUpInformation* info = nullptr;
    if (m_queue.GetNumItems() != 0)
        info = m_queue.Peek();
    if (info != nullptr && m_pCurrent == nullptr) {
        m_pCurrent = info;
        ProcessQueuedPopup(info->type, info);
    }
}

// 000e4930
void blPopup::OnClosePressed(blEvent* event)
{
    if (m_pCurrent->closeCallback.Exists()) {
        event->m_pUserData = m_pCurrent->pCloseData;
        m_pCurrent->closeCallback.Call(event);
    }
    HidePopup();
}

// 000e29d4: the three reward markers of the daily reward popup.
void blPopup::ClearDailyRewardIcons()
{
    blSceneObject* icons[3];
    icons[0] = blRenderManager::Instance()->GetBl2DSpriteSceneObject(m_pPopup->GetUniqueID(), BlHash("item_marker_1"));
    icons[1] = blRenderManager::Instance()->GetBl2DSpriteSceneObject(m_pPopup->GetUniqueID(), BlHash("item_marker_2"));
    icons[2] = blRenderManager::Instance()->GetBl2DSpriteSceneObject(m_pPopup->GetUniqueID(), BlHash("item_marker_3"));
    for (u32 i = 0; i < 3; i++) {
        if (icons[i] == nullptr)
            continue;
        blLevelObject* levelObject = static_cast<blLevelObject*>(icons[i]->GetLevelObject());
        if (levelObject != nullptr)
            levelObject->Recycle();
        else if (icons[i] != nullptr)
            blObjectManager::Instance()->PrepareToDelete(icons[i]);
    }
}

// 000dec88
void blPopup::TearDown()
{
    m_pPopup->RemoveEventCallback(kBlEventSpriteTouchDown, this, &blPopup::OnTeamNameFieldFocused);
    m_pPopup->RemoveEventCallback(kBlEventSpriteTouchDown, this, &blPopup::TeamIconOptionSwitch);
    for (u32 i = 0; i < 10; i++) {
        if (m_teamShields[i] != nullptr) {
            blObjectManager::Instance()->PrepareToDelete(m_teamShields[i]);
            m_teamShields[i] = nullptr;
        }
    }
    for (u32 i = 0; i < 10; i++) {
        if (m_teamSymbols[i] != nullptr) {
            blObjectManager::Instance()->PrepareToDelete(m_teamSymbols[i]);
            m_teamSymbols[i] = nullptr;
        }
    }
    if (m_pPopup != nullptr) {
        blObjectManager::Instance()->PrepareToDelete(m_pPopup);
        m_pPopup = nullptr;
    }
}

// sets a button label (option texts override the defaults).
static void L_Label(blSceneObject* text, const char* label, u32 line)
{
    text->SetText(label, 0x80, __FILE__, line);
}

// a currency sprite of the event reward popup on its marker, or the marker hidden.
static void L_CurrencyMarker(blPopup* popup, blSceneObject* sprite, const char* marker, f32 scale)
{
    if (sprite == nullptr) {
        popup->m_pPopup->HideBl2DSprite(BlHash(marker));
        return;
    }
    sprite->FlipY();
    sprite->SetPosition(sprite->GetWidth() * scale, -(sprite->GetHeight() * scale));
    blRenderManager::Instance()->RegisterBl2DSpriteReplacement(popup->m_pPopup, BlHash(marker), sprite);
}

// 000e049c: lays out the popup for its type (the 2d scene animation picks the layout), then shows it with a
// small grow and fade in. types 5 to 10 with no item, and an invalid type, are not shown.
void blPopup::ProcessQueuedPopup(EPopUpType type, PopUpInformation* info)
{
    m_pPopup->SetTouchable(1);
    blStringManager* strings = blStringManager::Instance();
    blEffectManager* effects = blEffectManager::Instance();
    blRenderManager::Instance();
    effects->EnableButton(m_pPopup, BlHash("close_btn"));
    static const char* const kDisabled[12] = {"getmore_cash_btn", "getmore_gold_btn", "getmore_energy_btn", "btn_1",
        "btn_2", "btn_3", "health_btn_popup", "energy_btn_popup", "luck_btn_popup", "attack_btn_popup", "reset_btn",
        "unequip_btn"};
    for (u32 i = 0; i < 12; i++)
        effects->DisableButton(m_pPopup, BlHash(kDisabled[i]), 1);
    static const char* const kWhite[8] = {"btn_1", "btn_2", "btn_3", "unequip_btn", "btn_1_down", "btn_2_down",
        "btn_3_down", "unequip_btn_down"};
    for (u32 i = 0; i < 8; i++)
        m_pPopup->ColourBl2DSprite(BlHash(kWhite[i]), 0xffffffff);
    m_pButton1Text->SetText("", 0x20, __FILE__, 0x26a);
    m_pButton2Text->SetText("", 0x20, __FILE__, 0x26b);
    m_pButton3Text->SetText("", 0x20, __FILE__, 0x26c);
    m_pCashCost->SetText("", 0x20, __FILE__, 0x26d);
    m_pGoldCost->SetText("", 0x20, __FILE__, 0x26e);
    m_pEnergyCost->SetText("", 0x20, __FILE__, 0x26f);
    f32 width = static_cast<f32>(BlGraphics_GetScreenWidth());
    f32 height = static_cast<f32>(BlGraphics_GetScreenHeight());
    m_pPopup->SetPosition(width * 0.5f, height * 0.5f);
    if (info != nullptr) {
        m_pTitleText->SetText(info->title, 0x80, __FILE__, 0x27d);
        m_pTextField->SetText(info->text, 0x204, __FILE__, 0x282);
    }
    auto layout = [&](const char* name, blSceneObject::EBl2DAnim_State state) {
        m_pPopup->SetAnimState(state, BlHash(name), 0);
    };
    auto enable = [&](const char* name) { effects->EnableButton(m_pPopup, BlHash(name)); };
    auto local = [&](const char* text) { return strings->GetLocalizedString(text, 0x81); };
    const auto play = blSceneObject::kBl2DAnimState1;
    char text[0x204];
    switch (static_cast<u32>(type)) {
    case 0:
    case 0x16:
        layout(type == 0 ? "layout_1" : "mission_mode", play);
        enable("btn_1");
        L_Label(m_pButton1Text, local("Ok"), 0x28c);
        if (info->option1Text[0] != '\0')
            L_Label(m_pButton1Text, info->option1Text, 0x290);
        if (info->option2Text[0] != '\0')
            L_Label(m_pButton2Text, info->option2Text, 0x295);
        break;
    case 1:
    case 0x15:
        if (type == 0x15)
            m_pPopup->SetPosition(width * 0.5f, height * 0.65f);
        layout("layout_2", play);
        enable("btn_1");
        enable("btn_2");
        L_Label(m_pButton1Text, local("Accept"), 0x2c7);
        L_Label(m_pButton2Text, local("Cancel"), 0x2c8);
        if (type == 0x15)
            effects->DisableButton(m_pPopup, BlHash("close_btn"), 1);
        if (info->option1Text[0] != '\0')
            L_Label(m_pButton1Text, info->option1Text, 0x2cc);
        if (info->option2Text[0] != '\0')
            L_Label(m_pButton2Text, info->option2Text, 0x2d1);
        break;
    case 2:
        layout("layout_1", play);
        BlStrPrintf(__FILE__, 0x2d9, text, 0x80, "%u", info->cost1);
        _AddCostInfo(info, 0, strings->GetString(BlHash("purchase_option_spend")));
        break;
    case 3:
        layout("layout_3", play);
        enable("btn_1");
        enable("btn_2");
        _AddCostInfo(info, 2, strings->GetString(BlHash("purchase_option_spend")));
        break;
    case 4:
        _AddCostInfo(info, 2, "");
        layout("layout_3", play);
        enable("btn_2");
        enable("unequip_btn");
        m_pButton2Text->SetText(local("Spend"), 0x20, __FILE__, 0x2b4);
        m_pUnequipText->SetText(local("Unequip"), 0x20, __FILE__, 0x2b5);
        // the option texts go to the other button (as in the original).
        if (info->option1Text[0] != '\0')
            L_Label(m_pButton2Text, info->option2Text, 0x2b9);
        if (info->option2Text[0] != '\0')
            L_Label(m_pUnequipText, info->option1Text, 0x2be);
        break;
    case 5:
    case 6:
    case 7:
    case 8: {
        if (info == nullptr || info->unknown4 == 0)
            return;
        static const char* const kLayouts[4] = {"layout_4", "layout_9", "layout_5", "layout_8"};
        static const char* const kTitles[4] = {"purchase_option_buyweapon", "purchase_option_buyweapon",
            "purchase_option_buyequipment", "purchase_option_buyequipment"};
        u32 index = static_cast<u32>(type) - 5;
        layout(kLayouts[index], play);
        m_pTitleText->SetText(strings->GetString(BlHash(kTitles[index])), 0x80, __FILE__, 0x2f8);
        _AddStatInfo(info);
        _AddCostInfo(info, index % 2 == 0 ? 1 : 2, strings->GetString(BlHash("purchase_option_buy")));
        break;
    }
    case 9:
    case 10:
        if (info == nullptr || info->unknown4 == 0)
            return;
        layout(type == 9 ? "layout_7" : "layout_6", play);
        m_pTitleText->SetText(strings->GetString(BlHash("purchase_option_buyitem")), 0x80, __FILE__, 0x32b);
        if (info->unknown3BC < info->unknown3B8)
            BlStrPrintf(__FILE__, 0x32f, text, 0x80, "%u/%u", info->unknown3BC, info->unknown3B8);
        else
            BlStrPrintf(__FILE__, 0x333, text, 0x80, "%u", info->unknown3B8);
        m_pQuantityText->SetText(text, 0x20, __FILE__, 0x335);
        _AddCostInfo(info, type == 9 ? 1 : 2, strings->GetString(BlHash("purchase_option_buy")));
        break;
    case 11:
    case 12: {
        layout(type == 11 ? "layout_11" : "layout_12", play);
        // port: no store to send the player to on the earn-only ports
        if (PortConfig_RealMoneyStore())
            enable(type == 11 ? "getmore_cash_btn" : "getmore_gold_btn");
        const char* body = strings->GetString(BlHash("not_enough_currency_body"));
        BlStrPrintf(__FILE__, 0x357, text, 0x204, body, local(type == 11 ? "cash" : "gold"));
        m_pTitleText->SetText(strings->GetString(BlHash("not_enough_currency_title")), 0x80, __FILE__, 0x359);
        m_pTextField->SetText(text, 0x204, __FILE__, 0x35a);
        break;
    }
    case 13:
        layout("layout_10", play);
        enable("getmore_energy_btn");
        m_pTitleText->SetText(strings->GetString(BlHash("no_energy_title")), 0x80, __FILE__, 0x370);
        m_pTextField->SetText(strings->GetString(BlHash("no_energy_body")), 0x204, __FILE__, 0x371);
        break;
    case 14:
        layout("layout_14", play);
        enable("btn_1");
        enable("btn_2");
        L_Label(m_pButton1Text, strings->GetString(BlHash("death_serum_button_safehouse")), 0x37b);
        L_Label(m_pButton2Text, strings->GetString(BlHash("death_serum_button_revive")), 0x37c);
        m_pReviveTexts[2]->SetText(strings->GetString(BlHash("death_serum_option2_text2")), 0x80, __FILE__, 0x37d);
        m_pTitleText->SetText(strings->GetString(BlHash("death_serum_title")), 0x80, __FILE__, 0x37e);
        break;
    case 15:
        layout("layout_13", play);
        enable("btn_1");
        enable("btn_2");
        enable("btn_3");
        L_Label(m_pButton1Text, strings->GetString(BlHash("death_serum_button_safehouse")), 0x388);
        L_Label(m_pButton2Text, strings->GetString(BlHash("death_serum_button_buy1")), 0x389);
        L_Label(m_pButton3Text, strings->GetString(BlHash("death_serum_button_buy3")), 0x38a);
        m_pReviveTexts[2]->SetText(strings->GetString(BlHash("death_no_serum_option2_text1")), 0x80, __FILE__, 0x38c);
        BlStrPrintf(__FILE__, 0x38e, text, 0x80, " #^#RII%u %u", BlHash("mini_gold_icon"), 25);
        m_pGoldCost->SetText(text, 0x20, __FILE__, 0x38f);
        BlStrPrintf(__FILE__, 0x390, text, 0x80, " #^#RII%u %u", BlHash("mini_gold_icon"), 50);
        m_pEnergyCost->SetText(text, 0x20, __FILE__, 0x391);
        m_pTitleText->SetText(strings->GetString(BlHash("death_no_serum_title")), 0x80, __FILE__, 0x392);
        break;
    case 16:
    case 18: {
        u32 eventLayout = BlHash("event_rewards");
        enable("btn_1");
        L_Label(m_pButton1Text, info->option1Text, 0x3a6);
        effects->DisableButton(m_pPopup, BlHash("close_btn"), 1);
        // the rank and score ride in the option 2 and 3 data words.
        BlStrPrintf(__FILE__, 0x3ab, text, 0x20, "%u", static_cast<u32>(reinterpret_cast<uintptr_t>(info->pOption2Data)));
        m_pRankText->SetText(text, 0x20, __FILE__, 0x3ac);
        BlStrPrintf(__FILE__, 0x3ae, text, 0x20, "%u", static_cast<u32>(reinterpret_cast<uintptr_t>(info->pOption3Data)));
        m_pScoreText->SetText(text, 0x20, __FILE__, 0x3af);
        if (info->pItem != nullptr) {
            blRenderManager::Instance()->RegisterBl2DSpriteReplacement(m_pPopup, BlHash("item_marker"), info->pItem);
            BlStrPrintf(__FILE__, 0x3b4, text, 0x20, "%u", info->unknown3B4);
            m_pDescriptionText->SetText(text, 0x20, __FILE__, 0x3b5);
        } else {
            m_pDescriptionText->SetText("", 0x20, __FILE__, 0x3b9);
            m_pPopup->HideBl2DSprite(BlHash("item_description_marker"));
            m_pPopup->HideBl2DSprite(BlHash("item_marker"));
        }
        const f32 scale = 0.5f;
        m_pLargeCurrency = blSceneObject::CreateAsSprite(info->largeCurrencySprite, BlHash("ui.blmt"),
            GetAtlasForDevice("ui.blta"));
        m_pSmallCurrency = blSceneObject::CreateAsSprite(info->smallCurrencySprite, BlHash("ui.blmt"),
            GetAtlasForDevice("ui.blta"));
        L_CurrencyMarker(this, m_pSmallCurrency, "small_currency_marker", scale);
        L_CurrencyMarker(this, m_pLargeCurrency, "large_currency_marker", scale);
        m_pPopup->ColourBl2DSprite(BlHash("flag"), info->flagColour);
        m_pPopup->SetAnimState(play, eventLayout, 0);
        break;
    }
    case 17: {
        layout("level_up_layout", static_cast<blSceneObject::EBl2DAnim_State>(2));
        static const char* const kSkill[5] = {"health_btn_popup", "energy_btn_popup", "luck_btn_popup",
            "attack_btn_popup", "reset_btn"};
        for (u32 i = 0; i < 5; i++)
            enable(kSkill[i]);
        m_pTitleText->SetText(strings->GetString(BlHash("skill_point_title_lvlup")), 0x80, __FILE__, 0x3ec);
        _AddLvlInfo(info);
        break;
    }
    case 19: {
        layout("create_team", play);
        m_pTitleText->SetText(strings->GetString(BlHash("create_team_popup_title")), 0x80, __FILE__, 0x3f4);
        if (info->option1Text[0] != '\0') {
            enable("btn_1");
            L_Label(m_pButton1Text, info->option1Text, 0x3f9);
        }
        if (info->option2Text[0] != '\0') {
            enable("btn_2");
            L_Label(m_pButton2Text, info->option2Text, 0x3ff);
        }
        m_pTeamNameText->SetText("", 0x80, __FILE__, 0x403);
        bl2dSceneSpriteEvent event;
        BlMemZero(&event, sizeof(event));
        TeamIconOptionSwitch(&event);
        event.m_sprite = BlHash("open_box");
        TeamPermissionSwitch(&event);
        break;
    }
    case 20: {
        // the daily reward popup.
        const char* welcome = info->firstLogin != 0 ? "dailyrewards_welcome" : "dailyrewards_welcome_back";
        m_pTitleText->SetText(local(strings->GetString(BlHash(welcome))), 0x80, __FILE__, 0x415);
        if (info->canCollect != 0) {
            layout("daily_rewards", play);
            BlStrPrintf(__FILE__, 0x422, text, 0x80, local(strings->GetString(BlHash("dailyrewards_your_rewards"))));
            m_pDailyTexts[2]->SetColour(0xffffffff, 0xffffffff);
        } else {
            layout("daily_rewards", static_cast<blSceneObject::EBl2DAnim_State>(2));
            BlStrPrintf(__FILE__, 0x42a, text, 0x80, local(strings->GetString(BlHash("dailyrewards_time_remaining"))),
                info->secondsToReward);
            m_pDailyTexts[2]->SetColour(BlColour_FromHexString("ffd953"), 0xffffffff);
        }
        m_pDailyTexts[0]->SetText(local(info->newsTitle), 0x80, __FILE__, 0x42e);
        m_pDailyTexts[1]->SetText(local(info->newsText), 0x100, __FILE__, 0x42f);
        m_pDailyTexts[2]->SetText(text, 0x80, __FILE__, 0x430);
        m_pDailyTexts[3]->SetText(local(info->rewardText[0]), 0x20, __FILE__, 0x431);
        m_pDailyTexts[4]->SetText(local(info->rewardText[1]), 0x20, __FILE__, 0x432);
        m_pDailyTexts[5]->SetText(local(info->rewardText[2]), 0x20, __FILE__, 0x433);
        blRenderManager::Instance()->RegisterBl2DSpriteReplacement(m_pPopup, BlHash("item_marker_1"), info->pRewardIcons[0]);
        blRenderManager::Instance()->RegisterBl2DSpriteReplacement(m_pPopup, BlHash("item_marker_2"), info->pRewardIcons[1]);
        blRenderManager::Instance()->RegisterBl2DSpriteReplacement(m_pPopup, BlHash("item_marker_3"), info->pRewardIcons[2]);
        if (info->canCollect != 0) {
            L_Label(m_pButton2Text, local(strings->GetString(BlHash("dailyrewards_collect"))), 0x43c);
            enable("btn_2");
            effects->DisableButton(m_pPopup, BlHash("close_btn"), 1);
        }
        int device = BlGetDeviceType();
        if (device == 0 || device == 1 || device == 2 || device == 3)
            m_pPopup->SetPosition(width * 0.5f, height * 0.5f + 42.0f);
        break;
    }
    default:
        layout("layout_1", play);
        m_pTitleText->SetText("Invalid", 0x80, __FILE__, 0x46b);
        m_pTextField->SetText("This popup is has an invalid type!", 0x204, __FILE__, 0x46c);
        break;
    }
    m_pPopup->SetVisible(1);
    m_pPopup->SetAlpha(0.0f);
    m_pPopup->SetScale(0.8f, 0.8f);
    blTweener::Instance()
        ->AddTween(m_pPopup, 0x96, blTweener::kTweenProgressLinear)
        ->TweenAlpha(1.0f)
        ->TweenScaleX(1.1f)
        ->TweenScaleY(1.1f)
        ->WithCallback(this, &blPopup::TweenPhase2, nullptr);
    IGame::GetGrandParent()->GetNode()->AddChild(m_pPopup);
    blEventManager::Instance()->PushExclusivetouch(m_pPopup->GetUniqueID());
}

// 000e3c8c: a touch on the text field opens the keyboard (18 characters) and points it at the field marker.
void blPopup::OnTeamNameFieldFocused(blEvent* event)
{
    blKeyboardManager* keyboard = blKeyboardManager::Instance();
    bool open = static_cast<bl2dSceneSpriteEvent*>(event)->m_sprite == BlHash("text_field") &&
        keyboard->IsKeyboardShowing() == 0;
    if (!open)
        return;
    keyboard->AddEventCallback(kBlEventKeyboardDismissed, this, &blPopup::TeamNameKeyboardDismissed, nullptr);
    keyboard->ShowKeyboard(static_cast<blKeyboardType>(0), 0x12, nullptr, nullptr);
    blKeyboardEvent marker(0x516);
    marker.m_type = 0x516;
    marker.sprite = BlHash("text_field_marker");
    marker.pObject = m_pPopup;
    marker.colour = 0xff000000;
    marker.unknownA0 = 4;
    keyboard->RaiseEvent(&marker);
}

// 000e3564: the arrows step the two colours, the symbol and the shield through ten choices each; the picks colour
// the preview and are kept in the team info. any other sprite but 0 does nothing.
void blPopup::TeamIconOptionSwitch(blEvent* event)
{
    static const char* const kArrows[4][2] = {{"left_arrow_colour1", "right_arrow_colour1"},
        {"left_arrow_colour2", "right_arrow_colour2"}, {"left_arrow_symbol", "right_arrow_symbol"},
        {"left_arrow_symbol_bg", "right_arrow_symbol_bg"}};
    blRenderManager* renderManager = blRenderManager::Instance();
    int& colour1 = m_teamChoice[0];
    int& colour2 = m_teamChoice[1];
    int& symbol = m_teamChoice[2];
    int& shield = m_teamChoice[3];
    char text[128];
    BlMemZero(text, 0x80);
    u32 sprite = static_cast<bl2dSceneSpriteEvent*>(event)->m_sprite;
    bool handled = false;
    for (u32 i = 0; i < 4 && !handled; i++) {
        int& choice = m_teamChoice[i];
        if (sprite == BlHash(kArrows[i][0])) {
            if (choice == 0)
                choice = 9;
            else
                choice = choice - 1;
            choice = choice % 10;
            handled = true;
        } else if (sprite == BlHash(kArrows[i][1])) {
            choice = (choice + 1) % 10;
            handled = true;
        }
    }
    if (!handled && sprite != 0)
        return;
    BlStrPrintf(__FILE__, 0x556, text, 0x80, "%d / %u", colour1 + 1, 10);
    m_teamIndexTexts[0]->SetText(text, 0x80, __FILE__, 0x557);
    BlStrPrintf(__FILE__, 0x559, text, 0x80, "%d / %u", colour2 + 1, 10);
    m_teamIndexTexts[1]->SetText(text, 0x80, __FILE__, 0x55a);
    BlStrPrintf(__FILE__, 0x55c, text, 0x80, "%d / %u", symbol + 1, 10);
    m_teamIndexTexts[2]->SetText(text, 0x80, __FILE__, 0x55d);
    BlStrPrintf(__FILE__, 0x55f, text, 0x80, "%d / %u", shield + 1, 10);
    m_teamIndexTexts[3]->SetText(text, 0x80, __FILE__, 0x560);
    m_pPopup->ColourBl2DSprite(BlHash("colour_circle1"), kTeamColours[colour1]);
    m_pPopup->ColourBl2DSprite(BlHash("colour_circle2"), kTeamColours[colour2]);
    m_pPopup->ColourBl2DSprite(BlHash("team_symbol"), kTeamColours[colour1]);
    m_pPopup->ColourBl2DSprite(BlHash("team_symbol_bg"), kTeamColours[colour2]);
    m_pPopup->ColourBl2DSprite(BlHash("team_symbol_whole_fg"), kTeamColours[colour1]);
    m_pPopup->ColourBl2DSprite(BlHash("team_symbol_whole_bg"), kTeamColours[colour2]);
    m_teamSymbols[symbol]->SetColour(kTeamColours[colour1], 0xffffffff);
    m_teamShields[shield]->SetColour(kTeamColours[colour2], 0xffffffff);
    renderManager->RegisterBl2DSpriteReplacement(m_pPopup, BlHash("team_symbol"), m_teamSymbols[symbol]);
    renderManager->RegisterBl2DSpriteReplacement(m_pPopup, BlHash("team_symbol_bg"), m_teamShields[shield]);
    renderManager->RegisterBl2DSpriteReplacement(m_pPopup, BlHash("team_symbol_whole_fg"), m_teamSymbols[symbol]);
    renderManager->RegisterBl2DSpriteReplacement(m_pPopup, BlHash("team_symbol_whole_bg"), m_teamShields[shield]);
    m_teamInfo.bgColour = kTeamColours[colour2];
    m_teamInfo.fgColour = kTeamColours[colour1];
    L_BlStrCpy(m_teamInfo.fgIcon, kTeamFGIcons[symbol], 0x80, __FILE__, 0x57b);
    L_BlStrCpy(m_teamInfo.bgIcon, kTeamBGIcons[shield], 0x80, __FILE__, 0x57c);
}

// 000dce3c
void blPopup::LevelUpInformation::Update()
{
    blPopup::Instance()->UpdateSkillPoints(this);
    if (unknown1C == 0)
        blPopup::Instance()->EnableSkillButtons();
}

// 000e00b8
void blPopup::_AddLvlInfo(const PopUpInformation* info)
{
    static_cast<LevelUpInformation*>(info->pOption1Data)->Update();
}

// 000e405c: the second half of the open animation, back to full size.
void blPopup::TweenPhase2(blEvent*)
{
    blTweener::Instance()->AddTween(m_pPopup, 0x32, blTweener::kTweenProgressLinear)->TweenScaleX(1.0f)->TweenScaleY(1.0f);
}

// 000e47bc: popup type 0x15 copies the text field into the caller's buffer first.
void blPopup::OnOption1Pressed(blEvent* event)
{
    if (m_pCurrent->type == 0x15 && m_pCurrent->pTextBuffer != nullptr)
        L_BlStrCpy(m_pCurrent->pTextBuffer, m_pTextField->GetText(), 0x80, __FILE__, 0x67e);
    if (m_pCurrent->option1Callback.Exists()) {
        event->m_pUserData = m_pCurrent->pOption1Data;
        m_pCurrent->option1Callback.Call(event);
    }
    HidePopup();
}

// 000e4870
void blPopup::OnOption2Pressed(blEvent* event)
{
    if (m_pCurrent->option2Callback.Exists()) {
        event->m_pUserData = m_pCurrent->pOption2Data;
        m_pCurrent->option2Callback.Call(event);
    }
    HidePopup();
}

// 000e48d0
void blPopup::OnOption3Pressed(blEvent* event)
{
    if (m_pCurrent->option3Callback.Exists()) {
        event->m_pUserData = m_pCurrent->pOption3Data;
        m_pCurrent->option3Callback.Call(event);
    }
    HidePopup();
}

// 000e4b78: the popup takes touches once its animation (300) ends; a level up popup with its flag clear closes.
void blPopup::OnAnimationEnd(blEvent*)
{
    m_pPopup->SetTouchable(1);
    m_pPopup->RemoveEventCallback(300, this, &blPopup::OnAnimationEnd);
    if (m_pCurrent->pOption1Data != nullptr && static_cast<LevelUpInformation*>(m_pCurrent->pOption1Data)->unknown1C == 0)
        HidePopup();
}

// 000e4bec
void* blPopup::GetTeamInfoPtr()
{
    return &m_teamInfo;
}

// 000e4da4
void blPopup::OnGameExitConfirm(blEvent*)
{
    BlQuitGame();
}

// 000e3d90
void blPopup::KeyboardInputChanged(blEvent*)
{
    m_pTextField->SetText(blKeyboardManager::Instance()->GetLastKeyboardText(), 0x100, __FILE__, 0x59f);
}

// the four stat buttons of the level up popup.
static const char* const kSkillGrey[4] = {"energy_btn_grey", "attack_btn_grey", "health_btn_grey", "luck_btn_grey"};
static const char* const kSkillButton[4] = {"energy_btn_popup", "attack_btn_popup", "health_btn_popup", "luck_btn_popup"};

// 000e41e8: greys the stats at the cap (or all with no points left) and fills in the numbers.
void blPopup::UpdateSkillPoints(LevelUpInformation* info)
{
    blEffectManager* effects = blEffectManager::Instance();
    EnableSkillButtons();
    if (info->unknown1C == 0) {
        for (u32 i = 0; i < 4; i++)
            m_pPopup->ShowBl2DSprite(BlHash(kSkillGrey[i]), 0);
        for (u32 i = 0; i < 4; i++)
            effects->DisableButton(BlHash(kSkillButton[i]), 1);
    } else {
        if (info->maxLevel <= info->attack) {
            m_pPopup->ShowBl2DSprite(BlHash("attack_btn_grey"), 0);
            effects->DisableButton(BlHash("attack_btn_popup"), 1);
        }
        if (info->maxLevel <= info->energy) {
            m_pPopup->ShowBl2DSprite(BlHash("energy_btn_grey"), 0);
            effects->DisableButton(BlHash("energy_btn_popup"), 1);
        }
        if (info->maxLevel <= info->health) {
            m_pPopup->ShowBl2DSprite(BlHash("health_btn_grey"), 0);
            effects->DisableButton(BlHash("health_btn_popup"), 1);
        }
        if (info->maxLevel <= info->luck) {
            m_pPopup->ShowBl2DSprite(BlHash("luck_btn_grey"), 0);
            effects->DisableButton(BlHash("luck_btn_popup"), 1);
        }
    }
    BlStrPrintf(__FILE__, 0x641, m_pAttackText->GetFontInfo()->pText, 0x20, "%d", info->attack);
    BlStrPrintf(__FILE__, 0x642, m_pHealthText->GetFontInfo()->pText, 0x20, "%d", info->health);
    BlStrPrintf(__FILE__, 0x643, m_pLuckText->GetFontInfo()->pText, 0x20, "%d", info->luck);
    BlStrPrintf(__FILE__, 0x644, m_pEnergyText->GetFontInfo()->pText, 0x20, "%d", info->energy);
    BlStrPrintf(__FILE__, 0x645, m_pPointsText->GetFontInfo()->pText, 0x20,
        blStringManager::Instance()->GetLocalizedString("points: %d", 0x81), info->unknown1C);
    char cost[128];
    BlStrPrintf(__FILE__, 0x648, cost, 0x80, "");
    BlStrPrintf(__FILE__, 0x649, cost, 0x80, " #^#RII%u %u", BlHash("mini_gold_icon"), info->cost);
    BlStrPrintf(__FILE__, 0x64a, m_pCostText->GetFontInfo()->pText, 0x20, "%s", cost);
}

// 000e45ec
void blPopup::EnableSkillButtons()
{
    blEffectManager* effects = blEffectManager::Instance();
    for (u32 i = 0; i < 4; i++)
        m_pPopup->HideBl2DSprite(BlHash(kSkillGrey[i]));
    for (u32 i = 0; i < 4; i++)
        effects->EnableButton(BlHash(kSkillButton[i]));
}

// 000e46d8: a release on option button 1 or 2 calls its callback; the popup closes and the root takes only this
// event.
void blPopup::OnButtonTouched(blEvent* event)
{
    if (event->m_type != 0x65)
        return;
    if (event->m_pSender == m_pOption1Button && m_pCurrent->option1Callback.Exists()) {
        event->m_pUserData = m_pCurrent->pOption1Data;
        m_pCurrent->option1Callback.Call(event);
    } else if (event->m_pSender == m_pOption2Button && m_pCurrent->option2Callback.Exists()) {
        event->m_pUserData = m_pCurrent->pOption2Data;
        m_pCurrent->option2Callback.Call(event);
    }
    HidePopup();
    IGame::GetGrandParent()->BreakOnFirstEvent();
}

// 000e4990: the chosen stat (0 attack, 1 energy, 2 health, 3 luck) plays its animation; the popup takes touches
// again when the layout animation ends.
void blPopup::OnSkillSelect(blEvent* event)
{
    static const char* const kSkillAnim[4] = {"attack_anim", "energy_anim", "health_anim", "luck_anim"};
    m_pPopup->HideBl2DSprite(BlHash("energy_anim"));
    m_pPopup->HideBl2DSprite(BlHash("attack_anim"));
    m_pPopup->HideBl2DSprite(BlHash("health_anim"));
    m_pPopup->HideBl2DSprite(BlHash("luck_anim"));
    m_pPopup->SetTouchable(0);
    u32 skill = static_cast<u32>(reinterpret_cast<uintptr_t>(event->m_pUserData));
    if (m_pCurrent->option1Callback.Exists())
        m_pCurrent->option1Callback.Call(event);
    blSoundManager::Instance()->Play(BlHash("ZAMF_SkillPoint.wav"), 0, 1);
    if (skill <= 3)
        m_pPopup->ShowBl2DSprite(BlHash(kSkillAnim[skill]), 0);
    m_pPopup->SetAnimState(blSceneObject::kBl2DAnimState0, BlHash("level_up_layout"), 0);
    m_pPopup->AddEventCallback(300, this, &blPopup::OnAnimationEnd, event->m_pUserData);
}

// 000e4bfc: back closes the shown popup (1), or asks to quit.
int blPopup::HandleBackKey(int askToQuit)
{
    if (askToQuit == 0) {
        if (IsActive() != 0) {
            blEvent event(0, m_pPopup);
            OnClosePressed(&event);
            return 1;
        }
        return 0;
    }
    blStringManager* strings = blStringManager::Instance();
    PopUpInformation info;
    L_BlStrCpy(info.title, strings->GetLocalizedString("Quit The Game", 0x81), 0x80, __FILE__, 0x6f6);
    L_BlStrCpy(info.text, strings->GetLocalizedString("Are you sure you want to quit the game?", 0x81), 0x204,
        __FILE__, 0x6f7);
    L_BlStrCpy(info.option1Text, strings->GetLocalizedString("Quit", 0x81), 0x80, __FILE__, 0x6f8);
    SetOption1Callback(&info, this, &blPopup::OnGameExitConfirm, nullptr);
    ShowPopup(static_cast<EPopUpType>(1), &info);
    return 0;
}

// 000e3dcc: an empty text, or one starting with a space or '<', puts back the old text (the event's user data).
void blPopup::KeyboardDismissed(blEvent* event)
{
    const char* text = blKeyboardManager::Instance()->GetLastKeyboardText();
    blKeyboardManager::Instance()->RemoveEventCallback(kBlEventKeyboardTextChanged, this, &blPopup::KeyboardInputChanged);
    blKeyboardManager::Instance()->RemoveEventCallback(kBlEventKeyboardDismissed, this, &blPopup::KeyboardDismissed);
    const char* previous = static_cast<const char*>(event->m_pUserData);
    bool valid = BlStrCmp(text, "") != 0 && BlStrnCmp(text, " ", 1) != 0 && BlStrnCmp(text, "<", 1) != 0;
    if (valid)
        m_pTextField->SetText(text, 0x100, __FILE__, 0x5b1);
    else
        m_pTextField->SetText(previous, 0x100, __FILE__, 0x5b5);
}

// 000e3ee8: the name goes in the team info and shows in black over the field marker.
void blPopup::TeamNameKeyboardDismissed(blEvent*)
{
    const char* text = blKeyboardManager::Instance()->GetLastKeyboardText();
    blKeyboardManager::Instance()->RemoveEventCallback(kBlEventKeyboardDismissed, this, &blPopup::TeamNameKeyboardDismissed);
    L_BlStrCpy(m_teamInfo.name, text, 0x12, __FILE__, 0x5c2);
    m_pTeamNameText->SetText(text, 0x100, __FILE__, 0x5c4);
    m_pTeamNameText->SetColour(0xff000000, 0xffffffff);
    blRenderManager::Instance()->RegisterBl2DSpriteReplacement(m_pPopup, BlHash("text_field_marker"), m_pTeamNameText);
}

// 000e332c: the three permission boxes act as radio buttons.
void blPopup::TeamPermissionSwitch(blEvent* event)
{
    static const char* const kBoxes[3][2] = {{"open_box", "open_box_active"},
        {"invite_only_box", "invite_only_box_active"}, {"closed_box", "closed_box_active"}};
    u32 sprite = static_cast<bl2dSceneSpriteEvent*>(event)->m_sprite;
    for (u32 i = 0; i < 3; i++) {
        if (sprite != BlHash(kBoxes[i][0]) && sprite != BlHash(kBoxes[i][1]))
            continue;
        m_pPopup->HideBl2DSprite(BlHash("open_box_active"));
        m_pPopup->HideBl2DSprite(BlHash("invite_only_box_active"));
        m_pPopup->HideBl2DSprite(BlHash("closed_box_active"));
        m_pPopup->ShowBl2DSprite(BlHash(kBoxes[i][1]), 0);
        m_teamInfo.permission = i;
        return;
    }
}

// a text object for the team creation popup.
static blSceneObject* L_TeamText(const char* id, const char* text, u32 font, u32 material, blTextAlign align, u32 line)
{
    return blSceneObject::CreateAsFont(BlHash(id), text, font, material, 0x80, align, 1, __FILE__, line);
}

// 000e2b34: the labels and pickers of the team creation popup, as replacements of its 2d scene's markers.
void blPopup::SetupTeamCreationPopupElements(u32 spriteMaterial, u32 spriteAtlas, u32 titleFont, u32 font,
    u32 fontMaterial)
{
    blStringManager* strings = blStringManager::Instance();
    blRenderManager* renderManager = blRenderManager::Instance();
    const blTextAlign centre = static_cast<blTextAlign>(2);
    m_pTeamNameLabel = L_TeamText("createteam:teamnamelabel", strings->GetString(BlHash("create_team_popup_teamname")),
        titleFont, fontMaterial, centre, 0x4b1);
    m_pTeamNameText = L_TeamText("createteam:teamnamelabel", "", font, fontMaterial, static_cast<blTextAlign>(0), 0x4b4);
    m_pOpenText = L_TeamText("createteam:opentext", strings->GetString(BlHash("create_team_popup_open")), font,
        fontMaterial, centre, 0x4b7);
    m_pInviteText = L_TeamText("createteam:invitetext", strings->GetString(BlHash("create_team_popup_invite")), font,
        fontMaterial, centre, 0x4ba);
    m_pClosedText = L_TeamText("createteam:closedtext", strings->GetString(BlHash("create_team_popup_closed")), font,
        fontMaterial, centre, 0x4bd);
    m_pSymbolText = L_TeamText("createteam:createteambuttontext",
        strings->GetString(BlHash("create_team_popup_symbol")), font, fontMaterial, centre, 0x4c0);
    m_teamIndexTexts[0] = L_TeamText("createteam:countertext1", "", font, fontMaterial, centre, 0x4c2);
    m_teamIndexTexts[1] = L_TeamText("createteam:countertext2", "", font, fontMaterial, centre, 0x4c3);
    m_teamIndexTexts[2] = L_TeamText("createteam:countertext3", "", font, fontMaterial, centre, 0x4c4);
    m_teamIndexTexts[3] = L_TeamText("createteam:countertext4", "", font, fontMaterial, centre, 0x4c5);
    renderManager->RegisterBl2DSpriteReplacement(m_pPopup, BlHash("team_name_text"), m_pTeamNameLabel);
    renderManager->RegisterBl2DSpriteReplacement(m_pPopup, BlHash("text_field_marker"), m_pTeamNameText);
    renderManager->RegisterBl2DSpriteReplacement(m_pPopup, BlHash("open_text"), m_pOpenText);
    renderManager->RegisterBl2DSpriteReplacement(m_pPopup, BlHash("invite_only_text"), m_pInviteText);
    renderManager->RegisterBl2DSpriteReplacement(m_pPopup, BlHash("closed_text"), m_pClosedText);
    renderManager->RegisterBl2DSpriteReplacement(m_pPopup, BlHash("create_team_symbol_text"), m_pSymbolText);
    renderManager->RegisterBl2DSpriteReplacement(m_pPopup, BlHash("colour1_text"), m_teamIndexTexts[0]);
    renderManager->RegisterBl2DSpriteReplacement(m_pPopup, BlHash("colour2_text"), m_teamIndexTexts[1]);
    renderManager->RegisterBl2DSpriteReplacement(m_pPopup, BlHash("symbol_text"), m_teamIndexTexts[2]);
    renderManager->RegisterBl2DSpriteReplacement(m_pPopup, BlHash("symbol_bg_text"), m_teamIndexTexts[3]);
    m_pPopup->AddEventCallback(500, this, &blPopup::OnTeamNameFieldFocused, nullptr);
    for (u32 i = 0; i < 10; i++) {
        m_teamShields[i] = blSceneObject::CreateAsSprite(BlHash(kTeamBGIcons[i]), spriteMaterial, spriteAtlas);
        m_teamShields[i]->SetPosition(m_teamShields[i]->GetWidth() * 0.5f, m_teamShields[i]->GetHeight() * 0.5f);
        m_teamShields[i]->FlipY();
    }
    for (u32 i = 0; i < 10; i++) {
        m_teamSymbols[i] = blSceneObject::CreateAsSprite(BlHash(kTeamFGIcons[i]), spriteMaterial, spriteAtlas);
        m_teamSymbols[i]->SetPosition(m_teamSymbols[i]->GetWidth() * 0.5f, m_teamSymbols[i]->GetHeight() * 0.5f);
        m_teamSymbols[i]->FlipY();
    }
    m_pPopup->AddEventCallback(500, this, &blPopup::TeamPermissionSwitch, nullptr);
    m_pPopup->AddEventCallback(500, this, &blPopup::TeamIconOptionSwitch, nullptr);
}

// shows one bonus row (its icon, text and backing) with the value in that row's text.
static void L_ShowBonus(blPopup* popup, const char* icon, u32 row, u32 value, u32 size, const u32* lines)
{
    char text[128];
    BlStrPrintf(__FILE__, 0x1cd, text, 0x80, icon, row);
    popup->m_pPopup->ShowBl2DSprite(BlHash(text), 0);
    BlStrPrintf(__FILE__, 0x1cf, text, 0x80, "%u", value);
    popup->m_pBonusTexts[row - 1]->SetText(text, size, __FILE__, lines[row - 1]);
    BlStrPrintf(__FILE__, 0x1d2, text, 0x80, "bonus_text_%u", row);
    popup->m_pPopup->ShowBl2DSprite(BlHash(text), 0);
    BlStrPrintf(__FILE__, 0x1d4, text, 0x80, "bonus_backing_%u", row);
    popup->m_pPopup->ShowBl2DSprite(BlHash(text), 0);
}

// 000df934: the item's bonuses fill the rows in the order attack, health, energy, luck.
void blPopup::_AddStatInfo(const PopUpInformation* info)
{
    char text[128];
    for (int i = 1; i < 5; i++) {
        BlStrPrintf(__FILE__, 0x1bd, text, 0x80, "bonus_attack_%u", i);
        m_pPopup->HideBl2DSprite(BlHash(text));
        BlStrPrintf(__FILE__, 0x1bf, text, 0x80, "bonus_luck_%u", i);
        m_pPopup->HideBl2DSprite(BlHash(text));
        BlStrPrintf(__FILE__, 0x1c1, text, 0x80, "bonus_health_%u", i);
        m_pPopup->HideBl2DSprite(BlHash(text));
        BlStrPrintf(__FILE__, 0x1c3, text, 0x80, "bonus_energy_%u", i);
        m_pPopup->HideBl2DSprite(BlHash(text));
        BlStrPrintf(__FILE__, 0x1c5, text, 0x80, "bonus_text_%u", i);
        m_pPopup->HideBl2DSprite(BlHash(text));
        BlStrPrintf(__FILE__, 0x1c7, text, 0x80, "bonus_backing_%u", i);
        m_pPopup->HideBl2DSprite(BlHash(text));
    }
    static const u32 kAttackLines[4] = {0x1d0, 0x1d0, 0x1d0, 0x1d0};
    static const u32 kHealthLines[4] = {0x1e2, 0x1e0, 0x1e2, 0x1e2};
    static const u32 kEnergyLines[4] = {0x1f4, 0x1f2, 0x1f0, 0x1f4};
    static const u32 kLuckLines[4] = {0x208, 0x206, 0x204, 0x202};
    u32 row = 1;
    if (info->bonusAttack != 0) {
        L_ShowBonus(this, "bonus_attack_%u", 1, info->bonusAttack, 0x20, kAttackLines);
        row = 2;
    }
    if (info->bonusHealth != 0) {
        L_ShowBonus(this, "bonus_health_%u", row, info->bonusHealth, 0x20, kHealthLines);
        row++;
    }
    if (info->bonusEnergy != 0) {
        L_ShowBonus(this, "bonus_energy_%u", row, info->bonusEnergy, 0x80, kEnergyLines);
        row++;
    }
    if (info->bonusLuck != 0)
        L_ShowBonus(this, "bonus_luck_%u", row, info->bonusLuck, 0x80, kLuckLines);
    BlStrPrintf(__FILE__, 0x210, text, 0x80, "%u", info->unknown3B4);
    m_pLevelText->SetText(text, 0x80, __FILE__, 0x211);
    BlStrPrintf(__FILE__, 0x212, text, 0x80, "%u", info->unknown3B0);
    m_pAttackValueText->SetText(text, 0x80, __FILE__, 0x213);
}

// one price on a buy button: energy on button 3, gold on button 2, cash on button 1. a free gold or cash price
// shows just the icon and leaves the button as it is.
static void L_AddCost(blPopup* popup, u32 currency, int cost, const char* label, bool freeGold)
{
    blEffectManager* effects = blEffectManager::Instance();
    char text[128];
    if (currency == BlHash("energy") && cost > 0) {
        BlStrPrintf(__FILE__, 0x16f, text, 0x80, " #^#RII%u %u ", BlHash("mini_energy_icon"), cost);
        effects->EnableButton(popup->m_pPopup, BlHash("btn_3"));
        popup->m_pButton3Text->SetText(label, 0x20, __FILE__, 0x172);
        popup->m_pEnergyCost->SetText(text, 0x80, __FILE__, 0x173);
    } else if (currency == BlHash("gold") && (freeGold || cost > 0)) {
        if (cost < 1) {
            BlStrPrintf(__FILE__, 0x17c, text, 0x80, " #^#RII%u", BlHash("mini_gold_icon"));
        } else {
            BlStrPrintf(__FILE__, 0x178, text, 0x80, " #^#RII%u %u", BlHash("mini_gold_icon"), cost);
            effects->EnableButton(popup->m_pPopup, BlHash("btn_2"));
        }
        popup->m_pButton2Text->SetText(label, 0x20, __FILE__, 0x17f);
        popup->m_pGoldCost->SetText(text, 0x80, __FILE__, 0x180);
    } else if (currency == BlHash("cash")) {
        if (cost < 1) {
            BlStrPrintf(__FILE__, 0x189, text, 0x80, " #^#RII%u", BlHash("mini_cash_icon"));
        } else {
            BlStrPrintf(__FILE__, 0x185, text, 0x80, " #^#RII%u %u", BlHash("mini_cash_icon"), cost);
            effects->EnableButton(popup->m_pPopup, BlHash("btn_1"));
        }
        popup->m_pButton1Text->SetText(label, 0x20, __FILE__, 0x18c);
        popup->m_pCashCost->SetText(text, 0x80, __FILE__, 0x18d);
    }
}

// 000dee40: the buy buttons. with no cost list the one price goes on button 2, coloured by currency; otherwise
// one or two prices go on their currency's button. option texts replace the button labels.
void blPopup::_AddCostInfo(const PopUpInformation* info, u32 costs, const char* label)
{
    blEffectManager* effects = blEffectManager::Instance();
    m_pButton3Text->SetText("", 0x20, __FILE__, 0x13b);
    m_pEnergyCost->SetText("", 0x20, __FILE__, 0x13c);
    m_pButton2Text->SetText("", 0x20, __FILE__, 0x13d);
    m_pGoldCost->SetText("", 0x20, __FILE__, 0x13e);
    m_pButton1Text->SetText("", 0x20, __FILE__, 0x13f);
    m_pCashCost->SetText("", 0x20, __FILE__, 0x140);
    m_pPopup->ColourBl2DSprite(BlHash("btn_2"), 0xffffffff);
    m_pPopup->ColourBl2DSprite(BlHash("btn_2_down"), 0xffffffff);
    if (costs == 0) {
        static const char* const kIcons[3] = {"mini_energy_icon", "mini_gold_icon", "mini_cash_icon"};
        static const char* const kCurrencies[3] = {"energy", "gold", "cash"};
        static const char* const kColours[3] = {"29a5fe", "dfa829", "33cbab"};
        static const char* const kFormats[3] = {" #^#RII%u %u ", " #^#RII%u %u", " #^#RII%u %u"};
        static const u32 kSizes[3] = {0x80, 0x80, 0x20};
        for (u32 i = 0; i < 3; i++) {
            if (info->currency1 != BlHash(kCurrencies[i]) || info->cost1 <= 0)
                continue;
            char text[128];
            BlStrPrintf(__FILE__, 0x147, text, 0x80, kFormats[i], BlHash(kIcons[i]), info->cost1);
            effects->EnableButton(m_pPopup, BlHash("btn_2"));
            m_pButton2Text->SetText(label, 0x20, __FILE__, 0x14a);
            m_pGoldCost->SetText(text, kSizes[i], __FILE__, 0x14b);
            m_pPopup->ColourBl2DSprite(BlHash("btn_2"), BlColour_FromHexString(kColours[i]));
            m_pPopup->ColourBl2DSprite(BlHash("btn_2_down"), BlColour_FromHexString(kColours[i]));
            break;
        }
    } else {
        L_AddCost(this, info->currency1, info->cost1, label, true);
        if (costs > 1)
            L_AddCost(this, info->currency2, info->cost2, label, false);
    }
    if (info->option1Text[0] != '\0')
        m_pButton1Text->SetText(info->option1Text, 0x20, __FILE__, 0x1af);
    if (info->option2Text[0] != '\0')
        m_pButton2Text->SetText(info->option2Text, 0x20, __FILE__, 0x1b1);
}

// a text object of the popup: id, text, font, material, size, align, unknown, line.
static blSceneObject* L_PopupText(const char* id, const char* text, u32 font, u32 material, u32 size, u32 align,
    u32 unknown, u32 line)
{
    return blSceneObject::CreateAsFont(BlHash(id), text, font, material, size, static_cast<blTextAlign>(align), unknown,
        __FILE__, line);
}

// 000dcf14: builds the one popup scene with all its texts and buttons, centred on screen and hidden.
void blPopup::Init(const char* scene, const char*, u32 unknown, u32 atlas, u32 titleFont, u32 font, u32,
    u32 fontMaterial, u32 batch)
{
    blStringManager* strings = blStringManager::Instance();
    blEffectManager* effects = blEffectManager::Instance();
    blRenderManager* renderManager = blRenderManager::Instance();
    m_pPopup = blSceneObject::CreateAsBl2D(scene, unknown, atlas, batch);
    m_popupId = m_pPopup->GetUniqueID();
    m_pPopup->SetRenderDepth(static_cast<blSceneObject::ERenderDepth_Level>(3));
    m_pPopup->ForceToMainRenderer();
    m_pPopup->AdjustBounds(50.0f, 50.0f);
    auto replace = [&](const char* sprite, blSceneObject* object) {
        blRenderManager::Instance()->RegisterBl2DSpriteReplacement(m_pPopup, BlHash(sprite), object);
    };
    m_pCashCost = L_PopupText("Button 1 Cost", "", font, fontMaterial, 0x80, 2, 1, 0x6d);
    m_pGoldCost = L_PopupText("Button 2 Cost", "", font, fontMaterial, 0x80, 2, 1, 0x6e);
    m_pEnergyCost = L_PopupText("Button 3 Cost", "", font, fontMaterial, 0x80, 2, 1, 0x6f);
    replace("btn_1_currency_text", m_pCashCost);
    replace("btn_2_currency_text", m_pGoldCost);
    replace("btn_3_currency_text", m_pEnergyCost);
    m_pButton1Text = L_PopupText("Button 1 Text", "", titleFont, fontMaterial, 0x80, 2, 2, 0x74);
    m_pButton2Text = L_PopupText("Button 2 Text", "", titleFont, fontMaterial, 0x80, 2, 2, 0x75);
    m_pButton3Text = L_PopupText("Button 3 Text", "", titleFont, fontMaterial, 0x80, 2, 2, 0x76);
    replace("btn_1_text", m_pButton1Text);
    replace("btn_2_text", m_pButton2Text);
    replace("btn_3_text", m_pButton3Text);
    m_pUnequipText = L_PopupText("Unequip Text", "", titleFont, fontMaterial, 0x80, 2, 1, 0x7c);
    replace("unequip_text", m_pUnequipText);
    m_pTitleText = L_PopupText("Popup Title Text", "PopUpTitle", titleFont, fontMaterial, 0x80, 2, 1, 0x80);
    m_pTextField = L_PopupText("Popup Body Text", "", font, fontMaterial, 0x204, 2, 0, 0x81);
    m_pItemTitleText = L_PopupText("Item Title Text", "", titleFont, fontMaterial, 0x20, 2, 0, 0x82);
    replace("title_text_marker", m_pTitleText);
    replace("body_text_marker", m_pTextField);
    replace("item_title", m_pItemTitleText);
    m_pQuantityLabel = L_PopupText("Quantity text", blStringManager::Instance()->GetLocalizedString("Quantity", 0x81),
        font, fontMaterial, 0x20, 0, 1, 0x88);
    m_pQuantityText = L_PopupText("Item Quanity", "", font, fontMaterial, 0x20, 2, 1, 0x89);
    replace("quantity_text", m_pQuantityLabel);
    replace("quantity_amount", m_pQuantityText);
    m_pLevelLabel = L_PopupText("Item Level text text", blStringManager::Instance()->GetLocalizedString("Level", 0x81),
        font, fontMaterial, 0x20, 0, 1, 0x8e);
    m_pLevelText = L_PopupText("Item level value text", "", font, fontMaterial, 0x20, 2, 1, 0x8f);
    replace("level_text", m_pLevelLabel);
    replace("level_amount", m_pLevelText);
    m_pAttackValueText = L_PopupText("Attack value text", "", font, fontMaterial, 0x20, 2, 1, 0x94);
    replace("attack_amount", m_pAttackValueText);
    m_pBonusTexts[0] = L_PopupText("Bonus 1 value text", "", font, fontMaterial, 0x20, 2, 1, 0x97);
    m_pBonusTexts[1] = L_PopupText("Bonus 2 value text", "", font, fontMaterial, 0x20, 2, 1, 0x98);
    m_pBonusTexts[2] = L_PopupText("Bonus 3 value text", "", font, fontMaterial, 0x20, 2, 1, 0x99);
    m_pBonusTexts[3] = L_PopupText("Bonus 4 value text", "", font, fontMaterial, 0x20, 2, 1, 0x9a);
    replace("bonus_text_1", m_pBonusTexts[0]);
    replace("bonus_text_2", m_pBonusTexts[1]);
    replace("bonus_text_3", m_pBonusTexts[2]);
    replace("bonus_text_4", m_pBonusTexts[3]);
    m_pReviveTexts[0] = L_PopupText("Camp Revive text 1", strings->GetString(BlHash("death_no_serum_option1_text1")), font,
        fontMaterial, 0x80, 0, 2, 0xa1);
    m_pReviveTexts[1] = L_PopupText("Camp Revive text 2", strings->GetString(BlHash("death_no_serum_option1_text2")), font,
        fontMaterial, 0x80, 0, 3, 0xa2);
    replace("camp_revive_text_1", m_pReviveTexts[0]);
    replace("camp_revive_text_2", m_pReviveTexts[1]);
    m_pReviveTexts[2] = L_PopupText("Syringe 1 revive text 1",
        strings->GetString(BlHash("death_no_serum_option2_text1")), font, fontMaterial, 0x80, 0, 2, 0xa7);
    m_pReviveTexts[3] = L_PopupText("Syringe 1 revive text 2",
        strings->GetString(BlHash("death_no_serum_option2_text2")), font, fontMaterial, 0x80, 0, 3, 0xa8);
    m_pReviveTexts[4] = L_PopupText("Syringe 2 revive text 1",
        strings->GetString(BlHash("death_no_serum_option3_text1")), font, fontMaterial, 0x80, 0, 2, 0xa9);
    m_pReviveTexts[5] = L_PopupText("Syringe 2 revive text 2",
        strings->GetString(BlHash("death_no_serum_option3_text2")), font, fontMaterial, 0x80, 0, 3, 0xaa);
    replace("syringe_revive_text_1", m_pReviveTexts[2]);
    replace("syringe_revive_text_2", m_pReviveTexts[3]);
    replace("syringe2_revive_text_1", m_pReviveTexts[4]);
    replace("syringe2_revive_text_2", m_pReviveTexts[5]);
    m_pAttackText = L_PopupText("attack_amount_marker", "0", font, fontMaterial, 0x20, 2, 1, 0xb1);
    m_pHealthText = L_PopupText("health_amount_marker", "0", font, fontMaterial, 0x20, 2, 1, 0xb2);
    m_pEnergyText = L_PopupText("energy_amount_marker", "0", font, fontMaterial, 0x20, 2, 1, 0xb3);
    m_pLuckText = L_PopupText("luck_amount_marker", "0", font, fontMaterial, 0x20, 2, 1, 0xb4);
    m_pCostText = L_PopupText("reset_currency_marker", "5", font, fontMaterial, 0x20, 2, 1, 0xb5);
    m_pPointsText = L_PopupText("points_text_marker", "Points: 99", font, fontMaterial, 0x20, 0, 1, 0xb6);
    replace("attack_amount_marker", m_pAttackText);
    replace("health_amount_marker", m_pHealthText);
    replace("luck_amount_marker", m_pLuckText);
    replace("energy_amount_marker", m_pEnergyText);
    replace("reset_currency_text", m_pCostText);
    replace("points_text_marker", m_pPointsText);
    blSceneObject* reset = L_PopupText("reset_text", strings->GetString(BlHash("skill_point_reset")), font, fontMaterial,
        0x80, 2, 1, 0xbf);
    replace("reset_text", reset);
    m_pSmallCurrency = nullptr;
    m_pLargeCurrency = nullptr;
    m_pRankText = L_PopupText("popup:rank_text", "", font, fontMaterial, 0x20, 2, 0, 0xc4);
    m_pScoreText = L_PopupText("popup:score_text", "", font, fontMaterial, 0x20, 2, 0, 0xc5);
    m_pDescriptionText = L_PopupText("popup:body_text", "", font, fontMaterial, 0x20, 2, 0, 0xc6);
    replace("rank_text_marker", m_pRankText);
    replace("currency_amount_marker", m_pScoreText);
    replace("item_description_marker", m_pDescriptionText);
    m_pDailyTexts[0] = L_PopupText("Daily Rewards News Title", "", titleFont, fontMaterial, 0x80, 2, 1, 0xcd);
    m_pDailyTexts[1] = L_PopupText("Daily Rewards News Text", "", font, fontMaterial, 0x100, 2, 0, 0xce);
    m_pDailyTexts[2] = L_PopupText("Daily Rewards Reward Title", "", titleFont, fontMaterial, 0x80, 2, 1, 0xcf);
    m_pDailyTexts[3] = L_PopupText("Daily Rewards Day 1", "", titleFont, fontMaterial, 0x80, 2, 1, 0xd0);
    m_pDailyTexts[4] = L_PopupText("Daily Rewards Day 2", "", titleFont, fontMaterial, 0x80, 2, 1, 0xd1);
    m_pDailyTexts[5] = L_PopupText("Daily Rewards Day 3", "", titleFont, fontMaterial, 0x80, 2, 1, 0xd2);
    replace("news_title_text", m_pDailyTexts[0]);
    replace("news_text", m_pDailyTexts[1]);
    replace("reward_title_text", m_pDailyTexts[2]);
    replace("day_1_text", m_pDailyTexts[3]);
    replace("day_2_text", m_pDailyTexts[4]);
    replace("day_3_text", m_pDailyTexts[5]);
    const u32 sound = blEffectManager::kDefaultButtonSound;
    auto button = [&](const char* up, const char* down, void (blPopup::*method)(blEvent*)) {
        effects->MakeButton(m_pPopup, BlHash(up), BlHash(down), this, method, 0, nullptr, 0, 0, sound);
    };
    button("close_btn", "close_btn_down", &blPopup::OnClosePressed);
    button("getmore_cash_btn", "getmore_cash_btn_down", &blPopup::OnOption1Pressed);
    button("getmore_gold_btn", "getmore_gold_btn_down", &blPopup::OnOption1Pressed);
    button("getmore_energy_btn", "getmore_energy_btn_down", &blPopup::OnOption1Pressed);
    effects->DisableButton(m_pPopup, BlHash("getmore_cash_btn"), 1);
    effects->DisableButton(m_pPopup, BlHash("getmore_gold_btn"), 1);
    effects->DisableButton(m_pPopup, BlHash("getmore_energy_btn"), 1);
    button("btn_1", "btn_1_down", &blPopup::OnOption1Pressed);
    button("btn_2", "btn_2_down", &blPopup::OnOption2Pressed);
    button("btn_3", "btn_3_down", &blPopup::OnOption3Pressed);
    button("unequip_btn", "unequip_btn_down", &blPopup::OnOption3Pressed);
    effects->DisableButton(m_pPopup, BlHash("btn_1"), 1);
    effects->DisableButton(m_pPopup, BlHash("btn_2"), 1);
    effects->DisableButton(m_pPopup, BlHash("btn_3"), 1);
    // the skill buttons carry their stat in the user data.
    effects->MakeButton(m_pPopup, BlHash("energy_btn"), BlHash("energy_btn_down"), this, &blPopup::OnSkillSelect,
        BlHash("energy_btn_popup"), reinterpret_cast<void*>(1), 0, 0, sound);
    effects->MakeButton(m_pPopup, BlHash("attack_btn"), BlHash("attack_btn_down"), this, &blPopup::OnSkillSelect,
        BlHash("attack_btn_popup"), reinterpret_cast<void*>(0), 0, 0, sound);
    effects->MakeButton(m_pPopup, BlHash("health_btn"), BlHash("health_btn_down"), this, &blPopup::OnSkillSelect,
        BlHash("health_btn_popup"), reinterpret_cast<void*>(2), 0, 0, sound);
    effects->MakeButton(m_pPopup, BlHash("luck_btn"), BlHash("luck_btn_down"), this, &blPopup::OnSkillSelect,
        BlHash("luck_btn_popup"), reinterpret_cast<void*>(3), 0, 0, sound);
    button("reset_btn", "reset_btn_down", &blPopup::OnOption2Pressed);
    effects->DisableButton(m_pPopup, BlHash("health_btn"), 1);
    effects->DisableButton(m_pPopup, BlHash("energy_btn"), 1);
    effects->DisableButton(m_pPopup, BlHash("luck_btn"), 1);
    effects->DisableButton(m_pPopup, BlHash("attack_btn"), 1);
    effects->DisableButton(m_pPopup, BlHash("reset_btn"), 1);
    static const char* const kHidden[8] = {"energy_anim", "attack_anim", "health_anim", "luck_anim",
        "energy_btn_grey", "attack_btn_grey", "health_btn_grey", "luck_btn_grey"};
    for (u32 i = 0; i < 8; i++)
        m_pPopup->HideBl2DSprite(BlHash(kHidden[i]));
    effects->DisableButton(m_pPopup, BlHash("unequip_btn"), 1);
    SetupTeamCreationPopupElements(BlHash("ui.blmt"), GetAtlasForDevice("ui.blta"), titleFont, font, fontMaterial);
    m_pPopup->FlipY();
    f32 width = static_cast<f32>(BlGraphics_GetScreenWidth());
    f32 height = static_cast<f32>(BlGraphics_GetScreenHeight());
    m_pPopup->SetPosition(width * 0.5f, height * 0.5f);
    m_pCurrent = nullptr;
    blEventManager::Instance()->PushExclusivetouch(m_pPopup->GetUniqueID());
    HidePopup();
    (void)renderManager;
}
