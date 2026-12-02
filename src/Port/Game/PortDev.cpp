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
    // ZAMF_DEV_LEVEL=N raises the player's level attribute to N once gameplay has started.
    static const char* s_level = getenv("ZAMF_DEV_LEVEL");
    static bool s_levelDone;
    if (s_level == nullptr || s_levelDone || !blSingleton<EpisodeManager>::Exists())
        return;
    ZombieGame* game = GetApp();
    DPlayer* player = blSingleton<EpisodeManager>::Instance()->GetPlayer();
    if (game == nullptr || game->HasEnteredGameplay() == 0 || player == nullptr)
        return;
    int level = atoi(s_level);
    if (player->GetAttributeValue(ICharacter::kAttributeLevel) < level)
        player->SetAttribute(ICharacter::kAttributeLevel, level);
    std::fprintf(stderr, "dev: level %d\n", player->GetAttributeValue(ICharacter::kAttributeLevel));
    s_levelDone = true;
}
#else
void PortDev_Frame() {}
#endif
