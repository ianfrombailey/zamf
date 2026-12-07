#include "state_summary_new.h"
#include "Decomp.h"
#include "bl_colour.h"
#include "bl_commandbuffer.h"
#include "bl_func.h"
#include "bl_graphics.h"
#include "bloo/bl_effectmanager.h"
#include "bloo/bl_gameobject.h"
#include "bloo/bl_objectmanager.h"
#include "bloo/bl_rendermanager.h"
#include "bloo/bl_scenenode.h"
#include "bloo/bl_sceneobject.h"
#include "bloo/bl_soundmanager.h"
#include "bloo/bl_stringmanager.h"
#include "bloo/bl_timer.h"
#include "bloo/bl_tweener.h"
#include "character_base.h"
#include "decorator_player.h"
#include "global.h"
#include "state_gameplay.h"
#include "state_mainmenu.h"
#include "zamf_utilities.h"
#include "zf_eventmanager.h"

// 003fea6c: the reward crates, from the D to A+ rank up.
static const char* s_boxResources[4] = {"paper_crate.bl2d", "wooden_crate.bl2d", "chained_crate.bl2d",
    "gold_crate.bl2d"};

// 004100dc: the bar colour per rank (D .. A+), set up by this object's static init (0027caa8, _INIT_60 0027cf60)
// after the header statics.
static u32 s_barColours[5] = {BlColour_FromHexString("7cadde"), BlColour_FromHexString("ed2b5d"),
    BlColour_FromHexString("26a6ff"), BlColour_FromHexString("18f0b6"), BlColour_FromHexString("f3ca0d")};

// the stat values in SScoringData order.
enum {
    kScoreQuests = 0,
    kScoreScavenged = 1,
    kScoreKills = 2,
    kScoreSecrets = 3,
    kScoreDeaths = 4,
};

// the points a stat (field 0 deaths, 1 quests, 2 scavenged, 3 kills, 4 secrets) is worth: the whole weight (whole
// set) or a share of it. the original repeats this switch in Init and OnSlamComplete; the share's operation order
// differs per stat.
static f32 L_FieldPoints(const SummaryStateNew* state, u32 field, int* whole)
{
    const u32* value = state->m_scoring.values;
    const u32* maximum = state->m_maxima.values;
    const u32* weight = state->m_weights.values;
    *whole = 0;
    switch (field) {
    case 0:
        if (maximum[kScoreDeaths] >= value[kScoreDeaths])
            *whole = 1;
        return 0.0f;
    case 1:
        if (maximum[kScoreQuests] == 0 || value[kScoreQuests] > maximum[kScoreQuests]) {
            *whole = 1;
            return 0.0f;
        }
        return (f32)weight[kScoreQuests] * ((f32)value[kScoreQuests] / (f32)maximum[kScoreQuests]);
    case 2:
        if (maximum[kScoreScavenged] == 0 || value[kScoreScavenged] > maximum[kScoreScavenged]) {
            *whole = 1;
            return 0.0f;
        }
        return (f32)weight[kScoreScavenged] * (f32)value[kScoreScavenged] / (f32)maximum[kScoreScavenged];
    case 3:
        if (maximum[kScoreKills] == 0 || value[kScoreKills] > maximum[kScoreKills]) {
            *whole = 1;
            return 0.0f;
        }
        return (f32)weight[kScoreKills] * ((f32)value[kScoreKills] / (f32)maximum[kScoreKills]);
    case 4:
        if (maximum[kScoreSecrets] == 0 || value[kScoreSecrets] > maximum[kScoreSecrets]) {
            *whole = 1;
            return 0.0f;
        }
        return (f32)weight[kScoreSecrets] * ((f32)value[kScoreSecrets] / (f32)maximum[kScoreSecrets]);
    }
    return 0.0f;
}

// the weight of a field (see L_FieldPoints).
static u32 L_FieldWeight(const SummaryStateNew* state, u32 field)
{
    return state->m_weights.values[field == 0 ? kScoreDeaths : field - 1];
}

// 001ad948
SummaryStateNew::SummaryStateNew()
{
    m_pScene = nullptr;
    m_pStats = nullptr;
    m_pBar = nullptr;
    m_episode = 0;
    m_buttonPressed = 0;
}

// 0030e7d4
SummaryStateNew::~SummaryStateNew() {}

// 0027935c (00279340 thunk): builds the summary, scores the run (rank and best score saved), then fades in and
// starts counting.
void SummaryStateNew::Init()
{
    blSingleton<blRenderManager>::Instance()->ClearTextureAtlas(kZAMF_TemporaryAtlas, 1);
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
    m_pStats->SetAnimState((blSceneObject::EBl2DAnim_State)1, BlHash("no_stats_ambient"), 0);
    m_pStats->SetPosition(m_pStats->GetWidth() / 2.0f, m_pStats->GetHeight() / 2.0f);
    m_pBar = blSceneObject::CreateAsBl2D("episode_summary_bar.bl2d", kZAMF_DefaultMaterial, kZAMF_TemporaryAtlas,
        GetHudSceneBatchLoaderForDevice());
    m_pBar->SetTouchable(0);
    m_pBar->SetRenderDepth((blSceneObject::ERenderDepth_Level)1);
    m_pBar->SetAnimState((blSceneObject::EBl2DAnim_State)1, BlHash("ambient"), 0);
    m_pBar->SetPosition(-(m_pBar->GetWidth() / 2.0f), 0.0f);
    m_pBar->SetClippingDims(m_pBar->GetWidth() + 4.0f, m_pBar->GetHeight());
    m_pBar->SetClippingOffset(m_pBar->GetWidth() / 2.0f - m_pBar->GetPosition().x, 0.0f);
    m_pBar->SetVisible(1);
    m_pBar->SetColour(s_barColours[0], 0xffffffff);
    m_pStats->HideBl2DSprite(BlHash("your_rank_marker"));
    m_pStats->HideBl2DSprite(BlHash("item_marker"));
    m_pScene->HideBl2DSprite(BlHash("flags"));
    m_pScene->HideBl2DSprite(BlHash("flag_arm"));
    m_pScene->HideBl2DSprite(BlHash("event_earnings_marker"));
    m_pScene->HideBl2DSprite(BlHash("event_icon_marker"));
    blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(m_pScene, BlHash("stats_marker"), m_pStats);
    blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(m_pScene, BlHash("completion_bar_marker"),
        m_pBar);
    blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(m_pScene, BlHash("box_marker"), nullptr);
    for (u32 i = 0; i < 4; i++) {
        m_boxes[i] = blSceneObject::CreateAsBl2D(s_boxResources[i], kZAMF_DefaultMaterial, kZAMF_TemporaryAtlas,
            GetHudSceneBatchLoaderForDevice());
    }
    blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(m_pScene, BlHash("box1_marker"),
        m_boxes[0]);
    blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(m_pScene, BlHash("box2_marker"),
        m_boxes[1]);
    blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(m_pScene, BlHash("box3_marker"),
        m_boxes[2]);
    blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(m_pScene, BlHash("box4_marker"),
        m_boxes[3]);
    static const char* const kFieldNames[5] = {"death", "quest", "scavenge", "kills", "secrets"};
    static const char* const kFieldDescriptions[5] = {"number of deaths", "quests completed", "things scavenged",
        "zombies killed", "secrets located"};
    for (u32 i = 0; i < 5; i++) {
        m_descriptions[i] = blSceneObject::CreateAsFont(BlHash("fieldDescription") + i, "BLANK",
            GetDefaultFontForDevice(), kZAMF_DefaultFontMaterial, 0x80, (blTextAlign)2, 1, __FILE__, __LINE__);
        m_scores[i] = blSceneObject::CreateAsFont(BlHash("fieldScores") + i, "0/0", GetDefaultFontForDevice(),
            kZAMF_DefaultFontMaterial, 0x80, (blTextAlign)2, 1, __FILE__, __LINE__);
        m_descriptions[i]->SetVisible(0);
        m_scores[i]->SetVisible(0);
        char name[0x80];
        if (i < 5) {
            L_BlStrCpy(name, kFieldNames[i], 0x80, __FILE__, __LINE__);
            m_descriptions[i]->SetText(
                blSingleton<blStringManager>::Instance()->GetLocalizedString(kFieldDescriptions[i], 0x81), 0x80,
                __FILE__, __LINE__);
        }
        char marker[0x80];
        BlStrPrintf(__FILE__, __LINE__, marker, 0x80, "%s_text_1", name);
        blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(m_pStats, BlHash(marker),
            m_descriptions[i]);
        blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(m_pStats, BlHash(marker) + 1,
            m_scores[i]);
    }
    blSingleton<blEffectManager>::Instance()->MakeButton(m_pStats, BlHash("main_menu_btn"), BlHash("main_menu_btn_down"),
        this, &SummaryStateNew::HandleButtonTouch, BlHash("main_menu_btn"), (void*)0, 0, 0,
        blEffectManager::kDefaultButtonSound);
    blSingleton<blEffectManager>::Instance()->MakeButton(m_pStats, BlHash("continue_btn"), BlHash("continue_btn_down"),
        this, &SummaryStateNew::HandleButtonTouch, BlHash("continue_btn"), (void*)1, 0, 0,
        blEffectManager::kDefaultButtonSound);
    u32 current = blSingleton<EpisodeManager>::Instance()->GetCurrentEpisode();
    if (current + 1 < blSingleton<EpisodeManager>::Instance()->GetAvailableEpisodes()->GetNumItems()) {
        zamf::SEpisode* next = L_ActualEpisodeByIndex(current + 1);
        if (next == nullptr || next->id <= next->unknown4) {
            m_pStats->HideBl2DSprite(BlHash("continue_text"));
            blSingleton<blEffectManager>::Instance()->HideButton(BlHash("continue_btn"));
        }
    } else {
        blSingleton<blEffectManager>::Instance()->HideButton(BlHash("continue_btn"));
    }
    m_pLoot = blSingleton<LootManager>::Instance()->CreateLootContainer(m_pScene);
    blSceneObject* character = m_pCharacter->GetSceneObject();
    character->SetPosition(0.0f, 0.0f);
    blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(m_pScene, BlHash("character_marker"),
        character);
    character->HideBl2DSprite(BlHash("levelup"));
    character->QueueAnimation(BlHash("level_up"), 0.0f, 1, (blSceneObject::EBl2DAnim_State)0, (u32)-1);
    m_buttonPressed = 0;
    EpisodeManager* episodes = blSingleton<EpisodeManager>::Instance();
    BlMemCpy(&m_scoring, episodes->GetScoringData(), 0x54);
    LSerializeInEpScoreTable();
    // the score texts: green when met, red when none, orange between (deaths: green when under the limit).
    u32 colour = (u32)-1;
    for (u32 i = 0; i < 5; i++) {
        char text[0x80];
        const u32* value = m_scoring.values;
        const u32* maximum = m_maxima.values;
        switch (i) {
        case 0:
            BlStrPrintf(__FILE__, __LINE__, text, 0x80, "%u/%u", value[kScoreDeaths], maximum[kScoreDeaths]);
            colour = value[kScoreDeaths] <= maximum[kScoreDeaths] ? BlColour_FromHexString("75E03F")
                                                                  : BlColour_FromHexString("FF5F5F");
            break;
        case 1:
            BlStrPrintf(__FILE__, __LINE__, text, 0x80, "%u/%u", value[kScoreQuests], maximum[kScoreQuests]);
            if (value[kScoreQuests] == maximum[kScoreQuests])
                colour = BlColour_FromHexString("75E03F");
            else if (value[kScoreQuests] == 0)
                colour = BlColour_FromHexString("FF5F5F");
            else
                colour = BlColour_FromHexString("FFA622");
            break;
        default: {
            u32 index = i == 2 ? kScoreScavenged : i == 3 ? kScoreKills : kScoreSecrets;
            BlStrPrintf(__FILE__, __LINE__, text, 0x80, "%u/%u", value[index], maximum[index]);
            if (value[index] >= maximum[index])
                colour = BlColour_FromHexString("75E03F");
            else if (value[index] == 0)
                colour = BlColour_FromHexString("FF5F5F");
            else
                colour = BlColour_FromHexString("FFA622");
            break;
        }
        }
        m_scores[i]->SetText(text, 0x80, __FILE__, __LINE__);
        m_scores[i]->SetColour(colour, 0xffffffff);
    }
    f32 total = 0.0f;
    for (u32 i = 0; i < 5; i++) {
        int whole;
        f32 points = L_FieldPoints(this, i, &whole);
        if (whole)
            total = total + (f32)L_FieldWeight(this, i);
        else if (i != 0)
            total = total + points;
    }
    u32 rank;
    if ((f32)m_ranks[1].threshold > total)
        rank = 0;
    else if ((f32)m_ranks[2].threshold > total)
        rank = 1;
    else if ((f32)m_ranks[3].threshold > total)
        rank = 2;
    else if ((f32)m_ranks[4].threshold > total)
        rank = 3;
    else
        rank = 4;
    SPlayerSaveData* save = blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetSaveData();
    m_previousBest = save->highScores[blSingleton<EpisodeManager>::Instance()->GetCurrentEpisode()].unknown0;
    u32 percent = (u32)(total / (f32)m_ranks[4].threshold * 100.0f);
    m_episode = episodes->GetActiveEpisodeSaveData()->episode;
    if ((u32)episodes->GetPlayer()->GetSaveData()->highScores[m_episode].unlocked < percent) {
        save->highScores[m_episode].unlocked = percent;
        save->highScores[m_episode].unknown8 = rank;
        save->highScores[m_episode].unknown0 = (u32)total;
    }
    m_total = 0;
    m_unknown22C = 0;
    m_pScene->SetFade(1.0f);
    blSingleton<blTweener>::Instance()
        ->AddTween(m_pScene, kZAMF_LocationFadeDurationMS, (blTweener::ETweenProgress_Style)0)
        ->TweenFade(0.0f)
        ->WithCallback(this, &SummaryStateNew::BeginCounting, nullptr);
    blSingleton<EpisodeManager>::Instance()->ClearCurrentEpisode(1);
    blSingleton<EpisodeManager>::Instance()->SetGameActive(0);
    blSingleton<EpisodeManager>::Instance()->ForceSave();
}

// 0027a85c: the maxima, weights and ranks of the score table.
void SummaryStateNew::LSerializeInEpScoreTable()
{
    EpisodeManager* episodes = blSingleton<EpisodeManager>::Instance();
    // the table is returned by value each time (faithful).
    SScoreTable table = episodes->GetScoreTable();
    memcpy(&m_maxima, &table.scoring, 0x54);
    table = episodes->GetScoreTable();
    memcpy(&m_weights, &table.unknown54, 0x54);
    for (u32 i = 0; i < blGuardedArray<zamf::SRankData, 5>::GetCapacity(); i++) {
        table = episodes->GetScoreTable();
        m_ranks[i] = table.ranks[i];
    }
}

// 0027a968
void SummaryStateNew::BeginCounting(blEvent* event)
{
    m_field = 0;
    m_rank = 0;
    m_pStats->SetAnimState((blSceneObject::EBl2DAnim_State)0, BlHash("stat_1_intro"), 0);
    m_pStats->AddEventCallback(300, this, &SummaryStateNew::OnFieldSlam, nullptr);
}

// 0027a9e4: a stat's row lands: shows it and shakes the rank letter.
void SummaryStateNew::OnFieldSlam(blEvent* event)
{
    char name[0x80];
    BlStrPrintf(__FILE__, __LINE__, name, 0x80, "stat_%u_ambient", m_field + 1);
    m_pStats->RemoveEventCallback(300, this, &SummaryStateNew::OnFieldSlam);
    m_pStats->SetAnimState((blSceneObject::EBl2DAnim_State)1, BlHash(name), 0);
    m_descriptions[m_field]->SetVisible(1);
    m_scores[m_field]->SetVisible(1);
    switch (m_rank) {
    case 0:
        BlStrPrintf(__FILE__, __LINE__, name, 0x80, "d_rank_ambient");
        break;
    case 1:
        BlStrPrintf(__FILE__, __LINE__, name, 0x80, "c_rank_ambient");
        break;
    case 2:
        BlStrPrintf(__FILE__, __LINE__, name, 0x80, "b_rank_ambient");
        break;
    case 3:
        BlStrPrintf(__FILE__, __LINE__, name, 0x80, "a_rank_ambient");
        break;
    case 4:
        BlStrPrintf(__FILE__, __LINE__, name, 0x80, "aplus_rank_ambient");
        break;
    }
    m_pScene->SetAnimState((blSceneObject::EBl2DAnim_State)1, BlHash(name), 0);
    switch (m_rank) {
    case 0:
        BlStrPrintf(__FILE__, __LINE__, name, 0x80, "d_rank_shake");
        break;
    case 1:
        BlStrPrintf(__FILE__, __LINE__, name, 0x80, "c_rank_shake");
        break;
    case 2:
        BlStrPrintf(__FILE__, __LINE__, name, 0x80, "b_rank_shake");
        break;
    case 3:
        BlStrPrintf(__FILE__, __LINE__, name, 0x80, "a_rank_shake");
        break;
    }
    m_pScene->QueueAnimation(BlHash(name), 0.0f, 1, (blSceneObject::EBl2DAnim_State)0, (u32)-1);
    m_pScene->AddEventCallback(302, this, &SummaryStateNew::OnSlamComplete, nullptr);
}

// 0027accc: adds the stat's points and runs the bar to them (to the next rank's end at most). nothing to add, or
// past A, goes straight to the next stat.
void SummaryStateNew::OnSlamComplete(blEvent* event)
{
    m_pScene->RemoveEventCallback(302, this, &SummaryStateNew::OnSlamComplete);
    u32 amount = 0;
    if (m_field <= 4) {
        int whole;
        f32 points = L_FieldPoints(this, m_field, &whole);
        if (whole)
            amount = L_FieldWeight(this, m_field);
        else if (m_field != 0)
            amount = (u32)((f32)amount + points);
    }
    if (m_rank > 3)
        amount = 0;
    if (amount == 0) {
        OnCountComplete(nullptr);
        return;
    }
    m_total = m_total + amount;
    m_rankUpPending = 0;
    m_continueBar = 0;
    f32 x = -(m_pBar->GetWidth() / 2.0f);
    f32 progress = 0.0f;
    if (m_rank <= 3 && m_total < m_ranks[m_rank + 1].threshold) {
        f32 low = m_rank == 0 ? 0.0f : (f32)m_ranks[m_rank].threshold;
        f32 range = (f32)m_ranks[m_rank + 1].threshold - low;
        f32 done = (f32)m_total - low;
        progress = done / range;
    } else {
        progress = 1.0f;
        m_rankUpPending = 1;
    }
    x = x + m_pBar->GetWidth() * progress;
    blSingleton<blSoundManager>::Instance()->Stop(BlHash("ZAMF_Progress.wav"));
    blSingleton<blSoundManager>::Instance()->Play(BlHash("ZAMF_Progress.wav"), 0, 0);
    blSingleton<blTweener>::Instance()
        ->AddTween(m_pBar, 0x672, (blTweener::ETweenProgress_Style)3)
        ->TweenX(x)
        ->WithCallback(this, &SummaryStateNew::OnBarAnimComplete, nullptr);
}

// 0027b194: the next stat's row, or the end after a second.
void SummaryStateNew::OnCountComplete(blEvent* event)
{
    m_field = m_field + 1;
    if (m_field < 5) {
        char name[0x80];
        BlStrPrintf(__FILE__, __LINE__, name, 0x80, "stat_%u_intro", m_field + 1);
        m_pStats->SetAnimState((blSceneObject::EBl2DAnim_State)0, BlHash(name), 0);
        m_pStats->AddEventCallback(300, this, &SummaryStateNew::OnFieldSlam, nullptr);
    } else {
        blSingleton<blTimer>::Instance()->AddDelay(1000, this, &SummaryStateNew::OnAllCountsComplete, nullptr, 0);
    }
}

// 0027b294: the next rank: bar colour and letter.
void SummaryStateNew::OnRankUp(blEvent* event)
{
    blSingleton<blSoundManager>::Instance()->Play(BlHash("ZAMF_ResultCategory.wav"), 0, 1);
    m_rank = m_rank + 1;
    char name[0x80];
    switch (m_rank - 1) {
    case 0:
        BlStrPrintf(__FILE__, __LINE__, name, 0x80, "c_rank_ambient");
        m_pBar->SetColour(s_barColours[1], 0xffffffff);
        break;
    case 1:
        BlStrPrintf(__FILE__, __LINE__, name, 0x80, "b_rank_ambient");
        m_pBar->SetColour(s_barColours[2], 0xffffffff);
        break;
    case 2:
        BlStrPrintf(__FILE__, __LINE__, name, 0x80, "a_rank_ambient");
        m_pBar->SetColour(s_barColours[3], 0xffffffff);
        break;
    case 3:
        BlStrPrintf(__FILE__, __LINE__, name, 0x80, "aplus_rank_ambient");
        m_pBar->SetColour(s_barColours[4], 0xffffffff);
        break;
    default:
        OnRankUpComplete(nullptr);
        return;
    }
    m_pScene->SetAnimState((blSceneObject::EBl2DAnim_State)0, BlHash(name), 0);
    switch (m_rank - 1) {
    case 0:
        BlStrPrintf(__FILE__, __LINE__, name, 0x80, "c_rank_intro");
        break;
    case 1:
        BlStrPrintf(__FILE__, __LINE__, name, 0x80, "b_rank_intro");
        break;
    case 2:
        BlStrPrintf(__FILE__, __LINE__, name, 0x80, "a_rank_intro");
        break;
    case 3:
        BlStrPrintf(__FILE__, __LINE__, name, 0x80, "aplus_rank_intro");
        break;
    default:
        OnRankUpComplete(nullptr);
        return;
    }
    m_pScene->QueueAnimation(BlHash(name), 0.0f, 1, (blSceneObject::EBl2DAnim_State)0, (u32)-1);
    m_pScene->AddEventCallback(302, this, &SummaryStateNew::OnRankUpComplete, nullptr);
}

// 0027b560: restarts the bar for the new rank, and the first time the rank is reached opens its crate and gives
// its first reward.
void SummaryStateNew::OnRankUpComplete(blEvent* event)
{
    m_pScene->RemoveEventCallback(302, this, &SummaryStateNew::OnRankUpComplete);
    m_rankUpPending = 0;
    if (m_rank <= 3 && m_field != 4) {
        m_continueBar = 1;
        m_pBar->SetPosition(-(m_pBar->GetWidth() / 2.0f), 0.0f);
        Update(nullptr);
    }
    OnBarAnimComplete(nullptr);
    if (!(m_previousBest < m_ranks[m_rank].threshold))
        return;
    if (m_rank - 1 > 3)
        return;
    m_boxes[m_rank - 1]->SetAnimState((blSceneObject::EBl2DAnim_State)3, BlHash("activate"), 0);
    zamf::SRankData& rank = m_ranks[m_rank];
    if (BlHash("cash") == rank.rewards[0]) {
        blSingleton<LootManager>::Instance()->AddReward(m_pLoot, (DPlayer::EPlayerReward_Type)1, rank.amounts[0], 1,
            800.0f, 0);
    } else if (BlHash("gold") == rank.rewards[0]) {
        blSingleton<LootManager>::Instance()->AddReward(m_pLoot, (DPlayer::EPlayerReward_Type)2, rank.amounts[0], 1,
            800.0f, 0);
    } else {
        blSingleton<LootManager>::Instance()->AddLootItem(m_pLoot, rank.rewards[0], 1, 1, 1, 800.0f, 0);
    }
}

// 0027b880: the final rank's letter and sound, then the menu buttons.
void SummaryStateNew::OnAllCountsComplete(blEvent* event)
{
    char name[0x80];
    switch (m_rank) {
    case 0:
        BlStrPrintf(__FILE__, __LINE__, name, 0x80, "d_rank_end_ambient");
        break;
    case 1:
        BlStrPrintf(__FILE__, __LINE__, name, 0x80, "c_rank_end_ambient");
        break;
    case 2:
        BlStrPrintf(__FILE__, __LINE__, name, 0x80, "b_rank_end_ambient");
        break;
    case 3:
        BlStrPrintf(__FILE__, __LINE__, name, 0x80, "a_rank_end_ambient");
        break;
    case 4:
        BlStrPrintf(__FILE__, __LINE__, name, 0x80, "aplus_rank_end_ambient");
        break;
    }
    m_pScene->SetAnimState((blSceneObject::EBl2DAnim_State)1, BlHash(name), 0);
    switch (m_rank) {
    case 0:
        BlStrPrintf(__FILE__, __LINE__, name, 0x80, "d_rank_end_anim");
        blSingleton<blSoundManager>::Instance()->Play(BlHash("ZAMF_ResultB.wav"), 0, 0);
        break;
    case 1:
        BlStrPrintf(__FILE__, __LINE__, name, 0x80, "c_rank_end_anim");
        blSingleton<blSoundManager>::Instance()->Play(BlHash("ZAMF_ResultB.wav"), 0, 0);
        break;
    case 2:
        BlStrPrintf(__FILE__, __LINE__, name, 0x80, "b_rank_end_anim");
        blSingleton<blSoundManager>::Instance()->Play(BlHash("ZAMF_ResultB.wav"), 0, 0);
        break;
    case 3:
        BlStrPrintf(__FILE__, __LINE__, name, 0x80, "a_rank_end_anim");
        blSingleton<blSoundManager>::Instance()->Play(BlHash("ZAMF_ResultA.wav"), 0, 0);
        break;
    case 4:
        BlStrPrintf(__FILE__, __LINE__, name, 0x80, "aplus_rank_end_anim");
        blSingleton<blSoundManager>::Instance()->Play(BlHash("ZAMF_ResultA.wav"), 0, 0);
        break;
    }
    m_pScene->QueueAnimation(BlHash(name), 0.0f, 1, (blSceneObject::EBl2DAnim_State)0, (u32)-1);
    m_pStats->SetAnimState((blSceneObject::EBl2DAnim_State)1, BlHash("menu_btns_ambient"), 0);
    m_pStats->QueueAnimation(BlHash("menu_btns_intro"), 0.0f, 1, (blSceneObject::EBl2DAnim_State)0, (u32)-1);
}

// 0027bbac: a full bar ranks up; after a rank up the bar runs on to the total; else the next stat.
void SummaryStateNew::OnBarAnimComplete(blEvent* event)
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
    f32 progress;
    if (m_rank < 4 && m_total < m_ranks[m_rank + 1].threshold) {
        f32 low = m_rank == 0 ? 0.0f : (f32)m_ranks[m_rank].threshold;
        f32 range = (f32)m_ranks[m_rank + 1].threshold - low;
        progress = ((f32)m_total - low) / range;
    } else {
        progress = 1.0f;
        m_rankUpPending = m_rank < 4;
    }
    if (!(progress > 0.01f)) {
        OnBarAnimComplete(nullptr);
        return;
    }
    f32 x = -half + m_pBar->GetWidth() * progress;
    blSingleton<blTweener>::Instance()
        ->AddTween(m_pBar, (u32)(progress * 1650.0f), (blTweener::ETweenProgress_Style)3)
        ->TweenX(x)
        ->WithCallback(this, &SummaryStateNew::OnBarAnimComplete, nullptr);
    blSingleton<blSoundManager>::Instance()->Stop(BlHash("ZAMF_Progress.wav"));
    blSingleton<blSoundManager>::Instance()->Play(BlHash("ZAMF_Progress.wav"), 0, 0);
}

// 0027be34 (0027be18 thunk)
void SummaryStateNew::Cleanup()
{
    m_pCharacter = nullptr;
    if (m_pScene != nullptr) {
        blSingleton<blObjectManager>::Instance()->PrepareToDelete(m_pScene);
        m_pScene = nullptr;
    }
}

// 0027be84 (0027be68 thunk)
void SummaryStateNew::Pause() {}

// 0027bea8 (0027be8c thunk)
void SummaryStateNew::Resume()
{
    blSingleton<blTweener>::Instance()
        ->AddTween(m_pScene, kZAMF_LocationFadeDurationMS, (blTweener::ETweenProgress_Style)0)
        ->TweenFade(0.0f);
}

// 0027bef0: main menu (user data 0) or continue (1), once: collects the loot and leaves.
void SummaryStateNew::HandleButtonTouch(blEvent* event)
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
    if ((uintptr_t)event->m_pUserData == 1) {
        u32 current = blSingleton<EpisodeManager>::Instance()->GetCurrentEpisode();
        if (current + 1 < blSingleton<EpisodeManager>::Instance()->GetAvailableEpisodes()->GetNumItems() &&
            NextEpisode(L_ActualEpisodeByIndex(current + 1)))
            return;
    }
    ToMainMenu();
}

// 0027c02c
void SummaryStateNew::OnFadedOut(blEvent* event)
{
    GameplayState* gameplay = blSingleton<GameplayState>::Instance();
    blSingleton<blStateManager>::Instance()->ChangeState(gameplay);
}

// 0027c080 (0027c05c thunk): keeps the bar's clip window on the bar's start.
void SummaryStateNew::Update(IGame* game)
{
    f32 half = m_pBar->GetWidth() / 2.0f;
    m_pBar->SetClippingOffset(half - m_pBar->GetPosition().x, 0.0f);
}

// 0027c10c (0027c0ec thunk)
blSceneObject* SummaryStateNew::GetMainScene() const
{
    return m_pScene;
}

// 0027c11c: plays an episode whose unknown4 is below its id; false when it is not playable.
bool SummaryStateNew::NextEpisode(zamf::SEpisode* episode)
{
    if (!(episode->unknown4 < episode->id))
        return false;
    blSingleton<EpisodeManager>::Instance()->SetCurrentEpisode(episode->id);
    blSingleton<blTweener>::Instance()
        ->AddTween(m_pScene, kZAMF_LocationFadeDurationMS, (blTweener::ETweenProgress_Style)0)
        ->TweenFade(1.0f)
        ->WithCallback(this, &SummaryStateNew::OnFadedOut, nullptr);
    LogPlayerGoalEvent("Ep_Start", "Episode ID", kBlFlurryValInt, &episode->id);
    return true;
}

// 0027c1d8
void SummaryStateNew::ToMainMenu()
{
    blSingleton<MainMenuState>::Instance()->SetToStartOnEpisodes();
    blSingleton<blTweener>::Instance()
        ->AddTween(m_pScene, kZAMF_LocationFadeDurationMS, (blTweener::ETweenProgress_Style)0)
        ->TweenFade(1.0f)
        ->WithCallback(blStateManager::ChangeTransitionCallback, blSingleton<MainMenuState>::Instance());
}

// 0027c248: the index-th episode that is not an event episode and not a "New Event!" card.
zamf::SEpisode* SummaryStateNew::L_ActualEpisodeByIndex(u32 index)
{
    u32 count = 0;
    ZFEventManager* events = blSingleton<ZFEventManager>::Instance();
    blMutableArray<zamf::SEpisode>* episodes = blSingleton<EpisodeManager>::Instance()->GetAvailableEpisodes();
    for (u32 i = 0; i < episodes->GetNumItems(); i++) {
        zamf::SEpisode& episode = (*episodes)[i];
        u32 event = events->GetEventByEpisodeName(BlHash(episode.name));
        u32 title = BlHash(episode.strings[0]);
        if (event == 0 && title != BlHash("New Event!")) {
            if (count == index)
                return &(*episodes)[i];
            count++;
        }
    }
    return nullptr;
}
