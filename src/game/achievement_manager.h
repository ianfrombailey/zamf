// achievements (achievement_manager.cpp): the achievement list, the save's flag counts and the game center queue.
#pragma once

#include "bl.h"
#include "Decomp.h"
#include "bl_guardedarray.h"
#include "bloo/bl_singleton.h"

class blEvent;

class AchievementManager : public blSingleton<AchievementManager> {
public:
    // run23: an achievement (defined in todo_hud.h). ARM size 0x1b4.
    struct SAchievementData;
    // a counted flag. ARM size 0xc.
    struct SFlag {
        u32 flag;  // 0x0
        u32 count; // 0x4
        u32 max;   // 0x8: the highest value SetFlag gave
    };
    // ARM size 0x4c8.
    struct SSaveData {
        u32 numFlags;                       // 0x000
        blGuardedArray<SFlag, 96> flags;    // 0x004
        u32 numPending;                     // 0x484
        blGuardedArray<u32, 16> pending;    // 0x488: achievement indices to announce
    };
    // a game center achievement. ARM size 0x88.
    struct SGCAchivementData {
        char name[0x80]; // 0x00
        int dirty;       // 0x80: progress not sent yet
        f32 progress;    // 0x84: percent
    };

    AchievementManager();
    ~AchievementManager();
    int ReadInAchievements();
    // 0030bfe0
    void Init() { SerializeIn(); }
    void SerializeIn();
    void OnConflictingSaveData(blEvent* event);
    void Update();
    void Reset();
    void SetFlag(u32 flag, u32 value);
    u32 GetFlagCount(u32 flag);
    void RaiseFlag(u32 flag);
    void AddGCAchievements(const char** names);
    void SendGCAchievements(blEvent* event);
    void SetGCAchievementProgress(const char* name, f32 progress);
    // run26
    // 0029b3b0 (inline copy in todo_hud)
    u32 GetNumAchievementsInPool() { return m_numInPool; }
    SAchievementData* GetAchievementDataByIndex(u32 index); // 0014d4b4
    u32 GetNumInAchievementTier(u32 flag); // 0014d4d0

    u32 m_numInPool;                // +0
    SAchievementData* m_pAchievements; // +4: from achievements.zfac
    SSaveData m_save;               // +8
    u32 m_numGCAchievements;        // +4d0
    blGuardedArray<SGCAchivementData, 32> m_gcAchievements; // +4d4
};
CHECK_OFFSET(AchievementManager, m_save, 0x8);
CHECK_OFFSET(AchievementManager, m_numGCAchievements, 0x4d0);
CHECK_SIZE(AchievementManager::SSaveData, 0x4c8);
