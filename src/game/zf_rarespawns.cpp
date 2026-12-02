// rare spawns: rare enemies and drops picked from two tables by filters.
#include "zf_rarespawns.h"
#include "Decomp.h"
#include "bl_func.h"
#include "bl_mutablebuffer.h"
#include "bl_random.h"
#include "bl_resourcemgr.h"
#include "decorator_enemy.h"
#include "decorator_player.h"
#include "episode_manager.h"

// 002dd9a4
ZfRareSpawn::ZfRareSpawn()
{
}

// 002dd9e8
ZfRareSpawn::~ZfRareSpawn()
{
    UnloadTables();
}

// the filters the player's level and the zombie level (when given) must pass. false on the first that fails.
static bool L_PassesFilters(const zamf::SRareTableItem& item, DPlayer* player, u32 episode, u32 location,
    bool zombie, u32 zombieLevel)
{
    for (u32 i = 0; i < item.numFilters; i++) {
        const zamf::SRareFilter& filter = item.filters[i];
        if (BlHash("episode") == filter.key && filter.value != episode)
            return false;
        if (BlHash("level_min") == item.filters[i].key) {
            if (player != nullptr &&
                (u32)player->GetAttributeValue(ICharacter::kAttributeLevel) < item.filters[i].value)
                return false;
            if (player == nullptr)
                return false;
        }
        if (BlHash("level_max") == item.filters[i].key) {
            if (player != nullptr &&
                (u32)player->GetAttributeValue(ICharacter::kAttributeLevel) > item.filters[i].value)
                return false;
            if (player == nullptr)
                return false;
        }
        if (zombie) {
            if (BlHash("zombie_level_min") == item.filters[i].key && zombieLevel < item.filters[i].value)
                return false;
            if (BlHash("zombie_level_max") == item.filters[i].key && item.filters[i].value < zombieLevel)
                return false;
        }
        if (BlHash("location") == item.filters[i].key && item.filters[i].value != location)
            return false;
    }
    return true;
}

// walks a table and rolls each item whose filters all pass; the first hit wins and restarts the 10 s gap.
static u32 L_Roll(ZfRareSpawn* self, blMutableArray<zamf::SRareTableItem>& table, DPlayer* player, u32 episode,
    u32 location, bool zombie, u32 zombieLevel)
{
    u32 count = table.GetNumItems();
    u32 rare = 0;
    if (BlSecondsSinceReferenceDate(0) - (f64)self->m_lastSpawn < 10.0)
        return 0;
    for (u32 i = 0; i < count && rare == 0; i++) {
        zamf::SRareTableItem& item = table[i];
        if (L_PassesFilters(item, player, episode, location, zombie, zombieLevel) &&
            BlRandom_NextUInt(0, item.chance) == 0) {
            rare = item.id;
            self->m_lastSpawn = (u32)BlSecondsSinceReferenceDate(0);
        }
    }
    return rare;
}

// 002dda40: bosses (definitions with regen) never turn rare.
u32 ZfRareSpawn::GetEnemyRareSpawn(DEnemy::SEnemyDefinition* definition, void* save, u32 episode, u32 location)
{
    DPlayer* player = blSingleton<EpisodeManager>::Instance()->GetPlayer();
    if (player == nullptr || definition == nullptr || save == nullptr || definition->bossRegen != 0)
        return 0;
    u32 zombieLevel = definition->attributes[ICharacter::kAttributeLevel];
    return L_Roll(this, m_enemies, player, episode, location, true, zombieLevel);
}

// 002dde08
u32 ZfRareSpawn::GetDropRareSpawn(void*, u32 episode, u32 location)
{
    DPlayer* player = blSingleton<EpisodeManager>::Instance()->GetPlayer();
    return L_Roll(this, m_drops, player, episode, location, false, 0);
}

// 002de0e0: the enemy table first, then the drop table only if that loaded.
blErrorCode ZfRareSpawn::LoadTables()
{
    zamf::SRareTableItem item;
    void* buffer = BlMutableBuffer_CreateInt(0, __FILE__, __LINE__, nullptr);
    blErrorCode error = BlResourceMgr_LoadBlFile("rare_spawn_table.zcfg", 0x4746435a, 0x1d, buffer, nullptr);
    if (error != kBlErrorSuccess)
        return error;
    u32* data = (u32*)BlMutableBuffer_GetData(buffer);
    u32* record = data + 1;
    for (u32 i = 0; i < data[0]; i++) {
        BlMemCpy(&item, record, 0x5c);
        m_enemies.PushBack(item);
        record += 0x17;
    }
    BlMutableBuffer_Destroy(buffer);
    buffer = BlMutableBuffer_CreateInt(0, __FILE__, __LINE__, nullptr);
    error = BlResourceMgr_LoadBlFile("rare_drop_table.zcfg", 0x4746435a, 0x1d, buffer, nullptr);
    if (error != kBlErrorSuccess)
        return error;
    data = (u32*)BlMutableBuffer_GetData(buffer);
    record = data + 1;
    for (u32 i = 0; i < data[0]; i++) {
        BlMemCpy(&item, record, 0x5c);
        m_drops.PushBack(item);
        record += 0x17;
    }
    BlMutableBuffer_Destroy(buffer);
    return kBlErrorSuccess;
}

// 002de23c
void ZfRareSpawn::UnloadTables()
{
    m_enemies.RemoveAllItems();
    m_drops.RemoveAllItems();
}
