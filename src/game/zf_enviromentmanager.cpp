// the time of day, from the device clock.
#include "zf_enviromentmanager.h"

#include "bl_func.h"

// 003a19b4..003a19c0: the colour the scene is tinted by in each part of the day.
const u32 kZAMF_MorningColorMod = 0xffffffff;
const u32 kZAMF_DayColorMod = 0xffffffff;
const u32 kZAMF_EveningColorMod = 0xffffffff;
const u32 kZAMF_NightColorMod = 0xff8a7c51;

// 002dace8
bool zfEnviromentManager::IsNightTime()
{
    return GetTimeOfDay() == kNight;
}

// 002dad10: night from 18 and before 6, evening from 17, day from 10.
u32 zfEnviromentManager::GetTimeOfDay()
{
    _UpdateTime();
    m_hour = m_minutes % 24;
    if ((f32)m_hour >= 18.0f)
        return kNight;
    if ((f32)m_hour >= 17.0f)
        return kEvening;
    if ((f32)m_hour >= 10.0f)
        return kDay;
    if ((f32)m_hour >= 6.0f)
        return kMorning;
    return kNight;
}

// 002dae08
u32 zfEnviromentManager::GetTimeColorMod()
{
    switch (GetTimeOfDay()) {
    case kMorning:
        return kZAMF_MorningColorMod;
    case kDay:
        return kZAMF_DayColorMod;
    case kEvening:
        return kZAMF_EveningColorMod;
    case kNight:
        return kZAMF_NightColorMod;
    default:
        return kZAMF_DayColorMod;
    }
}

// 002dae88
void zfEnviromentManager::_UpdateTime()
{
    u32 seconds = (u32)BlSecondsSinceReferenceDate(0);
    m_minutes = (s16)(seconds / 60);
    m_seconds = (s16)(seconds % 60);
}
