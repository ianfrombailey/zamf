#include "state_summary_event.h"
#include "Decomp.h"
#include "bl_func.h"
#include "bl_graphics.h"
#include "bloo/bl_effectmanager.h"
#include "bloo/bl_gameobject.h"
#include "bloo/bl_objectmanager.h"
#include "bloo/bl_popup.h"
#include "bloo/bl_rendermanager.h"
#include "bloo/bl_scenenode.h"
#include "bloo/bl_sceneobject.h"
#include "bloo/bl_soundmanager.h"
#include "bloo/bl_stringmanager.h"
#include "bloo/bl_timer.h"
#include "bloo/bl_tweener.h"
#include "card_factory.h"
#include "character_base.h"
#include "customization_manager.h"
#include "decorator_player.h"
#include "episode_manager.h"
#include "global.h"
#include "inventory.h"
#include "location_manager.h"
#include "object_factory.h"
#include "bl_teammanager.h"
#include "state_mainmenu.h"
#include "zamf_utilities.h"
#include "zf_multiplayer.h"

// 0026d4ec (0026d490 base object)
SummaryStateEvent::SummaryStateEvent()
{
    m_pScene = nullptr;
    m_pStats = nullptr;
    m_pBar = nullptr;
    m_unknown30 = 0;
    m_buttonPressed = 0;
    m_pTier = nullptr;
    m_unknown58 = 0;
}

// 0026d590 (0026d55c base object)
SummaryStateEvent::~SummaryStateEvent() {}

// 0026d5cc: the summary scenes, the bonus texts and the player on the character marker.
void SummaryStateEvent::SetupScenes()
{
    blRenderManager* render = blSingleton<blRenderManager>::Instance();
    render->ClearTextureAtlas(kZAMF_TemporaryAtlas, 1);
    m_pScene = blSceneObject::CreateAsBl2D("episode_summary.bl2d", kZAMF_DefaultMaterial, kZAMF_TemporaryAtlas, 0);
    IGame::GetGrandParent()->GetNode()->AddChild(m_pScene);
    m_pScene->SetTouchable(1);
    m_pScene->FlipY();
    m_pScene->SetRenderDepth((blSceneObject::ERenderDepth_Level)1);
    m_pScene->SetAnimState((blSceneObject::EBl2DAnim_State)1, BlHash("d_rank_ambient"), 0);
    blVec2 centre = BlRect_GetCenter(BlGraphics_GetScreenRect());
    m_pScene->SetPosition(centre.x, centre.y);
    IGame::SetWorldObject(m_pScene);
    m_pStats = blSceneObject::CreateAsBl2D("episode_summary_stats.bl2d", kZAMF_DefaultMaterial, kZAMF_TemporaryAtlas,
        GetHudSceneBatchLoaderForDevice());
    m_pStats->SetTouchable(1);
    m_pStats->SetRenderDepth((blSceneObject::ERenderDepth_Level)1);
    m_pStats->SetAnimState((blSceneObject::EBl2DAnim_State)1, BlHash("reward_ambient"), 0);
    m_pStats->SetPosition(m_pStats->GetWidth() / 2.0f, m_pStats->GetHeight() / 2.0f);
    m_pStats->QueueAnimation(BlHash("reward_intro"), 0.0f, 1, (blSceneObject::EBl2DAnim_State)0, (u32)-1);
    m_pBar = blSceneObject::CreateAsBl2D("episode_summary_bar.bl2d", kZAMF_DefaultMaterial, kZAMF_TemporaryAtlas,
        GetHudSceneBatchLoaderForDevice());
    m_pBar->SetTouchable(0);
    m_pBar->SetRenderDepth((blSceneObject::ERenderDepth_Level)1);
    m_pBar->SetAnimState((blSceneObject::EBl2DAnim_State)1, BlHash("ambient"), 0);
    m_pBar->SetPosition(-(m_pBar->GetWidth() / 2.0f), 0.0f);
    m_pBar->SetClippingDims(m_pBar->GetWidth() + 4.0f, m_pBar->GetHeight());
    m_pBar->SetClippingOffset(m_pBar->GetWidth() / 2.0f - m_pBar->GetPosition().x, 0.0f);
    m_pBar->SetVisible(1);
    m_pScene->HideBl2DSprite(BlHash("episode_stat_plates"));
    m_pScene->HideBl2DSprite(BlHash("wings"));
    m_pScene->HideBl2DSprite(BlHash("mini_tombs"));
    render->RegisterBl2DSpriteReplacement(m_pScene, BlHash("stats_marker"), m_pStats);
    render->RegisterBl2DSpriteReplacement(m_pScene, BlHash("completion_bar_marker"), m_pBar);
    render->RegisterBl2DSpriteReplacement(m_pScene, BlHash("box_marker"), nullptr);
    blSingleton<blEffectManager>::Instance()->MakeButton(m_pStats, BlHash("main_menu_btn"), BlHash("main_menu_btn_down"),
        this, &SummaryStateEvent::HandleButtonTouch, BlHash("main_menu_btn"), (void*)0, 0, 0,
        blEffectManager::kDefaultButtonSound);
    m_pStats->HideBl2DSprite(BlHash("continue_btn"));
    m_pStats->HideBl2DSprite(BlHash("continue_btn_down"));
    m_pStats->HideBl2DSprite(BlHash("continue_text"));
    m_bonusTexts[0] = blSceneObject::CreateAsFont(BlHash("Bonus 1 value text"), "", GetDefaultFontForDevice(),
        kZAMF_DefaultFontMaterial, 0x20, (blTextAlign)2, 1, __FILE__, __LINE__);
    m_bonusTexts[1] = blSceneObject::CreateAsFont(BlHash("Bonus 2 value text"), "", GetDefaultFontForDevice(),
        kZAMF_DefaultFontMaterial, 0x20, (blTextAlign)2, 1, __FILE__, __LINE__);
    m_bonusTexts[2] = blSceneObject::CreateAsFont(BlHash("Bonus 3 value text"), "", GetDefaultFontForDevice(),
        kZAMF_DefaultFontMaterial, 0x20, (blTextAlign)2, 1, __FILE__, __LINE__);
    m_bonusTexts[3] = blSceneObject::CreateAsFont(BlHash("Bonus 4 value text"), "", GetDefaultFontForDevice(),
        kZAMF_DefaultFontMaterial, 0x20, (blTextAlign)2, 1, __FILE__, __LINE__);
    render->RegisterBl2DSpriteReplacement(m_pStats, BlHash("bonus_text_1"), m_bonusTexts[0]);
    render->RegisterBl2DSpriteReplacement(m_pStats, BlHash("bonus_text_2"), m_bonusTexts[1]);
    render->RegisterBl2DSpriteReplacement(m_pStats, BlHash("bonus_text_3"), m_bonusTexts[2]);
    render->RegisterBl2DSpriteReplacement(m_pStats, BlHash("bonus_text_4"), m_bonusTexts[3]);
    m_pLoot = blSingleton<LootManager>::Instance()->CreateLootContainer(m_pScene);
    blSceneObject* character = m_pCharacter->GetSceneObject();
    character->SetPosition(0.0f, 0.0f);
    render->RegisterBl2DSpriteReplacement(m_pScene, BlHash("character_marker"), character);
    character->HideBl2DSprite(BlHash("levelup"));
    character->TrimAnimationQueue();
    character->QueueAnimation(BlHash("level_up"), 0.0f, 1, (blSceneObject::EBl2DAnim_State)0, (u32)-1);
    m_buttonPressed = 0;
}

// 0026dd74 (0026dd58 thunk)
void SummaryStateEvent::Init()
{
    SetupScenes();
    m_targetRank = 0;
    m_rank = 0;
    PollEventData();
    m_unknown4C = 0;
    m_unknown50 = 0;
    m_pScene->SetFade(1.0f);
    blSingleton<blTweener>::Instance()
        ->AddTween(m_pScene, kZAMF_LocationFadeDurationMS, (blTweener::ETweenProgress_Style)0)
        ->TweenFade(0.0f)
        ->WithCallback(this, &SummaryStateEvent::BeginCounting, nullptr);
    blSingleton<EpisodeManager>::Instance()->SetEnteringFullScreenUI(0);
    blSingleton<EpisodeManager>::Instance()->ForceSave();
}

// 0026de38: the event's icon, rank, score and level texts, the target rank from the player's ranking tier, and the
// tier's first reward with its bonuses on the item marker. on a team, the team rank is asked for too.
void SummaryStateEvent::PollEventData()
{
    ZFMultiplayer* multiplayer = blSingleton<ZFMultiplayer>::Instance();
    ZFEventManager* events = blSingleton<ZFEventManager>::Instance();
    m_pCharacter->GetUUID();
    ZFEventManager::SEvent* data = events->GetEventByID(m_eventID);
    ZFEventManager::SEventRanking* ranking =
        events->GetPlayerRankingForEvent(BlHash(m_pCharacter->GetUUID()), m_eventID);
    if (blSingleton<EpisodeManager>::Instance()->GetPlayer()->IsOnATeam()) {
        char id[0x20];
        BlMemZero(id, 0x20);
        BlStrPrintf(__FILE__, __LINE__, id, 0x20, "%u", data->id);
        multiplayer->AddEventCallback(7003, this, &SummaryStateEvent::OnGroupDataReceived, nullptr);
        multiplayer->GetMyGroupRankForEvent(id);
    }
    u32 rank = ranking == nullptr ? (u32)-1 : ranking->rank + 1;
    u32 score = events->GetLocalEventScore(m_eventID);
    m_pBar->SetColour(data->colour, 0xffffffff);
    m_pScene->ColourBl2DSprite(BlHash("flags"), data->colour);
    blSceneObject* icon =
        blSceneObject::CreateAsSprite(BlHash(data->mediumIcon), kZAMF_DefaultMaterial, GetAtlasForDevice("ui.blta"));
    blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(m_pScene, BlHash("event_icon_marker"),
        icon);
    icon->FlipY();
    icon->SetPosition(icon->GetWidth() / 2.0f, -icon->GetHeight() / 2.0f);
    char text[0x20];
    BlStrPrintf(__FILE__, __LINE__, text, 0x20, "%u", rank);
    blSceneObject* rankText = blSceneObject::CreateAsFont(BlHash("event_rank_text"),
        rank == (u32)-1 ? "Not Ranked" : text, GetDefaultFontForDevice(), kZAMF_DefaultFontMaterial, 0x20,
        (blTextAlign)2, 0, __FILE__, __LINE__);
    blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(m_pStats, BlHash("your_rank_marker"),
        rankText);
    BlStrPrintf(__FILE__, __LINE__, text, 0x20, "%u", score);
    blSceneObject* scoreText = blSceneObject::CreateAsFont(BlHash("event_score_text"), text, GetDefaultFontForDevice(),
        kZAMF_DefaultFontMaterial, 0x20, (blTextAlign)2, 0, __FILE__, __LINE__);
    blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(m_pStats, BlHash("event_earnings_marker"),
        scoreText);
    blSceneObject* levelText = blSceneObject::CreateAsFont(BlHash("event_level_text"),
        blSingleton<blStringManager>::Instance()->GetLocalizedString("level", 0x81), GetDefaultFontForDevice(),
        kZAMF_DefaultFontMaterial, 0x20, (blTextAlign)2, 0, __FILE__, __LINE__);
    blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(m_pStats, BlHash("level_text"), levelText);
    blSceneObject* levelAmount = blSceneObject::CreateAsFont(BlHash("event_score_text"), "", GetDefaultFontForDevice(),
        kZAMF_DefaultFontMaterial, 0x20, (blTextAlign)2, 0, __FILE__, __LINE__);
    blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(m_pStats, BlHash("level_amount"),
        levelAmount);
    blSceneObject* attackAmount = blSceneObject::CreateAsFont(BlHash("event_score_text"), "",
        GetDefaultFontForDevice(), kZAMF_DefaultFontMaterial, 0x20, (blTextAlign)2, 0, __FILE__, __LINE__);
    blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(m_pStats, BlHash("attack_amount"),
        attackAmount);
    m_pStats->HideBl2DSprite(BlHash("attack_amount"));
    ZFEventManager::SEventReward reward = {0, 0, 0};
    if (rank == (u32)-1) {
        m_targetRank = 0;
        m_rank = 0;
    } else {
        m_targetRank = 0;
        m_rank = data->rankingTierCount < 7 ? 6 - data->rankingTierCount : 0;
        for (u32 i = 0; i < data->rankingTierCount; i++) {
            if (rank >= data->rankingTiers[i].minRank && rank <= data->rankingTiers[i].maxRank) {
                m_pTier = &data->rankingTiers[i];
                if (data->rankingTiers[i].rewardCount != 0)
                    reward = data->rankingTiers[i].rewards[0];
                m_targetRank = i < 6 ? 6 - i : 0;
                i = data->rankingTierCount;
            }
        }
    }
    if (m_targetRank < m_rank)
        m_targetRank = m_rank;
    char name[0x80];
    for (int i = 1; i < 5; i++) {
        BlStrPrintf(__FILE__, __LINE__, name, 0x80, "bonus_attack_%u", i);
        m_pStats->HideBl2DSprite(BlHash(name));
        BlStrPrintf(__FILE__, __LINE__, name, 0x80, "bonus_luck_%u", i);
        m_pStats->HideBl2DSprite(BlHash(name));
        BlStrPrintf(__FILE__, __LINE__, name, 0x80, "bonus_health_%u", i);
        m_pStats->HideBl2DSprite(BlHash(name));
        BlStrPrintf(__FILE__, __LINE__, name, 0x80, "bonus_energy_%u", i);
        m_pStats->HideBl2DSprite(BlHash(name));
        BlStrPrintf(__FILE__, __LINE__, name, 0x80, "bonus_text_%u", i);
        m_pStats->HideBl2DSprite(BlHash(name));
        BlStrPrintf(__FILE__, __LINE__, name, 0x80, "bonus_backing_%u", i);
        m_pStats->HideBl2DSprite(BlHash(name));
    }
    if (reward.type == 0)
        return;
    // the item's six bonuses (attack +8, health +4, energy +0x14, luck +0x10 are shown).
    u32 bonuses[6];
    BlMemZero(bonuses, 0x18);
    blLevelObject* item = blSingleton<ObjectFactory>::Instance()->CreateLoot(reward.item, 0);
    u32 metatype = blSingleton<LocationManager>::Instance()->GetLootMetatype(reward.item);
    if (metatype == kMetatype_Equipment) {
        zamf::SEquipment info = blSingleton<LocationManager>::Instance()->GetEquipmentInfo(reward.item);
        BlMemCpy(bonuses, &info.rest[0], 0x18);
        EquipmentComponent* equipment = static_cast<EquipmentComponent*>(item->GetComponent(kEquipmentComponent_Name));
        BlStrPrintf(__FILE__, __LINE__, text, 0x20, "%u", equipment->GetAttributes()->unknown14);
        levelAmount->SetText(text, 0x20, __FILE__, __LINE__);
    } else if (metatype == kMetatype_Weapon) {
        zamf::SWeapon info = blSingleton<LocationManager>::Instance()->GetWeaponInfo(reward.item);
        zamf::SWeaponGenerationProperties low = blSingleton<ObjectFactory>::Instance()->GetWeaponPropertiesForLevel(
            info.rest[9]);
        zamf::SWeaponGenerationProperties high = blSingleton<ObjectFactory>::Instance()->GetWeaponPropertiesForLevel(
            info.rest[10]);
        BlMemCpy(bonuses, &info.rest[0], 0x18);
        m_pStats->ShowBl2DSprite(BlHash("attack_amount"), 0);
        EquipmentComponent* equipment = static_cast<EquipmentComponent*>(item->GetComponent(kEquipmentComponent_Name));
        BlStrPrintf(__FILE__, __LINE__, text, 0x20, "%u", equipment->GetAttributes()->unknown14);
        levelAmount->SetText(text, 0x20, __FILE__, __LINE__);
        BlStrPrintf(__FILE__, __LINE__, text, 0x20, "%u-%u", low.minDamage, high.maxDamage);
        attackAmount->SetText(text, 0x20, __FILE__, __LINE__);
    }
    u32 slot = 1;
    if (bonuses[2] != 0) {
        BlStrPrintf(__FILE__, __LINE__, name, 0x80, "bonus_attack_%u", 1);
        m_pStats->ShowBl2DSprite(BlHash(name), 0);
        BlStrPrintf(__FILE__, __LINE__, name, 0x80, "%u", bonuses[2]);
        m_bonusTexts[0]->SetText(name, 0x20, __FILE__, __LINE__);
        BlStrPrintf(__FILE__, __LINE__, name, 0x80, "bonus_text_%u", slot);
        m_pStats->ShowBl2DSprite(BlHash(name), 0);
        BlStrPrintf(__FILE__, __LINE__, name, 0x80, "bonus_backing_%u", slot);
        m_pStats->ShowBl2DSprite(BlHash(name), 0);
        slot++;
    }
    if (bonuses[1] != 0) {
        BlStrPrintf(__FILE__, __LINE__, name, 0x80, "bonus_health_%u", slot);
        m_pStats->ShowBl2DSprite(BlHash(name), 0);
        BlStrPrintf(__FILE__, __LINE__, name, 0x80, "%u", bonuses[1]);
        if (slot == 2)
            m_bonusTexts[1]->SetText(name, 0x20, __FILE__, __LINE__);
        else
            m_bonusTexts[0]->SetText(name, 0x20, __FILE__, __LINE__);
        BlStrPrintf(__FILE__, __LINE__, name, 0x80, "bonus_text_%u", slot);
        m_pStats->ShowBl2DSprite(BlHash(name), 0);
        BlStrPrintf(__FILE__, __LINE__, name, 0x80, "bonus_backing_%u", slot);
        m_pStats->ShowBl2DSprite(BlHash(name), 0);
        slot++;
    }
    if (bonuses[5] != 0) {
        BlStrPrintf(__FILE__, __LINE__, name, 0x80, "bonus_energy_%u", slot);
        m_pStats->ShowBl2DSprite(BlHash(name), 0);
        BlStrPrintf(__FILE__, __LINE__, name, 0x80, "%u", bonuses[5]);
        if (slot == 3)
            m_bonusTexts[2]->SetText(name, 0x80, __FILE__, __LINE__);
        else if (slot == 2)
            m_bonusTexts[1]->SetText(name, 0x80, __FILE__, __LINE__);
        else
            m_bonusTexts[0]->SetText(name, 0x80, __FILE__, __LINE__);
        BlStrPrintf(__FILE__, __LINE__, name, 0x80, "bonus_text_%u", slot);
        m_pStats->ShowBl2DSprite(BlHash(name), 0);
        BlStrPrintf(__FILE__, __LINE__, name, 0x80, "bonus_backing_%u", slot);
        m_pStats->ShowBl2DSprite(BlHash(name), 0);
        slot++;
    }
    if (bonuses[4] != 0) {
        BlStrPrintf(__FILE__, __LINE__, name, 0x80, "bonus_luck_%u", slot);
        m_pStats->ShowBl2DSprite(BlHash(name), 0);
        BlStrPrintf(__FILE__, __LINE__, name, 0x80, "%u", bonuses[4]);
        if (slot == 4)
            m_bonusTexts[3]->SetText(name, 0x80, __FILE__, __LINE__);
        else if (slot == 3)
            m_bonusTexts[2]->SetText(name, 0x80, __FILE__, __LINE__);
        else if (slot == 2)
            m_bonusTexts[1]->SetText(name, 0x80, __FILE__, __LINE__);
        else
            m_bonusTexts[0]->SetText(name, 0x80, __FILE__, __LINE__);
        BlStrPrintf(__FILE__, __LINE__, name, 0x80, "bonus_text_%u", slot);
        m_pStats->ShowBl2DSprite(BlHash(name), 0);
        BlStrPrintf(__FILE__, __LINE__, name, 0x80, "bonus_backing_%u", slot);
        m_pStats->ShowBl2DSprite(BlHash(name), 0);
    }
    // a non-weapon shows as a card (customization pieces by gender), a weapon as its icon.
    blSceneObject* shown = nullptr;
    if (!L_IsWeapon(item)) {
        CardFactory<SummaryStateEvent>::SItemCard* card = new CardFactory<SummaryStateEvent>::SItemCard;
        memset(card, 0, sizeof(*card));
        char cardName[0x80];
        BlStrPrintf(__FILE__, __LINE__, cardName, 0x80, "EquipIcon");
        if (L_IsEquipment(item)) {
            u32 id = L_GetGoodsCustomization(item);
            CustomizationManager::SCustomization* customization =
                blSingleton<CustomizationManager>::Instance()->GetCustomizationByID(id);
            CustomizationManager::SCustomization* opposite =
                blSingleton<CustomizationManager>::Instance()->FindOppositeGenderVersion(customization);
            CharacterBase* player = blSingleton<EpisodeManager>::Instance()->GetPlayer()->As<CharacterBase>(nullptr);
            if (player->GetGender() == 2 && opposite != nullptr)
                customization = opposite;
            CardFactory<SummaryStateEvent>::SItemCard created = CardFactory<SummaryStateEvent>::CreateCard(cardName,
                item, 0, customization, 0x4000, this, &SummaryStateEvent::InfoButton, &SummaryStateEvent::BackButton,
                &SummaryStateEvent::TrashItem);
            memcpy(card, &created, sizeof(created));
        }
        if (card != nullptr && card->pCard != nullptr) {
            shown = card->pCard;
            shown->SetTouchable(0);
            shown->SetRenderDepth((blSceneObject::ERenderDepth_Level)1);
            shown->HideBl2DSprite(BlHash("card"));
        }
    } else {
        shown = item->GetSceneObject()->Duplicate();
        shown->SetAnimState((blSceneObject::EBl2DAnim_State)1, BlHash("icon"), 0);
    }
    item->Recycle();
    blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(m_pStats, BlHash("item_marker"), shown);
}

// 0026f044
void SummaryStateEvent::InfoButton(blEvent* event) {}

// 0026f050
void SummaryStateEvent::BackButton(blEvent* event) {}

// 0026f05c
void SummaryStateEvent::TrashItem(blEvent* event) {}

// 0026f068: counting starts from F, whatever PollEventData set (faithful).
void SummaryStateEvent::BeginCounting(blEvent* event)
{
    m_rank = 0;
    OnFieldSlam(nullptr);
}

// 0026f084: shows the rank letter and shakes it (F and E have no shake).
void SummaryStateEvent::OnFieldSlam(blEvent* event)
{
    static const char* const kAmbient[7] = {"f_rank_ambient", "e_rank_ambient", "d_rank_ambient", "c_rank_ambient",
        "b_rank_ambient", "a_rank_ambient", "aplus_rank_ambient"};
    static const char* const kShake[7] = {"f_rank_ambient", "e_rank_ambient", "d_rank_shake", "c_rank_shake",
        "b_rank_shake", "a_rank_shake", "a_rank_shake"};
    char name[0x80];
    if (m_rank <= 6)
        BlStrPrintf(__FILE__, __LINE__, name, 0x80, kAmbient[m_rank]);
    m_pScene->SetAnimState((blSceneObject::EBl2DAnim_State)1, BlHash(name), 0);
    if (m_rank <= 6)
        BlStrPrintf(__FILE__, __LINE__, name, 0x80, kShake[m_rank]);
    m_pScene->QueueAnimation(BlHash(name), 0.0f, 1, (blSceneObject::EBl2DAnim_State)0, (u32)-1);
    m_pScene->AddEventCallback(302, this, &SummaryStateEvent::OnSlamComplete, nullptr);
}

// 0026f36c: below the target the bar fills and ranks up.
void SummaryStateEvent::OnSlamComplete(blEvent* event)
{
    m_pScene->RemoveEventCallback(302, this, &SummaryStateEvent::OnSlamComplete);
    if (m_rank < m_targetRank) {
        m_continueBar = 0;
        m_rankUpPending = 1;
        f32 x = -(m_pBar->GetWidth() / 2.0f) + m_pBar->GetWidth() * 1.0f;
        blSingleton<blSoundManager>::Instance()->Stop(BlHash("ZAMF_Progress.wav"));
        blSingleton<blSoundManager>::Instance()->Play(BlHash("ZAMF_Progress.wav"), 0, 0);
        blSingleton<blTweener>::Instance()
            ->AddTween(m_pBar, 0x672, (blTweener::ETweenProgress_Style)3)
            ->TweenX(x)
            ->WithCallback(this, &SummaryStateEvent::OnBarAnimComplete, nullptr);
    } else {
        OnCountComplete(nullptr);
    }
}

// 0026f4cc
void SummaryStateEvent::OnCountComplete(blEvent* event)
{
    if (m_rank == m_targetRank)
        blSingleton<blTimer>::Instance()->AddDelay(1000, this, &SummaryStateEvent::OnAllCountsComplete, nullptr, 0);
    else
        OnFieldSlam(nullptr);
}

// 0026f530
void SummaryStateEvent::OnRankUp(blEvent* event)
{
    static const char* const kAmbient[6] = {"e_rank_ambient", "d_rank_ambient", "c_rank_ambient", "b_rank_ambient",
        "a_rank_ambient", "aplus_rank_ambient"};
    static const char* const kIntro[6] = {"e_rank_intro", "d_rank_intro", "c_rank_intro", "b_rank_intro",
        "a_rank_intro", "aplus_rank_intro"};
    blSingleton<blSoundManager>::Instance()->Play(BlHash("ZAMF_ResultCategory.wav"), 0, 1);
    m_rank = m_rank + 1;
    char name[0x80];
    if (m_rank - 1 > 5) {
        OnRankUpComplete(nullptr);
        return;
    }
    BlStrPrintf(__FILE__, __LINE__, name, 0x80, kAmbient[m_rank - 1]);
    m_pScene->SetAnimState((blSceneObject::EBl2DAnim_State)0, BlHash(name), 0);
    if (m_rank - 1 > 5) {
        OnRankUpComplete(nullptr);
        return;
    }
    BlStrPrintf(__FILE__, __LINE__, name, 0x80, kIntro[m_rank - 1]);
    m_pScene->QueueAnimation(BlHash(name), 0.0f, 1, (blSceneObject::EBl2DAnim_State)0, (u32)-1);
    m_pScene->AddEventCallback(302, this, &SummaryStateEvent::OnRankUpComplete, nullptr);
}

// 0026f814
void SummaryStateEvent::OnRankUpComplete(blEvent* event)
{
    m_pScene->RemoveEventCallback(302, this, &SummaryStateEvent::OnRankUpComplete);
    m_rankUpPending = 0;
    if (m_rank != m_targetRank)
        m_continueBar = 1;
    OnBarAnimComplete(nullptr);
}

// 0026f878: the final letter and sound, then the exit buttons.
void SummaryStateEvent::OnAllCountsComplete(blEvent* event)
{
    static const char* const kEndAmbient[7] = {"f_rank_end_ambient", "e_rank_end_ambient", "d_rank_end_ambient",
        "c_rank_end_ambient", "b_rank_end_ambient", "a_rank_end_ambient", "aplus_rank_end_ambient"};
    static const char* const kEndAnim[7] = {"f_rank_end_anim", "e_rank_end_anim", "d_rank_end_anim",
        "c_rank_end_anim", "b_rank_end_anim", "a_rank_end_anim", "aplus_rank_end_anim"};
    char name[0x80];
    if (m_rank <= 6)
        BlStrPrintf(__FILE__, __LINE__, name, 0x80, kEndAmbient[m_rank]);
    m_pScene->SetAnimState((blSceneObject::EBl2DAnim_State)1, BlHash(name), 0);
    if (m_rank <= 6) {
        BlStrPrintf(__FILE__, __LINE__, name, 0x80, kEndAnim[m_rank]);
        blSingleton<blSoundManager>::Instance()->Play(BlHash(m_rank >= 5 ? "ZAMF_ResultA.wav" : "ZAMF_ResultB.wav"),
            0, 0);
    }
    m_pScene->QueueAnimation(BlHash(name), 0.0f, 1, (blSceneObject::EBl2DAnim_State)0, (u32)-1);
    m_pStats->SetAnimState((blSceneObject::EBl2DAnim_State)1, BlHash("event_exit_ambient"), 0);
    m_pStats->QueueAnimation(BlHash("event_exit_intro"), 0.0f, 1, (blSceneObject::EBl2DAnim_State)0, (u32)-1);
}

// 0026fc80: a full bar ranks up; after a rank up the bar restarts (full again below the target).
void SummaryStateEvent::OnBarAnimComplete(blEvent* event)
{
    if (m_rankUpPending != 0) {
        OnRankUp(nullptr);
        return;
    }
    if (m_continueBar == 0) {
        OnCountComplete(nullptr);
        return;
    }
    m_rankUpPending = 0;
    m_continueBar = 0;
    f32 half = m_pBar->GetWidth() / 2.0f;
    f32 progress = 0.0f;
    if (m_targetRank <= m_rank)
        progress = 1.0f;
    if (!(progress > 0.01f)) {
        m_pBar->SetPosition(-half, 0.0f);
        Update(nullptr);
        OnBarAnimComplete(nullptr);
        return;
    }
    f32 x = -half + m_pBar->GetWidth() * progress;
    blSingleton<blTweener>::Instance()
        ->AddTween(m_pBar, (u32)(progress * 1650.0f), (blTweener::ETweenProgress_Style)3)
        ->TweenX(x)
        ->WithCallback(this, &SummaryStateEvent::OnBarAnimComplete, nullptr);
    blSingleton<blSoundManager>::Instance()->Stop(BlHash("ZAMF_Progress.wav"));
    blSingleton<blSoundManager>::Instance()->Play(BlHash("ZAMF_Progress.wav"), 0, 0);
}

// 0026fe50 (0026fe34 thunk)
void SummaryStateEvent::Cleanup()
{
    m_pCharacter = nullptr;
    if (m_pScene != nullptr) {
        blSingleton<blObjectManager>::Instance()->PrepareToDelete(m_pScene);
        m_pScene = nullptr;
    }
}

// 0026fea0 (0026fe84 thunk)
void SummaryStateEvent::Pause() {}

// 0026fec4 (0026fea8 thunk)
void SummaryStateEvent::Resume()
{
    blSingleton<blTweener>::Instance()
        ->AddTween(m_pScene, kZAMF_LocationFadeDurationMS, (blTweener::ETweenProgress_Style)0)
        ->TweenFade(0.0f);
}

// 0026ff0c: both choices go to the main menu.
void SummaryStateEvent::HandleButtonTouch(blEvent* event)
{
    if (m_buttonPressed != 0)
        return;
    blEffectManager* effects = blSingleton<blEffectManager>::Instance();
    effects->DisableButton(m_pStats, BlHash("main_menu_btn"), 1);
    effects->DisableButton(m_pStats, BlHash("continue_btn"), 1);
    blSingleton<LootManager>::Instance()->CollectAll();
    blSingleton<LootManager>::Instance()->ClearSummaryWorkAround();
    m_pCharacter->As<CharacterBase>(nullptr)->GetSceneObject()->SetAnimState((blSceneObject::EBl2DAnim_State)0,
        BlHash("idle00"), 0);
    m_buttonPressed = 1;
    if ((uintptr_t)event->m_pUserData == 1)
        ToMainMenu();
    else
        ToMainMenu();
}

// 0026ffe4: an item (into the inventory, or the summary loot when it is full), game currency or a customization.
void SummaryStateEvent::TimeForAReward(const ZFEventManager::SEventReward* reward)
{
    if (reward == nullptr)
        return;
    if (reward->type == BlHash("item")) {
        blLevelObject* item = blSingleton<ObjectFactory>::Instance()->CreateLoot(reward->item, 0);
        if (item == nullptr)
            return;
        if (m_pCharacter->GetInventory()->AddItem(item, reward->amount, 1) == 0) {
            blSingleton<LootManager>::Instance()->AddDirectToSummaryLoot(reward->item, reward->amount);
            item->Recycle();
        }
    } else if (reward->type == BlHash("gamecurrency")) {
        u32 type = 7;
        if (reward->item == BlHash("gold"))
            type = 2;
        else if (reward->item == BlHash("cash"))
            type = 1;
        else if (reward->item == BlHash("xp"))
            type = 3;
        else if (reward->item == BlHash("energy"))
            type = 0;
        m_pCharacter->Reward((DPlayer::EPlayerReward_Type)type, reward->amount, nullptr);
    } else if (reward->type == BlHash("customization")) {
        CustomizationManager* customizations = blSingleton<CustomizationManager>::Instance();
        customizations->RewardCustomization(customizations->FindCustomizationIDByTag(reward->item));
        blStringManager* strings = blSingleton<blStringManager>::Instance();
        const char* title = strings->GetString(BlHash("customization_unlocked_title"));
        const char* message = strings->GetString(BlHash("customization_unlocked_message"));
        blSingleton<blPopup>::Instance()->ShowOKPopup(strings->GetLocalizedString(title, 0x81),
            strings->GetLocalizedString(message, 0x81));
    }
}

// 00270220: gives the tier's end rewards, closes the event and leaves.
void SummaryStateEvent::OnFadedOut(blEvent* event)
{
    ZFEventManager* events = blSingleton<ZFEventManager>::Instance();
    if (m_pTier != nullptr) {
        for (u32 i = 0; i < m_pTier->rewardCount; i++)
            TimeForAReward(&m_pTier->rewards[i]);
        events->CollectedEndRewardsForEvent(m_eventID);
    }
    blSingleton<ZFEventManager>::Instance()->UpdateEventState(m_eventID, 5, 0);
    blSingleton<LootManager>::Instance()->CollectAll();
    blSingleton<LootManager>::Instance()->ClearSummaryWorkAround();
    blSingleton<blStateManager>::Instance()->PopState();
    events->FinishEvent(nullptr);
    blSingleton<EpisodeManager>::Instance()->ForceSave();
    blGameState* next = blSingleton<blStateManager>::Instance()->NextState();
    if (next != blSingleton<MainMenuState>::Instance())
        L_SlideHudsIn();
}

// 00270338 (00270314 thunk)
void SummaryStateEvent::Update(IGame* game)
{
    f32 half = m_pBar->GetWidth() / 2.0f;
    m_pBar->SetClippingOffset(half - m_pBar->GetPosition().x, 0.0f);
}

// 002703c4 (002703a4 thunk)
blSceneObject* SummaryStateEvent::GetMainScene() const
{
    return m_pScene;
}

// 002703d4
void SummaryStateEvent::ToMainMenu()
{
    blSingleton<blTweener>::Instance()
        ->AddTween(m_pScene, kZAMF_LocationFadeDurationMS, (blTweener::ETweenProgress_Style)0)
        ->TweenFade(1.0f)
        ->WithCallback(this, &SummaryStateEvent::OnFadedOut, nullptr);
}

// 00270444: the player's team ranking arrived: gives the team rewards (up to five, until an empty one).
void SummaryStateEvent::OnGroupDataReceived(blEvent* event)
{
    ZFEventManager* events = blSingleton<ZFEventManager>::Instance();
    ZFMultiplayer* multiplayer = blSingleton<ZFMultiplayer>::Instance();
    const ZFEventManager::SGroupRanking* ranking = static_cast<const ZFEventManager::SGroupRanking*>(event->m_pUserData);
    if (ranking == nullptr)
        return;
    if (BlHash(ranking->name) != BlHash(blSingleton<blTeamManager>::Instance()->GetTeamName()))
        return;
    multiplayer->RemoveEventCallback(7003, this, &SummaryStateEvent::OnGroupDataReceived);
    const ZFEventManager::SEventReward* rewards = events->GetTeamRewards(ranking);
    if (rewards == nullptr)
        return;
    const char* text = blSingleton<blStringManager>::Instance()->GetLocalizedString(
        "Congratulations! You've received team rewards for this event!", 0x81);
    const char* title = blSingleton<blStringManager>::Instance()->GetLocalizedString("Team Rewards", 0x81);
    blSingleton<blPopup>::Instance()->ShowOKPopup(title, text);
    for (u32 i = 0; i < 5; i++) {
        const ZFEventManager::SEventReward* reward = &rewards[i];
        if (reward != nullptr && reward->type == 0)
            break;
        TimeForAReward(reward);
    }
}
