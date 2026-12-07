#include "PortStatus.h"

#include "bl_app.h"
#include "episode_manager.h"
#include "zombie_game.h"

#include <cstring>

namespace port::status {

std::string Location()
{
    if (GetApp() == nullptr || GetApp()->HasEnteredGameplay() == 0 || !blSingleton<EpisodeManager>::Exists())
        return std::string();
    EpisodeManager* episodes = blSingleton<EpisodeManager>::Instance();
    if (episodes->GetCurrentScene() == nullptr)
        return std::string();
    const SEpisodeSaveData& episode = episodes->m_save.players[0].episodes[0];
    return std::string(episode.location, strnlen(episode.location, sizeof(episode.location)));
}

}
