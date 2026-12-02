// the time of day (zf_enviromentmanager.cpp, object name not known: it sits between zamf_quests.cpp and
// zf_RareSpawns.cpp).
#pragma once

#include "bl.h"
#include "bloo/bl_singleton.h"

class zfEnviromentManager : public blSingleton<zfEnviromentManager> {
public:
    // 0030e880
    zfEnviromentManager()
    {
        m_hour = 0;
        m_minutes = 0;
        m_seconds = 0;
        _UpdateTime();
    }
    // 00315f44
    ~zfEnviromentManager() {}

    // the part of the day: 0 morning, 1 day, 2 evening, 3 night.
    enum ETimeOfDay { kMorning = 0, kDay = 1, kEvening = 2, kNight = 3 };

    bool IsNightTime();
    u32 GetTimeOfDay();
    u32 GetTimeColorMod();
    void _UpdateTime();

    s16 m_hour;    // +0: m_minutes modulo 24
    s16 m_minutes; // +2: the clock in seconds over 60
    s16 m_seconds; // +4
};
