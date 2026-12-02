// rare spawns (zf_RareSpawns.cpp): rare enemies and drops picked from two tables by filters.
#pragma once

#include "bl.h"
#include "bl_guardedarray.h"
#include "bl_mutablearray.h"
#include "bloo/bl_singleton.h"

#include "decorator_enemy.h"

namespace zamf {
// a filter: a hashed key ("episode", "level_min", ...) and its value.
struct SRareFilter {
    u32 key;   // 0x0
    u32 value; // 0x4
};
// a rare_spawn_table.zcfg / rare_drop_table.zcfg record. ARM size 0x5c.
struct SRareTableItem {
    u32 id;                                // 0x00: the enemy type or loot id
    u32 chance;                            // 0x04: one in chance
    u32 numFilters;                        // 0x08
    blGuardedArray<SRareFilter, 10> filters; // 0x0c
};
} // namespace zamf

class ZfRareSpawn : public blSingleton<ZfRareSpawn> {
public:
    ZfRareSpawn();
    ~ZfRareSpawn();
    u32 GetEnemyRareSpawn(DEnemy::SEnemyDefinition* definition, void* save, u32 episode, u32 location);
    u32 GetDropRareSpawn(void* unused, u32 episode, u32 location);
    blErrorCode LoadTables();
    void UnloadTables();

    u32 m_lastSpawn;                                // 0x00: seconds; no rare within 10 s of the last one
    blMutableArray<zamf::SRareTableItem> m_drops;   // 0x04
    blMutableArray<zamf::SRareTableItem> m_enemies; // 0x10
};
