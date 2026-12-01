// adcolony video ads through java (adcolony.cpp, the library's first object).
#pragma once

#include "bl.h"

class AdColonyController;

void AdColony_Initialize(AdColonyController* controller);
void AdColony_CleanUp();
void AdColony_PlayVideo(AdColonyController* controller, u32 zone);
void AdColony_PrepareVideos(AdColonyController* controller);
int AdColony_IsVideoAvailable(AdColonyController* controller, u32 zone);

// the game's side of the video ads (ZamfAdColony). the ctor is emitted in zamf_adcolony.cpp (0014a020).
class AdColonyController {
public:
    virtual void StartTakeOver() = 0;
    virtual void EndTakeOver() = 0;
    virtual void MuteSounds() = 0;
    virtual void EnableSounds() = 0;
    virtual void GenerateRewards(const char* currency, u32 amount) = 0;
    virtual u32 GetNumSlots() = 0;
    virtual const char* GetZoneIdForSlot(u32 slot) = 0;
    virtual const char* GetAppId() = 0;
    virtual void FailedToShow() = 0;
};
