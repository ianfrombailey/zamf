// adcolony video ads: zones 0 (skulls) and 1 (cash), rewards from the java callbacks.
#include "zamf_adcolony.h"

#include "Decomp.h"
#include "bloo/bl_popup.h"
#include "bloo/bl_soundmanager.h"
#include "decorator_player.h"
#include "episode_manager.h"
#include "loot_manager.h"

// 0014a000
void ZamfAdColony::StartTakeOver()
{
    m_playing = 1;
}

// 0014a010
void ZamfAdColony::EndTakeOver()
{
    m_playing = 0;
}

// 0014a044
ZamfAdColony::ZamfAdColony()
{
    m_playing = 0;
    AdColony_Initialize(this);
}

// 0014a094
ZamfAdColony::~ZamfAdColony()
{
    AdColony_CleanUp();
}

// 0014a0d0
void ZamfAdColony::MuteSounds()
{
    blSingleton<blSoundManager>::Instance()->SetEnabled(0);
}

// 0014a0e8
void ZamfAdColony::EnableSounds()
{
    blSingleton<blSoundManager>::Instance()->SetEnabled(1);
    blSingleton<EpisodeManager>::Instance()->ChooseAmbientAudio(0, 0);
}

// 0014a110: "Skulls" or "Cash". outside a scene the player gets it at once; in a scene it drops as loot, always as
// reward type 1 (faithful).
void ZamfAdColony::GenerateRewards(const char* currency, u32 amount)
{
    u32 hash = BlHash(currency);
    int type = 1;
    if (BlHash("Skulls") == hash)
        type = 2;
    else if (BlHash("Cash") == hash)
        type = 1;
    if (blSingleton<EpisodeManager>::Instance()->GetCurrentScene() == nullptr) {
        DPlayer* player = blSingleton<EpisodeManager>::Instance()->GetPlayer();
        if (player != nullptr)
            player->Reward((DPlayer::EPlayerReward_Type)type, amount, nullptr);
    } else {
        int lootType = 1;
        LootManager* loot = blSingleton<LootManager>::Instance();
        loot->AddReward(blSingleton<LootManager>::Instance()->CreateLootContainer(nullptr),
            (DPlayer::EPlayerReward_Type)lootType, amount, 1, 0.0f, 0);
    }
}

// 0014a1f4
u32 ZamfAdColony::GetNumSlots()
{
    return 2;
}

// 0014a200
const char* ZamfAdColony::GetZoneIdForSlot(u32 slot)
{
    if (slot == 0)
        return "vz24c25c45080a4bacb25c90";
    if (slot == 1)
        return "vzbe5ed197c8c24f04b32ae9";
    return nullptr;
}

// 0014a230
const char* ZamfAdColony::GetAppId()
{
    return "app8d076a6bb8dc4d4ebd422e";
}

// 0014a244
void ZamfAdColony::FailedToShow()
{
    blSingleton<blPopup>::Instance()->ShowDebugPopup("D_ ADCOLONY NO SHOW", "D_ NO VIDEO AT THIS TIME");
    EndTakeOver();
}

// 0014a280
void ZamfAdColony::PlayCashVideo(blEvent* event)
{
    AdColony_PlayVideo(this, 1);
}

// 0014a298
void ZamfAdColony::PlayGoldVideo(blEvent* event)
{
    AdColony_PlayVideo(this, 0);
}

// 0014a2b0
int ZamfAdColony::IsPlayingVideo()
{
    return m_playing;
}

// 0014a2c0: gold or zone 0, cash or zone 1.
int ZamfAdColony::IsVideoAvailable(u32 rewardType)
{
    u32 zone;
    if (BlHash("gold") == rewardType || rewardType == 0)
        zone = 0;
    else if (BlHash("cash") == rewardType || rewardType == 1)
        zone = 1;
    else
        return 0;
    return AdColony_IsVideoAvailable(this, zone);
}
