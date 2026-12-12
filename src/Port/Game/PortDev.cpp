// dev aids that reach into the game. debug builds only.
#include "PortDev.h"

#ifndef NDEBUG
#include <cstdio>
#include <cstdlib>
#include "decorator_player.h"
#include "episode_manager.h"
#include "bl_app.h"
#include "zombie_game.h"
#include "inventory.h"
#include "object_factory.h"
#include "loot_manager.h"
#include "bloo/bl_sceneobject.h"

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
    // PROBE
    static int f; f++;
    Inventory* inv = player->GetInventory();
    LootManager* lm = blSingleton<LootManager>::Instance();
    static blLevelObject* extra;
    u32 map = 0x6b7a19c9;
    if (f == 300) {
        while (inv->NumItems() < inv->GetCapacity()) {
            extra = blSingleton<ObjectFactory>::Instance()->CreateLoot(BlHash("Shotgun tier 1"), 0);
            if (!extra) extra = blSingleton<ObjectFactory>::Instance()->CreateLoot(0xee48ccde, 0);
            if (!inv->AddItem(extra, 1, 0)) break;
        }
        std::fprintf(stderr, "PROBE items %u/%u\n", inv->NumItems(), inv->GetCapacity());
        lm->AddLootItem(lm->CreateLootContainer(player->GetSceneObject()), map, 1, 1, 1, player->GetSceneObject()->GetWorldPos(1).x, 0);
    }
    if (f == 1200) { inv->RemoveItem(extra, 1 ? (u32)-1 : 0); std::fprintf(stderr, "PROBE freed a slot\n"); }
    if (f >= 500 && f < 1400 && f % 20 == 0) {
        LootManager::SLoot* l = lm->m_pLoot;
        for (u32 i = 0; i < l->rewardCount; i++) {
            if (l->rewards[i].type != 4 || l->rewards[i].pShadow == nullptr) continue;
            blEvent e; e.m_type = 0x64; e.m_pSender = l->rewards[i].pShadow; e.m_pUserData = l->rewards[i].pShadow;
            lm->OnTouchReward(&e);
            break;
        }
    }
    if (f == 520 || f == 1190 || f == 1390) {
        LootManager::SLoot* l = lm->m_pLoot; u32 ground = 0;
        for (u32 i = 0; i < l->rewardCount; i++) if (l->rewards[i].pObject && l->rewards[i].id == map) ground++;
        std::fprintf(stderr, "PROBE frame %d on ground %u in inventory %u\n", f, ground, inv->GetNumItemsWithLootID(map));
    }
}
#else
void PortDev_Frame() {}
#endif
