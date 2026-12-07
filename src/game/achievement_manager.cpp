// achievements: the list from achievements.zfac, the saved flag counts and the game center progress queue.
#include "achievement_manager.h"

#include "episode_manager.h"
#include "todo_hud.h"
#include "zamf_quests.h"
#include "zamf_utilities.h"
#include "bl_gamecenter.h"
#include "bl_mutablebuffer.h"
#include "bl_resourcemgr.h"
#include "bl_web.h"
#include "bloo/bl_networkmanager.h"
#include "bloo/bl_popup.h"
#include "bloo/bl_serializationmanager.h"
#include "bloo/bl_soundmanager.h"
#include "bloo/bl_timer.h"

// set up by this object's static init (0014dbe0, _INIT_15 0014e028) after zamf_utilities.h's statics.
static u32 s_achievementData = BlHash("achievement_data"); // 0040ded0

// 0014ce50
AchievementManager::AchievementManager()
{
    m_numInPool = 0;
    m_pAchievements = nullptr;
    ReadInAchievements();
    blSingleton<blNetworkManager>::Instance();
    AddGCAchievements(blNetworkManager::GetGCAchivements());
}

// 0014cea0
AchievementManager::~AchievementManager()
{
    if (m_pAchievements != nullptr)
        free(m_pAchievements);
}

// 0014cec8: the file is a count then the entries. a failed load leaks the buffer.
int AchievementManager::ReadInAchievements()
{
    void* buffer = BlMutableBuffer_Create(0, nullptr);
    blErrorCode error = BlResourceMgr_LoadBlFile("achievements.zfac", 0x4341465a, 2, buffer, nullptr);
    if (error != kBlErrorSuccess)
        return error;
    u32* data = (u32*)BlMutableBuffer_GetData(buffer);
    m_numInPool = data[0];
    m_pAchievements = (SAchievementData*)malloc(m_numInPool * sizeof(SAchievementData));
    BlMemCpy(m_pAchievements, data + 1, m_numInPool * sizeof(SAchievementData));
    BlMutableBuffer_Destroy(buffer);
    return kBlErrorSuccess;
}

// 0014cf74
void AchievementManager::Reset()
{
    BlMemZero(&m_save, sizeof(m_save));
}

// 0014cf90
void AchievementManager::SerializeIn()
{
    BlMemZero(&m_save, sizeof(m_save));
    blSingleton<blSerializationManager>::Instance()->RegisterSerializationData<SSaveData, AchievementManager>(
        kSerialization_GameDataTypeID, s_achievementData, 1, &m_save, this,
        &AchievementManager::OnConflictingSaveData);
}

// 0014d008
void AchievementManager::OnConflictingSaveData(blEvent* event)
{
}

// 0014d014: announces the achievements completed since the last update.
void AchievementManager::Update()
{
    if (m_save.numPending == 0)
        return;
    EpisodeManager* episode = blSingleton<EpisodeManager>::Instance();
    if (episode->GetCurrentScene() == nullptr || episode->GetPlayer() == nullptr)
        return;
    u32 index = 0;
    for (u32 i = 0; i < m_save.numPending && i < 16; i++) {
        index = m_save.pending[i];
        // faithful: <= lets the index one past the list through
        if (index <= m_numInPool) {
            blSingleton<EpisodeManager>::Instance()->GetQuestManager()->GetTodoHud()->QueueAchievemnt(
                &m_pAchievements[index]);
            if (m_pAchievements[index].id != 0xd47671b2)
                blSingleton<blSoundManager>::Instance()->Play(BlHash("ZAMF_Achievement.mp3"), 0, 0);
        }
    }
    m_save.numPending = 0;
}

// 0014d128: counts the flag up and queues the achievement whose target is the new count.
void AchievementManager::RaiseFlag(u32 flag)
{
    u32 count = 0;
    for (u32 i = 0; i < m_save.numFlags; i++) {
        if (m_save.flags[i].flag == flag) {
            m_save.flags[i].count++;
            count = m_save.flags[i].count;
        }
    }
    if (count == 0) {
        count = 1;
        if (m_save.numFlags < 96) {
            SFlag& added = m_save.flags[m_save.numFlags++];
            added.flag = flag;
            added.count = 1;
            // the original stores an uninitialised local here
            added.max = 0;
        } else {
            blSingleton<blPopup>::Instance()->ShowDebugPopup("D_ Cant raise flag",
                "D_ Something went wrong trying to raise a flag, we're over the maximum amount some how.");
        }
    }
    for (u32 i = 0; i < m_numInPool; i++) {
        if (m_pAchievements[i].flag == flag && m_pAchievements[i].target == count) {
            m_save.pending[m_save.numPending++] = i;
            return;
        }
    }
}

// 0014d2a0: sets the flag to at least value and queues the first achievement it passed.
void AchievementManager::SetFlag(u32 flag, u32 value)
{
    u32 previous = 0;
    bool found = false;
    u32 count = value;
    for (u32 i = 0; i < m_save.numFlags; i++) {
        if (m_save.flags[i].flag == flag) {
            previous = m_save.flags[i].max;
            count = BlMax(value, m_save.flags[i].max);
            m_save.flags[i].count = count;
            m_save.flags[i].max = count;
            found = true;
            break;
        }
    }
    if (!found) {
        SFlag& added = m_save.flags[m_save.numFlags++];
        added.flag = flag;
        added.count = count;
        added.max = count;
    }
    for (u32 i = 0; i < m_numInPool; i++) {
        if (m_pAchievements[i].flag == flag && previous < m_pAchievements[i].target &&
            m_pAchievements[i].target <= count) {
            m_save.pending[m_save.numPending++] = i;
            return;
        }
    }
}

// 0014d44c
u32 AchievementManager::GetFlagCount(u32 flag)
{
    for (u32 i = 0; i < m_save.numFlags; i++) {
        if (m_save.flags[i].flag == flag)
            return m_save.flags[i].count;
    }
    return 0;
}

// 0014d4b4
AchievementManager::SAchievementData* AchievementManager::GetAchievementDataByIndex(u32 index)
{
    return &m_pAchievements[index];
}

// 0014d4d0
u32 AchievementManager::GetNumInAchievementTier(u32 flag)
{
    u32 count = 0;
    for (u32 i = 0; i < m_numInPool; i++) {
        if (m_pAchievements[i].flag == flag)
            count++;
    }
    return count;
}

// 0014d520: names up to the first empty one; progress goes out every 300 s.
void AchievementManager::AddGCAchievements(const char** names)
{
    m_numGCAchievements = 0;
    for (u32 i = 0; i < 32 && BlStrLen(names[i]) != 0; i++) {
        BlStrCpy(m_gcAchievements[m_numGCAchievements].name, names[i], 0x80);
        m_gcAchievements[m_numGCAchievements].progress = 0.0f;
        m_gcAchievements[m_numGCAchievements].dirty = 0;
        m_numGCAchievements++;
    }
    blSingleton<blTimer>::Instance()->AddDelay<AchievementManager>(300000, this,
        &AchievementManager::SendGCAchievements, nullptr, 0);
}

// 0014d64c: faithful: a success sets dirty again, so sent progress goes out every round.
static void L_GCAchievementCB(int error, const char* name, void* userData)
{
    static_cast<AchievementManager::SGCAchivementData*>(userData)->dirty = error == 0;
}

// 0014d668
void AchievementManager::SendGCAchievements(blEvent* event)
{
    void* gameCenter = BlWeb_GetGamecenterMgr(blSingleton<blNetworkManager>::Instance()->GetWebInterface());
    if (gameCenter == nullptr)
        return;
    for (u32 i = 0; i < m_numGCAchievements; i++) {
        if (m_gcAchievements[i].dirty != 0) {
            BlGameCenter_SetAchievementProgress(gameCenter, m_gcAchievements[i].name, m_gcAchievements[i].progress,
                L_GCAchievementCB, &m_gcAchievements[i]);
        }
    }
    blSingleton<blTimer>::Instance()->AddDelay<AchievementManager>(300000, this,
        &AchievementManager::SendGCAchievements, nullptr, 0);
    BlGameCenter_ShowAchievements();
}

// 0014d77c: progress is 0..1, kept as a percent and only raised.
void AchievementManager::SetGCAchievementProgress(const char* name, f32 progress)
{
    f32 percent = BlMin(progress * 100.0f, 100.0f);
    u32 hash = BlHash(name);
    for (u32 i = 0; i < m_numGCAchievements; i++) {
        if (BlHash(m_gcAchievements[i].name) == hash) {
            if (m_gcAchievements[i].progress < percent) {
                m_gcAchievements[i].progress = percent;
                m_gcAchievements[i].dirty = 1;
            }
            return;
        }
    }
}
