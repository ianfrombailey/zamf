// adcolony video ads (object name not known: it sits between bl_web.cpp and achievement_manager.cpp).
#pragma once

#include "adcolony.h"
#include "bl.h"
#include "bloo/bl_singleton.h"

class blEvent;

class ZamfAdColony : public AdColonyController, public blSingleton<ZamfAdColony> {
public:
    ZamfAdColony();
    ~ZamfAdColony();
    void StartTakeOver() override;
    void EndTakeOver() override;
    void MuteSounds() override;
    void EnableSounds() override;
    void GenerateRewards(const char* currency, u32 amount) override;
    u32 GetNumSlots() override;
    const char* GetZoneIdForSlot(u32 slot) override;
    const char* GetAppId() override;
    void FailedToShow() override;
    void PlayCashVideo(blEvent* event);
    void PlayGoldVideo(blEvent* event);
    int IsPlayingVideo();
    int IsVideoAvailable(u32 rewardType);

    int m_playing; // 0x04: a video has the screen
};
CHECK_OFFSET(ZamfAdColony, m_playing, 0x4);
