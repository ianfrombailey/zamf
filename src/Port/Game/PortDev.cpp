// dev aids that reach into the game. debug builds only.
#include "PortDev.h"

#ifndef NDEBUG
#include <cstdio>
#include <cstdlib>
#include "decorator_player.h"
#include "episode_manager.h"
#include "bl_app.h"
#include "zombie_game.h"

void PortDev_Frame()
{
    if (!blSingleton<EpisodeManager>::Exists())
        return;
    // ZAMF_DEV_EPISODES=1 marks every episode unlocked (episode select and mission mode).
    static const char* s_episodes = getenv("ZAMF_DEV_EPISODES");
    if (s_episodes != nullptr) {
        auto& scores = blSingleton<EpisodeManager>::Instance()->m_save.players[0].highScores;
        for (u32 i = 0; i < 24; i++)
            scores[i].unlocked = 1;
    }
    ZombieGame* game = GetApp();
    DPlayer* player = blSingleton<EpisodeManager>::Instance()->GetPlayer();
    if (game == nullptr || game->HasEnteredGameplay() == 0 || player == nullptr)
        return;
    // ZAMF_DEV_LEVEL=N raises the player's level attribute to N once gameplay has started.
    static const char* s_level = getenv("ZAMF_DEV_LEVEL");
    static bool s_levelDone;
    if (s_level != nullptr && !s_levelDone) {
        int level = atoi(s_level);
        if (player->GetAttributeValue(ICharacter::kAttributeLevel) < level)
            player->SetAttribute(ICharacter::kAttributeLevel, level);
        std::fprintf(stderr, "dev: level %d\n", player->GetAttributeValue(ICharacter::kAttributeLevel));
        s_levelDone = true;
    }
    // ZAMF_DEV_HEALTH=N sets the player's health to N once gameplay has started.
    static const char* s_health = getenv("ZAMF_DEV_HEALTH");
    static bool s_healthDone;
    if (s_health != nullptr && !s_healthDone) {
        player->SetAttribute(ICharacter::kAttributeHealth, atoi(s_health));
        std::fprintf(stderr, "dev: health %d\n", player->GetAttributeValue(ICharacter::kAttributeHealth));
        s_healthDone = true;
    }
}
#else
void PortDev_Frame() {}
#endif
