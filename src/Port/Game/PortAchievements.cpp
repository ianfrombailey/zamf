#include "PortAchievements.h"

#include "achievement_manager.h"
#include "bl_app.h"
#include "todo_hud.h"
#include "zombie_game.h"

namespace port::achievements {

int Count()
{
    if (!blSingleton<AchievementManager>::Exists() || GetApp() == nullptr || GetApp()->HasEnteredGameplay() == 0)
        return 0;
    AchievementManager* manager = blSingleton<AchievementManager>::Instance();
    return manager->m_pAchievements != nullptr ? static_cast<int>(manager->m_numInPool) : 0;
}

// as the goals panel's achievement tab shows it.
bool Done(int index)
{
    AchievementManager* manager = blSingleton<AchievementManager>::Instance();
    const AchievementManager::SAchievementData& data = manager->m_pAchievements[index];
    return manager->GetFlagCount(data.flag) >= data.target;
}

}
